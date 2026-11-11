// Module purpose: Verifies canonical and alias global overlay precedence.
// The policy is exercised without project storage, locking, or RPC dependencies.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.global_symbol_policy;

import recode.core;
import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace core = recode::core;

TEST(GlobalSymbolPolicy, PrefersMatchingCanonicalOverridesAndDoesNotVisitAliasesUnnecessarily) {
    core::GeneratedGlobalSymbol symbol{"global.canonical", "old_name", {}, "ram", 0x1000U, 4U, {}};
    bool aliases_visited{};
    SourceMaterializationService service;
    const auto result = service.apply_global_symbol_overlay(
        {.symbol = symbol,
         .name_override_for_identity = [](std::string_view id)
             -> std::optional<std::pair<std::string, std::string>> {
             if (id == "global.canonical")
                 return std::pair{std::string{"old_name"}, std::string{"new_name"}};
             return std::nullopt;
         },
         .type_override_for_identity = [](std::string_view id) -> std::optional<std::string> {
             return id == "global.canonical" ? std::optional<std::string>{"type.direct"} : std::nullopt;
         },
         .visit_aliases = [&aliases_visited](std::string_view,
                                             const std::function<bool(std::string_view)>& visitor) {
             aliases_visited = true;
             static_cast<void>(visitor("global.alias"));
         }});

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(symbol.name, "new_name");
    EXPECT_EQ(symbol.type_id, "type.direct");
    EXPECT_FALSE(aliases_visited);
}

TEST(GlobalSymbolPolicy, IgnoresStaleCanonicalRenameAndUsesFirstMatchingAliasOverrides) {
    core::GeneratedGlobalSymbol symbol{"global.canonical", "stable_name", {}, "ram", 0x2000U, 2U, {}};
    std::vector<std::string> visited_aliases;
    SourceMaterializationService service;
    const auto result = service.apply_global_symbol_overlay(
        {.symbol = symbol,
         .name_override_for_identity = [](std::string_view id)
             -> std::optional<std::pair<std::string, std::string>> {
             if (id == "global.canonical")
                 return std::pair{std::string{"old_project_name"}, std::string{"stale_name"}};
             if (id == "global.alias.first")
                 return std::pair{std::string{"stable_name"}, std::string{"renamed_alias"}};
             return std::nullopt;
         },
         .type_override_for_identity = [](std::string_view id) -> std::optional<std::string> {
             return id == "global.alias.second" ? std::optional<std::string>{"type.alias"} : std::nullopt;
         },
         .visit_aliases = [&visited_aliases](std::string_view,
                                             const std::function<bool(std::string_view)>& visitor) {
             for (const auto alias : {std::string_view{"global.alias.first"}, std::string_view{"global.alias.second"},
                                      std::string_view{"global.alias.unvisited"}}) {
                 visited_aliases.emplace_back(alias);
                 if (!visitor(alias))
                     break;
             }
         }});

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(symbol.name, "renamed_alias");
    EXPECT_EQ(symbol.type_id, "type.alias");
    EXPECT_EQ(visited_aliases, (std::vector<std::string>{"global.alias.first", "global.alias.second"}));
}

TEST(GlobalSymbolPolicy, UsesPrimitiveFallbackOnlyWhenNoProjectOrSessionTypeExists) {
    core::GeneratedGlobalSymbol symbol{"global.untyped", "raw", {}, "ram", 0x3000U, 8U, {}};
    SourceMaterializationService service;
    const auto result = service.apply_global_symbol_overlay(
        {.symbol = symbol,
         .name_override_for_identity = [](std::string_view)
             -> std::optional<std::pair<std::string, std::string>> { return std::nullopt; },
         .type_override_for_identity = [](std::string_view) -> std::optional<std::string> { return std::nullopt; },
         .visit_aliases = [](std::string_view, const std::function<bool(std::string_view)>&) {}});

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(symbol.type_id, "type.uint8");
    EXPECT_TRUE(GlobalSymbolPolicy::primitive_type_id(5U).empty());
}

} // namespace recode::services::source_materialization::tests
