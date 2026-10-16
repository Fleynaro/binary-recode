// Module purpose: This module verifies the deterministic scale-fixture contracts independently from expensive storage
// benchmarks, keeping reproducibility checks in the normal backend test suite.
module;

#include <gtest/gtest.h>

export module recode.tests.storage_scaling.tests;

import std;
import recode.core;
import recode.core.events;
import recode.runtime.event_bus;
import recode.runtime.event_store.codec;
import recode.runtime.event_store.log;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.storage.projection;
import recode.tests.storage_scaling.fixture;

namespace recode::tests::storage_scaling {
namespace {

/// Verifies equal seeds reproduce byte-for-byte event identity and a changed seed changes synthetic content.
TEST(StorageScaleFixtureTest, SeedControlsStableListingPayloads) {
    const StorageScaleFixture first{recode::core::ProjectId{"scale-test"}, 731U};
    const StorageScaleFixture repeated{recode::core::ProjectId{"scale-test"}, 731U};
    const StorageScaleFixture changed{recode::core::ProjectId{"scale-test"}, 732U};

    for (std::uint64_t index = 0U; index < 32U; ++index) {
        const auto first_event = first.listing_event(index);
        const auto repeated_event = repeated.listing_event(index);
        EXPECT_EQ(first_event.event_type, repeated_event.event_type);
        EXPECT_EQ(first_event.idempotency_key, repeated_event.idempotency_key);
        EXPECT_EQ(first_event.payload, repeated_event.payload);
    }
    EXPECT_NE(first.listing_event(0U).payload, changed.listing_event(0U).payload);
}

/// Verifies the generator's arithmetic counters match its fixed multi-space call and function schedule.
TEST(StorageScaleFixtureTest, ReportsReproducibleScaleAndReferenceCounters) {
    const StorageScaleFixture fixture{recode::core::ProjectId{"scale-test"}, 19U};
    const auto first_space = StorageScaleFixture::address_for(0U).space.name();
    const auto second_space = StorageScaleFixture::address_for(1U).space.name();
    const auto function = fixture.function_event(17U);

    EXPECT_NE(first_space, second_space);
    EXPECT_EQ(StorageScaleFixture::expected_call_count(1001U), 126U);
    EXPECT_EQ(StorageScaleFixture::expected_hot_reference_count(1001U), 32U);
    EXPECT_EQ(function.event_type, "FunctionStateChanged");
    EXPECT_EQ(function.aggregate_id, "scale-function-17");
}

/// Reconstructs a known listing snapshot from an original single-event frame and compares semantic project state.
/// This guards the historical frame reader and current projection path together, while the existing PE integration
/// snapshot covers the current loader/analyzer/RPC pipeline.
TEST(StorageScaleFixtureTest, LegacyProjectFrameRebuildsCanonicalListingState) {
    namespace event_bus = recode::runtime::event_bus;
    namespace event_store = recode::runtime::event_store;
    namespace projections = recode::runtime::projections;
    namespace storage = recode::runtime::storage;

    const auto directory = std::filesystem::temp_directory_path() /
                           ("recode-storage-scale-legacy-" +
                            std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code filesystem_error;
    ASSERT_TRUE(std::filesystem::create_directories(directory, filesystem_error));
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    const recode::core::ProjectId project{"storage-scale-legacy-project"};
    const StorageScaleFixture fixture{project, 41U};
    const auto draft = fixture.listing_event(0U);
    recode::core::events::EventEnvelope event;
    event.event_id = recode::core::EventId{"legacy-listing-event"};
    event.global_sequence = 1U;
    event.project = project;
    event.aggregate_kind = draft.aggregate_kind;
    event.aggregate_id = draft.aggregate_id;
    event.event_type = draft.event_type;
    event.schema_version = draft.schema_version;
    event.created_at = 1U;
    event.correlation = draft.correlation;
    event.source_service = draft.source_service;
    event.idempotency_key = draft.idempotency_key;
    event.payload = draft.payload;
    event.payload_length = event.payload.size();
    const auto encoded = event_store::EventCodec::encode(event);
    const auto checksum = recode::core::events::checksum(encoded);

    std::ofstream output(directory / "events.log", std::ios::binary);
    ASSERT_TRUE(output);
    output.write("NGHEVT01", 8);
    /// Writes a legacy frame scalar in the historical little-endian representation.
    /// @param value Unsigned value to serialize into the old event-log header.
    const auto write_u32 = [&output](std::uint32_t value) {
        for (std::size_t index = 0U; index < sizeof(value); ++index)
            output.put(static_cast<char>((value >> (index * 8U)) & 0xffU));
    };
    /// Writes a legacy frame payload length in the historical little-endian representation.
    /// @param value Unsigned byte count to serialize into the old event-log header.
    const auto write_u64 = [&output](std::uint64_t value) {
        for (std::size_t index = 0U; index < sizeof(value); ++index)
            output.put(static_cast<char>((value >> (index * 8U)) & 0xffU));
    };
    write_u32(1U);
    write_u64(encoded.size());
    write_u32(checksum);
    output.write(encoded.data(), static_cast<std::streamsize>(encoded.size()));
    output.close();
    ASSERT_TRUE(output);

    {
        // Keep the append-only reader and SQLite connection inside this scope so Windows releases their file handles
        // before the temporary legacy project directory is removed below.
        auto recovered = event_store::AppendOnlyLog::open(directory / "events.log");
        ASSERT_TRUE(recovered) << recovered.error().message;
        auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
        ASSERT_TRUE(projection_store->open(project));
        auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
        auto bus = std::make_shared<event_bus::EventBus>();
        projections::ProjectionCoordinator coordinator{*recovered, projection, projection_store, bus};
        ASSERT_TRUE(coordinator.rebuild(project));

        const auto canonical = projection->instruction_at(StorageScaleFixture::address_for(0U));
        ASSERT_TRUE(canonical);
        EXPECT_EQ(canonical->key.entity.value(), "scale-instruction-0");
        EXPECT_EQ(canonical->mnemonic, "call");
        EXPECT_EQ(canonical->bytes.values().size(), 1U);
        EXPECT_EQ(canonical->provenance, "storage_scale_fixture");
        const auto checkpoint = projection_store->checkpoint(project);
        ASSERT_TRUE(checkpoint);
        EXPECT_EQ(checkpoint->value, 1U);
    }

    std::filesystem::remove_all(directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

} // namespace
} // namespace recode::tests::storage_scaling
