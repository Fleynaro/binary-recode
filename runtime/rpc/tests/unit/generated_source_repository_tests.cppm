// Module purpose: Covers source-mutation serialization, generated artifact caching, stable paths, reconciliation, and filesystem errors.
// It keeps repository lifecycle and filesystem failure cases separate from generated declaration rendering.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests.generated_source_repository;

import recode.runtime.rpc.tests;
import recode.runtime.rpc.service.source.generated_global_symbol;
import recode.services.source_materialization;
import recode.runtime.storage.cache_budget;
import std;

namespace recode::runtime::rpc::tests {
namespace protocol = recode::runtime::rpc::protocol;
namespace core = recode::core;
namespace source = recode::runtime::rpc::service::source;
namespace materialization = recode::services::source_materialization;
namespace debugger_dto = recode::runtime::rpc::debugger::dto;
namespace debugger_model = recode::core::debugger;
namespace http = recode::runtime::rpc::http;
namespace rpc_service = recode::runtime::rpc::service;
namespace storage = recode::runtime::storage;

namespace {

/// Verifies source change values preserve path order, wire field names, and an optional canonical revision.
TEST(RuntimeRpcArtifactChangeSet, SerializesExistingSourceMutationFields) {
    source::ArtifactChangeSet changes;
    changes.changed_files = {"types/example.h", "functions/FUN_1000/FUN_1000.cpp"};
    changes.removed_files = {"functions/FUN_2000/FUN_2000.cpp"};
    changes.invalidated_files = {"types/example.h"};
    changes.source_version = 42;
    changes.revision = 41;

    EXPECT_EQ(changes.to_json().stringify(),
              "{\"changedFiles\":[\"types/example.h\",\"functions/FUN_1000/FUN_1000.cpp\"],"
              "\"invalidatedFiles\":[\"types/example.h\"],\"removedFiles\":[\"functions/FUN_2000/FUN_2000.cpp\"],"
              "\"revision\":41,\"sourceVersion\":42}");
}

/// Verifies repository cache hits reuse immutable artifacts and function invalidation preserves neighboring IDs.
TEST(RuntimeRpcGeneratedSourceRepository, CachesArtifactsAndInvalidatesOneFunction) {
    source::GeneratedSourceRepository repository;
    int factory_calls = 0;
    const auto first = repository.get_or_create_artifact("FUN_1000:7", [&] {
        ++factory_calls;
        source::GeneratedFunctionArtifact artifact;
        artifact.source = "int first();";
        return artifact;
    });
    const auto cached = repository.get_or_create_artifact("FUN_1000:7", [&] {
        ++factory_calls;
        return source::GeneratedFunctionArtifact{};
    });
    static_cast<void>(repository.get_or_create_artifact("FUN_10000:7", [&] {
        ++factory_calls;
        return source::GeneratedFunctionArtifact{};
    }));

    EXPECT_EQ(factory_calls, 2);
    EXPECT_EQ(first.get(), cached.get());
    EXPECT_EQ(first->source, "int first();");

    repository.invalidate_function("FUN_1000");

    EXPECT_FALSE(repository.contains_artifact("FUN_1000:7"));
    EXPECT_TRUE(repository.contains_artifact("FUN_10000:7"));
}

/// Verifies global declarations can be recovered from the bounded artifact LRU when the retained inventory is stale.
TEST(RuntimeRpcGeneratedSourceRepository, RecoversGlobalsFromBoundedArtifactCache) {
    source::GeneratedSourceRepository repository;
    const core::GeneratedGlobalSymbol stale_only_symbol{"global.ram.0x2000", "later_global", "type.uint4", "ram",
                                                          0x2000U, 4U};
    const auto artifact = repository.get_or_create_artifact("FUN_2000:source", [&] {
        source::GeneratedFunctionArtifact value;
        value.globals.push_back(stale_only_symbol);
        return value;
    });
    ASSERT_TRUE(artifact);

    std::map<std::string, core::GeneratedGlobalSymbol> incomplete_inventory;
    incomplete_inventory.emplace(
        "global.ram.0x1000",
        core::GeneratedGlobalSymbol{"global.ram.0x1000", "existing_global", "type.uint4", "ram", 0x1000U, 4U});
    repository.set_generated_global_symbols(std::move(incomplete_inventory));

    const auto recovered = repository.find_cached_global_symbol(stale_only_symbol.id);
    ASSERT_TRUE(recovered);
    EXPECT_EQ(recovered->name, stale_only_symbol.name);
    EXPECT_EQ(recovered->type_id, stale_only_symbol.type_id);

    const auto merged = repository.collect_cached_global_symbols();
    ASSERT_EQ(merged.size(), 2U);
    EXPECT_TRUE(merged.contains(stale_only_symbol.id));
    EXPECT_TRUE(merged.contains("global.ram.0x1000"));

    repository.set_generated_global_symbols(merged);
    const auto repaired = repository.generated_global_symbols();
    ASSERT_TRUE(repaired);
    EXPECT_TRUE(repaired->symbols.contains(stale_only_symbol.id));
}

/// Verifies trigram-only search covers the observed GTA5 global inventory inside the explicit shared-cache budget.
TEST(RuntimeRpcGeneratedSourceRepository, BuildsBoundedTrigramIndexForMigrationScaleGlobals) {
    constexpr std::size_t symbol_count{44'168U};
    storage::CacheBudgetLimits limits;
    limits.total_resident_bytes = 128U * 1024U * 1024U;
    limits.interactive_reserve_bytes = 0U;
    limits.bounded_transient_reserve_bytes = 0U;
    const auto global_category = static_cast<std::size_t>(storage::CacheCategory::generated_global_symbols);
    limits.category_limits[global_category].resident_bytes = 64U * 1024U * 1024U;
    auto manager = std::make_shared<storage::CacheBudgetManager>(limits);
    source::GeneratedSourceRepository repository{manager};
    std::map<std::string, core::GeneratedGlobalSymbol> symbols;
    for (std::size_t index{}; index < symbol_count; ++index) {
        const auto address = 0x140000000ULL + static_cast<std::uint64_t>(index * 16U);
        auto id = "global.ram.0x" + std::format("{:X}", address);
        auto name = "player_" + std::to_string(index) + "_entity_from_generated_source";
        symbols.emplace(id, core::GeneratedGlobalSymbol{id, std::move(name), "type.uint4", "ram", address, 4U});
    }

    repository.set_generated_global_symbols(std::move(symbols));
    const auto snapshot = repository.generated_global_symbols();
    ASSERT_TRUE(snapshot);
    EXPECT_TRUE(snapshot->search_index_complete);
    EXPECT_LE(snapshot->search_index_resident_bytes(), snapshot->maximum_search_index_bytes);
    const auto text_candidates = snapshot->search_candidates("player");
    ASSERT_TRUE(text_candidates);
    EXPECT_EQ(text_candidates->size(), symbol_count);
    const auto short_candidates = snapshot->search_candidates("p");
    ASSERT_TRUE(short_candidates);
    EXPECT_EQ(short_candidates->size(), symbol_count);
    EXPECT_LE(manager->snapshot().by_category[global_category].resident_bytes, 64U * 1024U * 1024U);
}

/// Verifies cache pressure discards only the optional search index and keeps the canonical global inventory usable.
TEST(RuntimeRpcGeneratedSourceRepository, RetainsGlobalSymbolsWhenSearchIndexCannotFitItsCacheCategory) {
    storage::CacheBudgetLimits limits;
    limits.total_resident_bytes = 1024U * 1024U;
    limits.interactive_reserve_bytes = 0U;
    limits.bounded_transient_reserve_bytes = 0U;
    const auto global_category = static_cast<std::size_t>(storage::CacheCategory::generated_global_symbols);
    limits.category_limits[global_category].resident_bytes = 8U * 1024U;
    auto manager = std::make_shared<storage::CacheBudgetManager>(limits);
    source::GeneratedSourceRepository repository{manager};
    std::map<std::string, core::GeneratedGlobalSymbol> symbols;
    for (std::size_t index{}; index < 8U; ++index) {
        std::string name;
        name.reserve(96U);
        for (std::size_t offset{}; offset < 96U; ++offset)
            name.push_back(static_cast<char>('!' + ((offset * 37U + index * 11U) % 90U)));
        const auto id = "global.ram." + std::to_string(index);
        symbols.emplace(id, core::GeneratedGlobalSymbol{id, std::move(name), "type.uint4", "ram", index * 16U,
                                                           4U});
    }

    EXPECT_NO_THROW(repository.set_generated_global_symbols(std::move(symbols)));
    const auto snapshot = repository.generated_global_symbols();
    ASSERT_TRUE(snapshot);
    EXPECT_FALSE(snapshot->search_index_complete);
    EXPECT_EQ(snapshot->symbols.size(), 8U);
    EXPECT_FALSE(snapshot->search_candidates("bounded"));
    EXPECT_LE(manager->snapshot().by_category[global_category].resident_bytes, 8U * 1024U);
}

/// Verifies concurrent report readers can publish independent immutable artifacts through one bounded repository.
TEST(RuntimeRpcGeneratedSourceRepository, PublishesIndependentArtifactsConcurrently) {
    source::GeneratedSourceRepository repository;
    constexpr std::size_t worker_count{8U};
    std::barrier start_barrier{static_cast<std::ptrdiff_t>(worker_count)};
    std::vector<source::GeneratedArtifactHandle> artifacts(worker_count);
    std::vector<std::jthread> workers;
    workers.reserve(worker_count);
    for (std::size_t index = 0U; index < worker_count; ++index) {
        workers.emplace_back([&, index] {
            start_barrier.arrive_and_wait();
            const auto key = "FUN_" + std::to_string(index) + ":1";
            artifacts[index] = repository.get_or_create_artifact(key, [index] {
                source::GeneratedFunctionArtifact artifact;
                artifact.source = "int report_" + std::to_string(index) + "();";
                return artifact;
            });
        });
    }
    for (auto& worker : workers)
        worker.join();

    for (std::size_t index = 0U; index < worker_count; ++index) {
        ASSERT_TRUE(artifacts[index]);
        EXPECT_EQ(artifacts[index]->source, "int report_" + std::to_string(index) + "();");
        EXPECT_TRUE(repository.contains_artifact("FUN_" + std::to_string(index) + ":1"));
    }
}

/// Verifies pressure refuses unaccounted retention, while pinned handles survive explicit invalidation and later eviction.
TEST(RuntimeRpcGeneratedSourceRepository, KeepsPinnedArtifactsChargedAcrossPressureAndInvalidation) {
    storage::CacheBudgetLimits limits;
    limits.total_resident_bytes = 1024U * 1024U;
    limits.interactive_reserve_bytes = 0U;
    limits.bounded_transient_reserve_bytes = 0U;
    const auto generated_category = static_cast<std::size_t>(storage::CacheCategory::generated_artifacts);
    limits.category_limits[generated_category].resident_bytes = 1024U * 1024U;
    auto manager = std::make_shared<storage::CacheBudgetManager>(limits);
    source::GeneratedSourceRepository repository{manager};

    /// Produces a bounded test artifact whose source alone nearly fills the small injected cache budget.
    const auto make_large_artifact = [](char fill) {
        source::GeneratedFunctionArtifact artifact;
        artifact.source.assign(600U * 1024U, fill);
        return artifact;
    };
    auto first = repository.get_or_create_artifact("FUN_1000:1", [&] { return make_large_artifact('a'); });
    ASSERT_TRUE(first);
    EXPECT_THROW(static_cast<void>(repository.get_or_create_artifact(
                     "FUN_2000:1", [&] { return make_large_artifact('b'); })),
                 std::exception);
    EXPECT_EQ(first->source.front(), 'a');
    EXPECT_EQ(manager->snapshot().by_category[generated_category].resident_bytes,
              first->source.capacity() + first->high_pcode.capacity() + sizeof(*first) + 512U);

    first.reset();
    auto second = repository.get_or_create_artifact("FUN_2000:1", [&] { return make_large_artifact('b'); });
    ASSERT_TRUE(second);
    EXPECT_FALSE(repository.contains_artifact("FUN_1000:1"));
    EXPECT_TRUE(repository.contains_artifact("FUN_2000:1"));
    repository.invalidate_function("FUN_2000");
    EXPECT_FALSE(repository.contains_artifact("FUN_2000:1"));
    EXPECT_EQ(second->source.front(), 'b');
    EXPECT_GT(manager->snapshot().by_category[generated_category].resident_bytes, 0U);

    second.reset();
    EXPECT_EQ(manager->snapshot().total.resident_bytes, 0U);
}

/// Verifies generated cache saturation falls back to an accounted non-retained artifact lease.
TEST(RuntimeRpcGeneratedSourceRepository, PublishesArtifactsTransientlyWhenInteractiveCacheIsFull) {
    storage::CacheBudgetLimits limits;
    limits.total_resident_bytes = 2U * 1024U * 1024U;
    limits.interactive_reserve_bytes = 0U;
    limits.bounded_transient_reserve_bytes = 512U * 1024U;
    const auto generated_category = static_cast<std::size_t>(storage::CacheCategory::generated_artifacts);
    const auto transient_generated_category =
        static_cast<std::size_t>(storage::CacheCategory::transient_generated_artifacts);
    const auto listing_category = static_cast<std::size_t>(storage::CacheCategory::listing_chunks);
    limits.category_limits[generated_category].resident_bytes = 600U * 1024U;
    limits.category_limits[transient_generated_category].resident_bytes = 512U * 1024U;
    limits.category_limits[listing_category].resident_bytes = 2U * 1024U * 1024U;
    auto manager = std::make_shared<storage::CacheBudgetManager>(limits);
    source::GeneratedSourceRepository repository{manager};

    auto generated_pressure = manager->try_reserve(
        storage::CacheCategory::generated_artifacts, {600U * 1024U, 0U, 0U},
        storage::CacheAccessPattern::bounded_transient);
    ASSERT_TRUE(generated_pressure);
    auto listing_pressure = manager->try_reserve(
        storage::CacheCategory::listing_chunks, {900U * 1024U, 0U, 0U},
        storage::CacheAccessPattern::interactive);
    ASSERT_TRUE(listing_pressure);
    source::GeneratedArtifactHandle artifact;
    EXPECT_NO_THROW(artifact = repository.get_or_create_artifact("FUN_PRESSURE:1", [] {
        source::GeneratedFunctionArtifact value;
        value.source.assign(400U * 1024U, 'x');
        return value;
    }));
    ASSERT_TRUE(artifact);
    EXPECT_FALSE(repository.contains_artifact("FUN_PRESSURE:1"))
        << "A one-shot transient artifact must not occupy the retained source LRU";
    EXPECT_EQ(manager->snapshot().by_category[generated_category].resident_bytes, 600U * 1024U);
    EXPECT_EQ(manager->snapshot().by_category[transient_generated_category].resident_bytes,
              artifact->source.capacity() + artifact->high_pcode.capacity() + sizeof(*artifact) + 512U);
    EXPECT_LE(manager->snapshot().total.resident_bytes, limits.total_resident_bytes);

    artifact.reset();
    EXPECT_EQ(manager->snapshot().by_category[transient_generated_category].resident_bytes, 0U);
    listing_pressure->reset();
    generated_pressure->reset();
    EXPECT_EQ(manager->snapshot().total.resident_bytes, 0U);
}

/// Verifies an artifact larger than the retained-cache cap can publish through the separately bounded transient pool.
TEST(RuntimeRpcGeneratedSourceRepository, PublishesOversizedArtifactsTransientlyWithinItsDedicatedLimit) {
    storage::CacheBudgetLimits limits;
    limits.total_resident_bytes = 2U * 1024U * 1024U;
    limits.interactive_reserve_bytes = 0U;
    limits.bounded_transient_reserve_bytes = 256U * 1024U;
    const auto generated_category = static_cast<std::size_t>(storage::CacheCategory::generated_artifacts);
    const auto transient_generated_category =
        static_cast<std::size_t>(storage::CacheCategory::transient_generated_artifacts);
    limits.category_limits[generated_category].resident_bytes = 256U * 1024U;
    limits.category_limits[transient_generated_category].resident_bytes = 768U * 1024U;
    auto manager = std::make_shared<storage::CacheBudgetManager>(limits);
    source::GeneratedSourceRepository repository{manager};

    source::GeneratedArtifactHandle artifact;
    EXPECT_NO_THROW(artifact = repository.get_or_create_artifact("FUN_OVERSIZED:1", [] {
        source::GeneratedFunctionArtifact value;
        value.source.assign(400U * 1024U, 'x');
        return value;
    }));
    ASSERT_TRUE(artifact);
    EXPECT_FALSE(repository.contains_artifact("FUN_OVERSIZED:1"))
        << "An artifact beyond the retained-category cap must not enter the source LRU";
    EXPECT_EQ(manager->snapshot().by_category[generated_category].resident_bytes, 0U);
    EXPECT_EQ(manager->snapshot().by_category[transient_generated_category].resident_bytes,
              artifact->source.capacity() + artifact->high_pcode.capacity() + sizeof(*artifact) + 512U);

    artifact.reset();
    EXPECT_EQ(manager->snapshot().by_category[transient_generated_category].resident_bytes, 0U);
    EXPECT_EQ(manager->snapshot().total.resident_bytes, 0U);
}

/// Verifies a single artifact above both retained and transient category caps is rejected without an unaccounted lease.
TEST(RuntimeRpcGeneratedSourceRepository, RejectsArtifactsAboveTransientCategoryLimit) {
    storage::CacheBudgetLimits limits;
    limits.total_resident_bytes = 2U * 1024U * 1024U;
    limits.interactive_reserve_bytes = 0U;
    limits.bounded_transient_reserve_bytes = 0U;
    const auto generated_category = static_cast<std::size_t>(storage::CacheCategory::generated_artifacts);
    const auto transient_generated_category =
        static_cast<std::size_t>(storage::CacheCategory::transient_generated_artifacts);
    limits.category_limits[generated_category].resident_bytes = 256U * 1024U;
    limits.category_limits[transient_generated_category].resident_bytes = 768U * 1024U;
    auto manager = std::make_shared<storage::CacheBudgetManager>(limits);
    source::GeneratedSourceRepository repository{manager};

    EXPECT_THROW(static_cast<void>(repository.get_or_create_artifact("FUN_TOO_LARGE:1", [] {
                     source::GeneratedFunctionArtifact value;
                     value.source.assign(900U * 1024U, 'x');
                     return value;
                 })),
                 std::exception);
    EXPECT_EQ(manager->snapshot().total.resident_bytes, 0U);
}

/// Verifies global-symbol handles keep derived map storage charged after the repository clears its current view.
TEST(RuntimeRpcGeneratedSourceRepository, PinsGlobalSymbolsUntilEveryReaderReleasesTheSnapshot) {
    storage::CacheBudgetLimits limits;
    limits.total_resident_bytes = 1024U * 1024U;
    limits.interactive_reserve_bytes = 0U;
    limits.bounded_transient_reserve_bytes = 0U;
    auto manager = std::make_shared<storage::CacheBudgetManager>(limits);
    source::GeneratedSourceRepository repository{manager};
    std::map<std::string, core::GeneratedGlobalSymbol> symbols;
    symbols.emplace("global-1", core::GeneratedGlobalSymbol{
                                     .id = "global-1",
                                     .name = "current_global",
                                     .type_id = "u32",
                                     .space = "ram",
                                     .address = 0x1000U,
                                     .size = 4U});

    repository.set_generated_global_symbols(std::move(symbols));
    auto pinned = repository.generated_global_symbols();
    ASSERT_TRUE(pinned);
    ASSERT_TRUE(pinned->symbols.contains("global-1"));
    const auto retained_bytes = manager->snapshot().total.resident_bytes;
    EXPECT_GT(retained_bytes, 0U);

    repository.clear_generated_global_symbols();
    EXPECT_FALSE(repository.generated_global_symbols());
    EXPECT_EQ(manager->snapshot().total.resident_bytes, retained_bytes);
    EXPECT_EQ(pinned->symbols.at("global-1").name, "current_global");

    pinned.reset();
    EXPECT_EQ(manager->snapshot().total.resident_bytes, 0U);
}

/// Verifies generated paths depend on the entry address and accept normalized frontend document paths.
TEST(RuntimeRpcGeneratedSourceRepository, KeepsFunctionPathsStableAcrossDisplayNameChanges) {
    core::FunctionSnapshot function;
    function.key.entry = core::Address{core::AddressSpaceId{"ram"}, 0xABCDU};
    function.name = "renamed_display_name";

    EXPECT_EQ(source::GeneratedSourceRepository::function_source_name(function), "FUN_ABCD");
    EXPECT_EQ(source::GeneratedSourceRepository::function_source_relative_path(function, ".cpp").generic_string(),
              "functions/FUN_ABCD/FUN_ABCD.cpp");
    EXPECT_EQ(source::GeneratedSourceRepository::function_source_relative_path(function, ".cpp", 1000U).generic_string(),
              "functions/FUN_ABCD/FUN_ABCD.cpp");
    EXPECT_EQ(source::GeneratedSourceRepository::function_source_relative_path(function, ".cpp", 1001U).generic_string(),
              "functions/FUN_AB/FUN_ABCD/FUN_ABCD.cpp");
    EXPECT_TRUE(source::GeneratedSourceRepository::is_function_document_path(
        "C:\\project\\recode\\functions\\FUN_ABCD\\FUN_ABCD.cpp", function, ".cpp"));
    EXPECT_FALSE(source::GeneratedSourceRepository::is_function_document_path("functions/FUN_ABCD/FUN_ABCD.h", function,
                                                                              ".cpp"));
    const auto project_root = std::filesystem::temp_directory_path() / "recode-source-path-check";
    const auto function_path = project_root / "recode" / "functions" / "FUN_ABCD" / "FUN_ABCD.cpp";
    EXPECT_TRUE(source::GeneratedSourceRepository::is_function_document_path_shape(
        function_path.generic_string(), project_root.generic_string()));
    EXPECT_FALSE(source::GeneratedSourceRepository::is_function_document_path_shape(
        "types/pdb/Entity.h", project_root.generic_string()));
    EXPECT_EQ(source::GeneratedSourceRepository::function_source_relative_path(function, ".cpp", 1001U).generic_string(),
              "functions/FUN_AB/FUN_ABCD/FUN_ABCD.cpp");

#if defined(_WIN32)
    // VS Code's file URI conversion can lowercase the drive letter while the project root keeps its original spelling.
    auto lowercase_drive_root = project_root.generic_string();
    ASSERT_GE(lowercase_drive_root.size(), 2U);
    ASSERT_EQ(lowercase_drive_root[1], ':');
    lowercase_drive_root[0] = static_cast<char>(lowercase_drive_root[0] + ('a' - 'A'));
    EXPECT_TRUE(source::GeneratedSourceRepository::is_function_document_path_shape(
        lowercase_drive_root + "/recode/functions/FUN_AB/FUN_ABCD/FUN_ABCD.cpp", project_root.generic_string()));
    EXPECT_EQ(source::GeneratedSourceRepository::generated_source_relative_path(
                  lowercase_drive_root + "/recode/types/pdb/Entity.h", project_root.generic_string()),
              std::optional<std::string>{"types/pdb/Entity.h"});
    EXPECT_TRUE(source::GeneratedSourceRepository::is_global_header_path(
        lowercase_drive_root + "/recode/globals/default.h", project_root.generic_string()));
#endif

    const auto global_header =
        project_root / "recode" / source::GeneratedSourceRepository::global_header_relative_path();
    EXPECT_EQ(source::GeneratedSourceRepository::global_header_relative_path().generic_string(), "globals/default.h");
    EXPECT_TRUE(
        source::GeneratedSourceRepository::is_global_header_path("globals/default.h", project_root.generic_string()));
    EXPECT_TRUE(source::GeneratedSourceRepository::is_global_header_path(global_header.generic_string(),
                                                                         project_root.generic_string()));
    auto windows_global_header = global_header.generic_string();
    std::ranges::replace(windows_global_header, '/', '\\');
    EXPECT_TRUE(
        source::GeneratedSourceRepository::is_global_header_path(windows_global_header, project_root.generic_string()));
    const auto type_header = project_root / "recode" / "types" / "pdb" / "Entity.h";
    EXPECT_EQ(source::GeneratedSourceRepository::generated_source_relative_path(type_header.generic_string(),
                                                                           project_root.generic_string()),
              std::optional<std::string>{"types/pdb/Entity.h"});
    auto windows_type_header = type_header.generic_string();
    std::ranges::replace(windows_type_header, '/', '\\');
    EXPECT_EQ(source::GeneratedSourceRepository::generated_source_relative_path(windows_type_header,
                                                                           project_root.generic_string()),
              std::optional<std::string>{"types/pdb/Entity.h"});
    EXPECT_FALSE(source::GeneratedSourceRepository::generated_source_relative_path("types/../outside.h",
                                                                              project_root.generic_string()));
    EXPECT_EQ(source::GeneratedSourceRepository::generated_source_relative_path(
                  "classes/Ped/Ped.h", project_root.generic_string()),
              std::optional<std::string>{"classes/Ped/Ped.h"});
    EXPECT_EQ(source::GeneratedSourceRepository::generated_source_relative_path(
                  "recode/classes/Ped/Ped.h", project_root.generic_string()),
              std::optional<std::string>{"classes/Ped/Ped.h"});
    EXPECT_EQ(source::GeneratedSourceRepository::generated_source_relative_path(
                  (project_root / "recode" / "classes" / "Ped" / "Ped.h").generic_string(),
                  project_root.generic_string()),
              std::optional<std::string>{"classes/Ped/Ped.h"});
    EXPECT_FALSE(source::GeneratedSourceRepository::generated_source_relative_path(
        "classes/../outside.h", project_root.generic_string()));
    EXPECT_FALSE(source::GeneratedSourceRepository::generated_source_relative_path(
        (project_root / "outside.h").generic_string(), project_root.generic_string()));
}

/// Verifies Ghidra's sanitized `KERNEL32_DLL` namespace still maps to the conventional per-library include name.
TEST(RuntimeRpcGeneratedSourceRepository, UsesDllIdentityAsPerLibraryHeaderName) {
    core::FunctionSnapshot imported;
    imported.external = true;
    imported.name = "WriteFile";
    imported.namespace_name = "KERNEL32_DLL";
    EXPECT_EQ(source::GeneratedSourceRepository::imported_library_header_relative_path(imported).generic_string(),
              "types/libs/kernel32.h");

    imported.namespace_name = "WS2_32_DLL::Nested";
    EXPECT_EQ(source::GeneratedSourceRepository::imported_library_header_relative_path(imported).generic_string(),
              "types/libs/ws2_32.h");
}

/// Verifies default global declarations use stable shard paths and normalized location lookup.
TEST(RuntimeRpcGeneratedSourceRepository, GlobalShardsHaveStablePathsAndIndices) {
    EXPECT_EQ(source::GeneratedSourceRepository::default_global_file_member_limit, 1000U);
    EXPECT_EQ(source::GeneratedSourceRepository::global_shard_relative_path(0U).generic_string(),
              "globals/default.h");
    EXPECT_EQ(source::GeneratedSourceRepository::global_shard_relative_path(1U).generic_string(),
              "globals/default_0001.h");
    EXPECT_EQ(source::GeneratedSourceRepository::global_shard_index_from_path("recode/globals/default.h", ""),
              std::optional<std::size_t>{0U});
    EXPECT_EQ(source::GeneratedSourceRepository::global_shard_index_from_path("globals/default_0027.h", ""),
              std::optional<std::size_t>{27U});
    EXPECT_EQ(source::GeneratedSourceRepository::global_shard_index_from_path(
                  "globals/pdata/engine/Player/default.h", ""),
              std::optional<std::size_t>{0U});
    EXPECT_EQ(source::GeneratedSourceRepository::global_shard_index_from_path(
                  "globals/data/engine/Player/default_0027.h", ""),
              std::optional<std::size_t>{27U});
    EXPECT_FALSE(source::GeneratedSourceRepository::is_global_header_path(
        "globals/pdata/engine/Player/default.h", ""));
    EXPECT_FALSE(source::GeneratedSourceRepository::global_shard_index_from_path("globals/default.h.bak", ""));
}

/// Verifies the source-materialization policy fills the latest partial shard before appending a new one.
TEST(RuntimeRpcGlobalShardPlanner, AppendsNewGlobalsToTheNextShardAfterOneThousandMembers) {
    std::vector<core::GeneratedGlobalSymbol> symbols;
    symbols.reserve(1002U);
    for (std::size_t index{}; index < 1002U; ++index)
        symbols.push_back({"global." + std::to_string(index), "global", {}, "ram", index, 4U, {}});
    materialization::SourceMaterializationService service;
    const auto plan = service.plan_global_source_shards({
        .candidate_count = symbols.size(),
        .visit_candidates = [&symbols](const auto& visit) {
            for (const auto& symbol : symbols)
                visit(symbol);
        },
        .existing_member_counts = {{0U, 999U}},
    });
    ASSERT_TRUE(plan.has_value());
    ASSERT_EQ(plan->assignments.size(), 1002U);
    EXPECT_EQ(plan->assignments.front().symbol, &symbols.front());
    EXPECT_EQ(plan->assignments.front().shard_index, 0U);
    EXPECT_EQ(plan->assignments[1U].shard_index, 1U);
    EXPECT_EQ(plan->assignments[1001U].shard_index, 2U);
    EXPECT_EQ(std::ranges::count(plan->assignments, 0U, &core::SourceMaterializationGlobalShardAssignment::shard_index),
              1U);
    EXPECT_EQ(std::ranges::count(plan->assignments, 1U, &core::SourceMaterializationGlobalShardAssignment::shard_index),
              1000U);
    EXPECT_EQ(std::ranges::count(plan->assignments, 2U, &core::SourceMaterializationGlobalShardAssignment::shard_index),
              1U);

    const auto first_file = service.plan_global_source_shards({
        .candidate_count = symbols.size(),
        .visit_candidates = [&symbols](const auto& visit) {
            for (const auto& symbol : symbols)
                visit(symbol);
        },
        .maximum_candidates = 1100U,
    });
    ASSERT_TRUE(first_file.has_value());
    ASSERT_EQ(first_file->assignments.size(), 1002U);
    EXPECT_EQ(std::ranges::count(first_file->assignments, 0U,
                                 &core::SourceMaterializationGlobalShardAssignment::shard_index),
              1000U);
    EXPECT_EQ(first_file->assignments.back().shard_index, 1U);
}

/// Verifies source-tree reconciliation removes stale generated files and preserves active paths.
TEST(RuntimeRpcGeneratedSourceRepository, RemovesOnlyStaleFilesAndKeepsActivePaths) {
    const auto root =
        std::filesystem::temp_directory_path() /
        ("recode-source-reconcile-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto generated_root = root / "recode";
    const auto stale_path = generated_root / "functions" / "FUN_STALE" / "FUN_STALE.cpp";
    const auto active_path = generated_root / "functions" / "FUN_ACTIVE" / "FUN_ACTIVE.cpp";
    const auto editable_path = generated_root / "functions" / "FUN_ACTIVE" / "build" / "FUN_ACTIVE.cpp";
    std::error_code error;
    source::GeneratedSourceRepository::write_generated(stale_path, "int stale();\n", error);
    ASSERT_FALSE(error) << error.message();
    source::GeneratedSourceRepository::write_generated(active_path, "int active();\n", error);
    ASSERT_FALSE(error) << error.message();
    std::filesystem::create_directories(editable_path.parent_path(), error);
    ASSERT_FALSE(error) << error.message();
    {
        std::ofstream editable(editable_path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(editable);
        editable << "int user_edited_function() { return 7; }\n";
    }

    constexpr std::array<std::string_view, 1> extensions{".cpp"};
    constexpr std::array<std::string_view, 1> excluded_directories{"build"};
    const std::set<std::string> active_paths{"functions/FUN_ACTIVE/FUN_ACTIVE.cpp"};
    const auto removed = source::GeneratedSourceRepository::remove_stale_files(
        generated_root, generated_root / "functions", extensions, active_paths, true, excluded_directories);

    EXPECT_EQ(removed, (std::vector<std::string>{"functions/FUN_STALE/FUN_STALE.cpp"}));
    EXPECT_FALSE(std::filesystem::exists(stale_path));
    EXPECT_TRUE(std::filesystem::exists(active_path));
    EXPECT_TRUE(std::filesystem::exists(editable_path))
        << "Source-tree reconciliation must preserve user-owned editable build output.";
    const auto cleanup_error = source::GeneratedSourceRepository::remove_generated_root(root.string());
    EXPECT_FALSE(cleanup_error.has_value()) << cleanup_error.value_or("");
    std::filesystem::remove_all(root, error);
    EXPECT_FALSE(error) << error.message();
}

/// Verifies published contents and permissions, skips identical bytes without opening a temporary file, and reports
/// write, directory, and publication failures.
TEST(RuntimeRpcGeneratedSourceRepository, PublishesFilesAndReportsFilesystemFailures) {
    const auto root =
        std::filesystem::temp_directory_path() /
        ("recode-generated-source-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code error;
    std::filesystem::create_directories(root, error);
    ASSERT_FALSE(error);

    const auto path = root / "recode" / "functions" / "sample.cpp";
    source::GeneratedSourceRepository::write_generated(path, "int sample() { return 7; }\n", error);
    ASSERT_FALSE(error);
    std::ifstream input(path, std::ios::binary);
    ASSERT_TRUE(input);
    const std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    input.close();
    EXPECT_EQ(contents, "int sample() { return 7; }\n");
    EXPECT_EQ(std::filesystem::status(path, error).permissions() & std::filesystem::perms::owner_write,
              std::filesystem::perms::none);
    ASSERT_FALSE(error);

    const auto blocked_temporary_directory = path.string() + ".tmp";
    std::filesystem::create_directory(blocked_temporary_directory, error);
    ASSERT_FALSE(error);
    source::GeneratedSourceRepository::write_generated(path, "int sample() { return 7; }\n", error);
    EXPECT_FALSE(error) << error.message();
    EXPECT_TRUE(std::filesystem::is_directory(blocked_temporary_directory));
    EXPECT_EQ(std::filesystem::status(path, error).permissions() & std::filesystem::perms::owner_write,
              std::filesystem::perms::none);
    ASSERT_FALSE(error);
    std::filesystem::remove(blocked_temporary_directory, error);
    ASSERT_FALSE(error);

    source::GeneratedSourceRepository::write_generated(path, "int sample() { return 8; }\n", error);
    ASSERT_FALSE(error) << error.message();
    std::ifstream updated_input(path, std::ios::binary);
    ASSERT_TRUE(updated_input);
    const std::string updated_contents{std::istreambuf_iterator<char>{updated_input},
                                       std::istreambuf_iterator<char>()};
    EXPECT_EQ(updated_contents, "int sample() { return 8; }\n");
    updated_input.close();

    source::GeneratedSourceRepository::make_generated_writable(path, error);
    ASSERT_FALSE(error);
    EXPECT_EQ(std::filesystem::status(path, error).permissions() & std::filesystem::perms::owner_write,
              std::filesystem::perms::owner_write);
    ASSERT_FALSE(error);
    source::GeneratedSourceRepository::make_generated_readonly(path, error);
    ASSERT_FALSE(error);

    const auto write_failure_target = root / "write-failure.cpp";
    std::filesystem::create_directory(write_failure_target.string() + ".tmp", error);
    ASSERT_FALSE(error);
    try {
        source::GeneratedSourceRepository::write_generated(write_failure_target, "source", error);
        FAIL() << "an existing temporary directory must prevent opening the generated file stream";
    } catch (const RpcError& exception) {
        EXPECT_EQ(exception.code(), -32001);
        EXPECT_NE(std::string_view{exception.what()}.find("Unable to write generated source:"), std::string_view::npos);
    }

    const auto blocker = root / "file-blocker";
    {
        std::ofstream output(blocker, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(output);
        output << "not a directory";
    }
    try {
        source::GeneratedSourceRepository::write_generated(blocker / "child.cpp", "", error);
        FAIL() << "a regular-file parent must prevent generated-source directory creation";
    } catch (const RpcError& exception) {
        EXPECT_EQ(exception.code(), -32001);
        EXPECT_NE(std::string_view{exception.what()}.find("Unable to create generated source directory:"),
                  std::string_view::npos);
    }
    EXPECT_FALSE(std::filesystem::exists(blocker / "child.cpp"));

    const auto publish_failure_target = root / "publish-failure.cpp";
    const auto retained_file = publish_failure_target / "existing.txt";
    std::filesystem::create_directories(publish_failure_target, error);
    ASSERT_FALSE(error);
    {
        std::ofstream output(retained_file, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(output);
        output << "retain existing content";
    }
    try {
        source::GeneratedSourceRepository::write_generated(publish_failure_target, "replacement", error);
        FAIL() << "a nonempty destination directory must prevent publishing over it";
    } catch (const RpcError& exception) {
        EXPECT_EQ(exception.code(), -32001);
        EXPECT_NE(std::string_view{exception.what()}.find("Unable to publish generated source:"),
                  std::string_view::npos);
    }
    EXPECT_TRUE(std::filesystem::exists(retained_file));
    EXPECT_FALSE(std::filesystem::exists(publish_failure_target.string() + ".tmp"));

    const auto cleanup_error = source::GeneratedSourceRepository::remove_generated_root(root.string());
    ASSERT_FALSE(cleanup_error.has_value()) << cleanup_error.value_or("");
    EXPECT_FALSE(std::filesystem::exists(root / "recode"));
    std::filesystem::remove_all(root, error);
    EXPECT_FALSE(error) << error.message();
}

/// Verifies streamed publication keeps only fixed-size comparison buffers and preserves the old artifact on failure.
TEST(RuntimeRpcGeneratedSourceRepository, PublishesGeneratedFilesFromABoundedStream) {
    const auto root = std::filesystem::temp_directory_path() /
                      ("recode-generated-stream-" +
                       std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto path = root / "recode" / "asm" / "rdata.asm";
    constexpr std::string_view first{"OPTION CASEMAP:NONE\n.data\n"};
    constexpr std::string_view second{"DB 1024 DUP (0h)\nEND\n"};
    std::error_code error;

    source::GeneratedSourceRepository::write_generated_stream(
        path,
        [&](std::ostream& output) {
            output.write(first.data(), static_cast<std::streamsize>(first.size()));
            output.write(second.data(), static_cast<std::streamsize>(second.size()));
        },
        error);
    ASSERT_FALSE(error) << error.message();
    {
        std::ifstream input(path, std::ios::binary);
        ASSERT_TRUE(input);
        const std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
        EXPECT_EQ(contents, std::string{first} + std::string{second});
    }

    // Identical large-file candidates take the fixed-buffer compare path and retain the generated-readonly mode.
    source::GeneratedSourceRepository::write_generated_stream(
        path,
        [&](std::ostream& output) {
            output.write(first.data(), static_cast<std::streamsize>(first.size()));
            output.write(second.data(), static_cast<std::streamsize>(second.size()));
        },
        error);
    ASSERT_FALSE(error) << error.message();
    EXPECT_EQ(std::filesystem::status(path, error).permissions() & std::filesystem::perms::owner_write,
              std::filesystem::perms::none);
    ASSERT_FALSE(error) << error.message();

    try {
        source::GeneratedSourceRepository::write_generated_stream(
            path, [](std::ostream& output) {
                output << "partial candidate";
                throw RpcError{-32001, "intentional stream failure"};
            },
            error);
        FAIL() << "a failed stream producer must abort publication";
    } catch (const RpcError& exception) {
        EXPECT_EQ(exception.code(), -32001);
    }
    EXPECT_FALSE(std::filesystem::exists(path.string() + ".tmp"));
    {
        std::ifstream input(path, std::ios::binary);
        ASSERT_TRUE(input);
        const std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
        EXPECT_EQ(contents, std::string{first} + std::string{second});
    }
    const auto cleanup_error = source::GeneratedSourceRepository::remove_generated_root(root.string());
    EXPECT_FALSE(cleanup_error.has_value()) << cleanup_error.value_or("");
    std::filesystem::remove_all(root, error);
    EXPECT_FALSE(error) << error.message();
}
} // namespace
} // namespace recode::runtime::rpc::tests
