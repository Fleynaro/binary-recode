// Module purpose: Creates and removes temporary project roots owned by isolated backend integration scenarios.
// The declarations here are test-only collaborators imported by focused RPC integration scenarios.
module;

export module recode.runtime.rpc.backend_service.integration_project_directory;

import recode.runtime.rpc.backend_service.integration_test_helpers;
import std;

export namespace recode::runtime::rpc::tests {
/// Owns a temporary project directory for one isolated real-backend RPC integration scenario.
class ScopedRpcProjectDirectory final {
public:
    /// Creates the path that a local BackendService project will own until cleanup.
    /// @param path Unique project root retained for this test's service lifetime.
    explicit ScopedRpcProjectDirectory(std::filesystem::path path) : path_{std::move(path)} {
        std::error_code error;
        std::filesystem::create_directories(path_, error);
        if (error)
            throw std::runtime_error("Unable to create RPC integration project directory: " + error.message());
    }

    /// Makes retained files writable and removes the temporary project after its service has been destroyed.
    ~ScopedRpcProjectDirectory() {
        make_tree_writable(path_);
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    /// Prevents two cleanup owners from deleting the same project tree.
    ScopedRpcProjectDirectory(const ScopedRpcProjectDirectory&) = delete;

    /// Prevents assignment from replacing an owned project path.
    ScopedRpcProjectDirectory& operator=(const ScopedRpcProjectDirectory&) = delete;

private:
    /// Retains the one temporary project root owned by this test.
    std::filesystem::path path_;
};
} // namespace recode::runtime::rpc::tests
