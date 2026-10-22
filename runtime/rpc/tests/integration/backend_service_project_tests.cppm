// Module purpose: Covers project readiness, lifecycle, event history, and closed-project snapshots.
// Most cases exercise the shared real-PE fixture; lifecycle coverage owns a local service so its initial-state checks
// stay independent of registration order and analysis performed by other modules.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.project_integration_tests;

import recode.runtime.rpc.backend_service.integration_tests;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.runtime.rpc.service.runtime_patch;
import recode.runtime.rpc.service.source.function_artifact_builder;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.rpc.tests.pdb_symbol_resolver;
import recode.core;
import recode.core.debugger;
import recode.core.pcode_opcode;
import recode.observability.telemetry;
import recode.patch;
import recode.patch.snapshot_test_runtime;
import recode.test_report_snapshots;
import std;

namespace recode::runtime::rpc::tests {
namespace telemetry = recode::observability::telemetry;
namespace {
/// Opens a temporary project with the integration PE but without fixture opt-in to prove filenames never enable test data.
/// The type-file list and source manifest assertions protect ordinary onboarding from test headers and function files.
TEST_F(BackendServiceIntegrationTest, OrdinaryProjectInitializationDoesNotSeedFixtureTypesOrFunctions) {
    const auto project_root =
        std::filesystem::temp_directory_path() /
        ("recode-runtime-rpc-ordinary-project-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService ordinary_service;
    const auto created = ordinary_service.handle(
        "project/create", object({{"project", object({{"id", "rpc-ordinary-project"},
                                                      {"name", "Ordinary user project"},
                                                      {"rootPath", project_root.string()},
                                                      {"binaryPath", fixture_path_.string()},
                                                      {"architecture", "x86-64"},
                                                      {"compiler", "windows-msvc"},
                                                      {"analysisComplete", false}})}}));
    ASSERT_EQ(created.at("state").string(), "open");

    const auto type_files = ordinary_service.handle("type/file/list", object({}));
    ASSERT_EQ(type_files.array().size(), 1U) << type_files.stringify();
    EXPECT_EQ(type_files.array().front().at("relativePath").string(), "types/primitives.h");

    const auto generated = ordinary_service.handle("source/tree", object({}));
    for (const auto& file : generated.at("files").array()) {
        const auto& relative_path = file.at("relativePath").string();
        EXPECT_NE(relative_path, "types/player.h") << generated.stringify();
        EXPECT_NE(relative_path, "types/test_analyzers_integration.h") << generated.stringify();
        EXPECT_NE(file.at("kind").string(), "function-source") << generated.stringify();
    }
}

/// Supplies an unknown fixture profile to a temporary project and verifies validation rejects it before opening state.
/// The invalid-parameter assertion prevents typoed profile values from silently selecting fixture behavior.
TEST_F(BackendServiceIntegrationTest, ProjectCreateRejectsUnknownFixtureProfile) {
    const auto project_root =
        std::filesystem::temp_directory_path() /
        ("recode-runtime-rpc-invalid-fixture-profile-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService invalid_service;
    expect_rpc_error(
        [&] {
            return invalid_service.handle(
                "project/create", object({{"project", object({{"id", "rpc-invalid-fixture-profile"},
                                                              {"name", "Invalid fixture profile"},
                                                              {"rootPath", project_root.string()},
                                                              {"binaryPath", fixture_path_.string()},
                                                              {"architecture", "x86-64"},
                                                              {"compiler", "windows-msvc"},
                                                              {"fixtureProfile", "unknown-fixture"}})}}));
        },
        -32602, "fixtureProfile");
}

/// Imports the real Ghidra archive and proves its source families remain durable, compact, and searchable after commit.
/// Exact counts and native type-file queries guard type visibility; source assertions compare saved parameter names and
/// direct tail-call behavior with the native-function reports after the compact snapshot is projected.
TEST_F(BackendServiceIntegrationTest, ProjectMigrationImportsTheGhidraGzfArchive) {
    const auto project_root =
        std::filesystem::temp_directory_path() /
        ("recode-runtime-rpc-gzf-import-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService migration_service;
    telemetry::DiagnosticCaptureScope migration_logs;
    telemetry::SpanCaptureScope migration_spans;

    const auto catalog = migration_service.handle("project/migrationFormats", object({}));
    ASSERT_EQ(catalog.at("formats").array().size(), 1U) << catalog.stringify();
    EXPECT_EQ(catalog.at("formats").array().front().at("id").string(), "ghidra.gzf");
    EXPECT_EQ(catalog.at("formats").array().front().at("displayName").string(), "Ghidra (GZF)");

    // A rejected archive must still update the destination dialog before any entity family can be inspected.
    std::vector<recode::runtime::rpc::JsonValue> initial_progress;
    migration_service.set_migration_progress_publisher(
        [&](recode::runtime::rpc::JsonValue progress) { initial_progress.push_back(std::move(progress)); });
    const auto rejected_source = project_root / "missing-source.gzf";
    expect_rpc_error(
        [&] {
            return migration_service.handle(
                "project/migrate", object({{"formatId", "ghidra.gzf"},
                                            {"sourcePath", rejected_source.string()},
                                            {"destinationPath", project_root.string()}}));
        },
        -32602, "source");
    ASSERT_EQ(initial_progress.size(), 2U);
    EXPECT_EQ(initial_progress.front().at("phase").string(), "validation");
    EXPECT_EQ(initial_progress.front().at("message").string(),
              "Validating migration source and destination");
    EXPECT_TRUE(initial_progress.front().at("entities").array().empty());
    EXPECT_EQ(initial_progress.back().at("phase").string(), "failed");
    EXPECT_NE(initial_progress.back().at("message").string().find("source"), std::string::npos);
    initial_progress.clear();

    // A prior attempt can leave a project marker in the chosen folder; the terminal snapshot must explain that refusal.
    const auto occupied_destination = project_root / "occupied-destination";
    std::filesystem::create_directories(occupied_destination / ".recode");
    expect_rpc_error(
        [&] {
            return migration_service.handle(
                "project/migrate", object({{"formatId", "ghidra.gzf"},
                                            {"sourcePath", RECODE_RUNTIME_RPC_GZF_FIXTURE_PATH},
                                            {"destinationPath", occupied_destination.string()}}));
        },
        -32602, "destination already contains");
    ASSERT_EQ(initial_progress.size(), 2U);
    EXPECT_EQ(initial_progress.front().at("phase").string(), "validation");
    EXPECT_EQ(initial_progress.back().at("phase").string(), "failed");
    EXPECT_NE(initial_progress.back().at("message").string().find("Choose an empty folder"), std::string::npos);
    EXPECT_TRUE(initial_progress.back().at("entities").array().empty());
    initial_progress.clear();
    std::filesystem::remove_all(occupied_destination);

    // Keep import-stage exceptions distinguishable from malformed response assertions below.
    const auto imported = [&] {
        try {
            return migration_service.handle(
                "project/migrate", object({{"formatId", "ghidra.gzf"},
                                           {"sourcePath", RECODE_RUNTIME_RPC_GZF_FIXTURE_PATH},
                                           {"destinationPath", project_root.string()},
                                           {"projectName", "GZF migration integration"}}));
        } catch (const std::exception& error) {
            throw std::runtime_error(std::string{"GZF project import: "} + error.what());
        }
    }();
    ASSERT_EQ(imported.at("project").at("name").string(), "GZF migration integration");
    ASSERT_FALSE(initial_progress.empty());
    // Only the terminal notification may mark the whole operation complete; extraction is followed by projection.
    for (std::size_t index{}; index + 1U < initial_progress.size(); ++index)
        EXPECT_NE(initial_progress[index].at("phase").string(), "complete")
            << "nonterminal notification " << index << " ended the migration dialog early";
    const auto& final_progress = initial_progress.back();
    EXPECT_EQ(final_progress.at("phase").string(), "complete");
    EXPECT_EQ(final_progress.at("message").string(), "Project migration completed");
    EXPECT_EQ(final_progress.at("percent").integer(), 100);
    EXPECT_EQ(final_progress.at("completedWork").integer(), final_progress.at("totalWork").integer());
    EXPECT_EQ(imported.at("manifest").at("formatId").string(), "ghidra.gzf");
    EXPECT_EQ(imported.at("manifest").at("sourceName").string(), "test_analyzers_integration.exe");
    const auto& counts = imported.at("manifest").at("entityCounts");
    EXPECT_EQ(counts.at("program").integer(), 1);
    EXPECT_EQ(counts.at("function").integer(), 408);
    EXPECT_EQ(counts.at("symbol").integer(), 4828);
    EXPECT_EQ(counts.at("data_type").integer(), 4837);
    EXPECT_EQ(counts.at("defined_data").integer(), 3179);
    EXPECT_EQ(counts.at("string").integer(), 800);
    EXPECT_EQ(counts.at("instruction").integer(), 11178);
    EXPECT_GT(counts.at("reference_storage").integer(), 0);
    EXPECT_EQ(counts.at("comment").integer(), 940);
    EXPECT_GT(counts.at("comment_history").integer(), 0);
    EXPECT_EQ(counts.at("bookmark").integer(), 19);
    EXPECT_EQ(counts.at("memory_block").integer(), 10);
    EXPECT_EQ(counts.at("memory_sub_block").integer(), 11);
    EXPECT_EQ(counts.at("memory_file_bytes").integer(), 1);
    EXPECT_GT(counts.at("memory_bytes").integer(), 0);

    const auto metadata_directory = project_root / ".recode" / "runtime";
    const auto log_path = metadata_directory / "events.log";
    const auto projection_path = metadata_directory / "projection.sqlite";
    ASSERT_TRUE(std::filesystem::is_regular_file(log_path));
    ASSERT_TRUE(std::filesystem::is_regular_file(projection_path));
    EXPECT_EQ(std::filesystem::file_size(log_path),
              static_cast<std::uintmax_t>(imported.at("storage").at("eventsLogBytes").integer()));
    EXPECT_LT(imported.at("storage").at("eventsLogBytes").integer(), 16'384)
        << "One snapshot reference should keep the event log independent of the imported entity payloads";
    EXPECT_GT(imported.at("storage").at("projectionBytes").integer(), 0);
    EXPECT_GT(imported.at("storage").at("objectStoreBytes").integer(), 0);
    EXPECT_GT(imported.at("storage").at("projectBytes").integer(), 0);

    const auto database = storage::SqliteConnection::open_readonly(projection_path);
    ASSERT_TRUE(database.has_value()) << (database ? "" : database.error().message);
    const std::array<std::string, 1U> project_id{imported.at("project").at("id").string()};
    const auto committed_total =
        (*database)->scalar_u64("SELECT COUNT(*) FROM migration_entities WHERE project_id = ?", project_id);
    ASSERT_TRUE(committed_total.has_value()) << (committed_total ? "" : committed_total.error().message);
    std::uint64_t manifest_total{};
    for (const auto& [kind, count] : counts.object()) {
        static_cast<void>(kind);
        manifest_total += static_cast<std::uint64_t>(count.integer());
    }
    EXPECT_EQ(*committed_total, manifest_total);
    const auto named_functions = (*database)->scalar_u64(
        "SELECT COUNT(*) FROM migration_entities WHERE project_id=? AND kind='function' "
        "AND json_extract(payload_json,'$.name')<>''",
        project_id);
    ASSERT_TRUE(named_functions.has_value()) << (named_functions ? "" : named_functions.error().message);
    // Ghidra's function inventory must retain every nonempty source/display name, not just its entry address.
    EXPECT_EQ(*named_functions, 408U);
    // The common project-query contract must return every page of the same committed family after projection.
    std::set<std::string> imported_function_names;
    std::size_t imported_function_rows{};
    for (std::size_t offset{}; offset < 408U; offset += 64U) {
        const auto page = migration_service.handle(
            "project/migrationEntities",
            object({{"kind", "function"}, {"offset", static_cast<std::int64_t>(offset)},
                    {"limit", std::int64_t{64}}}));
        EXPECT_EQ(page.at("formatId").string(), "ghidra.gzf");
        EXPECT_EQ(page.at("kind").string(), "function");
        EXPECT_EQ(page.at("totalCount").integer(), 408);
        EXPECT_EQ(page.at("offset").integer(), static_cast<std::int64_t>(offset));
        for (const auto& entity : page.at("entities").array()) {
            const auto* name = entity.at("payload").find("name");
            ASSERT_NE(name, nullptr) << entity.stringify();
            ASSERT_TRUE(name->is_string()) << entity.stringify();
            ASSERT_FALSE(name->string().empty()) << entity.stringify();
            imported_function_names.insert(name->string());
            ++imported_function_rows;
        }
    }
    EXPECT_EQ(imported_function_rows, 408U);
    EXPECT_GT(imported_function_names.size(), 100U);
    const auto imported_bookmarks = migration_service.handle(
        "project/migrationEntities", object({{"kind", "bookmark"}, {"limit", std::int64_t{64}}}));
    EXPECT_EQ(imported_bookmarks.at("totalCount").integer(), 19);
    EXPECT_EQ(imported_bookmarks.at("entities").array().size(), 19U);
    const auto imported_instructions = migration_service.handle(
        "project/migrationEntities", object({{"kind", "instruction"}, {"limit", std::int64_t{32}}}));
    EXPECT_EQ(imported_instructions.at("totalCount").integer(), 11'178);
    EXPECT_EQ(imported_instructions.at("entities").array().size(), 32U);
    const auto imported_memory = migration_service.handle(
        "project/migrationEntities", object({{"kind", "memory_bytes"}, {"limit", std::int64_t{64}}}));
    EXPECT_EQ(imported_memory.at("totalCount").integer(), counts.at("memory_bytes").integer());
    bool imported_image_header{};
    for (const auto& entity : imported_memory.at("entities").array()) {
        const auto& payload = entity.at("payload");
        imported_image_header |= payload.at("address").string() == "0x140000000" &&
                                 payload.at("bytes_hex").string().starts_with("4d5a90000300000004000000ffff0000");
    }
    EXPECT_TRUE(imported_image_header);
    std::size_t imported_string_rows{};
    bool imported_fixture_string{};
    for (std::size_t offset{}; offset < 800U; offset += 64U) {
        const auto page = migration_service.handle(
            "project/migrationEntities",
            object({{"kind", "string"}, {"offset", static_cast<std::int64_t>(offset)},
                    {"limit", std::int64_t{64}}}));
        EXPECT_EQ(page.at("totalCount").integer(), 800);
        for (const auto& entity : page.at("entities").array()) {
            const auto& payload = entity.at("payload");
            const auto* status = payload.find("string_value_status");
            if (status != nullptr && status->is_string() &&
                status->string() == "decoded_from_saved_memory") {
                ASSERT_TRUE(payload.at("string_value").is_string()) << entity.stringify();
                const auto* address = payload.find("address");
                imported_fixture_string |= address != nullptr && address->is_string() &&
                    address->string() == "0x14000c290" &&
                    payload.at("string_value").string() == "GTA-like native analysis integration fixture";
            }
            ++imported_string_rows;
        }
    }
    EXPECT_EQ(imported_string_rows, 800U);
    EXPECT_TRUE(imported_fixture_string);
    const auto workspace = migration_service.handle("workspace/load", object({}));
    ASSERT_EQ(workspace.at("functions").array().size(), 408U) << workspace.stringify();
    for (const auto& function : workspace.at("functions").array()) {
        EXPECT_FALSE(function.at("name").string().empty()) << function.stringify();
        EXPECT_FALSE(function.at("entry").string().empty()) << function.stringify();
    }
    // Migrated type descriptors must enter the same typed RPC surface as analyzer-created types, including the C
    // spelling used by generated source instead of leaking Ghidra's raw manager identity into declarations.
    const auto imported_types = migration_service.handle("types/get", object({}));
    EXPECT_EQ(imported_types.array().size(), 4'837U);
    const auto imported_void_summary = std::ranges::find_if(imported_types.array(), [](const auto& type) {
        return type.at("id").string() == "type.void" && type.at("name").string() == "void_t";
    });
    ASSERT_NE(imported_void_summary, imported_types.array().end())
        << "The canonical void type must be present in the same imported type catalog exposed to clients";
    const auto imported_void = migration_service.handle("type/get", object({{"typeId", "type.void"}}));
    EXPECT_EQ(imported_void.at("name").string(), "void_t");
    EXPECT_EQ(imported_void.at("kind").string(), "primitive");
    const auto imported_type_files = migration_service.handle("type/file/list", object({}));
    const auto imported_ghidra_header = std::ranges::find_if(
        imported_type_files.array(), [](const auto& file) {
            return file.at("relativePath").string() == "types/ghidra.h";
        });
    ASSERT_NE(imported_ghidra_header, imported_type_files.array().end()) << imported_type_files.stringify();
    EXPECT_TRUE(imported_ghidra_header->at("readonly").boolean());
    EXPECT_GT(imported_ghidra_header->at("typeIds").array().size(), 1'000U);
    EXPECT_TRUE(std::ranges::any_of(imported_ghidra_header->at("typeIds").array(), [](const auto& type_id) {
        return type_id.string() == "type.void";
    })) << imported_ghidra_header->stringify();

    // Ghidra's FROM REFS records are expected to be queryable as native incoming references, with the original
    // instruction sources and normalized target address intact after the compact snapshot has been projected.
    const auto imported_xrefs = migration_service.handle(
        "listing/xrefs", object({{"imageId", workspace.at("image").at("imageId")},
                                 {"address", "0x140017ab4"}, {"offset", std::int64_t{0}},
                                 {"limit", std::int64_t{64}}}));
    ASSERT_GT(imported_xrefs.at("totalCount").integer(), 0);
    const auto references_engine_state_from = [&](std::string_view source) {
        return std::ranges::any_of(imported_xrefs.at("references").array(), [&](const auto& reference) {
            return reference.at("sourceAddress").string() == source &&
                   reference.at("targetAddress").string() == "0x140017AB4";
        });
    };
    EXPECT_TRUE(references_engine_state_from("0x140001000")) << imported_xrefs.stringify();
    EXPECT_TRUE(references_engine_state_from("0x140001009")) << imported_xrefs.stringify();
    // Tag new RPC calls with their stage so a native exception identifies whether search, first-use decompilation,
    // or durable reopen broke the migration workflow instead of surfacing only as an anonymous test-body exception.
    const auto checked_migration_rpc = [&](std::string_view stage, std::string_view method,
                                           const JsonValue& params) -> JsonValue {
        try {
            return migration_service.handle(method, params);
        } catch (const std::exception& error) {
            throw std::runtime_error(std::string{stage} + ": " + error.what());
        }
    };
    // Named Ghidra data labels must remain discoverable as address-backed globals even when their saved symbol row
    // carries no datatype layout of its own.
    const auto searched_global = checked_migration_rpc(
        "named global search", "search/global",
        object({{"query", "engine_state"}, {"filter", "globals"}, {"categoryFilter", "all"},
                {"limit", std::int64_t{5}}, {"requestId", "migration-engine-state-search"}}));
    EXPECT_GT(searched_global.at("totalCount").integer(), 0);
    EXPECT_TRUE(std::ranges::any_of(searched_global.at("results").array(), [](const auto& result) {
        return result.at("name").string() == "engine_state" &&
               result.at("navigation").at("address").string() == "0x140017AB4";
    })) << searched_global.stringify();

    // Compact GZF imports retain type descriptors under migration_entities, so this assertion proves Global Search
    // can find a named imported type even though no per-type TypeStateChanged event populated the native FTS index.
    const auto searched_type = checked_migration_rpc(
        "named imported type search", "search/global",
        object({{"query", "Entity"}, {"filter", "types"}, {"categoryFilter", "all"},
                {"limit", std::int64_t{5}}, {"requestId", "migration-entity-type-search"}}));
    EXPECT_GT(searched_type.at("totalCount").integer(), 0) << searched_type.stringify();
    EXPECT_TRUE(std::ranges::any_of(searched_type.at("results").array(), [](const auto& result) {
        return result.at("name").string() == "Entity" && result.at("category").string() == "struct" &&
               result.at("navigation").at("typeFileRelativePath").string() == "types/ghidra.h";
    })) << searched_type.stringify();

    // Compact imports have no one-event-per-function index rows, so the standard empty and ID queries must use their
    // already-materialized snapshot records while preserving the same paging and entity-name response contract.
    const auto searchable_functions = checked_migration_rpc("empty function search",
        "search/global", object({{"query", ""}, {"filter", "functions"}, {"categoryFilter", "all"},
                                 {"limit", std::int64_t{5}}, {"requestId", "migration-function-search"}}));
    ASSERT_EQ(searchable_functions.at("totalCount").integer(), 408);
    ASSERT_EQ(searchable_functions.at("results").array().size(), 5U);
    const auto& first_function_result = searchable_functions.at("results").array().front();
    ASSERT_FALSE(first_function_result.at("name").string().empty());
    const auto matching_function = checked_migration_rpc("function ID search",
        "search/global", object({{"query", first_function_result.at("id").string()}, {"filter", "functions"},
                                 {"categoryFilter", "all"}, {"limit", std::int64_t{5}},
                                 {"requestId", "migration-function-search-by-id"}}));
    ASSERT_GT(matching_function.at("totalCount").integer(), 0);
    EXPECT_TRUE(std::ranges::any_of(matching_function.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == first_function_result.at("id").string() &&
               result.at("name").string() == first_function_result.at("name").string();
    }));
    // The imported function must enter the native decompiler with its migration snapshot and restored PE memory.
    // A focused nested capture avoids the archive and type-catalog queries exhausting the telemetry test buffer.
    telemetry::SpanCaptureScope function_decompilation_spans;
    const auto decompiled_function = checked_migration_rpc("initial function decompilation",
        "decompiler/get", object({{"functionId", first_function_result.at("id").string()}}));
    ASSERT_TRUE(decompiled_function.at("source").is_string()) << decompiled_function.stringify();
    EXPECT_FALSE(decompiled_function.at("source").string().empty());
    EXPECT_NE(decompiled_function.at("source").string().find(first_function_result.at("name").string()),
              std::string::npos);
    const auto target_function_search = checked_migration_rpc(
        "named function search", "search/global",
        object({{"query", "filler_engine_a"}, {"filter", "functions"}, {"categoryFilter", "all"},
                {"limit", std::int64_t{5}}, {"requestId", "migration-filler-function-search"}}));
    const auto target_function = std::ranges::find_if(target_function_search.at("results").array(), [](const auto& item) {
        return item.at("name").string() == "filler_engine_a";
    });
    ASSERT_NE(target_function, target_function_search.at("results").array().end())
        << target_function_search.stringify();
    const auto target_decompilation = checked_migration_rpc(
        "named function decompilation", "decompiler/get",
        object({{"functionId", target_function->at("id").string()}}));
    const auto& target_source = target_decompilation.at("source").string();
    EXPECT_NE(target_source.find("void_t __cdecl filler_engine_a(void)"), std::string::npos) << target_source;
    EXPECT_NE(target_source.find("engine_state = engine_state + 0x11"), std::string::npos) << target_source;
    EXPECT_EQ(target_source.find("type.void"), std::string::npos) << target_source;
    EXPECT_EQ(target_source.find("DAT_140017ab4"), std::string::npos) << target_source;

    // The native report records update_entity_pointer's external JMP as a tail call to update_entity; the imported
    // direct target must let the decompiler model that continuation instead of synthesizing an out-of-bounds halt.
    // Resolves a stable imported function ID through the same literal search path used by Global Search.
    const auto find_migrated_function = [&](std::string_view name, std::string_view request_id) {
        const auto page = checked_migration_rpc(
            "named migration function search", "search/global",
            object({{"query", std::string{name}}, {"filter", "functions"}, {"categoryFilter", "all"},
                    {"limit", std::int64_t{5}}, {"requestId", std::string{request_id}}}));
        const auto found = std::ranges::find_if(page.at("results").array(), [&](const auto& item) {
            return item.at("name").string() == name;
        });
        if (found == page.at("results").array().end())
            throw std::runtime_error("Named migrated function was not found: " + std::string{name} + " " +
                                     page.stringify());
        return found->at("id").string();
    };
    const auto update_entity_pointer_id = find_migrated_function(
        "update_entity_pointer", "migration-update-entity-pointer-search");
    const auto update_entity_pointer_source = checked_migration_rpc(
        "tail-call function decompilation", "decompiler/get", object({{"functionId", update_entity_pointer_id}}));
    const auto& update_entity_pointer_text = update_entity_pointer_source.at("source").string();
    const auto update_signature_position = update_entity_pointer_text.find("update_entity_pointer(");
    const auto update_signature_start = update_signature_position == std::string::npos
                                            ? std::string::npos
                                            : update_entity_pointer_text.rfind('\n', update_signature_position);
    const auto update_signature_end = update_signature_position == std::string::npos
                                          ? std::string::npos
                                          : update_entity_pointer_text.find('\n', update_signature_position);
    const auto update_signature = update_signature_position == std::string::npos
                                      ? std::string{}
                                      : update_entity_pointer_text.substr(
                                            update_signature_start == std::string::npos ? 0U : update_signature_start + 1U,
                                            (update_signature_end == std::string::npos ? update_entity_pointer_text.size()
                                                                                        : update_signature_end) -
                                                (update_signature_start == std::string::npos
                                                     ? 0U
                                                     : update_signature_start + 1U));
    // Preserve the bounded provider-stage evidence in assertion output so an empty body can be traced to the
    // instruction, flow, prototype, or native-decompiler boundary without rerunning the archive extractor.
    std::string decompiler_span_summary;
    for (const auto& span : function_decompilation_spans.spans()) {
        if (span.name != "decompiler.native" && span.name != "decompiler.request" &&
            span.name != "decompiler.prototype.install" && span.name != "decompiler.artifact.get")
            continue;
        decompiler_span_summary += span.name + " [" + span.outcome + "]";
        for (const auto& attribute : span.attributes) {
            const bool diagnostic_attribute = attribute.key.find("recode.error.") == 0U ||
                                              attribute.key.ends_with("failure_stage") ||
                                              attribute.key.ends_with("exception_stage") ||
                                              attribute.key.ends_with("prototype.parameter_count") ||
                                              attribute.key.ends_with("imported_tail_candidate_jump_count") ||
                                              attribute.key.ends_with("accepted_callreturn_override_count") ||
                                              attribute.key.ends_with("direct_jump_candidate_count") ||
                                              attribute.key.ends_with("direct_jump_override_count") ||
                                              attribute.key.ends_with("body.name") ||
                                              attribute.key.ends_with("decoded_instruction_count") ||
                                              attribute.key.ends_with("source_artifact.cache_outcome");
            if (!diagnostic_attribute)
                continue;
            decompiler_span_summary += "\n  " + attribute.key + "=" + std::visit([](const auto& value) {
                using Value = std::decay_t<decltype(value)>;
                if constexpr (std::is_same_v<Value, std::string>)
                    return value;
                else if constexpr (std::is_same_v<Value, bool>)
                    return std::string{value ? "true" : "false"};
                else
                    return std::to_string(value);
            }, attribute.value);
        }
        decompiler_span_summary += "\n";
    }
    EXPECT_NE(update_entity_pointer_text.find("update_entity_pointer("), std::string::npos)
        << update_entity_pointer_text;
    EXPECT_NE(update_entity_pointer_text.find("param_1"), std::string::npos) << update_entity_pointer_text;
    EXPECT_NE(update_entity_pointer_text.find("param_2"), std::string::npos) << update_entity_pointer_text;
    EXPECT_NE(update_signature.find("int4 __cdecl update_entity_pointer("), std::string::npos) << update_signature;
    EXPECT_NE(update_signature.find("engine::Entity* param_1"), std::string::npos) << update_signature;
    EXPECT_NE(update_signature.find("int4 param_2"), std::string::npos) << update_signature;
    EXPECT_NE(update_entity_pointer_text.find("update_entity("), std::string::npos)
        << update_entity_pointer_text << "\nDecompiler spans:\n" << decompiler_span_summary;
    EXPECT_EQ(update_entity_pointer_text.find("halt_missing"), std::string::npos) << update_entity_pointer_text;
    EXPECT_EQ(update_entity_pointer_text.find("Function flows out of bounds"), std::string::npos)
        << update_entity_pointer_text;

    // qsort is the richer report reference: its saved signature must retain the four typed, named arguments.
    const auto qsort_id = find_migrated_function("qsort", "migration-qsort-search");
    const auto qsort_source = checked_migration_rpc(
        "qsort report comparison", "decompiler/get", object({{"functionId", qsort_id}}));
    const auto& qsort_text = qsort_source.at("source").string();
    const auto qsort_signature_position = qsort_text.find("qsort(");
    const auto qsort_signature_start = qsort_signature_position == std::string::npos
                                          ? std::string::npos
                                          : qsort_text.rfind('\n', qsort_signature_position);
    const auto qsort_signature_end = qsort_signature_position == std::string::npos
                                        ? std::string::npos
                                        : qsort_text.find('\n', qsort_signature_position);
    const auto qsort_signature = qsort_signature_position == std::string::npos
                                     ? std::string{}
                                     : qsort_text.substr(
                                           qsort_signature_start == std::string::npos ? 0U : qsort_signature_start + 1U,
                                           (qsort_signature_end == std::string::npos ? qsort_text.size()
                                                                                     : qsort_signature_end) -
                                               (qsort_signature_start == std::string::npos
                                                    ? 0U
                                                    : qsort_signature_start + 1U));
    EXPECT_NE(qsort_text.find("qsort("), std::string::npos) << qsort_text;
    EXPECT_NE(qsort_text.find("param_1"), std::string::npos) << qsort_text;
    EXPECT_NE(qsort_text.find("param_2"), std::string::npos) << qsort_text;
    EXPECT_NE(qsort_text.find("param_3"), std::string::npos) << qsort_text;
    EXPECT_NE(qsort_text.find("param_4"), std::string::npos) << qsort_text;
    EXPECT_EQ(qsort_text.find("qsort(void)"), std::string::npos) << qsort_text;
    // Match qsort's four typed parameters from FUN_140002200.md. GZF stores the callback as an anonymous
    // FunctionDefinition rather than the PDB-only PdbFunctionType_4219 alias emitted by the native report path.
    EXPECT_NE(qsort_signature.find("void_t __cdecl qsort("), std::string::npos) << qsort_signature;
    EXPECT_NE(qsort_signature.find("void_t* param_1"), std::string::npos) << qsort_signature;
    EXPECT_NE(qsort_signature.find("uint8 param_2"), std::string::npos) << qsort_signature;
    EXPECT_NE(qsort_signature.find("uint8 param_3"), std::string::npos) << qsort_signature;
    EXPECT_NE(qsort_signature.find("int4 (__cdecl *param_4)(void_t *param_0, void_t *param_1)"), std::string::npos)
        << qsort_signature;

    const auto committed_imports =
        (*database)->scalar_u64("SELECT COUNT(*) FROM migration_imports WHERE project_id = ?", project_id);
    ASSERT_TRUE(committed_imports.has_value()) << (committed_imports ? "" : committed_imports.error().message);
    EXPECT_EQ(*committed_imports, 1U);
    const auto event_families = (*database)->query_text_rows(
        "SELECT kind,COUNT(*) FROM migration_entities WHERE project_id = ? GROUP BY kind ORDER BY kind", project_id);
    ASSERT_TRUE(event_families.has_value()) << (event_families ? "" : event_families.error().message);
    ASSERT_EQ(event_families->size(), counts.object().size());
    for (const auto& row : *event_families) {
        ASSERT_EQ(row.size(), 2U);
        EXPECT_EQ(std::stoull(row[1]), static_cast<std::uint64_t>(counts.at(row[0]).integer())) << row[0];
    }

    const auto history = migration_service.handle("events/list", object({{"pageSize", std::int64_t{100}}}));
    std::size_t imported_events{};
    for (const auto& event : history.at("items").array())
        if (event.at("kind").string() == "ProjectMigrationImported")
            ++imported_events;
    EXPECT_EQ(imported_events, 1U) << history.stringify();
    EXPECT_EQ(migration_service.handle("project/status", object({})).at("analysisStatus").string(), "ready");
    EXPECT_TRUE(std::ranges::any_of(migration_spans.spans(), [](const auto& span) {
        return span.name == "rpc.project.migrate" && span.outcome == "ok";
    }));

    // A rejected format must produce a correlated terminal diagnostic while leaving the imported project intact.
    expect_rpc_error(
        [&] { return migration_service.handle("project/migrate", object({{"formatId", "unknown"}})); },
        -32602, "format");
    EXPECT_TRUE(std::ranges::any_of(migration_logs.logs(), [](const auto& log) {
        return log.severity == telemetry::Severity::error && log.component == "migration" &&
               log.message == "Project migration failed";
    }));
    EXPECT_TRUE(std::ranges::any_of(migration_spans.spans(), [](const auto& span) {
        return span.name == "rpc.project.migrate" && span.outcome == "error";
    }));

    // The separately opened project window must restore PE/Sleigh context from durable migration entities.
    std::ifstream descriptor_input(project_root / ".recode" / "project.json", std::ios::binary);
    ASSERT_TRUE(descriptor_input.good());
    const std::string descriptor_text{std::istreambuf_iterator<char>{descriptor_input},
                                      std::istreambuf_iterator<char>{}};
    JsonValue project_descriptor;
    ASSERT_NO_THROW(project_descriptor = JsonValue::parse(descriptor_text));
    ASSERT_TRUE(migration_service.handle("project/close", object({})).at("state").string() == "closed");
    BackendService reopened_service;
    const auto reopened_project = reopened_service.handle("project/create", object({{"project", project_descriptor}}));
    ASSERT_EQ(reopened_project.at("state").string(), "open");
    // Tag native failures from the reopened instance without treating an RPC error object as a source payload.
    const auto reopened_decompilation = [&] {
        try {
            return reopened_service.handle("decompiler/get",
                                           object({{"functionId", first_function_result.at("id").string()}}));
        } catch (const std::exception& error) {
            throw std::runtime_error(std::string{"reopened function decompilation: "} + error.what());
        }
    }();
    const auto* reopened_source = reopened_decompilation.find("source");
    ASSERT_NE(reopened_source, nullptr) << reopened_decompilation.stringify();
    ASSERT_TRUE(reopened_source->is_string()) << reopened_decompilation.stringify();
    EXPECT_NE(reopened_source->string().find(first_function_result.at("name").string()),
              std::string::npos);
    const auto reopened_close = reopened_service.handle("project/close", object({}));
    EXPECT_EQ(reopened_close.at("state").string(), "closed");
}

/// Verifies the empty-service readiness snapshot and rejects lifecycle operations that require an open project.
/// A fresh backend instance isolates validation failures from the shared PE fixture used by the other cases.
TEST_F(BackendServiceIntegrationTest, ReadinessAndInvalidLifecycleRequests) {
    BackendService empty_service;
    const auto ready = empty_service.handle("workspace/load", object({}));
    EXPECT_EQ(ready.at("image").at("imageId").string(), "no-image");
    EXPECT_TRUE(ready.at("functions").array().empty());
    EXPECT_EQ(empty_service.handle("project/status", object({})).at("state").string(), "closed");
    EXPECT_TRUE(empty_service.handle("types/get", object({})).array().empty());

    expect_rpc_error(
        [&] {
            return empty_service.handle("analysis/start",
                                        object({{"analyzerIds", JsonValue{strings({"ascii-strings"})}}}));
        },
        -32001, "No project");
    expect_rpc_error([&] { return empty_service.handle("missing/method", object({})); }, -32601, "Unknown method");
    expect_rpc_error([&] { return empty_service.handle("project/create", object({})); }, -32602, "project");
    expect_rpc_error([&] { return empty_service.handle("workspace/initialize", object({{"project", "invalid"}})); },
                     -32602, "project must be an object");
}

/// Verifies complete-history facets, backend search, snapshot cursors, and selected-event inspection.
/// The one-row page forces a continuation so pagination stays ordered and pinned to its first high-water mark.
TEST_F(BackendServiceIntegrationTest, ProjectEventHistorySearchesAndPagesTheFullSnapshot) {
    const auto first = service().handle("events/list", object({{"pageSize", std::int64_t{1}}}));
    ASSERT_EQ(first.at("items").array().size(), 1U);
    ASSERT_FALSE(first.at("nextSequence").is_null());
    const auto& selected = first.at("items").array().front();
    EXPECT_FALSE(selected.at("title").string().empty());
    EXPECT_FALSE(selected.at("eventId").string().empty());

    const auto detail =
        service().handle("events/get", object({{"eventId", selected.at("eventId").string()},
                                               {"snapshotSequence", first.at("snapshotSequence").string()}}));
    ASSERT_FALSE(detail.is_null());
    EXPECT_EQ(detail.at("eventId").string(), selected.at("eventId").string());
    EXPECT_EQ(detail.at("eventType").string(), selected.at("kind").string());
    EXPECT_EQ(detail.at("summary").at("title").string(), selected.at("title").string());
    EXPECT_EQ(detail.at("payloadEncoding").string(), "recode-fields-v1");
    EXPECT_EQ(detail.at("payloadTransferEncoding").string(), "utf8");
    EXPECT_EQ(detail.at("detailsAvailability").string(), "available");
    EXPECT_TRUE(detail.at("payloadComplete").boolean());
    // The inspector transfer must preserve every canonical payload byte selected by the history summary.
    EXPECT_EQ(detail.at("rawPayload").string().size(), std::stoull(detail.at("payloadBytes").string()));

    const auto older =
        service().handle("events/list", object({{"snapshotSequence", first.at("snapshotSequence").string()},
                                                {"beforeSequence", first.at("nextSequence").string()},
                                                {"pageSize", std::int64_t{1}}}));
    ASSERT_EQ(older.at("items").array().size(), 1U);
    EXPECT_NE(older.at("items").array().front().at("eventId").string(), selected.at("eventId").string());
    EXPECT_LT(std::stoull(older.at("items").array().front().at("sequence").string()),
              std::stoull(selected.at("sequence").string()));
    EXPECT_EQ(older.at("snapshotSequence").string(), first.at("snapshotSequence").string());

    const auto searched = service().handle("events/list", object({{"kind", selected.at("kind").string()},
                                                                  {"query", selected.at("kind").string()},
                                                                  {"pageSize", std::int64_t{5}}}));
    ASSERT_FALSE(searched.at("items").array().empty());
    EXPECT_EQ(searched.at("items").array().front().at("kind").string(), selected.at("kind").string());

    // Searching a suffix must find imported symbol names even when the query is not a prefix of the stored token.
    const auto substring_search = service().handle(
        "events/list", object({{"kind", "SymbolStateChanged"}, {"query", "count"}, {"pageSize", std::int64_t{100}}}));
    EXPECT_NE(std::ranges::find_if(substring_search.at("items").array(),
                                   [](const JsonValue& item) {
                                       return item.at("summary").string().find("GetTickCount") != std::string::npos;
                                   }),
              substring_search.at("items").array().end());

    const auto facets = service().handle("events/facets", object({}));
    EXPECT_NE(std::ranges::find_if(facets.at("kinds").array(),
                                   [&](const auto& kind) { return kind.string() == selected.at("kind").string(); }),
              facets.at("kinds").array().end());
    expect_rpc_error([&] { return service().handle("events/list", object({{"query", "***"}})); }, -32602,
                     "search must contain");
}

/// Verifies generated functions are deferred until analysis completes and materialized afterward.
/// Workspace initialization and direct source-tree reads must keep the function directory empty before analysis, while
/// accepted analysis must start deferred publication without delaying its RPC response on decompilation. A private
/// service and project keep the required initial state stable when independently compiled test modules register in a
/// different order.
TEST_F(BackendServiceIntegrationTest, ProjectLifecycleAndWorkspaceInitialization) {
    const auto isolated_root = std::filesystem::temp_directory_path() /
                               ("recode-runtime-rpc-project-lifecycle-" +
                                std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory isolated_project{isolated_root};
    BackendService isolated_service;
    const auto created = isolated_service.handle(
        "project/create", object({{"project", object({{"id", "rpc-project-lifecycle"},
                                                      {"name", "RPC lifecycle integration project"},
                                                      {"rootPath", isolated_root.string()},
                                                      {"binaryPath", fixture_path_for_general_tests_.string()},
                                                      {"architecture", "x86-64"},
                                                      {"compiler", "windows-msvc"},
                                                      {"fixtureProfile", "test-analyzers-integration"},
                                                      {"analysisComplete", false}})}}));
    ASSERT_EQ(created.at("state").string(), "open");

    const auto status = isolated_service.handle("project/status", object({}));
    ASSERT_EQ(status.at("state").string(), "open");
    ASSERT_EQ(status.at("analysisStatus").string(), "not-analyzed");
    EXPECT_EQ(status.at("project").at("id").string(), "rpc-project-lifecycle");
    EXPECT_TRUE(std::filesystem::path(status.at("project").at("rootPath").string()).is_absolute());
    EXPECT_TRUE(std::filesystem::path(status.at("project").at("binaryPath").string()).is_absolute());

    const auto initialization_started = std::chrono::steady_clock::now();
    const auto initialized = isolated_service.handle("workspace/initialize", object({}));
    EXPECT_LT(std::chrono::steady_clock::now() - initialization_started, std::chrono::seconds{2})
        << "Workspace initialization must return without starting pre-analysis function generation";
    EXPECT_EQ(initialized.at("rootRelativePath").string(), "recode");
    EXPECT_FALSE(initialized.at("generationPending").boolean());
    EXPECT_EQ(initialized.at("generation").at("state").string(), "idle");
    EXPECT_GT(initialized.at("files").array().size(), 0U);
    const auto generated_functions_root = isolated_root / "recode" / "functions";
    ASSERT_TRUE(std::filesystem::is_directory(generated_functions_root));
    EXPECT_TRUE(std::filesystem::is_empty(generated_functions_root))
        << "Project open must not create source files below recode/functions";
    EXPECT_TRUE(std::ranges::none_of(initialized.at("files").array(), [](const auto& file) {
        const auto kind = file.at("kind").string();
        return kind == "function-source" || kind == "function-header";
    }));

    // A direct synchronous source-tree query shares the same analysis gate and cannot bypass deferred generation.
    const auto explicitly_queried_tree = isolated_service.handle("source/tree", object({}));
    EXPECT_TRUE(std::filesystem::is_empty(generated_functions_root));
    EXPECT_TRUE(std::ranges::none_of(explicitly_queried_tree.at("files").array(), [](const auto& file) {
        const auto kind = file.at("kind").string();
        return kind == "function-source" || kind == "function-header";
    }));

    EXPECT_TRUE(std::filesystem::is_regular_file(isolated_root / ".recode" / "project.json"));
    const auto generated_file =
        std::filesystem::path(initialized.at("files").array().front().at("absolutePath").string());
    ASSERT_TRUE(std::filesystem::is_regular_file(generated_file));
    const auto writable_bits = std::filesystem::perms::owner_write | std::filesystem::perms::group_write |
                               std::filesystem::perms::others_write;
    EXPECT_EQ(std::filesystem::status(generated_file).permissions() & writable_bits, std::filesystem::perms::none);
    EXPECT_TRUE(isolated_service.handle("type/file/list", object({})).array().size() >= 2U);

    const auto analysis = isolated_service.handle(
        "analysis/start", object({{"analyzerIds", JsonValue{strings({"ascii-strings"})}}}));
    ASSERT_EQ(analysis.at("status").string(), "completed");
    ASSERT_EQ(isolated_service.handle("project/status", object({})).at("analysisStatus").string(), "ready");
    auto generation = isolated_service.handle("source/tree/status", object({}));
    // Analysis no longer launches project-wide decompilation implicitly; users opt in after analysis when needed.
    EXPECT_EQ(generation.at("state").string(), "idle") << generation.stringify();
    EXPECT_EQ(generation.at("totalFunctions").integer(), 0);
    const auto requested_tree = isolated_service.handle(
        "source/tree", object({{"backgroundGeneration", true}, {"generateAll", true}}));
    EXPECT_TRUE(requested_tree.at("generationPending").boolean());
    const auto generation_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{45};
    generation = isolated_service.handle("source/tree/status", object({}));
    while ((generation.at("state").string() == "queued" || generation.at("state").string() == "running") &&
           std::chrono::steady_clock::now() < generation_deadline) {
        // Explicit full generation remains asynchronous, preserving the nonblocking analysis completion contract.
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
        generation = isolated_service.handle("source/tree/status", object({}));
    }
    ASSERT_EQ(generation.at("state").string(), "complete") << generation.stringify();
    const auto analyzed_tree = isolated_service.handle(
        "source/tree", object({{"backgroundGeneration", true}, {"generateAll", true}}));
    EXPECT_FALSE(std::filesystem::is_empty(generated_functions_root));
    EXPECT_TRUE(std::ranges::any_of(analyzed_tree.at("files").array(), [](const auto& file) {
        return file.at("kind").string() == "function-source";
    }));

    const auto snapshot = isolated_service.handle("workspace/load", object({}));
    EXPECT_EQ(snapshot.at("backendVersion").string(), "recode-cpp23/1.0");
    EXPECT_FALSE(snapshot.at("backendBuildTimestamp").string().empty());
    EXPECT_EQ(snapshot.at("project").at("state").string(), "open");
    EXPECT_FALSE(snapshot.at("image").at("imageId").string().empty());
    EXPECT_EQ(isolated_service.handle("project/close", object({})).at("state").string(), "closed");
}

/// Verifies active-project close semantics and that the process-local snapshot returns to the closed state.
TEST_F(BackendServiceIntegrationTest, ProjectCloseReturnsClosedSnapshot) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto closed = service().handle("project/close", object({}));
    EXPECT_EQ(closed.at("state").string(), "closed");
    EXPECT_EQ(closed.at("analysisStatus").string(), "not-analyzed");
    EXPECT_EQ(service().handle("workspace/load", object({})).at("image").at("imageId").string(), "no-image");
    EXPECT_TRUE(service().handle("listing/bookmarks", object({})).array().empty());
    EXPECT_TRUE(service().handle("listing/breakpoints", object({})).array().empty());
    EXPECT_TRUE(service().handle("source/tree", object({})).at("files").array().empty());
    EXPECT_FALSE(std::filesystem::exists(project_root_ / "recode"));
}
} // namespace
} // namespace recode::runtime::rpc::tests
