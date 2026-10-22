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
import recode.runtime.rpc.tests.pdb_symbol_resolver;
import recode.core;
import recode.core.debugger;
import recode.core.pcode_opcode;
import recode.patch;
import recode.patch.snapshot_test_runtime;
import recode.test_report_snapshots;
import std;

namespace recode::runtime::rpc::tests {
namespace {
/// Opens a temporary project with the integration PE but without fixture opt-in to prove filenames never enable test data.
/// The type-file list and source manifest assertions protect ordinary onboarding from test headers and function files.
TEST_F(BackendServiceIntegrationTest, OrdinaryProjectInitializationDoesNotSeedFixtureTypesOrFunctions) {
    const auto project_root =
        std::filesystem::temp_directory_path() /
        ("recode-runtime-rpc-ordinary-project-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService ordinary_service{DebuggerSessionHosting::managed_workers, {}, runtime_rpc_test_sqlite_configuration()};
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
    BackendService invalid_service{DebuggerSessionHosting::managed_workers, {}, runtime_rpc_test_sqlite_configuration()};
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

/// Verifies the empty-service readiness snapshot and rejects lifecycle operations that require an open project.
/// A fresh backend instance isolates validation failures from the shared PE fixture used by the other cases.
TEST_F(BackendServiceIntegrationTest, ReadinessAndInvalidLifecycleRequests) {
    BackendService empty_service{DebuggerSessionHosting::managed_workers, {}, runtime_rpc_test_sqlite_configuration()};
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

/// Verifies the generic task-queue RPC exposes bounded durable status and history without handler payloads.
/// The shared project supplies stable lane state, while parameter failures protect SQLite history paging bounds.
TEST_F(BackendServiceIntegrationTest, TaskQueueRpcExposesBoundedStatusAndHistory) {
    const auto status = service().handle("taskQueue/status", object({}));
    EXPECT_EQ(status.at("queue").string(), "decompilation");
    EXPECT_TRUE(status.at("enabled").boolean());
    EXPECT_TRUE(status.at("counts").is_object());
    EXPECT_TRUE(status.at("counts").find("pending") != nullptr);
    EXPECT_TRUE(status.at("counts").find("running") != nullptr);

    const auto task_page = service().handle("taskQueue/list", object({{"limit", std::int64_t{2}}}));
    EXPECT_EQ(task_page.at("queue").string(), "decompilation");
    ASSERT_TRUE(task_page.at("tasks").is_array());
    EXPECT_LE(task_page.at("tasks").array().size(), 2U);
    for (const auto& task : task_page.at("tasks").array()) {
        EXPECT_TRUE(task.find("taskId") != nullptr);
        EXPECT_TRUE(task.find("functionId") != nullptr);
        EXPECT_TRUE(task.find("status") != nullptr);
        EXPECT_EQ(task.find("payload"), nullptr) << task.stringify();
        EXPECT_EQ(task.find("artifact"), nullptr) << task.stringify();
    }
    const auto searched_task_page = service().handle(
        "taskQueue/list", object({{"query", "historical task text with no fixture match"},
                                   {"limit", std::int64_t{2}}}));
    EXPECT_TRUE(searched_task_page.at("tasks").array().empty());
    expect_rpc_error([&] {
        return service().handle("taskQueue/list", object({{"query", std::string(257U, 'x')}}));
    }, -32602, "search filters");

    expect_rpc_error([&] { return service().handle("taskQueue/list", object({{"limit", std::int64_t{501}}})); },
                     -32602, "limit");
}

/// Verifies the separate decompilation-index RPC reports dependency coverage without coupling it to queue status.
/// An unanalysed project may return an empty page, but the endpoint still communicates whether that page is complete.
TEST_F(BackendServiceIntegrationTest, DecompilationIndexRpcExposesBoundedDependentPages) {
    const auto dependents = service().handle(
        "function/dependents", object({{"entityKind", "globalSymbol"},
                                       {"entityId", "global:task-queue-rpc-nonexistent"},
                                       {"limit", std::int64_t{2}}}));
    EXPECT_EQ(dependents.at("entityKind").string(), "globalSymbol");
    EXPECT_TRUE(dependents.at("functions").is_array());
    EXPECT_LE(dependents.at("functions").array().size(), 2U);
    EXPECT_TRUE(dependents.find("coverage") != nullptr);
    EXPECT_TRUE(dependents.find("complete") != nullptr);

    expect_rpc_error([&] {
        return service().handle("function/dependents", object({{"entityKind", "unsupported"},
                                                                 {"entityId", "global:invalid"}}));
    }, -32602, "entityKind");
}

/// Verifies generated functions remain deferred until analysis and explicit generation requests stay asynchronous.
/// Workspace initialization and direct source-tree reads must keep the function directory empty before analysis, while
/// project close must cancel the observation wait without delaying on native work. A private service and project keep
/// the required initial state stable when independently compiled test modules register in a different order.
TEST_F(BackendServiceIntegrationTest, ProjectLifecycleAndWorkspaceInitialization) {
    const auto isolated_root = std::filesystem::temp_directory_path() /
                               ("recode-runtime-rpc-project-lifecycle-" +
                                std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory isolated_project{isolated_root};
    BackendService isolated_service{DebuggerSessionHosting::managed_workers, {}, runtime_rpc_test_sqlite_configuration()};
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
    const auto generation_started = std::chrono::steady_clock::now();
    const auto requested_tree = isolated_service.handle(
        "source/tree", object({{"backgroundGeneration", true}, {"generateAll", true}}));
    EXPECT_LT(std::chrono::steady_clock::now() - generation_started, std::chrono::seconds{2})
        << "Explicit project-wide source generation must not block the initiating RPC";
    ASSERT_TRUE(requested_tree.at("generationPending").boolean());
    generation = isolated_service.handle("source/tree/status", object({}));
    EXPECT_TRUE(generation.at("state").string() == "queued" || generation.at("state").string() == "running")
        << generation.stringify();
    EXPECT_GT(generation.at("totalFunctions").integer(), 0);
    EXPECT_LE(generation.at("completedFunctions").integer(), generation.at("totalFunctions").integer());

    const auto snapshot = isolated_service.handle("workspace/load", object({}));
    EXPECT_EQ(snapshot.at("backendVersion").string(), "recode-cpp23/1.0");
    EXPECT_FALSE(snapshot.at("backendBuildTimestamp").string().empty());
    EXPECT_EQ(snapshot.at("project").at("state").string(), "open");
    EXPECT_FALSE(snapshot.at("image").at("imageId").string().empty());
    const auto close_started = std::chrono::steady_clock::now();
    EXPECT_EQ(isolated_service.handle("project/close", object({})).at("state").string(), "closed");
    EXPECT_LT(std::chrono::steady_clock::now() - close_started, std::chrono::seconds{5})
        << "Project close must cancel a source worker waiting for durable artifact publication";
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
