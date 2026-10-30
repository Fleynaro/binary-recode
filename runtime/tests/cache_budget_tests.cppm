// Module purpose: Verifies the shared runtime cache ledger's admission limits and lease lifetime without allocating
// large buffers or starting any cache-scale workload.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests.cache_budget;

import recode.runtime.storage.cache_budget;
import std;

namespace recode::runtime::tests {
namespace storage = recode::runtime::storage;

/// Confirms that aggregate, category, and sequential-scan limits reject bytes without corrupting existing leases.
TEST(RuntimeCacheBudget, EnforcesAggregateAndScanReserveLimits) {
    storage::CacheBudgetLimits limits;
    limits.total_resident_bytes = 64U;
    limits.total_compressed_bytes = 16U;
    limits.total_mapped_bytes = 32U;
    limits.interactive_reserve_bytes = 16U;
    limits.bounded_transient_reserve_bytes = 0U;
    limits.category_limits.fill(storage::CacheFootprint{64U, 16U, 32U});
    limits.category_limits[static_cast<std::size_t>(storage::CacheCategory::listing_chunks)] =
        storage::CacheFootprint{64U, 8U, 16U};
    storage::CacheBudgetManager manager{limits};

    auto listing = manager.try_reserve(storage::CacheCategory::listing_chunks, {24U, 4U, 8U},
                                       storage::CacheAccessPattern::interactive);
    ASSERT_TRUE(listing.has_value());
    EXPECT_FALSE(manager.try_reserve(storage::CacheCategory::decoded_instructions, {25U, 0U, 0U},
                                     storage::CacheAccessPattern::sequential_scan)
                     .has_value());

    auto generated = manager.try_reserve(storage::CacheCategory::generated_artifacts, {40U, 2U, 3U},
                                         storage::CacheAccessPattern::interactive);
    ASSERT_TRUE(generated.has_value());
    const auto full = manager.snapshot();
    EXPECT_EQ(full.total.resident_bytes, 64U);
    EXPECT_EQ(full.total.compressed_bytes, 6U);
    EXPECT_EQ(full.total.mapped_bytes, 11U);
    EXPECT_FALSE(listing->grow({1U, 0U, 0U}, storage::CacheAccessPattern::interactive));
    EXPECT_FALSE(listing->grow({0U, 5U, 0U}, storage::CacheAccessPattern::interactive));
    EXPECT_FALSE(listing->grow({0U, 0U, 9U}, storage::CacheAccessPattern::interactive));

    generated->reset();
    EXPECT_TRUE(listing->grow({32U, 0U, 0U}, storage::CacheAccessPattern::interactive));
    EXPECT_EQ(manager.snapshot().total.resident_bytes, 56U);
}

/// Confirms move-only leases release exactly once while a pinned cache owner keeps its charge alive.
TEST(RuntimeCacheBudget, TransfersAndReleasesReservationsWithLeaseOwnership) {
    storage::CacheBudgetLimits limits;
    limits.total_resident_bytes = 48U;
    limits.total_compressed_bytes = 0U;
    limits.total_mapped_bytes = 0U;
    limits.interactive_reserve_bytes = 0U;
    limits.bounded_transient_reserve_bytes = 0U;
    limits.category_limits.fill(storage::CacheFootprint{48U, 0U, 0U});
    storage::CacheBudgetManager manager{limits};

    {
        auto first = manager.try_reserve(storage::CacheCategory::listing_chunks, {20U, 0U, 0U},
                                         storage::CacheAccessPattern::interactive);
        ASSERT_TRUE(first.has_value());
        auto pinned = std::move(*first);
        EXPECT_EQ(manager.snapshot().total.resident_bytes, 20U);
        EXPECT_FALSE(manager.try_reserve(storage::CacheCategory::generated_artifacts, {29U, 0U, 0U},
                                         storage::CacheAccessPattern::interactive)
                         .has_value());
        pinned.reset();
        EXPECT_EQ(manager.snapshot().total.resident_bytes, 0U);
    }

    EXPECT_TRUE(manager.try_reserve(storage::CacheCategory::generated_artifacts, {48U, 0U, 0U},
                                    storage::CacheAccessPattern::interactive)
                    .has_value());
}

/// Confirms retained and active scan scopes leave room for the selected-function transient window.
TEST(RuntimeCacheBudget, LeavesBoundedTransientListingHeadroomBesideRetainedScanScopes) {
    storage::CacheBudgetManager manager;
    constexpr std::uint64_t scope_resident_bytes{31'372'708ULL};
    std::vector<storage::CacheBudgetLease> decompilation_scopes;
    decompilation_scopes.reserve(6U);

    // Six overlapping ~31.4 MB scopes match the measured active work plus retained groups during report generation.
    for (std::size_t worker = 0U; worker < 6U; ++worker) {
        auto lease = manager.try_reserve(storage::CacheCategory::listing_chunks,
                                         {scope_resident_bytes, 0U, 0U},
                                         storage::CacheAccessPattern::sequential_scan);
        ASSERT_TRUE(lease.has_value()) << "decompilation worker " << worker;
        decompilation_scopes.push_back(std::move(*lease));
    }

    // An ordinary Listing page stays within the retained-cache share.
    auto interactive_page = manager.try_reserve(storage::CacheCategory::listing_chunks,
                                                {scope_resident_bytes, 0U, 0U},
                                                storage::CacheAccessPattern::interactive);
    ASSERT_TRUE(interactive_page.has_value());
    // The selection window borrows the reserved transient share without increasing the process bound.
    auto selection_window = manager.try_reserve(storage::CacheCategory::listing_chunks,
                                                {scope_resident_bytes, 0U, 0U},
                                                storage::CacheAccessPattern::bounded_transient);
    ASSERT_TRUE(selection_window.has_value());
    EXPECT_EQ(manager.limits().total_resident_bytes, 512ULL * 1024ULL * 1024ULL);
    EXPECT_EQ(manager.limits().category_limits[static_cast<std::size_t>(storage::CacheCategory::listing_chunks)]
                  .resident_bytes,
              512ULL * 1024ULL * 1024ULL);
    EXPECT_EQ(manager.snapshot().by_category[static_cast<std::size_t>(storage::CacheCategory::listing_chunks)]
                  .resident_bytes,
              scope_resident_bytes * 8U);
}

/// Confirms ordinary cache owners cannot consume the space needed for one bounded instruction-window read.
TEST(RuntimeCacheBudget, RetainedInteractiveCachesLeaveTransientReadReserve) {
    storage::CacheBudgetLimits limits;
    limits.total_resident_bytes = 256U;
    limits.total_compressed_bytes = 0U;
    limits.total_mapped_bytes = 0U;
    limits.interactive_reserve_bytes = 64U;
    limits.bounded_transient_reserve_bytes = 32U;
    limits.category_limits.fill(storage::CacheFootprint{256U, 0U, 0U});
    storage::CacheBudgetManager manager{limits};

    auto retained = manager.try_reserve(storage::CacheCategory::generated_artifacts, {224U, 0U, 0U},
                                        storage::CacheAccessPattern::interactive);
    ASSERT_TRUE(retained.has_value());
    EXPECT_FALSE(manager.try_reserve(storage::CacheCategory::generated_artifacts, {1U, 0U, 0U},
                                     storage::CacheAccessPattern::interactive)
                     .has_value());

    auto selected_function = manager.try_reserve(storage::CacheCategory::listing_chunks, {32U, 0U, 0U},
                                                 storage::CacheAccessPattern::bounded_transient);
    ASSERT_TRUE(selected_function.has_value());
    EXPECT_EQ(manager.snapshot().total.resident_bytes, 256U);
}

} // namespace recode::runtime::tests
