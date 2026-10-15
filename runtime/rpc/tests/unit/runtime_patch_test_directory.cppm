// Module purpose: Owns the disposable project root and cleanup lifecycle for runtime-patch artifact tests.
// Isolating filesystem cleanup from the scenario module protects the test directory after early assertion failures.
module;

export module recode.runtime.rpc.tests.runtime_patch_test_directory;

import recode.runtime.rpc.tests;
import std;

export namespace recode::runtime::rpc::tests {
/// Owns a disposable project root for tests that materialize backend-generated runtime-patch artifacts.
class ScopedRuntimePatchTestDirectory final {
public:
    /// Reserves one unique temporary directory before the patch artifact service writes any generated files.
    ScopedRuntimePatchTestDirectory()
        : directory_(std::filesystem::temp_directory_path() /
                     ("recode-rpc-runtime-patch-" +
                      std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))) {}

    /// Removes the isolated project and copied SDK without masking the test's original result.
    ~ScopedRuntimePatchTestDirectory() {
        std::error_code ignored;
        std::filesystem::remove_all(directory_, ignored);
    }

    /// Returns the project root used by the patch artifact test.
    /// @return Unique temporary project path owned until this helper is destroyed.
    [[nodiscard]] const std::filesystem::path& root() const {
        return directory_;
    }

private:
    /// Temporary project directory whose generated SDK and sources are removed at test exit.
    std::filesystem::path directory_;
};
} // namespace recode::runtime::rpc::tests
