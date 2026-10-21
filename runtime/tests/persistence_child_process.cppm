// Module purpose: Owns the bounded Win32 child-process harness and deterministic crash inputs shared by runtime tests.
// Persistence recovery and durable queue tests use it to exercise process termination and independent SQLite owners.
module;

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#endif

export module recode.runtime.tests.persistence_child_process;

import recode.core;
import std;

export namespace recode::runtime::tests {
#ifdef _WIN32
/// Captures the deterministic outcome of launching a child copy of this test executable.
struct ChildProcessOutcome final {
    /// Whether CreateProcessW returned a live process and thread handle pair.
    bool launched{};
    /// Whether the bounded wait expired before the child exited.
    bool timed_out{};
    /// Exit code observed after the child process terminated.
    DWORD exit_code{};
    /// Win32 error captured at the first failed process API call, or zero on success.
    DWORD win32_error{};
};

/// Starts one filtered copy of the runtime test executable and waits for its bounded completion.
/// @param executable Absolute path of the test binary to relaunch.
/// @param argument_tail Quoted command-line arguments placed after the executable name.
/// @param working_directory Isolated directory shared with the child for its manifest and SQLite fixture.
/// @param timeout Maximum child lifetime before the helper terminates it and reports a timeout.
/// @return Launch, timeout, exit-code, or Win32 failure details without leaking process handles.
[[nodiscard]] ChildProcessOutcome run_runtime_test_child(const std::filesystem::path& executable,
                                                         std::wstring_view argument_tail,
                                                         const std::filesystem::path& working_directory,
                                                         std::chrono::milliseconds timeout) {
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    const auto executable_text = executable.wstring();
    std::wstring command_line = L"\"" + executable_text + L"\"";
    if (!argument_tail.empty()) {
        command_line.push_back(L' ');
        command_line.append(argument_tail);
    }
    std::vector<wchar_t> mutable_command{command_line.begin(), command_line.end()};
    mutable_command.push_back(L'\0');

    if (CreateProcessW(executable_text.c_str(), mutable_command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                       nullptr, working_directory.c_str(), &startup, &process) == FALSE)
        return ChildProcessOutcome{false, false, 0U, GetLastError()};

    const auto bounded_timeout = static_cast<DWORD>(std::clamp<std::int64_t>(timeout.count(), 1,
                                                                            INFINITE - 1LL));
    const auto wait_result = WaitForSingleObject(process.hProcess, bounded_timeout);
    if (wait_result == WAIT_TIMEOUT) {
        // A bounded fixture must not leave a stuck child holding the shared project directory open.
        static_cast<void>(TerminateProcess(process.hProcess, 87U));
        static_cast<void>(WaitForSingleObject(process.hProcess, 5'000U));
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return ChildProcessOutcome{true, true, 0U, 0U};
    }
    if (wait_result != WAIT_OBJECT_0) {
        // A failed wait gives no safe success result, so terminate the child before releasing its handles.
        const auto error = GetLastError();
        static_cast<void>(TerminateProcess(process.hProcess, 87U));
        static_cast<void>(WaitForSingleObject(process.hProcess, 5'000U));
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return ChildProcessOutcome{true, false, 0U, error};
    }

    DWORD exit_code{};
    const auto exit_code_read = GetExitCodeProcess(process.hProcess, &exit_code);
    // Preserve GetExitCodeProcess's error before closing handles can change the thread's last-error value.
    const auto error = exit_code_read == FALSE ? GetLastError() : 0U;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return ChildProcessOutcome{true, false, exit_code, error};
}

/// Starts the persistence-crash GoogleTest case in a child process and waits for its bounded exit result.
/// @param executable Absolute path of the currently running runtime test binary.
/// @param working_directory Directory containing the parent's baseline event log and selected fault marker.
/// @return Launch, timeout, exit-code, or Win32 failure details without leaking process handles.
[[nodiscard]] ChildProcessOutcome run_persistence_crash_child(const std::filesystem::path& executable,
                                                              const std::filesystem::path& working_directory) {
    constexpr auto child_arguments =
        std::wstring_view{L"--gtest_filter=RuntimePersistenceCrash.ChildTerminatesAtInjectedBoundary"};
    return run_runtime_test_child(executable, child_arguments, working_directory, std::chrono::seconds{15});
}

/// Reads the absolute executable path needed to relaunch this GoogleTest binary on Windows.
/// @return Current runtime test executable path, or the Win32 error encountered while resolving it.
[[nodiscard]] std::expected<std::filesystem::path, DWORD> current_test_executable_path() {
    std::array<wchar_t, 32'768U> path{};
    const auto length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    // Reject truncation instead of launching a different path assembled from an incomplete executable name.
    if (length == 0U || length >= path.size())
        return std::unexpected(GetLastError());
    return std::filesystem::path{std::wstring_view{path.data(), length}};
}

/// Creates the stable pre-crash event used to prove older committed history survives child termination.
/// @return Baseline event draft with a fixed aggregate and idempotency identity.
[[nodiscard]] core::events::EventDraft event_log_crash_baseline() {
    return core::events::EventDraft{core::ProjectId{"event-log-process-crash-project"},
                                    "test",
                                    "baseline",
                                    "TestStateChanged",
                                    1,
                                    core::CorrelationId{"event-log-process-crash-correlation"},
                                    std::nullopt,
                                    "test",
                                    "baseline-key",
                                    "value=baseline;"};
}

/// Creates the unchanged two-event command retried after one or more child-process crashes.
/// @return Stable ordered batch whose event identities must be allocated only after recovery succeeds.
[[nodiscard]] std::array<core::events::EventDraft, 2> event_log_crash_batch() {
    const core::ProjectId project{"event-log-process-crash-project"};
    const core::CorrelationId correlation{"event-log-process-crash-correlation"};
    return {core::events::EventDraft{project, "test", "first", "TestStateChanged", 1, correlation, std::nullopt, "test",
                                     "first-key", "value=first;"},
            core::events::EventDraft{project, "test", "second", "TestStateChanged", 1, correlation, std::nullopt,
                                     "test", "second-key", "value=second;"}};
}

/// Creates a retained-payload event used to terminate a child between blob publication and event-log append.
/// @return Stable event draft whose 4 KiB payload must be externalized by the test's small inline threshold.
[[nodiscard]] core::events::EventDraft retained_blob_process_crash_draft() {
    std::string payload(4096U, 'B');
    payload[17U] = '\0';
    payload[2048U] = ';';
    return core::events::EventDraft{core::ProjectId{"event-log-process-crash-project"},
                                    "runtime_test",
                                    "retained-payload",
                                    "RetainedPayloadCrashPublished",
                                    1,
                                    core::CorrelationId{"event-log-process-crash-correlation"},
                                    std::nullopt,
                                    "test",
                                    "retained-crash-key",
                                    std::move(payload)};
}
#endif
} // namespace recode::runtime::tests
