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

} // namespace
} // namespace recode::tests::storage_scaling
