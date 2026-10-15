// Module purpose: Owns the process and primary thread handles returned by runtime-patch attach fixtures.
// The declarations here are test-only collaborators imported by focused RPC integration scenarios.
module;
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.integration_runtime_patch_process;

import std;

#ifdef _WIN32
export namespace recode::runtime::rpc::tests {
/// Owns process and initial-thread handles returned by CreateProcessW during attach injection coverage.
class ScopedRuntimePatchProcess final {
public:
    /// Provides stable zero-initialized storage for CreateProcessW output.
    ScopedRuntimePatchProcess() = default;

    /// Closes the target process and initial-thread handles after assertions and backend cleanup complete.
    ~ScopedRuntimePatchProcess() {
        if (information_.hThread != nullptr)
            CloseHandle(information_.hThread);
        if (information_.hProcess != nullptr)
            CloseHandle(information_.hProcess);
    }

    /// Prevents copying native process ownership into another test helper.
    ScopedRuntimePatchProcess(const ScopedRuntimePatchProcess&) = delete;

    /// Prevents assigning over handles owned by this process helper.
    ScopedRuntimePatchProcess& operator=(const ScopedRuntimePatchProcess&) = delete;

    /// Returns writable PROCESS_INFORMATION storage for CreateProcessW.
    [[nodiscard]] PROCESS_INFORMATION* put() noexcept {
        return &information_;
    }

    /// Returns a read-only process snapshot for waits and exit-code assertions.
    [[nodiscard]] const PROCESS_INFORMATION& get() const noexcept {
        return information_;
    }

private:
    PROCESS_INFORMATION information_{};
};
} // namespace recode::runtime::rpc::tests
#endif
