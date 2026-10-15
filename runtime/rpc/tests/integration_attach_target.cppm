// Module purpose: Starts and owns an independent Windows process for safe live debugger attach scenarios.
// The declarations here are test-only collaborators imported by focused RPC integration scenarios.
module;
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.integration_attach_target;

import std;

#ifdef _WIN32
export namespace recode::runtime::rpc::tests {
/// Starts and owns an independent long-running process so the RPC attach path can be tested safely.
class AttachTarget final {
public:
    /// Creates the requested target without inheriting handles from the test runner.
    /// @param executable The executable input used by attach target.
    explicit AttachTarget(const std::filesystem::path& executable) {
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        const auto executable_text = executable.wstring();
        std::wstring command_line{L"\""};
        command_line.append(executable_text);
        command_line.push_back(L'\"');
        std::vector<wchar_t> mutable_command{command_line.begin(), command_line.end()};
        mutable_command.push_back(L'\0');
        if (!CreateProcessW(executable.c_str(), mutable_command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                            nullptr, executable.parent_path().c_str(), &startup, &process_))
            throw std::runtime_error("Unable to start attach fixture; Win32 error " + std::to_string(GetLastError()));
    }

    /// Terminates the fixture if needed and closes the process/thread handles.
    ~AttachTarget() {
        if (process_.hProcess != nullptr) {
            if (WaitForSingleObject(process_.hProcess, 0U) == WAIT_TIMEOUT) {
                static_cast<void>(TerminateProcess(process_.hProcess, 0U));
                static_cast<void>(WaitForSingleObject(process_.hProcess, 5'000U));
            }
            CloseHandle(process_.hProcess);
        }
        if (process_.hThread != nullptr)
            CloseHandle(process_.hThread);
    }

    /// Returns the process ID in the opaque decimal representation accepted by the debugger RPC API.
    [[nodiscard]] std::string process_id() const {
        return std::to_string(process_.dwProcessId);
    }

    /// Reports whether the independent attach fixture remains alive after a debugger detach.
    [[nodiscard]] bool is_running() const noexcept {
        return process_.hProcess != nullptr && WaitForSingleObject(process_.hProcess, 0U) == WAIT_TIMEOUT;
    }

private:
    /// Windows process and primary-thread handles retained for attach-target test cleanup.
    PROCESS_INFORMATION process_{};
};

/// Waits briefly for the asynchronous debugger publisher to deliver the requested event count.
/// @param count Atomic count of notifications observed so far.
/// @param expected Minimum notification count required before returning.
/// @param timeout Maximum wait duration.
/// @return True when the count reaches expected before the deadline; otherwise false.
[[nodiscard]] bool wait_for_debug_notifications(const std::atomic_size_t& count, std::size_t expected,
                                                std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (count.load(std::memory_order_acquire) < expected && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds{10});
    return count.load(std::memory_order_acquire) >= expected;
}
} // namespace recode::runtime::rpc::tests
#endif
