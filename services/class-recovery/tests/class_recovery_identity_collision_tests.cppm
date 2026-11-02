// Module purpose: Verify the compact temporary anchor index preserves exact duplicate detection without owning
// replacement anchor or collision-preimage strings.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.identity_collision_tests;

import std;
import recode.core.contracts.class_recovery;
import recode.service.class_recovery.node_identity_collision_index;

namespace recode::services::class_recovery::identity_collision_tests {

using recode::core::contracts::SemanticIdentityStability;
using recode::core::contracts::SemanticNodeIndexEntry;
using recode::core::contracts::SemanticNodeIndexEntryView;
using recode::core::contracts::SemanticNodeIndexTable;
using recode::core::contracts::SemanticNodeKind;
using recode::services::class_recovery::detail::SemanticNodeIdentityCollisionIndex;

/// Builds a direct-handle identity table whose row order differs from occurrence order.
/// @param anchors Exact stable-anchor payloads, one per dense occurrence handle.
/// @return Sorted and lookup-ready node table suitable for collision-index queries.
[[nodiscard]] SemanticNodeIndexTable make_identity_table(std::span<const std::string_view> anchors) {
    SemanticNodeIndexTable nodes;
    for (std::uint32_t occurrence = 0U; occurrence < anchors.size(); ++occurrence) {
        const auto local_id = static_cast<std::uint64_t>(anchors.size() - occurrence);
        nodes.push_back(SemanticNodeIndexEntry{
            0U, SemanticNodeKind::value, local_id, occurrence, std::string{anchors[occurrence]},
            "node-material-" + std::to_string(occurrence), SemanticIdentityStability::canonical});
    }
    nodes.sort();
    if (!nodes.rebuild_occurrence_index())
        throw std::logic_error{"Test identity fixture failed to rebuild its dense occurrence permutation"};
    return nodes;
}

/// Counts random-access identity reads without changing the table's exact view behavior.
struct CountingNodeTable final {
    /// Identity directory inspected by the collision-index algorithm.
    const SemanticNodeIndexTable& nodes;
    /// Number of row-view reads issued through this adapter.
    mutable std::uint64_t access_count{};

    /// Returns the dense occurrence count.
    [[nodiscard]] std::size_t size() const noexcept { return nodes.size(); }

    /// Reads one exact identity view and increments the test-only access counter.
    [[nodiscard]] SemanticNodeIndexEntryView operator[](std::size_t occurrence) const {
        ++access_count;
        return nodes[occurrence];
    }
};

/// Sorting preserves occurrence handles after the durable identity rows are reordered by their local graph keys.
TEST(ClassRecoveryIdentityCollisionIndex, FindsExactDuplicateAnchorsAfterDirectoryReordering) {
    const std::array<std::string_view, 4U> anchors{
        "stable-anchor-z", "stable-anchor-duplicate", "stable-anchor-a", "stable-anchor-duplicate"};
    const auto nodes = make_identity_table(anchors);
    SemanticNodeIdentityCollisionIndex index;
    index.reserve(anchors.size());
    for (std::uint32_t occurrence = 0U; occurrence < anchors.size(); ++occurrence)
        index.add(occurrence, anchors[occurrence]);

    const auto sort_summary = index.sort_by_anchor(nodes);
    const auto duplicate = index.first_duplicate(nodes);
    ASSERT_TRUE(duplicate);
    EXPECT_EQ(*duplicate, (std::pair<std::uint32_t, std::uint32_t>{1U, 3U}));
    EXPECT_EQ(sort_summary.captured_anchor_prefix_count, anchors.size());
    EXPECT_GT(sort_summary.exact_anchor_prefix_tie_comparison_count, 0U);
    EXPECT_EQ(index.occurrence_indices().size(), anchors.size());
    EXPECT_GE(index.capacity_bytes(), anchors.size() * sizeof(std::uint32_t));
}

/// Full string comparison resolves equal captured prefixes without declaring distinct anchors duplicates.
TEST(ClassRecoveryIdentityCollisionIndex, ComparesCompleteAnchorBytesForNearCollisions) {
    constexpr std::string_view first{"psm-node-sha256-v1-0123456789abcdef000000000000000000000000000000000000000000000000"};
    constexpr std::string_view second{"psm-node-sha256-v1-0123456789abcdef000000000000000000000000000000000000000000000001"};
    const std::array<std::string_view, 3U> anchors{
        second,
        "psm-node-sha256-v1-ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff",
        first};
    const auto nodes = make_identity_table(anchors);
    SemanticNodeIdentityCollisionIndex index;
    for (std::uint32_t occurrence = 0U; occurrence < anchors.size(); ++occurrence)
        index.add(occurrence, anchors[occurrence], 0U);

    const auto sort_summary = index.sort_by_anchor(nodes);
    EXPECT_FALSE(index.first_duplicate(nodes));
    EXPECT_GT(sort_summary.exact_anchor_prefix_tie_comparison_count, 0U)
        << "A shared lexical-prefix key must fall back to complete stable-anchor ordering.";
}

/// Captured lexical keys avoid random page-backed reads for distinct anchors, while retaining exact tie checks.
TEST(ClassRecoveryIdentityCollisionIndex, CapturesLexicalKeysBeforeDirectoryPaging) {
    const std::array<std::string_view, 4U> anchors{"alpha", "bravo", "charlie", "delta"};
    const auto nodes = make_identity_table(anchors);
    CountingNodeTable counted_nodes{nodes};
    SemanticNodeIdentityCollisionIndex index;
    for (std::uint32_t occurrence = 0U; occurrence < anchors.size(); ++occurrence)
        index.add(occurrence, anchors[occurrence]);

    const auto sort_summary = index.sort_by_anchor(counted_nodes);

    EXPECT_EQ(sort_summary.captured_anchor_prefix_count, anchors.size());
    EXPECT_EQ(sort_summary.exact_anchor_prefix_tie_comparison_count, 0U);
    EXPECT_EQ(counted_nodes.access_count, 0U)
        << "Distinct captured keys should not reread durable identity rows from the sort comparator or duplicate scan.";
    EXPECT_EQ(sort_summary.prefix_scratch_capacity_bytes, nodes.size() * sizeof(std::uint32_t));
    EXPECT_FALSE(index.first_duplicate(counted_nodes));
}

/// The later cross-table merge needs only sorted handles, so per-occurrence prefix keys should not remain resident.
TEST(ClassRecoveryIdentityCollisionIndex, ReleasesPrefixScratchAndPreservesSortedMergeHandles) {
    const std::array<std::string_view, 4U> anchors{"anchor-d", "anchor-b", "anchor-a", "anchor-c"};
    const auto nodes = make_identity_table(anchors);
    SemanticNodeIdentityCollisionIndex index;
    index.reserve(anchors.size());
    for (std::uint32_t occurrence = 0U; occurrence < anchors.size(); ++occurrence)
        index.add(occurrence, anchors[occurrence]);

    const auto summary = index.sort_by_anchor(nodes);
    ASSERT_FALSE(index.first_duplicate(nodes));
    const std::vector<std::uint32_t> sorted_handles(index.occurrence_indices().begin(),
                                                    index.occurrence_indices().end());
    const auto capacity_before_release = index.capacity_bytes();
    ASSERT_GT(summary.prefix_scratch_capacity_bytes, 0U);

    index.release_anchor_prefix_scratch();

    EXPECT_EQ(index.capacity_bytes(), capacity_before_release - summary.prefix_scratch_capacity_bytes);
    EXPECT_TRUE(std::ranges::equal(index.occurrence_indices(), sorted_handles));
}

/// A malformed staged handle is rejected before row access, and explicit release relinquishes its allocation.
TEST(ClassRecoveryIdentityCollisionIndex, RejectsInvalidHandlesAndReleasesScratch) {
    const std::array<std::string_view, 1U> anchors{"stable-anchor"};
    const auto nodes = make_identity_table(anchors);
    SemanticNodeIdentityCollisionIndex index;
    index.reserve(8U);
    index.add(0U, "stable-anchor");

    const SemanticNodeIndexTable empty_nodes;
    EXPECT_THROW(static_cast<void>(index.sort_by_anchor(empty_nodes)), std::logic_error);
    EXPECT_GE(index.capacity_bytes(), 8U * sizeof(std::uint32_t) + 8U * sizeof(std::uint32_t));
    index.release();
    EXPECT_TRUE(index.occurrence_indices().empty());
    EXPECT_EQ(index.capacity_bytes(), 0U);
}

} // namespace recode::services::class_recovery::identity_collision_tests
