// Module purpose: Verifies canonical global-owner selection and stable shard normalization.
// Inputs model selected project file layouts; no persistence is mutated by the planner.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.global_shard_ownership;

import recode.core;
import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace core = recode::core;

namespace {

[[nodiscard]] core::GeneratedSourceFileMember global_member(std::string id) {
    return {core::GeneratedSourceEntityKind::global, std::move(id), core::GeneratedSourceEntityRole::declaration};
}

[[nodiscard]] core::GeneratedSourceFile shard_file(std::string id, std::string path,
                                                   std::vector<core::GeneratedSourceFileMember> members) {
    core::GeneratedSourceFile file;
    file.id = std::move(id);
    file.relative_path = std::move(path);
    file.kind = core::GeneratedSourceFileKind::header;
    file.members = std::move(members);
    return file;
}

} // namespace

TEST(GlobalShardOwnershipPlanner, PrefersCanonicalOwnersAndRemovesAliasAndDuplicateMemberships) {
    std::map<std::size_t, core::GeneratedSourceFile> files;
    files.emplace(0U, shard_file("shard.0", "globals/default.h",
                                 {global_member("alias.player"), global_member("alias.player")}));
    files.emplace(1U, shard_file("shard.1", "globals/default_1.h", {global_member("canonical.player")}));
    files.emplace(2U, shard_file("shard.2", "globals/default_2.h", {global_member("alias.orphan")}));
    files.emplace(3U, shard_file("shard.3", "globals/default_3.h", {global_member("canonical.player")}));
    SourceMaterializationService service;
    const auto normalized = service.normalize_global_shard_ownership(
        {.files_by_shard = std::move(files),
         .canonical_alias_for_identity = [](std::string_view id) -> std::optional<std::string> {
             if (id == "alias.player")
                 return "canonical.player";
             if (id == "alias.orphan")
                 return "canonical.orphan";
             return std::nullopt;
         }});

    ASSERT_TRUE(normalized.has_value());
    ASSERT_EQ(normalized->files_by_shard.size(), 4U);
    EXPECT_TRUE(normalized->files_by_shard.at(0U).members.empty());
    ASSERT_EQ(normalized->files_by_shard.at(1U).members.size(), 1U);
    EXPECT_EQ(normalized->files_by_shard.at(1U).members.front().entity_id, "canonical.player");
    ASSERT_EQ(normalized->files_by_shard.at(2U).members.size(), 1U);
    EXPECT_EQ(normalized->files_by_shard.at(2U).members.front().entity_id, "canonical.orphan");
    EXPECT_TRUE(normalized->files_by_shard.at(3U).members.empty());
    EXPECT_EQ(normalized->existing_global_owner_ids,
              (std::set<std::string>{"canonical.orphan", "canonical.player"}));
    EXPECT_EQ(normalized->changed_shards, (std::set<std::size_t>{0U, 2U, 3U}));
}

TEST(GlobalShardOwnershipPlanner, RejectsOversizedFileInventoriesBeforeNormalization) {
    std::map<std::size_t, core::GeneratedSourceFile> files;
    files.emplace(0U, shard_file("shard.0", "globals/default.h", {}));
    bool alias_lookup_called{};
    SourceMaterializationService service;
    const auto normalized = service.normalize_global_shard_ownership(
        {.files_by_shard = std::move(files),
         .canonical_alias_for_identity = [&alias_lookup_called](std::string_view)
             -> std::optional<std::string> {
             alias_lookup_called = true;
             return std::nullopt;
         },
         .maximum_files = 1U,
         .maximum_members = 0U});

    ASSERT_FALSE(normalized.has_value());
    EXPECT_EQ(normalized.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_FALSE(alias_lookup_called);
}

} // namespace recode::services::source_materialization::tests
