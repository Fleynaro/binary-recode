// Module purpose: Tests the service contract over bounded, revision-pinned canonical/native snapshots.
// The suite exercises file output, content fingerprints, include identities, source maps, cancellation, and limits.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.materialization_service;

import recode.core;
import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace service = recode::services::source_materialization;

namespace {

class FailingMaterializationInputProvider final : public core::contracts::ISourceMaterializationInputProvider {
public:
    [[nodiscard]] core::Result<void> populate(core::SourceMaterializationInput&, std::stop_token) const override {
        ++calls;
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "provider test failure"));
    }

    mutable std::size_t calls{};
};

template <typename T> [[nodiscard]] core::Result<T> unused_source_runtime_access() {
    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                             "Unexpected source-map runtime access call"));
}

class SourceMapCursorRuntimeAccess final : public core::contracts::ISourceMaterializationRuntimeAccess {
public:
    [[nodiscard]] core::Result<std::uint64_t> latest_source_file_project_revision() const override {
        return unused_source_runtime_access<std::uint64_t>();
    }
    [[nodiscard]] core::Result<std::uint64_t> latest_source_file_generation() const override {
        return unused_source_runtime_access<std::uint64_t>();
    }
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapSnapshot>>
    source_file_source_map(const core::SourceFileIdentity&) const override {
        return unused_source_runtime_access<std::optional<core::SourceMaterializationSourceMapSnapshot>>();
    }
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapPage>>
    source_file_source_map_page(const core::SourceFileIdentity&,
                                std::span<const core::SourceMaterializationSourceMapEntity> entity_filter,
                                std::optional<std::uint64_t> after_ordinal, std::size_t limit) const override {
        page_filters.emplace_back(entity_filter.begin(), entity_filter.end());
        page_cursors.push_back(after_ordinal);
        page_limits.push_back(limit);
        const auto page_index = page_reads++;
        if (page_index < page_results.size())
            return std::optional<core::SourceMaterializationSourceMapPage>{page_results[page_index]};
        return std::optional<core::SourceMaterializationSourceMapPage>{};
    }
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapSnapshot>>
    source_file_source_map_candidates(const core::SourceFileIdentity&, std::uint32_t,
                                      std::uint32_t) const override {
        ++candidate_reads;
        return std::optional<core::SourceMaterializationSourceMapSnapshot>{snapshot};
    }
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapSnapshot>>
    source_file_source_map_entries_for_lines(const core::SourceFileIdentity&,
                                             std::span<const std::uint32_t> lines,
                                             std::size_t limit) const override {
        ++line_candidate_reads;
        line_candidate_lines.assign(lines.begin(), lines.end());
        line_candidate_limit = limit;
        return line_snapshot;
    }
    [[nodiscard]] core::Result<core::SourceMaterializationTypeRefreshContext>
    source_data_type_refresh_context(std::string_view) const override {
        ++type_refresh_context_reads;
        return type_refresh_context;
    }
    [[nodiscard]] core::Result<core::SourceMaterializationNamespaceRefreshContext>
    source_namespace_refresh_context(const core::NamespaceId& namespace_id, std::string_view current_path,
                                     std::size_t maximum_namespaces) const override {
        ++namespace_refresh_context_reads;
        namespace_refresh_request_id = namespace_id;
        namespace_refresh_request_path = current_path;
        namespace_refresh_limit = maximum_namespaces;
        return namespace_refresh_context;
    }
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationFunctionLinkage>>
    source_file_function_linkages(const core::SourceFileIdentity&) const override {
        return unused_source_runtime_access<std::vector<core::SourceMaterializationFunctionLinkage>>();
    }
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationFunctionLinkage>>
    source_function_linkages(std::span<const std::string>) const override {
        return unused_source_runtime_access<std::vector<core::SourceMaterializationFunctionLinkage>>();
    }
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationGlobalLinkage>>
    source_global_linkages(std::span<const std::string>) const override {
        return unused_source_runtime_access<std::vector<core::SourceMaterializationGlobalLinkage>>();
    }
    [[nodiscard]] core::Result<core::SourceMaterializationDependentFunctionPage>
    source_dependent_functions(const core::SourceEntityDependency&, std::string_view,
                               std::uint32_t) const override {
        return unused_source_runtime_access<core::SourceMaterializationDependentFunctionPage>();
    }
    [[nodiscard]] core::Result<std::optional<std::string>>
    source_durable_artifact_json(std::string_view) const override {
        return unused_source_runtime_access<std::optional<std::string>>();
    }
    [[nodiscard]] core::Result<core::Bytes> read_project_memory(core::Address, std::size_t) const override {
        return unused_source_runtime_access<core::Bytes>();
    }
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode_instruction(const core::contracts::DecodeRequest&) const override {
        return unused_source_runtime_access<core::DecodedInstruction>();
    }

    core::SourceMaterializationSourceMapSnapshot snapshot;
    std::optional<core::SourceMaterializationSourceMapSnapshot> line_snapshot;
    core::SourceMaterializationTypeRefreshContext type_refresh_context;
    core::SourceMaterializationNamespaceRefreshContext namespace_refresh_context;
    std::vector<core::SourceMaterializationSourceMapPage> page_results;
    mutable std::vector<std::vector<core::SourceMaterializationSourceMapEntity>> page_filters;
    mutable std::vector<std::optional<std::uint64_t>> page_cursors;
    mutable std::vector<std::size_t> page_limits;
    mutable std::size_t candidate_reads{};
    mutable std::size_t line_candidate_reads{};
    mutable std::vector<std::uint32_t> line_candidate_lines;
    mutable std::size_t line_candidate_limit{};
    mutable std::size_t page_reads{};
    mutable std::size_t type_refresh_context_reads{};
    mutable std::size_t namespace_refresh_context_reads{};
    mutable core::NamespaceId namespace_refresh_request_id;
    mutable std::string namespace_refresh_request_path;
    mutable std::size_t namespace_refresh_limit{};
};

TEST(SourceMaterializationService, ResolvesFunctionOwnersFromPersistedDefinitionRanges) {
    const service::SourceMaterializationService renderer;
    SourceMapCursorRuntimeAccess runtime;
    runtime.line_snapshot.emplace();
    runtime.line_snapshot->relative_path = "functions/example.cpp";
    runtime.line_snapshot->file_generation = 12U;
    runtime.line_snapshot->project_revision = 45U;
    runtime.line_snapshot->content_digest = "sha256:line-owner-map";
    runtime.line_snapshot->entries = {
        {.file_id = "generated-source:functions/example.cpp",
         .relative_path = "functions/example.cpp",
         .entity_id = "function:alpha",
         .entity_kind = core::SourceMaterializationEntityKind::function,
         .role = core::SourceMaterializationRangeRole::definition,
         .start_line = 10U,
         .end_line = 20U,
         .file_generation = 12U},
        {.file_id = "generated-source:functions/example.cpp",
         .relative_path = "functions/example.cpp",
         .entity_id = "function:alpha",
         .entity_kind = core::SourceMaterializationEntityKind::function,
         .role = core::SourceMaterializationRangeRole::declaration,
         .start_line = 11U,
         .end_line = 12U,
         .file_generation = 12U},
        {.file_id = "generated-source:functions/example.cpp",
         .relative_path = "functions/example.cpp",
         .entity_id = "function:beta",
         .entity_kind = core::SourceMaterializationEntityKind::function,
         .role = core::SourceMaterializationRangeRole::definition,
         .start_line = 20U,
         .end_line = 30U,
         .file_generation = 12U},
    };
    const std::array lines{21U, 11U};

    const auto owners = renderer.source_map_function_owners_for_lines(
        runtime, core::SourceFileIdentity{"generated-source:functions/example.cpp"}, lines, 8U);

    ASSERT_TRUE(owners) << (owners ? "" : owners.error().message);
    ASSERT_TRUE(owners->has_value());
    EXPECT_EQ(**owners, (std::vector<std::string>{"function:alpha", "function:beta"}));
    EXPECT_EQ(runtime.line_candidate_reads, 1U);
    EXPECT_EQ(runtime.line_candidate_lines, (std::vector<std::uint32_t>{11U, 21U}));
    EXPECT_EQ(runtime.line_candidate_limit,
              core::contracts::maximum_source_materialization_line_function_candidates);

    const std::array duplicate_lines{11U, 11U};
    const auto rejected = renderer.source_map_function_owners_for_lines(
        runtime, core::SourceFileIdentity{"generated-source:functions/example.cpp"}, duplicate_lines, 8U);
    EXPECT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_EQ(runtime.line_candidate_reads, 1U);
}

TEST(SourceMaterializationService, PlansTypeRefreshFromIndexedOwnerContext) {
    const service::SourceMaterializationService renderer;
    SourceMapCursorRuntimeAccess runtime;
    runtime.type_refresh_context = {true, core::SourceFileIdentity{"generated-source:types.hpp"},
                                    core::SourceDependencyCoverage::complete};

    const auto result = renderer.plan_data_type_refresh(runtime, "type:Widget");

    ASSERT_TRUE(result);
    ASSERT_EQ(runtime.type_refresh_context_reads, 1U);
    ASSERT_EQ(result->dependency_seeds.size(), 1U);
    EXPECT_EQ(result->dependency_seeds.front().entity_kind, core::SourceDependencyEntityKind::data_type);
    EXPECT_EQ(result->dependency_seeds.front().entity_id, "type:Widget");
    ASSERT_EQ(result->physical_file_seeds.size(), 1U);
    EXPECT_EQ(result->physical_file_seeds.front().id, "generated-source:types.hpp");
    EXPECT_EQ(result->coverage, core::SourceDependencyCoverage::complete);
}

TEST(SourceMaterializationService, PlansOneDirectFunctionRefresh) {
    const service::SourceMaterializationService renderer;
    const auto plan = renderer.plan_function_refresh(
        core::SourceMaterializationFunctionRefreshRequest{.function_id = "function-42"});
    ASSERT_TRUE(plan);
    ASSERT_EQ(plan->function_seeds.size(), 1U);
    EXPECT_EQ(plan->function_seeds.front(), "function-42");
    EXPECT_TRUE(plan->dependency_seeds.empty());
    EXPECT_TRUE(plan->physical_file_seeds.empty());
    EXPECT_EQ(plan->coverage, core::SourceDependencyCoverage::complete);
}

TEST(SourceMaterializationService, RejectsInvalidDirectFunctionRefreshIdentity) {
    const service::SourceMaterializationService renderer;
    EXPECT_FALSE(renderer.plan_function_refresh(core::SourceMaterializationFunctionRefreshRequest{}));
    EXPECT_FALSE(renderer.plan_function_refresh(core::SourceMaterializationFunctionRefreshRequest{
        .function_id = std::string(513U, 'f')}));
}

TEST(SourceMaterializationService, MissingTypeStillProducesDependencyRefreshSeed) {
    const service::SourceMaterializationService renderer;
    SourceMapCursorRuntimeAccess runtime;

    const auto result = renderer.plan_data_type_refresh(runtime, "type:missing");

    ASSERT_TRUE(result);
    ASSERT_EQ(result->dependency_seeds.size(), 1U);
    EXPECT_EQ(result->dependency_seeds.front().entity_id, "type:missing");
    EXPECT_TRUE(result->physical_file_seeds.empty());
}

TEST(SourceMaterializationService, PreservesRefreshSeedsForDeletedTypeWithPriorHeaderOwner) {
    const service::SourceMaterializationService renderer;
    SourceMapCursorRuntimeAccess runtime;
    runtime.type_refresh_context = {false, core::SourceFileIdentity{"generated-source:old-types.hpp"}};

    const auto result = renderer.plan_data_type_refresh(runtime, "type:deleted");

    ASSERT_TRUE(result);
    ASSERT_EQ(result->dependency_seeds.size(), 1U);
    EXPECT_EQ(result->dependency_seeds.front().entity_id, "type:deleted");
    ASSERT_EQ(result->physical_file_seeds.size(), 1U);
    EXPECT_EQ(result->physical_file_seeds.front().id, "generated-source:old-types.hpp");
}

TEST(SourceMaterializationService, CarriesPartialDependencyCoverageIntoRefreshPlan) {
    const service::SourceMaterializationService renderer;
    SourceMapCursorRuntimeAccess runtime;
    runtime.type_refresh_context.dependency_coverage = core::SourceDependencyCoverage::partial;

    const auto result = renderer.plan_data_type_refresh(runtime, "type:partially-indexed");

    ASSERT_TRUE(result);
    EXPECT_EQ(result->coverage, core::SourceDependencyCoverage::partial);
}

TEST(SourceMaterializationService, RejectsInvalidTypeRefreshIdentityBeforeRuntimeRead) {
    const service::SourceMaterializationService renderer;
    SourceMapCursorRuntimeAccess runtime;

    const auto result = renderer.plan_data_type_refresh(runtime, "");

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_EQ(runtime.type_refresh_context_reads, 0U);
}

TEST(SourceMaterializationService, PlansGlobalRefreshForRequestedAndCanonicalAliases) {
    const service::SourceMaterializationService renderer;
    const core::SourceMaterializationGlobalRefreshRequest request{
        .requested_global_id = "global.alias",
        .canonical_global_id = "global.canonical",
        .declaration_file = core::SourceFileIdentity{"generated-source:globals.hpp"},
        .dependency_coverage = core::SourceDependencyCoverage::partial};

    const auto result = renderer.plan_global_symbol_refresh(request);

    ASSERT_TRUE(result);
    ASSERT_EQ(result->dependency_seeds.size(), 2U);
    EXPECT_EQ(result->dependency_seeds[0].entity_kind, core::SourceDependencyEntityKind::global_symbol);
    EXPECT_EQ(result->dependency_seeds[0].entity_id, "global.alias");
    EXPECT_EQ(result->dependency_seeds[1].entity_id, "global.canonical");
    ASSERT_EQ(result->physical_file_seeds.size(), 1U);
    EXPECT_EQ(result->physical_file_seeds[0].id, "generated-source:globals.hpp");
    EXPECT_EQ(result->coverage, core::SourceDependencyCoverage::partial);
}

TEST(SourceMaterializationService, PlansDeletedGlobalUsersWithoutADeclarationOwner) {
    const service::SourceMaterializationService renderer;
    const core::SourceMaterializationGlobalRefreshRequest request{
        .requested_global_id = "global.deleted",
        .dependency_coverage = core::SourceDependencyCoverage::unknown};

    const auto result = renderer.plan_global_symbol_refresh(request);

    ASSERT_TRUE(result);
    ASSERT_EQ(result->dependency_seeds.size(), 1U);
    EXPECT_EQ(result->dependency_seeds.front().entity_id, "global.deleted");
    EXPECT_TRUE(result->physical_file_seeds.empty());
}

TEST(SourceMaterializationService, RejectsInvalidGlobalRefreshIdentity) {
    const service::SourceMaterializationService renderer;
    const core::SourceMaterializationGlobalRefreshRequest request{};

    const auto result = renderer.plan_global_symbol_refresh(request);

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::invalid_argument);
}

TEST(SourceMaterializationService, ResolvesSyntheticGlobalIdentityThroughBoundedRuntimeFacts) {
    const service::SourceMaterializationService renderer;
    const core::GeneratedGlobalSymbol artifact{"global.ram.0x1000", "state", "type.u32", "ram", 0x1000U,
                                                4U, "engine"};
    const auto make_symbol = [](std::string id, core::SymbolKind kind, bool typed, bool primary,
                                std::int32_t priority) {
        core::Symbol symbol;
        symbol.id = core::EntityId{std::move(id)};
        symbol.address = core::Address{core::AddressSpaceId{"ram"}, 0x1000U};
        symbol.name = "state";
        symbol.namespace_name = "engine";
        symbol.kind = kind;
        symbol.primary = primary;
        symbol.source_priority = priority;
        if (typed)
            symbol.data_type = core::DataTypeId{"type.u32"};
        return symbol;
    };
    std::size_t address_lookups{};
    std::string selected_owner;
    const core::SourceMaterializationGlobalCanonicalIdentityRequest request{
        .requested_id = "global.ram.0x1000",
        .artifact_symbol = artifact,
        .lookup_by_identity = [](std::string_view) -> core::Result<std::optional<core::Symbol>> {
            return std::optional<core::Symbol>{};
        },
        .lookup_at_address = [&](core::SymbolKind kind, const core::AddressRange& range)
            -> core::Result<std::vector<core::Symbol>> {
            ++address_lookups;
            EXPECT_EQ(range.start, range.end);
            EXPECT_EQ(range.start.space.name(), "ram");
            EXPECT_EQ(range.start.offset, 0x1000U);
            if (kind == core::SymbolKind::data)
                return std::vector<core::Symbol>{make_symbol("symbol.z", kind, true, true, 20),
                                                 make_symbol("symbol.a", kind, true, true, 20),
                                                 make_symbol("symbol.no_type", kind, false, true, 100)};
                return std::vector<core::Symbol>{make_symbol("symbol.label", kind, false, true, 100)};
        },
        .has_declaration_owner = [&](std::string_view id) -> core::Result<bool> {
            selected_owner = id;
            return true;
        },
    };

    const auto result = renderer.resolve_global_symbol_identity(request);

    ASSERT_TRUE(result) << result.error().message;
    EXPECT_EQ(*result, "symbol.a");
    EXPECT_EQ(selected_owner, "symbol.a");
    EXPECT_EQ(address_lookups, 2U);
}

TEST(SourceMaterializationService, ReusesAStillValidRuntimeAliasWithoutAddressResolution) {
    const service::SourceMaterializationService renderer;
    std::size_t address_lookups{};
    const core::SourceMaterializationGlobalCanonicalIdentityRequest request{
        .requested_id = "global.ram.0x1000",
        .known_canonical_id = "symbol.canonical",
        .lookup_by_identity = [](std::string_view id) -> core::Result<std::optional<core::Symbol>> {
            core::Symbol symbol;
            symbol.id = core::EntityId{std::string{id}};
            symbol.kind = core::SymbolKind::data;
            return std::optional<core::Symbol>{std::move(symbol)};
        },
        .lookup_at_address = [&](core::SymbolKind, const core::AddressRange&)
            -> core::Result<std::vector<core::Symbol>> {
            ++address_lookups;
            return std::vector<core::Symbol>{};
        },
        .has_declaration_owner = [](std::string_view) -> core::Result<bool> { return false; },
    };

    const auto result = renderer.resolve_global_symbol_identity(request);

    ASSERT_TRUE(result) << result.error().message;
    EXPECT_EQ(*result, "symbol.canonical");
    EXPECT_EQ(address_lookups, 0U);
}

TEST(SourceMaterializationService, KeepsKnownIdentityWhenSyntheticGlobalHasNoPublishedOwner) {
    const service::SourceMaterializationService renderer;
    const core::SourceMaterializationGlobalCanonicalIdentityRequest request{
        .requested_id = "global.ram.0x1000",
        .known_canonical_id = "global.ram.0x1000",
        .lookup_by_identity = [](std::string_view) -> core::Result<std::optional<core::Symbol>> {
            return std::optional<core::Symbol>{};
        },
        .lookup_at_address = [](core::SymbolKind kind, const core::AddressRange&)
            -> core::Result<std::vector<core::Symbol>> {
            if (kind != core::SymbolKind::data)
                return std::vector<core::Symbol>{};
            core::Symbol symbol;
            symbol.id = core::EntityId{"symbol.no_owner"};
            symbol.address = core::Address{core::AddressSpaceId{"ram"}, 0x1000U};
            symbol.kind = kind;
            return std::vector<core::Symbol>{std::move(symbol)};
        },
        .has_declaration_owner = [](std::string_view) -> core::Result<bool> { return false; },
    };

    const auto result = renderer.resolve_global_symbol_identity(request);

    ASSERT_TRUE(result) << result.error().message;
    EXPECT_EQ(*result, "global.ram.0x1000");
}

TEST(SourceMaterializationService, PropagatesCanonicalGlobalProviderFailures) {
    const service::SourceMaterializationService renderer;
    const core::SourceMaterializationGlobalCanonicalIdentityRequest request{
        .requested_id = "global.ram.0x1000",
        .lookup_by_identity = [](std::string_view) -> core::Result<std::optional<core::Symbol>> {
            return std::optional<core::Symbol>{};
        },
        .lookup_at_address = [](core::SymbolKind, const core::AddressRange&)
            -> core::Result<std::vector<core::Symbol>> {
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "indexed-address-read-failed"));
        },
        .has_declaration_owner = [](std::string_view) -> core::Result<bool> { return false; },
    };

    const auto result = renderer.resolve_global_symbol_identity(request);

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::resource_unavailable);
    EXPECT_EQ(result.error().message, "indexed-address-read-failed");
}

TEST(SourceMaterializationService, ComputesStablePairedFunctionPathsWithBoundedAddressSharding) {
    const service::SourceMaterializationService renderer;
    core::FunctionSnapshot function;
    function.key.entry = core::Address{core::AddressSpaceId{"ram"}, 0xABCDU};
    function.namespace_name = "engine::physics";
    function.namespace_id = core::NamespaceId{"namespace.engine.physics"};

    const auto unsharded = renderer.function_source_paths(function, 1000U);
    ASSERT_TRUE(unsharded);
    EXPECT_EQ(unsharded->implementation_relative_path,
              "functions/engine/physics/FUN_ABCD/FUN_ABCD.cpp");
    EXPECT_EQ(unsharded->declaration_relative_path,
              "functions/engine/physics/FUN_ABCD/FUN_ABCD.h");

    const auto sharded = renderer.function_source_paths(function, 1001U);
    ASSERT_TRUE(sharded);
    EXPECT_EQ(sharded->implementation_relative_path,
              "functions/engine/physics/FUN_AB/FUN_ABCD/FUN_ABCD.cpp");
    EXPECT_EQ(sharded->declaration_relative_path,
              "functions/engine/physics/FUN_AB/FUN_ABCD/FUN_ABCD.h");
}

TEST(SourceMaterializationService, RejectsOversizedSourceMapPageBeforeRuntimeRead) {
    const service::SourceMaterializationService renderer;
    SourceMapCursorRuntimeAccess runtime;

    const auto result = renderer.source_map_page(
        runtime, {"file"}, {}, std::nullopt,
        core::contracts::maximum_source_materialization_map_page_size + 1U);

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_EQ(runtime.page_reads, 0U);
}

TEST(SourceMaterializationService, RejectsOversizedSourceMapEntityFilterBeforeRuntimeRead) {
    const service::SourceMaterializationService renderer;
    SourceMapCursorRuntimeAccess runtime;
    std::vector<core::SourceMaterializationSourceMapEntity> filter(
        core::contracts::maximum_source_materialization_map_filter_size + 1U,
        {core::SourceMaterializationEntityKind::function, "function:test"});

    const auto result = renderer.source_map_page(runtime, {"file"}, filter, std::nullopt, 16U);

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_EQ(runtime.page_reads, 0U);
}

TEST(SourceMaterializationService, RejectsEmptySourceMapEntityIdentityBeforeRuntimeRead) {
    const service::SourceMaterializationService renderer;
    SourceMapCursorRuntimeAccess runtime;
    const std::array filter{core::SourceMaterializationSourceMapEntity{
        core::SourceMaterializationEntityKind::function, ""}};

    const auto result = renderer.source_map_page(runtime, {"file"}, filter, std::nullopt, 16U);

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_EQ(runtime.page_reads, 0U);
}

TEST(SourceMaterializationService, CollectsOwnerSourceMapRangesAcrossOneStableGeneration) {
    const service::SourceMaterializationService renderer;
    SourceMapCursorRuntimeAccess runtime;
    core::SourceMaterializationSourceMapPage first_page;
    first_page.relative_path = "functions/player.cpp";
    first_page.file_generation = 12U;
    first_page.project_revision = 18U;
    first_page.content_digest = "sha256:player";
    first_page.total_entries = 900U;
    first_page.entries.push_back({.file_id = "file.player",
                                  .relative_path = first_page.relative_path,
                                  .entity_id = "field.player.health",
                                  .entity_kind = core::SourceMaterializationEntityKind::field,
                                  .owner_id = "function.player.update",
                                  .file_generation = first_page.file_generation});
    first_page.next_cursor = 255U;
    auto second_page = first_page;
    second_page.entries.front().entity_id = "field.player.armor";
    second_page.next_cursor.reset();
    runtime.page_results = {first_page, second_page};

    const auto result = renderer.source_map_entries_for_owner(
        runtime, {"file.player"}, core::SourceMaterializationEntityKind::field,
        "function.player.update", 10U);

    ASSERT_TRUE(result);
    ASSERT_TRUE(result->has_value());
    const auto& selection = **result;
    EXPECT_EQ(selection.snapshot.relative_path, "functions/player.cpp");
    EXPECT_EQ(selection.snapshot.file_generation, 12U);
    EXPECT_EQ(selection.snapshot.project_revision, 18U);
    EXPECT_EQ(selection.snapshot.content_digest, "sha256:player");
    EXPECT_EQ(selection.total_file_entries, 900U);
    EXPECT_EQ(selection.page_count, 2U);
    ASSERT_EQ(selection.snapshot.entries.size(), 2U);
    EXPECT_EQ(selection.snapshot.entries[0].entity_id, "field.player.health");
    EXPECT_EQ(selection.snapshot.entries[1].entity_id, "field.player.armor");
    ASSERT_EQ(runtime.page_filters.size(), 2U);
    EXPECT_EQ(runtime.page_filters.front().front().entity_kind, core::SourceMaterializationEntityKind::field);
    EXPECT_EQ(runtime.page_filters.front().front().owner_id, "function.player.update");
    ASSERT_EQ(runtime.page_cursors.size(), 2U);
    EXPECT_FALSE(runtime.page_cursors.front().has_value());
    ASSERT_TRUE(runtime.page_cursors.back().has_value());
    EXPECT_EQ(*runtime.page_cursors.back(), 255U);
    EXPECT_TRUE(std::ranges::all_of(runtime.page_limits, [](std::size_t limit) {
        return limit == core::contracts::maximum_source_materialization_map_page_size;
    }));
}

TEST(SourceMaterializationService, RejectsOwnerSourceMapPagesThatCrossGenerations) {
    const service::SourceMaterializationService renderer;
    SourceMapCursorRuntimeAccess runtime;
    core::SourceMaterializationSourceMapPage first_page;
    first_page.relative_path = "functions/player.cpp";
    first_page.file_generation = 12U;
    first_page.project_revision = 18U;
    first_page.content_digest = "sha256:player";
    first_page.total_entries = 2U;
    first_page.entries.push_back({.relative_path = first_page.relative_path,
                                  .entity_id = "field.player.health",
                                  .entity_kind = core::SourceMaterializationEntityKind::field,
                                  .owner_id = "function.player.update",
                                  .file_generation = 12U});
    first_page.next_cursor = 3U;
    auto second_page = first_page;
    second_page.file_generation = 13U;
    second_page.entries.front().file_generation = 13U;
    second_page.next_cursor.reset();
    runtime.page_results = {first_page, second_page};

    const auto result = renderer.source_map_entries_for_owner(
        runtime, {"file.player"}, core::SourceMaterializationEntityKind::field,
        "function.player.update", 10U);

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::conflict);
    EXPECT_EQ(runtime.page_reads, 2U);
}

TEST(SourceMaterializationService, ResolvesPersistedCursorThroughRuntimeCandidates) {
    const service::SourceMaterializationService renderer;
    SourceMapCursorRuntimeAccess runtime;
    runtime.snapshot.relative_path = "types/player.h";
    runtime.snapshot.file_generation = 9U;
    runtime.snapshot.project_revision = 17U;
    runtime.snapshot.content_digest = "sha256:test";
    runtime.snapshot.entries = {
        {.file_id = "file", .relative_path = "types/player.h", .entity_id = "type.player",
         .entity_kind = core::SourceMaterializationEntityKind::data_type, .start_line = 0U, .start_column = 0U,
         .end_line = 0U, .end_column = 80U, .file_generation = 9U},
        {.file_id = "file", .relative_path = "types/player.h", .entity_id = "field.player.health",
         .entity_kind = core::SourceMaterializationEntityKind::field, .start_line = 0U, .start_column = 20U,
         .end_line = 0U, .end_column = 30U, .file_generation = 9U}};

    const auto result = renderer.source_map_cursor(runtime, {"file"}, 0U, 24U);

    ASSERT_TRUE(result);
    ASSERT_TRUE(result->has_value());
    EXPECT_EQ(result->value().relative_path, "types/player.h");
    EXPECT_EQ(result->value().file_generation, 9U);
    EXPECT_EQ(result->value().project_revision, 17U);
    EXPECT_EQ(result->value().content_digest, "sha256:test");
    ASSERT_TRUE(result->value().entry.has_value());
    EXPECT_EQ(result->value().entry->entity_id, "field.player.health");
    EXPECT_EQ(runtime.candidate_reads, 1U);
}

TEST(SourceMaterializationService, SelectsMostSpecificRangesForAnEditorSelectionAndCapsResults) {
    const service::SourceMaterializationService renderer;
    const std::array candidates{
        core::SourceMaterializationRangeCandidate{{1U, 0U, 3U, 0U}, true},
        core::SourceMaterializationRangeCandidate{{1U, 4U, 1U, 10U}, false},
        core::SourceMaterializationRangeCandidate{{1U, 5U, 1U, 9U}, false},
        core::SourceMaterializationRangeCandidate{{1U, 5U, 1U, 9U}, true},
        core::SourceMaterializationRangeCandidate{{1U, 8U, 1U, 12U}, true},
        core::SourceMaterializationRangeCandidate{{4U, 0U, 2U, 0U}, true},
    };

    const auto result = renderer.select_source_map_ranges(candidates, {1U, 6U, 1U, 7U}, 3U);

    ASSERT_TRUE(result);
    EXPECT_EQ(result->matching_count, 4U);
    EXPECT_TRUE(result->truncated);
    ASSERT_EQ(result->candidate_indexes.size(), 3U);
    EXPECT_EQ(result->candidate_indexes[0], 3U);
    EXPECT_EQ(result->candidate_indexes[1], 2U);
    EXPECT_EQ(result->candidate_indexes[2], 1U);
}

TEST(SourceMaterializationService, RejectsInvalidEditorSelectionBudgets) {
    const service::SourceMaterializationService renderer;
    const std::array candidates{core::SourceMaterializationRangeCandidate{{0U, 0U, 0U, 1U}, true}};

    const auto invalid_range = renderer.select_source_map_ranges(candidates, {1U, 0U, 0U, 0U}, 1U);
    EXPECT_FALSE(invalid_range);
    EXPECT_EQ(invalid_range.error().code, core::DiagnosticCode::invalid_argument);

    const auto invalid_limit = renderer.select_source_map_ranges(
        candidates, {0U, 0U, 0U, 0U}, core::contracts::maximum_source_materialization_selection_results + 1U);
    EXPECT_FALSE(invalid_limit);
    EXPECT_EQ(invalid_limit.error().code, core::DiagnosticCode::invalid_argument);
}

TEST(SourceMaterializationService, SelectsOnlySourceMapRangesIntersectingBoundedDocumentLines) {
    const service::SourceMaterializationService renderer;
    const std::array candidates{
        core::SourceMaterializationRangeCandidate{{2U, 2U, 2U, 8U}, true},
        core::SourceMaterializationRangeCandidate{{4U, 0U, 6U, 0U}, false},
        core::SourceMaterializationRangeCandidate{{8U, 0U, 7U, 0U}, false},
    };
    const std::array lines{2U, 5U};

    const auto selected = renderer.select_source_map_lines(candidates, lines, 4U);

    ASSERT_TRUE(selected);
    EXPECT_EQ(selected->matching_count, 2U);
    EXPECT_FALSE(selected->truncated);
    EXPECT_EQ(selected->candidate_indexes, (std::vector<std::size_t>{0U, 1U}));
    const std::array duplicate_lines{2U, 2U};
    const auto invalid = renderer.select_source_map_lines(candidates, duplicate_lines, 4U);
    EXPECT_FALSE(invalid);
    EXPECT_EQ(invalid.error().code, core::DiagnosticCode::invalid_argument);
}

TEST(SourceMaterializationService, UsesRuntimeInputProviderAndPropagatesItsFailure) {
    const service::SourceMaterializationService renderer;
    FailingMaterializationInputProvider provider;
    core::SourceMaterializationInput input;

    const auto result = renderer.materialize(input, provider, {});

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().message, "provider test failure");
    EXPECT_EQ(provider.calls, 1U);
}

TEST(SourceMaterializationService, ComposesFunctionAndGlobalOutputsUnderOneFileGeneration) {
    const service::SourceMaterializationService renderer;
    core::SourceMaterializationImplementationCompositionRequest request;
    auto& functions = request.function_output;
    functions.file_id = "generated-source:functions/mixed.cpp";
    functions.source_identity = {functions.file_id};
    functions.relative_path = "functions/mixed.cpp";
    functions.file_kind = core::GeneratedSourceFileKind::implementation;
    functions.generation = 7U;
    functions.project_revision = 11U;
    functions.content = "// Generated by ReCode C++23 source projection.\n"
                        "#include <z.h>\n\nint run() {\n return 1;\n}\n";
    functions.dependencies.push_back({core::SourceDependencyEntityKind::function, "function.1", {}});
    functions.included_source_files.push_back({"generated-source:headers/z.h"});
    functions.function_linkages.push_back({"function.1", "ns::run", "?run@ns@@YAXXZ", false, {}});
    functions.source_map.push_back({.file_id = functions.file_id,
                                    .relative_path = functions.relative_path,
                                    .entity_id = "function.1",
                                    .entity_kind = core::SourceMaterializationEntityKind::function,
                                    .start_line = 3U,
                                    .end_line = 6U,
                                    .file_generation = functions.generation});

    auto& globals = request.global_output;
    globals.file_id = functions.file_id;
    globals.source_identity = functions.source_identity;
    globals.relative_path = functions.relative_path;
    globals.file_kind = core::GeneratedSourceFileKind::implementation;
    globals.generation = 3U;
    globals.project_revision = functions.project_revision;
    globals.content = "// Generated by ReCode C++23 source projection.\n"
                      "#include <a.h>\n\nint state = 2;\n";
    globals.dependencies.push_back({core::SourceDependencyEntityKind::global_symbol, "global.1", {}});
    globals.included_source_files.push_back({"generated-source:headers/a.h"});
    globals.global_linkages.push_back({"global.1", "ns::state", "?state@ns@@3HA", {}});
    globals.source_map.push_back({.file_id = globals.file_id,
                                  .relative_path = globals.relative_path,
                                  .entity_id = "global.1",
                                  .entity_kind = core::SourceMaterializationEntityKind::global,
                                  .start_line = 3U,
                                  .end_line = 4U,
                                  .file_generation = globals.generation});

    const auto result = renderer.compose_implementation_with_global_definitions(std::move(request), {});

    ASSERT_TRUE(result) << result.error().message;
    EXPECT_EQ(result->content,
              "// Generated by ReCode C++23 source projection.\n"
              "#include <a.h>\n#include <z.h>\n\n"
              "int run() {\n return 1;\n}\nint state = 2;\n");
    EXPECT_EQ(result->content_digest, "sha256:" + core::sha256_digest_hex(result->content));
    ASSERT_EQ(result->source_map.size(), 2U);
    EXPECT_EQ(result->source_map[1].start_line, 7U);
    EXPECT_EQ(result->source_map[1].end_line, 8U);
    EXPECT_EQ(result->source_map[1].file_generation, 7U);
    EXPECT_EQ(result->source_map[1].relative_path, "functions/mixed.cpp");
    EXPECT_EQ(result->function_linkages.size(), 1U);
    EXPECT_EQ(result->global_linkages.size(), 1U);
    EXPECT_EQ(result->dependencies.size(), 2U);
    EXPECT_EQ(result->included_source_files.size(), 2U);

    auto stale = core::SourceMaterializationImplementationCompositionRequest{
        .function_output = *result, .global_output = *result};
    ++stale.global_output.project_revision;
    const auto mismatched_revision = renderer.compose_implementation_with_global_definitions(std::move(stale), {});
    EXPECT_FALSE(mismatched_revision);
    EXPECT_EQ(mismatched_revision.error().code, core::DiagnosticCode::conflict);
}

TEST(SourceMaterializationService, NamespacePathPrefixesIncludeEveryAncestorAndRejectMalformedPaths) {
    EXPECT_EQ(core::namespace_path_prefixes("engine::types::detail"),
              (std::vector<std::string>{"engine", "engine::types", "engine::types::detail"}));
    EXPECT_TRUE(core::namespace_path_prefixes("engine::::types").empty());
    EXPECT_TRUE(core::namespace_path_prefixes("").empty());
}

TEST(SourceMaterializationService, QualifiedNamesResolveTheRenderedNamespacePath) {
    EXPECT_EQ(core::namespace_path_for_qualified_name("engine::run", {}), "engine");
    EXPECT_EQ(core::namespace_path_for_qualified_name("engine::types::Node", "engine"), "engine::types");
    EXPECT_EQ(core::namespace_path_for_qualified_name("engine::Node", "engine::types"), "engine");
    EXPECT_EQ(core::namespace_path_for_qualified_name("core::Node", "engine::types"), "engine::types");
    EXPECT_EQ(core::namespace_path_for_qualified_name("global_function", "engine"), "engine");
}

TEST(SourceMaterializationService, KeepsRecoveredCrtNamesIndependentFromHostImports) {
    const service::SourceMaterializationService renderer;
    EXPECT_EQ(service::TypeRendering::source_qualified_function_name("_msize_base"),
              "recode_recovered_crt::_msize_base");
    EXPECT_EQ(service::TypeRendering::source_qualified_function_name("__doserrno"),
              "recode_recovered_crt::__doserrno");
    EXPECT_EQ(service::TypeRendering::source_qualified_function_name("_msize_base", "UCRTBASE_DLL"),
              "UCRTBASE_DLL::_msize_base");
    core::FunctionSnapshot callee;
    callee.name = "_msize_base";
    std::string caller = "uint8 recalloc(int8 p) { return _msize_base(p) + ::_msize_base(p); }";
    renderer.qualify_namespaced_calls(caller, caller.find('{') + 1U, callee,
                                      "recode_recovered_crt::_msize_base");
    EXPECT_NE(caller.find("return recode_recovered_crt::_msize_base(p) + recode_recovered_crt::_msize_base(p);"),
              std::string::npos) << caller;
    const auto linkage = renderer.resolve_function_linkage(
        core::SourceMaterializationFunctionLinkageRequest{
            "function.crt", "recode_recovered_crt::_msize_base", false, nullptr}, {});
    ASSERT_TRUE(linkage);
    EXPECT_EQ(linkage->link_name, "?_msize_base@recode_recovered_crt@@YAXXZ");
}

TEST(SourceMaterializationService, ResolvesFunctionLinkageFromTypedEmittedAbi) {
    const service::SourceMaterializationService renderer;
    core::DataTypeDescriptor integer;
    integer.id = "type.i32";
    integer.name = "int";
    integer.kind = core::DataTypeKind::signed_integer;
    integer.size = 4U;
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{integer.id};
    signature.parameters.push_back({"value", core::DataTypeId{integer.id}});
    const std::array types{integer};

    const auto cpp_linkage = renderer.resolve_function_linkage(
        core::SourceMaterializationFunctionLinkageRequest{"function.1", "n::run", false, &signature}, types);
    ASSERT_TRUE(cpp_linkage) << cpp_linkage.error().message;
    EXPECT_EQ(cpp_linkage->link_name, "?run@n@@YAHH@Z");
    EXPECT_FALSE(cpp_linkage->c_linkage);

    const auto unavailable_signature_linkage = renderer.resolve_function_linkage(
        core::SourceMaterializationFunctionLinkageRequest{"function.unknown-signature", "n::run", false, nullptr},
        types);
    ASSERT_TRUE(unavailable_signature_linkage) << unavailable_signature_linkage.error().message;
    EXPECT_EQ(unavailable_signature_linkage->link_name, "?run@n@@YAXXZ");

    const auto c_linkage = renderer.resolve_function_linkage(
        core::SourceMaterializationFunctionLinkageRequest{"function.2", "n::run", true, nullptr}, types);
    ASSERT_TRUE(c_linkage) << c_linkage.error().message;
    EXPECT_EQ(c_linkage->link_name, "run");
    EXPECT_TRUE(c_linkage->c_linkage);

    // The same host C-linkage policy is used by standalone MASM and by C++ declaration generation.
    const auto host_c_linkage = renderer.resolve_function_linkage(
        core::SourceMaterializationFunctionLinkageRequest{"function.crt", "_malloc_base", false, &signature},
        types);
    ASSERT_TRUE(host_c_linkage);
    EXPECT_EQ(host_c_linkage->link_name, "_malloc_base");
    EXPECT_TRUE(host_c_linkage->c_linkage);

    signature.variadic = true;
    const auto variadic_linkage = renderer.resolve_function_linkage(
        core::SourceMaterializationFunctionLinkageRequest{"function.3", "n::run", false, &signature}, types);
    ASSERT_TRUE(variadic_linkage) << variadic_linkage.error().message;
    EXPECT_EQ(variadic_linkage->link_name, "?run@n@@YAHHZZ");
    EXPECT_FALSE(variadic_linkage->c_linkage);

    core::FunctionSignature unknown_parameter_signature;
    unknown_parameter_signature.return_type = core::DataTypeId{integer.id};
    unknown_parameter_signature.parameters.push_back(
        {"param_1", core::DataTypeId{"ghidra.type.unknown-abi"}});
    core::DataTypeDescriptor unknown_parameter_type;
    unknown_parameter_type.id = "ghidra.type.unknown-abi";
    unknown_parameter_type.name = "unresolved ABI value";
    unknown_parameter_type.kind = core::DataTypeKind::unknown;
    const std::array diagnostic_types{integer, unknown_parameter_type};
    const auto unsupported_parameter = renderer.resolve_function_linkage(
        core::SourceMaterializationFunctionLinkageRequest{"function.4", "n::run", false,
                                                          &unknown_parameter_signature},
        diagnostic_types);
    ASSERT_FALSE(unsupported_parameter);
    EXPECT_NE(unsupported_parameter.error().message.find("ghidra.type.unknown-abi"), std::string::npos);
    EXPECT_NE(unsupported_parameter.error().message.find("unresolved ABI value"), std::string::npos);
}

TEST(SourceMaterializationService, ResolvesGlobalLinkageFromTypedEmittedDeclarator) {
    const service::SourceMaterializationService renderer;
    core::DataTypeDescriptor integer;
    integer.id = "type.i32";
    integer.name = "int";
    integer.kind = core::DataTypeKind::signed_integer;
    integer.size = 4U;
    const std::array types{integer};

    const auto typed_global = renderer.resolve_global_linkage(
        core::SourceMaterializationGlobalLinkageRequest{"global.1", "n::state", integer.id}, types);
    ASSERT_TRUE(typed_global) << typed_global.error().message;
    EXPECT_EQ(typed_global->link_name, "?state@n@@3HA");

    const auto string_array = renderer.resolve_global_linkage(
        core::SourceMaterializationGlobalLinkageRequest{"global.2", "n::text", {}, "char", {1U}, true}, types);
    ASSERT_TRUE(string_array) << string_array.error().message;
    EXPECT_EQ(string_array->link_name, "?text@n@@3QBDB");

    const auto fallback_array = renderer.resolve_global_linkage(
        core::SourceMaterializationGlobalLinkageRequest{"global.3", "bytes", {}, "uint1", {64U}, false}, types);
    ASSERT_TRUE(fallback_array) << fallback_array.error().message;
    EXPECT_EQ(fallback_array->link_name, "?bytes@@3PAEA");

    // MASM-only generation has the original storage extent but may not have any C++ declaration.
    const auto missing_scalar = renderer.resolve_global_linkage(
        core::SourceMaterializationGlobalLinkageRequest{"global.4", "n::published", {}, {}, {}, false, 0U, 8U},
        types);
    ASSERT_TRUE(missing_scalar) << missing_scalar.error().message;
    EXPECT_EQ(missing_scalar->link_name, "?published@n@@3_KA");
    const auto missing_array = renderer.resolve_global_linkage(
        core::SourceMaterializationGlobalLinkageRequest{"global.5", "bytes", "missing.type", {}, {}, false, 0U, 64U},
        types);
    ASSERT_TRUE(missing_array) << missing_array.error().message;
    EXPECT_EQ(missing_array->link_name, fallback_array->link_name);
}

[[nodiscard]] core::GeneratedSourceFile type_source_file(std::string id, std::string relative_path,
                                                         std::span<const std::string> type_ids,
                                                         std::uint64_t revision = 0U) {
    core::GeneratedSourceFile file;
    file.id = std::move(id);
    file.relative_path = std::move(relative_path);
    file.kind = core::GeneratedSourceFileKind::header;
    file.revision = revision;
    file.members.reserve(type_ids.size());
    for (const auto& type_id : type_ids)
        file.members.push_back({core::GeneratedSourceEntityKind::data_type, type_id,
                                core::GeneratedSourceEntityRole::declaration});
    return file;
}

[[nodiscard]] core::SourceMaterializationInput make_type_materialization_input() {
    core::DataTypeDescriptor integer;
    integer.id = "type.i32";
    integer.name = "int32";
    integer.kind = core::DataTypeKind::signed_integer;
    integer.size = 4U;
    integer.alignment = 4U;

    core::DataTypeDescriptor player;
    player.id = "type.player";
    player.name = "Player";
    player.namespace_name = "game";
    player.namespace_id = core::NamespaceId{"namespace.game"};
    player.kind = core::DataTypeKind::structure;
    player.size = 4U;
    player.alignment = 4U;
    player.fields = {core::DataTypeField{.id = "field.player.health",
                                         .name = "health",
                                         .type_id = integer.id,
                                         .offset = 0U,
                                         .length = 4U,
                                         .ordinal = 0U}};

    core::SourceMaterializationInput input;
    input.project_id = "project.test";
    input.project_revision = 17U;
    input.file_generation = 6U;
    input.file.id = "types.player";
    input.file.relative_path = "types/player.h";
    input.file.kind = core::GeneratedSourceFileKind::header;
    input.file.revision = 5U;
    input.file.members = {core::GeneratedSourceFileMember{
        core::GeneratedSourceEntityKind::data_type, player.id, core::GeneratedSourceEntityRole::declaration}};
    input.types = {integer, player};
    const std::array primitive_type_ids{integer.id};
    input.generated_source_files = {type_source_file("types.primitives", "types/builtins.h", primitive_type_ids, 2U)};
    return input;
}

[[nodiscard]] core::FunctionSnapshot make_function() {
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{
        core::EntityId{"function.main"},
        core::Address{core::AddressSpaceId{"ram"}, 0x1000U},
    };
    function.name = "update";
    function.namespace_name = "game";
    function.namespace_id = core::NamespaceId{"namespace.game"};
    return function;
}

TEST(SourceMaterializationService, TypeCommentAfterNamespaceOpenerDoesNotDuplicateTheScope) {
    core::DataTypeDescriptor commented;
    commented.id = "type.commented";
    commented.name = "CommentedType";
    commented.namespace_name = "game";
    commented.kind = core::DataTypeKind::structure;
    commented.size = 4U;
    commented.alignment = 4U;
    commented.comment = "A comment before the first namespace member";

    const std::array type_ids{commented.id};
    core::SourceMaterializationInput input;
    input.project_id = "project.test";
    input.project_revision = 1U;
    input.file_generation = 1U;
    input.file = type_source_file("types.commented", "types/game/CommentedType.h", type_ids);
    input.file.order_mode = core::GeneratedSourceOrderMode::manual;
    input.types = {commented};

    const service::SourceMaterializationService renderer;
    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& header = result->files.front().content;
    const auto count = [&header](std::string_view text) {
        std::size_t occurrences{};
        for (std::size_t position{}; (position = header.find(text, position)) != std::string::npos;
             position += text.size())
            ++occurrences;
        return occurrences;
    };
    EXPECT_EQ(count("namespace game {"), 2U) << header;
    EXPECT_EQ(count("} // namespace game"), 2U) << header;
    const auto namespace_open = header.rfind("namespace game {");
    const auto comment = header.find("// A comment before the first namespace member");
    const auto declaration = header.find("struct alignas(4) CommentedType {");
    ASSERT_NE(namespace_open, std::string::npos) << header;
    ASSERT_NE(comment, std::string::npos) << header;
    ASSERT_NE(declaration, std::string::npos) << header;
    EXPECT_LT(namespace_open, comment);
    EXPECT_LT(comment, declaration);
}

[[nodiscard]] core::Decompilation make_decompilation(const core::FunctionSnapshot& function) {
    core::Decompilation result;
    result.function = function.key;
    result.status = core::DecompilationStatus::complete;
    result.c_source = "void FUN_1000(void)\n{\n    return;\n}\n";
    return result;
}

[[nodiscard]] core::SourceMaterializationInput make_function_input(core::GeneratedSourceFileKind kind) {
    const auto function = make_function();
    core::SourceMaterializationInput input;
    input.project_id = "project.test";
    input.project_revision = 19U;
    input.file_generation = kind == core::GeneratedSourceFileKind::header ? 3U : 4U;
    input.file.id = kind == core::GeneratedSourceFileKind::header ? "functions.main.header"
                                                                 : "functions.main.implementation";
    input.file.relative_path =
        kind == core::GeneratedSourceFileKind::header ? "functions/main.h" : "functions/main.cpp";
    input.file.kind = kind;
    input.file.members = {core::GeneratedSourceFileMember{
        core::GeneratedSourceEntityKind::function, function.key.entity.value(),
        kind == core::GeneratedSourceFileKind::header ? core::GeneratedSourceEntityRole::declaration
                                                      : core::GeneratedSourceEntityRole::definition}};
    input.paired_header_relative_path = "functions/main.h";
    input.functions = {function};
    input.decompilations = {make_decompilation(function)};
    if (kind == core::GeneratedSourceFileKind::header)
        input.function_artifacts = {{function.key.entity.value(), input.decompilations.front().c_source, std::nullopt}};
    return input;
}

TEST(SourceMaterializationService, RepairsFlattenedMemberPathsInExistingFunctionArtifacts) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);

    core::DataTypeDescriptor bits{
        .id = "type.bits",
        .name = "Flags",
        .kind = core::DataTypeKind::structure,
        .fields = {core::DataTypeField{.id = "field.alignment",
                                       .name = "HasAlignment",
                                       .type_id = "type.bool",
                                       .offset = 0U,
                                       .length = 1U,
                                       .bit_offset = 2U,
                                       .bit_size = 1U}}};
    core::DataTypeDescriptor storage{
        .id = "type.storage",
        .name = "Storage",
        .kind = core::DataTypeKind::union_type,
        .fields = {core::DataTypeField{.id = "field.bits",
                                       .name = "Bits",
                                       .type_id = bits.id,
                                       .length = 4U}}};
    core::DataTypeDescriptor handler{
        .id = "type.handler",
        .name = "HandlerData",
        .kind = core::DataTypeKind::structure,
        .fields = {core::DataTypeField{.id = "field.storage",
                                       .name = "u",
                                       .type_id = storage.id,
                                       .length = 4U}}};
    core::DataTypeDescriptor handler_pointer{
        .id = "type.handler-pointer",
        .name = "HandlerDataPointer",
        .kind = core::DataTypeKind::pointer,
        .element_type = handler.id};
    core::DataTypeDescriptor boolean{
        .id = "type.bool", .name = "bool", .kind = core::DataTypeKind::boolean, .size = 1U};
    input.types = {bits, storage, handler, handler_pointer, boolean};

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.parameters = {core::FunctionParameter{.name = "param_3",
                                                    .type = core::DataTypeId{handler_pointer.id}}};
    input.function_artifacts = {core::SourceMaterializationFunctionArtifact{
        .function_id = input.functions.front().key.entity.value(),
        .source = "void_t __cdecl update(HandlerData* param_3) {\n"
                  "  if (param_3->HasAlignment != 0) { return; }\n"
                  "}\n",
        .signature = signature}};

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    EXPECT_NE(output->files.front().content.find("param_3->u.Bits.HasAlignment"), std::string::npos)
        << output->files.front().content;
    EXPECT_EQ(output->files.front().content.find("param_3->HasAlignment"), std::string::npos)
        << output->files.front().content;
}

TEST(SourceMaterializationService, MapsFieldTokensFromFinalFunctionImplementationBytes) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    auto& function = input.functions.front();

    core::DataTypeDescriptor structure{
        .id = "type.map-structure",
        .name = "Ped_",
        .namespace_name = "engine",
        .kind = core::DataTypeKind::structure,
        .size = 4U,
        .alignment = 4U,
        .fields = {core::DataTypeField{.id = "field.map-structure.value",
                                       .name = "value",
                                       .type_id = "type.u32",
                                       .offset = 0U,
                                       .length = 4U}}};
    core::DataTypeDescriptor pointer{
        .id = "type.map-structure.pointer",
        .name = "MapStructurePointer",
        .namespace_name = "engine",
        .kind = core::DataTypeKind::pointer,
        .size = 8U,
        .alignment = 8U,
        .element_type = structure.id};
    core::DataTypeDescriptor u32{
        .id = "type.u32", .name = "uint32_t", .kind = core::DataTypeKind::unsigned_integer, .size = 4U,
        .alignment = 4U};
    input.types = {structure, pointer, u32};

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{u32.id};
    signature.parameters = {core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{pointer.id}}};
    auto snapshot_signature = signature;
    snapshot_signature.parameters.front().type = core::DataTypeId{"Ped_*"};
    function.signature = snapshot_signature;
    const std::string source =
        "uint32_t __cdecl update(MapStructurePointer param_1) {\n"
        "  return param_1->value;\n"
        "}\n";
    input.function_artifacts = {core::SourceMaterializationFunctionArtifact{
        .function_id = function.key.entity.value(), .source = source, .signature = signature}};

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    const auto& file = output->files.front();
    const auto field = std::ranges::find_if(file.source_map, [](const auto& entry) {
        return entry.entity_id == "field.map-structure.value";
    });
    ASSERT_NE(field, file.source_map.end()) << file.content;
    EXPECT_EQ(field->owner_id, function.key.entity.value());
    EXPECT_EQ(field->name, "value");
    EXPECT_EQ(field->end_column - field->start_column, std::string_view{"value"}.size());
}

TEST(SourceMaterializationService, SelectsCollisionResolvedNativeTypeAliasFromFunctionNamespace) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);

    core::DataTypeDescriptor global_file;
    global_file.id = "type.global-file";
    global_file.name = "FILE";
    global_file.kind = core::DataTypeKind::structure;
    global_file.size = 8U;
    global_file.alignment = 8U;

    core::DataTypeDescriptor game_file = global_file;
    game_file.id = "type.game-file";
    game_file.namespace_name = "game";

    input.types = {global_file, game_file};
    const std::array global_file_id{global_file.id};
    const std::array game_file_id{game_file.id};
    input.generated_source_files = {
        type_source_file("types.global-file", "types/global-file.h", global_file_id),
        type_source_file("types.game-file", "types/game-file.h", game_file_id),
    };
    input.decompilations.front().c_source = "void update(void) { FILE* stream{}; }\n";

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    EXPECT_NE(result->files.front().content.find("::game::FILE* stream"), std::string::npos)
        << result->files.front().content;
    EXPECT_EQ(result->files.front().content.find("::FILE_* stream"), std::string::npos)
        << result->files.front().content;
}

TEST(SourceMaterializationService, RewritesTrailingUnderscoreAliasUsedByNativeBodyCasts) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    input.functions.front().namespace_name = "LocaleUpdate_ns";

    core::DataTypeDescriptor locale_pointers;
    locale_pointers.id = "type.crt-locale-pointers";
    locale_pointers.name = "__crt_locale_pointers";
    locale_pointers.kind = core::DataTypeKind::structure;
    locale_pointers.size = 16U;
    locale_pointers.alignment = 8U;
    input.types = {locale_pointers};
    const std::array locale_type_id{locale_pointers.id};
    input.generated_source_files = {
        type_source_file("types.crt-locale-pointers", "types/crt/locale-pointers.h", locale_type_id),
    };
    input.decompilations.front().c_source =
        "void update(void) { auto locale = (__crt_locale_pointers*)0; int4* ordinary = (int4*)0; }\n";

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    EXPECT_NE(result->files.front().content.find("auto locale = (::__crt_locale_pointers_*)0"), std::string::npos)
        << result->files.front().content;
    EXPECT_EQ(result->files.front().content.find("(__crt_locale_pointers*)"), std::string::npos)
        << result->files.front().content;
    EXPECT_NE(result->files.front().content.find("int4* ordinary = (int4*)0"), std::string::npos)
        << "Alias rewriting must leave compilable pointer casts unchanged. " << result->files.front().content;
}

/// Rewrites a temporary enum local whose metadata carries a qualified source type name instead of its stable ID.
TEST(SourceMaterializationService, ResolvesTemporaryEnumLocalTypeByQualifiedSourceName) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    auto& function = input.functions.front();
    function.variables.push_back(core::VariableDescription{
        .id = core::EntityId{"local.module-id"},
        .name = "_Var7",
        .type = core::DataTypeId{"_anon_391CF84C::module_id"},
    });

    core::DataTypeDescriptor module_id;
    module_id.id = "ghidra.type.module-id";
    module_id.name = "module_id";
    module_id.namespace_name = "_anon_391CF84C";
    module_id.kind = core::DataTypeKind::enumeration;
    module_id.size = 4U;
    module_id.alignment = 4U;
    module_id.enum_values = {core::DataTypeEnumValue{"enum.module-id.kernel32", "kernel32", 18, 18, {}}};
    input.types.push_back(module_id);
    const std::array module_id_types{module_id.id};
    input.generated_source_files = {type_source_file("types.module-id", "types/ghidra/module_id.h", module_id_types)};

    const std::string source =
        "void update(void) { _anon_391CF84C::module_id _Var7; auto value = module_handles_[_Var7]; }\n";
    input.decompilations.front().c_source = source;
    input.function_artifacts.push_back(
        core::SourceMaterializationFunctionArtifact{function.key.entity.value(), source, std::nullopt});

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    EXPECT_NE(result->files.front().content.find(
                  "module_handles_[static_cast<::std::underlying_type_t<decltype(_Var7)>>(_Var7)]"),
              std::string::npos)
        << result->files.front().content;
}

TEST(SourceMaterializationService, PreservesLocalNamesAlsoUsedByRecoveredEnumerators) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    auto& function = input.functions.front();
    core::DataTypeDescriptor mode;
    mode.id = "type.mode";
    mode.name = "Mode";
    mode.namespace_name = "game";
    mode.kind = core::DataTypeKind::enumeration;
    mode.size = 4U;
    mode.alignment = 4U;
    mode.enum_values = {core::DataTypeEnumValue{"enum.mode.uninitialized", "uninitialized", 0U, 0, {}}};
    input.types.push_back(mode);
    function.variables.push_back(core::VariableDescription{
        .id = core::EntityId{"local.mode"}, .name = "mode", .type = core::DataTypeId{mode.id}});
    const std::string source =
        "void update(void) {\n    int4 uninitialized = 3;\n"
        "    mode = game::Mode::uninitialized;\n    use(uninitialized);\n}\n";
    input.decompilations.front().c_source = source;
    input.function_artifacts = {{function.key.entity.value(), source, std::nullopt}};

    const auto result = renderer.materialize(input, {});
    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    EXPECT_TRUE(result->files.front().content.contains("int4 uninitialized = 3;")) << result->files.front().content;
    EXPECT_TRUE(result->files.front().content.contains("use(uninitialized);")) << result->files.front().content;
    EXPECT_TRUE(result->files.front().content.contains("game::Mode::uninitialized")) << result->files.front().content;
}

TEST(SourceMaterializationService, QualifiedFunctionNameIndexesItsPhysicalSourceFile) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::header);
    input.functions.front().name = "engine::types::update";
    input.functions.front().namespace_name.clear();
    input.functions.front().namespace_id = core::NamespaceId{"namespace.engine.types"};

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& dependencies = result->files.front().dependencies;
    EXPECT_TRUE(std::ranges::contains(dependencies, core::SourceEntityDependency{
                                                         core::SourceDependencyEntityKind::namespace_id,
                                                         "namespace.engine.types", {}}));
}

TEST(SourceMaterializationService, FunctionHeaderResolvesNativePointerTypeAndDemangledNamespace) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::header);
    auto& function = input.functions.front();
    function.name = "filt0";
    function.namespace_name = "`__FrameHandler3::CxxCallCatchBlock'::__l1";
    function.namespace_id = core::NamespaceId{"namespace.frame-handler-filter"};
    input.decompilations.front().c_source = "void filt0(_EXCEPTION_POINTERS* param_1) { return; }\n";
    input.function_artifacts.front().source = input.decompilations.front().c_source;

    core::DataTypeDescriptor exception_pointers;
    exception_pointers.id = "type.exception-pointers";
    exception_pointers.name = "_EXCEPTION_POINTERS";
    exception_pointers.kind = core::DataTypeKind::structure;
    exception_pointers.size = 16U;
    exception_pointers.alignment = 8U;
    input.types.push_back(exception_pointers);
    const std::array exception_type_ids{exception_pointers.id};
    input.generated_source_files.push_back(type_source_file(
        "types.exception-pointers", "types/ghidra/_root/composite_data_types.h", exception_type_ids, 1U));

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& header = result->files.front().content;
    EXPECT_NE(header.find("#include \"types/ghidra/_root/composite_data_types.h\""), std::string::npos) << header;
    EXPECT_NE(header.find("namespace FrameHandler3_ns"), std::string::npos) << header;
    EXPECT_EQ(header.find("namespace __FrameHandler3"), std::string::npos) << header;
}

TEST(SourceMaterializationService, FunctionHeaderUsesMaterializedNamespacesForNativeDeclarations) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::header);
    auto& function = input.functions.front();
    function.name = "GetRangeOfTrysToCheck";
    function.namespace_name = "__FrameHandler3";
    function.namespace_id = core::NamespaceId{"namespace.frame-handler"};
    const std::string source =
        "std::Pair *__cdecl GetRangeOfTrysToCheck(__FrameHandler3::TryBlockMap_* param_1) { return nullptr; }\n";
    input.decompilations.front().c_source = source;
    input.function_artifacts.front().source = source;

    core::DataTypeDescriptor pair;
    pair.id = "type.std.pair";
    pair.name = "Pair";
    pair.namespace_name = "std";
    pair.kind = core::DataTypeKind::structure;
    pair.size = 8U;
    pair.alignment = 8U;
    core::DataTypeDescriptor try_block_map;
    try_block_map.id = "type.frame-handler.try-block-map";
    try_block_map.name = "TryBlockMap_";
    try_block_map.namespace_name = "__FrameHandler3";
    try_block_map.kind = core::DataTypeKind::structure;
    try_block_map.size = 8U;
    try_block_map.alignment = 8U;
    input.types = {pair, try_block_map};
    const std::array pair_ids{pair.id};
    const std::array try_block_map_ids{try_block_map.id};
    input.generated_source_files = {
        input.file,
        type_source_file("types.std.pair", "types/ghidra/std/std.h", pair_ids),
        type_source_file("types.frame-handler", "types/ghidra/__FrameHandler3/__FrameHandler3.h",
                         try_block_map_ids),
    };

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& header = result->files.front().content;
    EXPECT_NE(header.find("std_::Pair"), std::string::npos) << header;
    EXPECT_NE(header.find("FrameHandler3_ns::TryBlockMap_"), std::string::npos) << header;
    EXPECT_EQ(header.find("std::Pair"), std::string::npos) << header;
    EXPECT_EQ(header.find("__FrameHandler3::TryBlockMap_"), std::string::npos) << header;
}

TEST(SourceMaterializationService, FunctionHeaderUsesCollisionResolvedNativeTypeNames) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::header);
    auto& function = input.functions.front();
    function.name = "refresh_locale";
    const std::string source = "_LocaleUpdate_ *refresh_locale(_LocaleUpdate_ *param_1) { return param_1; }\n";
    input.decompilations.front().c_source = source;
    input.function_artifacts.front().source = source;

    core::DataTypeDescriptor locale_update;
    locale_update.id = "ghidra.type.locale-update";
    locale_update.name = "_LocaleUpdate_";
    locale_update.kind = core::DataTypeKind::structure;
    locale_update.size = 32U;
    locale_update.alignment = 8U;
    locale_update.source_archive = "ghidra.gzf";
    input.types = {locale_update};
    const std::array locale_update_ids{locale_update.id};
    input.generated_source_files = {
        input.file,
        type_source_file("types.locale-update", "types/ghidra/_global/part_001.h", locale_update_ids),
    };

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& header = result->files.front().content;
    EXPECT_NE(header.find("::_LocaleUpdate__ *"), std::string::npos) << header;
    EXPECT_EQ(header.find("::_LocaleUpdate_*"), std::string::npos) << header;
}

/// Resolves an unqualified global pointer type to its complete declaration when GZF repeats forward-only descriptors.
TEST(SourceMaterializationService, FunctionHeaderUsesCompleteGlobalTypeForAmbiguousImportedPointerSpelling) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::header);
    auto& function = input.functions.front();
    function.name = "filt0";
    function.namespace_name = "`__FrameHandler3::CxxCallCatchBlock'::__l1";
    function.namespace_id = core::NamespaceId{"namespace.frame-handler-filter"};
    input.decompilations.front().c_source = "void filt0(_EXCEPTION_POINTERS* param_1) { return; }\n";
    input.function_artifacts.front().source = input.decompilations.front().c_source;

    core::DataTypeDescriptor forward;
    forward.id = "type.exception-pointers.forward";
    forward.name = "_EXCEPTION_POINTERS";
    forward.kind = core::DataTypeKind::structure;
    core::DataTypeDescriptor definition;
    definition.id = "type.exception-pointers.definition";
    definition.name = "_EXCEPTION_POINTERS";
    definition.kind = core::DataTypeKind::structure;
    definition.size = 16U;
    definition.alignment = 8U;
    definition.fields = {core::DataTypeField{.id = "field.exception-pointers.record",
                                             .name = "ExceptionRecord",
                                             .type_id = "type.opaque-pointer",
                                             .offset = 0U,
                                             .length = 8U,
                                             .ordinal = 0U},
                         core::DataTypeField{.id = "field.exception-pointers.context",
                                             .name = "ContextRecord",
                                             .type_id = "type.opaque-pointer",
                                             .offset = 8U,
                                             .length = 8U,
                                             .ordinal = 1U}};
    auto module_definition = definition;
    module_definition.id = "type.exception-pointers.module-definition";
    const std::array forward_ids{forward.id};
    const std::array definition_ids{definition.id};
    input.types = {forward, definition, module_definition};
    input.generated_source_files = {
        input.file,
        type_source_file("types.exception-pointers.forward", "types/ghidra/_global/part_000.h", forward_ids),
        type_source_file("types.exception-pointers.definition", "types/ghidra/_global/part_002.h", definition_ids),
        type_source_file("types.exception-pointers.module-definition", "types/ghidra/excpt/excpt.h",
                         std::array<std::string, 1>{module_definition.id}),
    };

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& header = result->files.front().content;
    EXPECT_NE(header.find("#include \"types/ghidra/_global/part_002.h\""), std::string::npos) << header;
    EXPECT_EQ(header.find("struct _EXCEPTION_POINTERS;"), std::string::npos) << header;
    EXPECT_NE(header.find("void filt0(_EXCEPTION_POINTERS* param_1);"), std::string::npos) << header;
}

TEST(SourceMaterializationService, RendersTypeDeclarationsInGenericFileWithStableMapsDigestAndIncludeIdentity) {
    const service::SourceMaterializationService renderer;
    const auto input = make_type_materialization_input();

    const auto first = renderer.materialize(input, {});
    const auto second = renderer.materialize(input, {});

    ASSERT_TRUE(first.has_value());
    ASSERT_TRUE(second.has_value());
    ASSERT_EQ(first->files.size(), 1U);
    const auto& file = first->files.front();
    EXPECT_EQ(file.relative_path, "types/player.h");
    EXPECT_EQ(file.generation, 6U);
    EXPECT_EQ(file.project_revision, 17U);
    EXPECT_NE(file.content.find("namespace game"), std::string::npos);
    EXPECT_NE(file.content.find("#include \"types/builtins.h\""), std::string::npos);
    EXPECT_TRUE(file.content_digest.starts_with("sha256:"));
    EXPECT_EQ(file.content_digest, second->files.front().content_digest);
    ASSERT_EQ(file.included_source_files.size(), 1U);
    EXPECT_EQ(file.included_source_files.front(), core::SourceFileIdentity{"types.primitives"});
    EXPECT_EQ(file.dependency_coverage, core::SourceDependencyCoverage::complete);
    EXPECT_TRUE(std::ranges::contains(file.dependencies,
                                      core::SourceEntityDependency{core::SourceDependencyEntityKind::data_type,
                                                                   "type.player", {}}));
    EXPECT_TRUE(std::ranges::contains(file.dependencies,
                                      core::SourceEntityDependency{core::SourceDependencyEntityKind::structure_field,
                                                                   "field.player.health", {}}));
    EXPECT_TRUE(std::ranges::contains(file.dependencies,
                                      core::SourceEntityDependency{core::SourceDependencyEntityKind::data_type,
                                                                   "type.i32", {}}));

    const auto type = std::ranges::find_if(file.source_map, [](const auto& entry) {
        return entry.entity_id == "type.player";
    });
    ASSERT_NE(type, file.source_map.end());
    EXPECT_EQ(type->file_generation, 6U);
    const auto field = std::ranges::find_if(file.source_map, [](const auto& entry) {
        return entry.entity_id == "field.player.health" &&
               entry.role == core::SourceMaterializationRangeRole::field_name;
    });
    ASSERT_NE(field, file.source_map.end());
    EXPECT_EQ(field->owner_id, "type.player");
    EXPECT_EQ(field->referenced_type_id, "type.i32");
}

/// Keeps a recovered by-value dependency in the final header when cycle breaking inlines its declaration.
TEST(SourceMaterializationService, PreservesInlinedOmittedAggregateDeclarationDuringComposition) {
    core::DataTypeDescriptor uint64;
    uint64.id = "type.inline.uint64";
    uint64.name = "uint64";
    uint64.kind = core::DataTypeKind::unsigned_integer;
    uint64.size = 8U;
    uint64.alignment = 8U;

    core::DataTypeDescriptor int64;
    int64.id = "type.inline.int64";
    int64.name = "int64";
    int64.kind = core::DataTypeKind::signed_integer;
    int64.size = 8U;
    int64.alignment = 8U;

    core::DataTypeDescriptor vector128;
    vector128.id = "type.inline.vector128";
    vector128.name = "_M128A";
    vector128.kind = core::DataTypeKind::structure;
    vector128.size = 16U;
    vector128.alignment = 8U;
    vector128.fields = {
        core::DataTypeField{.id = "field.inline.vector128.low", .name = "Low", .type_id = uint64.id,
                            .offset = 0U, .length = 8U, .ordinal = 0U},
        core::DataTypeField{.id = "field.inline.vector128.high", .name = "High", .type_id = int64.id,
                            .offset = 8U, .length = 8U, .ordinal = 1U},
    };

    core::DataTypeDescriptor vector_array;
    vector_array.id = "type.inline.vector128.array2";
    vector_array.kind = core::DataTypeKind::array;
    vector_array.element_type = vector128.id;
    vector_array.element_count = 2U;
    vector_array.size = 32U;

    core::DataTypeDescriptor context;
    context.id = "type.inline.context";
    context.name = "_CONTEXT_u_256_s_1";
    context.namespace_name = "_CONTEXT";
    context.kind = core::DataTypeKind::structure;
    context.size = 32U;
    context.alignment = 8U;
    context.fields = {core::DataTypeField{.id = "field.inline.context.header", .name = "Header",
                                          .type_id = vector_array.id, .offset = 0U, .length = 32U,
                                          .ordinal = 0U}};

    constexpr std::string_view context_path{"types/ghidra/_CONTEXT/_CONTEXT.h"};
    constexpr std::string_view vector_path{"types/ghidra/_global/part_000.h"};
    const std::array context_ids{context.id};
    const std::array vector_ids{vector128.id};
    const std::array primitive_ids{uint64.id, int64.id};
    core::SourceMaterializationInput input;
    input.project_id = "project.inline-omitted-aggregate";
    input.project_revision = 5U;
    input.file_generation = 2U;
    input.file = type_source_file("types.inline.context", std::string{context_path}, context_ids);
    input.types = {uint64, int64, vector128, vector_array, context};
    input.generated_source_files = {
        input.file,
        type_source_file("types.inline.vector", std::string{vector_path}, vector_ids),
        type_source_file("types.inline.primitives", "types/builtins.h", primitive_ids),
    };
    input.omitted_header_dependencies[std::string{context_path}].emplace(vector_path);

    const service::SourceMaterializationService renderer;
    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& header = result->files.front().content;
    EXPECT_EQ(header.find("#include \"types/ghidra/_global/part_000.h\""), std::string::npos) << header;
    EXPECT_NE(header.find("// <recode-type id=\"type.inline.vector128\">"), std::string::npos) << header;
    EXPECT_NE(header.find("struct alignas(8) _M128A {"), std::string::npos) << header;
    EXPECT_NE(header.find("_M128A Header[2];"), std::string::npos) << header;
    EXPECT_EQ(header.find("unknown_bytes"), std::string::npos) << header;
}

/// Keeps a named opaque scalar alias when a cycle forces its owning header include to be omitted.
TEST(SourceMaterializationService, PreservesInlinedOmittedUnknownScalarDeclarationDuringComposition) {
    core::DataTypeDescriptor offset32;
    offset32.id = "type.inline.offset32";
    offset32.name = "ImageBaseOffset32";
    offset32.kind = core::DataTypeKind::unknown;
    offset32.size = 4U;
    offset32.alignment = 4U;
    offset32.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor unwind_map_entry;
    unwind_map_entry.id = "type.inline.unwind_map_entry";
    unwind_map_entry.name = "UnwindMapEntry";
    unwind_map_entry.kind = core::DataTypeKind::structure;
    unwind_map_entry.size = 4U;
    unwind_map_entry.alignment = 4U;
    unwind_map_entry.fields = {core::DataTypeField{.id = "field.inline.unwind_map_entry.action",
                                                    .name = "action",
                                                    .type_id = offset32.id,
                                                    .offset = 0U,
                                                    .length = 4U,
                                                    .ordinal = 0U}};

    constexpr std::string_view owner_path{"types/ghidra/_global/part_000.h"};
    constexpr std::string_view offset_path{"types/ghidra/_global/part_001.h"};
    const std::array owner_ids{unwind_map_entry.id};
    const std::array offset_ids{offset32.id};
    core::SourceMaterializationInput input;
    input.project_id = "project.inline-omitted-unknown-scalar";
    input.project_revision = 6U;
    input.file_generation = 3U;
    input.file = type_source_file("types.inline.unwind-map", std::string{owner_path}, owner_ids);
    input.types = {offset32, unwind_map_entry};
    input.generated_source_files = {
        input.file,
        type_source_file("types.inline.offset", std::string{offset_path}, offset_ids),
    };
    input.omitted_header_dependencies[std::string{owner_path}].emplace(offset_path);

    const service::SourceMaterializationService renderer;
    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& header = result->files.front().content;
    EXPECT_NE(header.find("using ImageBaseOffset32 = ::re::unknown_bytes<4U>;"), std::string::npos) << header;
    EXPECT_NE(header.find("ImageBaseOffset32 action;"), std::string::npos) << header;
    EXPECT_EQ(header.find("unknown_bytes<1U> action[4]"), std::string::npos) << header;
}

/// Uses Ghidra's intrinsic wchar_t spelling for fixed-width character arrays instead of opaque bytes.
TEST(SourceMaterializationService, RendersIntrinsicWideCharacterArrayWithItsRecoveredElementType) {
    core::DataTypeDescriptor wchar;
    wchar.id = "type.inline.wchar_t";
    wchar.name = "wchar_t_";
    wchar.source_name = "wchar_t";
    wchar.kind = core::DataTypeKind::unknown;
    wchar.size = 2U;
    wchar.alignment = 2U;
    wchar.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor wchar_array;
    wchar_array.id = "type.inline.wchar_t.array64";
    wchar_array.kind = core::DataTypeKind::array;
    wchar_array.element_type = wchar.id;
    wchar_array.element_count = 64U;
    wchar_array.size = 128U;
    wchar_array.alignment = 2U;

    core::DataTypeDescriptor locale_strings;
    locale_strings.id = "type.inline.locale_strings";
    locale_strings.name = "strings";
    locale_strings.namespace_name = "crt::locale";
    locale_strings.kind = core::DataTypeKind::structure;
    locale_strings.size = 128U;
    locale_strings.alignment = 2U;
    locale_strings.fields = {core::DataTypeField{.id = "field.inline.locale_strings.language",
                                                  .name = "szLanguage",
                                                  .type_id = wchar_array.id,
                                                  .offset = 0U,
                                                  .length = 128U,
                                                  .ordinal = 0U}};

    const std::array owner_ids{locale_strings.id};
    const std::array<std::string, 0> no_builtin_members{};
    core::SourceMaterializationInput input;
    input.project_id = "project.intrinsic-wide-character-array";
    input.project_revision = 7U;
    input.file_generation = 4U;
    input.target_wchar_size = 2U;
    input.file = type_source_file("types.inline.locale", "types/ghidra/crt/locale/locale.h", owner_ids);
    input.types = {wchar, wchar_array, locale_strings};
    input.generated_source_files = {
        input.file,
        type_source_file("types.inline.builtins", "types/builtins.h", no_builtin_members),
    };

    const service::SourceMaterializationService renderer;
    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& header = result->files.front().content;
    EXPECT_NE(header.find("wchar_t szLanguage[64];"), std::string::npos) << header;
    EXPECT_EQ(header.find("unknown_bytes"), std::string::npos) << header;
}

/// Keeps imported unknown scalar parameters valid when cycle breaking omits their owning type header.
TEST(SourceMaterializationService, UsesFixedWidthSpellingForUnknownScalarWhenItsHeaderIsOmitted) {
    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.name = "void_t";
    void_type.kind = core::DataTypeKind::void_type;
    void_type.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor wchar16;
    wchar16.id = "type.wchar16";
    wchar16.name = "wchar16";
    wchar16.kind = core::DataTypeKind::unknown;
    wchar16.size = 2U;
    wchar16.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor builtin_wchar;
    builtin_wchar.id = "type.builtin-wchar";
    builtin_wchar.name = "wchar_t_";
    builtin_wchar.source_name = "wchar_t";
    builtin_wchar.kind = core::DataTypeKind::unknown;
    builtin_wchar.size = 2U;
    builtin_wchar.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor callback;
    callback.id = "type.callback";
    callback.name = "_func___cdecl_void_wchar16";
    callback.kind = core::DataTypeKind::function_definition;
    callback.source_archive = "ghidra.gzf";
    callback.function_signature = core::DataTypeFunctionSignature{
        .return_type = void_type.id,
        .parameters = {{"parameter.callback.wchar16", "value", wchar16.id, 0U, {}, {}},
                       {"parameter.callback.builtin-wchar", "wide_value", builtin_wchar.id, 1U, {}, {}}},
        .calling_convention = "cdecl"};

    core::DataTypeDescriptor callback_alias;
    callback_alias.id = "type.callback.alias";
    callback_alias.name = "CallbackAlias";
    callback_alias.kind = core::DataTypeKind::typedef_type;
    callback_alias.element_type = callback.id;
    callback_alias.source_archive = "ghidra.gzf";

    const std::array callback_ids{callback.id};
    const std::array scalar_ids{wchar16.id, builtin_wchar.id, callback_alias.id};
    core::SourceMaterializationInput input;
    input.project_id = "project.unknown-scalar-cycle";
    input.project_revision = 3U;
    input.file_generation = 1U;
    input.file = type_source_file("types.callback", "types/a_callback.h", callback_ids);
    input.types = {void_type, wchar16, builtin_wchar, callback, callback_alias};
    input.generated_source_files = {
        type_source_file("types.builtins", "types/builtins.h", std::array{void_type.id}),
        input.file,
        type_source_file("types.scalars", "types/z_scalars.h", scalar_ids),
    };
    // Cycle planning is covered by GeneratedSourceTextBuilder tests. Pin its omission result here so this test
    // focuses on the materializer's recovery spelling for a known missing owner header.
    input.omitted_header_dependencies["types/a_callback.h"].emplace("types/z_scalars.h");

    const service::SourceMaterializationService renderer;
    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& header = result->files.front().content;
    EXPECT_NE(header.find("#include \"types/builtins.h\""), std::string::npos) << header;
    EXPECT_EQ(header.find("#include \"types/z_scalars.h\""), std::string::npos) << header;
    EXPECT_NE(header.find("::std::uint16_t"), std::string::npos) << header;
    EXPECT_EQ(header.find("wchar16 value"), std::string::npos) << header;
    EXPECT_NE(header.find("::std::uint16_t, wchar_t)"), std::string::npos) << header;
}

/// Resolves an omitted typedef even when a pointer descriptor hides it behind a recursive type edge.
TEST(SourceMaterializationService, ExpandsOmittedTypedefBehindPointerDescriptors) {
    core::DataTypeDescriptor target;
    target.id = "type.pointer-cycle.target";
    target.name = "Target";
    target.kind = core::DataTypeKind::structure;
    target.size = 8U;
    target.alignment = 8U;

    core::DataTypeDescriptor target_pointer;
    target_pointer.id = "type.pointer-cycle.target-pointer";
    target_pointer.name = "TargetPointer";
    target_pointer.kind = core::DataTypeKind::pointer;
    target_pointer.element_type = target.id;
    target_pointer.size = 8U;
    target_pointer.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor omitted_alias;
    omitted_alias.id = "type.pointer-cycle.omitted-alias";
    omitted_alias.name = "OmittedTargetPointer";
    omitted_alias.kind = core::DataTypeKind::typedef_type;
    omitted_alias.element_type = target_pointer.id;
    omitted_alias.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor pointer_to_omitted_alias;
    pointer_to_omitted_alias.id = "type.pointer-cycle.pointer-to-alias";
    pointer_to_omitted_alias.name = "PointerToOmittedAlias";
    pointer_to_omitted_alias.kind = core::DataTypeKind::pointer;
    pointer_to_omitted_alias.element_type = omitted_alias.id;
    pointer_to_omitted_alias.size = 8U;
    pointer_to_omitted_alias.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor visible_alias;
    visible_alias.id = "type.pointer-cycle.visible-alias";
    visible_alias.name = "VisiblePointerAlias";
    visible_alias.kind = core::DataTypeKind::typedef_type;
    visible_alias.element_type = pointer_to_omitted_alias.id;
    visible_alias.source_archive = "ghidra.gzf";

    const std::array visible_alias_ids{visible_alias.id};
    const std::array omitted_alias_ids{target.id, target_pointer.id, omitted_alias.id};
    core::SourceMaterializationInput input;
    input.project_id = "project.omitted-typedef-pointer-cycle";
    input.project_revision = 4U;
    input.file_generation = 1U;
    input.file = type_source_file("types.visible-alias", "types/a_alias.h", visible_alias_ids);
    input.types = {target, target_pointer, omitted_alias, pointer_to_omitted_alias, visible_alias};
    input.generated_source_files = {
        input.file,
        type_source_file("types.omitted-alias", "types/z_target.h", omitted_alias_ids),
    };
    input.omitted_header_dependencies["types/a_alias.h"].emplace("types/z_target.h");

    const service::SourceMaterializationService renderer;
    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& header = result->files.front().content;
    EXPECT_EQ(header.find("#include \"types/z_target.h\""), std::string::npos) << header;
    EXPECT_NE(header.find("using VisiblePointerAlias = ::Target**;"), std::string::npos) << header;
    EXPECT_EQ(header.find("OmittedTargetPointer"), std::string::npos) << header;
}

TEST(SourceMaterializationService, RestoresAddressToOmittedAggregateFieldAtFunctionCall) {
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    auto& function = input.functions.front();
    function.name = "use_pmd";

    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.name = "void_t";
    void_type.kind = core::DataTypeKind::void_type;

    core::DataTypeDescriptor integer;
    integer.id = "type.i32";
    integer.name = "int4";
    integer.kind = core::DataTypeKind::signed_integer;
    integer.size = 4U;
    integer.alignment = 4U;

    core::DataTypeDescriptor pmd;
    pmd.id = "type.pmd";
    pmd.name = "PMD";
    pmd.kind = core::DataTypeKind::structure;
    pmd.size = 12U;
    pmd.alignment = 4U;
    pmd.fields = {
        {.name = "mdisp", .type_id = integer.id, .offset = 0U, .length = 4U},
        {.name = "pdisp", .type_id = integer.id, .offset = 4U, .length = 4U},
        {.name = "vdisp", .type_id = integer.id, .offset = 8U, .length = 4U},
    };

    core::DataTypeDescriptor catchable;
    catchable.id = "type.catchable";
    catchable.name = "CatchableType";
    catchable.kind = core::DataTypeKind::structure;
    catchable.size = 12U;
    catchable.alignment = 4U;
    catchable.fields = {{.name = "thisDisplacement", .type_id = pmd.id, .offset = 0U, .length = 12U}};

    core::DataTypeDescriptor catchable_pointer;
    catchable_pointer.id = "type.catchable.pointer";
    catchable_pointer.name = "CatchableType*";
    catchable_pointer.kind = core::DataTypeKind::pointer;
    catchable_pointer.element_type = catchable.id;
    catchable_pointer.size = 8U;

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.parameters = {{.name = "param_4", .type = core::DataTypeId{catchable_pointer.id}, .ordinal = 0U}};
    function.signature = signature;
    input.types = {void_type, integer, pmd, catchable, catchable_pointer};
    const std::array pmd_ids{pmd.id};
    const std::array catchable_ids{catchable.id};
    input.generated_source_files = {
        type_source_file("types.catchable", "types/a_catchable.h", catchable_ids),
        type_source_file("types.pmd", "types/z_pmd.h", pmd_ids),
    };
    // The project-wide header pass can cut a dependency because of a cycle elsewhere in the complete type graph.
    // This selected per-function closure is acyclic, so its local planner cannot rediscover that published cut.
    input.omitted_header_dependencies["types/a_catchable.h"].emplace("types/z_pmd.h");
    input.decompilations.front().c_source =
        "void use_pmd(CatchableType* param_4) { AdjustPointer(object, &param_4->thisDisplacement); }\n";
    input.decompilations.front().recovered_signature = signature;

    const service::SourceMaterializationService renderer;
    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    EXPECT_NE(output->files.front().content.find(
                  "AdjustPointer(object, static_cast<::PMD*>(static_cast<void*>(&param_4->thisDisplacement)))"),
              std::string::npos)
        << output->files.front().content;
}

/// Keeps an imported pointer field typed when an omitted header leaves typedefs inside its pointee chain.
TEST(SourceMaterializationService, KeepsPointerFieldWhenPointeeTypedefHeaderIsOmitted) {
    core::DataTypeDescriptor exception_record;
    exception_record.id = "type.omitted-pointer-field.exception-record";
    exception_record.name = "_EXCEPTION_RECORD";
    exception_record.namespace_name = "excpt_h";
    exception_record.kind = core::DataTypeKind::structure;
    exception_record.size = 8U;
    exception_record.alignment = 8U;
    exception_record.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor exception_record_alias;
    exception_record_alias.id = "type.omitted-pointer-field.exception-record-alias";
    exception_record_alias.name = "EXCEPTION_RECORD";
    exception_record_alias.namespace_name = "winnt_h";
    exception_record_alias.kind = core::DataTypeKind::typedef_type;
    exception_record_alias.element_type = exception_record.id;
    exception_record_alias.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor exception_record_pointer;
    exception_record_pointer.id = "type.omitted-pointer-field.exception-record-pointer";
    exception_record_pointer.name = "PEXCEPTION_RECORD_value";
    exception_record_pointer.namespace_name = "winnt_h";
    exception_record_pointer.kind = core::DataTypeKind::pointer;
    exception_record_pointer.element_type = exception_record_alias.id;
    exception_record_pointer.size = 8U;
    exception_record_pointer.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor exception_record_pointer_alias;
    exception_record_pointer_alias.id = "type.omitted-pointer-field.exception-record-pointer-alias";
    exception_record_pointer_alias.name = "PEXCEPTION_RECORD";
    exception_record_pointer_alias.namespace_name = "winnt_h";
    exception_record_pointer_alias.kind = core::DataTypeKind::typedef_type;
    exception_record_pointer_alias.element_type = exception_record_pointer.id;
    exception_record_pointer_alias.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor exception_pointers;
    exception_pointers.id = "type.omitted-pointer-field.exception-pointers";
    exception_pointers.name = "_EXCEPTION_POINTERS";
    exception_pointers.namespace_name = "excpt_h";
    exception_pointers.kind = core::DataTypeKind::structure;
    exception_pointers.size = 8U;
    exception_pointers.alignment = 8U;
    exception_pointers.source_archive = "ghidra.gzf";
    exception_pointers.fields.push_back(core::DataTypeField{
        .id = "field.omitted-pointer-field.exception-record",
        .name = "ExceptionRecord",
        .type_id = exception_record_pointer_alias.id,
        .offset = 0U,
        .length = 8U,
    });

    const std::array visible_ids{exception_record.id, exception_pointers.id};
    const std::array omitted_ids{exception_record_alias.id, exception_record_pointer.id,
                                 exception_record_pointer_alias.id};
    core::SourceMaterializationInput input;
    input.project_id = "project.omitted-pointer-field";
    input.project_revision = 1U;
    input.file_generation = 1U;
    input.file = type_source_file("types.omitted-pointer-field", "types/a_exception.h", visible_ids);
    input.types = {exception_record, exception_record_alias, exception_record_pointer,
                   exception_record_pointer_alias, exception_pointers};
    input.generated_source_files = {
        input.file,
        type_source_file("types.omitted-pointer-dependencies", "types/z_winnt.h", omitted_ids),
    };
    input.omitted_header_dependencies["types/a_exception.h"].emplace("types/z_winnt.h");

    const service::SourceMaterializationService renderer;
    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& header = result->files.front().content;
    EXPECT_NE(header.find("excpt_h::_EXCEPTION_RECORD *ExceptionRecord"), std::string::npos) << header;
    EXPECT_EQ(header.find("uint8_t ExceptionRecord[8]"), std::string::npos) << header;
    EXPECT_EQ(header.find("PEXCEPTION_RECORD ExceptionRecord"), std::string::npos) << header;
}

/// Keeps dependency includes at file scope when namespace-grouped declaration prefixes are composed into blocks.
TEST(SourceMaterializationService, EmitsIncludesOutsideRecoveredNamespaces) {
    core::DataTypeDescriptor uint4;
    uint4.id = "type.namespace-include.uint4";
    uint4.name = "uint4";
    uint4.kind = core::DataTypeKind::unsigned_integer;
    uint4.size = 4U;
    uint4.alignment = 4U;
    uint4.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor metadata_array;
    metadata_array.id = "type.namespace-include.metadata-array";
    metadata_array.name = "ArrayMetadata";
    metadata_array.namespace_name = "engine";
    metadata_array.kind = core::DataTypeKind::array;
    metadata_array.element_type = uint4.id;
    metadata_array.element_count = 4U;
    metadata_array.size = 16U;
    metadata_array.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor metadata_pointer;
    metadata_pointer.id = "type.namespace-include.metadata-pointer";
    metadata_pointer.name = "PointerMetadata";
    metadata_pointer.namespace_name = "engine";
    metadata_pointer.kind = core::DataTypeKind::pointer;
    metadata_pointer.element_type = uint4.id;
    metadata_pointer.size = 8U;
    metadata_pointer.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor entity;
    entity.id = "type.namespace-include.entity";
    entity.name = "Entity";
    entity.namespace_name = "engine";
    entity.kind = core::DataTypeKind::structure;
    entity.size = 4U;
    entity.alignment = 4U;
    entity.fields = {core::DataTypeField{.id = "field.namespace-include.value",
                                         .name = "value",
                                         .type_id = uint4.id,
                                         .offset = 0U,
                                         .length = 4U,
                                         .ordinal = 0U}};

    const std::array engine_type_ids{metadata_array.id, metadata_pointer.id, entity.id};
    const std::array primitive_type_ids{uint4.id};
    core::SourceMaterializationInput input;
    input.project_id = "project.namespace-include";
    input.project_revision = 5U;
    input.file_generation = 1U;
    input.file = type_source_file("types.engine", "types/engine.h", engine_type_ids);
    input.file.group_by_namespace = true;
    input.types = {metadata_array, metadata_pointer, entity, uint4};
    input.generated_source_files = {
        type_source_file("types.primitives", "types/primitives.h", primitive_type_ids), input.file};

    const service::SourceMaterializationService renderer;
    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& header = result->files.front().content;
    const auto include = header.find("#include \"types/primitives.h\"");
    const auto standard_include = header.find("#include <cstdint>");
    const auto recovered_namespace = header.find("namespace engine {\n// <recode-type id=\"" + entity.id + "\">");
    ASSERT_NE(include, std::string::npos) << header;
    ASSERT_NE(standard_include, std::string::npos) << header;
    ASSERT_NE(recovered_namespace, std::string::npos) << header;
    EXPECT_LT(standard_include, recovered_namespace) << header;
    EXPECT_LT(include, recovered_namespace) << header;
    EXPECT_EQ(header.find("// <recode-type id=\"" + metadata_array.id + "\">"), std::string::npos) << header;
    EXPECT_EQ(header.find("// <recode-type id=\"" + metadata_pointer.id + "\">"), std::string::npos) << header;
    EXPECT_EQ(header.find("array type wrapper"), std::string::npos) << header;
    EXPECT_TRUE(std::ranges::none_of(result->files.front().source_map, [&](const auto& entry) {
        return entry.entity_id == metadata_array.id || entry.entity_id == metadata_pointer.id;
    }));
}

/// A bounded render input preserves the namespace spelling after creation-time normalization renamed its type owner.
TEST(SourceMaterializationService, PreservesNamespaceSpellingFromNormalizedTypeOwner) {
    const service::SourceMaterializationService renderer;
    core::DataTypeDescriptor owner;
    owner.id = "type.game.container-owner";
    owner.name = "Container_";
    owner.namespace_name = "game";
    owner.kind = core::DataTypeKind::structure;
    owner.size = 1U;
    owner.alignment = 1U;

    core::DataTypeDescriptor nested;
    nested.id = "type.game.container.nested";
    nested.name = "Nested";
    nested.namespace_name = "game::Container";
    nested.kind = core::DataTypeKind::structure;
    nested.size = 1U;
    nested.alignment = 1U;

    core::SourceMaterializationInput input;
    input.project_id = "project.namespace-collision";
    input.project_revision = 5U;
    input.file_generation = 2U;
    input.file.id = "types.game.container";
    input.file.relative_path = "types/game/container.h";
    input.file.kind = core::GeneratedSourceFileKind::header;
    input.file.members = {core::GeneratedSourceFileMember{
        core::GeneratedSourceEntityKind::data_type, nested.id, core::GeneratedSourceEntityRole::declaration}};
    input.types = {owner, nested};

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output.has_value());
    ASSERT_EQ(output->files.size(), 1U);
    EXPECT_NE(output->files.front().content.find("namespace Container"), std::string::npos)
        << output->files.front().content;
    EXPECT_EQ(output->files.front().content.find("namespace Container_1"), std::string::npos)
        << output->files.front().content;
}

TEST(SourceMaterializationService, UsesTargetPointerSizeForImportedPointerAndArrayFields) {
    const service::SourceMaterializationService renderer;
    auto input = make_type_materialization_input();
    input.target_pointer_size = 8U;

    core::DataTypeDescriptor byte;
    byte.id = "type.int1";
    byte.name = "int1";
    byte.kind = core::DataTypeKind::signed_integer;
    byte.size = 1U;
    byte.alignment = 1U;

    core::DataTypeDescriptor pointer;
    pointer.id = "type.int1.pointer";
    pointer.name = "Int1Pointer";
    pointer.kind = core::DataTypeKind::pointer;
    pointer.element_type = byte.id;

    core::DataTypeDescriptor pointer_array;
    pointer_array.id = "type.int1.pointer.array7";
    pointer_array.name = "Int1PointerArray7";
    pointer_array.kind = core::DataTypeKind::array;
    pointer_array.element_type = pointer.id;
    pointer_array.element_count = 7U;

    auto player = std::ranges::find(input.types, "type.player", &core::DataTypeDescriptor::id);
    ASSERT_NE(player, input.types.end());
    player->size = 72U;
    player->alignment = 8U;
    player->fields.push_back(core::DataTypeField{.id = "field.player.name",
                                                  .name = "name",
                                                  .type_id = pointer.id,
                                                  .offset = 8U,
                                                  .length = 8U,
                                                  .ordinal = 1U});
    player->fields.push_back(core::DataTypeField{.id = "field.player.wday_abbr",
                                                  .name = "wday_abbr",
                                                  .type_id = pointer_array.id,
                                                  .offset = 16U,
                                                  .length = 56U,
                                                  .ordinal = 2U});
    input.types.push_back(byte);
    input.types.push_back(pointer);
    input.types.push_back(pointer_array);
    input.generated_source_files.front().members.push_back(
        {core::GeneratedSourceEntityKind::data_type, byte.id, core::GeneratedSourceEntityRole::declaration});

    const auto output = renderer.materialize(input, {});
    ASSERT_TRUE(output.has_value());
    ASSERT_EQ(output->files.size(), 1U);
    const auto& header = output->files.front().content;
    EXPECT_EQ(header.find("union {"), std::string::npos) << header;
    EXPECT_NE(header.find("int1 *name; // offset 8"), std::string::npos) << header;
    EXPECT_NE(header.find("int1 *wday_abbr[7]; // offset 16"), std::string::npos) << header;
    EXPECT_NE(header.find("sizeof(Player) == 72"), std::string::npos) << header;
}

TEST(SourceMaterializationService, UsesTargetWcharSizeForImportedWcharArrayFields) {
    const service::SourceMaterializationService renderer;
    auto input = make_type_materialization_input();
    input.target_wchar_size = 2U;

    core::DataTypeDescriptor wchar_type;
    wchar_type.id = "ghidra.type.wchar";
    wchar_type.name = "wchar_t_";
    wchar_type.source_name = "wchar_t";
    wchar_type.kind = core::DataTypeKind::unknown;
    wchar_type.size = 1U;
    wchar_type.alignment = 1U;
    wchar_type.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor wchar_array;
    wchar_array.id = "ghidra.type.wchar.array.64";
    wchar_array.name = "wchar_t_array_64";
    wchar_array.kind = core::DataTypeKind::array;
    wchar_array.element_type = wchar_type.id;
    wchar_array.element_count = 64U;
    wchar_array.source_archive = "ghidra.gzf";

    auto player = std::ranges::find(input.types, "type.player", &core::DataTypeDescriptor::id);
    ASSERT_NE(player, input.types.end());
    player->size = 128U;
    player->alignment = 2U;
    player->fields = {core::DataTypeField{.id = "field.player.wide-name",
                                         .name = "wide_name",
                                         .type_id = wchar_array.id,
                                         .offset = 0U,
                                         .length = 128U,
                                         .ordinal = 0U}};
    input.types.push_back(wchar_type);
    input.types.push_back(wchar_array);
    input.generated_source_files.front().members.push_back(
        {core::GeneratedSourceEntityKind::data_type, wchar_type.id, core::GeneratedSourceEntityRole::declaration});

    const auto output = renderer.materialize(input, {});
    ASSERT_TRUE(output.has_value());
    ASSERT_EQ(output->files.size(), 1U);
    const auto& header = output->files.front().content;
    EXPECT_EQ(header.find("union {"), std::string::npos) << header;
    EXPECT_NE(header.find("wchar_t wide_name[64]; // offset 0"), std::string::npos) << header;
    EXPECT_NE(header.find("sizeof(Player) == 128"), std::string::npos) << header;
}

TEST(SourceMaterializationService, ExposesTypedDeclarationAndCompositionMapsThroughTheContract) {
    const service::SourceMaterializationService renderer;
    const auto input = make_type_materialization_input();
    const auto rendered = renderer.materialize(input, {});
    ASSERT_TRUE(rendered.has_value());
    ASSERT_EQ(rendered->files.size(), 1U);

    const auto type_map = renderer.map_type_declarations(core::SourceMaterializationTypeDeclarationMapRequest{
        .source = rendered->files.front().content,
        .types = input.types,
        .context = core::SourceMaterializationSourceMapContext{
            .file_id = input.file.id,
            .relative_path = input.file.relative_path,
            .file_generation = input.file_generation,
        },
    });
    ASSERT_TRUE(type_map.has_value());
    const auto player = std::ranges::find_if(*type_map, [](const auto& entry) {
        return entry.entity_id == "type.player" && entry.role == core::SourceMaterializationRangeRole::declaration;
    });
    ASSERT_NE(player, type_map->end());
    EXPECT_EQ(player->file_id, input.file.id);
    EXPECT_EQ(player->relative_path, input.file.relative_path);
    EXPECT_EQ(player->file_generation, input.file_generation);

    const auto function = make_function();
    const std::optional<core::FunctionSignature> signature;
    constexpr std::string_view function_source = "void game::update() {\n}\n";
    const auto function_map = renderer.map_function_declaration(
        core::SourceMaterializationFunctionDeclarationMapRequest{
            .source = function_source,
            .function = std::addressof(function),
            .signature = std::addressof(signature),
            .context = core::SourceMaterializationSourceMapContext{
                .file_id = "function.main.source",
                .relative_path = "functions/main.cpp",
                .file_generation = 9U,
            },
        });
    ASSERT_TRUE(function_map.has_value());
    const auto function_name = std::ranges::find_if(*function_map, [&](const auto& entry) {
        return entry.entity_id == function.key.entity.value() && entry.edit_target == "prototype" &&
               entry.role == core::SourceMaterializationRangeRole::declaration;
    });
    ASSERT_NE(function_name, function_map->end());
    EXPECT_EQ(function_name->file_id, "function.main.source");
    EXPECT_EQ(function_name->file_generation, 9U);

    constexpr std::string_view grouped_header =
        "#include \"types/player.h\"\n"
        "#pragma once\n"
        "namespace game {\n"
        "// <recode-function id=\"function.main\">\n"
        "int update() { return 1; }\n"
        "} // namespace game\n";
    const auto composed_lines = renderer.map_composed_member_source_lines(
        core::SourceMaterializationComposedMemberLineMapRequest{
            .source = grouped_header,
            .header = true,
            .strip_namespace = true,
            .name_space = "game",
        });
    ASSERT_TRUE(composed_lines.has_value());
    EXPECT_EQ(*composed_lines, (std::vector<std::uint32_t>{0U, 0U, 0U, 0U, 1U, 2U}));

    const auto over_budget = renderer.map_composed_member_source_lines(
        core::SourceMaterializationComposedMemberLineMapRequest{
            .source = grouped_header,
            .maximum_source_bytes = grouped_header.size() - 1U,
        });
    EXPECT_FALSE(over_budget.has_value());
    EXPECT_EQ(over_budget.error().code, core::DiagnosticCode::invalid_argument);
}

TEST(SourceMaterializationService, ExposesSourceNameAndMarkupTextPoliciesThroughTheContract) {
    const service::SourceMaterializationService renderer;
    const auto function = make_function();
    core::DataTypeDescriptor integer;
    integer.id = "type.i32";
    integer.name = "int32";
    integer.kind = core::DataTypeKind::signed_integer;
    const auto find_type = [&integer](std::string_view id) -> const core::DataTypeDescriptor* {
        return id == integer.id ? std::addressof(integer) : nullptr;
    };

    EXPECT_EQ(renderer.source_identifier("$counter"), renderer.source_identifier("counter"));
    EXPECT_EQ(renderer.source_function_identifier("game::update"), "update");
    EXPECT_EQ(renderer.source_global_qualified_name("counter", "game", "global.counter"),
              "game::counter");
    EXPECT_EQ(renderer.source_function_declaration_name("update", "game", false), "update");
    EXPECT_EQ(renderer.render_source_type_declaration("type.i32", "value", find_type), "::int32 value");
    EXPECT_EQ(renderer.replace_source_identifier("counter; // counter", "counter", "count"),
              "count; // counter");
    EXPECT_EQ(renderer.qualified_function_name(function), "game::update");
    EXPECT_TRUE(renderer.function_name_matches("game::update", function, "FUN_1000"));
    EXPECT_TRUE(std::ranges::contains(renderer.function_call_spellings(function, "FUN_1000"), "game::update"));

    std::string source = "void call() { update(); }\n";
    renderer.qualify_namespaced_calls(source, source.find('{') + 1U, function);
    EXPECT_EQ(source, "void call() { game::update(); }\n");

    std::string scoped = "void f() { engine::Asset::`vftable'; }\n";
    EXPECT_TRUE(renderer.sanitize_scoped_msvc_global_names(scoped));
    EXPECT_EQ(scoped.find("::`"), std::string::npos);

    std::string collision_scoped = "void f() { engine::Asset::`vftable'; }\n";
    const auto render_namespace = [](std::string_view name_space) {
        return name_space == "engine::Asset" ? std::string{"engine::Asset_"} : std::string{name_space};
    };
    EXPECT_TRUE(renderer.sanitize_scoped_msvc_global_names(collision_scoped, render_namespace));
    EXPECT_EQ(collision_scoped.find("::`"), std::string::npos);
    EXPECT_NE(collision_scoped.find("engine::Asset_::vftable"), std::string::npos);
    EXPECT_EQ(collision_scoped.find("engine::Asset::vftable"), std::string::npos);
}

TEST(SourceMaterializationService, PlansNamespaceRenameWithinTheExistingParent) {
    const service::SourceMaterializationService renderer;

    const auto nested = renderer.plan_namespace_rename("engine::assets", "rendering");
    ASSERT_TRUE(nested.has_value());
    EXPECT_EQ(nested->current_path, "engine::assets");
    EXPECT_EQ(nested->updated_path, "engine::rendering");
    EXPECT_FALSE(nested->unchanged);

    const auto top_level = renderer.plan_namespace_rename("engine", "rendering");
    ASSERT_TRUE(top_level.has_value());
    EXPECT_EQ(top_level->updated_path, "rendering");

    const auto unchanged = renderer.plan_namespace_rename("engine::assets", "assets");
    ASSERT_TRUE(unchanged.has_value());
    EXPECT_TRUE(unchanged->unchanged);
    EXPECT_EQ(unchanged->updated_path, "engine::assets");
}

TEST(SourceMaterializationService, RejectsInvalidNamespaceRenameIdentifiers) {
    const service::SourceMaterializationService renderer;

    for (const auto invalid_name : {std::string_view{}, std::string_view{"class"}, std::string_view{"bad-name"}}) {
        const auto plan = renderer.plan_namespace_rename("engine::assets", invalid_name);
        ASSERT_FALSE(plan.has_value());
        EXPECT_EQ(plan.error().code, core::DiagnosticCode::invalid_argument);
    }
    const auto missing_path = renderer.plan_namespace_rename({}, "rendering");
    ASSERT_FALSE(missing_path.has_value());
    EXPECT_EQ(missing_path.error().code, core::DiagnosticCode::invalid_argument);
}

TEST(SourceMaterializationService, PlansNamespaceRenameRefreshFromPinnedSubtreeContext) {
    const service::SourceMaterializationService renderer;
    SourceMapCursorRuntimeAccess runtime;
    runtime.namespace_refresh_context = {
        true,
        "engine::assets",
        {core::NamespaceId{"namespace.assets"}, core::NamespaceId{"namespace.assets.textures"}},
        731U,
        core::SourceDependencyCoverage::partial,
    };
    const core::SourceMaterializationNamespaceRenameRequest request{
        .namespace_id = core::NamespaceId{"namespace.assets"},
        .current_path = "engine::assets",
        .requested_name = "rendering",
        .selected_header = core::SourceFileIdentity{"generated-source:assets.hpp"},
    };

    const auto result = renderer.plan_namespace_rename_refresh(runtime, request);

    ASSERT_TRUE(result);
    EXPECT_EQ(runtime.namespace_refresh_context_reads, 1U);
    EXPECT_EQ(runtime.namespace_refresh_request_id, request.namespace_id);
    EXPECT_EQ(runtime.namespace_refresh_request_path, request.current_path);
    EXPECT_EQ(runtime.namespace_refresh_limit, 4096U);
    EXPECT_EQ(result->rename.updated_path, "engine::rendering");
    EXPECT_EQ(result->project_revision, 731U);
    EXPECT_EQ(result->refresh.coverage, core::SourceDependencyCoverage::partial);
    ASSERT_EQ(result->refresh.dependency_seeds.size(), 2U);
    EXPECT_EQ(result->refresh.dependency_seeds[0].entity_id, "namespace.assets");
    EXPECT_EQ(result->refresh.dependency_seeds[1].entity_id, "namespace.assets.textures");
    ASSERT_EQ(result->refresh.physical_file_seeds.size(), 1U);
    EXPECT_EQ(result->refresh.physical_file_seeds[0].id, "generated-source:assets.hpp");
}

TEST(SourceMaterializationService, RejectsNamespaceRefreshWithoutTheRenamedIdentityInSubtree) {
    const service::SourceMaterializationService renderer;
    SourceMapCursorRuntimeAccess runtime;
    runtime.namespace_refresh_context = {true, "engine::assets", {core::NamespaceId{"namespace.other"}}, 731U,
                                         core::SourceDependencyCoverage::complete};
    const core::SourceMaterializationNamespaceRenameRequest request{
        .namespace_id = core::NamespaceId{"namespace.assets"},
        .current_path = "engine::assets",
        .requested_name = "rendering",
    };

    const auto result = renderer.plan_namespace_rename_refresh(runtime, request);

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::event_corrupt);
}

TEST(SourceMaterializationService, SkipsRuntimeRefreshReadForUnchangedNamespaceRename) {
    const service::SourceMaterializationService renderer;
    SourceMapCursorRuntimeAccess runtime;
    const core::SourceMaterializationNamespaceRenameRequest request{
        .namespace_id = core::NamespaceId{"namespace.assets"},
        .current_path = "engine::assets",
        .requested_name = "assets",
    };

    const auto result = renderer.plan_namespace_rename_refresh(runtime, request);

    ASSERT_TRUE(result);
    EXPECT_TRUE(result->rename.unchanged);
    EXPECT_EQ(runtime.namespace_refresh_context_reads, 0U);
}

TEST(SourceMaterializationService, SkipsSourceMapWorkWhenTheCallerOnlyPublishesHeaderBytes) {
    const service::SourceMaterializationService renderer;
    auto input = make_type_materialization_input();
    input.include_source_map = false;

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output.has_value());
    ASSERT_EQ(output->files.size(), 1U);
    EXPECT_FALSE(output->files.front().content.empty());
    EXPECT_TRUE(output->files.front().source_map.empty());
}

TEST(SourceMaterializationService, MaterializesFunctionPrototypeAndBodyFromTheSameDecompilationInput) {
    const service::SourceMaterializationService renderer;
    const auto header_input = make_function_input(core::GeneratedSourceFileKind::header);
    const auto implementation_input = make_function_input(core::GeneratedSourceFileKind::implementation);

    const auto header = renderer.materialize(header_input, {});
    const auto implementation = renderer.materialize(implementation_input, {});

    ASSERT_TRUE(header.has_value());
    ASSERT_TRUE(implementation.has_value());
    ASSERT_EQ(header->files.size(), 1U);
    ASSERT_EQ(implementation->files.size(), 1U);
    EXPECT_NE(header->files.front().content.find("namespace game"), std::string::npos);
    EXPECT_NE(header->files.front().content.find("update("), std::string::npos);
    EXPECT_NE(implementation->files.front().content.find("#include \"functions/main.h\""), std::string::npos);
    EXPECT_NE(implementation->files.front().content.find("void update("), std::string::npos);
    EXPECT_NE(implementation->files.front().content.find("return;"), std::string::npos);
    EXPECT_EQ(implementation->readiness, core::SourceMaterializationReadiness::partial);
    EXPECT_FALSE(implementation->diagnostics.empty());
    ASSERT_EQ(header->files.front().source_map.size(), 1U);
    EXPECT_EQ(header->files.front().source_map.front().entity_id, "function.main");
    EXPECT_EQ(header->files.front().source_map.front().edit_target, "prototype");
    ASSERT_EQ(implementation->files.front().source_map.size(), 2U);
    EXPECT_EQ(implementation->files.front().source_map.front().entity_id, "function.main");
    EXPECT_EQ(implementation->files.front().source_map.back().entity_id, "function.main");
    EXPECT_EQ(implementation->files.front().source_map.back().role,
              core::SourceMaterializationRangeRole::definition);
}

/// Resolves indexed members of global arrays so integral OS-handle storage is adapted only at pointer uses.
TEST(SourceMaterializationService, ResolvesIntegralMembersThroughGlobalArrayPointerElements) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);

    core::DataTypeDescriptor handle_storage{
        .id = "type.lowio_handle_data",
        .name = "lowio_handle_data",
        .namespace_name = "crt",
        .kind = core::DataTypeKind::structure,
        .size = 48U,
        .alignment = 8U,
        .fields = {core::DataTypeField{.id = "field.lowio.osfhnd",
                                       .name = "osfhnd",
                                       .type_id = "type.int8",
                                       .offset = 40U,
                                       .length = 8U}}};
    core::DataTypeDescriptor handle_pointer{
        .id = "type.lowio_handle_data.pointer",
        .name = "lowio_handle_data_pointer",
        .kind = core::DataTypeKind::pointer,
        .size = 8U,
        .element_type = handle_storage.id};
    core::DataTypeDescriptor handle_pointer_table{
        .id = "type.lowio_handle_data.pointer_table",
        .name = "lowio_handle_data_pointer_table",
        .kind = core::DataTypeKind::array,
        .size = 1024U,
        .alignment = 8U,
        .element_type = handle_pointer.id,
        .element_count = 128U};
    core::DataTypeDescriptor int8_type{
        .id = "type.int8",
        .name = "int8",
        .kind = core::DataTypeKind::signed_integer,
        .size = 8U,
        .alignment = 8U};
    input.types = {handle_storage, handle_pointer, handle_pointer_table, int8_type};
    const std::array lowio_type_ids{handle_storage.id, handle_pointer.id, handle_pointer_table.id, int8_type.id};
    input.generated_source_files = {
        type_source_file("types.lowio", "types/crt/lowio_handle_data.h", lowio_type_ids)};
    input.globals = {core::GeneratedGlobalSymbol{.id = "global.__pioinfo",
                                                 .name = "__pioinfo",
                                                 .type_id = handle_pointer_table.id,
                                                 .space = "ram",
                                                 .address = 0x140010000U,
                                                 .size = handle_pointer_table.size}};
    core::SourceMaterializationImportedFunctionCall use_handle{
        "UseHandle", "KERNEL32_DLL::UseHandle", "KERNEL32.DLL", "libs/kernel32.h"};
    use_handle.parameter_type_spellings = {"winnt_h::HANDLE"};
    use_handle.pointer_parameters = {true};
    use_handle.typed_object_pointer_parameters = {false};
    use_handle.pointer_pointee_type_spellings = {"void_t"};
    use_handle.void_pointer_parameters = {true};
    input.function_artifacts = {core::SourceMaterializationFunctionArtifact{
        .function_id = input.functions.front().key.entity.value(),
        .source = "void __cdecl update(void) {\n"
                  "  void_t* hFile;\n"
                  "  hFile = __pioinfo[(int8)param_1 >> 6][param_1 & 0x3fU].osfhnd;\n"
                  "  KERNEL32_DLL::UseHandle(__pioinfo[iVar7][param_1 & 0x3fU].osfhnd);\n"
                  "  return;\n"
                  "}",
        .imported_function_calls = {std::move(use_handle)}}};

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    const auto& source = output->files.front().content;
    EXPECT_NE(source.find(
                  "hFile = reinterpret_cast<decltype(hFile)>(__pioinfo[(int8)param_1 >> 6][param_1 & 0x3fU].osfhnd);"),
              std::string::npos)
        << source;
    EXPECT_NE(source.find(
                  "UseHandle(reinterpret_cast<winnt_h::HANDLE>(__pioinfo[iVar7][param_1 & 0x3fU].osfhnd))"),
              std::string::npos)
        << source;
}

/// Resolves integral members through pointer-member syntax even when a sibling import argument is already adapted.
TEST(SourceMaterializationService, ResolvesIntegralMembersThroughPointerMemberAccess) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);

    core::DataTypeDescriptor integer{
        .id = "type.control_pc",
        .name = "uint8",
        .kind = core::DataTypeKind::unsigned_integer,
        .size = 8U,
        .alignment = 8U};
    core::DataTypeDescriptor context{
        .id = "type.dispatcher_context",
        .name = "_x_DISPATCHER_CONTEXT",
        .kind = core::DataTypeKind::structure,
        .size = 144U,
        .alignment = 8U,
        .fields = {core::DataTypeField{.id = "field.dispatcher_context.control_pc",
                                       .name = "ControlPc",
                                       .type_id = integer.id,
                                       .offset = 0U,
                                       .length = 8U}}};
    core::DataTypeDescriptor context_pointer{
        .id = "type.dispatcher_context.pointer",
        .name = "_x_DISPATCHER_CONTEXT_pointer",
        .kind = core::DataTypeKind::pointer,
        .size = 8U,
        .element_type = context.id};
    core::DataTypeDescriptor void_type{
        .id = "type.void",
        .name = "void_t",
        .kind = core::DataTypeKind::void_type};
    input.types = {integer, context, context_pointer, void_type};

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{void_type.id};
    signature.parameters = {core::FunctionParameter{.name = "param_10",
                                                     .type = core::DataTypeId{context_pointer.id},
                                                     .ordinal = 0U}};
    input.functions.front().signature = signature;

    core::SourceMaterializationImportedFunctionCall use_address{
        "UseAddress", "KERNEL32_DLL::UseAddress", "KERNEL32.DLL", "libs/kernel32.h"};
    use_address.parameter_type_spellings = {"winnt_h::PVOID", "winnt_h::PVOID"};
    use_address.pointer_parameters = {true, true};
    use_address.typed_object_pointer_parameters = {false, false};
    use_address.pointer_pointee_type_spellings = {"void_t", "void_t"};
    use_address.void_pointer_parameters = {true, true};
    input.function_artifacts = {core::SourceMaterializationFunctionArtifact{
        .function_id = input.functions.front().key.entity.value(),
        .source = "void __cdecl update(_x_DISPATCHER_CONTEXT* param_10) {\n"
                   "  KERNEL32_DLL::UseAddress(reinterpret_cast<winnt_h::PVOID>(0x1234U), param_10->ControlPc);\n"
                  "  return;\n"
                  "}",
        .signature = signature,
        .imported_function_calls = {std::move(use_address)}}};

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    EXPECT_NE(output->files.front().content.find(
                  "UseAddress(reinterpret_cast<winnt_h::PVOID>(0x1234U), "
                  "reinterpret_cast<winnt_h::PVOID>(param_10->ControlPc))"),
              std::string::npos)
        << output->files.front().content;
}

TEST(SourceMaterializationService, FunctionDeclarationFollowsItsMarkerWithoutLeadingBlankLines) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::header);
    input.decompilations.front().c_source = "\n\nvoid update(void)\n{\n    return;\n}\n";
    input.function_artifacts.front().source = input.decompilations.front().c_source;

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output.has_value()) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    const auto& content = output->files.front().content;
    constexpr std::string_view marker{"// <recode-function id=\"function.main\">"};
    const auto marker_position = content.find(marker);
    ASSERT_NE(marker_position, std::string::npos) << content;
    constexpr std::string_view declaration{"void update(void);"};
    const auto declaration_position = content.find(declaration, marker_position + marker.size());
    ASSERT_NE(declaration_position, std::string::npos) << content;
    EXPECT_EQ(content.substr(marker_position + marker.size(), declaration_position - marker_position - marker.size()),
              "\n")
        << content;
}

TEST(SourceMaterializationService, RegeneratesFunctionHeaderFromDurableArtifactWithoutDecompilationInput) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::header);
    input.decompilations.clear();
    input.function_artifacts = {core::SourceMaterializationFunctionArtifact{
        .function_id = "function.main",
        .source = "result_type __cdecl update(input_type* param_1)\n{\n    return rethidden;\n}\n",
        .has_hidden_return_parameter = true,
    }};
    core::DataTypeDescriptor return_type;
    return_type.id = "type.result";
    return_type.name = "result_type";
    return_type.kind = core::DataTypeKind::structure;
    return_type.size = 16U;
    return_type.alignment = 8U;
    core::DataTypeDescriptor input_type;
    input_type.id = "type.input";
    input_type.name = "input_type";
    input_type.kind = core::DataTypeKind::structure;
    input_type.size = 8U;
    input_type.alignment = 8U;
    input.types = {return_type, input_type};

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output.has_value()) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    EXPECT_EQ(output->readiness, core::SourceMaterializationReadiness::current);
    EXPECT_NE(output->files.front().content.find(
                  "result_type* __cdecl update(result_type* __return_storage_ptr__, input_type* param_1);"),
              std::string::npos)
        << output->files.front().content;
    ASSERT_EQ(output->files.front().source_map.size(), 1U);
    EXPECT_EQ(output->files.front().source_map.front().entity_id, "function.main");
}

TEST(SourceMaterializationService, EmitsDllImportDeclarationWithoutSourceArtifact) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::header);
    input.file.id = "generated-source:libs/kernel32.h";
    input.file.relative_path = "libs/kernel32.h";
    auto function = input.functions.front();
    function.name = "EnterCriticalSection";
    function.namespace_name = "KERNEL32_DLL";
    function.external = true;
    core::DataTypeDescriptor void_type;
    void_type.id = "type.imported_void";
    void_type.kind = core::DataTypeKind::void_type;
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{void_type.id};
    function.signature = signature;
    input.types.push_back(void_type);
    input.functions = {function};
    input.file.members = {{core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                           core::GeneratedSourceEntityRole::declaration}};
    input.decompilations.clear();
    input.function_artifacts.clear();

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output.has_value()) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    EXPECT_NE(output->files.front().content.find(
                  "__declspec(dllimport) void EnterCriticalSection(...);"),
              std::string::npos)
        << output->files.front().content;
    EXPECT_EQ(output->files.front().content.find("inline "), std::string::npos)
        << output->files.front().content;
    EXPECT_NE(output->files.front().content.find("extern \"C\" {"), std::string::npos)
        << output->files.front().content;
    EXPECT_EQ(output->files.front().content.find("extern \"C\" {"),
              output->files.front().content.rfind("extern \"C\" {"))
        << output->files.front().content;
}

TEST(SourceMaterializationService, ValueInitializesOmittedArgumentsForImportedApiStubs) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::header);
    auto& function = input.functions.front();
    function.name = "FlsGetValue";
    function.namespace_name = "KERNEL32_DLL";
    function.external = true;

    core::DataTypeDescriptor integer;
    integer.id = "type.i32";
    integer.name = "int32";
    integer.kind = core::DataTypeKind::signed_integer;
    integer.size = 4U;
    integer.alignment = 4U;
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{integer.id};
    signature.parameters = {core::FunctionParameter{
        .name = "dwFlsIndex", .type = core::DataTypeId{integer.id}, .ordinal = 0U}};
    function.signature = signature;
    input.types.push_back(integer);
    input.decompilations.front().c_source = "int4 FlsGetValue(int4 dwFlsIndex) { return dwFlsIndex; }\n";
    input.decompilations.front().recovered_signature = signature;
    input.function_artifacts.front().source = input.decompilations.front().c_source;
    input.function_artifacts.front().signature = signature;

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output.has_value()) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    EXPECT_NE(output->files.front().content.find("dwFlsIndex = {}"), std::string::npos)
        << output->files.front().content;
    EXPECT_NE(output->files.front().content.find(
                  "__declspec(dllimport) ::int32 FlsGetValue(::int32 dwFlsIndex = {});"),
              std::string::npos) << output->files.front().content;
    EXPECT_EQ(output->files.front().content.find("imported_api"), std::string::npos)
        << output->files.front().content;
}

TEST(SourceMaterializationService, OmitsCallDispatchHelpersFromBuiltins) {
    const service::SourceMaterializationService renderer;
    auto input = make_type_materialization_input();
    input.file.id = "types.primitives";
    input.file.relative_path = "types/builtins.h";
    input.file.members = {{core::GeneratedSourceEntityKind::data_type, "type.i32",
                           core::GeneratedSourceEntityRole::declaration}};

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output.has_value()) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    EXPECT_EQ(output->files.front().content.find("function_pointer_traits"), std::string::npos);
    EXPECT_EQ(output->files.front().content.find("invoke_return_storage"), std::string::npos);
    EXPECT_EQ(output->files.front().content.find("namespace recode_call"), std::string::npos);
    EXPECT_NE(output->files.front().content.find("inline auto address_store_value(Value value)"), std::string::npos);
    EXPECT_NE(output->files.front().content.find("sizeof(Target) == sizeof(Value)"), std::string::npos);
    EXPECT_EQ(output->files.front().content.find("invoke_unknown"), std::string::npos)
        << output->files.front().content;
}

TEST(SourceMaterializationService, AdaptsRecoveredCStringReturnToTheCanonicalWritableBytePointer) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    input.include_paired_header = false;

    core::DataTypeDescriptor byte_pointer;
    byte_pointer.id = "type.int1.pointer";
    byte_pointer.name = "int1*";
    byte_pointer.kind = core::DataTypeKind::pointer;
    byte_pointer.size = 8U;
    byte_pointer.element_type = "type.int1";

    auto function = make_function();
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{byte_pointer.id};
    function.signature = signature;
    input.functions = {function};
    // Type materialization can omit canonical builtin descriptors from a bounded dependency closure. The pointer
    // retains its stable builtin target ID, which is sufficient to preserve the emitted int1* return spelling.
    input.types = {byte_pointer};
    input.decompilations.front().c_source = "int1* update(void)\n{\n    return \"Ped\";\n}\n";
    input.decompilations.front().recovered_signature = signature;

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output.has_value()) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    EXPECT_NE(output->files.front().content.find(
                  "return reinterpret_cast<int1*>(const_cast<char*>(\"Ped\"));"),
              std::string::npos)
        << output->files.front().content;

    // GZF builtin descriptors may be projected as unknown even though their stable target IDs are canonical.
    core::DataTypeDescriptor imported_builtin;
    imported_builtin.id = "type.int1";
    imported_builtin.name = "int1";
    imported_builtin.kind = core::DataTypeKind::unknown;
    imported_builtin.size = 1U;
    input.types.push_back(imported_builtin);
    const auto output_with_builtin = renderer.materialize(input, {});
    ASSERT_TRUE(output_with_builtin.has_value()) << output_with_builtin.error().message;
    ASSERT_EQ(output_with_builtin->files.size(), 1U);
    EXPECT_NE(output_with_builtin->files.front().content.find(
                  "return reinterpret_cast<int1*>(const_cast<char*>(\"Ped\"));"),
              std::string::npos)
        << output_with_builtin->files.front().content;
}

TEST(SourceMaterializationService, RewritesSingleUnderscoreNativeTypeToItsSafeImportedSpelling) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    input.include_paired_header = false;

    core::DataTypeDescriptor mbstate;
    mbstate.id = "ghidra.type.mbstatet";
    mbstate.name = "_Mbstatet_";
    mbstate.source_name = "_Mbstatet_";
    mbstate.kind = core::DataTypeKind::structure;
    mbstate.size = 8U;
    mbstate.alignment = 4U;
    input.types.push_back(mbstate);
    input.function_artifacts = {{"function.main", "int4 __cdecl update(void)\n{\n    _Mbstatet* state;\n    return 0;\n}\n", std::nullopt}};

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    EXPECT_NE(output->files.front().content.find("::_Mbstatet__* state"), std::string::npos)
        << output->files.front().content;
    EXPECT_NE(output->files.front().content.find("_Mbstatet__* state"), std::string::npos)
        << output->files.front().content;
    EXPECT_EQ(output->files.front().content.find("_Mbstatet* state"), std::string::npos)
        << output->files.front().content;
}

TEST(SourceMaterializationService, ConstructsRecoveredWideIntegerUnionArgumentFromLayout) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    input.include_paired_header = false;
    input.decompilations.clear();

    core::DataTypeDescriptor int8;
    int8.id = "type.union-cast.int8";
    int8.name = "int8";
    int8.kind = core::DataTypeKind::signed_integer;
    int8.size = 8U;
    int8.alignment = 8U;

    core::DataTypeDescriptor long64;
    long64.id = "ghidra.type.union-cast.long64";
    long64.name = "long64";
    long64.kind = core::DataTypeKind::typedef_type;
    long64.element_type = int8.id;
    long64.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor long_long;
    long_long.id = "type.union-cast.long-long";
    long_long.name = "LONGLONG";
    long_long.namespace_name = "winnt_h";
    long_long.kind = core::DataTypeKind::typedef_type;
    long_long.element_type = int8.id;
    long_long.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor signed_overlay;
    signed_overlay.id = "type.union-cast.signed-overlay";
    signed_overlay.name = "_struct_19";
    signed_overlay.namespace_name = "winnt_h";
    signed_overlay.kind = core::DataTypeKind::structure;
    signed_overlay.size = 8U;
    signed_overlay.alignment = 8U;

    core::DataTypeDescriptor unsigned_overlay;
    unsigned_overlay.id = "type.union-cast.unsigned-overlay";
    unsigned_overlay.name = "_struct_20";
    unsigned_overlay.namespace_name = "winnt_h";
    unsigned_overlay.kind = core::DataTypeKind::structure;
    unsigned_overlay.size = 8U;
    unsigned_overlay.alignment = 8U;

    core::DataTypeDescriptor integer_union;
    integer_union.id = "type.union-cast.integer-union";
    integer_union.name = "INTEGER_";
    integer_union.namespace_name = "winnt_h::LARGE";
    integer_union.kind = core::DataTypeKind::union_type;
    integer_union.size = 8U;
    integer_union.alignment = 8U;
    integer_union.fields = {
        core::DataTypeField{.id = "field.union-cast.signed-overlay", .name = "s",
                            .type_id = signed_overlay.id, .offset = 0U, .length = 8U, .ordinal = 0U},
        core::DataTypeField{.id = "field.union-cast.unsigned-overlay", .name = "u",
                            .type_id = unsigned_overlay.id, .offset = 0U, .length = 8U, .ordinal = 1U},
        core::DataTypeField{.id = "field.union-cast.quad-part", .name = "QuadPart",
                            .type_id = long_long.id, .offset = 0U, .length = 8U, .ordinal = 2U}};

    core::DataTypeDescriptor integer_alias;
    integer_alias.id = "type.union-cast.integer-alias";
    integer_alias.name = "INTEGER";
    integer_alias.namespace_name = "winnt_h::LARGE";
    integer_alias.kind = core::DataTypeKind::typedef_type;
    integer_alias.element_type = integer_union.id;
    integer_alias.source_archive = "ghidra.gzf";

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{long64.id};
    signature.parameters = {core::FunctionParameter{.name = "param_2",
                                                     .type = core::DataTypeId{long64.id},
                                                     .ordinal = 0U}};
    input.functions.front().signature = signature;
    input.types = {int8, long64, long_long, signed_overlay, unsigned_overlay, integer_union, integer_alias};
    input.source_type_names_by_id.emplace(integer_alias.id, "INTEGER_source_alias");
    input.function_artifacts = {{"function.main",
                                 "int8 __cdecl lseek_nolock___int64(int4 param_1, int8 param_2, int4 param_3)\n{\n"
                                 "    KERNEL32_DLL::SetFilePointerEx(hFile,(winnt_h::LARGE::INTEGER)param_2,\n"
                                 "                                    awStack_18,param_3);\n"
                                 "    return param_2;\n}\n",
                                 signature}};

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    EXPECT_NE(result->files.front().content.find(
                  "KERNEL32_DLL::SetFilePointerEx(hFile,winnt_h::LARGE::INTEGER{.QuadPart = param_2}"),
              std::string::npos)
        << result->files.front().content;
    EXPECT_EQ(result->files.front().content.find("(winnt_h::LARGE::INTEGER)param_2"), std::string::npos)
        << result->files.front().content;
}

TEST(SourceMaterializationService, NormalizesLambdaFunctionCallsAfterTypeNamespaceRewrites) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    input.include_paired_header = false;
    input.function_artifacts = {{
        "function.main",
        "void update(void) { ::::common_exit::__l2::_lambda_6e4b09bc_::operator__(closure); "
        "__crt_seh_guarded_call_void::\n"
        "__crt_seh_guarded_call_void::operator_lambda_hash(value); }\n",
        std::nullopt,
    }};

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    const auto& implementation = output->files.front().content;
    EXPECT_NE(implementation.find("::_lambda_6e4b09bc::operator__(closure)"), std::string::npos)
        << implementation;
    EXPECT_EQ(implementation.find("::::"), std::string::npos) << implementation;
    EXPECT_EQ(implementation.find("common_exit::__l2::_lambda_6e4b09bc::operator__"), std::string::npos)
        << implementation;
    EXPECT_NE(implementation.find("__crt_seh_guarded_call_void::\noperator_lambda_hash(value)"), std::string::npos)
        << implementation;
    EXPECT_EQ(implementation.find("__crt_seh_guarded_call_void::\n__crt_seh_guarded_call_void::"),
              std::string::npos)
        << implementation;
}

TEST(SourceMaterializationService, AdaptsCStringReturnsWhenGzfArtifactOmitsItsRecoveredSignature) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    input.include_paired_header = false;
    input.decompilations.clear();
    input.functions.front().signature.reset();
    input.function_artifacts = {
        {"function.main", "int1* __thiscall game::Player::kind(void)\n{\n    return \"Ped\";\n}\n", std::nullopt},
    };

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output.has_value()) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    EXPECT_NE(output->files.front().content.find(
                  "return reinterpret_cast<int1*>(const_cast<char*>(\"Ped\"));"),
              std::string::npos)
        << output->files.front().content;
}

TEST(SourceMaterializationService, AdaptsCStringReturnsWhenPointerAndCallingConventionAreAdjacent) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    input.include_paired_header = false;
    input.decompilations.clear();
    input.functions.front().signature.reset();
    input.function_artifacts = {
        {"function.main", "int1 *__thiscall engine::Entity::kind(engine::Entity_ *this_)\n"
                           "{\n    return \"Entity\";\n}\n", std::nullopt},
    };

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output.has_value()) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    EXPECT_NE(output->files.front().content.find(
                  "return reinterpret_cast<int1 *>(const_cast<char*>(\"Entity\"));"),
              std::string::npos)
        << output->files.front().content;

    input.function_artifacts.front().source =
        "int1 **__thiscall engine::Entity::kind(engine::Entity_ *this_)\n"
        "{\n    return \"Entity\";\n}\n";
    const auto pointer_to_pointer_output = renderer.materialize(input, {});

    ASSERT_TRUE(pointer_to_pointer_output.has_value()) << pointer_to_pointer_output.error().message;
    ASSERT_EQ(pointer_to_pointer_output->files.size(), 1U);
    EXPECT_NE(pointer_to_pointer_output->files.front().content.find("return \"Entity\";"), std::string::npos)
        << pointer_to_pointer_output->files.front().content;
    EXPECT_EQ(pointer_to_pointer_output->files.front().content.find("const_cast<char*>(\"Entity\")"),
              std::string::npos)
        << pointer_to_pointer_output->files.front().content;
}

TEST(SourceMaterializationService, PreservesNativeImplicitReceiverTypeInMaterializedPrototype) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    input.include_paired_header = false;
    input.decompilations.clear();
    auto& function = input.functions.front();
    function.name = "update_locale_slow";
    function.namespace_name = "crt::cached_ptd_host";
    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.name = "void_t";
    void_type.kind = core::DataTypeKind::void_type;
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{void_type.id};
    signature.this_call = true;
    function.signature = signature;
    input.types = {void_type};
    input.function_artifacts = {{function.key.entity.value(),
                                 "void_t __thiscall update_locale_slow(crt::cached_ptd_host_ * this_)\n"
                                 "{\n    return;\n}\n",
                                 std::nullopt}};

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    const auto& source = output->files.front().content;
    EXPECT_NE(source.find("crt::cached_ptd_host_ * this_"), std::string::npos) << source;
    EXPECT_EQ(source.find("void_t* this_"), std::string::npos) << source;
}

TEST(SourceMaterializationService, IncludesNativeImplicitReceiverTypeOwnerInFunctionHeader) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::header);
    input.decompilations.clear();
    auto& function = input.functions.front();
    function.name = "update_locale_slow";
    function.namespace_name = "crt::cached_ptd_host";
    core::DataTypeDescriptor receiver_type;
    receiver_type.id = "type.cached-ptd-host";
    receiver_type.name = "cached_ptd_host_";
    receiver_type.namespace_name = "crt";
    receiver_type.kind = core::DataTypeKind::structure;
    receiver_type.size = 64U;
    receiver_type.alignment = 8U;
    function.signature.reset();
    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.name = "void_t";
    void_type.kind = core::DataTypeKind::void_type;
    const std::array receiver_type_ids{receiver_type.id};
    input.types = {void_type, receiver_type};
    input.generated_source_files = {
        type_source_file("types.crt", "types/ghidra/crt/crt.h", receiver_type_ids)};
    input.function_artifacts = {{function.key.entity.value(),
                                 "void_t __thiscall update_locale_slow(crt::cached_ptd_host_ * this_)\n"
                                 "{\n    return;\n}\n",
                                 std::nullopt}};

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    const auto& header = output->files.front().content;
    EXPECT_NE(header.find("#include \"types/ghidra/crt/crt.h\""), std::string::npos) << header;
    EXPECT_NE(header.find("crt::cached_ptd_host_ * this_"), std::string::npos) << header;
}

TEST(SourceMaterializationService, UsesConstructorReturnTypeForExplicitReceiverParameter) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::header);
    input.decompilations.clear();
    auto& function = input.functions.front();
    function.name = "_LocaleUpdate";
    function.namespace_name = "_LocaleUpdate";

    core::DataTypeDescriptor owner_type;
    owner_type.id = "type.locale-update";
    owner_type.name = "_LocaleUpdate__";
    owner_type.kind = core::DataTypeKind::structure;
    owner_type.size = 32U;
    owner_type.alignment = 8U;
    core::DataTypeDescriptor owner_pointer;
    owner_pointer.id = "type.locale-update-pointer";
    owner_pointer.name = "_LocaleUpdate__*";
    owner_pointer.kind = core::DataTypeKind::pointer;
    owner_pointer.element_type = owner_type.id;
    core::DataTypeDescriptor wrong_receiver;
    wrong_receiver.id = "type.wrong-receiver";
    wrong_receiver.name = "_LocaleUpdate_*";
    wrong_receiver.kind = core::DataTypeKind::structure;
    wrong_receiver.size = 32U;
    wrong_receiver.alignment = 8U;
    core::DataTypeDescriptor wrong_receiver_pointer;
    wrong_receiver_pointer.id = "type.wrong-receiver-pointer";
    wrong_receiver_pointer.name = "_LocaleUpdate_*";
    wrong_receiver_pointer.kind = core::DataTypeKind::pointer;
    wrong_receiver_pointer.element_type = wrong_receiver.id;

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{owner_pointer.id};
    signature.calling_convention.name = "__thiscall";
    signature.this_call = true;
    core::FunctionParameter receiver;
    receiver.name = "this";
    receiver.type = core::DataTypeId{wrong_receiver_pointer.id};
    signature.parameters.push_back(receiver);
    function.signature = signature;
    input.types = {owner_type, owner_pointer, wrong_receiver, wrong_receiver_pointer};
    input.function_artifacts = {{function.key.entity.value(),
                                 "::_LocaleUpdate__* __thiscall _LocaleUpdate(::_LocaleUpdate__* this)\n"
                                 "{\n    return this;\n}\n",
                                 signature}};

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    const auto& header = output->files.front().content;
    EXPECT_NE(header.find("::_LocaleUpdate__* this_"), std::string::npos) << header;
    EXPECT_EQ(header.find("::_LocaleUpdate_* this_"), std::string::npos) << header;
}

TEST(SourceMaterializationService, IncludesOwnerOfQualifiedCompilerGeneratedLocalType) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::header);
    input.decompilations.clear();
    core::DataTypeDescriptor temporary_type;
    temporary_type.id = "type.generated-local";
    temporary_type.name = "guarded_call_void_";
    temporary_type.namespace_name = "crt::seh";
    temporary_type.kind = core::DataTypeKind::structure;
    temporary_type.size = 1U;
    temporary_type.alignment = 1U;
    const std::array type_ids{temporary_type.id};
    input.types = {temporary_type};
    input.generated_source_files = {type_source_file("types.seh", "types/ghidra/crt/seh/seh.h", type_ids)};
    input.function_artifacts = {{input.functions.front().key.entity.value(),
                                 "void_t __cdecl update(void)\n{\n"
                                 "    crt::seh::guarded_call_void_ local;\n    return;\n}\n",
                                 std::nullopt}};

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output) << output.error().message;
    ASSERT_EQ(output->files.size(), 1U);
    EXPECT_NE(output->files.front().content.find("#include \"types/ghidra/crt/seh/seh.h\""),
              std::string::npos)
        << output->files.front().content;
}

TEST(SourceMaterializationService, RemovesPaddingAroundEveryFunctionDefinition) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    auto reset = make_function();
    reset.key.entity = core::EntityId{"function.reset"};
    reset.key.entry.offset = 0x2000U;
    reset.name = "reset";
    input.file.members = {
        {core::GeneratedSourceEntityKind::function, "function.main", core::GeneratedSourceEntityRole::definition},
        {core::GeneratedSourceEntityKind::function, "function.reset", core::GeneratedSourceEntityRole::definition},
    };
    input.functions = {make_function(), reset};
    input.decompilations.clear();
    input.function_artifacts = {
        {"function.main", "\n\nvoid update(const char* text = \"{\")\n\n{\n    int value = 1;\n\n    return;\n}\n", std::nullopt},
        {"function.reset", "\n\nvoid reset()\n\n{\n    return;\n}\n", std::nullopt},
    };
    input.include_paired_header = false;

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->files.size(), 1U);
    const auto& file = result->files.front();
    ASSERT_FALSE(file.source_map.empty());
    const auto& content = file.content;
    for (const auto& [function_id, declaration] :
         std::array<std::pair<std::string_view, std::string_view>, 2>{
             std::pair{"function.main", "void update(const char* text = \"{\")"},
             std::pair{"function.reset", "void reset()"}}) {
        EXPECT_TRUE(std::ranges::any_of(file.source_map, [&](const auto& entry) {
            return entry.entity_id == function_id;
        })) << function_id;
        const auto marker = "// <recode-function id=\"" + std::string{function_id} + "\">";
        const auto marker_position = content.find(marker);
        ASSERT_NE(marker_position, std::string::npos) << function_id;
        const auto body_start = marker_position + marker.size();
        ASSERT_LT(body_start, content.size());
        EXPECT_EQ(content[body_start], '\n') << function_id;
        const auto declaration_position = content.find(declaration, body_start);
        ASSERT_NE(declaration_position, std::string::npos) << function_id;
        EXPECT_EQ(declaration_position, body_start + 1U) << function_id;
        const auto compact_declaration = std::string{declaration} + "\n{";
        EXPECT_EQ(content.substr(declaration_position, compact_declaration.size()), compact_declaration)
            << function_id;
        EXPECT_EQ(content.find(std::string{declaration} + "\n\n{", body_start), std::string::npos)
            << function_id;
    }
    EXPECT_NE(content.find("    int value = 1;\n\n    return;"), std::string::npos);
}

TEST(SourceMaterializationService, PreservesComposedFunctionNamespaceSpelling) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    input.include_paired_header = false;
    input.decompilations.clear();
    input.function_artifacts = {
        {"function.main",
         "namespace game {\nvoid update(void)\n{\n    return;\n}\n} // namespace game\n",
         std::nullopt},
    };

    core::DataTypeDescriptor colliding_type;
    colliding_type.id = "type.game-namespace-collision";
    colliding_type.name = "game_";
    colliding_type.kind = core::DataTypeKind::structure;
    input.types = {colliding_type};

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->files.size(), 1U);
    const auto& content = result->files.front().content;
    EXPECT_NE(content.find("namespace game {"), std::string::npos) << content;
    EXPECT_EQ(content.find("namespace game_1 {"), std::string::npos) << content;
    EXPECT_NE(content.find("void update(void)"), std::string::npos) << content;
    EXPECT_NE(content.find("return;"), std::string::npos) << content;
}

/// Verifies native-proven pointer fallbacks retain their pointer types while an unclassified cell stays an integer.
TEST(SourceMaterializationService, ComposesVerifiedPointerFallbacksAndPreservesIntegerFallbacks) {
    const service::SourceMaterializationService renderer;
    core::SourceMaterializationFunctionSourceRequest request;
    request.source =
        "void update(void) {\n"
        "  if (DAT_buffer != static_cast<WinDef_h::LPVOID>(nullptr)) consume(DAT_buffer);\n"
        "  consume(DAT_table); consume(DAT_locale);\n"
        "  HeapAlloc(DAT_heap); CloseHandle(DAT_heap);\n"
        "  DAT_count = 2;\n"
        "}\n";
    request.function_name = "update";
    request.implicit_global_integer_names = {"DAT_count"};
    request.verified_global_pointer_fallbacks = {
        {"DAT_buffer", "int8*"},
        {"DAT_table", "re::array<undefined1,32U>*"},
        {"DAT_locale", "undefined1**"},
        {"DAT_heap", "winnt_h::HANDLE"},
    };

    const auto output = renderer.compose_function_source(std::move(request));

    ASSERT_TRUE(output) << (output ? "" : output.error().message);
    EXPECT_NE(output->source.find("inline int8* DAT_buffer{}; // ReCode verified native pointer fallback"),
              std::string::npos)
        << output->source;
    EXPECT_NE(output->source.find(
                  "inline re::array<undefined1,32U>* DAT_table{}; // ReCode verified native pointer fallback"),
              std::string::npos)
        << output->source;
    EXPECT_NE(output->source.find("inline undefined1** DAT_locale{}; // ReCode verified native pointer fallback"),
              std::string::npos)
        << output->source;
    EXPECT_NE(output->source.find("inline winnt_h::HANDLE DAT_heap{}; // ReCode verified native pointer fallback"),
              std::string::npos)
        << output->source;
    EXPECT_NE(output->source.find("inline ::std::uintptr_t DAT_count{};"), std::string::npos) << output->source;
    EXPECT_NE(output->source.find(
                  "if (DAT_buffer != static_cast<WinDef_h::LPVOID>(nullptr)) consume(DAT_buffer);"),
              std::string::npos)
        << output->source;
    EXPECT_NE(output->source.find("consume(DAT_table); consume(DAT_locale);"), std::string::npos) << output->source;
    EXPECT_NE(output->source.find("DAT_count = 2;"), std::string::npos) << output->source;
    EXPECT_NE(output->source.find("HeapAlloc(DAT_heap); CloseHandle(DAT_heap);"), std::string::npos)
        << output->source;
}

/// Rejects fallback declarations that could inject source or classify one name as both pointer and integer storage.
TEST(SourceMaterializationService, RejectsUnsafeOrConflictingVerifiedPointerFallbacks) {
    const service::SourceMaterializationService renderer;
    core::SourceMaterializationFunctionSourceRequest request;
    request.source = "void update(void) {}\n";
    request.function_name = "update";
    request.verified_global_pointer_fallbacks = {{"DAT_buffer", "int8*; inline void injected{};"}};

    const auto unsafe = renderer.compose_function_source(request);

    EXPECT_FALSE(unsafe);
    request.verified_global_pointer_fallbacks = {{"DAT_buffer", "int8*"}};
    request.implicit_global_integer_names = {"DAT_buffer"};

    const auto conflicting = renderer.compose_function_source(request);

    EXPECT_FALSE(conflicting);
}

/// Groups identical integer, pointer and byte-storage declarations without moving shared objects inside a namespace.
TEST(SourceMaterializationService, KeepsImplicitStorageAtFileScopeWhenGroupingFunctions) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    auto reset = make_function();
    reset.key.entity = core::EntityId{"function.reset"};
    reset.key.entry.offset = 0x2000U;
    reset.name = "reset";
    reset.namespace_name = "engine";
    input.functions.front().namespace_name = "engine";
    input.functions.push_back(reset);
    input.file.members.push_back({core::GeneratedSourceEntityKind::function, "function.reset",
                                  core::GeneratedSourceEntityRole::definition});
    input.decompilations.clear();
    input.include_paired_header = false;
    constexpr std::string_view storage{"inline ::std::uintptr_t DAT_401000{};"};
    constexpr std::string_view pointer_storage{
        "inline int8* DAT_401008{}; // ReCode verified native pointer fallback"};
    constexpr std::string_view byte_storage{
        "inline constexpr unsigned char DAT_401010[]{0x12, 0xef}; // ReCode verified native byte storage"};
    /// Composes a member that shares all three kinds of fallback storage with the other member.
    const auto compose = [&](std::string id, std::string name) {
        core::SourceMaterializationFunctionSourceRequest request;
        request.source = "void " + name + "() { DAT_401000 = 0; consume(DAT_401008); }\n";
        request.function_name = name;
        request.function_namespace = "engine";
        request.implicit_global_integer_names = {"DAT_401000"};
        request.verified_global_pointer_fallbacks = {{"DAT_401008", "int8*"}};
        request.verified_global_byte_storage = {{"DAT_401010", core::Bytes{std::vector<core::Byte>{0x12U, 0xefU}}}};
        const auto result = renderer.compose_function_source(std::move(request));
        EXPECT_TRUE(result);
        return core::SourceMaterializationFunctionArtifact{std::move(id), result ? result->source : std::string{}};
    };
    input.function_artifacts = {compose("function.main", "update"), compose("function.reset", "reset")};
    const auto output = renderer.materialize(input, {});
    ASSERT_TRUE(output);
    ASSERT_EQ(output->files.size(), 1U);
    const auto& content = output->files.front().content;
    const auto declaration = content.find(storage);
    const auto pointer_declaration = content.find(pointer_storage);
    const auto byte_declaration = content.find(byte_storage);
    const auto name_space = content.find("namespace engine {");
    ASSERT_NE(declaration, std::string::npos) << content;
    ASSERT_NE(pointer_declaration, std::string::npos) << content;
    ASSERT_NE(byte_declaration, std::string::npos) << content;
    ASSERT_NE(name_space, std::string::npos) << content;
    EXPECT_LT(declaration, name_space);
    EXPECT_LT(pointer_declaration, name_space);
    EXPECT_LT(byte_declaration, name_space);
    EXPECT_EQ(declaration, content.rfind(storage)) << content;
    EXPECT_EQ(pointer_declaration, content.rfind(pointer_storage)) << content;
    EXPECT_EQ(byte_declaration, content.rfind(byte_storage)) << content;
    EXPECT_NE(content.find("\nvoid update()"), std::string::npos) << content;
    EXPECT_NE(content.find("\nvoid reset()"), std::string::npos) << content;
    EXPECT_NE(content.find("consume(DAT_401008);"), std::string::npos) << content;
}

/// Exercises the final grouped pass, where verified address cells are removed from the body preamble and native
/// byte fields are converted to subpiece proxies. Neither step may discard the type evidence for later repairs.
TEST(SourceMaterializationService, RepairsTypedStoresAfterGroupedPreambleExtraction) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    input.include_paired_header = false;
    input.decompilations.clear();
    input.target_pointer_size = 8U;
    input.types.push_back({.id = "type.recovered-record", .name = "native_record", .kind = core::DataTypeKind::structure,
                           .size = 8U, .fields = {{.id = "field.link", .name = "link",
                                                  .type_id = "type.unnamed-link", .length = 8U}}});
    input.types.push_back({.id = "type.unnamed-link", .kind = core::DataTypeKind::pointer,
                           .element_type = "type.recovered-record"});
    const std::array record_types{std::string{"type.recovered-record"}};
    input.generated_source_files.push_back(type_source_file("file.recovered-record", "types/native_record.h",
                                                             record_types));
    input.function_artifacts = {{"function.main",
        "inline ::std::uintptr_t address_cell{};\n"
        "void update(void) {\n"
        "  re::array<undefined1, 32U>* buffer;\n"
        "  void* live;\n"
        "  native_record value;\n"
        "  buffer = address_cell;\n"
        "  address_cell = live;\n"
        "  address_cell = address_cell + 1;\n"
        "  value.link = raw._8_8_;\n"
        "  value.link = raw._4_4_;\n"
        "}\n"}};

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& text = result->files.front().content;
    EXPECT_TRUE(text.contains("buffer = reinterpret_cast<decltype(buffer)>(address_cell);")) << text;
    EXPECT_TRUE(text.contains("address_cell = reinterpret_cast<decltype(address_cell)>(live);")) << text;
    EXPECT_TRUE(text.contains("address_cell = address_cell + 1;")) << text;
    EXPECT_TRUE(text.contains("value.link = reinterpret_cast<decltype(value.link)>(static_cast<uint8>(")) << text;
    EXPECT_TRUE(text.contains("value.link = re::subpiece<4U, 4U>(raw);")) << text;
}

TEST(SourceMaterializationService, StripsArchivedNamespaceWithoutAddingProjectCollisionSuffix) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    input.include_paired_header = false;
    input.decompilations.clear();
    input.functions.front().namespace_name = "__crt_seh_guarded_call<void>";
    input.function_artifacts = {
        {"function.main",
         "namespace __crt_seh_guarded_call_void {\nvoid update(void)\n{\n    return;\n}\n} // namespace __crt_seh_guarded_call_void\n",
         std::nullopt},
    };

    core::DataTypeDescriptor colliding_type;
    colliding_type.id = "type.seh-namespace-collision";
    colliding_type.name = "__crt_seh_guarded_call_void_";
    colliding_type.kind = core::DataTypeKind::structure;
    input.types = {colliding_type};

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->files.size(), 1U);
    const auto& content = result->files.front().content;
    EXPECT_NE(content.find("namespace __crt_seh_guarded_call_void {"), std::string::npos) << content;
    EXPECT_EQ(content.find("namespace __crt_seh_guarded_call_void_1 {"), std::string::npos)
        << content;
    EXPECT_NE(content.find("void update(void)"), std::string::npos) << content;
    EXPECT_NE(content.find("return;"), std::string::npos) << content;
}

TEST(SourceMaterializationService, PreservesProjectResolvedNamespaceFromFunctionArtifact) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    input.include_paired_header = false;
    input.decompilations.clear();
    input.functions.front().namespace_name = "__crt_seh_guarded_call<void>";
    input.function_artifacts = {
        {"function.main",
         "namespace __crt_seh_guarded_call_void {\nvoid update(void)\n{\n    return;\n}\n} // namespace __crt_seh_guarded_call_void\n",
         std::nullopt, {}, {}, "__crt_seh_guarded_call_void"},
    };

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->files.size(), 1U);
    const auto& content = result->files.front().content;
    EXPECT_NE(content.find("namespace __crt_seh_guarded_call_void {"), std::string::npos) << content;
    EXPECT_EQ(content.find("namespace __crt_seh_guarded_call_void_1 {"), std::string::npos)
        << content;
    EXPECT_NE(content.find("void update(void)"), std::string::npos) << content;
    EXPECT_NE(content.find("return;"), std::string::npos) << content;
}

TEST(SourceMaterializationService, EmitsDirectCallsAndPerLibraryIncludesForVerifiedImports) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    input.include_paired_header = false;
    input.decompilations.clear();
    input.function_artifacts = {core::SourceMaterializationFunctionArtifact{
        "function.main",
        "void update(void)\n{\n    __imp_WriteFile(file, buffer, count, written, nullptr);\n}\n",
        std::nullopt,
        {{"WriteFile", "WriteFile", "KERNEL32.DLL", "libs/kernel32.h"}},
        {"libs/kernel32.h"},
        {}}};

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& source = result->files.front().content;
    EXPECT_NE(source.find("#include \"libs/kernel32.h\""), std::string::npos) << source;
    EXPECT_NE(source.find("WriteFile(file, buffer, count, written, nullptr);"), std::string::npos) << source;
    EXPECT_EQ(source.find("recode_materialized_import_detail::function(__imp_WriteFile)"), std::string::npos)
        << source;
}

TEST(SourceMaterializationService, ReplacesAStaleLeadingNamespaceWrapperWithFunctionMetadataNamespace) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    input.include_paired_header = false;
    input.decompilations.clear();
    input.functions.front().namespace_name = "current_scope";
    core::FunctionSignature this_call_signature;
    this_call_signature.this_call = true;
    input.function_artifacts = {
        {"function.main",
         "namespace __crt_seh_guarded_call_void {\nvoid update(void)\n{\n    return;\n}\n} // namespace __crt_seh_guarded_call_void\n",
         this_call_signature},
    };

    core::DataTypeDescriptor colliding_type;
    colliding_type.id = "type.current-namespace-collision";
    colliding_type.name = "current_scope_";
    colliding_type.kind = core::DataTypeKind::structure;
    input.types = {colliding_type};

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->files.size(), 1U);
    const auto& content = result->files.front().content;
    EXPECT_NE(content.find("namespace current_scope {"), std::string::npos) << content;
    EXPECT_EQ(content.find("namespace current_scope_1 {"), std::string::npos) << content;
    EXPECT_EQ(content.find("namespace __crt_seh_guarded_call_void {"), std::string::npos) << content;
    EXPECT_NE(content.find("void update(void)"), std::string::npos) << content;
    EXPECT_NE(content.find("return;"), std::string::npos) << content;
}

TEST(SourceMaterializationService, ComposesGroupedImplementationFromPreparedArtifactsAndTheirIncludes) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    auto second = make_function();
    second.key.entity = core::EntityId{"function.reset"};
    second.key.entry.offset = 0x2000U;
    second.name = "reset";
    second.namespace_name = "game::detail";
    input.file.id = "functions.group.implementation";
    input.file.relative_path = "functions/game.cpp";
    input.file.order_mode = core::GeneratedSourceOrderMode::automatic;
    input.file.group_by_namespace = true;
    input.file.members = {
        {core::GeneratedSourceEntityKind::function, "function.main", core::GeneratedSourceEntityRole::definition},
        {core::GeneratedSourceEntityKind::function, "function.reset", core::GeneratedSourceEntityRole::definition},
    };
    input.include_paired_header = false;
    input.decompilations.clear();
    input.functions = {make_function(), second};
    input.function_artifacts = {
        {"function.main",
         "#include \"functions/main.h\"\n#include \"functions/obsolete/old.h\"\n"
         "#include \"classes/initial/EntityMethods.h\"\n"
         "#include \"types/player.h\"\n"
         "namespace game {\nvoid update() { return; }\n} // namespace game\n",
         std::nullopt},
        {"function.reset",
         "#include \"functions/reset.h\"\n#include \"types/player.h\"\n#include \"globals/default.h\"\n"
         "namespace game {\nnamespace detail {\nvoid reset() { return; }\n} // namespace detail\n"
         "} // namespace game\n",
         std::nullopt},
    };
    input.dependency_files = {
        core::GeneratedSourceFile{"types.player", "types/player.h", core::GeneratedSourceFileKind::header},
        core::GeneratedSourceFile{"globals.default", "globals/default.h", core::GeneratedSourceFileKind::header},
        core::GeneratedSourceFile{"functions.main.header", "functions/main.h", core::GeneratedSourceFileKind::header},
        core::GeneratedSourceFile{"functions.reset.header", "functions/reset.h", core::GeneratedSourceFileKind::header},
        core::GeneratedSourceFile{"classes.grouped.methods", "classes/grouped/EntityMethods.h",
                                  core::GeneratedSourceFileKind::header},
    };
    input.include_source_map = false;

    const auto output = renderer.materialize(input, {});

    ASSERT_TRUE(output.has_value());
    ASSERT_EQ(output->files.size(), 1U);
    const auto& content = output->files.front().content;
    EXPECT_EQ(content.find("#include \"types/player.h\""), content.rfind("#include \"types/player.h\""));
    EXPECT_NE(content.find("#include \"globals/default.h\""), std::string::npos);
    EXPECT_NE(content.find("#include \"functions/main.h\""), std::string::npos);
    EXPECT_EQ(content.find("functions/obsolete/old.h"), std::string::npos);
    EXPECT_EQ(content.find("classes/initial/EntityMethods.h"), std::string::npos);
    EXPECT_NE(content.find("classes/grouped/EntityMethods.h"), std::string::npos);
    EXPECT_EQ(content.find("#include \"functions/game.h\""), std::string::npos);
    EXPECT_EQ(content.find("namespace game {\nnamespace game {"), std::string::npos);
    EXPECT_LT(content.find("// <recode-function id=\"function.main\">"),
              content.find("// <recode-function id=\"function.reset\">"));
    EXPECT_EQ(content.find("namespace game {"), content.rfind("namespace game {"));
    EXPECT_NE(content.find("namespace detail"), std::string::npos) << content;
    EXPECT_TRUE(output->files.front().source_map.empty());
}

TEST(SourceMaterializationService, RebuildsFunctionFileBlocksInRequestedOrderWithReplacements) {
    const service::SourceMaterializationService materializer;
    core::GeneratedSourceFile file;
    file.id = "functions.group.implementation";
    file.relative_path = "functions/group.cpp";
    file.kind = core::GeneratedSourceFileKind::implementation;
    file.order_mode = core::GeneratedSourceOrderMode::manual;
    file.members = {
        {core::GeneratedSourceEntityKind::function, "function.first", core::GeneratedSourceEntityRole::definition},
        {core::GeneratedSourceEntityKind::function, "function.second", core::GeneratedSourceEntityRole::definition},
    };
    const std::string existing =
        "// <recode-function id=\"function.second\">\nvoid second_old() {}\n// </recode-function>\n\n"
        "// <recode-function id=\"function.first\">\nvoid first_old() {}\n// </recode-function>\n\n";
    const std::map<std::string, std::string, std::less<>> replacements{
        {"function.first", "void first_new() {}"},
        {"function.stale", "void ignored() {}"},
    };

    const auto composed = materializer.compose_function_file_blocks(file, existing, file.members, replacements);

    ASSERT_TRUE(composed.has_value()) << (composed ? "" : composed.error().message);
    EXPECT_LT(composed->find("function.first\">"), composed->find("function.second\">")) << *composed;
    EXPECT_NE(composed->find("void first_new() {}"), std::string::npos) << *composed;
    EXPECT_NE(composed->find("void second_old() {}"), std::string::npos) << *composed;
    EXPECT_EQ(composed->find("first_old"), std::string::npos) << *composed;
    EXPECT_EQ(composed->find("ignored"), std::string::npos) << *composed;
}

TEST(SourceMaterializationService, RejectsMalformedOrIncompleteFunctionFileBlocks) {
    const service::SourceMaterializationService materializer;
    core::GeneratedSourceFile file;
    file.id = "functions.single.implementation";
    file.relative_path = "functions/single.cpp";
    file.kind = core::GeneratedSourceFileKind::implementation;
    file.members = {{core::GeneratedSourceEntityKind::function, "function.single",
                     core::GeneratedSourceEntityRole::definition}};
    const auto compose = [&](std::string_view source) {
        return materializer.compose_function_file_blocks(file, source, file.members, {});
    };

    const auto malformed = compose("// <recode-function id=\"function.single\nbody\n");
    ASSERT_FALSE(malformed.has_value());
    EXPECT_EQ(malformed.error().code, core::DiagnosticCode::conflict);

    const auto duplicate = compose(
        "// <recode-function id=\"function.single\">\nfirst\n// </recode-function>\n"
        "// <recode-function id=\"function.single\">\nsecond\n// </recode-function>\n");
    ASSERT_FALSE(duplicate.has_value());
    EXPECT_EQ(duplicate.error().code, core::DiagnosticCode::conflict);

    const auto missing_member = compose("// <recode-function id=\"function.other\">\nbody\n"
                                        "// </recode-function>\n");
    ASSERT_FALSE(missing_member.has_value());
    EXPECT_EQ(missing_member.error().code, core::DiagnosticCode::conflict);
}

TEST(SourceMaterializationService, ExtractsSelectedGlobalDefinitionFragmentsAndMetadata) {
    const service::SourceMaterializationService materializer;
    core::SourceMaterializedFile companion;
    companion.file_id = "generated-source:globals/owner.cpp";
    companion.relative_path = "globals/owner.cpp";
    companion.file_kind = core::GeneratedSourceFileKind::implementation;
    companion.generation = 3U;
    companion.project_revision = 17U;
    companion.content =
        "#include <cstdint>\n#include <cstdint>\nnamespace outer {\nnamespace inner {\n"
        "// <recode-global id=\"global.selected\">\nint selected_value = 3;\n// </recode-global>\n"
        "} // namespace inner\n} // namespace outer\n"
        "// <recode-global id=\"global.unselected\">\nint other_value = 4;\n// </recode-global>\n";
    companion.readiness = core::SourceMaterializationReadiness::current;
    companion.dependency_coverage = core::SourceDependencyCoverage::complete;
    companion.dependencies = {{core::SourceDependencyEntityKind::data_type, "type.integer", ""}};
    companion.included_source_files = {{"generated-source:types/integer.h"}};
    companion.global_linkages = {{"global.selected", "outer::inner::selected_value", "?selected@@3HA", ""},
                                 {"global.unselected", "other_value", "?other@@3HA", ""}};
    core::SourceMapEntry mapping;
    mapping.file_id = companion.file_id;
    mapping.relative_path = companion.relative_path;
    mapping.entity_id = "global.selected";
    mapping.entity_kind = core::SourceMaterializationEntityKind::global;
    mapping.role = core::SourceMaterializationRangeRole::definition;
    mapping.start_line = 5U;
    mapping.end_line = 6U;
    mapping.file_generation = companion.generation;
    companion.source_map.push_back(mapping);
    auto unrelated_mapping = mapping;
    unrelated_mapping.entity_id = "global.unselected";
    companion.source_map.push_back(unrelated_mapping);

    const std::array selected{std::string{"global.selected"}};
    const std::map<std::string, std::string, std::less<>> fallback{{"global.selected", "fallback"}};
    const auto extracted = materializer.extract_global_definition_fragments(
        companion, selected, fallback, core::SourceFileIdentity{"generated-source:globals/owner.h"});

    ASSERT_TRUE(extracted.has_value()) << (extracted ? "" : extracted.error().message);
    ASSERT_EQ(extracted->blocks.size(), 1U);
    const auto& block = extracted->blocks.front();
    EXPECT_EQ(block.global_id, "global.selected");
    EXPECT_EQ(block.namespace_path, "outer::inner");
    EXPECT_EQ(block.source_start_line, 4U);
    EXPECT_NE(block.source.find("int selected_value = 3;"), std::string::npos);
    ASSERT_EQ(block.source_map.size(), 1U);
    EXPECT_EQ(block.source_map.front().entity_id, "global.selected");
    ASSERT_EQ(extracted->include_directives.size(), 1U);
    EXPECT_EQ(extracted->include_directives.front(), "#include <cstdint>");
    ASSERT_EQ(extracted->global_linkages.size(), 1U);
    EXPECT_EQ(extracted->global_linkages.front().link_name, "?selected@@3HA");
    EXPECT_EQ(extracted->dependencies, companion.dependencies);
    ASSERT_EQ(extracted->included_source_files.size(), 2U);
    EXPECT_TRUE(std::ranges::any_of(extracted->included_source_files, [](const auto& identity) {
        return identity.id == "generated-source:globals/owner.h";
    }));
    EXPECT_EQ(extracted->project_revision, 17U);
}

TEST(SourceMaterializationService, ComposesGlobalDefinitionsWithOrderingMapsAndAbiFacts) {
    const service::SourceMaterializationService materializer;
    core::GeneratedSourceFile file;
    file.id = "generated-source:globals/shared.cpp";
    file.relative_path = "globals/shared.cpp";
    file.kind = core::GeneratedSourceFileKind::implementation;
    file.order_mode = core::GeneratedSourceOrderMode::automatic;
    file.members = {{core::GeneratedSourceEntityKind::global, "global.zeta",
                     core::GeneratedSourceEntityRole::definition},
                    {core::GeneratedSourceEntityKind::global, "global.alpha",
                     core::GeneratedSourceEntityRole::definition}};

    core::SourceMaterializationGlobalDefinitionFragments first;
    first.declaration_file = {"generated-source:globals/first.h"};
    first.project_revision = 22U;
    first.readiness = core::SourceMaterializationReadiness::current;
    first.dependency_coverage = core::SourceDependencyCoverage::complete;
    first.include_directives = {"#include <cstdint>"};
    first.dependencies = {{core::SourceDependencyEntityKind::data_type, "type.integer", ""}};
    first.included_source_files = {{"generated-source:globals/first.h"}};
    first.global_linkages = {{"global.zeta", "zeta", "?zeta@@3HA", ""}};
    core::SourceMaterializationGlobalDefinitionBlock zeta;
    zeta.global_id = "global.zeta";
    zeta.source = "// <recode-global id=\"global.zeta\">\nint zeta = 7;\n// </recode-global>\n";
    zeta.source_start_line = 4U;
    core::SourceMapEntry zeta_mapping;
    zeta_mapping.file_id = "generated-source:globals/first.cpp";
    zeta_mapping.relative_path = "globals/first.cpp";
    zeta_mapping.entity_id = "global.zeta";
    zeta_mapping.entity_kind = core::SourceMaterializationEntityKind::global;
    zeta_mapping.role = core::SourceMaterializationRangeRole::definition;
    zeta_mapping.start_line = 5U;
    zeta_mapping.end_line = 6U;
    zeta_mapping.file_generation = 2U;
    zeta.source_map.push_back(zeta_mapping);
    first.blocks.push_back(std::move(zeta));

    core::SourceMaterializationGlobalDefinitionFragments second;
    second.declaration_file = {"generated-source:globals/second.h"};
    second.project_revision = 22U;
    second.readiness = core::SourceMaterializationReadiness::partial;
    second.dependency_coverage = core::SourceDependencyCoverage::partial;
    second.include_directives = {"#include <cstdint>"};
    second.dependencies = first.dependencies;
    second.included_source_files = {{"generated-source:globals/second.h"}};
    second.global_linkages = {{"global.alpha", "alpha", "?alpha@@3HA", ""}};
    core::SourceMaterializationGlobalDefinitionBlock alpha;
    alpha.global_id = "global.alpha";
    alpha.source = "// <recode-global id=\"global.alpha\">\nint alpha = 1;\n// </recode-global>\n";
    alpha.source_start_line = 0U;
    second.blocks.push_back(std::move(alpha));

    core::SourceMaterializationGlobalDefinitionCompositionRequest request;
    request.file = file;
    request.fragments = {std::move(first), std::move(second)};
    request.symbol_names = {{"global.zeta", "Zeta"}, {"global.alpha", "Alpha"}};
    request.file_generation = 9U;
    request.project_revision = 22U;
    const auto composed = materializer.compose_global_definition_file(std::move(request));

    ASSERT_TRUE(composed.has_value()) << (composed ? "" : composed.error().message);
    EXPECT_LT(composed->content.find("global.alpha\">"), composed->content.find("global.zeta\">"));
    EXPECT_EQ(composed->content.find("#include <cstdint>"), composed->content.rfind("#include <cstdint>"));
    EXPECT_EQ(composed->readiness, core::SourceMaterializationReadiness::partial);
    EXPECT_EQ(composed->dependency_coverage, core::SourceDependencyCoverage::partial);
    EXPECT_EQ(composed->project_revision, 22U);
    EXPECT_EQ(composed->generation, 9U);
    EXPECT_TRUE(composed->content_digest.starts_with("sha256:"));
    ASSERT_EQ(composed->global_linkages.size(), 2U);
    EXPECT_EQ(composed->global_linkages[0].global_id, "global.alpha");
    EXPECT_EQ(composed->global_linkages[1].link_name, "?zeta@@3HA");
    ASSERT_EQ(composed->source_map.size(), 1U);
    EXPECT_EQ(composed->source_map.front().file_id, file.id);
    EXPECT_EQ(composed->source_map.front().relative_path, file.relative_path);
    EXPECT_EQ(composed->source_map.front().file_generation, 9U);
    EXPECT_EQ(composed->source_map.front().start_line, 7U);
    EXPECT_EQ(composed->source_map.front().end_line, 8U);
    ASSERT_EQ(composed->dependencies.size(), 1U);
    ASSERT_EQ(composed->included_source_files.size(), 2U);
}

TEST(SourceMaterializationService, RejectsMalformedOrMissingGlobalDefinitionFragments) {
    const service::SourceMaterializationService materializer;
    core::SourceMaterializedFile companion;
    companion.file_id = "generated-source:globals/owner.cpp";
    companion.relative_path = "globals/owner.cpp";
    companion.file_kind = core::GeneratedSourceFileKind::implementation;
    companion.generation = 2U;
    companion.project_revision = 5U;
    const std::array selected{std::string{"global.one"}};
    const std::map<std::string, std::string, std::less<>> fallbacks;
    const core::SourceFileIdentity declaration{"generated-source:globals/owner.h"};

    companion.content = "// <recode-global id=\"global.one\">\nint one;\n";
    const auto unclosed = materializer.extract_global_definition_fragments(companion, selected, fallbacks, declaration);
    ASSERT_FALSE(unclosed.has_value());
    EXPECT_EQ(unclosed.error().code, core::DiagnosticCode::conflict);

    companion.content = "// <recode-global id=\"global.one\">\none\n// </recode-global>\n"
                        "// <recode-global id=\"global.one\">\ntwo\n// </recode-global>\n";
    const auto duplicate = materializer.extract_global_definition_fragments(companion, selected, fallbacks, declaration);
    ASSERT_FALSE(duplicate.has_value());
    EXPECT_EQ(duplicate.error().code, core::DiagnosticCode::conflict);

    core::GeneratedSourceFile file;
    file.id = "generated-source:globals/shared.cpp";
    file.relative_path = "globals/shared.cpp";
    file.kind = core::GeneratedSourceFileKind::implementation;
    file.members = {{core::GeneratedSourceEntityKind::global, "global.one",
                     core::GeneratedSourceEntityRole::definition}};
    core::SourceMaterializationGlobalDefinitionFragments empty_fragment;
    empty_fragment.declaration_file = declaration;
    empty_fragment.project_revision = 5U;
    core::SourceMaterializationGlobalDefinitionCompositionRequest request;
    request.file = file;
    request.fragments.push_back(std::move(empty_fragment));
    request.file_generation = 1U;
    request.project_revision = 5U;
    const auto missing = materializer.compose_global_definition_file(std::move(request));
    ASSERT_FALSE(missing.has_value());
    EXPECT_EQ(missing.error().code, core::DiagnosticCode::conflict);
}

TEST(SourceMaterializationService, ReportsMissingNativeInputsAndHonorsCancellationAndInputBudgets) {
    const service::SourceMaterializationService renderer;
    auto missing_input = make_function_input(core::GeneratedSourceFileKind::header);
    missing_input.decompilations.clear();
    missing_input.function_artifacts.clear();
    const auto missing = renderer.materialize(missing_input, {});
    ASSERT_TRUE(missing.has_value());
    EXPECT_EQ(missing->readiness, core::SourceMaterializationReadiness::native_refresh_required);
    ASSERT_EQ(missing->native_refresh_entities.size(), 1U);
    EXPECT_EQ(missing->native_refresh_entities.front(), "function.main");
    EXPECT_TRUE(missing->files.empty());

    auto oversized_input = make_type_materialization_input();
    oversized_input.maximum_input_bytes = 1U;
    const auto oversized = renderer.materialize(oversized_input, {});
    ASSERT_FALSE(oversized.has_value());
    EXPECT_EQ(oversized.error().code, core::DiagnosticCode::invalid_argument);

    std::stop_source cancellation;
    cancellation.request_stop();
    const auto cancelled = renderer.materialize(make_type_materialization_input(), cancellation.get_token());
    ASSERT_FALSE(cancelled.has_value());
    EXPECT_EQ(cancelled.error().code, core::DiagnosticCode::cancelled);
}

TEST(SourceMaterializationService, ComposesMixedDeclarationsWithNamespacesIncludesAndGenerationPinnedMaps) {
    const service::SourceMaterializationService renderer;
    auto input = make_type_materialization_input();
    const auto function = make_function();
    core::GeneratedGlobalSymbol global{
        "global.counter", "counter", "type.i32", "ram", 0x5000U, 4U, "game"};
    input.file.members.push_back(core::GeneratedSourceFileMember{
        core::GeneratedSourceEntityKind::global, "global.counter", core::GeneratedSourceEntityRole::declaration});
    input.file.members.push_back(core::GeneratedSourceFileMember{
        core::GeneratedSourceEntityKind::function, function.key.entity.value(),
        core::GeneratedSourceEntityRole::declaration});
    input.file.group_by_namespace = true;
    input.file.namespace_order = {"game"};
    input.globals = {global};
    input.functions = {function};
    input.function_artifacts = {{function.key.entity.value(), "void FUN_1000(void)\n{\n    return;\n}\n", std::nullopt}};

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    ASSERT_EQ(result->files.size(), 2U);
    const auto declaration_file = std::ranges::find(result->files, input.file.relative_path,
                                                    &core::SourceMaterializedFile::relative_path);
    ASSERT_NE(declaration_file, result->files.end());
    const auto& file = *declaration_file;
    const auto type_marker = file.content.find("// <recode-type id=\"type.player\">");
    const auto global_marker = file.content.find("// <recode-global id=\"global.counter\">");
    const auto function_marker = file.content.find("// <recode-function id=\"function.main\">");
    constexpr std::string_view function_marker_end{"// </recode-function>"};
    ASSERT_NE(type_marker, std::string::npos);
    ASSERT_NE(global_marker, std::string::npos);
    ASSERT_NE(function_marker, std::string::npos);
    const auto function_marker_end_position = file.content.find(function_marker_end, function_marker);
    ASSERT_NE(function_marker_end_position, std::string::npos) << file.content;
    EXPECT_LT(function_marker, function_marker_end_position);
    EXPECT_LT(type_marker, global_marker);
    EXPECT_LT(global_marker, function_marker);
    EXPECT_EQ(file.content.find("namespace game {\nnamespace game {"), std::string::npos);
    EXPECT_NE(file.content.find("\nnamespace game {\n// <recode-type"), std::string::npos);
    EXPECT_NE(file.content.find("#include \"types/builtins.h\""), std::string::npos);
    const auto type_guard_end = file.content.find("#endif // RECODE_TYPE_DECL_");
    const auto type_member_end = file.content.find("// </recode-type>");
    ASSERT_NE(type_guard_end, std::string::npos);
    ASSERT_NE(type_member_end, std::string::npos);
    EXPECT_LT(type_member_end, type_guard_end) << file.content;
    EXPECT_TRUE(std::ranges::any_of(file.dependencies, [](const auto& dependency) {
        return dependency.entity_kind == core::SourceDependencyEntityKind::memory_region &&
               dependency.entity_id == "ram:0x5000";
    })) << "A generated global declaration must be indexed by its address-backed dependency identity";
    ASSERT_EQ(file.source_map.size(), 9U);
    EXPECT_EQ(std::ranges::count_if(file.source_map, [](const auto& entry) {
                  return entry.entity_id == "game" && entry.edit_target == "name";
              }),
              2U)
        << "Both namespace declarations must have source-map entries";
    EXPECT_TRUE(std::ranges::any_of(file.source_map, [](const auto& entry) {
        return entry.entity_id == "type.i32" && entry.edit_target == "type";
    })) << "A mapped field type use must resolve to its materialized type declaration";
    EXPECT_EQ(std::ranges::count_if(file.source_map, [](const auto& entry) {
                  return entry.entity_id == "function.main" && entry.edit_target == "prototype";
              }),
              1U) << "The generated function declaration must retain its prototype mapping";
    const auto field_comment = std::ranges::find_if(file.source_map, [](const auto& entry) {
        return entry.entity_id == "field.player.health" && entry.edit_target == "comment";
    });
    ASSERT_NE(field_comment, file.source_map.end());
    EXPECT_TRUE(field_comment->comment_value.empty());
    EXPECT_TRUE(std::ranges::all_of(file.source_map, [](const auto& entry) {
        return entry.file_generation == 6U && entry.relative_path == "types/player.h";
    }));
    EXPECT_TRUE(std::ranges::any_of(file.dependencies, [](const auto& dependency) {
        return dependency.entity_kind == core::SourceDependencyEntityKind::namespace_id &&
               dependency.entity_id == "namespace.game";
    })) << "A generated file must index namespaces used by its declarations";
}

TEST(SourceMaterializationService, EmitsExternGlobalHeaderAndTypedDefinitionCompanion) {
    const service::SourceMaterializationService renderer;
    auto input = make_type_materialization_input();
    input.file.id = "globals.default";
    input.file.relative_path = "globals/default.h";
    input.file.members = {core::GeneratedSourceFileMember{
        core::GeneratedSourceEntityKind::global, "global.sum_coefficient",
        core::GeneratedSourceEntityRole::declaration}};

    core::DataTypeDescriptor float_type;
    float_type.id = "type.float";
    float_type.name = "float";
    float_type.kind = core::DataTypeKind::floating_point;
    float_type.size = sizeof(float);
    input.types = {float_type};
    input.globals = {core::GeneratedGlobalSymbol{
        "global.sum_coefficient", "sum_coefficient", float_type.id, "ram", 0x14000c350U, sizeof(float),
        "std_::exception::RTTI"}};
    core::SourceMaterializationGlobalInitializer initializer;
    initializer.global_id = "global.sum_coefficient";
    initializer.bytes = {0x00U, 0x00U, 0xc0U, 0x3fU};
    initializer.bytes_complete = true;
    initializer.pointer_size = 8U;
    input.require_global_initializers = true;
    input.global_initializers = {initializer};

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    ASSERT_EQ(result->files.size(), 2U);
    const auto declaration = std::ranges::find(result->files, "globals/default.h", &core::SourceMaterializedFile::relative_path);
    ASSERT_NE(declaration, result->files.end());
    EXPECT_NE(declaration->content.find("namespace std_ {\nnamespace exception {\nnamespace RTTI {"),
              std::string::npos)
        << declaration->content;
    EXPECT_NE(declaration->content.find("extern float sum_coefficient;"), std::string::npos)
        << declaration->content;
    EXPECT_EQ(declaration->content.find("inline float sum_coefficient"), std::string::npos)
        << declaration->content;

    const auto definition = std::ranges::find(result->files, "globals/default.cpp",
                                               &core::SourceMaterializedFile::relative_path);
    ASSERT_NE(definition, result->files.end());
    EXPECT_NE(definition->content.find("#include \"globals/default.h\""), std::string::npos)
        << definition->content;
    EXPECT_NE(definition->content.find("namespace std_ {\nnamespace exception {\nnamespace RTTI {"),
              std::string::npos)
        << definition->content;
    EXPECT_NE(definition->content.find("float sum_coefficient = 1.5f;"), std::string::npos)
        << definition->content;
    EXPECT_EQ(definition->file_kind, core::GeneratedSourceFileKind::implementation);
    EXPECT_EQ(definition->source_identity,
              core::generated_source_file_identity("globals/default.cpp"));
    ASSERT_EQ(definition->global_linkages.size(), 1U)
        << "The emitted definition must carry its linker identity in the same generation";
    EXPECT_EQ(definition->global_linkages.front().global_id, "global.sum_coefficient");
    EXPECT_EQ(definition->global_linkages.front().qualified_name,
              "std_::exception::RTTI::sum_coefficient");
    EXPECT_FALSE(definition->global_linkages.front().link_name.empty());
}

TEST(SourceMaterializationService, GlobalPointerInitializersIncludeMaterializedTargetsAndCommentMissingOnes) {
    const service::SourceMaterializationService renderer;
    auto input = make_type_materialization_input();
    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.name = "void";
    void_type.kind = core::DataTypeKind::void_type;
    core::DataTypeDescriptor pointer;
    pointer.id = "type.void_pointer";
    pointer.name = "void *";
    pointer.kind = core::DataTypeKind::pointer;
    pointer.element_type = void_type.id;
    input.types = {void_type, pointer};
    input.file.id = "globals.default";
    input.file.relative_path = "globals/default.h";
    input.file.kind = core::GeneratedSourceFileKind::header;
    input.file.members = {
        {core::GeneratedSourceEntityKind::global, "global.resolved", core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::global, "global.unmaterialized", core::GeneratedSourceEntityRole::declaration}};
    input.globals = {
        {"global.resolved", "check_icall_fptr", pointer.id, "ram", 0x1000U, 0U},
        {"global.unmaterialized", "future_icall_fptr", pointer.id, "ram", 0x1008U, 0U}};
    input.require_global_initializers = true;
    core::SourceMaterializationGlobalInitializer resolved;
    resolved.global_id = "global.resolved";
    resolved.bytes = {0x00U, 0x20U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};
    resolved.bytes_complete = true;
    resolved.pointer_size = 8U;
    resolved.pointer_targets = {{.slot_offset = 0U,
                                 .target_id = "function.check_icall_nop",
                                 .target_kind = core::GeneratedSourceEntityKind::function,
                                 .target_expression = "engine::check_icall_nop",
                                 .declaration_header_path = "functions/FUN_140005040/FUN_140005040.h",
                                 .target_space = "ram",
                                 .target_address = 0x2000U,
                                 .type_compatible = true}};
    core::SourceMaterializationGlobalInitializer unresolved;
    unresolved.global_id = "global.unmaterialized";
    unresolved.bytes = {0x00U, 0x30U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};
    unresolved.bytes_complete = true;
    unresolved.pointer_size = 8U;
    unresolved.unresolved_pointer_targets = {{.slot_offset = 0U,
                                               .comment = "References engine::future_handler at 0x3000; "
                                                          "no generated declaration is available"}};
    input.global_initializers = {resolved, unresolved};

    core::GeneratedSourceFile function_header;
    function_header.id = "functions.check_icall_nop.header";
    function_header.relative_path = "functions/FUN_140005040/FUN_140005040.h";
    function_header.kind = core::GeneratedSourceFileKind::header;
    function_header.members = {{core::GeneratedSourceEntityKind::function, "function.check_icall_nop",
                                core::GeneratedSourceEntityRole::declaration}};
    input.dependency_files.push_back(function_header);

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    const auto definition = std::ranges::find(result->files, "globals/default.cpp",
                                               &core::SourceMaterializedFile::relative_path);
    ASSERT_NE(definition, result->files.end());
    EXPECT_NE(definition->content.find("#include \"functions/FUN_140005040/FUN_140005040.h\""),
              std::string::npos) << definition->content;
    EXPECT_NE(definition->content.find("&::engine::check_icall_nop"), std::string::npos) << definition->content;
    EXPECT_NE(definition->content.find("References engine::future_handler at 0x3000"), std::string::npos)
        << definition->content;
    EXPECT_TRUE(std::ranges::contains(definition->included_source_files,
                                      core::SourceFileIdentity{"functions.check_icall_nop.header"}));
    EXPECT_TRUE(std::ranges::contains(definition->dependencies,
                                      core::SourceEntityDependency{core::SourceDependencyEntityKind::function,
                                                                   "function.check_icall_nop", {}}));
    EXPECT_EQ(definition->content.find("#include \"functions/FUN_140005080/FUN_140005080.h\""),
              std::string::npos);
}

TEST(SourceMaterializationService, GlobalPointerInitializersIncludeMaterializedGlobalTargets) {
    const service::SourceMaterializationService renderer;
    auto input = make_type_materialization_input();
    core::DataTypeDescriptor integer;
    integer.id = "type.u32";
    integer.name = "uint32_t";
    integer.kind = core::DataTypeKind::unsigned_integer;
    integer.size = 4U;
    core::DataTypeDescriptor pointer;
    pointer.id = "type.u32_pointer";
    pointer.name = "uint32_t *";
    pointer.kind = core::DataTypeKind::pointer;
    pointer.element_type = integer.id;
    pointer.size = 8U;
    input.types = {integer, pointer};
    input.file.id = "globals.default";
    input.file.relative_path = "globals/default.h";
    input.file.kind = core::GeneratedSourceFileKind::header;
    input.file.members = {{core::GeneratedSourceEntityKind::global, "global.counter_pointer",
                           core::GeneratedSourceEntityRole::declaration}};
    input.globals = {{"global.counter_pointer", "counter_pointer", pointer.id, "ram", 0x1000U, 0U},
                     {"global.counter", "counter", integer.id, "ram", 0x2000U, 4U, "game"}};
    input.require_global_initializers = true;

    core::SourceMaterializationGlobalInitializer initializer;
    initializer.global_id = "global.counter_pointer";
    initializer.bytes = {0x00U, 0x20U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};
    initializer.bytes_complete = true;
    initializer.pointer_size = 8U;
    initializer.pointer_targets = {{.slot_offset = 0U,
                                    .target_id = "global.counter",
                                    .target_kind = core::GeneratedSourceEntityKind::global,
                                    .target_expression = "::game::counter",
                                    .declaration_header_path = "globals/game.h",
                                    .target_space = "ram",
                                    .target_address = 0x2000U,
                                    .type_compatible = true}};
    input.global_initializers = {initializer};

    core::GeneratedSourceFile target_header;
    target_header.id = "globals.game.header";
    target_header.relative_path = "globals/game.h";
    target_header.kind = core::GeneratedSourceFileKind::header;
    target_header.members = {{core::GeneratedSourceEntityKind::global, "global.counter",
                              core::GeneratedSourceEntityRole::declaration}};
    input.dependency_files.push_back(target_header);

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    const auto definition = std::ranges::find(result->files, "globals/default.cpp",
                                               &core::SourceMaterializedFile::relative_path);
    ASSERT_NE(definition, result->files.end());
    EXPECT_NE(definition->content.find("#include \"globals/game.h\""), std::string::npos)
        << definition->content;
    EXPECT_NE(definition->content.find("static_cast<uint32_t*>(&::game::counter)"), std::string::npos)
        << definition->content;
    EXPECT_TRUE(std::ranges::contains(definition->included_source_files,
                                      core::SourceFileIdentity{"globals.game.header"}));
    EXPECT_TRUE(std::ranges::contains(definition->dependencies,
                                      core::SourceEntityDependency{core::SourceDependencyEntityKind::global_symbol,
                                                                   "global.counter", {}}));
}

TEST(SourceMaterializationService, ImageRelativeGlobalPointerUsesTheResolvedGeneratedGlobal) {
    const service::SourceMaterializationService renderer;
    auto input = make_type_materialization_input();
    core::DataTypeDescriptor integer;
    integer.id = "type.u32";
    integer.name = "uint32_t";
    integer.kind = core::DataTypeKind::unsigned_integer;
    integer.size = 4U;
    core::DataTypeDescriptor pointer;
    pointer.id = "type.u32_pointer";
    pointer.name = "uint32_t *";
    pointer.kind = core::DataTypeKind::pointer;
    pointer.element_type = integer.id;
    // The target is x64, but this RTTI pointer slot stores a 32-bit image-relative RVA.
    pointer.size = 4U;
    input.types = {integer, pointer};
    input.target_pointer_size = 8U;
    input.file.id = "globals.default";
    input.file.relative_path = "globals/default.h";
    input.file.kind = core::GeneratedSourceFileKind::header;
    input.file.members = {{core::GeneratedSourceEntityKind::global, "global.counter_pointer",
                           core::GeneratedSourceEntityRole::declaration}};
    input.globals = { {"global.counter_pointer", "counter_pointer", pointer.id, "ram", 0x140001000U, 0U},
                      {"global.counter", "counter", integer.id, "ram", 0x140002000U, 4U, "game"}};
    input.require_global_initializers = true;

    core::SourceMaterializationGlobalInitializer initializer;
    initializer.global_id = "global.counter_pointer";
    initializer.bytes = {0x00U, 0x20U, 0x00U, 0x00U};
    initializer.bytes_complete = true;
    initializer.pointer_size = 8U;
    initializer.pointer_targets = {{.slot_offset = 0U,
                                    .target_id = "global.counter",
                                    .target_kind = core::GeneratedSourceEntityKind::global,
                                    .target_expression = "::game::counter",
                                    .declaration_header_path = "globals/game.h",
                                    .target_space = "ram",
                                    .target_address = 0x140002000U,
                                    .image_relative_base = 0x140000000U,
                                    .type_compatible = true}};
    input.global_initializers = {initializer};

    core::GeneratedSourceFile target_header;
    target_header.id = "globals.game.header";
    target_header.relative_path = "globals/game.h";
    target_header.kind = core::GeneratedSourceFileKind::header;
    target_header.members = {{core::GeneratedSourceEntityKind::global, "global.counter",
                              core::GeneratedSourceEntityRole::declaration}};
    input.dependency_files.push_back(target_header);

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    const auto definition = std::ranges::find(result->files, "globals/default.cpp",
                                               &core::SourceMaterializedFile::relative_path);
    ASSERT_NE(definition, result->files.end());
    EXPECT_NE(definition->content.find("#include \"globals/game.h\""), std::string::npos)
        << definition->content;
    EXPECT_NE(definition->content.find("static_cast<uint4>(8192)"), std::string::npos)
        << "A 32-bit image-relative value must initialize its emitted integer alias, not a byte aggregate:\n"
        << definition->content;
    EXPECT_EQ(definition->content.find("Pointer bytes and reference destination disagree"), std::string::npos)
        << definition->content;
    EXPECT_TRUE(std::ranges::contains(definition->included_source_files,
                                      core::SourceFileIdentity{"globals.game.header"}));
    EXPECT_TRUE(std::ranges::contains(definition->dependencies,
                                      core::SourceEntityDependency{core::SourceDependencyEntityKind::global_symbol,
                                                                   "global.counter", {}}));
}

TEST(SourceMaterializationService, ImportedFunctionPointerInitializerUsesAddressResolverAndDependencies) {
    const service::SourceMaterializationService renderer;
    auto input = make_type_materialization_input();
    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.name = "void";
    void_type.kind = core::DataTypeKind::void_type;
    core::DataTypeDescriptor pointer;
    pointer.id = "type.void_pointer";
    pointer.name = "void_t *";
    pointer.kind = core::DataTypeKind::pointer;
    pointer.element_type = void_type.id;
    pointer.size = 8U;
    input.types = {void_type, pointer};
    input.file.id = "globals.default";
    input.file.relative_path = "globals/default.h";
    input.file.kind = core::GeneratedSourceFileKind::header;
    input.file.members = {{core::GeneratedSourceEntityKind::global, "global.import_slot",
                           core::GeneratedSourceEntityRole::declaration}};
    input.globals = {{"global.import_slot", "arbitrary_slot_name", pointer.id, "ram", 0x14000c0c8U, 8U}};
    input.require_global_initializers = true;

    core::SourceMaterializationGlobalInitializer initializer;
    initializer.global_id = "global.import_slot";
    initializer.bytes = {0x40U, 0x61U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};
    initializer.bytes_complete = true;
    initializer.pointer_size = 8U;
    initializer.pointer_targets = {{.slot_offset = 0U,
                                    .target_id = "function.kernel32.leavecriticalsection",
                                    .target_kind = core::GeneratedSourceEntityKind::function,
                                    .target_expression = "::KERNEL32_DLL::LeaveCriticalSection",
                                    .declaration_header_path = "libs/kernel32.h",
                                    .target_space = "external",
                                    .target_address = 0x14000c0c8U,
                                    .target_is_imported_function = true,
                                    .type_compatible = true}};
    input.global_initializers = {initializer};

    core::GeneratedSourceFile import_header;
    import_header.id = "generated-source:libs/kernel32.h";
    import_header.relative_path = "libs/kernel32.h";
    import_header.kind = core::GeneratedSourceFileKind::header;
    import_header.members = {{core::GeneratedSourceEntityKind::function,
                              "function.kernel32.leavecriticalsection",
                              core::GeneratedSourceEntityRole::declaration}};
    input.dependency_files.push_back(import_header);

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    const auto definition = std::ranges::find(result->files, "globals/default.cpp",
                                               &core::SourceMaterializedFile::relative_path);
    ASSERT_NE(definition, result->files.end());
    EXPECT_NE(definition->content.find("#include \"libs/kernel32.h\""), std::string::npos)
        << definition->content;
    EXPECT_NE(definition->content.find("&::KERNEL32_DLL::LeaveCriticalSection"), std::string::npos)
        << definition->content;
    EXPECT_EQ(definition->content.find("imported_api"), std::string::npos) << definition->content;
    EXPECT_EQ(definition->content.find("0x6140"), std::string::npos) << definition->content;
    EXPECT_TRUE(std::ranges::contains(definition->included_source_files,
                                      core::SourceFileIdentity{"generated-source:libs/kernel32.h"}));
    EXPECT_TRUE(std::ranges::contains(definition->dependencies,
                                      core::SourceEntityDependency{core::SourceDependencyEntityKind::function,
                                                                   "function.kernel32.leavecriticalsection", {}}));
}

TEST(SourceMaterializationService, HeaderIndexesDeclarationNamespacesButNotFunctionBodyDependencies) {
    const service::SourceMaterializationService renderer;
    auto input = make_type_materialization_input();
    input.types.back().namespace_name = "engine::types";
    input.types.back().namespace_id = core::NamespaceId{"namespace.engine.types"};
    input.file.namespace_order = {"engine::types"};
    input.function_dependencies.push_back(core::SourceFunctionDependencySnapshot{
        "function:caller", core::SourceDependencyCoverage::complete,
        {{core::SourceDependencyEntityKind::namespace_id, "namespace.engine.calls", {}}}});

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& dependencies = result->files.front().dependencies;
    EXPECT_TRUE(std::ranges::any_of(dependencies, [](const auto& dependency) {
        return dependency.entity_kind == core::SourceDependencyEntityKind::namespace_id &&
               dependency.entity_id == "namespace.engine.types";
    }));
    EXPECT_FALSE(std::ranges::any_of(dependencies, [](const auto& dependency) {
        return dependency.entity_kind == core::SourceDependencyEntityKind::namespace_id &&
               dependency.entity_id == "namespace.engine.calls";
    }));
}

TEST(SourceMaterializationService, UsesFunctionPrototypeWhenArtifactHasNoStoredSignature) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::header);
    core::DataTypeDescriptor integer;
    integer.id = "type.i32";
    integer.name = "int32";
    integer.kind = core::DataTypeKind::signed_integer;
    integer.size = 4U;
    integer.alignment = 4U;
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{integer.id};
    signature.parameters.push_back(core::FunctionParameter{
        .name = "value", .type = core::DataTypeId{integer.id}, .ordinal = 0U});
    input.functions.front().signature = signature;
    input.function_artifacts.front().signature.reset();
    input.function_artifacts.front().source = "int4 update(int4 value)\n{\n    return value;\n}\n";
    input.types.push_back(integer);

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    EXPECT_NE(result->files.front().content.find("::int32 update(::int32 value)"), std::string::npos)
        << result->files.front().content;
}

TEST(SourceMaterializationService, UsesTheEffectiveRenderedSignatureForFunctionLinkage) {
    const service::SourceMaterializationService renderer;
    auto input = make_function_input(core::GeneratedSourceFileKind::implementation);
    core::DataTypeDescriptor signed_integer;
    signed_integer.id = "type.i32";
    signed_integer.name = "int32";
    signed_integer.kind = core::DataTypeKind::signed_integer;
    signed_integer.size = 4U;
    core::DataTypeDescriptor unsigned_integer;
    unsigned_integer.id = "type.u32";
    unsigned_integer.name = "uint32";
    unsigned_integer.kind = core::DataTypeKind::unsigned_integer;
    unsigned_integer.size = 4U;

    core::FunctionSignature snapshot_signature;
    snapshot_signature.return_type = core::DataTypeId{signed_integer.id};
    snapshot_signature.parameters.push_back({"value", core::DataTypeId{signed_integer.id}});
    input.functions.front().signature = snapshot_signature;

    core::FunctionSignature artifact_signature;
    artifact_signature.return_type = core::DataTypeId{unsigned_integer.id};
    input.function_artifacts = {core::SourceMaterializationFunctionArtifact{
        input.functions.front().key.entity.value(), "uint4 update(void) { return 0; }\n", artifact_signature, {}}};
    input.types = {signed_integer, unsigned_integer};

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    ASSERT_EQ(result->files.front().function_linkages.size(), 1U);
    EXPECT_NE(result->files.front().content.find("::int32 update(::int32 value)"), std::string::npos)
        << result->files.front().content;
    EXPECT_EQ(result->files.front().function_linkages.front().link_name, "?update@game@@YAHH@Z");
}

TEST(SourceMaterializationService, FunctionBodyDependenciesAreIndexedOnlyByImplementationFiles) {
    const service::SourceMaterializationService renderer;
    const auto make_input = [](core::GeneratedSourceFileKind kind) {
        auto input = make_function_input(kind);
        input.functions.front().variables.push_back(core::VariableDescription{
            .type_state = core::FactState::present,
            .type = core::DataTypeId{"type.body_local"},
        });
        input.function_dependencies.push_back(core::SourceFunctionDependencySnapshot{
            "function.main", core::SourceDependencyCoverage::complete,
            {{core::SourceDependencyEntityKind::global_symbol, "global.body_only", {}},
             {core::SourceDependencyEntityKind::namespace_id, "namespace.body.only", {}}}});
        core::FunctionSignature artifact_signature;
        artifact_signature.return_type = core::DataTypeId{"type.artifact_return"};
        artifact_signature.parameters.push_back(core::FunctionParameter{
            .type = core::DataTypeId{"type.artifact_parameter"},
            .id = "parameter.artifact_signature",
        });
        input.function_artifacts = {core::SourceMaterializationFunctionArtifact{
            "function.main", "void update(void)\n{\n    return;\n}\n", artifact_signature, {}}};
        return input;
    };
    auto header_input = make_input(core::GeneratedSourceFileKind::header);
    auto implementation_input = make_input(core::GeneratedSourceFileKind::implementation);

    const auto header = renderer.materialize(header_input, {});
    const auto implementation = renderer.materialize(implementation_input, {});

    ASSERT_TRUE(header) << header.error().message;
    ASSERT_TRUE(implementation) << implementation.error().message;
    ASSERT_EQ(header->files.size(), 1U);
    ASSERT_EQ(implementation->files.size(), 1U);
    const auto& header_file = header->files.front();
    const auto& implementation_file = implementation->files.front();
    const auto has_dependency = [](const auto& file, core::SourceDependencyEntityKind kind,
                                   std::string_view id) {
        return std::ranges::any_of(file.dependencies, [kind, id](const auto& dependency) {
            return dependency.entity_kind == kind && dependency.entity_id == id;
        });
    };
    EXPECT_FALSE(has_dependency(header_file, core::SourceDependencyEntityKind::data_type, "type.body_local"));
    EXPECT_FALSE(has_dependency(header_file, core::SourceDependencyEntityKind::global_symbol, "global.body_only"));
    EXPECT_FALSE(has_dependency(header_file, core::SourceDependencyEntityKind::namespace_id, "namespace.body.only"));
    EXPECT_TRUE(has_dependency(header_file, core::SourceDependencyEntityKind::data_type, "type.artifact_return"));
    EXPECT_TRUE(has_dependency(header_file, core::SourceDependencyEntityKind::function_parameter,
                               "parameter.artifact_signature"));
    EXPECT_TRUE(has_dependency(header_file, core::SourceDependencyEntityKind::data_type,
                               "type.artifact_parameter"));
    EXPECT_TRUE(has_dependency(implementation_file, core::SourceDependencyEntityKind::data_type, "type.body_local"));
    EXPECT_TRUE(has_dependency(implementation_file, core::SourceDependencyEntityKind::global_symbol, "global.body_only"));
    EXPECT_TRUE(has_dependency(implementation_file, core::SourceDependencyEntityKind::namespace_id,
                               "namespace.body.only"));
}

// A grouped structure header keeps the complete layout ahead of methods and retains one scope for shared namespaces.
TEST(SourceMaterializationService, GroupsMovedStructureAndAdjacentMemberDeclarationsByTheirRenderedNamespaces) {
    const service::SourceMaterializationService renderer;
    auto input = make_type_materialization_input();
    auto player_type = std::ranges::find(input.types, "type.player", &core::DataTypeDescriptor::id);
    ASSERT_NE(player_type, input.types.end());
    player_type->name = "Player_";
    auto make_method = [](std::string id, std::string name, std::uint64_t offset) {
        auto function = make_function();
        function.key.entity = core::EntityId{std::move(id)};
        function.key.entry.offset = offset;
        function.name = std::move(name);
        function.namespace_name = "game::Player";
        core::FunctionSignature signature;
        signature.return_type = core::DataTypeId{"type.i32"};
        signature.this_call = true;
        function.signature = std::move(signature);
        return function;
    };
    auto update = make_method("function.player.update", "update", 0x2000U);
    auto reset = make_method("function.player.reset", "reset", 0x3000U);
    auto global = make_function();
    global.key.entity = core::EntityId{"function.snapshot"};
    global.key.entry.offset = 0x4000U;
    global.name = "snapshot";
    global.namespace_name.clear();

    input.file.relative_path = "classes/Player/Player.h";
    input.file.group_by_namespace = true;
    input.file.order_mode = core::GeneratedSourceOrderMode::automatic;
    input.file.members.push_back({core::GeneratedSourceEntityKind::function, update.key.entity.value(),
                                  core::GeneratedSourceEntityRole::declaration});
    input.file.members.push_back({core::GeneratedSourceEntityKind::function, global.key.entity.value(),
                                  core::GeneratedSourceEntityRole::declaration});
    input.file.members.push_back({core::GeneratedSourceEntityKind::function, reset.key.entity.value(),
                                  core::GeneratedSourceEntityRole::declaration});
    input.functions = {update, global, reset};
    input.function_artifacts = {
        {update.key.entity.value(), "void update(void)\n{\n    return;\n}\n", update.signature},
        {global.key.entity.value(), "int4 __cdecl snapshot(void)\n{\n    return 0;\n}\n", std::nullopt},
        {reset.key.entity.value(), "void reset(void)\n{\n    return;\n}\n", reset.signature},
    };

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    const auto& content = result->files.front().content;
    const auto type_marker = content.find("// <recode-type id=\"type.player\">");
    const auto update_marker = content.find("// <recode-function id=\"function.player.update\">");
    const auto reset_marker = content.find("// <recode-function id=\"function.player.reset\">");
    const auto snapshot_marker = content.find("// <recode-function id=\"function.snapshot\">");
    ASSERT_NE(type_marker, std::string::npos) << content;
    ASSERT_NE(update_marker, std::string::npos) << content;
    ASSERT_NE(reset_marker, std::string::npos) << content;
    ASSERT_NE(snapshot_marker, std::string::npos) << content;
    const auto grouped_members = content.substr(type_marker);
    EXPECT_LT(type_marker, std::min({update_marker, reset_marker, snapshot_marker})) << content;
    EXPECT_LT(std::min(update_marker, reset_marker), snapshot_marker) << content;
    EXPECT_EQ(grouped_members.find("namespace game {"), grouped_members.rfind("namespace game {")) << content;
    EXPECT_EQ(grouped_members.find("namespace Player {"), grouped_members.rfind("namespace Player {")) << content;
    EXPECT_NE(content.find("struct alignas(4) Player_ {"), std::string::npos) << content;
    EXPECT_TRUE(std::ranges::any_of(result->files.front().source_map, [](const auto& entry) {
        return entry.entity_id == "field.player.health" && entry.edit_target == "name" &&
               entry.role == core::SourceMaterializationRangeRole::field_name;
    })) << "The moved field name remains addressable for editor actions";
    EXPECT_TRUE(std::ranges::any_of(result->files.front().source_map, [](const auto& entry) {
        return entry.entity_id == "type.i32" && entry.related_entity_id == "field.player.health" &&
               entry.edit_target == "type";
    })) << "The moved field type remains addressable for type changes";
}

TEST(SourceMaterializationService, MixedHeaderReportsMissingFunctionArtifactWithoutPublishingPartialBytes) {
    const service::SourceMaterializationService renderer;
    auto input = make_type_materialization_input();
    const auto function = make_function();
    input.file.members.push_back(core::GeneratedSourceFileMember{
        core::GeneratedSourceEntityKind::function, function.key.entity.value(),
        core::GeneratedSourceEntityRole::declaration});
    input.functions = {function};

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->readiness, core::SourceMaterializationReadiness::native_refresh_required);
    ASSERT_EQ(result->native_refresh_entities.size(), 1U);
    EXPECT_EQ(result->native_refresh_entities.front(), function.key.entity.value());
    EXPECT_TRUE(result->files.empty());
}

TEST(SourceMaterializationService, PreservesTypesWithMultipleGeneratedHeaderMemberships) {
    const service::SourceMaterializationService renderer;
    auto input = make_type_materialization_input();
    const std::array duplicate_type_ids{std::string{"type.i32"}};
    input.generated_source_files.push_back(
        type_source_file("types.extra", "types/extra.h", duplicate_type_ids, 1U));

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    ASSERT_EQ(result->files.size(), 1U);
    EXPECT_NE(result->files.front().content.find("#include \"types/builtins.h\""), std::string::npos);
}

TEST(SourceMaterializationService, MixedHeaderMapsAdditionalIncludesToTheirStableFileIdentity) {
    const service::SourceMaterializationService renderer;
    auto input = make_type_materialization_input();
    input.file.id = "globals.index";
    input.file.relative_path = "globals.h";
    input.file.members = {
        core::GeneratedSourceFileMember{core::GeneratedSourceEntityKind::data_type, "type.player",
                                        core::GeneratedSourceEntityRole::declaration},
        core::GeneratedSourceFileMember{core::GeneratedSourceEntityKind::global, "global.counter",
                                        core::GeneratedSourceEntityRole::declaration}};
    input.globals = {core::GeneratedGlobalSymbol{
        "global.counter", "counter", "type.i32", "ram", 0x5000U, 4U, "game"}};
    const std::array primitive_type_ids{std::string{"type.i32"}};
    input.generated_source_files = {
        type_source_file("types.primitives", "types/builtins.h", primitive_type_ids, 2U)};
    core::GeneratedSourceFile shard;
    shard.id = "globals.shard.1";
    shard.relative_path = "globals/default_0001.h";
    shard.kind = core::GeneratedSourceFileKind::header;
    input.dependency_files = {shard};
    input.additional_include_file_ids = {shard.id};

    const auto result = renderer.materialize(input, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    ASSERT_EQ(result->files.size(), 2U);
    const auto declaration_file = std::ranges::find(result->files, input.file.relative_path,
                                                    &core::SourceMaterializedFile::relative_path);
    ASSERT_NE(declaration_file, result->files.end());
    EXPECT_NE(declaration_file->content.find("#include \"globals/default_0001.h\""), std::string::npos);
    const std::vector<core::SourceFileIdentity> expected_included_files{
        core::SourceFileIdentity{"globals.shard.1"}, core::SourceFileIdentity{"types.primitives"}};
    EXPECT_EQ(declaration_file->included_source_files, expected_included_files);
}

TEST(SourceMaterializationService, CarriesTypedOwnerChangesEvenWhenTheRenderedBytesDoNotChange) {
    const service::SourceMaterializationService renderer;
    auto input = make_type_materialization_input();
    const auto old_owner = renderer.materialize(input, {});
    ASSERT_TRUE(old_owner.has_value());
    ASSERT_EQ(old_owner->files.size(), 1U);

    input.source_identity = {"layout.types.player"};
    const auto new_owner = renderer.materialize(input, {});

    ASSERT_TRUE(new_owner.has_value());
    ASSERT_EQ(new_owner->files.size(), 1U);
    EXPECT_EQ(new_owner->files.front().content_digest, old_owner->files.front().content_digest);
    EXPECT_EQ(new_owner->files.front().source_identity,
              (core::SourceFileIdentity{"layout.types.player"}));
}

} // namespace
} // namespace recode::services::source_materialization::tests
