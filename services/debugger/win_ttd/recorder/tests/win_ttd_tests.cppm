// Module Purpose: Verifies TTD command translation, sidecar retention, process inventory, and provider errors.
// Most tests use portable paths and injected choices so they remain independent of an installed TTD.exe.
module;

#include <gtest/gtest.h>

export module recode.service.debugger.win_ttd.recorder.tests;

import std;
import recode.core;
import recode.service.debugger.win_ttd.recorder;

namespace recorder = recode::services::debugger::win_ttd::recorder;
namespace trace = recode::core::trace_recording;

/// Creates a representative launch request whose arguments exercise Windows quoting rules.
[[nodiscard]] trace::RecordingRequest launch_request() {
    trace::RecordingRequest request;
    request.target = trace::LaunchTarget{
        .executable = L"C:\\Program Files\\Target\\game.exe",
        .arguments = {"--name", "value with spaces", "quote\"inside"},
    };
    request.output_trace = L"C:\\traces\\run01.run";
    return request;
}

/// Verifies launch mode follows every TTD option and keeps program arguments as separate quoted values.
TEST(WinTtdRecorder, BuildsSafeLaunchArgumentsWithoutAcceptingTheLicense) {
    auto request = launch_request();
    const auto arguments = recorder::WinTtdRecorder::build_arguments(request, L"Local\\test-init");
    const auto mode = std::ranges::find(arguments, L"-launch");
    ASSERT_NE(mode, arguments.end());
    EXPECT_EQ(*(mode + 1), L"C:\\Program Files\\Target\\game.exe");
    EXPECT_EQ(*(mode + 2), L"--name");
    EXPECT_EQ(*(mode + 3), L"value with spaces");
    EXPECT_EQ(*(mode + 4), L"quote\"inside");
    EXPECT_EQ(std::ranges::find(arguments, L"-accepteula"), arguments.end());
    EXPECT_NE(std::ranges::find(arguments, L"-onInitCompleteEvent"), arguments.end());
    const auto command = recorder::WinTtdRecorder::build_command_line(request, L"C:\\Tools\\TTD.exe");
    EXPECT_NE(command.find(L"\"value with spaces\""), std::wstring::npos);
    EXPECT_NE(command.find(L"\"quote\\\"inside\""), std::wstring::npos);
}

/// Verifies attach mode passes the PID and never appends a launch target or its arguments.
TEST(WinTtdRecorder, BuildsAttachArguments) {
    trace::RecordingRequest request;
    request.target = trace::AttachTarget{.process_id = 21440};
    request.output_trace = L"C:\\traces\\attach.run";
    const auto arguments = recorder::WinTtdRecorder::build_arguments(request, L"Local\\attach-init");
    const auto mode = std::ranges::find(arguments, L"-attach");
    ASSERT_NE(mode, arguments.end());
    EXPECT_EQ(*(mode + 1), L"21440");
    EXPECT_EQ(std::ranges::find(arguments, L"-launch"), arguments.end());
}

/// Verifies generic rolling capture and maximum size map to TTD's ring and integer-megabyte options.
TEST(WinTtdRecorder, MapsRollingBufferAndMaximumFileSize) {
    auto request = launch_request();
    request.retention_mode = trace::RetentionMode::rolling;
    request.maximum_file_size_bytes = 2048ULL * 1024ULL * 1024ULL;
    const auto arguments = recorder::WinTtdRecorder::build_arguments(request, L"Local\\ring-init");
    EXPECT_NE(std::ranges::find(arguments, L"-ring"), arguments.end());
    const auto maximum = std::ranges::find(arguments, L"-maxFile");
    ASSERT_NE(maximum, arguments.end());
    EXPECT_EQ(*(maximum + 1), L"2048");
}

/// Verifies child recording, repeated module filters, replay CPU compatibility, and virtual CPU count map
/// independently.
TEST(WinTtdRecorder, MapsSupportedProviderSettings) {
    auto request = launch_request();
    request.record_children = true;
    request.module_filters = {"game.exe", "engine.dll"};
    request.provider_configuration = {{"replayCpuSupport", "IntelAvx2Required"}, {"numVCpu", "55"}};
    const auto arguments = recorder::WinTtdRecorder::build_arguments(request, L"Local\\settings-init");
    EXPECT_NE(std::ranges::find(arguments, L"-children"), arguments.end());
    EXPECT_EQ(std::ranges::count(arguments, L"-module"), 2);
    const auto replay = std::ranges::find(arguments, L"-replayCpuSupport");
    ASSERT_NE(replay, arguments.end());
    EXPECT_EQ(*(replay + 1), L"IntelAvx2Required");
    const auto vcpu = std::ranges::find(arguments, L"-numVCpu");
    ASSERT_NE(vcpu, arguments.end());
    EXPECT_EQ(*(vcpu + 1), L"55");
}

/// Verifies an explicitly chosen TTD executable bypasses PATH resolution and remains the exact selected path.
TEST(WinTtdRecorder, UsesCustomExecutableExactly) {
    const auto directory = std::filesystem::temp_directory_path() / "recode-ttd-provider-test";
    std::filesystem::create_directories(directory);
    const auto executable = directory / "TTD.exe";
    std::ofstream{executable} << "test executable placeholder";
    trace::ProviderConfiguration configuration{{"executablePath", executable.string()}};
    bool resolver_called = false;
    auto resolved = recorder::WinTtdRecorder::resolve_executable_for(
        configuration, [&](std::wstring_view) -> std::optional<std::wstring> {
            resolver_called = true;
            return L"C:\\PATH\\TTD.exe";
        });
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    ASSERT_TRUE(resolved) << resolved.error().message;
    EXPECT_FALSE(resolver_called);
    EXPECT_EQ(*resolved, executable.wstring());
}

/// Verifies the provider falls back to the supplied PATH resolver when no custom executable is configured.
TEST(WinTtdRecorder, FallsBackToSystemPath) {
#ifdef _WIN32
    char* previous = nullptr;
    size_t previous_length = 0;
    _dupenv_s(&previous, &previous_length, "TTD_EXE");
    _putenv_s("TTD_EXE", "");
#endif
    bool requested_default = false;
    auto resolved = recorder::WinTtdRecorder::resolve_executable_for(
        {}, [&](std::wstring_view name) -> std::optional<std::wstring> {
            requested_default = name == L"TTD.exe";
            return L"C:\\Installed\\TTD.exe";
        });
#ifdef _WIN32
    if (previous != nullptr)
        _putenv_s("TTD_EXE", previous);
    else
        _putenv_s("TTD_EXE", "");
    free(previous);
#endif
    ASSERT_TRUE(resolved) << resolved.error().message;
    EXPECT_TRUE(requested_default);
    EXPECT_EQ(*resolved, L"C:\\Installed\\TTD.exe");
}

/// Verifies custom executable selection rejects a missing file without consulting PATH.
TEST(WinTtdRecorder, RejectsInvalidCustomExecutable) {
    trace::ProviderConfiguration configuration{{"executablePath", "C:/missing/TTD.exe"}};
    auto resolved = recorder::WinTtdRecorder::resolve_executable_for(
        configuration, [](std::wstring_view) -> std::optional<std::wstring> { return L"C:\\PATH\\TTD.exe"; });
    ASSERT_FALSE(resolved);
    EXPECT_EQ(resolved.error().code, recode::core::DiagnosticCode::invalid_argument);
}

/// Verifies providers publish declarative setting choices rather than requiring frontend TTD branches.
TEST(WinTtdRecorder, PublishesGenericCapabilityMetadata) {
    recorder::WinTtdRecorder recorder_instance;
    const auto metadata = recorder_instance.metadata();
    const auto replay = std::ranges::find(metadata.capabilities, "replayCpuSupport", &trace::ProviderCapability::id);
    ASSERT_NE(replay, metadata.capabilities.end());
    EXPECT_EQ(replay->input_kind, trace::CapabilityInputKind::choice);
    EXPECT_EQ(replay->choices.size(), 5U);
    const auto duration = std::ranges::find(metadata.capabilities, "maximumDuration", &trace::ProviderCapability::id);
    ASSERT_NE(duration, metadata.capabilities.end());
    EXPECT_EQ(duration->support, trace::CapabilitySupport::emulated);
}

/// Verifies PID zero is excluded because Windows assigns it to the non-attachable System Idle Process.
/// The exact positive-ID predicate protects the process DTO from a single malformed inventory row.
TEST(WinTtdRecorder, ExcludesSystemIdleProcessFromAttachCandidates) {
    EXPECT_FALSE(recorder::detail::is_attachable_process_id(0));
    EXPECT_TRUE(recorder::detail::is_attachable_process_id(1));
}

/// Verifies native process discovery returns only positive PIDs on supported Windows hosts.
/// A complete inventory can be validated without launching TTD because enumeration is read-only.
TEST(WinTtdRecorder, NativeProcessInventoryContainsOnlyAttachableIds) {
#ifndef _WIN32
    GTEST_SKIP() << "Windows process discovery is unavailable on this platform.";
#else
    recorder::WinTtdRecorder recorder_instance;
    const auto processes = recorder_instance.processes();
    ASSERT_TRUE(processes);
    ASSERT_FALSE(processes->empty());
    for (const auto& process : *processes)
        EXPECT_GT(process.process_id, 0U);
#endif
}

/// Verifies an unrequested TTD `.out` sidecar is removed after recorder execution leaves scope.
/// TTD writes the log itself, so the backend guard must remove it without changing trace creation.
TEST(WinTtdRecorder, RemovesUnrequestedDiagnosticLog) {
    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto directory =
        std::filesystem::temp_directory_path() / ("recode-ttd-log-cleanup-" + std::to_string(suffix));
    std::filesystem::create_directories(directory);
    const auto trace_path = directory / "capture.run";
    const auto log_path = recorder::detail::diagnostic_log_path(trace_path);
    std::ofstream{log_path} << "TTD diagnostic";
    recorder::detail::DiagnosticLogCleanup cleanup{trace_path, false};
    const auto cleaned = cleanup.cleanup();
    ASSERT_TRUE(cleaned);
    EXPECT_FALSE(std::filesystem::exists(log_path));
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
}

/// Verifies an explicitly retained TTD `.out` sidecar remains available beside the replayable trace.
TEST(WinTtdRecorder, PreservesRequestedDiagnosticLog) {
    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto directory = std::filesystem::temp_directory_path() / ("recode-ttd-log-retain-" + std::to_string(suffix));
    std::filesystem::create_directories(directory);
    const auto trace_path = directory / "capture.run";
    const auto log_path = recorder::detail::diagnostic_log_path(trace_path);
    std::ofstream{log_path} << "TTD diagnostic";
    recorder::detail::DiagnosticLogCleanup cleanup{trace_path, true};
    const auto cleaned = cleanup.cleanup();
    ASSERT_TRUE(cleaned);
    EXPECT_TRUE(std::filesystem::is_regular_file(log_path));
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
}

/// Verifies child-trace reporting excludes files that were already in the output catalog before capture.
TEST(WinTtdRecorder, ReportsOnlyNewChildTraceFiles) {
    const auto directory = std::filesystem::temp_directory_path() / "recode-ttd-child-catalog-test";
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    std::filesystem::create_directories(directory);
    const auto parent = directory / "parent.run";
    const auto preexisting = directory / "earlier.run";
    std::ofstream{parent} << "parent";
    std::ofstream{preexisting} << "older trace";
    const auto before = recorder::WinTtdRecorder::existing_trace_paths(directory);
    ASSERT_TRUE(before) << before.error().message;
    const auto child = directory / "child.run";
    std::ofstream{child} << "child";

    const auto children = recorder::WinTtdRecorder::new_child_traces(parent, *before);
    std::filesystem::remove_all(directory, cleanup_error);
    ASSERT_EQ(children.size(), 1U);
    EXPECT_EQ(children.front().filename(), child.filename());
}

/// Verifies non-Windows builds reject recording cleanly while preserving portable command translation tests.
TEST(WinTtdRecorder, ReportsUnsupportedPlatformWhenRecording) {
#ifndef _WIN32
    recorder::WinTtdRecorder recorder_instance;
    auto task = recorder_instance.record(launch_request(), {}, {});
    const auto result = task.get();
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, recode::core::DiagnosticCode::unsupported);
#else
    GTEST_SKIP() << "This test verifies non-Windows provider behavior.";
#endif
}

/// Records an explicitly opted-in executable and checks that TTD produces the requested replay artifact.
TEST(WinTtdRecorder, RecordsProvidedProgram) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Windows TTD recording requires Windows.";
#else
    const char* program_name = std::getenv("TTD_TEST_PROGRAM");
    if (program_name == nullptr || *program_name == '\0')
        GTEST_SKIP() << "Set TTD_TEST_PROGRAM to run the real TTD integration test.";
    const auto output = std::filesystem::temp_directory_path() / "recode-ttd-recorder-test.run";
    std::error_code cleanup_error;
    std::filesystem::remove(output, cleanup_error);
    auto recorder_service = recorder::create_win_ttd_recorder();
    ASSERT_TRUE(recorder_service) << recorder_service.error().message;
    trace::RecordingRequest request;
    trace::LaunchTarget launch_target{.executable = std::filesystem::path(program_name)};
    if (const char* auto_exit = std::getenv("TTD_TEST_AUTO_EXIT");
        auto_exit != nullptr && std::string_view{auto_exit} == "1") {
        // Finite fixture recording must pass the mode the debuggee itself recognizes; an environment variable alone
        // cannot change a launched process's argv.
        launch_target.arguments.emplace_back("--auto-exit");
    }
    request.target = std::move(launch_target);
    request.output_directory = output.parent_path();
    request.output_trace = output;
    request.trace_name = output.stem().string();
    const auto start = std::chrono::steady_clock::now();
    auto result = (*recorder_service)->record(std::move(request), {}, {}).get();
    const auto elapsed =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
    ASSERT_TRUE(result) << result.error().message;
    ASSERT_TRUE(result->completed) << result->diagnostic;
    EXPECT_TRUE(std::filesystem::is_regular_file(result->trace));
    std::cout << "recording_wall_ms=" << elapsed.count() << '\n';
    if (std::getenv("TTD_KEEP_TRACE") == nullptr)
        std::filesystem::remove(output, cleanup_error);
#endif
}
