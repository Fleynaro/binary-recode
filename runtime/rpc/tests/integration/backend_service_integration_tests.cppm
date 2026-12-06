// Module purpose: Exports the shared PE-backed BackendService fixture used by native RPC integration cases.
// It owns suite-scoped project setup, analyzer selection, cached fixture lookups, and teardown; focused test modules
// import this interface and its re-exported test-only collaborators to exercise the production dispatcher.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

export module recode.runtime.rpc.backend_service.integration_tests;

import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.runtime.rpc.service.runtime_patch;
import recode.runtime.rpc.service.source.tree;
import recode.runtime.rpc.service.source.function_artifact_builder;
import recode.runtime.rpc.tests.pdb_symbol_resolver;
import recode.core;
import recode.core.debugger;
import recode.core.pcode_opcode;
import recode.patch;
import recode.patch.snapshot_test_runtime;
import recode.test_report_snapshots;
import std;

export import recode.runtime.rpc.backend_service.integration_test_helpers;
export import recode.runtime.rpc.backend_service.integration_debug_cleanup;
export import recode.runtime.rpc.backend_service.integration_runtime_patch_handle;
export import recode.runtime.rpc.backend_service.integration_runtime_patch_process;
export import recode.runtime.rpc.backend_service.integration_runtime_patch_directory;
export import recode.runtime.rpc.backend_service.integration_project_directory;
export import recode.runtime.rpc.backend_service.integration_listing_breakpoint_cleanup;
export import recode.runtime.rpc.backend_service.integration_attach_target;
export import recode.runtime.rpc.backend_service.integration_http_rpc_client;

namespace recode::runtime::rpc::tests {
/// Provides one real PE-backed BackendService to every RPC integration test.
export class BackendServiceIntegrationTest : public ::testing::Test {
protected:
    /// Creates the native service with process-resolved SQLite settings and loads the real executable once per suite.
    static void SetUpTestSuite() {
        fixture_path_for_general_tests_ = std::filesystem::path(RECODE_RUNTIME_RPC_FIXTURE_PATH);
        fixture_path_ = fixture_path_for_general_tests_;
        snapshot_fixture_path_ = std::filesystem::path(RECODE_RUNTIME_RPC_SNAPSHOT_FIXTURE_PATH);
        const auto process_id =
#ifdef _WIN32
            static_cast<std::uint64_t>(GetCurrentProcessId());
#else
            static_cast<std::uint64_t>(::getpid());
#endif
        suite_token_ = std::to_string(process_id) + "-" +
                       std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        // Nested MSVC build logs exceed legacy Windows path limits unless the shared integration root stays short.
        project_root_ = std::filesystem::temp_directory_path() / ("rrpc-" + suite_token_);
        std::error_code error;
        make_tree_writable(project_root_);
        std::filesystem::remove_all(project_root_, error);
        std::filesystem::create_directories(project_root_, error);
        if (error) {
            setup_error_ = "Unable to create integration project root: " + error.message();
            return;
        }
        project_roots_.push_back(project_root_);
        fixture_project_root_count_ = 0U;
        if (!std::filesystem::is_regular_file(fixture_path_) || !std::filesystem::is_regular_file(snapshot_fixture_path_)) {
            setup_error_ = "A real RPC fixture is missing: compact='" + fixture_path_.string() + "', snapshot='" +
                           snapshot_fixture_path_.string() + "'";
            return;
        }
        service_ = std::make_unique<BackendService>(DebuggerSessionHosting::managed_workers,
                                                    runtime_rpc_test_sqlite_configuration());
        try {
            const auto response =
                service_->handle("project/create", object({{"project", object({{"id", "rpc-real-project"},
                                                                               {"name", "RPC real integration project"},
                                                                               {"rootPath", project_root_.string()},
                                                                               {"binaryPath", fixture_path_.string()},
                                                                               {"architecture", "x86-64"},
                                                                               {"compiler", "windows-msvc"},
                                                                               {"fixtureProfile", "test-analyzers-integration"},
                                                                               {"analysisComplete", false}})}}));
            if (response.at("state").string() != "open")
                setup_error_ = "project/create did not return an open project";
        } catch (const std::exception& error_exception) {
            setup_error_ = "project/create failed: " + std::string(error_exception.what());
        } catch (...) {
            setup_error_ = "project/create failed with an unknown exception";
        }
    }

    /// Closes the service and removes generated readonly files after the suite, naming any leftover tree on failure.
    static void TearDownTestSuite() {
        service_.reset();
        std::error_code error;
        std::filesystem::path failed_root;
        for (const auto& root : project_roots_) {
            constexpr std::size_t cleanup_attempt_count = 20U;
            for (std::size_t attempt = 0U; attempt < cleanup_attempt_count; ++attempt) {
                error.clear();
                make_tree_writable(root);
                std::filesystem::remove_all(root, error);
                if (!error)
                    break;
                // A generated MSVC test executable can briefly keep its PDB open after CTest observes process exit.
                // Retry the same bounded cleanup so that this transient Windows handle does not fail the RPC suite.
                if (attempt + 1U < cleanup_attempt_count)
                    std::this_thread::sleep_for(std::chrono::milliseconds{100});
            }
            if (error) {
                failed_root = root;
                break;
            }
        }
        if (error) {
            std::string remaining_entries;
            std::error_code scan_error;
            std::size_t listed_entries{};
            for (const auto& entry : std::filesystem::recursive_directory_iterator(failed_root, scan_error)) {
                if (scan_error || listed_entries == 24U)
                    break;
                remaining_entries += (remaining_entries.empty() ? "" : ", ") +
                                     entry.path().lexically_relative(failed_root).generic_string();
                ++listed_entries;
            }
            ADD_FAILURE() << "Unable to clean integration project root '" << failed_root.string() << "': "
                          << error.message() << "; remaining entries: " << remaining_entries;
        }
    }

    /// Fails each scenario clearly when the one-time fixture setup did not complete.
    void SetUp() override {
        if (setup_error_.empty()) {
            select_fixture_for_current_test();
            if (setup_error_.empty())
                reopen_after_close();
        }
        ASSERT_TRUE(setup_error_.empty()) << setup_error_;
    }

    /// Uses the expanded static-CRT image for dense Listing, snapshot, PDB-name, function-report, source-map, local-type,
    /// and native source-edit regressions that require the exported entity-pointer prototype.
    /// @return No value; the shared project is closed and reopened against the selected fixture as needed.
    /// Failures are retained in `setup_error_` and reported by the fixture's normal setup assertion.
    static void select_fixture_for_current_test() {
        const auto* current_test = ::testing::UnitTest::GetInstance()->current_test_info();
        const std::string_view test_name = current_test == nullptr ? std::string_view{} : current_test->name();
        // These regressions need symbols and declarations present only in the expanded analyzer integration image.
        const bool needs_expanded_fixture =
            test_name.starts_with("SnapshotCreation") || test_name.starts_with("SnapshotLocalTypeAssignment") ||
            test_name.starts_with("GeneratedLocalArray") || test_name.starts_with("FunctionReportGeneration") ||
            test_name.starts_with("GeneratedSourceMaps") || test_name.starts_with("SourceBreakpointMapping") ||
            test_name.starts_with("PdbUniversal") ||
            test_name == "GeneratedGlobalRenamePropagatesAcrossFunctions" ||
            test_name.starts_with("ListingMaterializesDenseInstructions") ||
            test_name.starts_with("DependentLookup") ||
            test_name == "NamespaceRenamePersistsAcrossNestedAndAncestorSourceRefreshes" ||
            test_name == "GeneratedCallInstructionMapsToCallExpression" ||
            test_name == "SparseModeInstructionMappingsUseExactOperationStatementOwners" ||
            test_name == "SnapshotTargetMetadataUsesPdbRecoveredMemberAbi" ||
            test_name == "GeneratedFunctionParameterRenameUsesStableSourceMapIdentity" ||
            test_name == "RepeatedImplicitParameterRenamePreservesCanonicalName" ||
            test_name == "GeneratedLocalSymbolRenameAndTypeAssignmentUsesStableIdentity" ||
            test_name == "OrdinaryFunctionPrototypeCanBeReplacedAndRestored" ||
            test_name == "NonresidentFunctionPrototypeMutationUsesBoundedSnapshot" ||
            test_name == "GenericSourceFileSharesTypeFunctionAndGlobalMembers" ||
            test_name == "RuntimePatchArtifactRpcCreatesCallbackSourceAndSnapshotAdapter" ||
            test_name == "GeneratedFunctionHeadersImportUsedPrimitiveAliases" ||
            test_name == "MasmCallRefreshesCalledFunctionCompanions";
        const auto& desired_fixture = needs_expanded_fixture ? snapshot_fixture_path_ : fixture_path_for_general_tests_;
        if (fixture_path_ == desired_fixture)
            return;

        try {
            const auto status = service().handle("project/status", object({}));
            if (status.at("state").string() == "open") {
                const auto closed = service().handle("project/close", object({}));
                if (closed.at("state").string() != "closed")
                    throw std::runtime_error("project/close did not close the current fixture");
            }
            // Fixture binaries have different address inventories. Reusing the same event-store root carries
            // generated-source memberships and queued artifacts from the previous image into the next one.
            project_root_ = std::filesystem::temp_directory_path() /
                            ("rrpc-" + suite_token_ + "-fixture-" + std::to_string(++fixture_project_root_count_));
            std::error_code root_error;
            std::filesystem::create_directories(project_root_, root_error);
            if (root_error)
                throw std::runtime_error("Unable to create a clean project root for the selected fixture: " +
                                         root_error.message());
            project_roots_.push_back(project_root_);
            fixture_path_ = desired_fixture;
            // Analysis state belongs to the selected input image, so fixture changes must invalidate the suite cache.
            analyzed_ = false;
            analysis_error_.clear();
            analyzed_snapshot_function_names_.clear();
        } catch (const std::exception& error) {
            setup_error_ = "Unable to select the integration fixture for the current test: " + std::string(error.what());
        } catch (...) {
            setup_error_ = "Unable to select the integration fixture for the current test: unknown RPC failure";
        }
    }

    /// Reopens the persisted real project only when a shuffled test follows the close scenario.
    static void reopen_after_close() {
        if (service().handle("project/status", object({})).at("state").string() == "open")
            return;
        try {
            std::error_code error;
            project_root_ = std::filesystem::temp_directory_path() /
                            ("rrpc-open-" + suite_token_ + "-" + std::to_string(++reopen_count_));
            std::filesystem::create_directories(project_root_, error);
            if (error)
                throw std::runtime_error("Unable to create reopened project root: " + error.message());
            project_roots_.push_back(project_root_);
            static_cast<void>(
                service().handle("project/create", object({{"project", object({{"id", "rpc-real-project"},
                                                                               {"name", "RPC real integration project"},
                                                                               {"rootPath", project_root_.string()},
                                                                               {"binaryPath", fixture_path_.string()},
                                                                               {"architecture", "x86-64"},
                                                                               {"compiler", "windows-msvc"},
                                                                               {"fixtureProfile", "test-analyzers-integration"},
                                                                               {"analysisComplete", false}})}})));
            analyzed_ = false;
            analysis_error_.clear();
            analysis_result_ = JsonValue{};
            analyzed_snapshot_function_names_.clear();
        } catch (const std::exception& error) {
            setup_error_ = "Unable to reopen project after close: " + std::string(error.what());
        }
    }

    /// Returns the shared service after suite setup has loaded the fixture.
    [[nodiscard]] static BackendService& service() {
        if (!service_)
            throw std::runtime_error("shared RPC service is not initialized");
        return *service_;
    }

    /// Returns whether one generic generated-source file contains the requested entity role.
    [[nodiscard]] static bool source_file_has_member(const JsonValue& file, std::string_view entity_kind,
                                                    std::string_view entity_id, std::string_view role) {
        const auto* members = file.find("members");
        return members != nullptr && members->is_array() &&
               std::ranges::any_of(members->array(), [&](const JsonValue& member) {
                   return member.at("entityKind").string() == entity_kind &&
                          member.at("entityId").string() == entity_id && member.at("role").string() == role;
               });
    }

    /// Returns whether one generic generated-source file contains any member with the requested kind and role.
    [[nodiscard]] static bool source_file_has_member(const JsonValue& file, std::string_view entity_kind,
                                                    std::string_view role) {
        const auto* members = file.find("members");
        return members != nullptr && members->is_array() &&
               std::ranges::any_of(members->array(), [&](const JsonValue& member) {
                   return member.at("entityKind").string() == entity_kind && member.at("role").string() == role;
               });
    }

    /// Starts a durable profile and waits for the analysis lane to settle its task.
    /// @param params Validated analysis/start request whose analyzer selection remains unchanged across retries.
    /// @return The queue-acceptance response returned by analysis/start.
    /// @throws std::exception If admission fails, the durable task fails, or it does not settle within 60 seconds.
    [[nodiscard]] static JsonValue start_analysis_when_idle(JsonValue params) {
        return start_analysis_when_idle(service(), std::move(params));
    }

    /// Starts analysis on an explicit service and observes its durable queue record.
    /// @param backend Independent backend instance whose analysis run may still be draining after project creation.
    /// @param params Validated analysis/start request whose analyzer selection remains unchanged across retries.
    /// @return The queue-acceptance response returned by analysis/start.
    /// @throws std::exception If admission fails, the durable task fails, or it does not settle within 60 seconds.
    [[nodiscard]] static JsonValue start_analysis_when_idle(BackendService& backend, JsonValue params) {
        const auto accepted = backend.handle("analysis/start", params);
        if (!accepted.at("taskId").is_integer() || accepted.at("taskId").integer() <= 0 ||
            (accepted.at("status").string() != "queued" && accepted.at("status").string() != "running"))
            throw std::runtime_error("analysis/start did not return a valid queued task: " + accepted.stringify());
        const auto task_id = accepted.at("taskId").integer();
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
        while (std::chrono::steady_clock::now() < deadline) {
            const auto page = backend.handle(
                "taskQueue/list", object({{"queue", "analysis"}, {"afterTaskId", task_id + 1},
                                          {"limit", std::int64_t{1}}, {"taskKind", "analysis_run"}}));
            const auto& tasks = page.at("tasks").array();
            const auto task = std::ranges::find_if(tasks, [&](const JsonValue& row) {
                return row.at("taskId").integer() == task_id;
            });
            if (task == tasks.end())
                throw std::runtime_error("Analysis task disappeared from durable queue history");
            const auto status = task->at("status").string();
            if (status == "completed")
                return accepted;
            if (status == "failed" || status == "cancelled" || status == "superseded") {
                const auto* error = task->find("lastError");
                throw std::runtime_error("Durable analysis task " + status +
                                         (error == nullptr ? std::string{} : ": " + error->string()));
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        }
        throw std::runtime_error("Timed out waiting for durable analysis task #" + std::to_string(task_id));
    }

    /// Requests or reuses project-wide source generation before checking generated files, even when no native
    /// artifacts are pending: source-file publication has its own durable work and is not implied by an empty backlog.
    /// @return A refreshed generated-source tree after the queue coordinator and children complete.
    /// @throws std::runtime_error If queue work reports errors or remains active past the bounded test wait.
    [[nodiscard]] static JsonValue wait_for_generated_source_tree() {
        return wait_for_generated_source_tree(service());
    }

    /// Waits for the asynchronous source worker owned by an explicit backend service.
    /// @param backend Backend whose project should materialize its generated source artifacts.
    /// @param timeout Maximum time allowed for queued source work to finish.
    /// @return A refreshed generated-source tree whose function artifacts have been materialized.
    /// @throws std::runtime_error If generation reports errors or remains active past the bounded test wait.
    [[nodiscard]] static JsonValue wait_for_generated_source_tree(BackendService& backend,
                                                                 std::chrono::seconds timeout = std::chrono::seconds{60},
                                                                 bool ensure_current_files = true) {
        const auto deadline = std::chrono::steady_clock::now() + timeout;
        auto before = backend.handle("taskQueue/status", object({}));
        while (!before.at("decompilationWork").at("ready").boolean() &&
               std::chrono::steady_clock::now() < deadline) {
            std::this_thread::sleep_for(std::chrono::milliseconds{50});
            before = backend.handle("taskQueue/status", object({}));
        }
        if (!before.at("decompilationWork").at("ready").boolean())
            throw std::runtime_error("Function indexing did not finish before the generated-source wait expired");
        if (before.at("decompilationWork").at("pendingFunctions").integer() > 0 || ensure_current_files) {
            const auto started = backend.handle("taskQueue/startDecompileAll", object({}));
            const auto task_id = started.at("taskId").integer();
            JsonValue status;
            while (std::chrono::steady_clock::now() < deadline) {
                std::this_thread::sleep_for(std::chrono::milliseconds{50});
                const auto queue_status = backend.handle("taskQueue/status", object({}));
                const auto& task = queue_status.at("projectDecompilationTask");
                if (!task.is_object() || task.at("taskId").integer() != task_id)
                    throw std::runtime_error("Project-wide decompilation task disappeared from task history");
                status = task;
                const auto runs = backend.handle("taskQueue/runs",
                                                 object({{"taskId", task_id}, {"limit", std::int64_t{20}}}));
                const auto run = std::ranges::find_if(runs.at("runs").array(), [&](const auto& candidate) {
                    return candidate.at("runId").integer() == status.at("currentRunId").integer();
                });
                if (run != runs.at("runs").array().end()) {
                    const auto run_status = run->at("status").string();
                    const auto task_status = status.at("status").string();
                    if (run_status == "completed" && task_status == "completed")
                        break;
                    if (run_status == "failed" || run_status == "cancelled" || run_status == "superseded")
                        throw std::runtime_error("Project-wide decompilation run failed: " + run->stringify());
                    if (task_status == "failed" || task_status == "cancelled" || task_status == "superseded")
                        throw std::runtime_error("Project-wide decompilation task ended as " + task_status + ": " +
                                                 status.stringify());
                }
            }
            if (status.at("status").string() != "completed") {
                const auto runs = backend.handle("taskQueue/runs",
                                                 object({{"taskId", task_id}, {"limit", std::int64_t{20}}}));
                const auto tasks = backend.handle("taskQueue/list",
                                                  object({{"taskKind", "source_refresh"}, {"status", "all"},
                                                          {"limit", std::int64_t{100}}}));
                const auto file_tasks = backend.handle("taskQueue/list",
                                                       object({{"taskKind", "regenerate_source_file"},
                                                               {"status", "all"}, {"limit", std::int64_t{100}}}));
                JsonValue::Array file_errors;
                for (const auto& file_task : file_tasks.at("tasks").array())
                    if (file_task.find("lastError") != nullptr)
                        file_errors.push_back(file_task);
                throw std::runtime_error("Project-wide decompilation did not complete: " + status.stringify() +
                                         "; runs=" + runs.stringify() + "; taskHistory=" + tasks.stringify() +
                                         "; sourceFileErrors=" + JsonValue{std::move(file_errors)}.stringify());
            }
        }

        static_cast<void>(backend.handle("source/tree", object({{"backgroundGeneration", true}})));
        auto source_generation = backend.handle("source/tree/status", object({}));
        while ((source_generation.at("state").string() == "queued" ||
                source_generation.at("state").string() == "running") &&
               std::chrono::steady_clock::now() < deadline) {
            std::this_thread::sleep_for(std::chrono::milliseconds{50});
            source_generation = backend.handle("source/tree/status", object({}));
        }
        if (source_generation.at("state").string() == "partial")
            throw std::runtime_error("Generated source tree reported publication errors: " +
                                     source_generation.stringify());
        if (source_generation.at("state").string() == "queued" ||
            source_generation.at("state").string() == "running")
            throw std::runtime_error("Generated source tree did not finish before the test wait expired: " +
                                     source_generation.stringify());
        return backend.handle("source/tree", object({{"backgroundGeneration", true}}));
    }

    /// Waits for the latest entity-impact coordinator to finish its function and unique-file phases.
    /// @param timeout Maximum time to wait for the coordinator and its child source-file tasks.
    /// @return The terminal coordinator row.
    /// @throws std::runtime_error if no coordinator exists, it fails, or the wait expires.
    [[nodiscard]] static JsonValue wait_for_latest_source_refresh(
        BackendService& backend, std::chrono::seconds timeout = std::chrono::seconds{180},
        std::int64_t minimum_task_id_exclusive = 0) {
        const auto deadline = std::chrono::steady_clock::now() + timeout;
        JsonValue last_page;
        while (std::chrono::steady_clock::now() < deadline) {
            last_page = backend.handle(
                "taskQueue/list", object({{"taskKind", "source_refresh"}, {"status", "all"},
                                          {"limit", std::int64_t{100}}}));
            const JsonValue* latest = nullptr;
            for (const auto& task : last_page.at("tasks").array()) {
                if (task.at("taskName").string() != "Refresh changed source dependencies")
                    continue;
                if (task.at("taskId").integer() <= minimum_task_id_exclusive)
                    continue;
                if (latest == nullptr || task.at("taskId").integer() > latest->at("taskId").integer())
                    latest = &task;
            }
            if (latest != nullptr) {
                const auto status = latest->at("status").string();
                if (status == "completed")
                    return *latest;
                if (status == "failed" || status == "cancelled" || status == "superseded")
                    throw std::runtime_error("Source-refresh coordinator ended as " + status + ": " +
                                             latest->stringify());
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        }
        throw std::runtime_error("Timed out waiting for the source-refresh coordinator: " + last_page.stringify());
    }

    /// Waits for the active fixture backend's latest entity-impact coordinator.
    [[nodiscard]] static JsonValue wait_for_latest_source_refresh(
        std::chrono::seconds timeout = std::chrono::seconds{180}) {
        return wait_for_latest_source_refresh(service(), timeout);
    }

    /// Waits until one durable source-file task for the exact indexed identity finishes.
    /// @param backend Backend whose source-file task is being observed.
    /// @param source_file_id Stable typed owner identity used by the one-file regeneration task.
    /// @param minimum_updated_at_ms Ignore a prior terminal run when a later mutation reused its global task row.
    /// @param timeout Maximum time to wait for the selected source file task.
    /// @return The completed task row.
    [[nodiscard]] static JsonValue wait_for_source_file_regeneration(
        BackendService& backend, std::string_view source_file_id, std::int64_t minimum_updated_at_ms = 0,
        std::chrono::seconds timeout = std::chrono::seconds{60}) {
        const auto deadline = std::chrono::steady_clock::now() + timeout;
        const auto task_name = "Regenerate source file: " + std::string{source_file_id};
        JsonValue last_page;
        while (std::chrono::steady_clock::now() < deadline) {
            last_page = backend.handle(
                "taskQueue/list", object({{"taskKind", "regenerate_source_file"}, {"status", "all"},
                                          {"query", std::string{source_file_id}}, {"limit", std::int64_t{100}}}));
            const JsonValue* latest_task{};
            for (const auto& row : last_page.at("tasks").array()) {
                if (row.at("taskName").string() != task_name ||
                    row.at("updatedAtMs").integer() < minimum_updated_at_ms)
                    continue;
                if (latest_task == nullptr || row.at("updatedAtMs").integer() > latest_task->at("updatedAtMs").integer() ||
                    (row.at("updatedAtMs").integer() == latest_task->at("updatedAtMs").integer() &&
                     row.at("taskId").integer() > latest_task->at("taskId").integer()))
                    latest_task = std::addressof(row);
            }
            if (latest_task != nullptr) {
                const auto status = latest_task->at("status").string();
                if (status == "completed")
                    return *latest_task;
                if (status == "failed" || status == "cancelled" || status == "superseded")
                    throw std::runtime_error("Source-file regeneration ended as " + status + ": " +
                                             latest_task->stringify());
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        }
        throw std::runtime_error("Timed out waiting for source-file regeneration of " + task_name + ": " +
                                 last_page.stringify());
    }

    /// Waits for one path-indexed source layout to be registered by a queued function/header preparation stage.
    /// @param backend Backend whose generated source file should become queryable.
    /// @param relative_path Stable project-relative generated-source path.
    /// @param timeout Maximum time allowed for its owning queue stage to commit the layout.
    /// @return The generic generated-file layout, including its stable file ID and absolute path.
    /// @throws std::runtime_error If the path remains absent past the bounded wait.
    [[nodiscard]] static JsonValue wait_for_generated_source_file_layout(
        BackendService& backend, std::string_view relative_path,
        std::chrono::seconds timeout = std::chrono::seconds{180}) {
        const auto deadline = std::chrono::steady_clock::now() + timeout;
        std::string last_error;
        while (std::chrono::steady_clock::now() < deadline) {
            try {
                return backend.handle("source/file/get", object({{"relativePath", std::string{relative_path}}}));
            } catch (const std::exception& error) {
                last_error = error.what();
                if (const auto queued_function_id = queued_source_function_id(last_error)) {
                    wait_for_decompilation_task(backend, *queued_function_id, deadline);
                    continue;
                }
                const bool layout_not_registered = last_error.find("Unknown generated source file") != std::string::npos;
                const bool snapshot_temporarily_unavailable =
                    last_error.find("Unable to pin a consistent generated-source layout snapshot") !=
                    std::string::npos;
                if (!layout_not_registered && !snapshot_temporarily_unavailable)
                    throw;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        }
        throw std::runtime_error("Timed out waiting for generated source layout " + std::string{relative_path} +
                                 ": " + last_error);
    }

    /// Waits until the impact coordinator has completed its function-artifact phase and regenerated the owning files.
    /// @param function_id Stable identity of the function whose source output must become current.
    /// @return A source-tree snapshot reporting the selected function source as materialized.
    /// @throws std::runtime_error If the function is absent or queue publication does not finish in time.
    [[nodiscard]] static JsonValue wait_for_function_source_files(
        std::string_view function_id, std::chrono::seconds timeout = std::chrono::seconds{180}) {
        return wait_for_function_source_files(service(), function_id, timeout);
    }

    /// Waits for one selected function's source outputs using the supplied backend instance.
    /// @param backend Backend whose selected function files should be regenerated.
    /// @param function_id Stable function identity whose source output must become current.
    /// @param timeout Maximum time allowed for function and file tasks to finish.
    /// @return A source-tree snapshot reporting the selected function files as materialized.
    [[nodiscard]] static JsonValue wait_for_function_source_files(
        BackendService& backend, std::string_view function_id,
        std::chrono::seconds timeout = std::chrono::seconds{180}) {
        const auto deadline = std::chrono::steady_clock::now() + timeout;
        JsonValue last_task_page;
        JsonValue last_tree;
        JsonValue last_file_task_page;
        JsonValue last_matching_coordinator{nullptr};
        JsonValue last_coordinator_page;
        std::string last_layout_lookup_error;
        while (std::chrono::steady_clock::now() < deadline) {
            last_task_page = backend.handle(
                "taskQueue/list", object({{"functionIdPrefix", std::string{function_id}}, {"limit", std::int64_t{100}}}));
            const JsonValue* latest_task = nullptr;
            for (const auto& task : last_task_page.at("tasks").array()) {
                if (task.at("functionId").string() != function_id ||
                    task.at("kind").string() != "decompile_function")
                    continue;
                if (latest_task == nullptr || task.at("taskId").integer() > latest_task->at("taskId").integer())
                    latest_task = &task;
            }
            if (latest_task != nullptr) {
                const auto task_status = latest_task->at("status").string();
                if (task_status == "pending" || task_status == "running" || task_status == "retry_wait") {
                    std::this_thread::sleep_for(std::chrono::milliseconds{25});
                    continue;
                }
                if (task_status == "failed" || task_status == "cancelled" || task_status == "superseded")
                    throw std::runtime_error("Latest source task ended as " + task_status + ": " +
                                             latest_task->stringify());

            }
            // Source-tree publication can admit a new coordinator after the entity refresh initially completes.
            // Keep coordinator state for diagnostics and for a selected file that has not been admitted yet; an
            // unrelated project's active coordinator must not hold this function's bounded wait open.
            last_coordinator_page = backend.handle(
                "taskQueue/list", object({{"taskKind", "source_refresh"}, {"status", "all"},
                                          {"limit", std::int64_t{100}}}));
            const JsonValue* matching_coordinator{};
            const JsonValue* active_coordinator{};
            const JsonValue* retry_wait_coordinator{};
            for (const auto& task : last_coordinator_page.at("tasks").array()) {
                if (task.at("taskName").string() != "Refresh changed source dependencies")
                    continue;
                if (matching_coordinator == nullptr ||
                    task.at("taskId").integer() > matching_coordinator->at("taskId").integer())
                    matching_coordinator = &task;
                const auto coordinator_status = task.at("status").string();
                if ((coordinator_status == "pending" || coordinator_status == "running") &&
                    (active_coordinator == nullptr ||
                     task.at("taskId").integer() > active_coordinator->at("taskId").integer()))
                    active_coordinator = &task;
                else if (coordinator_status == "retry_wait" &&
                         (retry_wait_coordinator == nullptr ||
                          task.at("taskId").integer() > retry_wait_coordinator->at("taskId").integer()))
                    retry_wait_coordinator = &task;
            }
            if (matching_coordinator != nullptr) {
                last_matching_coordinator = *matching_coordinator;
            }
            if (retry_wait_coordinator != nullptr)
                last_matching_coordinator = *retry_wait_coordinator;
            if (matching_coordinator != nullptr) {
                const auto coordinator_status = matching_coordinator->at("status").string();
                if (coordinator_status == "failed" || coordinator_status == "cancelled" ||
                    coordinator_status == "superseded")
                    throw std::runtime_error("Source-refresh coordinator did not materialize its files: " +
                                             matching_coordinator->stringify());
            }
            last_tree = backend.handle("source/tree", object({}));
            const auto source_file = std::ranges::find_if(last_tree.at("files").array(), [&](const auto& file) {
                return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", function_id, "definition");
            });
            if (source_file == last_tree.at("files").array().end() &&
                (active_coordinator != nullptr || retry_wait_coordinator != nullptr)) {
                std::this_thread::sleep_for(std::chrono::milliseconds{25});
                continue;
            }
            if (source_file == last_tree.at("files").array().end())
                throw std::runtime_error(
                    "Generated source inventory does not contain function " + std::string{function_id} +
                    "; indexed files=" + std::to_string(last_tree.at("files").array().size()) +
                    "; function task page=" + last_task_page.stringify() +
                    "; latest source coordinator=" + last_matching_coordinator.stringify() +
                    "; source tree status=" + backend.handle("source/tree/status", object({})).stringify() +
                    "; queue counts=" + backend.handle("taskQueue/status", object({})).at("counts").stringify());
            const auto header_file = std::ranges::find_if(last_tree.at("files").array(), [&](const auto& file) {
                return file.at("kind").string() == "header" && source_file_has_member(file, "function", function_id, "declaration");
            });
            bool regeneration_tasks_complete = true;
            bool tree_layout_was_superseded{};
            for (const auto* file : {std::addressof(*source_file),
                                     header_file == last_tree.at("files").array().end()
                                         ? nullptr
                                         : std::addressof(*header_file)}) {
                if (file == nullptr)
                    continue;
                JsonValue layout{nullptr};
                try {
                    layout = backend.handle(
                        "source/file/get", object({{"relativePath", file->at("relativePath").string()}}));
                } catch (const std::exception& error) {
                    // A namespace/layout refresh can commit between source/tree and this bounded file lookup.
                    // Re-read the inventory on the next iteration instead of treating the superseded path as a
                    // permanent publication failure.
                    if (std::string_view{error.what()}.find("Unknown generated source file at relative path") ==
                        std::string_view::npos)
                        throw;
                    last_layout_lookup_error = error.what();
                    tree_layout_was_superseded = true;
                    break;
                }
                const auto file_id = layout.at("fileId").string();
                last_file_task_page = backend.handle(
                    "taskQueue/list", object({{"taskKind", "regenerate_source_file"}, {"status", "all"},
                                              {"query", file_id}, {"limit", std::int64_t{20}}}));
                const auto task_name = "Regenerate source file: " + file_id;
                const auto file_task = std::ranges::find_if(last_file_task_page.at("tasks").array(),
                                                             [&](const auto& task) {
                                                                 return task.at("taskName").string() == task_name;
                                                             });
                if (file_task == last_file_task_page.at("tasks").array().end()) {
                    if (!file->at("materialized").boolean()) {
                        if (active_coordinator != nullptr || retry_wait_coordinator != nullptr) {
                            regeneration_tasks_complete = false;
                            continue;
                        }
                        throw std::runtime_error("Source-refresh coordinator completed without admitting file " +
                                                 task_name + ": " + last_file_task_page.stringify() +
                                                 "; coordinator=" + last_matching_coordinator.stringify() +
                                                 "; coordinator-page=" + last_coordinator_page.stringify() +
                                                 "; function-page=" + last_task_page.stringify());
                    }
                    continue;
                }
                const auto file_status = file_task->at("status").string();
                if (file_status == "failed" || file_status == "cancelled" || file_status == "superseded")
                {
                    std::string generated_source_check;
                    try {
                        const auto generated =
                            backend.handle("decompiler/get", object({{"functionId", std::string{function_id}}}));
                        generated_source_check = "source-bytes=" +
                                                 std::to_string(generated.at("source").string().size());
                    } catch (const std::exception& error) {
                        generated_source_check = "source-error=" + std::string{error.what()};
                    }
                    throw std::runtime_error("Source-file regeneration ended as " + file_status + ": " +
                                             file_task->stringify() + "; coordinator=" +
                                             last_matching_coordinator.stringify() + "; function-page=" +
                                             last_task_page.stringify() + "; generated-source=" +
                                             generated_source_check);
                }
                if (file_status == "pending" || file_status == "running" || file_status == "retry_wait")
                    regeneration_tasks_complete = false;
            }
            if (tree_layout_was_superseded) {
                std::this_thread::sleep_for(std::chrono::milliseconds{25});
                continue;
            }
            const auto has_durable_file = [](const JsonValue& file) {
                if (!file.at("materialized").boolean())
                    return false;
                std::error_code error;
                return std::filesystem::is_regular_file(
                    std::filesystem::path{file.at("absolutePath").string()}, error);
            };
            if (has_durable_file(*source_file) &&
                (header_file == last_tree.at("files").array().end() || has_durable_file(*header_file)) &&
                regeneration_tasks_complete)
                return last_tree;
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        }
        const auto source_status = backend.handle("source/tree/status", object({}));
        const auto queue_status = backend.handle("taskQueue/status", object({}));
        const auto coordinator_page = backend.handle(
            "taskQueue/list", object({{"taskKind", "source_refresh"}, {"status", "all"},
                                      {"limit", std::int64_t{100}}}));
        JsonValue file_status{nullptr};
        if (last_tree.is_object() && last_tree.find("files") != nullptr && last_tree.at("files").is_array()) {
            const auto source_file = std::ranges::find_if(last_tree.at("files").array(), [&](const auto& file) {
                return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", function_id, "definition");
            });
            const auto header_file = std::ranges::find_if(last_tree.at("files").array(), [&](const auto& file) {
                return file.at("kind").string() == "header" && source_file_has_member(file, "function", function_id, "declaration");
            });
            const auto file_details = [](const auto& file, const auto& files) {
                if (file == files.end())
                    return JsonValue{nullptr};
                const std::filesystem::path path{file->at("absolutePath").string()};
                std::error_code error;
                const bool exists = std::filesystem::is_regular_file(path, error);
                std::error_code parent_error;
                const bool parent_exists = std::filesystem::is_directory(path.parent_path(), parent_error);
                return object({{"absolutePath", file->at("absolutePath")},
                               {"relativePath", file->at("relativePath")},
                               {"materialized", file->at("materialized")},
                               {"isRegularFile", exists},
                               {"parentIsDirectory", parent_exists},
                               {"statusError", error ? error.message() : std::string{}},
                               {"parentStatusError", parent_error ? parent_error.message() : std::string{}}});
            };
            file_status = object({{"source", file_details(source_file, last_tree.at("files").array())},
                                  {"header", file_details(header_file, last_tree.at("files").array())}});
        }
        throw std::runtime_error("Timed out waiting for durable source publication for " +
                                 std::string{function_id} + "; source status=" + source_status.stringify() +
                                 "; queue status=" + queue_status.stringify() + "; files=" + file_status.stringify() +
                                 "; source-refresh coordinators=" + coordinator_page.stringify() +
                                 "; source-file tasks=" + last_file_task_page.stringify() +
                                 "; function tasks=" +
                                 last_task_page.stringify() + "; stale layout lookup=" + last_layout_lookup_error);
    }

    /// Confirms a source refresh has a durable queue record without waiting for its asynchronous worker.
    /// @param function_id Stable identity of the function whose generated files were requested.
    /// @return Queue record for the selected function after source refresh admission.
    /// @throws std::runtime_error when the RPC returns without retaining the requested work in task history.
    [[nodiscard]] static JsonValue function_source_task(std::string_view function_id) {
        const auto page = service().handle(
            "taskQueue/list", object({{"functionIdPrefix", std::string{function_id}}, {"limit", std::int64_t{100}}}));
        const auto task = std::ranges::find_if(page.at("tasks").array(), [&](const auto& candidate) {
            return candidate.at("functionId").string() == function_id;
        });
        if (task == page.at("tasks").array().end())
            throw std::runtime_error("No durable queue record exists for function " + std::string{function_id} +
                                     ": " + page.stringify());
        return *task;
    }

    /// Returns the newest durable execution run for the permanent function task, or zero before its first enqueue.
    /// @param function_id Stable function identity whose source-generation task is being inspected.
    /// @return Monotonic run identity from the bounded run-history endpoint.
    [[nodiscard]] static std::int64_t latest_function_source_run_id(BackendService& backend,
                                                                   std::string_view function_id) {
        const auto page = backend.handle(
            "taskQueue/list", object({{"functionIdPrefix", std::string{function_id}}, {"limit", std::int64_t{100}}}));
        const auto task = std::ranges::find_if(page.at("tasks").array(), [&](const auto& candidate) {
            return candidate.at("functionId").string() == function_id &&
                   candidate.at("kind").string() == "decompile_function";
        });
        if (task == page.at("tasks").array().end())
            return 0;
        const auto runs = backend.handle(
            "taskQueue/runs", object({{"taskId", task->at("taskId")}, {"limit", std::int64_t{50}}}));
        std::int64_t latest_run_id{};
        for (const auto& run : runs.at("runs").array())
            if (run.at("runId").integer() > latest_run_id)
                latest_run_id = run.at("runId").integer();
        return latest_run_id;
    }

    [[nodiscard]] static std::int64_t latest_function_source_run_id(std::string_view function_id) {
        return latest_function_source_run_id(service(), function_id);
    }

    /// Waits for a new execution run of a permanent function task to publish its source after a mutation.
    /// @param function_id Stable function identity whose generated source should reflect the mutation.
    /// @param previous_run_id Latest run identity captured before the mutation RPC.
    /// @return The stable task row whose newer function run completed after regenerated files became current.
    /// @throws std::runtime_error when the bounded wait expires or the latest matching task fails.
    [[nodiscard]] static JsonValue wait_for_function_source_task_after(BackendService& backend,
                                                                       std::string_view function_id,
                                                                       std::int64_t previous_run_id) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{180};
        JsonValue last_page;
        while (std::chrono::steady_clock::now() < deadline) {
            last_page = backend.handle(
                "taskQueue/list", object({{"functionIdPrefix", std::string{function_id}},
                                          {"limit", std::int64_t{100}}}));
            const JsonValue* latest = nullptr;
            for (const auto& task : last_page.at("tasks").array()) {
                if (task.at("functionId").string() != function_id ||
                    task.at("kind").string() != "decompile_function")
                    continue;
                if (latest == nullptr || task.at("taskId").integer() > latest->at("taskId").integer())
                    latest = &task;
            }
            if (latest != nullptr) {
                const auto runs = backend.handle(
                    "taskQueue/runs", object({{"taskId", latest->at("taskId")}, {"limit", std::int64_t{20}}}));
                // taskQueue/list intentionally omits currentRunId; taskQueue/runs is already ordered newest first.
                const auto& run_history = runs.at("runs").array();
                const auto run = std::ranges::find_if(run_history, [&](const auto& candidate) {
                    return candidate.at("runId").integer() > previous_run_id;
                });
                if (run != run_history.end()) {
                    const auto status = run->at("status").string();
                    const auto task_status = latest->at("status").string();
                    if (status == "completed" && task_status == "completed") {
                        static_cast<void>(wait_for_function_source_files(backend, function_id));
                        return *latest;
                    }
                    if (status == "failed" || status == "cancelled" || status == "superseded")
                        throw std::runtime_error("Dependent source run ended as " + status + ": " + run->stringify());
                    if (task_status == "failed" || task_status == "cancelled" || task_status == "superseded")
                        throw std::runtime_error("Dependent source task ended as " + task_status + ": " +
                                                 latest->stringify());
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        }
        throw std::runtime_error("Timed out waiting for a post-mutation source task for " +
                                 std::string{function_id} + " after run " + std::to_string(previous_run_id) +
                                 ": " + last_page.stringify());
    }

    [[nodiscard]] static JsonValue wait_for_function_source_task_after(std::string_view function_id,
                                                                       std::int64_t previous_run_id) {
        return wait_for_function_source_task_after(service(), function_id, previous_run_id);
    }

    /// Waits for the latest durable decompilation task for one function to reach a terminal outcome.
    /// @param backend Backend that received the original request.
    /// @param function_id Stable function identity whose decompilation task is pending.
    /// @param deadline Shared bounded deadline for the caller's retry loop.
    /// @throws std::runtime_error if the task fails or does not complete before the deadline.
    static void wait_for_decompilation_task(BackendService& backend, std::string_view function_id,
                                            std::chrono::steady_clock::time_point deadline) {
        JsonValue last_page;
        while (std::chrono::steady_clock::now() < deadline) {
            last_page = backend.handle("taskQueue/list", object({{"limit", std::int64_t{100}},
                                                                   {"status", "all"},
                                                                   {"functionIdPrefix", std::string{function_id}}}));
            const JsonValue* newest_task{};
            for (const auto& candidate : last_page.at("tasks").array()) {
                if (candidate.at("functionId").string() != function_id ||
                    candidate.at("kind").string() != "decompile_function")
                    continue;
                if (newest_task == nullptr || candidate.at("taskId").integer() > newest_task->at("taskId").integer())
                    newest_task = &candidate;
            }
            if (newest_task != nullptr) {
                const auto runs = backend.handle(
                    "taskQueue/runs", object({{"taskId", newest_task->at("taskId")}, {"limit", std::int64_t{20}}}));
                if (!runs.at("runs").array().empty()) {
                    const auto& run = runs.at("runs").array().front();
                    const auto status = run.at("status").string();
                    if (status == "completed")
                        return;
                    if (status == "failed" || status == "cancelled" || status == "superseded") {
                        const auto* run_error = run.find("lastError");
                        const auto detail = run_error != nullptr && run_error->is_string() ? run_error->string() : status;
                        throw std::runtime_error("Decompilation run for " + std::string{function_id} + " ended as " +
                                                 detail);
                    }
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        }
        const auto queue_status = backend.handle("taskQueue/status", object({}));
        throw std::runtime_error("Timed out waiting for the decompilation task for " + std::string{function_id} +
                                 "; queue status=" + queue_status.stringify() +
                                 "; function tasks=" + last_page.stringify());
    }

    /// Extracts the function identity from the backend's documented asynchronous-source response.
    /// @param message RPC error text returned while a generated-source artifact is pending.
    /// @return Stable function ID when the error describes queued source generation; empty otherwise.
    [[nodiscard]] static std::optional<std::string> queued_function_id(std::string_view message,
                                                                      std::string_view queued_prefix) {
        if (!message.starts_with(queued_prefix))
            return std::nullopt;
        message.remove_prefix(queued_prefix.size());
        const auto end = message.find_first_of(" \t\r\n");
        const auto function_id = message.substr(0U, end);
        constexpr std::string_view identity_prefix{"function-"};
        const auto is_decimal = [](std::string_view value) {
            return !value.empty() && std::ranges::all_of(value, [](char character) {
                       return character >= '0' && character <= '9';
                   });
        };
        if (function_id.starts_with(identity_prefix) && is_decimal(function_id.substr(identity_prefix.size())))
            return std::string{function_id};

        constexpr std::string_view native_identity_prefix{"FUN_"};
        const auto is_hexadecimal = [](std::string_view value) {
            return !value.empty() && std::ranges::all_of(value, [](char character) {
                       return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f') ||
                              (character >= 'A' && character <= 'F');
                   });
        };
        if (function_id.starts_with(native_identity_prefix) &&
            is_hexadecimal(function_id.substr(native_identity_prefix.size())))
            return std::string{function_id};

        constexpr std::string_view imported_identity_prefix{"function:"};
        if (!function_id.starts_with(imported_identity_prefix))
            return std::nullopt;
        const auto imported_identity = function_id.substr(imported_identity_prefix.size());
        const auto separator = imported_identity.find(':');
        if (separator == std::string_view::npos)
            return std::nullopt;
        const auto address = imported_identity.substr(0U, separator);
        if (!address.starts_with("0x") || address.size() <= 2U ||
            !std::ranges::all_of(address.substr(2U), [](char character) {
                return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f') ||
                       (character >= 'A' && character <= 'F');
            }) ||
            !is_decimal(imported_identity.substr(separator + 1U)))
            return std::nullopt;
        return std::string{function_id};
    }

    /// Extracts the function identity from a generated-source queue response.
    /// @param message RPC error text returned while a generated-source artifact is pending.
    /// @return Stable function ID when the documented queue response is present; empty otherwise.
    [[nodiscard]] static std::optional<std::string> queued_source_function_id(std::string_view message) {
        return queued_function_id(message, "Function source is queued for asynchronous generation: ");
    }

    /// Waits for the durable worker when a nonblocking decompiler read reports that source was queued.
    /// @param backend Backend that received the original decompiler request.
    /// @param function_id Stable function identity whose decompiler document is requested.
    /// @return The completed decompiler document after its queued task publishes the artifact.
    /// @throws std::exception for any failure other than the documented asynchronous-pending response.
    [[nodiscard]] static JsonValue decompiler_get_when_ready(BackendService& backend,
                                                              std::string_view function_id) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{180};
        std::string last_pending_error;
        while (std::chrono::steady_clock::now() < deadline) {
            try {
                auto result = backend.handle("decompiler/get", object({{"functionId", std::string{function_id}}}));
                // The RPC contract reports normal queue admission as a successful JSON response, not an error.
                // Wait for the durable worker and retry so tests assert against the published artifact rather than
                // treating the expected temporary empty source as a completed decompilation.
                const auto* status = result.find("status");
                if (status == nullptr || !status->is_string() || status->string() != "queued")
                    return result;
                last_pending_error = "Function source is queued for asynchronous generation: " +
                                     std::string{function_id};
                wait_for_decompilation_task(backend, function_id, deadline);
            } catch (const std::exception& error) {
                const auto queued_function_id = queued_source_function_id(error.what());
                if (!queued_function_id)
                    throw;
                last_pending_error = error.what();
                wait_for_decompilation_task(backend, *queued_function_id, deadline);
            }
        }
        throw std::runtime_error("Timed out waiting for generated decompiler source for " +
                                 std::string{function_id} + ": " + last_pending_error);
    }

    /// Retries a function source-map read after its documented asynchronous artifact-generation response.
    /// @param backend Backend that received the original source-map request.
    /// @param params Source-map request containing the generated document path.
    /// @param function_id Stable identity of the function represented by that document.
    /// @return The resolved map after the function's durable artifact is available.
    /// @throws std::exception for failures other than the asynchronous-pending response.
    [[nodiscard]] static JsonValue source_map_when_ready(BackendService& backend, const JsonValue& params,
                                                         std::string_view function_id) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{180};
        std::string last_pending_error;
        while (std::chrono::steady_clock::now() < deadline) {
            try {
                return backend.handle("source/map", params);
            } catch (const std::exception& error) {
                const auto queued_function_id = queued_source_function_id(error.what());
                if (!queued_function_id)
                    throw;
                last_pending_error = error.what();
                wait_for_decompilation_task(backend, *queued_function_id, deadline);
                std::this_thread::sleep_for(std::chrono::milliseconds{25});
            }
        }
        throw std::runtime_error("Timed out waiting for the generated source map for " + std::string{function_id} +
                                 ": " + last_pending_error);
    }

    /// Retries instruction-to-source resolution while its owning function artifact is being regenerated.
    /// @param backend Backend that received the address-resolution request.
    /// @param params Static address request passed to `source/resolveAddress`.
    /// @param function_id Function expected to own the selected source range, used in timeout diagnostics.
    /// @return The resolved document/range after queued artifact work becomes visible.
    /// @throws std::exception for errors other than the documented asynchronous-pending response.
    [[nodiscard]] static JsonValue source_resolve_address_when_ready(BackendService& backend, const JsonValue& params,
                                                                     std::string_view function_id) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{180};
        std::string last_pending_error;
        while (std::chrono::steady_clock::now() < deadline) {
            try {
                return backend.handle("source/resolveAddress", params);
            } catch (const std::exception& error) {
                const auto queued_function_id = queued_source_function_id(error.what());
                if (!queued_function_id)
                    throw;
                last_pending_error = error.what();
                wait_for_decompilation_task(backend, *queued_function_id, deadline);
                std::this_thread::sleep_for(std::chrono::milliseconds{25});
            }
        }
        throw std::runtime_error("Timed out waiting to resolve source address for " + std::string{function_id} +
                                 ": " + last_pending_error);
    }

    /// Retries a generated function symbol-resolution request while its asynchronous artifact is pending.
    /// @param backend Backend that received the original source-symbol request.
    /// @param params Source-symbol request containing the document path and cursor position.
    /// @param function_id Stable identity of the function represented by that document.
    /// @return The resolved source symbol after its function artifact is available.
    /// @throws std::exception for failures other than the asynchronous-pending response.
    [[nodiscard]] static JsonValue source_resolve_symbol_when_ready(BackendService& backend, const JsonValue& params,
                                                                    std::string_view function_id) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{180};
        std::string last_pending_error;
        while (std::chrono::steady_clock::now() < deadline) {
            try {
                return backend.handle("source/resolveSymbol", params);
            } catch (const std::exception& error) {
                const auto queued_function_id = queued_source_function_id(error.what());
                if (!queued_function_id)
                    throw;
                last_pending_error = error.what();
                wait_for_decompilation_task(backend, *queued_function_id, deadline);
                std::this_thread::sleep_for(std::chrono::milliseconds{25});
            }
        }
        throw std::runtime_error("Timed out waiting to resolve a generated source symbol for " +
                                 std::string{function_id} + ": " + last_pending_error);
    }

    /// Retries one single-function RPC after the documented generated-source pending response.
    /// @param backend Backend that received the original request.
    /// @param method RPC method that reads or mutates the selected function's generated source state.
    /// @param params Original RPC parameters, replayed only after the prior call failed before source became ready.
    /// @param function_id Stable identity of the function whose source task is pending.
    /// @return The RPC response once the function's durable artifact is available.
    /// @throws std::exception for failures other than the asynchronous-pending response.
    [[nodiscard]] static JsonValue function_source_rpc_when_ready(BackendService& backend, std::string_view method,
                                                                  const JsonValue& params,
                                                                  std::string_view function_id) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{180};
        std::string last_pending_error;
        while (std::chrono::steady_clock::now() < deadline) {
            try {
                return backend.handle(method, params);
            } catch (const std::exception& error) {
                const auto queued_function_id = queued_source_function_id(error.what());
                if (!queued_function_id)
                    throw;
                last_pending_error = error.what();
                wait_for_decompilation_task(backend, *queued_function_id, deadline);
            }
        }
        throw std::runtime_error("Timed out waiting for function source before " + std::string{method} + " on " +
                                 std::string{function_id} + ": " + last_pending_error);
    }

    /// Retries a High-Pcode read only after its requested function's durable task has completed.
    /// @param backend Backend that received the request.
    /// @param params Single-function `highPcode/get` request.
    /// @return The completed High-Pcode graph.
    /// @throws std::exception for non-pending failures, task failures, or timeout.
    [[nodiscard]] static JsonValue high_pcode_get_when_ready(BackendService& backend, const JsonValue& params) {
        const auto* requested_function = params.find("functionId");
        if (requested_function == nullptr || !requested_function->is_string())
            throw std::invalid_argument("The test helper requires a single-function highPcode/get request");
        const auto& function_id = requested_function->string();
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{180};
        std::string last_pending_error;
        while (std::chrono::steady_clock::now() < deadline) {
            try {
                return backend.handle("highPcode/get", params);
            } catch (const std::exception& error) {
                const auto queued_function_id = queued_source_function_id(error.what());
                if (!queued_function_id)
                    throw;
                last_pending_error = error.what();
                wait_for_decompilation_task(backend, *queued_function_id, deadline);
            }
        }
        throw std::runtime_error("Timed out waiting for the High-Pcode graph for " + function_id + ": " +
                                 last_pending_error);
    }

    /// Retries a snapshot capture after its target or a directly called function is queued for decompilation.
    /// @param backend Backend that owns the trace and snapshot project.
    /// @param params Single-target `traceTestSnapshot/create` request.
    /// @return Snapshot capture result after the target's durable decompilation has completed.
    /// @throws std::exception for non-pending RPC failures, failed queue work, or timeout.
    [[nodiscard]] static JsonValue trace_test_snapshot_create_when_ready(BackendService& backend,
                                                                         const JsonValue& params) {
        const auto* requested_function = params.find("functionId");
        if (requested_function == nullptr || !requested_function->is_string())
            throw std::invalid_argument("The test helper only retries single-function snapshot requests");

        const auto& function_id = requested_function->string();
        constexpr std::string_view queued_target_message{
            "The function snapshot is queued for asynchronous decompilation"};
        constexpr std::string_view queued_callee_prefix{
            "Snapshot callee graph is queued for asynchronous decompilation: "};
        const auto pending_function_id = [&](const JsonValue& result) -> std::optional<std::string> {
            const auto* targets = result.find("targets");
            if (targets == nullptr || !targets->is_array())
                return std::nullopt;
            for (const auto& target : targets->array()) {
                const auto* status = target.find("status");
                const auto* diagnostics = target.find("diagnostics");
                if (status == nullptr || !status->is_string() || status->string() != "failed" ||
                    diagnostics == nullptr || !diagnostics->is_array())
                    continue;
                for (const auto& diagnostic : diagnostics->array()) {
                    const auto* message = diagnostic.find("message");
                    if (message == nullptr || !message->is_string())
                        continue;
                    if (message->string().find(queued_target_message) != std::string::npos)
                        return std::string{function_id};
                    if (const auto queued_id = queued_function_id(message->string(), queued_callee_prefix))
                        return queued_id;
                }
            }
            return std::nullopt;
        };

        // Schema preparation consumes the already published decompiler artifact. Waiting first avoids reopening and
        // replaying the trace for each pending response from traceTestSnapshot/create.
        static_cast<void>(decompiler_get_when_ready(backend, function_id));
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{180};
        JsonValue result;
        while (std::chrono::steady_clock::now() < deadline) {
            try {
                result = backend.handle("traceTestSnapshot/create", params);
            } catch (const std::exception& error) {
                const auto queued_id = queued_source_function_id(error.what());
                if (!queued_id)
                    throw;
                wait_for_decompilation_task(backend, *queued_id, deadline);
                std::this_thread::sleep_for(std::chrono::milliseconds{25});
                continue;
            }
            const auto queued_id = pending_function_id(result);
            if (!queued_id)
                return result;
            wait_for_decompilation_task(backend, *queued_id, deadline);
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        }
        throw std::runtime_error("Snapshot decompilation remained queued before capture for " + function_id +
                                 ": " + result.stringify());
    }

    /// Waits for preceding test cases' decompilation work so a fresh analyzer read can admit its listing scope.
    /// The RPC integration fixture shares one service across cases; background workers from a source-generation case
    /// can otherwise pin enough listing chunks to starve the next case's sequential analysis read.
    /// @throws std::runtime_error If queued work does not drain before the bounded wait expires.
    static void wait_for_background_decompilation_to_drain() {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{120};
        JsonValue last_status;
        JsonValue last_source_refresh_retries;
        do {
            last_status = service().handle("taskQueue/status", object({}));
            const auto& counts = last_status.at("counts");
            last_source_refresh_retries = service().handle(
                "taskQueue/list", object({{"taskKind", "source_refresh"}, {"status", "retry_wait"},
                                          {"limit", std::int64_t{100}}}));
            const auto retry_wait_source_refresh_count = last_source_refresh_retries.at("tasks").array().size();
            // A yielded source-refresh coordinator is waiting for dependency coverage reconciliation. Match the
            // production idle check: it must not prevent analysis or coverage work from releasing that dependency.
            const bool only_yielded_source_refresh_retries =
                retry_wait_source_refresh_count < 100U &&
                counts.at("retryWait").integer() == static_cast<std::int64_t>(retry_wait_source_refresh_count);
            if (counts.at("pending").integer() == 0 && counts.at("running").integer() == 0 &&
                (counts.at("retryWait").integer() == 0 || only_yielded_source_refresh_retries) &&
                !last_status.at("backfill").at("leaseActive").boolean())
                return;
            std::this_thread::sleep_for(std::chrono::milliseconds{50});
        } while (std::chrono::steady_clock::now() < deadline);
        throw std::runtime_error("Timed out waiting for earlier RPC decompilation tasks to drain: " +
                                 last_status.stringify() + "; source-refresh retry-wait tasks=" +
                                 last_source_refresh_retries.stringify());
    }

    /// Runs the shared native-facts profile once without coupling general RPC queries to DIA COM registration.
    /// @return True when the available integration analyzers complete without an error; failures are reported by the
    /// current call and a later test may retry.
    [[nodiscard]] static bool ensure_analyzed() {
        if (analyzed_) {
            // The suite cache belongs to the current project lifecycle. A preceding test can replace or reopen the
            // project while preserving this process-wide fixture, so confirm that the live backend still reports
            // analysis readiness before reusing the cached result.
            const auto status = service().handle("project/status", object({}));
            if (status.at("state").string() == "open" && status.at("analysisStatus").string() == "ready") {
                // Readiness can precede the last queued snapshot publication. Drain background commits before
                // consumers compare the pinned software model with the SQLite listing revision.
                wait_for_background_decompilation_to_drain();
                return analysis_error_.empty();
            }
            analyzed_ = false;
        }
        analysis_error_.clear();
        try {
            wait_for_background_decompilation_to_drain();
            const auto catalog = service().handle("analysis/catalog", object({}));
            JsonValue::Array analyzer_ids;
            for (const auto& analyzer : catalog.array()) {
                const auto& analyzer_id = analyzer.at("id").string();
                // DIA depends on a machine-registered COM server and has dedicated provider tests; other graph queries
                // must still run on Windows hosts where that optional integration is unavailable.
                if (analyzer_id == "pdb-msdia")
                    continue;
                analyzer_ids.emplace_back(analyzer_id);
            }
            analysis_result_ =
                start_analysis_when_idle(object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}}}));
            analyzed_ = true;
        } catch (const std::exception& error) {
            analysis_error_ = error.what();
        } catch (...) {
            analysis_error_ = "unknown native analysis failure";
        }
        return analysis_error_.empty();
    }

    /// Runs PDB analysis for the named snapshot targets even when a broader shared analysis already completed.
    /// @param source_names Exact demangled procedure names whose PE-relative entries should be imported.
    /// @return True when the requested function entries were analyzed with the snapshot-specific PDB profile.
    /// @throws std::exception If PDB lookup, RPC analysis, or project access fails.
    [[nodiscard]] static bool ensure_snapshot_functions_analyzed(std::span<const std::string_view> source_names) {
        // The broad profile does not guarantee exact PDB facts; import only uncached targets and reuse successful
        // imports while the same shared project remains open.
        analysis_error_.clear();
        if (source_names.empty()) {
            analysis_error_ = "Focused snapshot analysis requires at least one PDB procedure name";
            return false;
        }
        try {
            const PdbSymbolResolver symbols{fixture_path_};
            std::string function_rvas;
            for (const auto source_name : source_names) {
                if (analyzed_snapshot_function_names_.contains(std::string{source_name}))
                    continue;
                if (!function_rvas.empty())
                    function_rvas.push_back(';');
                function_rvas += std::format("0x{:X}", symbols.function_rva(source_name));
            }
            if (function_rvas.empty())
                return true;
            auto pdb_path = fixture_path_;
            pdb_path.replace_extension(".pdb");
            wait_for_background_decompilation_to_drain();
            analysis_result_ = start_analysis_when_idle(
                object({{"analyzerIds", JsonValue{strings({"pdb-universal"})}},
                        {"settings", object({{"pdb-universal", object({{"pdbPath", pdb_path.string()},
                                                                          {"functionRvas", function_rvas}})}})}}));
            for (const auto source_name : source_names)
                analyzed_snapshot_function_names_.emplace(source_name);
        } catch (const std::exception& error) {
            analysis_error_ = error.what();
        } catch (...) {
            analysis_error_ = "unknown focused snapshot analysis failure";
        }
        return analysis_error_.empty();
    }

    /// Returns the active image identifier used by listing and instruction requests.
    [[nodiscard]] static std::string image_id() {
        return service().handle("workspace/load", object({})).at("image").at("imageId").string();
    }

    /// Returns a stable function ID from the post-analysis workspace snapshot.
    [[nodiscard]] static std::string first_function_id() {
        const auto functions = service().handle("workspace/load", object({})).at("functions").array();
        if (functions.empty())
            throw std::runtime_error("real PE produced no projected functions");
        for (const auto& function : functions)
            if (function.at("blockCount").integer() > 0)
                return function.at("id").string();
        return functions.front().at("id").string();
    }

    /// Returns the stable projected function ID for an exact native entry address.
    /// @param entry Function entry address to decode.
    [[nodiscard]] static std::string function_id_at_entry(std::string_view entry) {
        const auto functions = service().handle("workspace/load", object({})).at("functions").array();
        for (const auto& function : functions)
            if (function.at("entry").string() == entry)
                return function.at("id").string();
        throw std::runtime_error("real PE is missing function entry: " + std::string(entry));
    }

    /// Resolves one function's generated test folder from its current namespace and stable entry identity.
    /// @param function_id Stable function identity returned by the active workspace.
    /// @return `build/tests` beneath the function's generated source directory.
    /// @note Generated function basenames use `FUN_<uppercase absolute entry>`. Creating only this folder keeps
    /// snapshot tests from materializing every function's generated source file merely to prepare one test target.
    /// Namespace components and large-project address-prefix groups follow the production publication layout.
    /// @throws std::invalid_argument If the ID does not use the canonical hexadecimal function identity format.
    [[nodiscard]] static std::filesystem::path test_directory_for_function(std::string_view function_id) {
        constexpr std::string_view identity_prefix{"FUN_"};
        if (!function_id.starts_with(identity_prefix))
            throw std::invalid_argument("Snapshot test directory requires a stable function identity");
        const auto address = function_id.substr(identity_prefix.size());
        std::uint64_t entry{};
        const auto [parsed_end, parse_error] =
            std::from_chars(address.data(), address.data() + address.size(), entry, 16);
        if (address.empty() || parse_error != std::errc{} || parsed_end != address.data() + address.size())
            throw std::invalid_argument("Snapshot test function identity has a malformed address suffix");
        const auto stem = std::format("FUN_{:X}", entry);
        const auto function_count = static_cast<std::size_t>(
            service().handle("workspace/load", object({})).at("functionCount").integer());
        const auto function =
            service().handle("function/get", object({{"functionId", std::string{function_id}}}));
        auto directory = project_root_ / "recode" / "functions";
        for (const auto& component :
             recode::core::generated_source_namespace_path(function.at("namespace").string()))
            directory /= component;
        if (function_count > 1000U) {
            const std::string_view address{stem.data() + 4U, stem.size() - 4U};
            for (std::size_t length = 2U; length < address.size(); length += 2U)
                directory /= "FUN_" + std::string{address.substr(0U, length)};
        }
        return directory / stem / "build" / "tests";
    }

    /// Returns the cached PDB index for the fixture currently selected by this test case.
    /// @return Resolver whose maps match the active fixture PE and PDB and remain cached until fixture selection changes.
    /// @throws std::runtime_error If the active fixture PDB or PE cannot be loaded.
    [[nodiscard]] static const PdbSymbolResolver& fixture_symbols() {
        static std::filesystem::path cached_fixture_path;
        static std::unique_ptr<PdbSymbolResolver> cached_symbols;
        if (!cached_symbols || cached_fixture_path != fixture_path_) {
            auto replacement = std::make_unique<PdbSymbolResolver>(fixture_path_);
            cached_fixture_path = fixture_path_;
            cached_symbols = std::move(replacement);
        }
        return *cached_symbols;
    }

    /// Returns the preferred load base reported for the currently open fixture image.
    /// @return Preferred virtual base used by project navigation addresses.
    /// @throws std::runtime_error If workspace metadata does not contain a valid image base.
    [[nodiscard]] static std::uint64_t preferred_image_base() {
        const auto image = service().handle("workspace/load", object({})).at("image");
        return std::stoull(image.at("preferredImageBase").string(), nullptr, 0);
    }

    /// Converts one source-level PDB function name into the preferred entry address used by project RPCs.
    /// @param source_name Exact source-level or qualified function name in the fixture PDB.
    /// @return Uppercase hexadecimal virtual address accepted by `function_id_at_entry`.
    /// @throws std::runtime_error If the PDB record is absent, ambiguous, or cannot be added to the image base.
    [[nodiscard]] static std::string fixture_function_entry(std::string_view source_name) {
        return std::format("0x{:X}", fixture_symbols().function_address(source_name, preferred_image_base()));
    }

    /// Resolves one source-level PDB function name to the loaded workspace's stable function identity.
    /// @param source_name Exact source-level or qualified function name in the fixture PDB.
    /// @return Stable analyzed function ID at the PDB-selected entry address.
    /// @throws std::runtime_error If the function is not projected at its PDB entry address.
    [[nodiscard]] static std::string function_id_for_pdb_name(std::string_view source_name) {
        return function_id_at_entry(fixture_function_entry(source_name));
    }

    /// Resolves a fixture export to its RVA so tests remain stable when adding fixture functions changes code layout.
    /// @param name Exact case-sensitive function or data export name from the fixture PE.
    /// @return Image-relative address of the export.
    /// @throws std::runtime_error When the export cannot be mapped or is not a valid PE address.
    [[nodiscard]] static std::uint64_t export_relative_address(std::string_view name) {
#if defined(_WIN32)
        // Map the PE without running its entry point; the analyzer fixture is a standalone executable, not a test DLL.
        const auto module = LoadLibraryExW(fixture_path_.wstring().c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
        if (module == nullptr)
            throw std::runtime_error("Unable to map analyzer fixture exports; Win32 error " +
                                     std::to_string(GetLastError()));
        const auto symbol = reinterpret_cast<std::uintptr_t>(GetProcAddress(module, std::string{name}.c_str()));
        const auto image_base = reinterpret_cast<std::uintptr_t>(module);
        const auto export_rva = symbol == 0U || symbol < image_base ? 0U : symbol - image_base;
        FreeLibrary(module);
        if (export_rva == 0U)
            throw std::runtime_error("Analyzer fixture export is missing: " + std::string{name});

        return static_cast<std::uint64_t>(export_rva);
#else
        static_cast<void>(name);
        throw std::runtime_error("Export-based fixture lookup requires Windows PE support");
#endif
    }

    /// Converts an exported function's RVA to the stable function ID used by the loaded project.
    /// @param name Exact case-sensitive function name from the fixture PE export table.
    /// @return Stable analyzed function identity at the preferred image base plus the export RVA.
    /// @throws std::runtime_error When the export does not correspond to an analyzed function.
    [[nodiscard]] static std::string function_id_for_export(std::string_view name) {
        const auto image = service().handle("workspace/load", object({})).at("image");
        const auto preferred_base = std::stoull(image.at("preferredImageBase").string(), nullptr, 0);
        const auto relative_address = export_relative_address(name);
        if (relative_address > (std::numeric_limits<std::uint64_t>::max)() - preferred_base)
            throw std::runtime_error("Analyzer fixture export address overflows the preferred image base");
        const auto exported_entry = std::format("0x{:X}", preferred_base + relative_address);
        const auto functions = service().handle("workspace/load", object({})).at("functions").array();
        const auto named_export = std::ranges::find_if(
            functions, [name](const auto& function) { return function.at("name").string() == name; });
        if (named_export != functions.end())
            return named_export->at("id").string();
        try {
            return function_id_at_entry(exported_entry);
        } catch (const std::exception&) {
            throw std::runtime_error("Analyzer fixture export '" + std::string{name} + "' at " + exported_entry +
                                     " is not represented by a named or address-resolved function");
        }
    }

    /// Finds one fixture global's canonical project identity through the same bounded search used by the editor.
    /// @param name Exact case-sensitive data name from the fixture binary.
    /// @return Stable symbol identity returned by Global Search.
    /// @throws std::runtime_error When Global Search does not return the requested fixture symbol.
    [[nodiscard]] static std::string global_id_for_export(std::string_view name) {
        const auto search = service().handle(
            "search/global", object({{"query", std::string{name}},
                                     {"filter", "globals"},
                                     {"requestId", "test-global-search-" + std::string{name}}}));
        const auto result = std::ranges::find_if(search.at("results").array(), [&](const auto& entry) {
            const auto& qualified_name = entry.at("name").string();
            const auto qualified_suffix = "::" + std::string{name};
            return entry.at("kind").string() == "globals" &&
                   (qualified_name == name || std::string_view{qualified_name}.ends_with(qualified_suffix));
        });
        if (result == search.at("results").array().end())
            throw std::runtime_error("Analyzer fixture global '" + std::string{name} +
                                     "' is not searchable: " + search.stringify());
        return result->at("id").string();
    }

    /// Returns the address-backed dependency key retained for unresolved memory-reference edges.
    /// @param name Exact case-sensitive data name from the fixture binary.
    /// @return Dependency identity exposed by Global Search, or the canonical project ID as a fallback.
    [[nodiscard]] static std::string global_dependency_id_for_export(std::string_view name) {
        const auto search = service().handle(
            "search/global", object({{"query", std::string{name}},
                                     {"filter", "globals"},
                                     {"requestId", "test-global-search-" + std::string{name}}}));
        const auto result = std::ranges::find_if(search.at("results").array(), [&](const auto& entry) {
            const auto& qualified_name = entry.at("name").string();
            const auto qualified_suffix = "::" + std::string{name};
            return entry.at("kind").string() == "globals" &&
                   (qualified_name == name || std::string_view{qualified_name}.ends_with(qualified_suffix));
        });
        if (result == search.at("results").array().end())
            throw std::runtime_error("Analyzer fixture global '" + std::string{name} +
                                     "' is not searchable: " + search.stringify());
        const auto* dependency_id = result->find("dependencyEntityId");
        return dependency_id != nullptr && dependency_id->is_string() ? dependency_id->string()
                                                                       : result->at("id").string();
    }

    /// Returns a valid instruction listing entry for marker and navigation tests.
    [[nodiscard]] static JsonValue first_instruction_entry() {
        const auto image = image_id();
        const auto info = service().handle("listing/info", object({{"imageId", image}}));
        const auto total_count = static_cast<std::size_t>(info.at("entryCount").integer());
        constexpr std::size_t page_size{512U};
        // The logical Listing starts with PE headers and padding; search bounded pages until the first code row.
        for (std::size_t offset{}; offset < total_count; offset += page_size) {
            const auto page = service().handle(
                "listing/range", object({{"imageId", image}, {"startPosition", static_cast<std::int64_t>(offset)},
                                         {"count", static_cast<std::int64_t>(page_size)}}));
            for (const auto& entry : page.at("entries").array())
                if (entry.at("kind").string() == "instruction")
                    return entry;
        }
        throw std::runtime_error("Listing contains no instruction row in its bounded pages");
    }

    /// Creates a complete structure descriptor used by type mutation tests.
    /// @param id Stable identity of the item to look up or change.
    /// @param name Name to resolve, look up, or assign.
    /// @param name Name used by the canonical descriptor.
    [[nodiscard]] static JsonValue structure_descriptor(std::string id, std::string name) {
        // Field IDs are project-wide symbol identities, so derive them from the owning type in the shared fixture.
        const auto first_field_id = "field." + id + ".first";
        const auto second_field_id = "field." + id + ".second";
        return object({{"id", std::move(id)},
                       {"name", std::move(name)},
                       {"kind", "struct"},
                       {"size", std::int64_t{8}},
                       {"alignment", std::int64_t{4}},
                       {"comment", "RPC integration structure"},
                       {"fields", JsonValue{JsonValue::Array{
                                      object({{"id", first_field_id},
                                              {"name", "first"},
                                              {"typeId", "type.uint32"},
                                              {"offset", std::int64_t{0}},
                                              {"length", std::int64_t{4}},
                                              {"ordinal", std::int64_t{0}},
                                              {"comment", "First value"}}),
                                      object({{"id", second_field_id},
                                              {"name", "second"},
                                              {"typeId", "type.uint32"},
                                              {"offset", std::int64_t{4}},
                                              {"length", std::int64_t{4}},
                                              {"ordinal", std::int64_t{1}},
                                              {"comment", "Second value"}}),
                                  }}}});
    }

    /// Creates an enum descriptor with signed values and duplicate-safe member IDs.
    /// @param id Stable identity of the item to look up or change.
    /// @param name Name to resolve, look up, or assign.
    /// @param name Name used by the canonical descriptor.
    [[nodiscard]] static JsonValue enum_descriptor(std::string id, std::string name) {
        return object(
            {{"id", std::move(id)},
             {"name", std::move(name)},
             {"kind", "enum"},
             {"size", std::int64_t{4}},
             {"alignment", std::int64_t{4}},
             {"signed", true},
             {"enumValues",
              JsonValue{JsonValue::Array{
                  object({{"id", "enum.rpc.zero"}, {"name", "Zero"}, {"value", "-1"}, {"ordinal", std::int64_t{0}}}),
                  object({{"id", "enum.rpc.one"}, {"name", "One"}, {"value", "7"}, {"ordinal", std::int64_t{1}}}),
              }}}});
    }

    /// Creates a function-signature descriptor with a parameter and calling-convention metadata.
    /// @param id Stable identity of the item to look up or change.
    /// @param name Name to resolve, look up, or assign.
    /// @param name Name used by the canonical descriptor.
    [[nodiscard]] static JsonValue signature_descriptor(std::string id, std::string name) {
        const auto parameter = object({{"id", "parameter.rpc.value"},
                                       {"name", "value"},
                                       {"typeId", "type.uint32"},
                                       {"ordinal", std::int64_t{0}},
                                       {"storage", "rcx"},
                                       {"comment", "Input value"}});
        const auto signature = object({{"returnTypeId", "type.uint32"},
                                       {"callingConvention", "cdecl"},
                                       {"varargs", true},
                                       {"noReturn", false},
                                       {"inline", true},
                                       {"thisCall", false},
                                       {"parameters", JsonValue{JsonValue::Array{parameter}}}});
        return object({{"id", std::move(id)},
                       {"name", std::move(name)},
                       {"kind", "function-signature"},
                       {"size", std::int64_t{8}},
                       {"alignment", std::int64_t{8}},
                       {"functionSignature", signature}});
    }

    /// Backend service shared by integration-test cases in this fixture.
    inline static std::unique_ptr<BackendService> service_;
    /// Path to the binary fixture used by the integration-test suite.
    /// Current PE selected for the shared integration project and its PDB lookup helpers.
    inline static std::filesystem::path fixture_path_;
    /// Compact image used by broad project, analyzer, and RPC integration queries.
    inline static std::filesystem::path fixture_path_for_general_tests_;
    /// Expanded static-CRT image paired with the snapshot universality TTD recording.
    inline static std::filesystem::path snapshot_fixture_path_;
    /// Temporary project directory currently used by the shared fixture.
    inline static std::filesystem::path project_root_;
    /// Temporary project directories that fixture cleanup must remove.
    inline static std::vector<std::filesystem::path> project_roots_;
    /// Authentication token supplied to RPC requests made by this test suite.
    inline static std::string suite_token_;
    /// Diagnostic captured when shared fixture setup fails.
    inline static std::string setup_error_;
    /// Diagnostic captured when shared fixture analysis fails.
    inline static std::string analysis_error_;
    /// Cached JSON result returned by the shared fixture analysis.
    inline static JsonValue analysis_result_;
    /// Indicates that shared fixture analysis completed successfully.
    inline static bool analyzed_{};
    /// PDB targets already imported into the currently open shared project.
    inline static std::set<std::string> analyzed_snapshot_function_names_;
    /// Number of project reopen operations recorded by the fixture.
    inline static std::uint32_t reopen_count_{};
    /// Number of distinct roots allocated when switching between binary fixtures.
    inline static std::size_t fixture_project_root_count_{};
};
} // namespace recode::runtime::rpc::tests
