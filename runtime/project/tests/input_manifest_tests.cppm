// Module purpose: This module verifies active portable primary-input capture, manifest version validation, loader
// mapping identity, and corruption handling before projects rely on object-backed event replay.
module;

#include <gtest/gtest.h>

export module recode.runtime.project.input_manifest_tests;

import recode.core;
import recode.runtime.event_bus;
import recode.runtime.project.config;
import recode.runtime.project.input_manifest;
import recode.runtime.project.session;
import recode.runtime.workers.pool;
import pe_loader;
import std;

namespace recode::runtime::project::tests {
namespace {

/// Owns a unique scratch directory and removes it after each manifest scenario completes.
class ScopedInputDirectory final {
public:
    /// Creates one empty directory below the platform temporary root.
    ScopedInputDirectory() {
        static std::atomic_uint64_t sequence{};
        path_ = std::filesystem::temp_directory_path() /
                ("recode-input-manifest-" + std::to_string(sequence.fetch_add(1U)));
        std::error_code error;
        std::filesystem::remove_all(path_, error);
        error.clear();
        std::filesystem::create_directories(path_, error);
        if (error)
            throw std::runtime_error("Unable to create input-manifest test directory");
    }

    /// Removes the test directory so immutable packs and restored inputs do not leak across cases.
    ~ScopedInputDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    /// Returns the owned root used by a test case.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Filesystem root whose descendants belong only to this fixture.
    std::filesystem::path path_;
};

/// Copies the checked-in PE fixture so tests can mutate or remove the original input independently.
/// @param directory Destination parent used by the current test case.
/// @return Copied input path, or an empty path after recording a test failure.
[[nodiscard]] std::filesystem::path copy_pe_fixture(const std::filesystem::path& directory) {
    const auto source = std::filesystem::path{PE_INPUT_MANIFEST_TEST_FIXTURE};
    const auto destination = directory / "source.exe";
    std::error_code error;
    std::filesystem::copy_file(source, destination, std::filesystem::copy_options::overwrite_existing, error);
    EXPECT_FALSE(error) << error.message();
    return error ? std::filesystem::path{} : destination;
}

/// Creates a legacy artifact descriptor whose locator points at an actual source file.
/// @param source Existing PE file used as the import path.
/// @return Artifact identity with no predeclared digest, as used by old project descriptors.
[[nodiscard]] core::BinaryArtifact legacy_artifact(const std::filesystem::path& source) {
    return core::BinaryArtifact{core::ArtifactId{"primary-binary"}, "source.exe", "PE", source.string(), 0U, "",
                                "x86-64", true};
}

/// Captures an input, parses the restored PE, and publishes its pinned loader mapping for later reopen checks.
/// @param runtime_directory Project runtime directory receiving objects and its manifest.
/// @param artifact Logical input metadata with the original path preserved.
/// @return Prepared input and parsed PE image; test assertions report any failed stage.
[[nodiscard]] std::pair<PreparedInputArtifact, pe::LoadedPeImage>
capture_and_record(const std::filesystem::path& runtime_directory, const core::BinaryArtifact& artifact) {
    auto prepared = InputArtifactManifestStore::prepare(runtime_directory, artifact);
    if (!prepared) {
        ADD_FAILURE() << prepared.error().message;
        return {};
    }
    auto image = pe::PeLoader::load_file(prepared->resolved_path);
    if (!image) {
        ADD_FAILURE() << image.error().message;
        return {};
    }
    const core::contracts::LoadOptions options{};
    const auto recorded = InputArtifactManifestStore::record_loaded_image(*prepared, options, *image);
    EXPECT_TRUE(recorded) << (recorded ? "" : recorded.error().message);
    return {std::move(*prepared), std::move(*image)};
}

/// Confirms a migrated legacy path is captured once and later restored after that external file disappears.
TEST(ProjectInputManifestTest, CapturedProjectReopensAfterOriginalPathIsRemoved) {
    ScopedInputDirectory directory;
    const auto source = copy_pe_fixture(directory.path());
    ASSERT_FALSE(source.empty());
    const auto runtime_directory = directory.path() / "project" / ".recode" / "runtime";
    const auto artifact = legacy_artifact(source);
    auto [captured, original_image] = capture_and_record(runtime_directory, artifact);
    ASSERT_FALSE(captured.manifest.sha256.empty());
    ASSERT_FALSE(captured.manifest.mapping_sha256.empty());
    ASSERT_GT(captured.manifest.sections.size(), 0U);
    EXPECT_EQ(captured.manifest.object.object_id.value(), captured.manifest.sha256);
    EXPECT_EQ(captured.manifest.applied_patch_count, 0U);
    EXPECT_TRUE(std::ranges::any_of(captured.manifest.sections, [](const auto& section) {
        return section.source_file_size != 0U && section.zero_fill_size != 0U;
    })) << "PE sections with a virtual tail must distinguish source bytes from zero-fill bytes";
    EXPECT_GT(captured.manifest.preferred_image_base, 0U);
    EXPECT_GT(captured.manifest.relocation_entry_count, 0U);
    EXPECT_EQ(original_image.file_bytes().size(), captured.manifest.byte_size);

    std::error_code error;
    std::filesystem::remove(source, error);
    ASSERT_FALSE(error) << error.message();
    std::filesystem::remove(captured.resolved_path, error);
    ASSERT_FALSE(error) << error.message();
    auto reopened = InputArtifactManifestStore::prepare(runtime_directory, artifact);
    ASSERT_TRUE(reopened) << (reopened ? "" : reopened.error().message);
    EXPECT_TRUE(reopened->manifest_preexisted);
    EXPECT_TRUE(std::filesystem::is_regular_file(reopened->resolved_path));
    auto reopened_image = pe::PeLoader::load_file(reopened->resolved_path);
    ASSERT_TRUE(reopened_image) << (reopened_image ? "" : reopened_image.error().message);
    EXPECT_EQ(core::sha256_digest_hex(reopened_image->file_bytes()), captured.manifest.sha256);
    const auto verified_mapping = InputArtifactManifestStore::record_loaded_image(
        *reopened, core::contracts::LoadOptions{}, *reopened_image);
    EXPECT_TRUE(verified_mapping) << (verified_mapping ? "" : verified_mapping.error().message);
}

/// Verifies an unsupported manifest version is rejected after its checksum is validated, without converting its body.
TEST(ProjectInputManifestTest, RejectsUnsupportedPrimaryInputManifestVersion) {
    ScopedInputDirectory directory;
    const auto source = copy_pe_fixture(directory.path());
    ASSERT_FALSE(source.empty());
    const auto runtime_directory = directory.path() / "project" / ".recode" / "runtime";
    const auto artifact = legacy_artifact(source);
    const auto [captured, unused_image] = capture_and_record(runtime_directory, artifact);
    ASSERT_FALSE(captured.manifest.sha256.empty());

    const auto manifest_path = runtime_directory / input_manifest_file_name;
    std::ifstream input{manifest_path, std::ios::binary};
    ASSERT_TRUE(input);
    std::string content{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    input.close();
    const std::string active_header{"RECODE_INPUT_MANIFEST 1\n"};
    ASSERT_EQ(content.find(active_header), 0U);
    content.replace(0U, active_header.size(), "RECODE_INPUT_MANIFEST 2\n");
    const auto checksum_line = content.rfind("\nchecksum ");
    ASSERT_NE(checksum_line, std::string::npos);
    const auto body = std::string_view{content}.substr(0U, checksum_line + 1U);
    const auto unsupported_manifest = std::string{body} + "checksum " + core::sha256_digest_hex(body) + "\n";
    {
        std::ofstream output{manifest_path, std::ios::binary | std::ios::trunc};
        ASSERT_TRUE(output);
        output.write(unsupported_manifest.data(), static_cast<std::streamsize>(unsupported_manifest.size()));
        ASSERT_TRUE(output);
    }

    const auto rejected = InputArtifactManifestStore::prepare(runtime_directory, artifact);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::unsupported);
    EXPECT_NE(rejected.error().remediation.find("primary inputs"), std::string::npos);
}

/// Verifies a recovered project session reloads and decodes its captured input after the original binary is deleted.
TEST(ProjectInputManifestTest, ProjectSessionReplaysWithThePinnedInputAfterOriginalRemoval) {
    ScopedInputDirectory directory;
    const auto source = directory.path() / "session-source.exe";
    const auto fixture = std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "analyzers" / "tests" /
                         "data" / "test_analyzers_integration_core.exe";
    std::error_code error;
    std::filesystem::copy_file(fixture, source, std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();
    ProjectConfig config;
    config.id = core::ProjectId{"pinned-session-project"};
    config.directory = directory.path() / "session" / ".recode" / "runtime";
    config.primary_artifact = legacy_artifact(source);
    config.sleigh_specification = std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "sleigh" /
                                  "specifications" / "x86-64.sla";
    config.automatic_analysis_enabled = false;

    auto first_workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{2U, 32U});
    auto first = ProjectSession::open(config, first_workers, std::make_shared<recode::runtime::event_bus::EventBus>());
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    const auto first_load = (*first)->load_primary_binary();
    ASSERT_TRUE(first_load) << (first_load ? "" : first_load.error().message);
    (*first)->close();
    first->reset();
    first_workers->shutdown();

    std::filesystem::remove(source, error);
    ASSERT_FALSE(error) << error.message();
    auto second_workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{2U, 32U});
    auto second = ProjectSession::open(config, second_workers, std::make_shared<recode::runtime::event_bus::EventBus>());
    ASSERT_TRUE(second) << (second ? "" : second.error().message);
    const auto second_load = (*second)->load_primary_binary();
    ASSERT_TRUE(second_load) << (second_load ? "" : second_load.error().message);
    EXPECT_GT(second_load->decoded_instructions, 0U);
    const auto analysis = (*second)->analyze();
    ASSERT_TRUE(analysis) << (analysis ? "" : analysis.error().message);
    (*second)->close();
    second->reset();
    second_workers->shutdown();
}

/// Rejects content replacement at a still-present original path rather than changing the project artifact identity.
TEST(ProjectInputManifestTest, ChangedBytesAtOriginalPathFailDigestValidation) {
    ScopedInputDirectory directory;
    const auto source = copy_pe_fixture(directory.path());
    ASSERT_FALSE(source.empty());
    const auto runtime_directory = directory.path() / "project" / ".recode" / "runtime";
    const auto artifact = legacy_artifact(source);
    const auto [captured, unused_image] = capture_and_record(runtime_directory, artifact);
    ASSERT_FALSE(captured.manifest.sha256.empty());
    std::fstream changed{source, std::ios::binary | std::ios::in | std::ios::out};
    ASSERT_TRUE(changed);
    changed.seekg(128);
    const auto original_byte = changed.get();
    ASSERT_NE(original_byte, std::char_traits<char>::eof());
    changed.seekp(128);
    changed.put(static_cast<char>(original_byte ^ 0x01));
    changed.close();
    ASSERT_TRUE(changed);
    const auto reopened = InputArtifactManifestStore::prepare(runtime_directory, artifact);
    ASSERT_FALSE(reopened);
    EXPECT_EQ(reopened.error().code, core::DiagnosticCode::conflict);
}

/// Corrupts the stored pack after capture and confirms the project refuses to trust its digest-shaped filename.
TEST(ProjectInputManifestTest, CorruptedCapturedObjectIsRejectedBeforeRestore) {
    ScopedInputDirectory directory;
    const auto source = copy_pe_fixture(directory.path());
    ASSERT_FALSE(source.empty());
    const auto runtime_directory = directory.path() / "project" / ".recode" / "runtime";
    const auto artifact = legacy_artifact(source);
    const auto [captured, unused_image] = capture_and_record(runtime_directory, artifact);
    const auto& reference = captured.manifest.object;
    const auto object_path = runtime_directory / "objects" / reference.object_namespace /
                             ("v" + std::to_string(reference.schema_version)) /
                             reference.object_id.value().substr(0U, 2U) /
                             reference.object_id.value().substr(2U, 2U) /
                             (reference.object_id.value() + ".objpack");
    std::fstream object{object_path, std::ios::binary | std::ios::in | std::ios::out};
    ASSERT_TRUE(object);
    object.seekg(-1, std::ios::end);
    const auto original = object.get();
    ASSERT_NE(original, std::char_traits<char>::eof());
    object.seekp(-1, std::ios::end);
    object.put(static_cast<char>(original ^ 0x01));
    object.close();
    ASSERT_TRUE(object);
    const auto reopened = InputArtifactManifestStore::prepare(runtime_directory, artifact);
    ASSERT_FALSE(reopened);
    EXPECT_EQ(reopened.error().code, core::DiagnosticCode::event_corrupt);
}

/// Verifies a copied runtime directory carries the manifest and object pack needed by a branch at another root.
TEST(ProjectInputManifestTest, CopiedProjectBranchRestoresItsPinnedInputAtNewRoot) {
    ScopedInputDirectory directory;
    const auto source = copy_pe_fixture(directory.path());
    ASSERT_FALSE(source.empty());
    const auto runtime_directory = directory.path() / "original" / ".recode" / "runtime";
    const auto artifact = legacy_artifact(source);
    const auto [captured, unused_image] = capture_and_record(runtime_directory, artifact);
    ASSERT_FALSE(captured.manifest.sha256.empty());
    const auto branch_directory = directory.path() / "branch" / ".recode" / "runtime";
    std::error_code error;
    std::filesystem::create_directories(branch_directory.parent_path(), error);
    ASSERT_FALSE(error) << error.message();
    std::filesystem::copy(runtime_directory, branch_directory, std::filesystem::copy_options::recursive, error);
    ASSERT_FALSE(error) << error.message();
    std::filesystem::remove(source, error);
    ASSERT_FALSE(error) << error.message();
    const auto branch_cache = branch_directory / "inputs" / (captured.manifest.sha256 + ".bin");
    std::filesystem::remove(branch_cache, error);
    ASSERT_FALSE(error) << error.message();
    const auto branch = InputArtifactManifestStore::prepare(
        branch_directory, artifact, InputArtifactPreparationMode::pinned_project_copy);
    ASSERT_TRUE(branch) << (branch ? "" : branch.error().message);
    EXPECT_EQ(branch->manifest.sha256, captured.manifest.sha256);
    EXPECT_NE(branch->resolved_path, captured.resolved_path);
    EXPECT_TRUE(std::filesystem::is_regular_file(branch->resolved_path));
}

/// Captures a primary PE supplied inside a migrated project once, then proves repeat runs restore its immutable object.
TEST(ProjectInputManifestTest, MigrationLocalPrimaryInputIsCapturedAndPinned) {
    ScopedInputDirectory directory;
    const auto runtime_directory = directory.path() / "project" / ".recode" / "runtime";
    std::error_code error;
    std::filesystem::create_directories(runtime_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto local_binary = copy_pe_fixture(runtime_directory);
    ASSERT_FALSE(local_binary.empty());
    const auto artifact = legacy_artifact(local_binary);

    auto captured = InputArtifactManifestStore::prepare(
        runtime_directory, artifact, InputArtifactPreparationMode::capture_project_local_copy);
    ASSERT_TRUE(captured) << (captured ? "" : captured.error().message);
    EXPECT_EQ(captured->manifest.format, "PE");
    ASSERT_FALSE(captured->manifest.sha256.empty());
    const auto pinned_digest = captured->manifest.sha256;
    const auto cache_path = captured->resolved_path;
    auto parsed = pe::PeLoader::load_file(cache_path);
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);
    const auto mapping = InputArtifactManifestStore::record_loaded_image(
        *captured, core::contracts::LoadOptions{}, *parsed);
    ASSERT_TRUE(mapping) << (mapping ? "" : mapping.error().message);

    std::filesystem::remove(local_binary, error);
    ASSERT_FALSE(error) << error.message();
    std::filesystem::remove(cache_path, error);
    ASSERT_FALSE(error) << error.message();
    auto repeated = InputArtifactManifestStore::prepare(
        runtime_directory, artifact, InputArtifactPreparationMode::capture_project_local_copy);
    ASSERT_TRUE(repeated) << (repeated ? "" : repeated.error().message);
    EXPECT_EQ(repeated->manifest.sha256, pinned_digest);
    EXPECT_TRUE(std::filesystem::is_regular_file(repeated->resolved_path));
}

/// Prevents a Ghidra migration without embedded input bytes from capturing an arbitrary external path by accident.
TEST(ProjectInputManifestTest, MigrationLocalCaptureRejectsExternalInputPath) {
    ScopedInputDirectory directory;
    const auto source = copy_pe_fixture(directory.path());
    ASSERT_FALSE(source.empty());
    const auto runtime_directory = directory.path() / "project" / ".recode" / "runtime";
    auto rejected = InputArtifactManifestStore::prepare(
        runtime_directory, legacy_artifact(source), InputArtifactPreparationMode::capture_project_local_copy);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::resource_unavailable);
    EXPECT_NE(rejected.error().message.find("outside the project"), std::string::npos);
}

} // namespace
} // namespace recode::runtime::project::tests
