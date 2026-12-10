// Module purpose: Exercise durable analysis-catalog recovery after abrupt process termination.
module;

#include <gtest/gtest.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

export module recode.runtime.program_analysis.tests.analysis_catalog_crash;

import recode.core;
import recode.core.contracts.global_dfg;
import recode.service.class_recovery.snapshot_store;
import recode.runtime.program_analysis.analysis_catalog;
import recode.runtime.program_analysis.graph_page_store;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.sqlite_connection;
import std;

namespace recode::runtime::program_analysis::tests {
namespace {

/// Owns one fresh SQLite projection and ObjectStore directory for the crash-recovery test.
class ScopedCrashCatalogStorage final {
public:
    ScopedCrashCatalogStorage() {
        static std::atomic_uint64_t next_id{};
        path_ = std::filesystem::temp_directory_path() /
                ("recode-program-analysis-crash-" +
                 std::to_string(next_id.fetch_add(1U, std::memory_order_relaxed)));
        std::error_code error;
        std::filesystem::remove_all(path_, error);
        error.clear();
        std::filesystem::create_directories(path_, error);
        if (error)
            throw std::runtime_error("Unable to create analysis crash-test directory: " + error.message());
    }

    ~ScopedCrashCatalogStorage() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }

    [[nodiscard]] const std::filesystem::path& path() const noexcept { return path_; }

private:
    std::filesystem::path path_;
};

inline constexpr std::string_view crash_test_name =
    "ProgramAnalysisCatalogCrashRecovery.ChildTerminationAfterPhysicalDeleteLeavesFenceAndRetryableRow";
inline constexpr std::string_view page_publish_crash_test_name =
    "ProgramAnalysisCatalogCrashRecovery.ChildTerminationAfterPagePackRenameLeavesRetryablePendingBatch";
inline constexpr std::string_view psm_snapshot_publish_crash_test_name =
    "ProgramAnalysisCatalogCrashRecovery.ChildTerminationAfterPsmSnapshotRenameRecoversPublishedGeneration";
inline constexpr std::string_view psm_writer_fence_child_test_name =
    "ProgramAnalysisCatalogCrashRecovery.CrossProcessPsmWriterTakeoverFencesStalePageWriter";
inline constexpr std::wstring_view crash_child_database_env = L"RECODE_CATALOG_CRASH_DB";
inline constexpr std::wstring_view crash_child_objects_env = L"RECODE_CATALOG_CRASH_OBJECTS";
inline constexpr std::string_view crash_child_retirement_env = "RECODE_CATALOG_CRASH_RETIREMENT";
inline constexpr std::wstring_view crash_child_page_publish_env = L"RECODE_CATALOG_CRASH_PAGE_PUBLISH";
inline constexpr std::wstring_view crash_child_psm_snapshot_root_env = L"RECODE_PSM_SNAPSHOT_CRASH_ROOT";
inline constexpr std::wstring_view crash_child_psm_writer_fence_db_env = L"RECODE_PSM_WRITER_FENCE_DB";
inline constexpr std::string_view crash_test_project_id = "catalog-crash-recovery-project";
inline constexpr std::string_view psm_writer_fence_project_id = "catalog-cross-process-psm-fence-project";
inline constexpr std::string_view crash_page_generation_id = "dfg-page-publish-crash";
inline constexpr std::string_view crash_page_function_key = "crash-page-function@ram:8192";
inline constexpr std::string_view crash_psm_snapshot_payload =
    "recovery fixture: compact PSM bytes survive a process stop after directory rename";

/// Ends the child without running C++ destructors, matching an abrupt process stop during a catalog transaction.
[[noreturn]] void terminate_crash_test_child(unsigned int exit_code) noexcept {
#ifdef _WIN32
    ::TerminateProcess(::GetCurrentProcess(), exit_code);
#endif
    std::_Exit(static_cast<int>(exit_code));
}

/// Reads one required child-process environment value without silently accepting truncation.
[[nodiscard]] std::optional<std::wstring> read_wide_environment(std::wstring_view name) {
#ifdef _WIN32
    std::vector<wchar_t> buffer(32768U);
    const std::wstring owned_name{name};
    const auto length = ::GetEnvironmentVariableW(owned_name.c_str(), buffer.data(),
                                                   static_cast<DWORD>(buffer.size()));
    if (length == 0U || length >= buffer.size())
        return std::nullopt;
    return std::wstring{buffer.data(), length};
#else
    (void)name;
    return std::nullopt;
#endif
}

/// Runs the selected test in a hidden child process with only its deterministic filter enabled.
[[nodiscard]] std::optional<unsigned int> run_crash_child_process(
    std::string_view selected_test_name = crash_test_name) {
#ifdef _WIN32
    std::vector<wchar_t> executable(32768U);
    const auto executable_length = ::GetModuleFileNameW(nullptr, executable.data(),
                                                         static_cast<DWORD>(executable.size()));
    if (executable_length == 0U || executable_length >= executable.size())
        return std::nullopt;
    const std::wstring executable_path{executable.data(), executable_length};
    std::wstring command_line = L"\"" + executable_path + L"\" --gtest_filter=";
    for (const char value : selected_test_name)
        command_line.push_back(static_cast<wchar_t>(value));
    std::vector<wchar_t> mutable_command_line{command_line.begin(), command_line.end()};
    mutable_command_line.push_back(L'\0');

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION process{};
    const auto created = ::CreateProcessW(nullptr, mutable_command_line.data(), nullptr, nullptr, FALSE,
                                           CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process);
    if (!created)
        return std::nullopt;
    const auto wait_result = ::WaitForSingleObject(process.hProcess, 30000U);
    if (wait_result != WAIT_OBJECT_0) {
        ::TerminateProcess(process.hProcess, 124U);
        (void)::WaitForSingleObject(process.hProcess, 5000U);
        ::CloseHandle(process.hThread);
        ::CloseHandle(process.hProcess);
        return std::nullopt;
    }
    DWORD exit_code{};
    const auto read_exit_code = ::GetExitCodeProcess(process.hProcess, &exit_code);
    ::CloseHandle(process.hThread);
    ::CloseHandle(process.hProcess);
    if (!read_exit_code)
        return std::nullopt;
    return static_cast<unsigned int>(exit_code);
#else
    return std::nullopt;
#endif
}

/// Builds a tiny canonical graph whose value section spans multiple durable pages.
[[nodiscard]] recode::core::contracts::GlobalDfgLocalGraph make_crash_page_fixture_graph() {
    recode::core::contracts::GlobalDfgLocalGraph graph;
    graph.graph_version = 7U;
    graph.values.reserve(130U);
    for (std::uint64_t index{}; index < 130U; ++index) {
        recode::core::contracts::GlobalDfgValue value;
        value.id = index + 1U;
        value.kind = recode::core::contracts::GlobalDfgValueKind::constant;
        value.constant_value = index * 3U;
        graph.values.push_back(std::move(value));
    }
    return graph;
}

/// Writes the first page pack and terminates at ObjectStore's post-rename fault hook, before SQLite page registration.
[[noreturn]] void run_crash_child_publish_pages() {
    const auto database = read_wide_environment(crash_child_database_env);
    const auto objects = read_wide_environment(crash_child_objects_env);
    if (!database || !objects)
        terminate_crash_test_child(80U);

    auto connection = recode::runtime::storage::SqliteConnection::open(std::filesystem::path{*database});
    if (!connection)
        terminate_crash_test_child(81U);
    const auto object_store = recode::runtime::storage::objects::ObjectStore::open(
        std::filesystem::path{*objects}, {}, [](recode::runtime::storage::objects::ObjectStoreFaultPoint point) {
            if (point == recode::runtime::storage::objects::ObjectStoreFaultPoint::after_atomic_rename)
                terminate_crash_test_child(83U);
            return false;
        });
    if (!object_store)
        terminate_crash_test_child(82U);
    const auto pages = ObjectStoreDfgGraphPageStore::open(*object_store, *connection);
    if (!pages)
        terminate_crash_test_child(84U);

    const auto graph = make_crash_page_fixture_graph();
    const auto written = (*pages)->write_function_pages(
        crash_page_generation_id, 1U, "page-crash-writer", crash_page_function_key, graph);
    (void)written;
    terminate_crash_test_child(85U);
}

/// Streams one PSM payload and exits at the real rename-to-quota-ledger recovery boundary.
[[noreturn]] void run_crash_child_publish_psm_snapshot() {
    const auto root = read_wide_environment(crash_child_psm_snapshot_root_env);
    if (!root)
        terminate_crash_test_child(84U);

    recode::services::class_recovery::FileSemanticSnapshotStore snapshot_store{
        std::filesystem::path{*root}, {}, [] { terminate_crash_test_child(86U); }};
    const auto published = snapshot_store.publish_snapshot_stream(
        [](auto& output) -> recode::core::Result<void> {
            return output.append(crash_psm_snapshot_payload);
        });
    if (!published)
        terminate_crash_test_child(87U);
    terminate_crash_test_child(88U);
}

/// Reopens the project in a second process and takes over one PSM staging generation with a newer durable fence.
[[nodiscard]] bool run_crash_child_take_over_psm_writer() {
    const auto database = read_wide_environment(crash_child_psm_writer_fence_db_env);
    if (!database)
        return false;
    auto connection = recode::runtime::storage::SqliteConnection::open(std::filesystem::path{*database});
    if (!connection)
        return false;
    auto catalog_result = ProgramAnalysisCatalog::open(*connection, std::string{psm_writer_fence_project_id});
    if (!catalog_result)
        return false;
    auto catalog = std::move(*catalog_result);
    if (const auto claimed = catalog->begin_psm_build(
            "dfg-cross-process-fence", 5U, 2U, "worker-process-b"); !claimed)
        return false;
    const auto index = catalog->begin_psm_query_index("psm-cross-process-fence", "dfg-cross-process-fence",
                                                       5U, "model-cross-process-fence", 2U,
                                                       "worker-process-b");
    return index.has_value() && !index.value();
}

/// Opens a catalog child, removes one fenced DFG object, then abruptly exits while the SQLite transaction is active.
[[noreturn]] void run_crash_child_erase(std::uint64_t retirement_id) {
    const auto database = read_wide_environment(L"RECODE_CATALOG_CRASH_DB");
    const auto objects = read_wide_environment(L"RECODE_CATALOG_CRASH_OBJECTS");
    if (!database || !objects)
        terminate_crash_test_child(70U);

    auto connection = recode::runtime::storage::SqliteConnection::open(std::filesystem::path{*database});
    if (!connection)
        terminate_crash_test_child(71U);
    auto catalog_result = ProgramAnalysisCatalog::open(*connection, std::string{crash_test_project_id});
    if (!catalog_result)
        terminate_crash_test_child(72U);
    auto catalog = std::move(*catalog_result);
    auto object_store = recode::runtime::storage::objects::ObjectStore::open(std::filesystem::path{*objects});
    if (!object_store)
        terminate_crash_test_child(73U);

    const auto attempted = catalog->reclaim_retired_dfg_artifact_step(
        retirement_id,
        [&](std::string_view object_namespace, std::string_view object_id,
            std::uint64_t byte_length) -> recode::core::Result<bool> {
            const recode::runtime::storage::objects::ObjectReference reference{
                recode::runtime::storage::objects::ObjectId{std::string{object_id}},
                std::string{object_namespace}, 1U, byte_length};
            const auto erased = (*object_store)->erase_reclaimed_analysis_object(reference);
            if (!erased)
                terminate_crash_test_child(74U);
            if (!*erased)
                terminate_crash_test_child(75U);
            // The object is now absent while the active SQLite transaction still contains its page reference.
            terminate_crash_test_child(73U);
        });
    (void)attempted;
    terminate_crash_test_child(76U);
}

TEST(ProgramAnalysisCatalogCrashRecovery, ChildTerminationAfterPhysicalDeleteLeavesFenceAndRetryableRow) {
#ifdef _WIN32
    if (const auto retirement_text = read_wide_environment(L"RECODE_CATALOG_CRASH_RETIREMENT")) {
        std::uint64_t retirement_id{};
        try {
            retirement_id = std::stoull(*retirement_text);
        } catch (...) {
            terminate_crash_test_child(77U);
        }
        run_crash_child_erase(retirement_id);
    }

    ScopedCrashCatalogStorage directory;
    constexpr std::string_view project_id = crash_test_project_id;
    constexpr std::string_view old_generation = "dfg-crash-old";
    auto connection = recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    ASSERT_TRUE((*connection)->execute(
        "CREATE TABLE IF NOT EXISTS projection_checkpoint(project_id TEXT PRIMARY KEY, sequence INTEGER NOT NULL);"));
    ASSERT_TRUE((*connection)->execute_cached(
        "INSERT INTO projection_checkpoint(project_id,sequence) VALUES(?,5);",
        std::array<std::string, 1U>{std::string{project_id}}));
    auto catalog_result = ProgramAnalysisCatalog::open(*connection, std::string{project_id});
    ASSERT_TRUE(catalog_result) << (catalog_result ? "" : catalog_result.error().message);
    auto catalog = std::move(*catalog_result);

    for (const auto generation : {old_generation, std::string_view{"dfg-crash-middle"},
                                  std::string_view{"dfg-crash-active"}}) {
        ASSERT_TRUE(catalog->begin_dfg_generation(generation, 5U, 1U, "crash-test-writer"));
        const auto published = catalog->publish_dfg_generation(
            generation, 1U, "crash-test-writer", 5U, DfgGenerationCoverage{});
        ASSERT_TRUE(published) << (published ? "" : published.error().message);
    }
    auto object_store = recode::runtime::storage::objects::ObjectStore::open(directory.path() / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    auto graph_pages = ObjectStoreDfgGraphPageStore::open(*object_store, *connection);
    ASSERT_TRUE(graph_pages) << (graph_pages ? "" : graph_pages.error().message);
    const std::array<std::uint8_t, 1U> page_bytes{0x5aU};
    const auto page_object = (*object_store)->write_bytes("global-dfg-graph-page", 1U, page_bytes);
    ASSERT_TRUE(page_object) << (page_object ? "" : page_object.error().message);
    const auto page_seed = (*connection)->execute_cached(
        "INSERT INTO program_analysis_dfg_graph_page_v1(generation_id,function_key,section,graph_revision,"
        "page_index,first_row,row_count,object_id,byte_length,writer_owner) VALUES(?,?, 'values',1,0,0,1,?,?,?);",
        std::array<std::string, 5U>{std::string{old_generation}, "crash_function@ram:4096",
                                    page_object->reference.object_id.value(),
                                    std::to_string(page_object->reference.byte_length), "crash-test-writer"});
    ASSERT_TRUE(page_seed) << (page_seed ? "" : page_seed.error().message);

    const auto candidate_page = catalog->analysis_bundle_gc_candidate_page(0U, 2U, 8U);
    ASSERT_TRUE(candidate_page) << (candidate_page ? "" : candidate_page.error().message);
    ASSERT_EQ(candidate_page->candidates.size(), 1U);
    const auto retirement = catalog->retire_analysis_bundle_candidate(candidate_page->candidates.front(), 2U);
    ASSERT_TRUE(retirement) << (retirement ? "" : retirement.error().message);
    ASSERT_FALSE(retirement->psm_generation_id.has_value());
    const auto psm_phase = catalog->reclaim_retired_psm_snapshot(
        retirement->retirement_id,
        [](std::string_view) -> recode::core::Result<void> {
            ADD_FAILURE() << "A DFG-only bundle must not request PSM snapshot deletion";
            return {};
        });
    ASSERT_TRUE(psm_phase) << (psm_phase ? "" : psm_phase.error().message);
    EXPECT_EQ(psm_phase->state, "psm_snapshot_absent");
    const auto durable_fence_step = catalog->reclaim_retired_dfg_artifact_step(
        retirement->retirement_id,
        [](std::string_view, std::string_view, std::uint64_t) -> recode::core::Result<bool> {
            ADD_FAILURE() << "The DFG cleanup fence must commit before object deletion starts";
            return false;
        });
    ASSERT_TRUE(durable_fence_step) << (durable_fence_step ? "" : durable_fence_step.error().message);
    EXPECT_EQ(durable_fence_step->state, "dfg_cleanup");
    EXPECT_FALSE(durable_fence_step->phase_complete);

    // Pass only the bounded recovery identity to the child; no test artifact bytes cross process boundaries.
    const std::array<std::pair<std::wstring, std::wstring>, 3U> child_environment{{
        {L"RECODE_CATALOG_CRASH_DB", (directory.path() / "projection.sqlite").wstring()},
        {L"RECODE_CATALOG_CRASH_OBJECTS", (directory.path() / "objects").wstring()},
        {L"RECODE_CATALOG_CRASH_RETIREMENT", std::to_wstring(retirement->retirement_id)}}};
    std::array<std::optional<std::wstring>, child_environment.size()> previous_environment;
    for (std::size_t index{}; index < child_environment.size(); ++index) {
        previous_environment[index] = read_wide_environment(child_environment[index].first);
        ASSERT_TRUE(::SetEnvironmentVariableW(child_environment[index].first.c_str(),
                                               child_environment[index].second.c_str()));
    }
    const auto child_exit_code = run_crash_child_process();
    for (std::size_t index{}; index < child_environment.size(); ++index)
        ASSERT_TRUE(::SetEnvironmentVariableW(child_environment[index].first.c_str(),
            previous_environment[index] ? previous_environment[index]->c_str() : nullptr));
    ASSERT_TRUE(child_exit_code.has_value()) << "The isolated crash-test child could not be started or did not exit";
    EXPECT_EQ(*child_exit_code, 73U) << "The child did not terminate at the physical-delete/SQLite-rollback boundary";

    // Discard process-local handles so the assertions below read only crash-recovered durable state.
    catalog.reset();
    (*connection).reset();
    auto recovered_connection =
        recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(recovered_connection) << (recovered_connection ? "" : recovered_connection.error().message);
    auto recovered_catalog_result = ProgramAnalysisCatalog::open(*recovered_connection, std::string{project_id});
    ASSERT_TRUE(recovered_catalog_result)
        << (recovered_catalog_result ? "" : recovered_catalog_result.error().message);
    auto recovered_catalog = std::move(*recovered_catalog_result);
    auto recovered_objects = recode::runtime::storage::objects::ObjectStore::open(directory.path() / "objects");
    ASSERT_TRUE(recovered_objects) << (recovered_objects ? "" : recovered_objects.error().message);
    const auto object_exists = (*recovered_objects)->exists(page_object->reference);
    ASSERT_TRUE(object_exists) << (object_exists ? "" : object_exists.error().message);
    EXPECT_FALSE(*object_exists);
    const auto retained_page = (*recovered_connection)->query_text_rows(
        "SELECT COUNT(*) FROM program_analysis_dfg_graph_page_v1 WHERE generation_id=?;",
        std::array<std::string, 1U>{std::string{old_generation}});
    ASSERT_TRUE(retained_page) << (retained_page ? "" : retained_page.error().message);
    ASSERT_EQ(retained_page->size(), 1U);
    EXPECT_EQ(retained_page->front().front(), "1");
    const auto retained_fence = (*recovered_connection)->query_text_rows(
        "SELECT retirement_id FROM program_analysis_product_retirement_fence_v1 "
        "WHERE product_kind='dfg' AND product_id=?;",
        std::array<std::string, 1U>{std::string{old_generation}});
    ASSERT_TRUE(retained_fence) << (retained_fence ? "" : retained_fence.error().message);
    ASSERT_EQ(retained_fence->size(), 1U);
    EXPECT_EQ(retained_fence->front().front(), std::to_string(retirement->retirement_id));

    bool cleanup_complete{};
    for (std::uint32_t attempt{}; attempt < 8U && !cleanup_complete; ++attempt) {
        const auto recovered_step = recovered_catalog->reclaim_retired_dfg_artifact_step(
            retirement->retirement_id,
            [&](std::string_view object_namespace, std::string_view object_id,
                std::uint64_t byte_length) -> recode::core::Result<bool> {
                const recode::runtime::storage::objects::ObjectReference reference{
                    recode::runtime::storage::objects::ObjectId{std::string{object_id}},
                    std::string{object_namespace}, 1U, byte_length};
                return (*recovered_objects)->erase_reclaimed_analysis_object(reference);
            });
        ASSERT_TRUE(recovered_step) << (recovered_step ? "" : recovered_step.error().message);
        cleanup_complete = recovered_step->phase_complete;
    }
    EXPECT_TRUE(cleanup_complete) << "Recovery must resume and finish from the durable fence and retained page row";
    const auto deleted_page_row = (*recovered_connection)->query_text_rows(
        "SELECT COUNT(*) FROM program_analysis_dfg_graph_page_v1 WHERE generation_id=?;",
        std::array<std::string, 1U>{std::string{old_generation}});
    ASSERT_TRUE(deleted_page_row) << (deleted_page_row ? "" : deleted_page_row.error().message);
    ASSERT_EQ(deleted_page_row->size(), 1U);
    EXPECT_EQ(deleted_page_row->front().front(), "0");
#else
    GTEST_SKIP() << "The process-termination recovery harness currently requires Windows process APIs";
#endif
}

/// Verifies SQLite fencing across real process boundaries rather than two catalog objects in one process.
TEST(ProgramAnalysisCatalogCrashRecovery, CrossProcessPsmWriterTakeoverFencesStalePageWriter) {
#ifdef _WIN32
    if (read_wide_environment(crash_child_psm_writer_fence_db_env)) {
        ASSERT_TRUE(run_crash_child_take_over_psm_writer());
        return;
    }

    ScopedCrashCatalogStorage directory;
    auto connection = recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    ASSERT_TRUE((*connection)->execute(
        "CREATE TABLE IF NOT EXISTS projection_checkpoint(project_id TEXT PRIMARY KEY, sequence INTEGER NOT NULL);"));
    ASSERT_TRUE((*connection)->execute_cached(
        "INSERT INTO projection_checkpoint(project_id,sequence) VALUES(?,5);",
        std::array<std::string, 1U>{std::string{psm_writer_fence_project_id}}));
    auto opened = ProgramAnalysisCatalog::open(*connection, std::string{psm_writer_fence_project_id});
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto catalog = std::move(*opened);
    ASSERT_TRUE(catalog->begin_dfg_generation("dfg-cross-process-fence", 5U, 1U, "dfg-writer"));
    const auto dfg = catalog->publish_dfg_generation(
        "dfg-cross-process-fence", 1U, "dfg-writer", 5U, DfgGenerationCoverage{});
    ASSERT_TRUE(dfg) << (dfg ? "" : dfg.error().message);
    ASSERT_TRUE(catalog->begin_psm_build("dfg-cross-process-fence", 5U, 1U, "worker-process-a"));
    const auto initial_index = catalog->begin_psm_query_index(
        "psm-cross-process-fence", "dfg-cross-process-fence", 5U, "model-cross-process-fence", 1U,
        "worker-process-a");
    ASSERT_TRUE(initial_index) << (initial_index ? "" : initial_index.error().message);
    ASSERT_FALSE(*initial_index);

    const std::array<std::pair<std::wstring, std::wstring>, 1U> child_environment{{
        {std::wstring{crash_child_psm_writer_fence_db_env}, (directory.path() / "projection.sqlite").wstring()}}};
    std::array<std::optional<std::wstring>, child_environment.size()> previous_environment;
    for (std::size_t index{}; index < child_environment.size(); ++index) {
        previous_environment[index] = read_wide_environment(child_environment[index].first);
        ASSERT_TRUE(::SetEnvironmentVariableW(child_environment[index].first.c_str(),
                                               child_environment[index].second.c_str()));
    }
    const auto child_exit_code = run_crash_child_process(psm_writer_fence_child_test_name);
    for (std::size_t index{}; index < child_environment.size(); ++index)
        ASSERT_TRUE(::SetEnvironmentVariableW(child_environment[index].first.c_str(),
            previous_environment[index] ? previous_environment[index]->c_str() : nullptr));
    ASSERT_TRUE(child_exit_code.has_value()) << "The second writer process could not be started";
    ASSERT_EQ(*child_exit_code, 0U) << "The child failed to claim the newer PSM writer fence";

    const std::array<PsmFieldIndexRow, 1U> field_rows{
        PsmFieldIndexRow{1U, 0U, 0, 4U, std::nullopt, std::nullopt, "[]", std::nullopt, "[]",
                         "operation:cross-process", "", 0U, 1U, std::nullopt, std::nullopt, 0U, {}, {}, "", 1U, 1U, false}};
    const auto stale_write = catalog->write_psm_field_index_page(
        "psm-cross-process-fence", 1U, "worker-process-a", field_rows);
    ASSERT_FALSE(stale_write);
    EXPECT_EQ(stale_write.error().code, recode::core::DiagnosticCode::conflict);

    // The new owner can resume the same generation while the old process-local catalog remains open.
    ASSERT_TRUE(catalog->write_psm_field_index_page(
        "psm-cross-process-fence", 2U, "worker-process-b", field_rows));
    ASSERT_TRUE(catalog->complete_psm_query_index(
        "psm-cross-process-fence", 2U, "worker-process-b", 0U, 1U, 1U));
    const PsmGeneration psm{"psm-cross-process-fence", "dfg-cross-process-fence", 5U,
        "psm-snapshot-sha256-v1-" + std::string(64U, 'c'), "model-cross-process-fence", 1U, 0U, 0U, true};
    const auto published = catalog->publish_psm_generation(psm, 2U, "worker-process-b");
    ASSERT_TRUE(published) << (published ? "" : published.error().message);
    const auto active = catalog->active_analysis_bundle();
    ASSERT_TRUE(active) << (active ? "" : active.error().message);
    ASSERT_TRUE(active->has_value());
    ASSERT_TRUE(active->value().psm_generation_id.has_value());
    EXPECT_EQ(*active->value().psm_generation_id, "psm-cross-process-fence");
#else
    GTEST_SKIP() << "The isolated writer-fence child-process harness is currently implemented for Windows";
#endif
}

/// Verifies an actual process stop between ObjectStore rename and SQLite page-reference commit is recoverable.
TEST(ProgramAnalysisCatalogCrashRecovery, ChildTerminationAfterPagePackRenameLeavesRetryablePendingBatch) {
#ifdef _WIN32
    if (read_wide_environment(crash_child_page_publish_env))
        run_crash_child_publish_pages();

    ScopedCrashCatalogStorage directory;
    constexpr std::uint64_t project_revision{5U};
    auto connection = recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
    ASSERT_TRUE((*connection)->execute(
        "CREATE TABLE IF NOT EXISTS projection_checkpoint(project_id TEXT PRIMARY KEY, sequence INTEGER NOT NULL);"));
    ASSERT_TRUE((*connection)->execute_cached(
        "INSERT INTO projection_checkpoint(project_id,sequence) VALUES(?,?);",
        std::array<std::string, 2U>{std::string{crash_test_project_id}, std::to_string(project_revision)}));
    auto catalog_result = ProgramAnalysisCatalog::open(*connection, std::string{crash_test_project_id});
    ASSERT_TRUE(catalog_result) << (catalog_result ? "" : catalog_result.error().message);
    auto catalog = std::move(*catalog_result);
    ASSERT_TRUE(catalog->begin_dfg_generation(
        crash_page_generation_id, project_revision, 1U, "page-crash-writer"));
    auto object_store = recode::runtime::storage::objects::ObjectStore::open(directory.path() / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    auto pages = ObjectStoreDfgGraphPageStore::open(*object_store, *connection);
    ASSERT_TRUE(pages) << (pages ? "" : pages.error().message);

    const std::array<std::pair<std::wstring, std::wstring>, 3U> child_environment{{
        {L"RECODE_CATALOG_CRASH_DB", (directory.path() / "projection.sqlite").wstring()},
        {L"RECODE_CATALOG_CRASH_OBJECTS", (directory.path() / "objects").wstring()},
        {L"RECODE_CATALOG_CRASH_PAGE_PUBLISH", L"1"}}};
    std::array<std::optional<std::wstring>, child_environment.size()> previous_environment;
    for (std::size_t index{}; index < child_environment.size(); ++index) {
        previous_environment[index] = read_wide_environment(child_environment[index].first);
        ASSERT_TRUE(::SetEnvironmentVariableW(child_environment[index].first.c_str(),
                                               child_environment[index].second.c_str()));
    }
    const auto child_exit_code = run_crash_child_process(page_publish_crash_test_name);
    for (std::size_t index{}; index < child_environment.size(); ++index)
        ASSERT_TRUE(::SetEnvironmentVariableW(child_environment[index].first.c_str(),
            previous_environment[index] ? previous_environment[index]->c_str() : nullptr));
    ASSERT_TRUE(child_exit_code.has_value()) << "The isolated publication-crash child did not exit";
    EXPECT_EQ(*child_exit_code, 83U)
        << "The child must stop after atomic rename while the durable pending batch still protects the pack";

    const auto pending = (*connection)->query_text_rows(
        "SELECT object_id,byte_length FROM program_analysis_dfg_pending_object_v1 "
        "WHERE generation_id=? AND writer_fence=1 ORDER BY object_id;",
        std::array<std::string, 1U>{std::string{crash_page_generation_id}});
    ASSERT_TRUE(pending) << (pending ? "" : pending.error().message);
    ASSERT_EQ(pending->size(), 3U) << "The complete bounded page batch must be journaled before object publication";
    ASSERT_EQ(pending->front().size(), 2U);
    const recode::runtime::storage::objects::ObjectReference orphan{
        recode::runtime::storage::objects::ObjectId{pending->front()[0]},
        std::string{ObjectStoreDfgGraphPageStore::object_namespace},
        ObjectStoreDfgGraphPageStore::object_schema_version,
        static_cast<std::uint64_t>(std::stoull(pending->front()[1]))};
    const auto page_rows_before_recovery = (*connection)->query_text_rows(
        "SELECT COUNT(*) FROM program_analysis_dfg_graph_page_v1 WHERE generation_id=?;",
        std::array<std::string, 1U>{std::string{crash_page_generation_id}});
    ASSERT_TRUE(page_rows_before_recovery) << (page_rows_before_recovery ? "" : page_rows_before_recovery.error().message);
    ASSERT_EQ(page_rows_before_recovery->size(), 1U);
    EXPECT_EQ(page_rows_before_recovery->front().front(), "0")
        << "A process stopped before the reference transaction must not expose a partial page";

    // Drop handles from the pre-crash process and reopen only the durable catalog and ObjectStore state.
    (*pages).reset();
    catalog.reset();
    object_store->reset();
    connection->reset();
    auto reopened_connection =
        recode::runtime::storage::SqliteConnection::open(directory.path() / "projection.sqlite");
    ASSERT_TRUE(reopened_connection) << (reopened_connection ? "" : reopened_connection.error().message);
    auto reopened_catalog_result =
        ProgramAnalysisCatalog::open(*reopened_connection, std::string{crash_test_project_id});
    ASSERT_TRUE(reopened_catalog_result)
        << (reopened_catalog_result ? "" : reopened_catalog_result.error().message);
    auto reopened_catalog = std::move(*reopened_catalog_result);
    auto reopened_objects = recode::runtime::storage::objects::ObjectStore::open(directory.path() / "objects");
    ASSERT_TRUE(reopened_objects) << (reopened_objects ? "" : reopened_objects.error().message);
    auto reopened_pages = ObjectStoreDfgGraphPageStore::open(*reopened_objects, *reopened_connection);
    ASSERT_TRUE(reopened_pages) << (reopened_pages ? "" : reopened_pages.error().message);

    ASSERT_TRUE(reopened_catalog->begin_dfg_generation(
        crash_page_generation_id, project_revision, 2U, "page-recovery-writer"));
    const auto recovered = (*reopened_pages)->reconcile_fenced_orphaned_pages();
    ASSERT_TRUE(recovered) << (recovered ? "" : recovered.error().message);
    EXPECT_EQ(recovered->candidates_examined, 3U);
    EXPECT_EQ(recovered->packs_removed, 1U);
    EXPECT_EQ(recovered->reachable_objects_kept, 0U);
    const auto orphan_exists = (*reopened_objects)->exists(orphan);
    ASSERT_TRUE(orphan_exists) << (orphan_exists ? "" : orphan_exists.error().message);
    EXPECT_FALSE(*orphan_exists);
    const auto pending_after_recovery = (*reopened_connection)->query_text_rows(
        "SELECT COUNT(*) FROM program_analysis_dfg_pending_object_v1 WHERE generation_id=?;",
        std::array<std::string, 1U>{std::string{crash_page_generation_id}});
    ASSERT_TRUE(pending_after_recovery) << (pending_after_recovery ? "" : pending_after_recovery.error().message);
    ASSERT_EQ(pending_after_recovery->size(), 1U);
    EXPECT_EQ(pending_after_recovery->front().front(), "0");
#else
    GTEST_SKIP() << "The process-termination recovery harness currently requires Windows process APIs";
#endif
}

/// Verifies the PSM snapshot quota journal repairs an actual process stop after immutable directory publication.
TEST(ProgramAnalysisCatalogCrashRecovery, ChildTerminationAfterPsmSnapshotRenameRecoversPublishedGeneration) {
#ifdef _WIN32
    if (read_wide_environment(crash_child_psm_snapshot_root_env))
        run_crash_child_publish_psm_snapshot();

    ScopedCrashCatalogStorage directory;
    const auto snapshot_root = directory.path() / "psm-snapshots";
    const std::array<std::pair<std::wstring, std::wstring>, 1U> child_environment{{
        {std::wstring{crash_child_psm_snapshot_root_env}, snapshot_root.wstring()}}};
    std::array<std::optional<std::wstring>, child_environment.size()> previous_environment;
    for (std::size_t index{}; index < child_environment.size(); ++index) {
        previous_environment[index] = read_wide_environment(child_environment[index].first);
        ASSERT_TRUE(::SetEnvironmentVariableW(child_environment[index].first.c_str(),
                                               child_environment[index].second.c_str()));
    }
    const auto child_exit_code = run_crash_child_process(psm_snapshot_publish_crash_test_name);
    for (std::size_t index{}; index < child_environment.size(); ++index)
        ASSERT_TRUE(::SetEnvironmentVariableW(child_environment[index].first.c_str(),
            previous_environment[index] ? previous_environment[index]->c_str() : nullptr));
    ASSERT_TRUE(child_exit_code.has_value()) << "The PSM snapshot crash-test child did not exit";
    EXPECT_EQ(*child_exit_code, 86U)
        << "The child must stop after atomic generation rename and before quota-ledger finalization";

    // Verify that the process reached the published-directory side of the crash boundary before recovery runs.
    std::error_code filesystem_error;
    std::uint64_t visible_generation_directories{};
    for (std::filesystem::directory_iterator current{snapshot_root, filesystem_error}, end;
         !filesystem_error && current != end; current.increment(filesystem_error)) {
        const bool is_directory = current->is_directory(filesystem_error);
        if (filesystem_error)
            break;
        if (!is_directory)
            continue;
        if (current->path().filename().string().starts_with("psm-snapshot-sha256-v1-"))
            ++visible_generation_directories;
    }
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    ASSERT_EQ(visible_generation_directories, 1U)
        << "The child should leave one atomically renamed snapshot generation for recovery";

    // A fresh store instance must reconcile the durable pending journal before returning generation metadata.
    recode::services::class_recovery::FileSemanticSnapshotStore recovered_store{snapshot_root};
    const auto recovered_page = recovered_store.snapshot_generation_page({}, 1U);
    ASSERT_TRUE(recovered_page) << (recovered_page ? "" : recovered_page.error().message);
    ASSERT_EQ(recovered_page->entries.size(), 1U);
    EXPECT_FALSE(recovered_page->has_more);
    const auto& [locator, metadata] = recovered_page->entries.front();
    EXPECT_EQ(metadata.snapshot_bytes, crash_psm_snapshot_payload.size());
    const auto recovered_bytes = recovered_store.load_snapshot(locator);
    ASSERT_TRUE(recovered_bytes) << (recovered_bytes ? "" : recovered_bytes.error().message);
    EXPECT_EQ(*recovered_bytes, crash_psm_snapshot_payload);
#else
    GTEST_SKIP() << "The process-termination recovery harness currently requires Windows process APIs";
#endif
}

} // namespace
} // namespace recode::runtime::program_analysis::tests
