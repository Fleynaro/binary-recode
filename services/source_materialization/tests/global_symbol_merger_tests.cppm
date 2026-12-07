// Module purpose: Verifies address-based global declaration ownership and alias selection.
// Candidate rows are bounded domain snapshots; no project query, cache, or RPC layer is involved.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.global_symbol_merger;

import recode.core;
import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace core = recode::core;

namespace {

[[nodiscard]] core::Symbol project_symbol(std::string id, std::string name, std::uint64_t address,
                                          bool typed, bool primary, std::int32_t priority) {
    core::Symbol symbol;
    symbol.id = core::EntityId{std::move(id)};
    symbol.address = core::Address{core::AddressSpaceId{"ram"}, address};
    symbol.name = std::move(name);
    symbol.kind = core::SymbolKind::data;
    symbol.primary = primary;
    symbol.source_priority = priority;
    if (typed)
        symbol.data_type = core::DataTypeId{"type.player"};
    return symbol;
}

[[nodiscard]] core::GeneratedGlobalSymbol generated_symbol(std::string id, std::string name, std::uint64_t address,
                                                           std::uint32_t size = 0U) {
    return core::GeneratedGlobalSymbol{std::move(id), std::move(name), {}, "ram", address, size, {}};
}

} // namespace

TEST(GlobalSymbolMerger, UsesTheBestProjectIdentityAndKeepsArtifactAliases) {
    std::map<std::string, core::GeneratedGlobalSymbol> artifacts;
    artifacts.emplace("symbol.primary", generated_symbol("symbol.primary", "stale_name", 0x2000U));
    artifacts.emplace("artifact.alias", generated_symbol("artifact.alias", "artifact_name", 0x2000U, 4U));
    artifacts.emplace("artifact.separate", generated_symbol("artifact.separate", "unrelated", 0x3000U, 2U));
    const std::vector<core::Symbol> project_symbols{
        project_symbol("symbol.decorated", "decorated_name", 0x2000U, true, false, 50),
        project_symbol("symbol.primary", "player", 0x2000U, true, true, 10),
    };
    SourceMaterializationService service;
    const auto merged = service.merge_global_symbols(
        {.artifact_symbols = std::move(artifacts),
         .project_symbols = project_symbols,
         .project_type_size = [](std::string_view type_id) { return type_id == "type.player" ? 12U : 0U; }});

    ASSERT_TRUE(merged.has_value());
    ASSERT_EQ(merged->symbols.size(), 4U);
    EXPECT_EQ(merged->symbols.at("symbol.primary").name, "player");
    EXPECT_EQ(merged->symbols.at("symbol.primary").type_id, "type.player");
    EXPECT_EQ(merged->symbols.at("symbol.primary").size, 12U);
    EXPECT_EQ(merged->aliases.at("symbol.decorated"), "symbol.primary");
    EXPECT_EQ(merged->aliases.at("artifact.alias"), "symbol.primary");
    EXPECT_TRUE(merged->symbols.contains("artifact.separate"));
}

TEST(GlobalSymbolMerger, UsesLargestArtifactExtentThenStableIdentityWhenNoProjectRowExists) {
    std::map<std::string, core::GeneratedGlobalSymbol> artifacts;
    artifacts.emplace("artifact.small", generated_symbol("artifact.small", "small", 0x4000U, 2U));
    artifacts.emplace("artifact.large", generated_symbol("artifact.large", "large", 0x4000U, 8U));
    artifacts.emplace("artifact.tie", generated_symbol("artifact.tie", "tie", 0x4000U, 8U));
    SourceMaterializationService service;
    const auto merged = service.merge_global_symbols({.artifact_symbols = std::move(artifacts)});

    ASSERT_TRUE(merged.has_value());
    EXPECT_EQ(merged->aliases.at("artifact.small"), "artifact.large");
    EXPECT_EQ(merged->aliases.at("artifact.tie"), "artifact.large");
}

TEST(GlobalSymbolMerger, PreservesNativeExtentOfUntypedCanonicalSymbol) {
    std::map<std::string, core::GeneratedGlobalSymbol> artifacts;
    artifacts.emplace("symbol.named", generated_symbol("symbol.named", "old", 0x4000U, 8U));
    const std::vector<core::Symbol> project_symbols{
        project_symbol("symbol.named", "current", 0x4000U, false, true, 10)};
    SourceMaterializationService service;
    const auto merged = service.merge_global_symbols(
        {.artifact_symbols = std::move(artifacts), .project_symbols = project_symbols});
    ASSERT_TRUE(merged);
    EXPECT_EQ(merged->symbols.at("symbol.named").name, "current");
    EXPECT_EQ(merged->symbols.at("symbol.named").size, 8U);
}

TEST(GlobalSymbolMerger, RejectsCandidateCountsAboveTheConfiguredBound) {
    SourceMaterializationService service;
    const auto merged = service.merge_global_symbols({.maximum_candidates = 0U});

    ASSERT_FALSE(merged.has_value());
    EXPECT_EQ(merged.error().code, core::DiagnosticCode::invalid_argument);
}

} // namespace recode::services::source_materialization::tests
