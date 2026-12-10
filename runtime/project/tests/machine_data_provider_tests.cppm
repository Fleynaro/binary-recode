// Module purpose: Verify lazy ObjectStore-backed project memory reads and Global DFG snapshot replacement.
module;

#include <gtest/gtest.h>

export module recode.runtime.project.tests.machine_data_provider;

import recode.core;
import recode.core.contracts.global_dfg;
import recode.observability.telemetry;
import recode.runtime.program_analysis.machine_data_provider;
import recode.runtime.storage.objects.store;
import recode.service.pe_loader;
import recode.service.global_dfg;
import std;

namespace recode::runtime::project::tests {
namespace core = recode::core;
namespace contracts = recode::core::contracts;
namespace program_analysis = recode::runtime::program_analysis;
namespace objects = recode::runtime::storage::objects;

TEST(ProjectGlobalDfgMachineDataProvider, CapturesPrimaryPeWithContentIdentityAndPartialModuleCoverage) {
    core::BinaryArtifact artifact{core::ArtifactId{"semantic-source-primary"}, "source.exe", "PE",
                                  PE_INPUT_MANIFEST_TEST_FIXTURE, 0U, "", "x86-64", true};
    recode::services::pe_loader::PeLoaderService loader;
    const auto loaded = loader.load(artifact, core::contracts::LoadOptions{});
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);

    std::vector<recode::observability::telemetry::CapturedSpanRecord> captured_spans;
    core::Result<core::contracts::SemanticProgramSourceManifest> manifest =
        std::unexpected(core::Error::make(core::DiagnosticCode::unknown, "capture was not run"));
    {
        recode::observability::telemetry::SpanCaptureScope capture(
            {"program_analysis.source_manifest.capture_primary_pe"});
        manifest = program_analysis::capture_primary_pe_source_manifest(
            *loaded, "primary:semantic-source-primary",
            core::Address{loaded->architecture.code_space, loaded->details.image_base});
        captured_spans = capture.snapshot_spans();
    }
    ASSERT_TRUE(manifest) << (manifest ? "" : manifest.error().message);
    ASSERT_EQ(manifest->modules.size(), 1U);
    EXPECT_EQ(manifest->modules.front().module_identity, "primary:semantic-source-primary");
    EXPECT_EQ(manifest->modules.front().image_content_id,
              "pe-file-sha256-v1-" + loaded->artifact.sha256);
    EXPECT_EQ(manifest->modules.front().load_base.offset, loaded->details.image_base);
    EXPECT_EQ(manifest->modules.front().image_size, loaded->details.image_size);
    ASSERT_TRUE(manifest->target_architecture_identity.has_value());
    EXPECT_FALSE(manifest->module_mapping_is_complete)
        << "The runtime has only established the primary image, not the imported/dynamically loaded module set";
    EXPECT_FALSE(manifest->image_set_content_id.has_value());

    const auto capture_span = std::ranges::find(
        captured_spans, "program_analysis.source_manifest.capture_primary_pe",
        &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(capture_span, captured_spans.end());
    const auto module_count = std::ranges::find(
        capture_span->attributes, "recode.program_analysis.source_manifest.module_count",
        &recode::observability::telemetry::Field::key);
    ASSERT_NE(module_count, capture_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(module_count->value));
    EXPECT_EQ(std::get<std::int64_t>(module_count->value), 1);
}

/// Owns the disposable object files created by one machine-data scenario.
class ScopedMachineDataObjects final {
public:
    /// Creates a unique temporary ObjectStore root.
    ScopedMachineDataObjects() {
        static std::atomic_uint64_t next_id{};
        root_ = std::filesystem::temp_directory_path() /
                ("recode-project-machine-data-" + std::to_string(next_id.fetch_add(1U)));
        std::error_code error;
        std::filesystem::remove_all(root_, error);
        error.clear();
        std::filesystem::create_directories(root_, error);
        if (error)
            throw std::runtime_error("Unable to create machine-data test directory");
        auto opened = objects::ObjectStore::open(root_ / "objects");
        if (!opened)
            throw std::runtime_error("Unable to open machine-data test ObjectStore: " + opened.error().message);
        store_ = std::move(*opened);
    }

    /// Removes only this test's temporary files.
    ~ScopedMachineDataObjects() {
        std::error_code ignored;
        std::filesystem::remove_all(root_, ignored);
    }

    /// Returns the checked content-addressed store.
    [[nodiscard]] const std::shared_ptr<objects::ObjectStore>& store() const noexcept {
        return store_;
    }

private:
    std::filesystem::path root_;
    std::shared_ptr<objects::ObjectStore> store_;
};

/// Writes one byte object and returns a matching initialized project memory region.
[[nodiscard]] core::MemoryRegion store_region(const std::shared_ptr<objects::ObjectStore>& store,
                                              std::string identity, std::uint64_t start,
                                              std::vector<std::uint8_t> bytes, bool readable = true,
                                              bool writable = false, bool executable = false) {
    const auto written = store->write_bytes("project-memory", 1U, bytes);
    if (!written)
        throw std::runtime_error("Unable to write project memory test object: " + written.error().message);
    core::MemoryRegion region;
    region.id = core::EntityId{std::move(identity)};
    region.range = core::AddressRange{
        core::Address{core::AddressSpaceId{"ram"}, start},
        core::Address{core::AddressSpaceId{"ram"}, start + bytes.size() - 1U}};
    region.name = "test image region";
    region.permissions = core::MemoryPermissions{readable, writable, executable};
    region.initialized = true;
    region.file_backed = true;
    region.content_object_id = written->reference.object_id.value();
    region.content_object_namespace = written->reference.object_namespace;
    region.content_object_schema_version = written->reference.schema_version;
    region.content_object_byte_length = written->reference.byte_length;
    return region;
}

TEST(ProjectGlobalDfgMachineDataProvider, ReadsOnlyRequestedRangesAndPreservesGapsAndPermissions) {
    ScopedMachineDataObjects objects;
    auto first = store_region(objects.store(), "readonly", 0x1000U, {0x10U, 0x11U, 0x12U, 0x13U});
    auto second = store_region(objects.store(), "unreadable", 0x1008U, {0x20U, 0x21U, 0x22U, 0x23U}, false);
    auto provider = program_analysis::ProjectGlobalDfgMachineDataProvider::create(
        {std::move(first), std::move(second)}, objects.store(), 41U);
    ASSERT_TRUE(provider) << (provider ? "" : provider.error().message);

    const auto manifest = (*provider)->get_machine_data_manifest(41U);
    ASSERT_TRUE(manifest) << (manifest ? "" : manifest.error().message);
    ASSERT_EQ(manifest->snapshot_version, 41U);
    ASSERT_EQ(manifest->regions.size(), 2U);
    EXPECT_EQ(manifest->mapped_byte_count, 8U);
    const std::array<std::uint8_t, 4U> first_bytes{0x10U, 0x11U, 0x12U, 0x13U};
    EXPECT_EQ(manifest->regions[0].content_id,
              "gdf-machine-data-region-sha256-v1-" + core::sha256_digest_hex(first_bytes));
    EXPECT_EQ(manifest->regions[0].relocation_normalized_content_id,
              "gdf-machine-data-region-relocation-normalized-sha256-v1-" +
                  core::sha256_digest_hex(first_bytes));
    EXPECT_TRUE(manifest->regions[0].read_only);
    EXPECT_FALSE(manifest->regions[1].readable);

    const core::Address request_start{core::AddressSpaceId{"ram"}, 0x0ffeU};
    std::vector<recode::observability::telemetry::CapturedSpanRecord> spans;
    core::Result<contracts::GlobalDfgMachineDataReadResult> read =
        std::unexpected(core::Error::make(core::DiagnosticCode::unknown, "not read"));
    {
        recode::observability::telemetry::SpanCaptureScope capture;
        read = (*provider)->read_machine_data(
            request_start, 14U, contracts::GlobalDfgMachineDataReadPolicy{14U, 41U});
        spans = capture.spans();
    }
    ASSERT_TRUE(read) << (read ? "" : read.error().message);
    EXPECT_EQ(read->start, request_start);
    EXPECT_EQ(read->requested_size, 14U);
    EXPECT_EQ(read->snapshot_version, 41U);
    EXPECT_EQ(read->mapped_byte_count, 8U);
    EXPECT_FALSE(read->complete);
    ASSERT_EQ(read->chunks.size(), 2U);
    EXPECT_EQ(read->chunks[0].request_offset, 2U);
    EXPECT_EQ(read->chunks[0].bytes, (std::vector<std::uint8_t>{0x10U, 0x11U, 0x12U, 0x13U}));
    EXPECT_TRUE(read->chunks[0].read_only);
    EXPECT_TRUE(read->chunks[0].readable);
    EXPECT_EQ(read->chunks[1].request_offset, 10U);
    EXPECT_EQ(read->chunks[1].bytes, (std::vector<std::uint8_t>{0x20U, 0x21U, 0x22U, 0x23U}));
    EXPECT_FALSE(read->chunks[1].readable);
    EXPECT_TRUE(std::ranges::any_of(spans, [](const auto& span) {
        return span.name == "program_analysis.machine_data.read_range" && span.outcome == "partial";
    }));
}

TEST(ProjectGlobalDfgMachineDataProvider, RejectsStalePinsMalformedCatalogsAndOverlappingMappings) {
    ScopedMachineDataObjects objects;
    auto first = store_region(objects.store(), "first", 0x2000U, {1U, 2U, 3U, 4U});
    auto provider = program_analysis::ProjectGlobalDfgMachineDataProvider::create(
        {std::move(first)}, objects.store(), 7U);
    ASSERT_TRUE(provider);
    const auto stale = (*provider)->read_machine_data(
        core::Address{core::AddressSpaceId{"ram"}, 0x2000U}, 1U,
        contracts::GlobalDfgMachineDataReadPolicy{1U, 6U});
    ASSERT_FALSE(stale);
    EXPECT_EQ(stale.error().code, core::DiagnosticCode::conflict);

    auto overlapping_a = store_region(objects.store(), "overlap-a", 0x3000U, {1U, 2U, 3U, 4U});
    auto overlapping_b = store_region(objects.store(), "overlap-b", 0x3002U, {5U, 6U, 7U, 8U});
    auto overlapping = program_analysis::ProjectGlobalDfgMachineDataProvider::create(
        {std::move(overlapping_a), std::move(overlapping_b)}, objects.store(), 8U);
    ASSERT_FALSE(overlapping);
    EXPECT_EQ(overlapping.error().code, core::DiagnosticCode::conflict);

    auto malformed = store_region(objects.store(), "bad-length", 0x4000U, {9U, 10U});
    ++malformed.content_object_byte_length;
    auto invalid = program_analysis::ProjectGlobalDfgMachineDataProvider::create(
        {std::move(malformed)}, objects.store(), 9U);
    ASSERT_FALSE(invalid);
    EXPECT_EQ(invalid.error().code, core::DiagnosticCode::resource_unavailable);
}

TEST(ProjectGlobalDfgMachineDataProvider, GlobalDfgReplacesMachineDataSnapshotAndInvalidatesOldPins) {
    ScopedMachineDataObjects objects;
    auto original_region = store_region(objects.store(), "original", 0x5000U, {0xaaU, 0xbbU});
    auto original_provider = program_analysis::ProjectGlobalDfgMachineDataProvider::create(
        {std::move(original_region)}, objects.store(), 100U);
    ASSERT_TRUE(original_provider);

    contracts::GlobalDfgServiceOptions options;
    options.machine_data_provider = *original_provider;
    auto service = recode::services::global_dfg::make_global_dfg_service(std::move(options));
    const auto original_manifest = service->get_machine_data_manifest(100U);
    ASSERT_TRUE(original_manifest) << (original_manifest ? "" : original_manifest.error().message);
    ASSERT_EQ(original_manifest->snapshot_version, 100U);

    auto canonical_service = recode::services::global_dfg::make_global_dfg_service();
    const auto canonical_image_revision = canonical_service->replace_machine_data(
        {contracts::GlobalDfgMachineDataRegion{
            core::Address{core::AddressSpaceId{"ram"}, 0x5000U}, {0xaaU, 0xbbU}, true, false, std::nullopt, true}},
        {});
    ASSERT_TRUE(canonical_image_revision)
        << (canonical_image_revision ? "" : canonical_image_revision.error().message);
    const auto canonical_manifest = canonical_service->get_machine_data_manifest(*canonical_image_revision);
    ASSERT_TRUE(canonical_manifest) << (canonical_manifest ? "" : canonical_manifest.error().message);
    EXPECT_EQ(original_manifest->content_id, canonical_manifest->content_id)
        << "ObjectStore-backed manifests must preserve the canonical Global DFG image identity.";

    auto next_region = store_region(objects.store(), "replacement", 0x5000U, {0xccU, 0xddU});
    auto next_provider = program_analysis::ProjectGlobalDfgMachineDataProvider::create(
        {std::move(next_region)}, objects.store(), 101U);
    ASSERT_TRUE(next_provider);
    const auto replaced = service->replace_machine_data_provider(*next_provider);
    ASSERT_TRUE(replaced) << (replaced ? "" : replaced.error().message);
    EXPECT_EQ(*replaced, 101U);

    const auto stale_read = service->read_machine_data(
        core::Address{core::AddressSpaceId{"ram"}, 0x5000U}, 2U,
        contracts::GlobalDfgMachineDataReadPolicy{2U, 100U});
    EXPECT_FALSE(stale_read);
    EXPECT_EQ(stale_read.error().code, core::DiagnosticCode::invalid_argument);
    const auto current_read = service->read_machine_data(
        core::Address{core::AddressSpaceId{"ram"}, 0x5000U}, 2U,
        contracts::GlobalDfgMachineDataReadPolicy{2U, 101U});
    ASSERT_TRUE(current_read) << (current_read ? "" : current_read.error().message);
    ASSERT_EQ(current_read->chunks.size(), 1U);
    EXPECT_EQ(current_read->chunks.front().bytes, (std::vector<std::uint8_t>{0xccU, 0xddU}));
}

TEST(ProjectGlobalDfgMachineDataProvider, PreservesRelocationFactsAndMarksIncompleteInventories) {
    ScopedMachineDataObjects objects;
    const std::vector<std::uint8_t> bytes{0x10U, 0x20U, 0x34U, 0x12U, 0x00U, 0x00U, 0x90U, 0x90U};
    auto region = store_region(objects.store(), "relocated", 0x6000U, bytes);
    contracts::GlobalDfgMachineDataRelocation relocation{
        core::Address{core::AddressSpaceId{"ram"}, 0x6002U}, 4U,
        core::Address{core::AddressSpaceId{"ram"}, 0x1234U}, 0,
        contracts::GlobalDfgRelocationKind::absolute};
    auto provider = program_analysis::ProjectGlobalDfgMachineDataProvider::create(
        {std::move(region)}, objects.store(), 51U, {relocation}, true, false);
    ASSERT_TRUE(provider) << (provider ? "" : provider.error().message);
    const auto manifest = (*provider)->get_machine_data_manifest(51U);
    ASSERT_TRUE(manifest);
    ASSERT_TRUE(manifest->relocation_inventory_complete);
    ASSERT_EQ(manifest->relocations, (std::vector{relocation}));
    EXPECT_EQ(manifest->regions.front().memory_big_endian, std::optional<bool>{false});
    auto canonical_service = recode::services::global_dfg::make_global_dfg_service();
    const auto canonical_revision = canonical_service->replace_machine_data(
        {contracts::GlobalDfgMachineDataRegion{
            core::Address{core::AddressSpaceId{"ram"}, 0x6000U}, bytes, true, false, false}},
        {relocation});
    ASSERT_TRUE(canonical_revision);
    const auto canonical_manifest = canonical_service->get_machine_data_manifest(*canonical_revision);
    ASSERT_TRUE(canonical_manifest);
    EXPECT_EQ(manifest->content_id, canonical_manifest->content_id)
        << "The ObjectStore-backed PE view must use the canonical Global DFG relocation digest contract.";
    EXPECT_EQ(manifest->regions.front().relocation_normalized_content_id,
              canonical_manifest->regions.front().relocation_normalized_content_id);

    const auto read = (*provider)->read_machine_data(
        core::Address{core::AddressSpaceId{"ram"}, 0x6002U}, 4U,
        contracts::GlobalDfgMachineDataReadPolicy{4U, 51U});
    ASSERT_TRUE(read);
    ASSERT_TRUE(read->relocation_inventory_complete);
    ASSERT_EQ(read->relocations.size(), 1U);
    EXPECT_EQ(read->relocations.front(), relocation);
    ASSERT_EQ(read->chunks.size(), 1U);
    EXPECT_EQ(read->chunks.front().memory_big_endian, std::optional<bool>{false});

    auto incomplete_region = store_region(objects.store(), "unknown-relocations", 0x7000U,
                                          {0x01U, 0x02U, 0x03U, 0x04U});
    auto incomplete = program_analysis::ProjectGlobalDfgMachineDataProvider::create(
        {std::move(incomplete_region)}, objects.store(), 52U, {}, false, false);
    ASSERT_TRUE(incomplete);
    const auto incomplete_manifest = (*incomplete)->get_machine_data_manifest(52U);
    ASSERT_TRUE(incomplete_manifest);
    EXPECT_FALSE(incomplete_manifest->relocation_inventory_complete);
    const auto incomplete_read = (*incomplete)->read_machine_data(
        core::Address{core::AddressSpaceId{"ram"}, 0x7000U}, 4U,
        contracts::GlobalDfgMachineDataReadPolicy{4U, 52U});
    ASSERT_TRUE(incomplete_read);
    EXPECT_FALSE(incomplete_read->relocation_inventory_complete);
}

} // namespace recode::runtime::project::tests
