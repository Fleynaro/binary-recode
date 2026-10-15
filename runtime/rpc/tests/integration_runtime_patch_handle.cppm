// Module purpose: Owns one Windows kernel handle for runtime-patch process synchronization scenarios.
// The declarations here are test-only collaborators imported by focused RPC integration scenarios.
module;
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.integration_runtime_patch_handle;

import std;

#ifdef _WIN32
export namespace recode::runtime::rpc::tests {
/// Owns one Windows kernel handle used by the runtime-patch process synchronization tests.
class ScopedRuntimePatchHandle final {
public:
    /// Takes exclusive ownership of a valid or null Win32 handle.
    explicit ScopedRuntimePatchHandle(HANDLE handle = nullptr) noexcept : handle_{handle} {}

    /// Closes the owned handle once while leaving the underlying process or named event unchanged.
    ~ScopedRuntimePatchHandle() {
        if (handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE)
            CloseHandle(handle_);
    }

    /// Prevents accidental duplication of one owned kernel handle.
    ScopedRuntimePatchHandle(const ScopedRuntimePatchHandle&) = delete;

    /// Prevents assigning over one owned kernel handle.
    ScopedRuntimePatchHandle& operator=(const ScopedRuntimePatchHandle&) = delete;

    /// Returns the non-owning handle value expected by Win32 wait and process APIs.
    [[nodiscard]] HANDLE get() const noexcept {
        return handle_;
    }

private:
    HANDLE handle_{};
};
} // namespace recode::runtime::rpc::tests
#endif
