// Module purpose: Covers process launch, runtime-patch loading, analyzer hooks, and attach injection.
// Each case exercises the real BackendService dispatcher with the shared fixture and checked-in test inputs.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.runtime_patch_integration_tests;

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
/// Verifies the runtime-patch debuggee returns its untouched baseline value before any library is injected.
TEST_F(BackendServiceIntegrationTest, RuntimePatchDebuggeeReturnsBaselineValue) {
#if !defined(_WIN32)
    GTEST_SKIP() << "The runtime-patch process fixture requires Windows";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_PATCH_DEBUGGEE_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    ScopedRuntimePatchProcess process;
    std::wstring command_line = L"\"" + executable.native() + L"\"";
    std::vector<wchar_t> mutable_command(command_line.begin(), command_line.end());
    mutable_command.push_back(L'\0');
    ASSERT_NE(CreateProcessW(executable.c_str(), mutable_command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr,
                             &startup, process.put()),
              FALSE)
        << "CreateProcessW failed with Win32 error " << GetLastError();
    ASSERT_EQ(WaitForSingleObject(process.get().hProcess, 10'000U), WAIT_OBJECT_0);

    DWORD exit_code{};
    ASSERT_NE(GetExitCodeProcess(process.get().hProcess, &exit_code), FALSE)
        << "GetExitCodeProcess failed with Win32 error " << GetLastError();
    EXPECT_EQ(exit_code, 10U);
#endif
}

/// Verifies launched-process stdout reaches clients through the typed debugger RPC event contract.
TEST_F(BackendServiceIntegrationTest, DebuggerForwardsLaunchedProcessStdoutThroughSessionEvents) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Launched-process output capture requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_RPC_DEBUGGER_FIXTURE_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;

    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto launched = backend.handle(
        "debug/launch", object({{"program", executable.string()}, {"operationTimeoutMs", std::int64_t{10'000}}}));
    const auto session_id = launched.at("session").at("sessionId").string();
    cleanup.track(session_id);

    const auto continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
    ASSERT_TRUE(continued.at("running").boolean()) << continued.stringify();
    const auto output =
        wait_for_debuggee_output(backend, session_id, "stdout", "DEBUGGER_READY", std::chrono::seconds{10});
    ASSERT_TRUE(output.has_value()) << "debugger_debuggee.exe stdout did not arrive in debug/session/events";
    EXPECT_EQ(output->at("kind").string(), "processOutput");
    EXPECT_EQ(output->at("stream").string(), "stdout");
    EXPECT_NE(output->at("text").string().find("DEBUGGER_READY"), std::string::npos);
#endif
}

/// Verifies a failed RPC library load returns a structured error and the same session accepts an explicit retry.
TEST_F(BackendServiceIntegrationTest, RuntimePatchRpcFailureCanBeRetriedWithAnExplicitInitializer) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Runtime patch loading requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_PATCH_DEBUGGEE_PATH};
    const std::filesystem::path library{RECODE_RUNTIME_PATCH_DLL_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;
    ASSERT_TRUE(std::filesystem::is_regular_file(library)) << library;

    const auto suffix = std::to_string(GetCurrentProcessId()) + "_" + std::to_string(GetTickCount64());
    const auto ready_name = "Local\\ReCodePatchRetryReady_" + suffix;
    const auto release_name = "Local\\ReCodePatchRetryRelease_" + suffix;
    const std::wstring wide_ready_name{ready_name.begin(), ready_name.end()};
    const std::wstring wide_release_name{release_name.begin(), release_name.end()};
    ScopedRuntimePatchHandle ready_event{CreateEventW(nullptr, TRUE, FALSE, wide_ready_name.c_str())};
    ScopedRuntimePatchHandle release_event{CreateEventW(nullptr, TRUE, FALSE, wide_release_name.c_str())};
    ASSERT_NE(ready_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();
    ASSERT_NE(release_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();

    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto launched =
        backend.handle("debug/launch", object({{"program", executable.string()},
                                               {"arguments", strings({"--wait", ready_name, release_name})},
                                               {"operationTimeoutMs", std::int64_t{30'000}}}));
    const auto session_id = launched.at("session").at("sessionId").string();
    cleanup.track(session_id);
    const auto missing = library.parent_path() / "missing-runtime-patch.dll";
    expect_rpc_error(
        [&] {
            return backend.handle("debug/session/library/load",
                                  object({{"sessionId", session_id}, {"libraryPath", missing.string()}}));
        },
        -32001, "Runtime library file was not found");

    // A launch without an injected patch returns at the initial debugger stop, so resume it to reach the fixture
    // barrier.
    const auto resumed = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
    ASSERT_TRUE(resumed.at("running").boolean());

    ASSERT_EQ(WaitForSingleObject(ready_event.get(), 5'000U), WAIT_OBJECT_0)
        << "The retry fixture did not reach its release barrier";
    const auto paused = backend.handle("debug/session/pause", object({{"sessionId", session_id}}));
    EXPECT_TRUE(paused.is_object());
    const auto loaded =
        backend.handle("debug/session/library/load", object({{"sessionId", session_id},
                                                             {"libraryPath", library.string()},
                                                             {"initializerSymbol", "ReCodePatchInitialize"}}));
    EXPECT_EQ(loaded.at("sessionId").string(), session_id);
    EXPECT_TRUE(loaded.at("initialized").boolean());
    EXPECT_EQ(loaded.at("initializerStatus").integer(), 1);

    ASSERT_NE(SetEvent(release_event.get()), FALSE) << "SetEvent failed with Win32 error " << GetLastError();
    const auto continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
    ASSERT_TRUE(continued.at("running").boolean());
    const auto exited = wait_for_runtime_patch_exit(backend, session_id, std::chrono::seconds{15});
    ASSERT_TRUE(exited.has_value()) << "The retried runtime-patch fixture did not report process exit";
    EXPECT_EQ(exited->at("exitCode").integer(), 42);
#endif
}

/// Holds the fixture before its patched call while launch injection initializes, then verifies idempotence and result.
TEST_F(BackendServiceIntegrationTest, RuntimePatchLoadsBeforeLaunchedTargetCallsPatchedFunction) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Runtime patch injection requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_PATCH_DEBUGGEE_PATH};
    const std::filesystem::path library{RECODE_RUNTIME_PATCH_DLL_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;
    ASSERT_TRUE(std::filesystem::is_regular_file(library)) << library;

    const auto suffix = std::to_string(GetCurrentProcessId()) + "_" + std::to_string(GetTickCount64());
    const auto ready_name = "Local\\ReCodePatchLaunchReady_" + suffix;
    const auto release_name = "Local\\ReCodePatchLaunchRelease_" + suffix;
    const std::wstring wide_ready_name{ready_name.begin(), ready_name.end()};
    const std::wstring wide_release_name{release_name.begin(), release_name.end()};
    ScopedRuntimePatchHandle ready_event{CreateEventW(nullptr, TRUE, FALSE, wide_ready_name.c_str())};
    ScopedRuntimePatchHandle release_event{CreateEventW(nullptr, TRUE, FALSE, wide_release_name.c_str())};
    ASSERT_NE(ready_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();
    ASSERT_NE(release_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();

    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto launched =
        backend.handle("debug/launch", object({{"program", executable.string()},
                                               {"arguments", strings({"--wait", ready_name, release_name})},
                                               {"runtimePatchPath", library.string()},
                                               {"operationTimeoutMs", std::int64_t{30'000}}}));
    const auto session_id = launched.at("session").at("sessionId").string();
    cleanup.track(session_id);
    const auto& load_result = launched.at("runtimeLibrary");
    EXPECT_EQ(load_result.at("sessionId").string(), session_id);
    EXPECT_EQ(load_result.at("processId").string(), launched.at("process").at("id").string());
    EXPECT_FALSE(load_result.at("alreadyLoaded").boolean());
    EXPECT_TRUE(load_result.at("initialized").boolean());
    EXPECT_EQ(load_result.at("initializerStatus").integer(), 1);
    EXPECT_FALSE(load_result.at("moduleBase").string().empty());

    // Exercise idempotent initialization while the PE entry-point thread is still held at the launch stop.
    const auto repeated = backend.handle("debug/session/library/load",
                                         object({{"sessionId", session_id}, {"libraryPath", library.string()}}));
    EXPECT_EQ(repeated.at("sessionId").string(), session_id);
    EXPECT_TRUE(repeated.at("alreadyLoaded").boolean());
    EXPECT_TRUE(repeated.at("initialized").boolean());
    EXPECT_EQ(repeated.at("initializerStatus").integer(), 2);

    // Runtime-library injection completes at an internal debugger stop; resume the target so its entry point can
    // reach the fixture barrier before the test inspects the live process.
    const auto launch_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto launch_state_name = launch_state.at("session").at("state").string();
    ASSERT_TRUE(launch_state_name == "stopped" || launch_state_name == "running") << launch_state.stringify();
    if (launch_state_name == "stopped") {
        const auto launch_continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
        ASSERT_TRUE(launch_continued.at("running").boolean());
    }
    ASSERT_EQ(WaitForSingleObject(ready_event.get(), 5'000U), WAIT_OBJECT_0)
        << "The patched launch fixture did not reach its release barrier";

    ASSERT_NE(SetEvent(release_event.get()), FALSE) << "SetEvent failed with Win32 error " << GetLastError();
    const auto exited = wait_for_runtime_patch_exit(backend, session_id, std::chrono::seconds{15});
    ASSERT_TRUE(exited.has_value()) << "The patched launch fixture did not report process exit";
    EXPECT_EQ(exited->at("exitCode").integer(), 42);
#endif
}

/// Verifies PDB source lookup, mixed EXE/DLL frames, scoped values, evaluation, and source stepping through the hook.
TEST_F(BackendServiceIntegrationTest, RuntimePatchPdbDebuggingCrossesTheInjectedModuleBoundary) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Native PDB debugger coverage requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_PATCH_DEBUGGEE_PATH};
    const std::filesystem::path library{RECODE_RUNTIME_PATCH_DLL_PATH};
    const std::filesystem::path executable_source{RECODE_RUNTIME_PATCH_DEBUGGEE_SOURCE_PATH};
    const std::filesystem::path library_source{RECODE_RUNTIME_PATCH_DLL_SOURCE_PATH};
    auto executable_pdb = executable;
    executable_pdb.replace_extension(".pdb");
    auto library_pdb = library;
    library_pdb.replace_extension(".pdb");
    if (!std::filesystem::is_regular_file(executable_pdb) || !std::filesystem::is_regular_file(library_pdb))
        GTEST_SKIP() << "Native PDB debugger coverage requires PDB output; this build has no fixture PDBs";
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;
    ASSERT_TRUE(std::filesystem::is_regular_file(library)) << library;
    ASSERT_TRUE(std::filesystem::is_regular_file(executable_source)) << executable_source;
    ASSERT_TRUE(std::filesystem::is_regular_file(library_source)) << library_source;

    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto launched = backend.handle("debug/launch", object({{"program", executable.string()},
                                                                 {"runtimePatchPath", library.string()},
                                                                 {"operationTimeoutMs", std::int64_t{30'000}}}));
    const auto session_id = launched.at("session").at("sessionId").string();
    cleanup.track(session_id);
    ASSERT_TRUE(launched.at("runtimeLibrary").at("initialized").boolean()) << launched.stringify();

    const auto modules = backend.handle("debug/session/modules", object({{"sessionId", session_id}}));
    const auto patch_module = std::ranges::find_if(modules.array(), [](const JsonValue& module) {
        return std::filesystem::path{module.at("path").string()}.filename() == "recode_runtime_patch_test_dll.dll";
    });
    ASSERT_NE(patch_module, modules.array().end()) << modules.stringify();
    const auto startup_events = backend.handle("debug/session/events", object({{"sessionId", session_id}}));
    EXPECT_TRUE(std::ranges::any_of(startup_events.array(),
                                    [&](const JsonValue& event) {
                                        const auto* module = event.find("module");
                                        return event.at("kind").string() == "moduleLoaded" && module != nullptr &&
                                               std::filesystem::path{module->at("path").string()}.filename() ==
                                                   "recode_runtime_patch_test_dll.dll";
                                    }))
        << "The injected DLL must participate in the live module lifecycle stream: " << startup_events.stringify();
    const auto dll_line = source_line_containing(library_source, "const int original_value =");
    // The second statement is past the target prologue and aggregate initialization, making its PDB scope stable.
    const auto exe_line = source_line_containing(executable_source, "volatile int result =");
    const auto dll_locations =
        backend.handle("debug/session/source/resolve", object({{"sessionId", session_id},
                                                               {"path", library_source.string()},
                                                               {"line", static_cast<std::int64_t>(dll_line)},
                                                               {"moduleBase", patch_module->at("base")}}));
    ASSERT_FALSE(dll_locations.array().empty())
        << "The patch DLL PDB did not resolve " << library_source << ':' << dll_line;
    EXPECT_EQ(native_windows_path(dll_locations.array().front().at("modulePath").string()),
              native_windows_path(library.string()));

    const auto absent_source = backend.handle(
        "debug/session/source/resolve",
        object({{"sessionId", session_id}, {"path", "missing/recode_fixture.cpp"}, {"line", std::int64_t{1}}}));
    EXPECT_TRUE(absent_source.array().empty())
        << "Unloaded or unavailable PDB source should remain pending instead of becoming a false location";

    JsonValue::Array dll_breakpoints;
    std::vector<std::string> dll_addresses;
    for (const auto& address : dll_locations.array()) {
        const auto instruction = address.at("instruction").string();
        dll_addresses.push_back(instruction);
        dll_breakpoints.push_back(object({{"address", instruction}, {"oneShot", false}}));
    }
    const auto installed =
        backend.handle("debug/session/breakpoints/set", object({{"sessionId", session_id},
                                                                {"groupId", "native-pdb:runtime-patch-dll"},
                                                                {"breakpoints", std::move(dll_breakpoints)}}));
    ASSERT_EQ(installed.array().size(), dll_addresses.size());
    ASSERT_TRUE(std::ranges::any_of(installed.array(), [](const JsonValue& breakpoint) {
        return breakpoint.at("verified").boolean();
    })) << installed.stringify();

    const auto exe_locations =
        backend.handle("debug/session/source/resolve", object({{"sessionId", session_id},
                                                               {"path", executable_source.string()},
                                                               {"line", static_cast<std::int64_t>(exe_line)}}));
    ASSERT_FALSE(exe_locations.array().empty())
        << "The executable PDB did not resolve " << executable_source << ':' << exe_line;
    JsonValue::Array exe_breakpoints;
    std::vector<std::string> exe_addresses;
    for (const auto& address : exe_locations.array()) {
        const auto instruction = address.at("instruction").string();
        exe_addresses.push_back(instruction);
        exe_breakpoints.push_back(object({{"address", instruction}, {"oneShot", false}}));
    }
    const auto exe_installed =
        backend.handle("debug/session/breakpoints/set", object({{"sessionId", session_id},
                                                                {"groupId", "native-pdb:runtime-patch-exe"},
                                                                {"breakpoints", std::move(exe_breakpoints)}}));
    ASSERT_EQ(exe_installed.array().size(), exe_addresses.size());
    ASSERT_TRUE(std::ranges::any_of(exe_installed.array(), [](const JsonValue& breakpoint) {
        return breakpoint.at("verified").boolean();
    })) << exe_installed.stringify();
    const auto symbolized_modules = backend.handle("debug/session/modules", object({{"sessionId", session_id}}));
    EXPECT_TRUE(std::ranges::all_of(symbolized_modules.array(),
                                    [&](const JsonValue& module) {
                                        const auto image_name =
                                            std::filesystem::path{module.at("path").string()}.filename();
                                        return (image_name == "recode_runtime_patch_test_dll.dll" ||
                                                image_name == "recode_runtime_patch_debuggee.exe")
                                                   ? module.at("symbolsLoaded").boolean()
                                                   : true;
                                    }))
        << "Resolving source lines must refresh the loaded EXE and DLL PDB state: " << symbolized_modules.stringify();

    const auto continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
    ASSERT_TRUE(continued.at("running").boolean()) << continued.stringify();
    std::optional<JsonValue> stopped;
    for (const auto& instruction : dll_addresses) {
        stopped = wait_for_debugger_instruction(backend, session_id, instruction, std::chrono::seconds{10});
        if (stopped)
            break;
    }
    ASSERT_TRUE(stopped.has_value()) << "The DbgEng source breakpoint in the injected DLL was not reached";

    // A breakpoint event may be consumed after its thread has exited. Use the debugger's current stopped snapshot
    // before issuing thread-bound RPCs so the test follows the live thread identity rather than stale event metadata.
    const auto stopped_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto thread_id = stopped_state.at("currentThreadId").string();
    const auto frames =
        backend.handle("debug/session/stackTrace", object({{"sessionId", session_id}, {"threadId", thread_id}}));
    const auto dll_frame = std::ranges::find_if(frames.array(), [](const JsonValue& frame) {
        return frame.at("function").string().find("runtime_patch_replacement") != std::string::npos;
    });
    ASSERT_NE(dll_frame, frames.array().end()) << frames.stringify();
    EXPECT_EQ(dll_frame->at("nativeSource").at("provider").string(), "pdb");
    EXPECT_EQ(native_windows_path(dll_frame->at("nativeSource").at("path").string()),
              native_windows_path(library_source.string()));
    const auto exe_caller = std::ranges::find_if(frames.array(), [](const JsonValue& frame) {
        return frame.at("function").string().find("wmain") != std::string::npos;
    });
    ASSERT_NE(exe_caller, frames.array().end())
        << "The native stack must preserve the EXE caller below the injected DLL frame: " << frames.stringify();
    EXPECT_EQ(exe_caller->at("nativeSource").at("provider").string(), "pdb");

    const auto dll_level = static_cast<std::int64_t>(dll_frame->at("level").integer());
    const auto arguments = backend.handle(
        "debug/session/frame/variables",
        object(
            {{"sessionId", session_id}, {"threadId", thread_id}, {"frameLevel", dll_level}, {"scope", "arguments"}}));
    const auto seed_argument = std::ranges::find_if(
        arguments.array(), [](const JsonValue& variable) { return variable.at("name").string() == "seed"; });
    ASSERT_NE(seed_argument, arguments.array().end()) << arguments.stringify();
    EXPECT_EQ(seed_argument->at("value").string(), "0n1");
    const auto locals = backend.handle(
        "debug/session/frame/variables",
        object({{"sessionId", session_id}, {"threadId", thread_id}, {"frameLevel", dll_level}, {"scope", "locals"}}));
    const auto bias = std::ranges::find_if(
        locals.array(), [](const JsonValue& variable) { return variable.at("name").string() == "patch_bias"; });
    ASSERT_NE(bias, locals.array().end()) << locals.stringify();
    EXPECT_EQ(bias->at("value").string(), "0n32");
    EXPECT_EQ(bias->at("type").string(), "int");
    const auto evaluated = backend.handle("debug/session/frame/evaluate", object({{"sessionId", session_id},
                                                                                  {"threadId", thread_id},
                                                                                  {"frameLevel", dll_level},
                                                                                  {"expression", "patch_bias"}}));
    EXPECT_EQ(evaluated.at("value").string(), "0n32");

    const auto source_step = backend.handle(
        "debug/session/step", object({{"sessionId", session_id}, {"action", "into"}, {"sourceLevel", true}}));
    EXPECT_TRUE(source_step.at("kind").string() == "stepComplete" || source_step.at("kind").string() == "breakpoint")
        << source_step.stringify();
    auto stepped_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    auto stepped_frames =
        backend.handle("debug/session/stackTrace",
                       object({{"sessionId", session_id}, {"threadId", stepped_state.at("currentThreadId")}}));
    const auto find_target_frame = [&] {
        return std::ranges::find_if(stepped_frames.array(), [](const JsonValue& frame) {
            return frame.at("function").string().find("RuntimePatchTarget") != std::string::npos;
        });
    };
    const auto is_executable_source_stop = [&] {
        const auto instruction = stepped_state.at("instructionPointer").string();
        return std::ranges::find(exe_addresses, instruction) != exe_addresses.end();
    };
    auto target_frame = find_target_frame();
    // A source step can first land in MinHook's executable trampoline; keep stepping the same selected frame until
    // DbgEng reaches the original function's PDB record or the bounded transition budget is exhausted.
    for (std::size_t attempt = 0; attempt < 8U && !is_executable_source_stop(); ++attempt) {
        const auto trampoline_step = backend.handle(
            "debug/session/step", object({{"sessionId", session_id}, {"action", "into"}, {"sourceLevel", true}}));
        EXPECT_TRUE(trampoline_step.at("kind").string() == "stepComplete" ||
                    trampoline_step.at("kind").string() == "breakpoint")
            << trampoline_step.stringify();
        stepped_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
        stepped_frames =
            backend.handle("debug/session/stackTrace",
                           object({{"sessionId", session_id}, {"threadId", stepped_state.at("currentThreadId")}}));
        target_frame = find_target_frame();
    }
    ASSERT_TRUE(is_executable_source_stop())
        << "Source Step Into must reach the EXE PDB breakpoint through the MinHook trampoline: "
        << stepped_state.stringify() << "\n"
        << stepped_frames.stringify();
    ASSERT_NE(target_frame, stepped_frames.array().end())
        << "Source Step Into must cross the MinHook trampoline into the original EXE source: "
        << stepped_frames.stringify();
    EXPECT_EQ(native_windows_path(target_frame->at("nativeSource").at("path").string()),
              native_windows_path(executable_source.string()));
    const auto target_level = static_cast<std::int64_t>(target_frame->at("level").integer());
    const auto target_arguments =
        backend.handle("debug/session/frame/variables", object({{"sessionId", session_id},
                                                                {"threadId", stepped_state.at("currentThreadId")},
                                                                {"frameLevel", target_level},
                                                                {"scope", "arguments"}}));
    EXPECT_TRUE(std::ranges::any_of(target_arguments.array(), [](const JsonValue& variable) {
        return variable.at("name").string() == "seed" && variable.at("value").string() == "0n1";
    })) << target_arguments.stringify();

    const auto next_source_step = backend.handle(
        "debug/session/step", object({{"sessionId", session_id}, {"action", "over"}, {"sourceLevel", true}}));
    EXPECT_EQ(next_source_step.at("kind").string(), "stepComplete") << next_source_step.stringify();
    const auto next_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto target_locals =
        backend.handle("debug/session/frame/variables", object({{"sessionId", session_id},
                                                                {"threadId", next_state.at("currentThreadId")},
                                                                {"frameLevel", target_level},
                                                                {"scope", "locals"}}));
    const auto details = std::ranges::find_if(
        target_locals.array(), [](const JsonValue& variable) { return variable.at("name").string() == "details"; });
    ASSERT_NE(details, target_locals.array().end()) << target_locals.stringify();
    // DbgEng reports a type-derived estimate until the symbol is expanded; the child RPC below checks exact members.
    EXPECT_GE(details->at("childCount").integer(), 2);
    const auto children =
        backend.handle("debug/session/frame/variables", object({{"sessionId", session_id},
                                                                {"threadId", next_state.at("currentThreadId")},
                                                                {"frameLevel", target_level},
                                                                {"scope", "children"},
                                                                {"expression", "details"}}));
    EXPECT_TRUE(std::ranges::any_of(children.array(), [](const JsonValue& variable) {
        return variable.at("name").string().find("input") != std::string::npos &&
               variable.at("value").string() == "0n1";
    })) << children.stringify();
    EXPECT_TRUE(std::ranges::any_of(children.array(), [](const JsonValue& variable) {
        return variable.at("name").string().find("increment") != std::string::npos &&
               variable.at("value").string() == "0n9";
    })) << children.stringify();
    const auto nested_expression =
        backend.handle("debug/session/frame/evaluate", object({{"sessionId", session_id},
                                                               {"threadId", next_state.at("currentThreadId")},
                                                               {"frameLevel", target_level},
                                                               {"expression", "details.input + details.increment"}}));
    EXPECT_EQ(nested_expression.at("value").string(), "0n10");

    const auto stepped_out =
        backend.handle("debug/session/step", object({{"sessionId", session_id}, {"action", "out"}}));
    EXPECT_EQ(stepped_out.at("kind").string(), "stepComplete") << stepped_out.stringify();
    const auto returned_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto returned_frames =
        backend.handle("debug/session/stackTrace",
                       object({{"sessionId", session_id}, {"threadId", returned_state.at("currentThreadId")}}));
    EXPECT_TRUE(std::ranges::any_of(returned_frames.array(),
                                    [](const JsonValue& frame) {
                                        return frame.at("function").string().find("runtime_patch_replacement") !=
                                                   std::string::npos &&
                                               frame.find("nativeSource") != nullptr;
                                    }))
        << "Step Out from the original EXE must return to the injected DLL replacement: "
        << returned_frames.stringify();
    const auto dll_step_over = backend.handle(
        "debug/session/step", object({{"sessionId", session_id}, {"action", "over"}, {"sourceLevel", true}}));
    EXPECT_EQ(dll_step_over.at("kind").string(), "stepComplete") << dll_step_over.stringify();
    const auto after_dll_step = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto after_dll_frames =
        backend.handle("debug/session/stackTrace",
                       object({{"sessionId", session_id}, {"threadId", after_dll_step.at("currentThreadId")}}));
    const auto active_dll_frame = std::ranges::find_if(after_dll_frames.array(), [](const JsonValue& frame) {
        return frame.at("function").string().find("runtime_patch_replacement") != std::string::npos;
    });
    ASSERT_NE(active_dll_frame, after_dll_frames.array().end()) << after_dll_frames.stringify();
    EXPECT_EQ(active_dll_frame->at("nativeSource").at("provider").string(), "pdb");
    const auto dll_stepped_out =
        backend.handle("debug/session/step", object({{"sessionId", session_id}, {"action", "out"}}));
    EXPECT_EQ(dll_stepped_out.at("kind").string(), "stepComplete") << dll_stepped_out.stringify();
    const auto exe_return_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto exe_return_frames =
        backend.handle("debug/session/stackTrace",
                       object({{"sessionId", session_id}, {"threadId", exe_return_state.at("currentThreadId")}}));
    EXPECT_TRUE(std::ranges::any_of(exe_return_frames.array(),
                                    [](const JsonValue& frame) {
                                        return frame.at("function").string().find("wmain") != std::string::npos &&
                                               frame.find("nativeSource") != nullptr;
                                    }))
        << "Step Out from the injected DLL must return to the executable caller: " << exe_return_frames.stringify();
#endif
}

/// Verifies launch-time auto-injection hooks the real analyzer fixture and writes the replacement's marker file.
TEST_F(BackendServiceIntegrationTest, RuntimePatchLaunchInjectsAnalyzerHookAndWritesMarker) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Runtime patch injection requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_RPC_FIXTURE_PATH};
    const std::filesystem::path library{RECODE_RUNTIME_PATCH_ANALYZER_DLL_PATH};
    // CMake supplies MinHook's configuration-specific runtime path because Debug and optimized builds use different DLL names.
    const std::filesystem::path minhook_runtime{RECODE_RUNTIME_PATCH_MINHOOK_RUNTIME_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;
    ASSERT_TRUE(std::filesystem::is_regular_file(library)) << library;
    ASSERT_TRUE(std::filesystem::is_regular_file(minhook_runtime)) << minhook_runtime;

    // The PE fixture lives in a dedicated fixtures folder, so stage MinHook beside it for Windows import resolution.
    std::error_code copy_error;
    const auto fixture_minhook = executable.parent_path() / minhook_runtime.filename();
    std::filesystem::copy_file(minhook_runtime, fixture_minhook, std::filesystem::copy_options::overwrite_existing,
                               copy_error);
    ASSERT_FALSE(copy_error) << "Unable to stage the patch DLL's MinHook dependency: " << copy_error.message();

    const auto suffix = std::to_string(GetCurrentProcessId()) + "_" + std::to_string(GetTickCount64());
    ScopedRuntimePatchDirectory output_directory{std::filesystem::temp_directory_path() /
                                                 ("recode-runtime-patch-analyzer-" + suffix)};
    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto launched = backend.handle("debug/launch", object({{"program", executable.string()},
                                                                 {"workingDirectory", output_directory.path().string()},
                                                                 {"runtimePatchPath", library.string()},
                                                                 {"operationTimeoutMs", std::int64_t{30'000}}}));
    const auto session_id = launched.at("session").at("sessionId").string();
    cleanup.track(session_id);
    ASSERT_NE(launched.find("runtimeLibrary"), nullptr);
    const auto& loaded = launched.at("runtimeLibrary");
    EXPECT_EQ(loaded.at("sessionId").string(), session_id);
    EXPECT_EQ(loaded.at("processId").string(), launched.at("process").at("id").string());
    EXPECT_FALSE(loaded.at("alreadyLoaded").boolean());
    EXPECT_TRUE(loaded.at("initialized").boolean());
    EXPECT_EQ(loaded.at("initializerStatus").integer(), 1);
    EXPECT_FALSE(loaded.at("moduleBase").string().empty());

    // Launch injection leaves the debuggee stopped after initialization, so continue only when it has not exited.
    const auto state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto state_name = state.at("session").at("state").string();
    ASSERT_TRUE(state_name == "stopped" || state_name == "running" || state_name == "exited") << state.stringify();
    if (state_name == "stopped") {
        const auto continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
        ASSERT_TRUE(continued.at("running").boolean());
    }
    const auto marker_path = output_directory.path() / "ReCodeRuntimePatch_filler_engine_a.txt";
    constexpr std::string_view expected_marker_text{"hello world\r\n"};
    if (!wait_for_runtime_patch_marker(marker_path, expected_marker_text.size(), std::chrono::seconds{30})) {
        // Preserve the final debugger state and queued native events so suite-only launch failures are diagnosable.
        const auto final_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
        const auto final_events = backend.handle("debug/session/events", object({{"sessionId", session_id}}));
        ADD_FAILURE() << "The replacement did not create its marker file: " << marker_path
                      << "; final debugger state: " << final_state.stringify()
                      << "; retained events: " << final_events.stringify();
        return;
    }
    std::ifstream marker_file(marker_path, std::ios::binary);
    ASSERT_TRUE(marker_file) << "Unable to open the hook marker file: " << marker_path;
    std::ostringstream marker_text;
    marker_text << marker_file.rdbuf();
    EXPECT_EQ(marker_text.str(), expected_marker_text);
#endif
}

/// Verifies attach injection lets an existing waiter release its loader lock and return through the installed hook.
TEST_F(BackendServiceIntegrationTest, RuntimePatchLoadsIntoAnAttachedTarget) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Runtime patch injection requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_PATCH_DEBUGGEE_PATH};
    const std::filesystem::path library{RECODE_RUNTIME_PATCH_DLL_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;
    ASSERT_TRUE(std::filesystem::is_regular_file(library)) << library;

    const auto suffix = std::to_wstring(GetCurrentProcessId()) + L"_" + std::to_wstring(GetTickCount64());
    const auto ready_name = L"Local\\ReCodePatchReady_" + suffix;
    const auto release_name = L"Local\\ReCodePatchRelease_" + suffix;
    ScopedRuntimePatchHandle ready_event{CreateEventW(nullptr, TRUE, FALSE, ready_name.c_str())};
    ScopedRuntimePatchHandle release_event{CreateEventW(nullptr, TRUE, FALSE, release_name.c_str())};
    ASSERT_NE(ready_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();
    ASSERT_NE(release_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    ScopedRuntimePatchProcess process;
    std::wstring command_line =
        L"\"" + executable.native() + L"\" --wait \"" + ready_name + L"\" \"" + release_name + L"\"";
    std::vector<wchar_t> mutable_command(command_line.begin(), command_line.end());
    mutable_command.push_back(L'\0');
    ASSERT_NE(CreateProcessW(executable.c_str(), mutable_command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr,
                             &startup, process.put()),
              FALSE)
        << "CreateProcessW failed with Win32 error " << GetLastError();
    ASSERT_EQ(WaitForSingleObject(ready_event.get(), 10'000U), WAIT_OBJECT_0)
        << "The attach fixture did not reach its release barrier";

    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto attached =
        backend.handle("debug/attach", object({{"processId", std::to_string(process.get().dwProcessId)},
                                               {"runtimePatchPath", library.string()},
                                               {"operationTimeoutMs", std::int64_t{30'000}}}));
    const auto session_id = attached.at("session").at("sessionId").string();
    cleanup.track(session_id, "detach");
    const auto& load_result = attached.at("runtimeLibrary");
    EXPECT_EQ(load_result.at("sessionId").string(), session_id);
    EXPECT_EQ(load_result.at("processId").string(), std::to_string(process.get().dwProcessId));
    EXPECT_FALSE(load_result.at("alreadyLoaded").boolean());
    EXPECT_TRUE(load_result.at("initialized").boolean());
    EXPECT_EQ(load_result.at("initializerStatus").integer(), 1);

    ASSERT_NE(SetEvent(release_event.get()), FALSE) << "SetEvent failed with Win32 error " << GetLastError();
    const auto continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
    ASSERT_TRUE(continued.at("running").boolean());
    const auto exited = wait_for_runtime_patch_exit(backend, session_id, std::chrono::seconds{15});
    ASSERT_TRUE(exited.has_value()) << "The patched attach fixture did not report process exit";
    EXPECT_EQ(exited->at("exitCode").integer(), 42);
    const auto closed =
        backend.handle("debug/session/close", object({{"sessionId", session_id}, {"action", "detach"}}));
    EXPECT_TRUE(closed.at("closed").boolean());
    ASSERT_EQ(WaitForSingleObject(process.get().hProcess, 5'000U), WAIT_OBJECT_0);

    DWORD exit_code{};
    ASSERT_NE(GetExitCodeProcess(process.get().hProcess, &exit_code), FALSE)
        << "GetExitCodeProcess failed with Win32 error " << GetLastError();
    EXPECT_EQ(exit_code, 42U);
#endif
}
} // namespace
} // namespace recode::runtime::rpc::tests
