// Module purpose: Creates and removes per-test working directories for runtime-patch output artifacts.
// The declarations here are test-only collaborators imported by focused RPC integration scenarios.
module;
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.integration_runtime_patch_directory;

import std;

#ifdef _WIN32
export namespace recode::runtime::rpc::tests {
/// Creates and removes a private target working directory for generated runtime-patch output.
class ScopedRuntimePatchDirectory final {
public:
    /// Creates the supplied directory or throws a diagnostic that identifies the failed fixture setup.
    /// @param path Unique target working directory owned by this helper until destruction.
    explicit ScopedRuntimePatchDirectory(std::filesystem::path path) : path_{std::move(path)} {
        std::error_code error;
        std::filesystem::create_directories(path_, error);
        if (error)
            throw std::runtime_error("Unable to create runtime-patch output directory: " + error.message());
    }

    /// Removes the private output tree after debugger cleanup while suppressing destructor-time errors.
    ~ScopedRuntimePatchDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    /// Prevents two fixture owners from deleting one another's target output directory.
    ScopedRuntimePatchDirectory(const ScopedRuntimePatchDirectory&) = delete;

    /// Prevents assigning over the directory owned by this fixture helper.
    ScopedRuntimePatchDirectory& operator=(const ScopedRuntimePatchDirectory&) = delete;

    /// Returns the created directory used as the target process working directory.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Retains the unique filesystem tree whose lifetime is scoped to one integration test.
    std::filesystem::path path_;
};
} // namespace recode::runtime::rpc::tests
#endif
