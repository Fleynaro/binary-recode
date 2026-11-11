// Module purpose: Verifies stable append-only assignment of canonical global declarations to generated header shards.
// Requests borrow one bounded symbol snapshot and contain only the owner checks supplied by the runtime caller.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.global_shard_planner;

import recode.core;
import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace core = recode::core;

namespace {

[[nodiscard]] core::GeneratedGlobalSymbol symbol(std::string id, std::string name, std::uint64_t address,
                                                  std::string space = "ram") {
    return core::GeneratedGlobalSymbol{std::move(id), std::move(name), {}, std::move(space), address, 4U, {}};
}

} // namespace

TEST(GlobalShardPlanner, AppendsInStableAddressOrderAndKeepsExistingAssignments) {
    const std::vector<core::GeneratedGlobalSymbol> symbols{
        symbol("global.30", "third", 0x30U),
        symbol("global.10", "first", 0x10U),
        symbol("global.20", "second", 0x20U),
    };
    SourceMaterializationService service;
    const auto plan = service.plan_global_source_shards({
        .candidate_count = symbols.size(),
        .visit_candidates = [&symbols](const auto& visit) {
            for (const auto& item : symbols)
                visit(item);
        },
        .existing_member_counts = {{0U, 2U}, {1U, 1U}},
        .maximum_members_per_shard = 2U,
    });

    ASSERT_TRUE(plan.has_value());
    ASSERT_EQ(plan->assignments.size(), 3U);
    EXPECT_EQ(plan->assignments[0].symbol, &symbols[1]);
    EXPECT_EQ(plan->assignments[0].shard_index, 1U);
    EXPECT_EQ(plan->assignments[1].symbol, &symbols[2]);
    EXPECT_EQ(plan->assignments[1].shard_index, 2U);
    EXPECT_EQ(plan->assignments[2].symbol, &symbols[0]);
    EXPECT_EQ(plan->assignments[2].shard_index, 2U);
}

TEST(GlobalShardPlanner, SkipsAliasesAndBothIndexedAndLegacyOwners) {
    const std::vector<core::GeneratedGlobalSymbol> symbols{
        symbol("alias.global", "alias", 0x10U),
        symbol("indexed.global", "indexed", 0x20U),
        symbol("legacy.global", "legacy", 0x30U),
        symbol("new.global", "new", 0x40U),
    };
    SourceMaterializationService service;
    const auto plan = service.plan_global_source_shards({
        .candidate_count = symbols.size(),
        .visit_candidates = [&symbols](const auto& visit) {
            for (const auto& item : symbols)
                visit(item);
        },
        .is_alias = [](std::string_view id) { return id == "alias.global"; },
        .has_indexed_owner = [](std::string_view id) { return id == "indexed.global"; },
        .has_legacy_file_owner = [](std::string_view id) { return id == "legacy.global"; },
    });

    ASSERT_TRUE(plan.has_value());
    ASSERT_EQ(plan->assignments.size(), 1U);
    EXPECT_EQ(plan->assignments.front().symbol, &symbols.back());
    EXPECT_EQ(plan->assignments.front().shard_index, 0U);
}

TEST(GlobalShardPlanner, RejectsOverBudgetCandidatesAndOversizedExistingShards) {
    SourceMaterializationService service;
    const auto too_many = service.plan_global_source_shards({.candidate_count = 2U, .maximum_candidates = 1U});
    ASSERT_FALSE(too_many.has_value());

    const auto too_large = service.plan_global_source_shards({
        .existing_member_counts = {{0U, 2U}},
        .maximum_members_per_shard = 1U,
    });
    ASSERT_FALSE(too_large.has_value());
}

} // namespace recode::services::source_materialization::tests
