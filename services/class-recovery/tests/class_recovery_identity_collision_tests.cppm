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

/// Sorting preserves occurrence handles after the durable identity rows are reordered by their local graph keys.
TEST(ClassRecoveryIdentityCollisionIndex, FindsExactDuplicateAnchorsAfterDirectoryReordering) {
    const std::array<std::string_view, 4U> anchors{
        "stable-anchor-z", "stable-anchor-duplicate", "stable-anchor-a", "stable-anchor-duplicate"};
    const auto nodes = make_identity_table(anchors);
    SemanticNodeIdentityCollisionIndex index;
    index.reserve(anchors.size());
    index.add(3U);
    index.add(2U);
    index.add(0U);
    index.add(1U);

    index.sort_by_anchor(nodes);
    const auto duplicate = index.first_duplicate(nodes);
    ASSERT_TRUE(duplicate);
    EXPECT_EQ(*duplicate, (std::pair<std::uint32_t, std::uint32_t>{1U, 3U}));
    EXPECT_EQ(index.occurrence_indices().size(), anchors.size());
    EXPECT_GE(index.capacity_bytes(), anchors.size() * sizeof(std::uint32_t));
}

/// Full string comparison resolves equal 64-bit-looking prefixes without declaring distinct anchors duplicates.
TEST(ClassRecoveryIdentityCollisionIndex, ComparesCompleteAnchorBytesForNearCollisions) {
    constexpr std::string_view first{"psm-node-sha256-v1-0123456789abcdef000000000000000000000000000000000000000000000000"};
    constexpr std::string_view second{"psm-node-sha256-v1-0123456789abcdef000000000000000000000000000000000000000000000001"};
    const std::array<std::string_view, 3U> anchors{second, "another-anchor", first};
    const auto nodes = make_identity_table(anchors);
    SemanticNodeIdentityCollisionIndex index;
    for (std::uint32_t occurrence = 0U; occurrence < anchors.size(); ++occurrence)
        index.add(occurrence);

    index.sort_by_anchor(nodes);
    EXPECT_FALSE(index.first_duplicate(nodes));
}

/// A malformed staged handle is rejected before row access, and explicit release relinquishes its allocation.
TEST(ClassRecoveryIdentityCollisionIndex, RejectsInvalidHandlesAndReleasesScratch) {
    const std::array<std::string_view, 1U> anchors{"stable-anchor"};
    const auto nodes = make_identity_table(anchors);
    SemanticNodeIdentityCollisionIndex index;
    index.reserve(8U);
    index.add(1U);

    EXPECT_THROW(index.sort_by_anchor(nodes), std::logic_error);
    EXPECT_GE(index.capacity_bytes(), 8U * sizeof(std::uint32_t));
    index.release();
    EXPECT_TRUE(index.occurrence_indices().empty());
    EXPECT_EQ(index.capacity_bytes(), 0U);
}

} // namespace recode::services::class_recovery::identity_collision_tests
