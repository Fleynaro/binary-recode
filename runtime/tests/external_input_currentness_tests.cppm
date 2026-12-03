// Module purpose: This test module validates that analyzer output remains tied to the exact binary resource and the
// actual loaded decoder configuration. The small provider doubles isolate those dependencies from native decoding,
// while the production read-set capture and publication validator remain under test.
module;

#include <gtest/gtest.h>

export module recode.runtime.external_input_currentness_tests;

import recode.core;
import recode.runtime.analysis.read_set_currentness;
import recode.runtime.projections.software_model;
import std;

namespace recode::runtime::tests {
namespace {

/// Provides a valid immutable provider handle when a test needs only artifact identity, not byte reads.
class IdentityOnlyMemoryProvider final : public core::contracts::IMemoryProvider {
public:
    /// Creates a provider identity for one immutable binary-backed mapped view.
    /// @param fingerprint Versioned token returned for the exact memory content view.
    explicit IdentityOnlyMemoryProvider(std::string fingerprint) : fingerprint_(std::move(fingerprint)) {}

    /// Returns the currently captured memory-view identity.
    /// @return Versioned token, or an empty token for malformed-provider tests.
    [[nodiscard]] core::Result<std::string> content_fingerprint() const override {
        return fingerprint_;
    }

    /// Rejects reads because this fixture checks identity validation and never supplies instruction bytes.
    /// @param address Starting address of the requested memory read.
    /// @param size Number of bytes requested by the caller.
    /// @return An unsupported diagnostic because this provider is not a byte source.
    [[nodiscard]] core::Result<core::Bytes> read(core::Address address, std::size_t size) const override {
        static_cast<void>(address);
        static_cast<void>(size);
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::unsupported, "Identity-only memory provider has no bytes"));
    }

    /// Reports that this identity-only fixture has no mapped regions.
    /// @param address Address whose containing region would be requested.
    /// @return No region because the fixture never backs an actual byte range.
    [[nodiscard]] std::optional<core::MemoryRegion> region_at(core::Address address) const override {
        static_cast<void>(address);
        return std::nullopt;
    }

    /// Returns the complete empty memory-region inventory for this fixture.
    /// @return Empty region list; resource currentness uses the verified source identity.
    [[nodiscard]] std::vector<core::MemoryRegion> regions() const override {
        return {};
    }

    /// Replaces the fixture identity to model a different immutable view entering publication validation.
    /// @param fingerprint New token to return for subsequent currentness checks.
    void replace_fingerprint(std::string fingerprint) {
        fingerprint_ = std::move(fingerprint);
    }

private:
    /// Stable fingerprint returned for the mapped view represented by this fixture.
    std::string fingerprint_;
};

/// Supplies a replaceable versioned decoder identity so tests can model a changed SLA before publication.
class MutableIdentityDecoder final : public core::contracts::IPCodeDecoder {
public:
    /// Creates the decoder fixture with one stable loaded-configuration identity.
    /// @param fingerprint Versioned fingerprint returned for the active decoder rules.
    explicit MutableIdentityDecoder(std::string fingerprint) : fingerprint_(std::move(fingerprint)) {}

    /// Returns the current fixture identity to analyzer input capture and validation.
    /// @return Versioned configuration identity, or `unsupported` when the fixture has none.
    [[nodiscard]] core::Result<std::string> configuration_fingerprint() const override {
        if (fingerprint_.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Decoder fixture has no stable configuration identity"));
        return fingerprint_;
    }

    /// Rejects single-instruction decoding because this test double exercises only configuration identity.
    /// @param request Address, bytes, and processor context for one decode request.
    /// @return An unsupported diagnostic because no instruction semantics are configured.
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode(const core::contracts::DecodeRequest& request) const override {
        static_cast<void>(request);
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::unsupported, "Decoder fixture does not decode instructions"));
    }

    /// Returns a failed batch result because decoding is outside the currentness test contract.
    /// @param request Address/byte pairs a native decoder would process.
    /// @param context Parent operation supplied by the runtime decoder scheduler.
    /// @return Unsupported diagnostic.
    [[nodiscard]] core::Result<core::contracts::DecodeBatchResult>
    decode_batch(const core::contracts::DecodeBatchRequest& request,
                 core::contracts::OperationContext context) const override {
        static_cast<void>(request);
        static_cast<void>(context);
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::unsupported, "Decoder fixture does not batch decode"));
    }

    /// Changes the fixture identity to represent a new loaded decoder configuration.
    /// @param fingerprint New versioned fingerprint returned by subsequent queries.
    void replace_fingerprint(std::string fingerprint) {
        fingerprint_ = std::move(fingerprint);
    }

private:
    /// Stable identity currently returned for the loaded decoder configuration.
    std::string fingerprint_;
};

/// Builds a pinned snapshot with exact resource, architecture, memory, and decoder identities for currentness cases.
/// @param query Project query supplying the matching revision and immutable model rows.
/// @param decoder Mutable test decoder retained by the caller for stale-configuration mutations.
/// @param memory Memory fixture retained by the caller for stale-artifact-view mutations.
/// @return Revision-consistent snapshot representing one primary PE image and x86-64 decoder.
[[nodiscard]] core::contracts::AnalysisSnapshot make_external_input_snapshot(
    const std::shared_ptr<const core::contracts::IProjectQuery>& query,
    const std::shared_ptr<MutableIdentityDecoder>& decoder,
    const std::shared_ptr<IdentityOnlyMemoryProvider>& memory) {
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"external-input-currentness"};
    snapshot.revision = query->current_revision();
    snapshot.resources = core::ResourceSetIdentity{
        "resource-set-digest-is-not-a-partition-token",
        {core::ResourceIdentity{"primary", "binary:unit-test", std::string(64U, 'a'), 4096U, "PE.v1", "loader.v1",
                                true, std::nullopt}}};
    auto architecture = std::make_shared<core::ArchitectureDescription>();
    architecture->language_id = "x86:LE:64:default";
    architecture->compiler_spec_id = "windows";
    architecture->architecture_id = "x86-64";
    snapshot.architecture = std::move(architecture);
    snapshot.query = query;
    snapshot.memory = memory;
    snapshot.decoder = decoder;
    return snapshot;
}

/// Verifies current artifact/decoder reads and rejection after their exact identities change.
TEST(RuntimeExternalInputCurrentnessTest, ArtifactAndDecoderChangesInvalidateAnalyzerOutput) {
    const core::ProjectId project_id{"external-input-currentness"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const auto query = projection->pinned_snapshot();
    auto decoder = std::make_shared<MutableIdentityDecoder>(
        "sleigh-decoder-config-sha256-v1-" + std::string(64U, 'a'));
    auto memory = std::make_shared<IdentityOnlyMemoryProvider>("pe-memory-view-sha256-v1-" + std::string(64U, 'a'));
    auto snapshot = make_external_input_snapshot(query, decoder, memory);

    const auto artifact_read = analysis::capture_artifact_content_read(snapshot, "primary", "binary:unit-test");
    ASSERT_TRUE(artifact_read) << (artifact_read ? "" : artifact_read.error().message);
    const auto decoder_read = analysis::capture_decoder_configuration_read(snapshot);
    ASSERT_TRUE(decoder_read) << (decoder_read ? "" : decoder_read.error().message);
    core::contracts::AnalyzerReadSet read_set;
    read_set.partitions = {*artifact_read, *decoder_read};
    ASSERT_TRUE(core::contracts::analyzer_read_set_fingerprint(read_set));
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *query, snapshot));

    // A caller may allow revision metadata to differ only after independently proving the intervening event types.
    auto generated_source_rebased_snapshot = snapshot;
    generated_source_rebased_snapshot.revision.value += 1U;
    const auto unproven_revision =
        analysis::validate_analyzer_read_set_currentness(read_set, *query, generated_source_rebased_snapshot);
    ASSERT_FALSE(unproven_revision);
    EXPECT_EQ(unproven_revision.error().code, core::DiagnosticCode::conflict);
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(
        read_set, *query, generated_source_rebased_snapshot, true));

    // The permission skips only the broad revision fence; immutable artifact content remains exact.
    auto changed_rebased_artifact = generated_source_rebased_snapshot;
    changed_rebased_artifact.resources.resources.front().sha256 = std::string(64U, 'b');
    const auto stale_rebased_artifact =
        analysis::validate_analyzer_read_set_currentness(read_set, *query, changed_rebased_artifact, true);
    ASSERT_FALSE(stale_rebased_artifact);
    EXPECT_EQ(stale_rebased_artifact.error().code, core::DiagnosticCode::conflict);

    // A changed binary digest under the same resource key invalidates the previous producer input.
    auto changed_artifact = snapshot;
    changed_artifact.resources.resources.front().sha256 = std::string(64U, 'b');
    const auto stale_artifact = analysis::validate_analyzer_read_set_currentness(read_set, *query, changed_artifact);
    ASSERT_FALSE(stale_artifact);
    EXPECT_EQ(stale_artifact.error().code, core::DiagnosticCode::conflict);

    // The mapped provider identity is bound too, so stale memory cannot hide behind an unchanged resource digest.
    memory->replace_fingerprint("pe-memory-view-sha256-v1-" + std::string(64U, 'b'));
    const auto stale_memory = analysis::validate_analyzer_read_set_currentness(read_set, *query, snapshot);
    ASSERT_FALSE(stale_memory);
    EXPECT_EQ(stale_memory.error().code, core::DiagnosticCode::conflict);
    memory->replace_fingerprint("pe-memory-view-sha256-v1-" + std::string(64U, 'a'));

    // A changed compiled rule digest invalidates work even when the processor language remains unchanged.
    decoder->replace_fingerprint("sleigh-decoder-config-sha256-v1-" + std::string(64U, 'c'));
    const auto stale_decoder = analysis::validate_analyzer_read_set_currentness(read_set, *query, snapshot);
    ASSERT_FALSE(stale_decoder);
    EXPECT_EQ(stale_decoder.error().code, core::DiagnosticCode::conflict);

    // The partition key binds the compiler specification so ABI-rule changes cannot reuse the earlier input token.
    auto changed_architecture = snapshot;
    auto alternate_architecture = std::make_shared<core::ArchitectureDescription>(*snapshot.architecture);
    alternate_architecture->compiler_spec_id = "windows-alternate";
    changed_architecture.architecture = std::move(alternate_architecture);
    const auto wrong_architecture =
        analysis::validate_analyzer_read_set_currentness(read_set, *query, changed_architecture);
    ASSERT_FALSE(wrong_architecture);
    EXPECT_EQ(wrong_architecture.error().code, core::DiagnosticCode::conflict);
}

/// Verifies an external file dependency detects same-size replacement and removal before output publication.
TEST(RuntimeExternalInputCurrentnessTest, ExternalFileCurrentnessTracksExactBytesAndAvailability) {
    const auto unique_suffix = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto input_path = std::filesystem::temp_directory_path() / ("recode-pdb-input-" + unique_suffix + ".pdb");
    /// Removes the per-test input even when a fatal assertion returns early.
    struct TemporaryInputCleanup final {
        /// Temporary PDB file created exclusively by this currentness test.
        std::filesystem::path path;

        /// Deletes the fixture file without masking the test result with a cleanup exception.
        ~TemporaryInputCleanup() {
            std::error_code ignored;
            std::filesystem::remove(path, ignored);
        }
    } cleanup{input_path};

    {
        std::ofstream output{input_path, std::ios::binary | std::ios::trunc};
        ASSERT_TRUE(output);
        output << "pdb-a";
    }
    auto resource = analysis::capture_external_file_resource(
        "pdb", "binary:unit-test:pdb", input_path, "PDB.v1");
    ASSERT_TRUE(resource) << (resource ? "" : resource.error().message);
    ASSERT_EQ(resource->byte_size, 5U);
    ASSERT_TRUE(resource->managed_location.has_value());

    const auto project_id = core::ProjectId{"external-file-currentness"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const auto query = projection->pinned_snapshot();
    auto decoder = std::make_shared<MutableIdentityDecoder>(
        "sleigh-decoder-config-sha256-v1-" + std::string(64U, 'a'));
    auto memory = std::make_shared<IdentityOnlyMemoryProvider>("pe-memory-view-sha256-v1-" + std::string(64U, 'a'));
    auto snapshot = make_external_input_snapshot(query, decoder, memory);
    snapshot.resources.resources.push_back(*resource);

    const auto pdb_read = analysis::capture_artifact_content_read(snapshot, "pdb", "binary:unit-test:pdb");
    ASSERT_TRUE(pdb_read) << (pdb_read ? "" : pdb_read.error().message);
    core::contracts::AnalyzerReadSet read_set;
    read_set.partitions.push_back(*pdb_read);
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *query, snapshot));

    // Matching file size cannot hide changed symbols because the resource identity includes every source byte.
    {
        std::ofstream output{input_path, std::ios::binary | std::ios::trunc};
        ASSERT_TRUE(output);
        output << "pdb-b";
    }
    const auto replaced = analysis::validate_analyzer_read_set_currentness(read_set, *query, snapshot);
    ASSERT_FALSE(replaced);
    EXPECT_EQ(replaced.error().code, core::DiagnosticCode::conflict);

    std::error_code remove_error;
    std::filesystem::remove(input_path, remove_error);
    ASSERT_FALSE(remove_error);
    const auto missing = analysis::validate_analyzer_read_set_currentness(read_set, *query, snapshot);
    ASSERT_FALSE(missing);
    EXPECT_EQ(missing.error().code, core::DiagnosticCode::conflict);
}

/// Verifies external read capture rejects incomplete resource identity and canonical-key validation rejects aliases.
TEST(RuntimeExternalInputCurrentnessTest, CaptureRequiresVerifiedResourceAndRejectsMalformedScope) {
    const core::ProjectId project_id{"external-input-malformed"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const auto query = projection->pinned_snapshot();
    auto decoder = std::make_shared<MutableIdentityDecoder>(
        "sleigh-decoder-config-sha256-v1-" + std::string(64U, 'a'));
    auto memory = std::make_shared<IdentityOnlyMemoryProvider>("pe-memory-view-sha256-v1-" + std::string(64U, 'a'));
    auto snapshot = make_external_input_snapshot(query, decoder, memory);
    snapshot.resources.resources.front().sha256.clear();
    const auto missing_digest = analysis::capture_artifact_content_read(snapshot, "primary", "binary:unit-test");
    ASSERT_FALSE(missing_digest);
    EXPECT_EQ(missing_digest.error().code, core::DiagnosticCode::resource_unavailable);

    memory->replace_fingerprint({});
    snapshot.resources.resources.front().sha256 = std::string(64U, 'a');
    const auto missing_memory_identity =
        analysis::capture_artifact_content_read(snapshot, "primary", "binary:unit-test");
    ASSERT_FALSE(missing_memory_identity);
    EXPECT_EQ(missing_memory_identity.error().code, core::DiagnosticCode::invalid_argument);

    const core::contracts::AnalyzerPartitionRead malformed_key{
        core::contracts::AnalyzerPartitionKind::artifact_content,
        "artifact-content-partition.v1:01:x1:y", "placeholder", true};
    const auto malformed = analysis::current_analyzer_partition_fingerprint(malformed_key, snapshot);
    ASSERT_FALSE(malformed);
    EXPECT_EQ(malformed.error().code, core::DiagnosticCode::invalid_argument);

    core::contracts::AnalysisSnapshot without_decoder = snapshot;
    without_decoder.architecture.reset();
    without_decoder.decoder.reset();
    EXPECT_FALSE(analysis::capture_decoder_configuration_read(without_decoder));
}

} // namespace
} // namespace recode::runtime::tests
