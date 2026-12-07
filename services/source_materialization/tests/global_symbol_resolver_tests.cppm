// Module purpose: Verifies bounded identity recovery and deterministic synthetic-global selection.
// Lookup callbacks model the exact indexed batches supplied by runtime.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.global_symbol_resolver;

import recode.core;
import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace core = recode::core;

namespace {

[[nodiscard]] core::Symbol symbol(std::string id, std::string name, core::SymbolKind kind,
                                  std::uint64_t address, std::string type_id, bool primary = false) {
    core::Symbol value;
    value.id = core::EntityId{std::move(id)};
    value.name = std::move(name);
    value.kind = kind;
    value.address = core::Address{core::AddressSpaceId{"ram"}, address};
    value.primary = primary;
    if (!type_id.empty())
        value.data_type = core::DataTypeId{std::move(type_id)};
    return value;
}

} // namespace

TEST(SourceMaterializationGlobalSymbolResolver, RetainsWidthWithoutInventingType) {
    core::GeneratedGlobalSymbol current{"symbol.named", "state", {}, "ram", 0x1234U, 0U};
    const core::GeneratedGlobalSymbol native{"symbol.named", "old_state", {}, "ram", 0x1234U, 8U};
    EXPECT_TRUE(source::GlobalSymbolResolver::merge_missing_type_evidence(current, native));
    EXPECT_EQ(current.size, 8U);
    EXPECT_TRUE(current.type_id.empty());
    EXPECT_EQ(current.name, "state");
}

TEST(GlobalSymbolResolver, ResolvesOnlyRequestedDirectAndSyntheticIdentitiesInBoundedBatches) {
    const std::vector<std::string> requested{
        "project.direct", "global.ram.0x1000", "global.ram.0x1001", "global.ram.0xinvalid"};
    std::size_t address_queries{};
    std::size_t size_queries{};
    SourceMaterializationService service;
    const auto resolved = service.resolve_global_symbol_identities(
        {.requested_ids = requested,
         .lookup_by_identity = [](std::span<const std::string> ids) -> core::Result<std::vector<core::Symbol>> {
             EXPECT_EQ(ids.size(), 4U);
             return std::vector<core::Symbol>{symbol("project.direct", "direct", core::SymbolKind::data,
                                                      0x2000U, "type.direct", true)};
         },
         .lookup_by_address = [&address_queries](core::SymbolKind kind,
                                                 std::span<const core::AddressRange> ranges)
             -> core::Result<std::vector<core::Symbol>> {
             ++address_queries;
             EXPECT_LE(ranges.size(), 1U);
             std::vector<core::Symbol> result;
             for (const auto& range : ranges) {
                 const auto address = range.start.offset;
                 if (address == 0x1000U && kind == core::SymbolKind::data) {
                     result.push_back(symbol("data.secondary", "secondary", kind, address, "type.secondary"));
                     result.push_back(symbol("data.primary", "selected_data", kind, address, "type.data", true));
                 } else if (address == 0x1000U && kind == core::SymbolKind::label) {
                     result.push_back(symbol("label.primary", "label", kind, address, "type.label", true));
                 } else if (address == 0x1001U && kind == core::SymbolKind::label) {
                     result.push_back(symbol("label.only", "label_only", kind, address, "type.label"));
                 }
             }
             return result;
         },
         .lookup_type_sizes = [&size_queries](std::span<const std::string> ids)
             -> core::Result<std::vector<std::pair<std::string, std::uint64_t>>> {
             ++size_queries;
             EXPECT_LE(ids.size(), 2U);
             std::vector<std::pair<std::string, std::uint64_t>> result;
             for (const auto& id : ids) {
                 if (id == "type.data")
                     result.emplace_back(id, static_cast<std::uint64_t>(std::numeric_limits<std::uint32_t>::max()) + 4U);
                 else
                     result.emplace_back(id, 8U);
             }
             return result;
         },
         .maximum_address_ranges_per_batch = 1U,
         .maximum_type_ids_per_batch = 2U});

    ASSERT_TRUE(resolved.has_value());
    EXPECT_EQ(address_queries, 4U);
    EXPECT_EQ(size_queries, 2U);
    ASSERT_EQ(resolved->symbols.size(), 3U);
    EXPECT_EQ(resolved->symbols.at("project.direct").name, "direct");
    const auto& data = resolved->symbols.at("global.ram.0x1000");
    EXPECT_EQ(data.name, "selected_data");
    EXPECT_EQ(data.type_id, "type.data");
    EXPECT_EQ(data.size, std::numeric_limits<std::uint32_t>::max());
    EXPECT_EQ(resolved->symbols.at("global.ram.0x1001").name, "label_only");
    EXPECT_FALSE(resolved->symbols.contains("global.ram.0xinvalid"));
}

TEST(GlobalSymbolResolver, RejectsExpandedLookupBudgetsBeforeCallingTheProvider) {
    bool invoked{};
    SourceMaterializationService service;
    const auto resolved = service.resolve_global_symbol_identities(
        {.lookup_by_identity = [&invoked](std::span<const std::string>) -> core::Result<std::vector<core::Symbol>> {
             invoked = true;
             return std::vector<core::Symbol>{};
         },
         .lookup_by_address = [&invoked](core::SymbolKind, std::span<const core::AddressRange>)
             -> core::Result<std::vector<core::Symbol>> {
             invoked = true;
             return std::vector<core::Symbol>{};
         },
         .lookup_type_sizes = [&invoked](std::span<const std::string>)
             -> core::Result<std::vector<std::pair<std::string, std::uint64_t>>> {
             invoked = true;
             return std::vector<std::pair<std::string, std::uint64_t>>{};
         },
         .maximum_address_ranges_per_batch = 129U});

    ASSERT_FALSE(resolved.has_value());
    EXPECT_EQ(resolved.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_FALSE(invoked);
}

TEST(GlobalSymbolResolver, MergesArtifactTypeEvidenceWithoutReplacingCurrentProjectPresentation) {
    core::GeneratedGlobalSymbol current{"global.ram.0x1000", "current_name", {}, "ram", 0x1000U, 1U, "current_ns"};
    const core::GeneratedGlobalSymbol recovered{"global.ram.0x1000", "artifact_name", "type.undefined4", "ram",
                                                  0x1000U, 4U, "artifact_ns"};

    EXPECT_TRUE(GlobalSymbolResolver::merge_missing_type_evidence(current, recovered));
    EXPECT_EQ(current.name, "current_name");
    EXPECT_EQ(current.namespace_name, "current_ns");
    EXPECT_EQ(current.type_id, "type.undefined4");
    EXPECT_EQ(current.size, 4U);
    EXPECT_FALSE(GlobalSymbolResolver::merge_missing_type_evidence(current, recovered));
}

TEST(GlobalSymbolResolver, MergesOnlySelectedExactRootDataObjectTypeEvidence) {
    core::GeneratedGlobalSymbol current{"global.ram.0x1000", "current_name", {}, "ram", 0x1000U, 1U,
                                         "current_ns"};
    core::DataObject object;
    object.id = core::EntityId{"Data:root"};
    object.range = {core::Address{core::AddressSpaceId{"ram"}, 0x1000U},
                    core::Address{core::AddressSpaceId{"ram"}, 0x1003U}};
    object.type_state = core::FactState::present;
    object.type = core::DataTypeId{"type.undefined4"};
    object.selection = core::CandidateSelectionState::selected;

    EXPECT_TRUE(GlobalSymbolResolver::merge_data_object_type_evidence(current, object, 4U));
    EXPECT_EQ(current.name, "current_name");
    EXPECT_EQ(current.namespace_name, "current_ns");
    EXPECT_EQ(current.type_id, "type.undefined4");
    EXPECT_EQ(current.size, 4U);
    EXPECT_FALSE(GlobalSymbolResolver::merge_data_object_type_evidence(current, object, 4U));

    core::GeneratedGlobalSymbol unmatched{"global.ram.0x2000", "other", {}, "ram", 0x2000U, 0U, {}};
    EXPECT_FALSE(GlobalSymbolResolver::merge_data_object_type_evidence(unmatched, object, 4U));
    EXPECT_TRUE(unmatched.type_id.empty());
}

TEST(GlobalSymbolResolver, RejectsArtifactTypeEvidenceForDifferentGlobalIdentityOrAddress) {
    core::GeneratedGlobalSymbol current{"global.ram.0x1000", "current_name", {}, "ram", 0x1000U, 1U, {}};
    const core::GeneratedGlobalSymbol recovered{"global.ram.0x2000", "artifact_name", "type.undefined4", "ram",
                                                  0x2000U, 4U, {}};

    EXPECT_FALSE(GlobalSymbolResolver::merge_missing_type_evidence(current, recovered));
    EXPECT_TRUE(current.type_id.empty());
    EXPECT_EQ(current.size, 1U);
}

TEST(GlobalSymbolResolver, OmitsCodeLabelsThatAliasExactFunctionEntries) {
    const std::vector<std::string> requested{"label.function-entry", "label.data-address"};
    std::size_t function_lookup_count{};
    SourceMaterializationService service;
    const auto resolved = service.resolve_global_symbol_identities(
        {.requested_ids = requested,
         .lookup_by_identity = [](std::span<const std::string> ids) -> core::Result<std::vector<core::Symbol>> {
             EXPECT_EQ(ids.size(), 2U);
             return std::vector<core::Symbol>{
                 symbol("label.function-entry", "code_alias", core::SymbolKind::label, 0x1400U, {}),
                 symbol("label.data-address", "data_label", core::SymbolKind::label, 0x2400U, {}),
             };
         },
         .lookup_by_address = [](core::SymbolKind, std::span<const core::AddressRange>)
             -> core::Result<std::vector<core::Symbol>> { return std::vector<core::Symbol>{}; },
         .lookup_type_sizes = [](std::span<const std::string>)
             -> core::Result<std::vector<std::pair<std::string, std::uint64_t>>> {
             return std::vector<std::pair<std::string, std::uint64_t>>{};
         },
         .lookup_function_entries = [&function_lookup_count](std::span<const core::Address> addresses)
             -> core::Result<std::vector<core::Address>> {
             ++function_lookup_count;
             EXPECT_EQ(addresses.size(), 2U);
             return std::vector<core::Address>{core::Address{core::AddressSpaceId{"ram"}, 0x1400U}};
         }});

    ASSERT_TRUE(resolved.has_value());
    EXPECT_EQ(function_lookup_count, 1U);
    EXPECT_FALSE(resolved->symbols.contains("label.function-entry"));
    ASSERT_TRUE(resolved->symbols.contains("label.data-address"));
    EXPECT_EQ(resolved->symbols.at("label.data-address").name, "data_label");
}

} // namespace recode::services::source_materialization::tests
