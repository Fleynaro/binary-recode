// Module purpose: Verifies durable task coalescing, dispatch gates, leases, and state transitions against an isolated
// SQLite sidecar so queue recovery guarantees are tested without starting native decompilation.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#endif

export module recode.runtime.tests.task_queue;

import recode.core;
import recode.runtime.task_queue.dispatcher;
import recode.runtime.task_queue.sqlite_store;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.tests.persistence_child_process;
import recode.observability.telemetry;
import std;

namespace recode::runtime::tests {
namespace task_queue = recode::runtime::task_queue;
namespace telemetry = recode::observability::telemetry;

#ifdef _WIN32
namespace {
/// Extracts the optional per-child manifest from a filtered runtime-test command line.
/// @return Manifest path when this process was launched as a queue worker, or no value for an ordinary test run.
[[nodiscard]] std::optional<std::filesystem::path> task_queue_worker_manifest_from_command_line() {
    constexpr std::wstring_view marker{L"--task-queue-worker-manifest="};
    const std::wstring_view command_line{GetCommandLineW()};
    const auto marker_position = command_line.find(marker);
    if (marker_position == std::wstring_view::npos)
        return std::nullopt;

    auto path_begin = marker_position + marker.size();
    const auto quoted = path_begin < command_line.size() && command_line[path_begin] == L'"';
    if (quoted)
        ++path_begin;
    const auto path_end = quoted ? command_line.find(L'"', path_begin) : command_line.find(L' ', path_begin);
    const auto bounded_path_end = path_end == std::wstring_view::npos ? command_line.size() : path_end;
    if (bounded_path_end <= path_begin)
        return std::nullopt;
    return std::filesystem::path{command_line.substr(path_begin, bounded_path_end - path_begin)};
}
} // namespace
#endif

/// Owns a unique temporary directory and removes its SQLite sidecar after each test.
class ScopedTaskQueueDirectory final {
public:
    /// Creates a test-only directory whose name includes a monotonic nonce.
    /// @param label Short test label used to make leftover paths diagnosable.
    explicit ScopedTaskQueueDirectory(std::string_view label) {
        static std::atomic_uint64_t sequence{};
        path_ = std::filesystem::temp_directory_path() /
                ("recode-task-queue-" + std::string(label) + "-" +
                 std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "-" +
                 std::to_string(sequence.fetch_add(1U)));
        std::filesystem::create_directories(path_);
    }

    /// Removes the temporary directory after all queue handles are destroyed.
    ~ScopedTaskQueueDirectory() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }

    /// Returns the isolated directory used by this test.
    /// @return Owned path for the temporary runtime sidecar.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Temporary path owned by this test helper.
    std::filesystem::path path_;
};

/// Verifies an unreleased mutation gate keeps durable work unclaimable until the event/projection boundary is ready.
TEST(RuntimeTaskQueue, SourceFileOwnerRecoveryCoalescesExecutionPolicyChanges) {
    ScopedTaskQueueDirectory directory{"source-owner-recovery-coalesces"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));

    task_queue::TaskRequest request{
        .queue_name = "decompilation",
        .task_kind = "regenerate_source_file",
        .deduplication_key = "source-file:owner-recovery",
        .function_identity = "source-file:owner-recovery",
        .payload_json =
            "regenerate-source-file-v6;{\"companionForcedGenerationId\":123,\"companionPriority\":20,"
            "\"deferCompanionDependencyRefresh\":true,\"fileId\":\"generated-source:functions/f.cpp\","
            "\"schemaVersion\":6,\"sourceCacheGenerationId\":123}",
        .input_fingerprint = "source-file-content-v1",
        .requested_revision = 7U,
        .priority = 10,
        .parameters_json = R"({"fileId":"generated-source:functions/f.cpp"})",
        .restart_if_terminal = true,
        .retry_failed_terminal_only = false};
    const auto inserted = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);
    ASSERT_EQ(inserted->size(), 1U);
    auto claimed = (*store)->claim_next("decompilation", "source-owner-worker", std::chrono::seconds{30});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());
    const auto completed_run_id = claimed->value().current_run_id;
    ASSERT_TRUE((*store)->complete(claimed->value().task_id, claimed->value().active_run_id,
                                   "source-owner-worker", "artifact:source-owner"));

    request.payload_json =
        "regenerate-source-file-v6;{\"companionForcedGenerationId\":0,\"companionPriority\":0,"
        "\"deferCompanionDependencyRefresh\":false,\"fileId\":\"generated-source:functions/f.cpp\","
        "\"schemaVersion\":6,\"sourceCacheGenerationId\":0}";
    request.retry_failed_terminal_only = true;
    const auto recovered = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(recovered) << (recovered ? "" : recovered.error().message);
    ASSERT_EQ(recovered->size(), 1U);
    EXPECT_TRUE(recovered->front().coalesced);
    EXPECT_FALSE(recovered->front().new_run)
        << "A no-token owner recovery must not rerun an artifact only because its companion scheduling policy changed";
    const auto unchanged = (*store)->read_task(inserted->front().task_id);
    ASSERT_TRUE(unchanged) << (unchanged ? "" : unchanged.error().message);
    EXPECT_EQ(unchanged->current_run_id, completed_run_id);
    const auto history = (*store)->runs(inserted->front().task_id);
    ASSERT_TRUE(history) << (history ? "" : history.error().message);
    ASSERT_EQ(history->size(), 1U);
}

/// A handler payload schema change must replace the persisted input when its generation fingerprint advances.
TEST(RuntimeTaskQueue, ChangedMasmCompanionFingerprintReplacesCompletedPayload) {
    ScopedTaskQueueDirectory directory{"masm-companion-payload-version"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("masm_companion_generation", 1U));

    task_queue::TaskRequest request{
        .queue_name = "masm_companion_generation",
        .task_kind = "regenerate_masm_companion",
        .deduplication_key = "source-file:legacy-companion",
        .function_identity = "source-file:legacy-companion",
        .payload_json =
            R"({"fileId":"generated-source:functions/example/f.cpp","schemaVersion":2,"sourceDependenciesRefreshRequested":true})",
        .input_fingerprint = "masm-companion-regeneration-v6",
        .requested_revision = 7U,
        .priority = 10,
        .parameters_json = R"({"fileId":"generated-source:functions/example/f.cpp"})",
        .restart_if_terminal = true,
        .retry_failed_terminal_only = true,
    };
    const auto inserted = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);
    ASSERT_EQ(inserted->size(), 1U);
    const auto first = (*store)->claim_next("masm_companion_generation", "legacy-masm-worker",
                                            std::chrono::seconds{30});
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    ASSERT_TRUE(first->has_value());
    const auto old_run_id = first->value().current_run_id;
    ASSERT_TRUE((*store)->complete(first->value().task_id, first->value().active_run_id,
                                   "legacy-masm-worker", "masm_companion_regenerated"));

    request.payload_json =
        R"({"fileId":"generated-source:functions/example/f.cpp","schemaVersion":1})";
    request.input_fingerprint = "masm-companion-regeneration-v7";
    const auto refreshed = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(refreshed) << (refreshed ? "" : refreshed.error().message);
    ASSERT_EQ(refreshed->size(), 1U);
    EXPECT_EQ(refreshed->front().task_id, inserted->front().task_id);
    EXPECT_TRUE(refreshed->front().new_run);

    const auto current = (*store)->read_task(inserted->front().task_id);
    ASSERT_TRUE(current) << (current ? "" : current.error().message);
    EXPECT_EQ(current->status, "pending");
    EXPECT_EQ(current->payload_json, request.payload_json);
    EXPECT_EQ(current->input_fingerprint, request.input_fingerprint);
    EXPECT_NE(current->current_run_id, old_run_id);
}

/// A one-shot full regeneration must restart completed MASM work without making later ordinary refreshes look new.
TEST(RuntimeTaskQueue, ForcedMasmGenerationTokenDoesNotChangeSectionInputIdentity) {
    ScopedTaskQueueDirectory directory{"masm-generation-token-is-execution-policy"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("masm_generation", 1U));

    task_queue::TaskRequest request{
        .queue_name = "masm_generation",
        .task_kind = "regenerate_masm_data_section",
        .deduplication_key = "masm-data-section:section-rdata",
        .function_identity = "masm-data-section:section-rdata",
        .payload_json =
            "regenerate-masm-data-section-v1;{\"regenerationGeneration\":42,\"regionId\":\"section-rdata\"}",
        .input_fingerprint = "section-content-v1",
        .requested_revision = 7U,
        .priority = 10,
        .parameters_json = "masm-data-section:section-rdata",
        .restart_if_terminal = true,
        .retry_failed_terminal_only = false};
    const auto inserted = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);
    ASSERT_EQ(inserted->size(), 1U);
    auto claimed = (*store)->claim_next("masm_generation", "masm-worker", std::chrono::seconds{30});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());
    const auto first_run_id = claimed->value().current_run_id;
    ASSERT_TRUE((*store)->complete(claimed->value().task_id, claimed->value().active_run_id,
                                   "masm-worker", "artifact:section-rdata"));

    request.payload_json =
        "regenerate-masm-data-section-v1;{\"regenerationGeneration\":0,\"regionId\":\"section-rdata\"}";
    request.retry_failed_terminal_only = true;
    const auto targeted_refresh = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(targeted_refresh) << (targeted_refresh ? "" : targeted_refresh.error().message);
    ASSERT_EQ(targeted_refresh->size(), 1U);
    EXPECT_TRUE(targeted_refresh->front().coalesced);
    EXPECT_FALSE(targeted_refresh->front().new_run);
    auto unchanged = (*store)->read_task(inserted->front().task_id);
    ASSERT_TRUE(unchanged) << (unchanged ? "" : unchanged.error().message);
    EXPECT_EQ(unchanged->current_run_id, first_run_id);

    request.payload_json =
        "regenerate-masm-data-section-v1;{\"regenerationGeneration\":43,\"regionId\":\"section-rdata\"}";
    request.retry_failed_terminal_only = false;
    const auto second_forced_generation = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(second_forced_generation) << (second_forced_generation ? "" : second_forced_generation.error().message);
    ASSERT_EQ(second_forced_generation->size(), 1U);
    EXPECT_TRUE(second_forced_generation->front().new_run)
        << "A later explicit full regeneration must still restart a completed section task";
}

/// A changed project revision must not rerun function work when its content fingerprint is unchanged.

TEST(RuntimeTaskQueue, GatedTasksCannotRunBeforeTheirMutationBoundary) {
    ScopedTaskQueueDirectory directory{"gate"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 2U));
    auto gate = (*store)->create_gated_batch("session-one", 14U);
    ASSERT_TRUE(gate) << (gate ? "" : gate.error().message);

    const task_queue::TaskRequest request{"decompilation", "decompile_function", "function-A", "function-A",
                                          R"({"functionId":"function-A"})", "input-a", 14U, 10, *gate};
    const auto enqueued = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    ASSERT_EQ(enqueued->size(), 1U);
    const auto blocked = (*store)->claim_next("decompilation", "worker-one", std::chrono::seconds{30});
    ASSERT_TRUE(blocked) << (blocked ? "" : blocked.error().message);
    EXPECT_FALSE(blocked->has_value());

    ASSERT_TRUE((*store)->release_batch(*gate));
    const auto claimed = (*store)->claim_next("decompilation", "worker-one", std::chrono::seconds{30});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());
    EXPECT_EQ(claimed->value().task_id, enqueued->front().task_id);
    EXPECT_EQ(claimed->value().status, "running");
}

/// Verifies an empty queue poll stays read-only and does not wait behind another SQLite writer.
TEST(RuntimeTaskQueue, EmptyClaimDoesNotAcquireWriterLock) {
    ScopedTaskQueueDirectory directory{"empty-claim-writer-lock"};
    const auto database_path = directory.path() / "runtime.sqlite";
    auto store = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));

    auto writer = recode::runtime::storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(writer) << (writer ? "" : writer.error().message);
    ASSERT_TRUE((*writer)->execute("BEGIN IMMEDIATE;"));
    const auto empty = (*store)->claim_next("decompilation", "empty-worker", std::chrono::seconds{30});
    const auto rolled_back = (*writer)->execute("ROLLBACK;");

    ASSERT_TRUE(rolled_back) << rolled_back.error().message;
    ASSERT_TRUE(empty) << empty.error().message;
    EXPECT_FALSE(empty->has_value());
}

/// Verifies serial source-file workers reserve four work units, then claim the bounded tail separately.
TEST(RuntimeTaskQueue, RegenerationClaimReservesUpToFourTasksPerWorker) {
    ScopedTaskQueueDirectory directory{"four-regeneration-claim"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));
    ASSERT_TRUE((*store)->register_session("session-four-regeneration-claim"));
    EXPECT_EQ(task_queue::task_work_unit_budget("decompile_function"), 100U);
    EXPECT_EQ(task_queue::task_work_unit_budget("regenerate_source_file"), 4U);

    std::vector<task_queue::TaskRequest> requests;
    requests.reserve(17U);
    for (std::size_t index = 0U; index < 17U; ++index) {
        const auto identity = "source-file:" + std::to_string(index);
        requests.push_back(task_queue::TaskRequest{
            .queue_name = "decompilation",
            .task_kind = "regenerate_source_file",
            .deduplication_key = identity,
            .function_identity = identity,
            .payload_json = "{}",
            .input_fingerprint = "fingerprint:" + std::to_string(index),
            .requested_revision = 1U,
            .priority = 10,
        });
    }
    const auto inserted = (*store)->enqueue_page(requests);
    ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);
    ASSERT_EQ(inserted->size(), requests.size());

    const auto first = (*store)->claim_next_batch("decompilation", "session-four-regeneration-claim",
                                                  "owner-four-regeneration-claim", 0U,
                                                  std::chrono::seconds{30});
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    ASSERT_TRUE(first->has_value());
    EXPECT_EQ(first->value().tasks.size(), 4U);
    EXPECT_EQ(first->value().candidate_count, 17U);
    EXPECT_EQ(first->value().work_unit_budget, 4U);
    EXPECT_EQ(first->value().work_units, 4U);
    EXPECT_GE(first->value().claim_elapsed_us, 0);
    EXPECT_GE(first->value().mutex_wait_us, 0);
    EXPECT_GE(first->value().readiness_query_us, 0);
    EXPECT_GE(first->value().candidate_query_us, 0);
    EXPECT_GE(first->value().transaction_elapsed_us, 0);

    std::vector<task_queue::TaskCompletion> completions;
    completions.reserve(first->value().tasks.size());
    const auto started = (*store)->start_claimed_batch_tasks(
        first->value().batch_id, first->value().tasks, "owner-four-regeneration-claim");
    ASSERT_TRUE(started) << (started ? "" : started.error().message);
    ASSERT_EQ(started->size(), 4U);
    EXPECT_TRUE(std::ranges::all_of(*started, [](const auto result) {
        return result == task_queue::TaskClaimStart::started;
    }));
    for (const auto& task : first->value().tasks)
        completions.push_back({task.task_id, task.active_run_id, "test:regenerated"});
    ASSERT_TRUE((*store)->complete_batch(completions, "owner-four-regeneration-claim"));
    const auto completed = (*store)->read_task(first->value().tasks.front().task_id);
    ASSERT_TRUE(completed) << (completed ? "" : completed.error().message);
    EXPECT_EQ(completed->status, "completed");
    EXPECT_EQ(completed->result_key, "test:regenerated");
    ASSERT_TRUE((*store)->release_claim_batch(first->value().batch_id, "owner-four-regeneration-claim"));
    const auto completed_counts = (*store)->counts("decompilation");
    ASSERT_TRUE(completed_counts) << (completed_counts ? "" : completed_counts.error().message);
    EXPECT_EQ(completed_counts->completed, 4U);
    EXPECT_EQ(completed_counts->pending, 13U);

    const auto final = (*store)->claim_next_batch("decompilation", "session-four-regeneration-claim",
                                                  "owner-four-regeneration-claim", 0U,
                                                  std::chrono::seconds{30});
    ASSERT_TRUE(final) << (final ? "" : final.error().message);
    ASSERT_TRUE(final->has_value());
    EXPECT_EQ(final->value().tasks.size(), 4U);
    EXPECT_EQ(final->value().candidate_count, 13U);
    EXPECT_EQ(final->value().work_unit_budget, 4U);
    EXPECT_EQ(final->value().work_units, 4U);
    ASSERT_TRUE((*store)->release_claim_batch(final->value().batch_id, "owner-four-regeneration-claim"));
}

/// Verifies MASM companions are claimed in small batches to reduce serialized queue claim contention.
TEST(RuntimeTaskQueue, MasmCompanionClaimReservesUpToFourTasksPerWorker) {
    ScopedTaskQueueDirectory directory{"four-masm-companion-claim"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));
    ASSERT_TRUE((*store)->register_session("session-four-masm-companion-claim"));
    EXPECT_EQ(task_queue::task_work_unit_budget("regenerate_masm_companion"), 4U);

    std::vector<task_queue::TaskRequest> requests;
    requests.reserve(9U);
    for (std::size_t index = 0U; index < 9U; ++index) {
        const auto identity = "masm-companion:" + std::to_string(index);
        requests.push_back(task_queue::TaskRequest{
            .queue_name = "decompilation",
            .task_kind = "regenerate_masm_companion",
            .deduplication_key = identity,
            .function_identity = identity,
            .payload_json = "{}",
            .input_fingerprint = "fingerprint:" + std::to_string(index),
            .requested_revision = 1U,
            .priority = 10,
        });
    }
    const auto inserted = (*store)->enqueue_page(requests);
    ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);
    ASSERT_EQ(inserted->size(), requests.size());

    const auto first = (*store)->claim_next_batch("decompilation", "session-four-masm-companion-claim",
                                                  "owner-four-masm-companion-claim", 0U,
                                                  std::chrono::seconds{30});
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    ASSERT_TRUE(first->has_value());
    EXPECT_EQ(first->value().tasks.size(), 4U);
    EXPECT_EQ(first->value().work_unit_budget, 4U);
    EXPECT_EQ(first->value().work_units, 4U);
    ASSERT_TRUE((*store)->release_claim_batch(first->value().batch_id, "owner-four-masm-companion-claim"));
}

/// Verifies a single-member decompilation claim starts atomically without a second queue transaction.
TEST(RuntimeTaskQueue, DecompilationClaimStartsMemberInline) {
    ScopedTaskQueueDirectory directory{"decompilation-inline-start"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));
    ASSERT_TRUE((*store)->register_session("session-inline-start"));
    const task_queue::TaskRequest request{"decompilation", "decompile_function", "function-inline-start",
                                          "function-inline-start", "{}", "fingerprint-inline-start", 1U, 10};
    const auto enqueued = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    ASSERT_EQ(enqueued->size(), 1U);

    const auto claimed = (*store)->claim_next_batch("decompilation", "session-inline-start", "owner-inline-start",
                                                    0U, std::chrono::seconds{30}, true);
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());
    ASSERT_EQ(claimed->value().tasks.size(), 1U);
    EXPECT_TRUE(claimed->value().members_started_inline);
    EXPECT_GT(claimed->value().tasks.front().started_at_ms, 0);

    const std::array completion{
        task_queue::TaskCompletion{claimed->value().tasks.front().task_id,
                                   claimed->value().tasks.front().active_run_id, "test:decompiled"}};
    ASSERT_TRUE((*store)->complete_batch(completion, "owner-inline-start"));
    ASSERT_TRUE((*store)->release_claim_batch(claimed->value().batch_id, "owner-inline-start"));
    const auto completed = (*store)->read_task(claimed->value().tasks.front().task_id);
    ASSERT_TRUE(completed) << (completed ? "" : completed.error().message);
    EXPECT_EQ(completed->status, "completed");
}

/// Verifies a pause requested after batch start is observable and release preserves the paused task.
TEST(RuntimeTaskQueue, ClaimedBatchPauseRequestIsDetectedAndReleased) {
    ScopedTaskQueueDirectory directory{"batch-pause-request"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));
    ASSERT_TRUE((*store)->register_session("session-batch-pause-request"));
    const std::array requests{
        task_queue::TaskRequest{"decompilation", "regenerate_source_file", "source-file:pause-a",
                                "source-file:pause-a", "{}", "fingerprint-pause-a", 1U, 10, std::nullopt},
        task_queue::TaskRequest{"decompilation", "regenerate_source_file", "source-file:pause-b",
                                "source-file:pause-b", "{}", "fingerprint-pause-b", 1U, 10, std::nullopt},
    };
    const auto enqueued = (*store)->enqueue_page(requests);
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    ASSERT_EQ(enqueued->size(), requests.size());

    const auto batch = (*store)->claim_next_batch("decompilation", "session-batch-pause-request",
                                                  "owner-batch-pause-request", 0U,
                                                  std::chrono::seconds{30});
    ASSERT_TRUE(batch) << (batch ? "" : batch.error().message);
    ASSERT_TRUE(batch->has_value());
    ASSERT_EQ(batch->value().tasks.size(), 2U);
    const auto started = (*store)->start_claimed_batch_tasks(
        batch->value().batch_id, batch->value().tasks, "owner-batch-pause-request");
    ASSERT_TRUE(started) << (started ? "" : started.error().message);
    ASSERT_TRUE(std::ranges::all_of(*started, [](const auto result) {
        return result == task_queue::TaskClaimStart::started;
    }));

    const auto paused = (*store)->control_task(batch->value().tasks.front().task_id,
                                               task_queue::TaskControlAction::pause);
    ASSERT_TRUE(paused) << (paused ? "" : paused.error().message);
    const auto pause_requested =
        (*store)->claimed_batch_has_pause_request(batch->value().batch_id, "owner-batch-pause-request");
    ASSERT_TRUE(pause_requested) << (pause_requested ? "" : pause_requested.error().message);
    EXPECT_TRUE(*pause_requested);
    ASSERT_TRUE((*store)->release_claim_batch(batch->value().batch_id, "owner-batch-pause-request"));
    const auto counts = (*store)->counts("decompilation");
    ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
    EXPECT_EQ(counts->paused, 1U);
    EXPECT_EQ(counts->pending, 1U);
    EXPECT_EQ(counts->running, 0U);
}

/// Captures the oldest active function run so a coordinator can exclude signatures that may publish during its scan.
TEST(RuntimeTaskQueue, MinimumRunningFunctionRunIdIgnoresCoordinatorAndOtherTaskKinds) {
    ScopedTaskQueueDirectory directory{"function-run-watermark"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 3U));

    const std::array requests{
        task_queue::TaskRequest{"decompilation", "decompile_function", "function-watermark-a",
                                "function-watermark-a", "{}", "fingerprint-a", 1U, 10, std::nullopt},
        task_queue::TaskRequest{"decompilation", "decompile_function", "function-watermark-b",
                                "function-watermark-b", "{}", "fingerprint-b", 1U, 10, std::nullopt},
        task_queue::TaskRequest{"decompilation", "source_refresh", "coordinator-watermark",
                                "", "{}", "fingerprint-coordinator", 1U, 0, std::nullopt},
    };
    const auto enqueued = (*store)->enqueue_page(requests);
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    ASSERT_EQ(enqueued->size(), requests.size());

    const auto first = (*store)->claim_next("decompilation", "function-worker-a", std::chrono::seconds{30});
    const auto second = (*store)->claim_next("decompilation", "function-worker-b", std::chrono::seconds{30});
    ASSERT_TRUE(first);
    ASSERT_TRUE(second);
    ASSERT_TRUE(first->has_value());
    ASSERT_TRUE(second->has_value());
    EXPECT_EQ(first->value().task_kind, "source_refresh");
    EXPECT_EQ(second->value().task_kind, "decompile_function");

    const auto watermark = (*store)->minimum_running_function_run_id(first->value().task_id);
    ASSERT_TRUE(watermark) << (watermark ? "" : watermark.error().message);
    EXPECT_EQ(*watermark, second->value().active_run_id);
}

/// Verifies one bulk request creates separate durable telemetry roots and pending coalescing preserves each root.
TEST(RuntimeTaskQueue, BulkEnqueuePersistsIndependentPerTaskTelemetryContexts) {
    telemetry::initialize("runtime-task-queue-context-test");
    ScopedTaskQueueDirectory directory{"task-context"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 2U));

    const std::array requests{
        task_queue::TaskRequest{"decompilation", "decompile_function", "function-context-a",
                                "function-context-a", "{}", "fingerprint-context-a", 7U, 10, std::nullopt},
        task_queue::TaskRequest{"decompilation", "decompile_function", "function-context-b",
                                "function-context-b", "{}", "fingerprint-context-b", 7U, 10, std::nullopt},
    };
    std::array<std::int64_t, 2> task_ids{};
    std::string bulk_trace_id;
    {
        const core::OperationId bulk_operation_id{"op_task_queue_bulk_context"};
        telemetry::Span bulk_span{"test.task_queue.bulk_enqueue", bulk_operation_id, telemetry::SpanKind::internal,
                                  "task_queue"};
        ASSERT_TRUE(bulk_span.valid());
        bulk_trace_id = bulk_span.trace_id();
        const auto inserted = (*store)->enqueue_page(requests);
        ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);
        ASSERT_EQ(inserted->size(), task_ids.size());
        for (std::size_t index = 0; index < task_ids.size(); ++index)
            task_ids[index] = inserted->at(index).task_id;

        // Pending duplicate requests share the existing row and therefore keep its original task-level trace.
        const auto coalesced = (*store)->enqueue_page(requests);
        ASSERT_TRUE(coalesced) << (coalesced ? "" : coalesced.error().message);
        ASSERT_EQ(coalesced->size(), task_ids.size());
        for (std::size_t index = 0; index < task_ids.size(); ++index) {
            EXPECT_TRUE(coalesced->at(index).coalesced);
            EXPECT_EQ(coalesced->at(index).task_id, task_ids[index]);
        }
    }

    // Reopening proves the task link is durable SQLite data, not an in-memory queue side table.
    auto first_connection = std::move(*store);
    first_connection.reset();
    store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    std::array<std::string, 2> operation_ids;
    std::array<std::string, 2> trace_ids;
    for (std::size_t index = 0; index < task_ids.size(); ++index) {
        const auto persisted = (*store)->read_task(task_ids[index]);
        ASSERT_TRUE(persisted) << (persisted ? "" : persisted.error().message);
        EXPECT_FALSE(persisted->operation_id.empty());
        EXPECT_NE(persisted->operation_id, "op_task_queue_bulk_context");
        EXPECT_TRUE(persisted->traceparent.starts_with("00-"));
        const auto restored = telemetry::extract_context(
            persisted->traceparent, "", core::OperationId{persisted->operation_id});
        ASSERT_TRUE(restored.valid());
        operation_ids[index] = persisted->operation_id;
        trace_ids[index] = restored.trace_id();
    }
    EXPECT_NE(operation_ids[0], operation_ids[1]);
    EXPECT_NE(trace_ids[0], trace_ids[1]);
    EXPECT_NE(trace_ids[0], bulk_trace_id);
    EXPECT_NE(trace_ids[1], bulk_trace_id);
}

/// Verifies pending-task coalescing replaces an already released gate with the newer mutation's gate.
TEST(RuntimeTaskQueue, CoalescedMutationRefreshStaysGatedByTheNewestBatch) {
    ScopedTaskQueueDirectory directory{"replace-gate"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));

    const auto first_gate = (*store)->create_gated_batch("session-one", 14U);
    ASSERT_TRUE(first_gate) << (first_gate ? "" : first_gate.error().message);
    task_queue::TaskRequest first{"decompilation", "decompile_function", "function-gated", "function-gated",
                                  "{\"revision\":14}", "input-14", 14U, 10, *first_gate};
    const auto initial = (*store)->enqueue_page(std::span{&first, 1U});
    ASSERT_TRUE(initial) << (initial ? "" : initial.error().message);
    ASSERT_TRUE((*store)->release_batch(*first_gate));

    const auto second_gate = (*store)->create_gated_batch("session-one", 15U);
    ASSERT_TRUE(second_gate) << (second_gate ? "" : second_gate.error().message);
    first.payload_json = "{\"revision\":15}";
    first.input_fingerprint = "input-15";
    first.requested_revision = 15U;
    first.gate_batch_id = *second_gate;
    const auto coalesced = (*store)->enqueue_page(std::span{&first, 1U});
    ASSERT_TRUE(coalesced) << (coalesced ? "" : coalesced.error().message);
    ASSERT_EQ(coalesced->size(), 1U);
    EXPECT_TRUE(coalesced->front().coalesced);
    EXPECT_EQ(coalesced->front().task_id, initial->front().task_id);

    const auto still_gated = (*store)->claim_next("decompilation", "worker-gated", std::chrono::seconds{30});
    ASSERT_TRUE(still_gated) << (still_gated ? "" : still_gated.error().message);
    EXPECT_FALSE(still_gated->has_value());

    ASSERT_TRUE((*store)->release_batch(*second_gate));
    const auto released = (*store)->claim_next("decompilation", "worker-gated", std::chrono::seconds{30});
    ASSERT_TRUE(released) << (released ? "" : released.error().message);
    ASSERT_TRUE(released->has_value());
    EXPECT_EQ(released->value().input_fingerprint, "input-15");
}

/// Verifies one live project's mutation gate is not released merely because a second session opened the same sidecar.
TEST(RuntimeTaskQueue, RecoveryPreservesGatesOwnedByAnotherLiveSession) {
    ScopedTaskQueueDirectory directory{"live-session-gate"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->register_session("session-live"));
    ASSERT_TRUE((*store)->register_session("session-opening"));
    const auto gate = (*store)->create_gated_batch("session-live", 12U);
    ASSERT_TRUE(gate) << (gate ? "" : gate.error().message);

    const auto while_live = (*store)->release_recovered_batches("session-opening");
    ASSERT_TRUE(while_live) << (while_live ? "" : while_live.error().message);
    EXPECT_EQ(*while_live, 0U);

    ASSERT_TRUE((*store)->close_session("session-live"));
    const auto after_close = (*store)->release_recovered_batches("session-opening");
    ASSERT_TRUE(after_close) << (after_close ? "" : after_close.error().message);
    EXPECT_EQ(*after_close, 1U);
}

/// Verifies expired session heartbeats release abandoned running leases before their long task lease expires.
TEST(RuntimeTaskQueue, RecoveryReclaimsLeasesFromHeartbeatStaleSessions) {
    ScopedTaskQueueDirectory directory{"stale-session-lease"};
    const auto database_path = directory.path() / "runtime.sqlite";
    auto store = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 2U));
    ASSERT_TRUE((*store)->register_session("session-stale-owner"));
    ASSERT_TRUE((*store)->register_session("session-current"));

    const std::array requests{
        task_queue::TaskRequest{.queue_name = "decompilation", .task_kind = "decompile_function",
                                .deduplication_key = "function-stale", .function_identity = "function-stale",
                                .payload_json = "{}", .input_fingerprint = "input-stale",
                                .requested_revision = 1U, .priority = 10,
                                .parameters_json = R"({"functionIdentity":"function-stale"})"},
        task_queue::TaskRequest{.queue_name = "decompilation", .task_kind = "decompile_function",
                                .deduplication_key = "function-successor", .function_identity = "function-successor",
                                .payload_json = "{}", .input_fingerprint = "input-old",
                                .requested_revision = 1U, .priority = 10,
                                .parameters_json = R"({"functionIdentity":"function-successor"})"}};
    const auto enqueued = (*store)->enqueue_page(requests);
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    ASSERT_EQ(enqueued->size(), 2U);
    const auto first_claim = (*store)->claim_next("decompilation", "session-stale-owner", std::chrono::hours{1});
    ASSERT_TRUE(first_claim) << (first_claim ? "" : first_claim.error().message);
    ASSERT_TRUE(first_claim->has_value());
    const auto successor_claim = (*store)->claim_next("decompilation", "session-stale-owner", std::chrono::hours{1});
    ASSERT_TRUE(successor_claim) << (successor_claim ? "" : successor_claim.error().message);
    ASSERT_TRUE(successor_claim->has_value());

    auto successor_request = requests[1];
    successor_request.input_fingerprint = "input-new";
    successor_request.requested_revision = 2U;
    const auto successor = (*store)->enqueue_page(std::span{&successor_request, 1U});
    ASSERT_TRUE(successor) << (successor ? "" : successor.error().message);
    ASSERT_EQ(successor->size(), 1U);
    EXPECT_TRUE(successor->front().coalesced);
    EXPECT_TRUE(successor->front().new_run);
    EXPECT_EQ(successor->front().task_id, enqueued->at(1).task_id);

    const auto while_live = (*store)->recover_abandoned_leases("session-current");
    ASSERT_TRUE(while_live) << (while_live ? "" : while_live.error().message);
    EXPECT_EQ(*while_live, 0U);

    auto writer = recode::runtime::storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(writer) << (writer ? "" : writer.error().message);
    ASSERT_TRUE((*writer)->execute(
        "UPDATE queue_sessions SET heartbeat_at_ms=0 WHERE session_id='session-stale-owner';"));
    const auto recovered = (*store)->recover_abandoned_leases("session-current", std::chrono::milliseconds{1});
    ASSERT_TRUE(recovered) << (recovered ? "" : recovered.error().message);
    EXPECT_EQ(*recovered, 2U);

    const auto stable_task = (*store)->read_task(enqueued->at(1).task_id);
    ASSERT_TRUE(stable_task) << (stable_task ? "" : stable_task.error().message);
    EXPECT_EQ(stable_task->status, "pending");
    EXPECT_EQ(stable_task->input_fingerprint, "input-new");
    const auto history = (*store)->runs(enqueued->at(1).task_id);
    ASSERT_TRUE(history) << (history ? "" : history.error().message);
    ASSERT_EQ(history->size(), 2U);
    EXPECT_FALSE(history->at(0).input_fingerprint.empty());
    EXPECT_EQ(history->at(0).status, "pending");
    EXPECT_FALSE(history->at(1).input_fingerprint.empty());
    EXPECT_NE(history->at(0).input_fingerprint, history->at(1).input_fingerprint);
    EXPECT_EQ(history->at(1).status, "superseded");

    const auto retried = (*store)->claim_next("decompilation", "session-current", std::chrono::seconds{30});
    ASSERT_TRUE(retried) << (retried ? "" : retried.error().message);
    ASSERT_TRUE(retried->has_value());
    EXPECT_EQ(retried->value().task_id, enqueued->front().task_id);
    EXPECT_EQ(retried->value().attempt_count, 2U);
    const auto requested_generation = (*store)->claim_next("decompilation", "session-current", std::chrono::seconds{30});
    ASSERT_TRUE(requested_generation) << (requested_generation ? "" : requested_generation.error().message);
    ASSERT_TRUE(requested_generation->has_value());
    EXPECT_EQ(requested_generation->value().task_id, enqueued->at(1).task_id);
    EXPECT_EQ(requested_generation->value().input_fingerprint, "input-new");
}

/// Verifies an abandoned gated mutation survives a database reopen and is claimable only after recovery explicitly opens it.
TEST(RuntimeTaskQueue, AbandonedGateStaysClosedAcrossSidecarReopenUntilRecovery) {
    ScopedTaskQueueDirectory directory{"reopen-gate"};
    const auto database_path = directory.path() / "runtime.sqlite";
    auto before_restart = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(before_restart) << (before_restart ? "" : before_restart.error().message);
    ASSERT_TRUE((*before_restart)->configure_queue("decompilation", 1U));
    ASSERT_TRUE((*before_restart)->register_session("session-before-restart"));
    const auto gate = (*before_restart)->create_gated_batch("session-before-restart", 21U);
    ASSERT_TRUE(gate) << (gate ? "" : gate.error().message);
    const task_queue::TaskRequest request{"decompilation", "decompile_function", "function-restart",
                                          "function-restart", "{}", "input-restart", 21U, 10, *gate};
    const auto inserted = (*before_restart)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);
    ASSERT_TRUE((*before_restart)->close_session("session-before-restart"));
    before_restart->reset();

    auto after_restart = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(after_restart) << (after_restart ? "" : after_restart.error().message);
    const auto still_gated = (*after_restart)->claim_next("decompilation", "session-after-restart",
                                                           std::chrono::seconds{30});
    ASSERT_TRUE(still_gated) << (still_gated ? "" : still_gated.error().message);
    EXPECT_FALSE(still_gated->has_value());

    const auto released = (*after_restart)->release_recovered_batches("session-after-restart");
    ASSERT_TRUE(released) << (released ? "" : released.error().message);
    EXPECT_EQ(*released, 1U);
    const auto claimable = (*after_restart)->claim_next("decompilation", "session-after-restart",
                                                        std::chrono::seconds{30});
    ASSERT_TRUE(claimable) << (claimable ? "" : claimable.error().message);
    ASSERT_TRUE(claimable->has_value());
    EXPECT_EQ(claimable->value().task_id, inserted->front().task_id);
}

/// Verifies explicit params define one stable task while mutable project inputs create separate execution runs.
TEST(RuntimeTaskQueue, StableParametersReuseTaskAcrossPendingAndRunningInputChanges) {
    ScopedTaskQueueDirectory directory{"pending-running"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 2U));

    task_queue::TaskRequest first{.queue_name = "decompilation", .task_kind = "decompile_function",
                                  .deduplication_key = "function-B", .function_identity = "function-B",
                                  .payload_json = R"({"functionId":"function-B","globalState":"snapshot-4"})",
                                  .input_fingerprint = "input-4", .requested_revision = 4U, .priority = 20,
                                  .parameters_json = R"({"functionIdentity":"function-B"})"};
    const auto queued = (*store)->enqueue_page(std::span{&first, 1U});
    ASSERT_TRUE(queued) << (queued ? "" : queued.error().message);
    ASSERT_EQ(queued->size(), 1U);

    auto newer = first;
    newer.payload_json = R"({"functionId":"function-B","globalState":"snapshot-5"})";
    newer.input_fingerprint = "input-5";
    newer.requested_revision = 5U;
    const auto coalesced = (*store)->enqueue_page(std::span{&newer, 1U});
    ASSERT_TRUE(coalesced) << (coalesced ? "" : coalesced.error().message);
    ASSERT_EQ(coalesced->size(), 1U);
    EXPECT_TRUE(coalesced->front().coalesced);
    EXPECT_TRUE(coalesced->front().new_run);
    EXPECT_EQ(coalesced->front().task_id, queued->front().task_id);

    auto stale = newer;
    stale.payload_json = R"({"functionId":"function-B","globalState":"snapshot-3"})";
    stale.input_fingerprint = "input-3";
    stale.requested_revision = 3U;
    const auto ignored_stale = (*store)->enqueue_page(std::span{&stale, 1U});
    ASSERT_TRUE(ignored_stale) << (ignored_stale ? "" : ignored_stale.error().message);
    ASSERT_EQ(ignored_stale->size(), 1U);
    EXPECT_TRUE(ignored_stale->front().coalesced);
    EXPECT_FALSE(ignored_stale->front().new_run);
    const auto current_pending = (*store)->list("decompilation", 0, 10U, "pending");
    ASSERT_TRUE(current_pending) << (current_pending ? "" : current_pending.error().message);
    ASSERT_EQ(current_pending->size(), 1U);
    EXPECT_EQ(current_pending->front().requested_revision, 5U);
    EXPECT_EQ(current_pending->front().input_fingerprint, "input-5");

    const auto running = (*store)->claim_next("decompilation", "worker-one", std::chrono::seconds{30});
    ASSERT_TRUE(running) << (running ? "" : running.error().message);
    ASSERT_TRUE(running->has_value());
    EXPECT_EQ(running->value().input_fingerprint, "input-5");

    const auto running_successor = (*store)->enqueue_page(std::span{&newer, 1U});
    ASSERT_TRUE(running_successor) << (running_successor ? "" : running_successor.error().message);
    ASSERT_EQ(running_successor->size(), 1U);
    EXPECT_TRUE(running_successor->front().coalesced);
    EXPECT_FALSE(running_successor->front().new_run);
    EXPECT_EQ(running_successor->front().task_id, running->value().task_id);

    newer.input_fingerprint = "input-6";
    newer.requested_revision = 6U;
    newer.payload_json = R"({"functionId":"function-B","globalState":"snapshot-6"})";
    const auto successor = (*store)->enqueue_page(std::span{&newer, 1U});
    ASSERT_TRUE(successor) << (successor ? "" : successor.error().message);
    ASSERT_EQ(successor->size(), 1U);
    EXPECT_TRUE(successor->front().coalesced);
    EXPECT_TRUE(successor->front().new_run);
    EXPECT_EQ(successor->front().task_id, running_successor->front().task_id);

    const auto advanced = (*store)->read_task(running->value().task_id);
    ASSERT_TRUE(advanced) << (advanced ? "" : advanced.error().message);
    EXPECT_EQ(advanced->parameters_hash, running->value().parameters_hash);
    EXPECT_EQ(advanced->parameters_json, R"({"functionIdentity":"function-B"})");
    EXPECT_NE(advanced->current_run_id, running->value().current_run_id);

    // The old worker may finish, but its run is fenced and only releases the stable task for its newest input.
    ASSERT_TRUE((*store)->complete(running->value().task_id, running->value().active_run_id, "worker-one",
                                   "stale-artifact"));

    const auto next = (*store)->claim_next("decompilation", "worker-two", std::chrono::seconds{30});
    ASSERT_TRUE(next) << (next ? "" : next.error().message);
    ASSERT_TRUE(next->has_value());
    EXPECT_EQ(next->value().task_id, running->value().task_id);
    EXPECT_EQ(next->value().input_fingerprint, "input-6");
}

/// Verifies a per-run source-text cache token travels as mutable execution input, not as a new file-task identity.
TEST(RuntimeTaskQueue, SourceFileCacheGenerationChangesReuseTheStableFileTask) {
    ScopedTaskQueueDirectory directory{"source-cache-generation"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 2U));

    task_queue::TaskRequest first{
        .queue_name = "decompilation",
        .task_kind = "regenerate_source_file",
        .deduplication_key = "source-file:function-layout-A",
        .function_identity = "source-file:function-layout-A",
        .payload_json =
            R"(regenerate-source-file-v2;{"schemaVersion":2,"sourceKind":0,"sourceId":"function-layout-A","sourceCacheGenerationId":17})",
        .input_fingerprint = "source-revision-17",
        .requested_revision = 17U,
        .parameters_json = R"({"sourceKind":0,"sourceId":"function-layout-A"})"};
    const auto initial = (*store)->enqueue_page(std::span{&first, 1U});
    ASSERT_TRUE(initial) << (initial ? "" : initial.error().message);
    ASSERT_EQ(initial->size(), 1U);

    auto next_generation = first;
    next_generation.payload_json =
        R"(regenerate-source-file-v2;{"schemaVersion":2,"sourceKind":0,"sourceId":"function-layout-A","sourceCacheGenerationId":18})";
    next_generation.input_fingerprint = "source-revision-18";
    next_generation.requested_revision = 18U;
    const auto refreshed = (*store)->enqueue_page(std::span{&next_generation, 1U});
    ASSERT_TRUE(refreshed) << (refreshed ? "" : refreshed.error().message);
    ASSERT_EQ(refreshed->size(), 1U);
    EXPECT_TRUE(refreshed->front().coalesced);
    EXPECT_EQ(refreshed->front().task_id, initial->front().task_id);

    const auto current = (*store)->read_task(initial->front().task_id);
    ASSERT_TRUE(current) << (current ? "" : current.error().message);
    EXPECT_EQ(current->parameters_json, first.parameters_json);
    EXPECT_EQ(current->payload_json, next_generation.payload_json);
}

/// Verifies identical function requests from separate SQLite connections share the active run and only failed work
/// is retried when a coordinator replays its durable page after a restart.
TEST(RuntimeTaskQueue, GlobalFunctionRequestsJoinOneRunAndRetryOnlyFailedResults) {
    ScopedTaskQueueDirectory directory{"global-function-coalescing"};
    const auto database_path = directory.path() / "runtime.sqlite";
    auto first_store = task_queue::SqliteTaskQueue::open(database_path);
    auto second_store = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(first_store) << (first_store ? "" : first_store.error().message);
    ASSERT_TRUE(second_store) << (second_store ? "" : second_store.error().message);
    ASSERT_TRUE((*first_store)->configure_queue("decompilation", 2U));

    task_queue::TaskRequest request{
        .queue_name = "decompilation",
        .task_kind = "decompile_function",
        .deduplication_key = "function-global",
        .function_identity = "function-global",
        .payload_json = "{}",
        .input_fingerprint = "",
        .requested_revision = 12U,
        .priority = 10,
        .parameters_json = R"({"functionIdentity":"function-global"})",
        .restart_if_terminal = true,
        .retry_failed_terminal_only = true};
    const auto inserted = (*first_store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);
    ASSERT_EQ(inserted->size(), 1U);
    const auto claimed = (*first_store)->claim_next("decompilation", "global-worker", std::chrono::seconds{30});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());
    const auto active_run_id = claimed->value().active_run_id;

    std::array<std::optional<core::Result<std::vector<task_queue::EnqueueResult>>>, 2U> results;
    std::array<task_queue::TaskRequest, 2U> duplicate_requests{request, request};
    std::jthread first_submitter{[&] {
        results[0].emplace((*first_store)->enqueue_page(std::span{&duplicate_requests[0], 1U}));
    }};
    std::jthread second_submitter{[&] {
        results[1].emplace((*second_store)->enqueue_page(std::span{&duplicate_requests[1], 1U}));
    }};
    first_submitter.join();
    second_submitter.join();
    for (const auto& result : results) {
        ASSERT_TRUE(result.has_value());
        ASSERT_TRUE(*result) << (result->has_value() ? "" : result->error().message);
        ASSERT_EQ(result->value().size(), 1U);
        EXPECT_TRUE(result->value().front().coalesced);
        EXPECT_FALSE(result->value().front().new_run);
        EXPECT_EQ(result->value().front().task_id, inserted->front().task_id);
    }
    const auto unchanged = (*first_store)->read_task(inserted->front().task_id);
    ASSERT_TRUE(unchanged) << (unchanged ? "" : unchanged.error().message);
    EXPECT_EQ(unchanged->active_run_id, active_run_id);
    EXPECT_EQ(unchanged->current_run_id, active_run_id);
    const auto no_second_claim = (*second_store)->claim_next("decompilation", "duplicate-worker",
                                                              std::chrono::seconds{30});
    ASSERT_TRUE(no_second_claim) << (no_second_claim ? "" : no_second_claim.error().message);
    EXPECT_FALSE(no_second_claim->has_value());

    ASSERT_TRUE((*first_store)->complete(claimed->value().task_id, active_run_id, "global-worker", "artifact:global"));
    const auto replay_completed_page = (*second_store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(replay_completed_page) << (replay_completed_page ? "" : replay_completed_page.error().message);
    EXPECT_FALSE(replay_completed_page->front().new_run)
        << "A crash-replayed page must treat a matching completed function as already satisfied";

    request.deduplication_key = "function-global-failed";
    request.function_identity = "function-global-failed";
    request.parameters_json = R"({"functionIdentity":"function-global-failed"})";
    const auto failed_task = (*first_store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(failed_task) << (failed_task ? "" : failed_task.error().message);
    const auto failed_claim = (*first_store)->claim_next("decompilation", "failed-worker",
                                                          std::chrono::seconds{30});
    ASSERT_TRUE(failed_claim) << (failed_claim ? "" : failed_claim.error().message);
    ASSERT_TRUE(failed_claim->has_value());
    ASSERT_TRUE((*first_store)->fail(failed_claim->value().task_id, "failed-worker", "stable failure", false,
                                    1U, std::chrono::milliseconds::zero()));
    const auto retry_failed_page = (*second_store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(retry_failed_page) << (retry_failed_page ? "" : retry_failed_page.error().message);
    EXPECT_TRUE(retry_failed_page->front().new_run)
        << "A new coordinator pass must be able to retry the same failed function generation";
}

/// Verifies a final materialization sweep reuses a completed companion for identical C++ input but advances it when
/// the source fingerprint changes.
TEST(RuntimeTaskQueue, CompletedMasmCompanionIsReusedUntilItsSourceChanges) {
    ScopedTaskQueueDirectory directory{"masm-companion-same-input-reuse"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("masm_companion_generation", 2U));

    task_queue::TaskRequest request{
        .queue_name = "masm_companion_generation",
        .task_kind = "regenerate_masm_companion",
        .deduplication_key = "generated-source:functions/f.cpp",
        .function_identity = "generated-source:functions/f.cpp",
        .payload_json = R"({"fileId":"generated-source:functions/f.cpp","sourceDependenciesRefreshRequested":false})",
        .input_fingerprint = "cpp-input-v1",
        .requested_revision = 7U,
        .priority = 100,
        .parameters_json = R"({"fileId":"generated-source:functions/f.cpp"})"};
    const auto inserted = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);
    auto claimed = (*store)->claim_next("masm_companion_generation", "masm-worker", std::chrono::seconds{30});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());
    ASSERT_TRUE((*store)->yield_task(claimed->value().task_id, claimed->value().active_run_id, "masm-worker",
                                     R"({"fileId":"generated-source:functions/f.cpp","sourceDependenciesRefreshRequested":true})",
                                     0U, 0U, std::chrono::milliseconds::zero()));
    claimed = (*store)->claim_next("masm_companion_generation", "masm-worker", std::chrono::seconds(30));
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());
    ASSERT_TRUE((*store)->complete(claimed->value().task_id, claimed->value().active_run_id, "masm-worker",
                                   "masm:generated-source:functions/f.cpp"));

    const auto unchanged = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(unchanged) << (unchanged ? "" : unchanged.error().message);
    EXPECT_TRUE(unchanged->front().coalesced);
    EXPECT_FALSE(unchanged->front().new_run)
        << "Execution-only dependency-refresh state must not rerender a companion already produced from this exact C++ input";

    request.input_fingerprint = "cpp-input-v2";
    const auto changed = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(changed) << (changed ? "" : changed.error().message);
    EXPECT_TRUE(changed->front().new_run)
        << "A changed source fingerprint must still schedule a fresh MASM companion";
}

/// A changed project revision must not rerun function work when its content fingerprint is unchanged.
TEST(RuntimeTaskQueue, CompletedFunctionInputIsReusedAcrossUnrelatedProjectRevisions) {
    ScopedTaskQueueDirectory directory{"function-same-input-new-revision-reuse"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 2U));

    task_queue::TaskRequest request{
        .queue_name = "decompilation",
        .task_kind = "decompile_function",
        .deduplication_key = "function-stable-input",
        .function_identity = "function-stable-input",
        .payload_json = R"({"schemaVersion":1})",
        .input_fingerprint = "function-input-v1",
        .requested_revision = 7U,
        .priority = 100,
        .parameters_json = R"({"functionIdentity":"function-stable-input"})"};
    const auto inserted = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);
    auto claimed = (*store)->claim_next("decompilation", "function-worker", std::chrono::seconds{30});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());
    ASSERT_TRUE((*store)->complete(claimed->value().task_id, claimed->value().active_run_id, "function-worker",
                                   "artifact:function-stable-input"));

    request.requested_revision = 8U;
    const auto unchanged = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(unchanged) << (unchanged ? "" : unchanged.error().message);
    EXPECT_TRUE(unchanged->front().coalesced);
    EXPECT_FALSE(unchanged->front().new_run)
        << "A project revision change outside this function must reuse its completed content-identical artifact";

    request.input_fingerprint = "function-input-v2";
    const auto changed = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(changed) << (changed ? "" : changed.error().message);
    EXPECT_TRUE(changed->front().new_run)
        << "Changed function content must still schedule a new decompilation run";
}

/// Verifies legacy parent links cannot gate or cancel a globally shared function task when a coordinator pauses/stops.
TEST(RuntimeTaskQueue, LegacyFunctionParentLinkDoesNotControlGlobalWork) {
    ScopedTaskQueueDirectory directory{"global-function-parent-isolation"};
    const auto database_path = directory.path() / "runtime.sqlite";
    auto store = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 2U));

    const task_queue::TaskRequest parent_request{
        .queue_name = "decompilation",
        .task_kind = "source_refresh",
        .deduplication_key = "all-functions",
        .payload_json = "{}",
        .input_fingerprint = "project-scan",
        .requested_revision = 1U,
        .priority = 20,
        .parameters_json = R"({"scope":"all"})"};
    const auto parent = (*store)->enqueue_page(std::span{&parent_request, 1U});
    ASSERT_TRUE(parent) << (parent ? "" : parent.error().message);
    const task_queue::TaskRequest function_request{
        .queue_name = "decompilation",
        .task_kind = "decompile_function",
        .deduplication_key = "function-parentless",
        .function_identity = "function-parentless",
        .payload_json = "{}",
        .input_fingerprint = "",
        .requested_revision = 1U,
        .priority = 10,
        .parameters_json = R"({"functionIdentity":"function-parentless"})",
        .parent_task_id = parent->front().task_id};
    const auto child = (*store)->enqueue_page(std::span{&function_request, 1U});
    ASSERT_TRUE(child) << (child ? "" : child.error().message);
    ASSERT_TRUE(child->front().coalesced == false);
    auto persisted_child = (*store)->read_task(child->front().task_id);
    ASSERT_TRUE(persisted_child) << (persisted_child ? "" : persisted_child.error().message);
    EXPECT_FALSE(persisted_child->parent_task_id.has_value())
        << "New global function tasks must not persist their discovering coordinator";

    // Simulate a legacy sidecar row written before function work became global.
    auto legacy_writer = recode::runtime::storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(legacy_writer) << (legacy_writer ? "" : legacy_writer.error().message);
    ASSERT_TRUE((*legacy_writer)->execute(
        "UPDATE runtime_tasks SET parent_task_id=" + std::to_string(parent->front().task_id) +
        " WHERE task_id=" + std::to_string(child->front().task_id) + ";"));
    const auto paused_parent = (*store)->control_task(parent->front().task_id, task_queue::TaskControlAction::pause);
    ASSERT_TRUE(paused_parent) << (paused_parent ? "" : paused_parent.error().message);

    const auto claimed = (*store)->claim_next("decompilation", "global-function-worker", std::chrono::seconds{30});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value()) << "A legacy coordinator pause must not gate a global function task";
    EXPECT_EQ(claimed->value().task_id, child->front().task_id);
    const auto stopped_parent = (*store)->control_task(parent->front().task_id, task_queue::TaskControlAction::stop);
    ASSERT_TRUE(stopped_parent) << (stopped_parent ? "" : stopped_parent.error().message);
    const auto still_running = (*store)->read_task(child->front().task_id);
    ASSERT_TRUE(still_running) << (still_running ? "" : still_running.error().message);
    EXPECT_EQ(still_running->status, "running");
    EXPECT_EQ(still_running->lease_owner, "global-function-worker");
    ASSERT_TRUE((*store)->complete(claimed->value().task_id, claimed->value().active_run_id,
                                   "global-function-worker", "artifact:parent-independent"));
    const auto globally_restarted = (*store)->control_task(child->front().task_id,
                                                            task_queue::TaskControlAction::restart);
    ASSERT_TRUE(globally_restarted) << (globally_restarted ? "" : globally_restarted.error().message);
    EXPECT_FALSE(globally_restarted->parent_task_id.has_value())
        << "A direct restart must detach the legacy parent instead of reviving coordinator ownership";
}

/// Verifies coordinator status aggregation is set-oriented, newest-row-aware, and capped to bounded SQL batches.
TEST(RuntimeTaskQueue, FunctionPageStatusAggregationUsesOnlyRequestedLatestRows) {
    ScopedTaskQueueDirectory directory{"function-page-status"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 2U));

    std::vector<task_queue::TaskRequest> requests;
    std::vector<std::string> identities;
    requests.reserve(405U);
    identities.reserve(405U);
    for (std::size_t index{}; index < 405U; ++index) {
        auto identity = "function-page-" + std::to_string(index);
        identities.push_back(identity);
        requests.push_back(task_queue::TaskRequest{
            .queue_name = "decompilation",
            .task_kind = "decompile_function",
            .deduplication_key = identity,
            .function_identity = identity,
            .payload_json = "{}",
            .input_fingerprint = "",
            .requested_revision = 4U,
            .priority = 10,
            .parameters_json = R"({"functionIdentity":"")" + identity + R"("})"});
    }
    const auto inserted = (*store)->enqueue_page(requests);
    ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);
    ASSERT_EQ(inserted->size(), identities.size());

    const auto claimed = (*store)->claim_next("decompilation", "function-page-worker", std::chrono::seconds{30});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());
    ASSERT_TRUE((*store)->complete(claimed->value().task_id, claimed->value().active_run_id,
                                   "function-page-worker", "artifact:first-page"));
    auto replacement = requests.front();
    replacement.parameters_json = R"({"functionIdentity":"function-page-0","legacyDuplicate":true})";
    const auto duplicate_row = (*store)->enqueue_page(std::span{&replacement, 1U});
    ASSERT_TRUE(duplicate_row) << (duplicate_row ? "" : duplicate_row.error().message);
    ASSERT_FALSE(duplicate_row->front().coalesced);

    const auto counts = (*store)->function_page_counts("decompilation", identities);
    ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
    EXPECT_EQ(counts->pending, 405U);
    EXPECT_EQ(counts->completed, 0U)
        << "The oldest legacy row for function-page-0 must not inflate page membership or hide its latest status";
    EXPECT_EQ(counts->total(), identities.size());
}

/// Verifies task resource status aggregation preserves newest-row semantics across bounded SQL batches.
TEST(RuntimeTaskQueue, TaskPageStatusAggregationUsesIndexedLatestRowsAcrossBatches) {
    ScopedTaskQueueDirectory directory{"task-page-status"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));

    std::vector<std::string> identities;
    identities.reserve(905U);
    for (std::size_t index{}; index < 905U; ++index)
        identities.push_back("source-file-page-" + std::to_string(index));

    auto first = task_queue::TaskRequest{
        .queue_name = "decompilation",
        .task_kind = "regenerate_source_file",
        .deduplication_key = identities.front(),
        .function_identity = identities.front(),
        .payload_json = "{}",
        .input_fingerprint = "",
        .requested_revision = 4U,
        .priority = 0,
        .parameters_json = R"({"fileId":"source-file-page-0","generation":1})"};
    const auto original = (*store)->enqueue_page(std::span{&first, 1U});
    ASSERT_TRUE(original) << (original ? "" : original.error().message);
    ASSERT_EQ(original->size(), 1U);
    const auto claimed = (*store)->claim_next("decompilation", "source-page-worker", std::chrono::seconds{30});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());
    EXPECT_EQ(claimed->value().task_id, original->front().task_id);
    ASSERT_TRUE((*store)->complete(claimed->value().task_id, claimed->value().active_run_id,
                                   "source-page-worker", "artifact:original"));

    std::vector<task_queue::TaskRequest> requests;
    requests.reserve(identities.size() - 1U);
    for (std::size_t index{1U}; index < identities.size(); ++index) {
        requests.push_back(task_queue::TaskRequest{
            .queue_name = "decompilation",
            .task_kind = "regenerate_source_file",
            .deduplication_key = identities[index],
            .function_identity = identities[index],
            .payload_json = "{}",
            .input_fingerprint = "",
            .requested_revision = 4U,
            .priority = 10,
            .parameters_json = R"({"fileId":")" + identities[index] + R"(","generation":1})"});
    }
    const auto inserted = (*store)->enqueue_page(requests);
    ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);
    ASSERT_EQ(inserted->size(), requests.size());

    first.parameters_json = R"({"fileId":"source-file-page-0","generation":2})";
    const auto replacement = (*store)->enqueue_page(std::span{&first, 1U});
    ASSERT_TRUE(replacement) << (replacement ? "" : replacement.error().message);
    ASSERT_EQ(replacement->size(), 1U);
    EXPECT_FALSE(replacement->front().coalesced);

    const auto counts = (*store)->task_page_counts("decompilation", "regenerate_source_file", identities);
    ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
    EXPECT_EQ(counts->pending, identities.size());
    EXPECT_EQ(counts->completed, 0U)
        << "A completed older task for a resource must not hide its newest pending generation";
    EXPECT_EQ(counts->total(), identities.size());
}

/// Verifies different explicit task parameters create different logical tasks even when execution input is identical.
TEST(RuntimeTaskQueue, DifferentExplicitParametersHaveDifferentStableIdentities) {
    ScopedTaskQueueDirectory directory{"distinct-parameters"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));

    task_queue::TaskRequest first{.queue_name = "decompilation", .task_kind = "decompile_function",
                                  .deduplication_key = "same-fallback", .function_identity = "function-A",
                                  .payload_json = R"({"globalState":"snapshot-1"})",
                                  .input_fingerprint = "same-global-input", .requested_revision = 7U,
                                  .priority = 10, .parameters_json = R"({"functionIdentity":"function-A"})"};
    const auto first_task = (*store)->enqueue_page(std::span{&first, 1U});
    ASSERT_TRUE(first_task) << (first_task ? "" : first_task.error().message);
    ASSERT_EQ(first_task->size(), 1U);

    auto second = first;
    second.function_identity = "function-B";
    second.parameters_json = R"({"functionIdentity":"function-B"})";
    const auto second_task = (*store)->enqueue_page(std::span{&second, 1U});
    ASSERT_TRUE(second_task) << (second_task ? "" : second_task.error().message);
    ASSERT_EQ(second_task->size(), 1U);
    EXPECT_FALSE(second_task->front().coalesced);
    EXPECT_NE(second_task->front().task_id, first_task->front().task_id);

    const auto tasks = (*store)->list("decompilation", 0, 10U);
    ASSERT_TRUE(tasks) << (tasks ? "" : tasks.error().message);
    ASSERT_EQ(tasks->size(), 2U);
    const auto first_record = (*store)->read_task(first_task->front().task_id);
    const auto second_record = (*store)->read_task(second_task->front().task_id);
    ASSERT_TRUE(first_record) << (first_record ? "" : first_record.error().message);
    ASSERT_TRUE(second_record) << (second_record ? "" : second_record.error().message);
    EXPECT_NE(first_record->parameters_hash, second_record->parameters_hash);
    EXPECT_EQ(first_record->input_fingerprint, second_record->input_fingerprint)
        << "Different explicit params may share the same mutable global execution input";
}

/// Verifies a user-selected function moves ahead of lower-priority automatic work already waiting in the lane.
TEST(RuntimeTaskQueue, SelectedFunctionPromotesExistingAutomaticTask) {
    ScopedTaskQueueDirectory directory{"interactive-promotion"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 2U));

    const task_queue::TaskRequest automatic_request{"decompilation", "decompile_function", "function:auto",
                                                    "function:auto", "{}", "input:auto", 1U, 20, std::nullopt};
    const task_queue::TaskRequest other_request{"decompilation", "decompile_function", "function:other",
                                                "function:other", "{}", "input:other", 1U, 10, std::nullopt};
    const std::array initial_requests{automatic_request, other_request};
    const auto initial = (*store)->enqueue_page(initial_requests);
    ASSERT_TRUE(initial) << (initial ? "" : initial.error().message);
    ASSERT_EQ(initial->size(), 2U);

    auto selected_request = automatic_request;
    selected_request.priority = 0;
    const auto promoted = (*store)->enqueue_page(std::span{&selected_request, 1U});
    ASSERT_TRUE(promoted) << (promoted ? "" : promoted.error().message);
    ASSERT_EQ(promoted->size(), 1U);
    EXPECT_TRUE(promoted->front().coalesced);
    EXPECT_EQ(promoted->front().task_id, initial->front().task_id);

    const auto claimed = (*store)->claim_next("decompilation", "interactive-worker", std::chrono::seconds{30});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());
    EXPECT_EQ(claimed->value().function_identity, "function:auto");
    EXPECT_EQ(claimed->value().task_id, initial->front().task_id)
        << "The selected function should be claimed before the other task that still has automatic priority";
}

/// Verifies failed handlers remain inspectable and retry only after the configured due time is promoted.
TEST(RuntimeTaskQueue, RetryTransitionsAreDurableAndBounded) {
    ScopedTaskQueueDirectory directory{"retry"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("index", 1U));
    const task_queue::TaskRequest request{"index", "index_function", "function-C", "function-C", "{}",
                                          "input-c", 3U, 50, std::nullopt};
    const auto enqueued = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    const auto claimed = (*store)->claim_next("index", "worker-index", std::chrono::seconds{30});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());
    ASSERT_TRUE((*store)->fail(claimed->value().task_id, "worker-index", "temporary storage error", true, 3U,
                               std::chrono::hours{1}));
    const auto counts = (*store)->counts("index");
    ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
    EXPECT_EQ(counts->retry_wait, 1U);
    EXPECT_EQ(counts->failed, 0U);
}

/// Verifies claim selection promotes due retries atomically and still chooses higher-priority work first.
TEST(RuntimeTaskQueue, ClaimPromotesDueRetriesBeforeSelectingByPriority) {
    ScopedTaskQueueDirectory directory{"claim-retry-promotion"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("index", 1U));

    const task_queue::TaskRequest retry_request{"index", "index_function", "function-retry", "function-retry", "{}",
                                                "input-retry", 1U, 50, std::nullopt};
    const auto retry_enqueued = (*store)->enqueue_page(std::span{&retry_request, 1U});
    ASSERT_TRUE(retry_enqueued) << (retry_enqueued ? "" : retry_enqueued.error().message);
    const auto first_claim = (*store)->claim_next("index", "retry-worker", std::chrono::seconds{30});
    ASSERT_TRUE(first_claim) << (first_claim ? "" : first_claim.error().message);
    ASSERT_TRUE(first_claim->has_value());
    ASSERT_TRUE((*store)->fail(first_claim->value().task_id, "retry-worker", "transient index failure", true, 3U,
                               std::chrono::milliseconds{0}));

    const task_queue::TaskRequest priority_request{"index", "index_function", "function-priority",
                                                   "function-priority", "{}", "input-priority", 1U, 0,
                                                   std::nullopt};
    const auto priority_enqueued = (*store)->enqueue_page(std::span{&priority_request, 1U});
    ASSERT_TRUE(priority_enqueued) << (priority_enqueued ? "" : priority_enqueued.error().message);
    const auto priority_claim = (*store)->claim_next("index", "priority-worker", std::chrono::seconds{30});
    ASSERT_TRUE(priority_claim) << (priority_claim ? "" : priority_claim.error().message);
    ASSERT_TRUE(priority_claim->has_value());
    EXPECT_EQ(priority_claim->value().task_id, priority_enqueued->front().task_id);

    ASSERT_TRUE((*store)->complete(priority_claim->value().task_id, "priority-worker", "priority-artifact"));
    const auto retry_claim = (*store)->claim_next("index", "retry-worker", std::chrono::seconds{30});
    ASSERT_TRUE(retry_claim) << (retry_claim ? "" : retry_claim.error().message);
    ASSERT_TRUE(retry_claim->has_value());
    EXPECT_EQ(retry_claim->value().task_id, retry_enqueued->front().task_id);
    EXPECT_EQ(retry_claim->value().attempt_count, 2U);
}

/// Verifies a newer input reuses the same logical task and stale workers release it for the newest run.
TEST(RuntimeTaskQueue, StaleWorkerReleasesStableTaskForNewestInput) {
    ScopedTaskQueueDirectory directory{"retry-successor-collision"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("claim", 1U));
    ASSERT_TRUE((*store)->configure_queue("recovery", 1U));

    const task_queue::TaskRequest stale_claim_request{"claim", "decompile_function", "function-claim",
                                                      "function-claim", "{}", "old-claim-input", 1U, 20,
                                                      std::nullopt};
    const auto stale_claim_task = (*store)->enqueue_page(std::span{&stale_claim_request, 1U});
    ASSERT_TRUE(stale_claim_task) << (stale_claim_task ? "" : stale_claim_task.error().message);
    const auto running_claim_task = (*store)->claim_next("claim", "claim-worker", std::chrono::seconds{30});
    ASSERT_TRUE(running_claim_task) << (running_claim_task ? "" : running_claim_task.error().message);
    ASSERT_TRUE(running_claim_task->has_value());
    const task_queue::TaskRequest claim_successor_request{"claim", "decompile_function", "function-claim",
                                                          "function-claim", "{}", "new-claim-input", 2U, 10,
                                                          std::nullopt};
    const auto claim_successor = (*store)->enqueue_page(std::span{&claim_successor_request, 1U});
    ASSERT_TRUE(claim_successor) << (claim_successor ? "" : claim_successor.error().message);
    ASSERT_TRUE((*store)->fail(running_claim_task->value().task_id, "claim-worker", "transient failure", true,
                               3U, std::chrono::milliseconds{0}));

    const task_queue::TaskRequest stale_recovery_request{"recovery", "decompile_function", "function-recovery",
                                                         "function-recovery", "{}", "old-recovery-input", 1U, 20,
                                                         std::nullopt};
    const auto stale_recovery_task = (*store)->enqueue_page(std::span{&stale_recovery_request, 1U});
    ASSERT_TRUE(stale_recovery_task) << (stale_recovery_task ? "" : stale_recovery_task.error().message);
    const auto running_recovery_task = (*store)->claim_next("recovery", "recovery-worker", std::chrono::seconds{30});
    ASSERT_TRUE(running_recovery_task) << (running_recovery_task ? "" : running_recovery_task.error().message);
    ASSERT_TRUE(running_recovery_task->has_value());
    const task_queue::TaskRequest recovery_successor_request{
        "recovery", "decompile_function", "function-recovery", "function-recovery", "{}", "new-recovery-input",
        2U, 10, std::nullopt};
    const auto recovery_successor = (*store)->enqueue_page(std::span{&recovery_successor_request, 1U});
    ASSERT_TRUE(recovery_successor) << (recovery_successor ? "" : recovery_successor.error().message);
    ASSERT_TRUE((*store)->fail(running_recovery_task->value().task_id, "recovery-worker", "transient failure", true,
                               3U, std::chrono::milliseconds{0}));

    // Both claim-time promotion and startup recovery must settle collisions before the pending-only unique index fires.
    const auto claim = (*store)->claim_next("claim", "claim-worker", std::chrono::seconds{30});
    ASSERT_TRUE(claim) << (claim ? "" : claim.error().message);
    ASSERT_TRUE(claim->has_value());
    EXPECT_EQ(claim->value().task_id, stale_claim_task->front().task_id);
    EXPECT_EQ(claim->value().input_fingerprint, "new-claim-input");
    const auto stale_claim = (*store)->read_task(stale_claim_task->front().task_id);
    ASSERT_TRUE(stale_claim) << (stale_claim ? "" : stale_claim.error().message);
    EXPECT_EQ(stale_claim->status, "running");
    EXPECT_EQ(stale_claim->input_fingerprint, "new-claim-input");

    const auto recovered = (*store)->promote_due_retries();
    ASSERT_TRUE(recovered) << (recovered ? "" : recovered.error().message);
    EXPECT_EQ(*recovered, 0U);
    const auto stale_recovery = (*store)->read_task(stale_recovery_task->front().task_id);
    ASSERT_TRUE(stale_recovery) << (stale_recovery ? "" : stale_recovery.error().message);
    EXPECT_EQ(stale_recovery->status, "pending");
    EXPECT_EQ(stale_recovery->input_fingerprint, "new-recovery-input");
    const auto recovery_claim = (*store)->claim_next("recovery", "recovery-worker", std::chrono::seconds{30});
    ASSERT_TRUE(recovery_claim) << (recovery_claim ? "" : recovery_claim.error().message);
    ASSERT_TRUE(recovery_claim->has_value());
    EXPECT_EQ(recovery_claim->value().task_id, stale_recovery_task->front().task_id);
    EXPECT_EQ(recovery_claim->value().input_fingerprint, "new-recovery-input");
}

/// Verifies explicit restart reuses the stable task row and creates a distinct execution-history entry.
TEST(RuntimeTaskQueue, RestartCompletedTaskCreatesRunWithoutCreatingTaskRow) {
    ScopedTaskQueueDirectory directory{"restart-stable-task"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));

    const task_queue::TaskRequest request{.queue_name = "decompilation", .task_kind = "decompile_function",
                                          .deduplication_key = "function-restart", .function_identity = "function-restart",
                                          .payload_json = R"({"functionIdentity":"function-restart"})",
                                          .input_fingerprint = "project-input-v1", .requested_revision = 1U,
                                          .priority = 10,
                                          .parameters_json = R"({"functionIdentity":"function-restart"})"};
    const auto created = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(created) << (created ? "" : created.error().message);
    ASSERT_EQ(created->size(), 1U);
    const auto first_claim = (*store)->claim_next("decompilation", "restart-worker", std::chrono::seconds{30});
    ASSERT_TRUE(first_claim) << (first_claim ? "" : first_claim.error().message);
    ASSERT_TRUE(first_claim->has_value());
    const auto completed = (*store)->complete(first_claim->value().task_id, first_claim->value().active_run_id,
                                              "restart-worker", "source:first");
    ASSERT_TRUE(completed) << (completed ? "" : completed.error().message);

    const auto restarted = (*store)->control_task(created->front().task_id, task_queue::TaskControlAction::restart);
    ASSERT_TRUE(restarted) << (restarted ? "" : restarted.error().message);
    EXPECT_EQ(restarted->task_id, created->front().task_id);
    EXPECT_EQ(restarted->status, "pending");
    EXPECT_NE(restarted->current_run_id, first_claim->value().current_run_id);

    const auto history = (*store)->runs(created->front().task_id);
    ASSERT_TRUE(history) << (history ? "" : history.error().message);
    ASSERT_EQ(history->size(), 2U);
    EXPECT_EQ(history->front().run_id, restarted->current_run_id);
    EXPECT_EQ(history->front().status, "pending");
    EXPECT_EQ(history->back().status, "completed");

    const auto tasks = (*store)->list("decompilation", 0, 10U);
    ASSERT_TRUE(tasks) << (tasks ? "" : tasks.error().message);
    EXPECT_EQ(tasks->size(), 1U);
}

/// A missing published artifact may retry a completed function task with the same input without changing its payload.
TEST(RuntimeTaskQueue, MissingArtifactCanRetryCompletedFunctionTask) {
    ScopedTaskQueueDirectory directory{"missing-function-artifact-retry"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));

    task_queue::TaskRequest request{.queue_name = "decompilation",
                                    .task_kind = "decompile_function",
                                    .deduplication_key = "function-missing-artifact",
                                    .function_identity = "function-missing-artifact",
                                    .payload_json = R"({"functionIdentity":"function-missing-artifact"})",
                                    .input_fingerprint = "project-input-v1",
                                    .requested_revision = 1U,
                                    .priority = 10,
                                    .parameters_json = R"({"functionIdentity":"function-missing-artifact"})"};
    const auto created = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(created) << (created ? "" : created.error().message);
    ASSERT_EQ(created->size(), 1U);
    const auto first_claim = (*store)->claim_next("decompilation", "missing-artifact-worker",
                                                  std::chrono::seconds{30});
    ASSERT_TRUE(first_claim) << (first_claim ? "" : first_claim.error().message);
    ASSERT_TRUE(first_claim->has_value());
    ASSERT_TRUE((*store)->complete(first_claim->value().task_id, first_claim->value().active_run_id,
                                   "missing-artifact-worker", "artifact:missing"));

    request.restart_if_terminal = true;
    request.retry_failed_terminal_only = false;
    const auto retried = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(retried) << (retried ? "" : retried.error().message);
    ASSERT_EQ(retried->size(), 1U);
    EXPECT_EQ(retried->front().task_id, created->front().task_id);
    EXPECT_TRUE(retried->front().new_run);
    const auto retried_task = (*store)->read_task(retried->front().task_id);
    ASSERT_TRUE(retried_task) << (retried_task ? "" : retried_task.error().message);
    EXPECT_EQ(retried_task->status, "pending");
    EXPECT_EQ(retried_task->input_fingerprint, "project-input-v1");

    const auto history = (*store)->runs(created->front().task_id);
    ASSERT_TRUE(history) << (history ? "" : history.error().message);
    ASSERT_EQ(history->size(), 2U);
    EXPECT_EQ(history->front().status, "pending");
    EXPECT_EQ(history->back().status, "completed");
}

/// A changed input replaces an unclaimed run and closes its history instead of leaving an orphan pending run.
TEST(RuntimeTaskQueue, ChangedPendingInputSupersedesUnclaimedRun) {
    ScopedTaskQueueDirectory directory{"changed-pending-input"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));

    task_queue::TaskRequest request{.queue_name = "decompilation",
                                    .task_kind = "regenerate_source_file",
                                    .deduplication_key = "source-pending-input",
                                    .function_identity = "source-pending-input",
                                    .payload_json = "{}",
                                    .input_fingerprint = "input-v1",
                                    .requested_revision = 1U,
                                    .priority = 20,
                                    .parameters_json = R"({"fileId":"source-pending-input"})"};
    const auto first = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    ASSERT_EQ(first->size(), 1U);

    request.input_fingerprint = "input-v2";
    const auto changed = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(changed) << (changed ? "" : changed.error().message);
    ASSERT_EQ(changed->size(), 1U);
    EXPECT_EQ(changed->front().task_id, first->front().task_id);
    EXPECT_TRUE(changed->front().new_run);

    const auto history = (*store)->runs(first->front().task_id);
    ASSERT_TRUE(history) << (history ? "" : history.error().message);
    ASSERT_EQ(history->size(), 2U);
    EXPECT_EQ(history->front().status, "pending");
    EXPECT_EQ(history->back().status, "superseded");
}

/// A restarted persistent coordinator adopts its requested priority instead of retaining a stale escalation.
TEST(RuntimeTaskQueue, RestartedCoordinatorAdoptsRequestedPriorityAheadOfItsChildren) {
    ScopedTaskQueueDirectory directory{"restart-coordinator-priority"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));

    task_queue::TaskRequest coordinator_request{
        .queue_name = "decompilation",
        .task_kind = "source_refresh",
        .deduplication_key = "coordinator-priority",
        .payload_json = R"({"scope":"impact"})",
        .input_fingerprint = "same-input",
        .requested_revision = 1U,
        .priority = 10,
        .persistent = true,
        .restart_if_terminal = true};
    const auto coordinator = (*store)->enqueue_page(std::span{&coordinator_request, 1U});
    ASSERT_TRUE(coordinator) << (coordinator ? "" : coordinator.error().message);
    ASSERT_EQ(coordinator->size(), 1U);
    const auto coordinator_claim = (*store)->claim_next("decompilation", "priority-worker", std::chrono::seconds{30});
    ASSERT_TRUE(coordinator_claim) << (coordinator_claim ? "" : coordinator_claim.error().message);
    ASSERT_TRUE(coordinator_claim->has_value());
    ASSERT_TRUE((*store)->complete(coordinator_claim->value().task_id, coordinator_claim->value().active_run_id,
                                   "priority-worker", "coordinator:first"));

    const task_queue::TaskRequest child_request{
        .queue_name = "decompilation",
        .task_kind = "regenerate_source_file",
        .deduplication_key = "source-child-priority",
        .function_identity = "source-child-priority",
        .payload_json = "{}",
        .input_fingerprint = "same-input",
        .requested_revision = 1U,
        .priority = 20};
    const auto child = (*store)->enqueue_page(std::span{&child_request, 1U});
    ASSERT_TRUE(child) << (child ? "" : child.error().message);
    ASSERT_EQ(child->size(), 1U);

    coordinator_request.priority = 20;
    const auto restarted = (*store)->enqueue_page(std::span{&coordinator_request, 1U});
    ASSERT_TRUE(restarted) << (restarted ? "" : restarted.error().message);
    ASSERT_EQ(restarted->size(), 1U);
    EXPECT_EQ(restarted->front().task_id, coordinator->front().task_id);
    EXPECT_TRUE(restarted->front().new_run);

    const auto next = (*store)->claim_next("decompilation", "priority-worker", std::chrono::seconds{30});
    ASSERT_TRUE(next) << (next ? "" : next.error().message);
    ASSERT_TRUE(next->has_value());
    EXPECT_EQ(next->value().task_id, child->front().task_id)
        << "A restarted coordinator must not retain an obsolete higher priority and starve its source children";
}

/// Verifies a persistent dependency fan-out coordinator durably advances pages without creating successor runs.
TEST(RuntimeTaskQueue, PersistentSourceRefreshPagesReuseOneCoordinatorRun) {
    ScopedTaskQueueDirectory directory{"persistent-fanout-cursor"};
    const auto database_path = directory.path() / "runtime.sqlite";
    auto store = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));

    task_queue::TaskRequest request{
        .queue_name = "decompilation",
        .task_kind = "source_refresh",
        .deduplication_key = "dependency-fanout-stable-key",
        .payload_json = R"({"scope":"impact","cursor":"","pageFunctions":[]})",
        .input_fingerprint = "dependency-generation-v1",
        .requested_revision = 17U,
        .priority = 20,
        .persistent = true};
    const auto inserted = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);
    ASSERT_EQ(inserted->size(), 1U);
    const auto first_claim = (*store)->claim_next("decompilation", "fanout-worker", std::chrono::seconds{30});
    ASSERT_TRUE(first_claim) << (first_claim ? "" : first_claim.error().message);
    ASSERT_TRUE(first_claim->has_value());
    const auto coordinator_run_id = first_claim->value().active_run_id;

    ASSERT_TRUE((*store)->yield_task(inserted->front().task_id, coordinator_run_id, "fanout-worker",
                                     R"({"cursor":"function-100","pageFunctions":["function-100"]})",
                                     1U, 0U));
    const auto yielded = (*store)->read_task(inserted->front().task_id);
    ASSERT_TRUE(yielded) << (yielded ? "" : yielded.error().message);
    EXPECT_EQ(yielded->current_run_id, coordinator_run_id);
    EXPECT_EQ(yielded->progress_completed, 1U);
    EXPECT_EQ(yielded->progress_total, 0U)
        << "The coordinator must preserve unknown-total progress while reverse-index discovery continues";
    EXPECT_NE(yielded->payload_json.find("function-100"), std::string::npos)
        << "The page cursor and membership must survive a worker or process restart";

    // Reopen the sidecar between pages to prove the saved cursor, rather than worker memory, is authoritative.
    (*store).reset();
    auto reopened = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(reopened) << (reopened ? "" : reopened.error().message);
    const auto recovered_claim = (*reopened)->claim_next("decompilation", "recovered-fanout-worker",
                                                          std::chrono::seconds{30});
    ASSERT_TRUE(recovered_claim) << (recovered_claim ? "" : recovered_claim.error().message);
    ASSERT_TRUE(recovered_claim->has_value());
    ASSERT_EQ(recovered_claim->value().active_run_id, coordinator_run_id);
    EXPECT_EQ(recovered_claim->value().payload_json, yielded->payload_json);

    request.payload_json = R"({"cursor":"function-200","pageFunctions":["function-200"]})";
    const auto duplicate = (*reopened)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(duplicate) << (duplicate ? "" : duplicate.error().message);
    ASSERT_EQ(duplicate->size(), 1U);
    EXPECT_TRUE(duplicate->front().coalesced);
    EXPECT_FALSE(duplicate->front().new_run)
        << "A repeated semantic refresh must join the durable coordinator instead of starting a page run";
    const auto still_current = (*reopened)->read_task(inserted->front().task_id);
    ASSERT_TRUE(still_current) << (still_current ? "" : still_current.error().message);
    EXPECT_EQ(still_current->current_run_id, coordinator_run_id);
    EXPECT_EQ(still_current->payload_json, yielded->payload_json)
        << "A duplicate initial request must not overwrite the coordinator's persisted cursor";

    ASSERT_TRUE((*reopened)->yield_task(inserted->front().task_id, coordinator_run_id, "recovered-fanout-worker",
                                        R"({"cursor":"function-200","pageFunctions":["function-200"]})",
                                        2U, 0U));
    const auto second_claim = (*reopened)->claim_next("decompilation", "fanout-worker", std::chrono::seconds{30});
    ASSERT_TRUE(second_claim) << (second_claim ? "" : second_claim.error().message);
    ASSERT_TRUE(second_claim->has_value());
    EXPECT_EQ(second_claim->value().current_run_id, coordinator_run_id);
    ASSERT_TRUE((*reopened)->complete(inserted->front().task_id, coordinator_run_id, "fanout-worker",
                                     "source_refresh_complete"));
    const auto history = (*reopened)->runs(inserted->front().task_id);
    ASSERT_TRUE(history) << (history ? "" : history.error().message);
    ASSERT_EQ(history->size(), 1U);
    EXPECT_EQ(history->front().run_id, coordinator_run_id);
    EXPECT_EQ(history->front().status, "completed");
}

/// Verifies a yielded source-refresh coordinator is identifiable while other queued work still blocks coverage scans.
TEST(RuntimeTaskQueue, SourceRefreshRetryWaitIsSeparatedFromOtherActiveWork) {
    ScopedTaskQueueDirectory directory{"source-refresh-retry-count"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));

    const task_queue::TaskRequest source_refresh{
        .queue_name = "decompilation",
        .task_kind = "source_refresh",
        .deduplication_key = "source-refresh-index-wait",
        .payload_json = "{}",
        .input_fingerprint = "source-refresh-index-wait-input",
        .requested_revision = 1U,
        .priority = 0,
        .persistent = true};
    const task_queue::TaskRequest function_work{
        .queue_name = "decompilation",
        .task_kind = "decompile_function",
        .deduplication_key = "function-still-active",
        .function_identity = "function-still-active",
        .payload_json = "{}",
        .input_fingerprint = "function-still-active-input",
        .requested_revision = 1U,
        .priority = 10};
    const std::array requests{source_refresh, function_work};
    const auto enqueued = (*store)->enqueue_page(requests);
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    ASSERT_EQ(enqueued->size(), 2U);

    const auto coordinator_claim = (*store)->claim_next("decompilation", "source-refresh-worker",
                                                        std::chrono::seconds{30});
    ASSERT_TRUE(coordinator_claim) << (coordinator_claim ? "" : coordinator_claim.error().message);
    ASSERT_TRUE(coordinator_claim->has_value());
    ASSERT_EQ(coordinator_claim->value().task_id, enqueued->front().task_id);
    ASSERT_TRUE((*store)->yield_task(enqueued->front().task_id, coordinator_claim->value().active_run_id,
                                     "source-refresh-worker", "{}", 0U, 0U, std::chrono::hours{1}));

    const auto function_claim = (*store)->claim_next("decompilation", "function-worker",
                                                     std::chrono::seconds{30});
    ASSERT_TRUE(function_claim) << (function_claim ? "" : function_claim.error().message);
    ASSERT_TRUE(function_claim->has_value());
    ASSERT_EQ(function_claim->value().task_id, enqueued->back().task_id);
    ASSERT_TRUE((*store)->fail(function_claim->value().task_id, "function-worker", "temporary decompilation issue",
                               true, 5U, std::chrono::hours{1}));

    const auto counts = (*store)->counts("decompilation");
    ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
    EXPECT_EQ(counts->retry_wait, 2U);
    EXPECT_EQ(counts->source_refresh_retry_wait, 1U);
    EXPECT_EQ(counts->active_excluding_source_refresh_retries(), 1U)
        << "A real function retry must continue to block dependency coverage reconciliation";
}

/// A coordinator yielding after admitting child work must give an older same-priority child the next queue turn.
TEST(RuntimeTaskQueue, YieldedCoordinatorDoesNotStarveSamePriorityRegenerationWork) {
    ScopedTaskQueueDirectory directory{"yielded-coordinator-fairness"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 2U));

    const task_queue::TaskRequest coordinator{
        .queue_name = "decompilation",
        .task_kind = "source_refresh",
        .deduplication_key = "fairness-coordinator",
        .payload_json = "{}",
        .requested_revision = 1U,
        .priority = 20,
        .persistent = true,
    };
    const auto parent = (*store)->enqueue_page(std::span{&coordinator, 1U});
    ASSERT_TRUE(parent) << (parent ? "" : parent.error().message);
    const auto claimed_parent = (*store)->claim_next("decompilation", "fairness-worker",
                                                      std::chrono::seconds{30});
    ASSERT_TRUE(claimed_parent) << (claimed_parent ? "" : claimed_parent.error().message);
    ASSERT_TRUE(claimed_parent->has_value());
    EXPECT_EQ(claimed_parent->value().task_id, parent->front().task_id);

    const task_queue::TaskRequest child{
        .queue_name = "decompilation",
        .task_kind = "regenerate_source_file",
        .deduplication_key = "fairness-child-file",
        .function_identity = "fairness-child-file",
        .payload_json = "{}",
        .input_fingerprint = "child-v1",
        .requested_revision = 1U,
        .priority = 20,
    };
    const auto admitted_child = (*store)->enqueue_page(std::span{&child, 1U});
    ASSERT_TRUE(admitted_child) << (admitted_child ? "" : admitted_child.error().message);
    ASSERT_TRUE((*store)->yield_task(parent->front().task_id, claimed_parent->value().active_run_id,
                                     "fairness-worker", R"({"childrenAdmitted":true})", 0U, 0U));

    const auto next = (*store)->claim_next("decompilation", "fairness-worker",
                                           std::chrono::seconds{30});
    ASSERT_TRUE(next) << (next ? "" : next.error().message);
    ASSERT_TRUE(next->has_value());
    EXPECT_EQ(next->value().task_id, admitted_child->front().task_id)
        << "A zero-delay coordinator yield must not reclaim its slot ahead of newly admitted peer work";
}

/// The dispatcher uses batched claims, so yielded coordinators must also rotate behind newer same-priority task kinds.
TEST(RuntimeTaskQueue, BatchedClaimLetsAdmittedWorkRunBeforeYieldedCoordinator) {
    ScopedTaskQueueDirectory directory{"yielded-coordinator-batch-fairness"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 2U));
    ASSERT_TRUE((*store)->register_session("fairness-batch-session"));

    const task_queue::TaskRequest coordinator{
        .queue_name = "decompilation",
        .task_kind = "source_refresh",
        .deduplication_key = "fairness-batch-coordinator",
        .payload_json = "{}",
        .requested_revision = 1U,
        .priority = 20,
        .persistent = true,
    };
    const auto parent = (*store)->enqueue_page(std::span{&coordinator, 1U});
    ASSERT_TRUE(parent) << (parent ? "" : parent.error().message);
    const auto claimed_parent = (*store)->claim_next("decompilation", "fairness-batch-worker",
                                                      std::chrono::seconds{30});
    ASSERT_TRUE(claimed_parent) << (claimed_parent ? "" : claimed_parent.error().message);
    ASSERT_TRUE(claimed_parent->has_value());

    const task_queue::TaskRequest child{
        .queue_name = "decompilation",
        .task_kind = "regenerate_source_file",
        .deduplication_key = "fairness-batch-child-file",
        .function_identity = "fairness-batch-child-file",
        .payload_json = "{}",
        .input_fingerprint = "child-v1",
        .requested_revision = 1U,
        .priority = 20,
    };
    const auto admitted_child = (*store)->enqueue_page(std::span{&child, 1U});
    ASSERT_TRUE(admitted_child) << (admitted_child ? "" : admitted_child.error().message);
    ASSERT_TRUE((*store)->yield_task(parent->front().task_id, claimed_parent->value().active_run_id,
                                     "fairness-batch-worker", R"({"childrenAdmitted":true})", 0U, 0U));

    const auto next = (*store)->claim_next_batch("decompilation", "fairness-batch-session",
                                                 "fairness-batch-worker", 0U, std::chrono::seconds{30});
    ASSERT_TRUE(next) << (next ? "" : next.error().message);
    ASSERT_TRUE(next->has_value());
    ASSERT_EQ(next->value().tasks.size(), 1U);
    EXPECT_EQ(next->value().tasks.front().task_id, admitted_child->front().task_id)
        << "The production batch claim must not repeatedly select a zero-delay yielded coordinator";
    ASSERT_TRUE((*store)->release_claim_batch(next->value().batch_id, "fairness-batch-worker"));
}

/// Distinct impact generations must not overwrite the durable seeds of another coordinator request in the same scope.
TEST(RuntimeTaskQueue, ImpactRefreshIdentityIncludesMutationGeneration) {
    ScopedTaskQueueDirectory directory{"impact-refresh-generation-identity"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 2U));

    const auto make_request = [](std::string generation_id, std::string seed, std::uint64_t revision) {
        const auto parameters_json = "{\"generation\":\"" + generation_id + "\",\"scope\":\"impact\"}";
        return task_queue::TaskRequest{
            .queue_name = "decompilation",
            .task_kind = "source_refresh",
            .deduplication_key = "source-refresh-impact-" + generation_id,
            .payload_json = "seed=" + seed,
            .input_fingerprint = generation_id,
            .requested_revision = revision,
            .priority = 20,
            .parameters_json = parameters_json,
            .persistent = true,
            .task_name = "Refresh changed source dependencies"};
    };
    const auto first_request = make_request("generation-a", "type-a", 10U);
    const auto second_request = make_request("generation-b", "include-b", 11U);
    const auto first = (*store)->enqueue_page(std::span{&first_request, 1U});
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    const auto second = (*store)->enqueue_page(std::span{&second_request, 1U});
    ASSERT_TRUE(second) << (second ? "" : second.error().message);
    ASSERT_NE(first->front().task_id, second->front().task_id)
        << "Separate impact seed batches need distinct global coordinator identities";

    const auto retained_first = (*store)->read_task(first->front().task_id);
    const auto retained_second = (*store)->read_task(second->front().task_id);
    ASSERT_TRUE(retained_first) << (retained_first ? "" : retained_first.error().message);
    ASSERT_TRUE(retained_second) << (retained_second ? "" : retained_second.error().message);
    EXPECT_EQ(retained_first->payload_json, "seed=type-a");
    EXPECT_EQ(retained_second->payload_json, "seed=include-b");
    EXPECT_EQ(retained_first->input_fingerprint, "generation-a");
    EXPECT_EQ(retained_second->input_fingerprint, "generation-b");
}

/// Verifies a targeted requeue detaches a generic child from a terminal coordinator while global function work stays parentless.
TEST(RuntimeTaskQueue, TargetedRequeueDetachesGenericChildFromTerminalParent) {
    ScopedTaskQueueDirectory directory{"terminal-parent-requeue"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 2U));

    const task_queue::TaskRequest parent_request{
        .queue_name = "decompilation",
        .task_kind = "source_refresh",
        .deduplication_key = "all-internal-functions",
        .payload_json = "{}",
        .requested_revision = 1U,
        .priority = 10,
        .parameters_json = R"({"scope":"all"})",
        .persistent = true,
    };
    const auto parent = (*store)->enqueue_page(std::span{&parent_request, 1U});
    ASSERT_TRUE(parent) << (parent ? "" : parent.error().message);
    const auto claimed_parent = (*store)->claim_next("decompilation", "parent-worker", std::chrono::seconds{30});
    ASSERT_TRUE(claimed_parent) << (claimed_parent ? "" : claimed_parent.error().message);
    ASSERT_TRUE(claimed_parent->has_value());
    ASSERT_TRUE((*store)->fail(parent->front().task_id, claimed_parent->value().active_run_id, "parent-worker",
                               "bounded parent failure", false, 1U, std::chrono::milliseconds::zero()));

    task_queue::TaskRequest standalone_refresh{
        .queue_name = "decompilation",
        .task_kind = "regenerate_function_source",
        .deduplication_key = "function-targeted-a",
        .function_identity = "function-targeted-a",
        .payload_json = R"({"functionId":"function-targeted-a","republishGeneratedSource":true})",
        .input_fingerprint = "same-input",
        .requested_revision = 1U,
        .priority = 0,
        .parameters_json = R"({"functionId":"function-targeted-a"})",
        .parent_task_id = parent->front().task_id,
        .restart_if_terminal = true,
    };
    const auto child = (*store)->enqueue_page(std::span{&standalone_refresh, 1U});
    ASSERT_TRUE(child) << (child ? "" : child.error().message);
    ASSERT_EQ(child->size(), 1U);
    const auto queued_child = (*store)->read_task(child->front().task_id);
    ASSERT_TRUE(queued_child) << (queued_child ? "" : queued_child.error().message);
    ASSERT_TRUE(queued_child->parent_task_id.has_value());
    EXPECT_EQ(*queued_child->parent_task_id, parent->front().task_id);

    standalone_refresh.parent_task_id.reset();
    const auto requeued = (*store)->enqueue_page(std::span{&standalone_refresh, 1U});
    ASSERT_TRUE(requeued) << (requeued ? "" : requeued.error().message);
    ASSERT_EQ(requeued->size(), 1U);
    EXPECT_EQ(requeued->front().task_id, child->front().task_id);
    const auto detached_child = (*store)->read_task(child->front().task_id);
    ASSERT_TRUE(detached_child) << (detached_child ? "" : detached_child.error().message);
    EXPECT_FALSE(detached_child->parent_task_id.has_value());
    const auto claimable_child = (*store)->claim_next("decompilation", "targeted-worker", std::chrono::seconds{30});
    ASSERT_TRUE(claimable_child) << (claimable_child ? "" : claimable_child.error().message);
    ASSERT_TRUE(claimable_child->has_value());
    EXPECT_EQ(claimable_child->value().task_id, child->front().task_id);
    ASSERT_TRUE((*store)->complete(child->front().task_id, claimable_child->value().active_run_id,
                                   "targeted-worker", "source:targeted-a"));

    const task_queue::TaskRequest child_to_restart{
        .queue_name = "decompilation",
        .task_kind = "generated_source_refresh",
        .deduplication_key = "function-targeted-b",
        .function_identity = "function-targeted-b",
        .payload_json = R"({"functionId":"function-targeted-b"})",
        .input_fingerprint = "same-input",
        .requested_revision = 1U,
        .priority = 10,
        .parameters_json = R"({"functionId":"function-targeted-b"})",
        .parent_task_id = parent->front().task_id,
    };
    const auto second_child = (*store)->enqueue_page(std::span{&child_to_restart, 1U});
    ASSERT_TRUE(second_child) << (second_child ? "" : second_child.error().message);
    ASSERT_EQ(second_child->size(), 1U);
    const auto restarted = (*store)->control_task(second_child->front().task_id,
                                                   task_queue::TaskControlAction::restart);
    ASSERT_TRUE(restarted) << (restarted ? "" : restarted.error().message);
    EXPECT_FALSE(restarted->parent_task_id.has_value());
    const auto restarted_claim = (*store)->claim_next("decompilation", "targeted-worker", std::chrono::seconds{30});
    ASSERT_TRUE(restarted_claim) << (restarted_claim ? "" : restarted_claim.error().message);
    ASSERT_TRUE(restarted_claim->has_value());
    EXPECT_EQ(restarted_claim->value().task_id, second_child->front().task_id);
}

/// Verifies v1 sidecars migrate in place and the queue revision advances for each durable task lifecycle change.
TEST(RuntimeTaskQueue, QueueRevisionMigratesAndTracksTaskTransitions) {
    ScopedTaskQueueDirectory directory{"revision-migration"};
    const auto database_path = directory.path() / "runtime.sqlite";
    auto legacy_connection = recode::runtime::storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(legacy_connection) << (legacy_connection ? "" : legacy_connection.error().message);
    ASSERT_TRUE((*legacy_connection)->execute(
        "CREATE TABLE runtime_schema_versions(component TEXT PRIMARY KEY, version INTEGER NOT NULL);"
        "INSERT INTO runtime_schema_versions(component,version) VALUES('task_queue',1);"
        "CREATE TABLE runtime_queues(queue_name TEXT PRIMARY KEY, concurrency_limit INTEGER NOT NULL, "
        "enabled INTEGER NOT NULL);"));
    (*legacy_connection).reset();

    auto store = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));
    const auto initial = (*store)->counts("decompilation");
    ASSERT_TRUE(initial) << (initial ? "" : initial.error().message);
    EXPECT_EQ(initial->revision, 0U);

    const task_queue::TaskRequest request{"decompilation", "decompile_function", "function-revision",
                                          "function-revision", "{}", "fingerprint-1", 9U, 10, std::nullopt};
    const auto enqueued = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    const auto after_enqueue = (*store)->counts("decompilation");
    ASSERT_TRUE(after_enqueue) << (after_enqueue ? "" : after_enqueue.error().message);
    EXPECT_GT(after_enqueue->revision, initial->revision);

    const auto running = (*store)->claim_next("decompilation", "revision-worker", std::chrono::seconds{30});
    ASSERT_TRUE(running) << (running ? "" : running.error().message);
    ASSERT_TRUE(running->has_value());
    const auto after_claim = (*store)->counts("decompilation");
    ASSERT_TRUE(after_claim) << (after_claim ? "" : after_claim.error().message);
    EXPECT_GT(after_claim->revision, after_enqueue->revision);
    ASSERT_TRUE((*store)->complete(running->value().task_id, "revision-worker", "artifact:revision"));
    const auto after_completion = (*store)->counts("decompilation");
    ASSERT_TRUE(after_completion) << (after_completion ? "" : after_completion.error().message);
    EXPECT_GT(after_completion->revision, after_claim->revision);
}

/// Verifies a v4 project sidecar can add task hierarchy columns before creating their dependent indexes.
TEST(RuntimeTaskQueue, LegacyV4SidecarMigratesTaskHierarchyColumnsInPlace) {
    ScopedTaskQueueDirectory directory{"legacy-v4-task-hierarchy-migration"};
    const auto database_path = directory.path() / "runtime.sqlite";
    auto legacy_connection = recode::runtime::storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(legacy_connection) << (legacy_connection ? "" : legacy_connection.error().message);
    ASSERT_TRUE((*legacy_connection)->execute(
        "CREATE TABLE runtime_schema_versions(component TEXT PRIMARY KEY,version INTEGER NOT NULL);"
        "INSERT INTO runtime_schema_versions(component,version) VALUES('task_queue',4);"
        "CREATE TABLE runtime_queues(queue_name TEXT PRIMARY KEY,concurrency_limit INTEGER NOT NULL,enabled INTEGER NOT NULL);"
        "INSERT INTO runtime_queues(queue_name,concurrency_limit,enabled) VALUES('decompilation',8,1);"
        "CREATE TABLE queue_batches(batch_id INTEGER PRIMARY KEY AUTOINCREMENT,session_id TEXT NOT NULL,"
        "target_revision INTEGER NOT NULL,state TEXT NOT NULL,created_at_ms INTEGER NOT NULL,released_at_ms INTEGER);"
        "CREATE TABLE runtime_tasks(task_id INTEGER PRIMARY KEY AUTOINCREMENT,queue_name TEXT NOT NULL,"
        "task_kind TEXT NOT NULL,deduplication_key TEXT NOT NULL,function_identity TEXT NOT NULL DEFAULT '',"
        "payload_json TEXT NOT NULL,input_fingerprint TEXT NOT NULL DEFAULT '',requested_revision INTEGER NOT NULL,"
        "status TEXT NOT NULL,priority INTEGER NOT NULL DEFAULT 100,gate_batch_id INTEGER,attempt_count INTEGER NOT NULL DEFAULT 0,"
        "lease_owner TEXT,lease_expires_at_ms INTEGER,retry_at_ms INTEGER,created_at_ms INTEGER NOT NULL,"
        "updated_at_ms INTEGER NOT NULL,started_at_ms INTEGER,completed_at_ms INTEGER,result_key TEXT NOT NULL DEFAULT '',"
        "last_error TEXT NOT NULL DEFAULT '',operation_id TEXT NOT NULL DEFAULT '',traceparent TEXT NOT NULL DEFAULT '');"
        "INSERT INTO runtime_tasks(task_id,queue_name,task_kind,deduplication_key,function_identity,payload_json,"
        "input_fingerprint,requested_revision,status,created_at_ms,updated_at_ms) VALUES"
        "(41,'decompilation','decompile_function','legacy-function','legacy-function','{}','fingerprint',1,'completed',1,2);"));
    (*legacy_connection).reset();

    auto store = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    const auto tasks = (*store)->list("decompilation", 0, 10U);
    ASSERT_TRUE(tasks) << (tasks ? "" : tasks.error().message);
    ASSERT_EQ(tasks->size(), 1U);
    EXPECT_EQ(tasks->front().task_id, 41);
    EXPECT_EQ(tasks->front().function_identity, "legacy-function");

    auto migrated_connection = recode::runtime::storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(migrated_connection) << (migrated_connection ? "" : migrated_connection.error().message);
    const auto task_columns = (*migrated_connection)->query_text_rows("PRAGMA table_info(runtime_tasks);");
    ASSERT_TRUE(task_columns) << (task_columns ? "" : task_columns.error().message);
    EXPECT_TRUE(std::ranges::any_of(*task_columns, [](const auto& column) {
        return column.size() > 1U && column[1] == "parent_task_id";
    }));
    const auto schema_version = (*migrated_connection)->query_text_rows(
        "SELECT version FROM runtime_schema_versions WHERE component='task_queue';");
    ASSERT_TRUE(schema_version) << (schema_version ? "" : schema_version.error().message);
    ASSERT_EQ(schema_version->size(), 1U);
    EXPECT_EQ(schema_version->front().front(), "10");
}

/// Verifies an existing run-history table from before retry deadlines is upgraded in place.
TEST(RuntimeTaskQueue, MigratesLegacyRunRetryDeadlineColumn) {
    ScopedTaskQueueDirectory directory{"run-retry-column-migration"};
    const auto database_path = directory.path() / "runtime.sqlite";
    auto legacy_connection = recode::runtime::storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(legacy_connection) << (legacy_connection ? "" : legacy_connection.error().message);
    ASSERT_TRUE((*legacy_connection)->execute(
        "CREATE TABLE runtime_schema_versions(component TEXT PRIMARY KEY,version INTEGER NOT NULL);"
        "INSERT INTO runtime_schema_versions(component,version) VALUES('task_queue',6);"
        "CREATE TABLE runtime_task_runs("
        "run_id INTEGER PRIMARY KEY AUTOINCREMENT,task_id INTEGER NOT NULL,function_identity TEXT NOT NULL DEFAULT '',"
        "parameters_hash TEXT NOT NULL DEFAULT '',input_fingerprint TEXT NOT NULL DEFAULT '',"
        "requested_revision INTEGER NOT NULL,status TEXT NOT NULL,attempt_count INTEGER NOT NULL DEFAULT 0,"
        "created_at_ms INTEGER NOT NULL,updated_at_ms INTEGER NOT NULL,started_at_ms INTEGER,completed_at_ms INTEGER,"
        "result_key TEXT NOT NULL DEFAULT '',last_error TEXT NOT NULL DEFAULT '',"
        "operation_id TEXT NOT NULL DEFAULT '',traceparent TEXT NOT NULL DEFAULT '');"));
    (*legacy_connection).reset();

    auto store = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(store) << (store ? "" : store.error().message);

    auto schema_connection = recode::runtime::storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(schema_connection) << (schema_connection ? "" : schema_connection.error().message);
    const auto run_columns = (*schema_connection)->query_text_rows("PRAGMA table_info(runtime_task_runs);");
    ASSERT_TRUE(run_columns) << (run_columns ? "" : run_columns.error().message);
    EXPECT_TRUE(std::ranges::any_of(*run_columns, [](const auto& column) {
        return column.size() > 1U && column[1] == "retry_at_ms";
    }));
}

/// Verifies newest-first keyset pages remain stable and server-side state/function filters compose correctly.
TEST(RuntimeTaskQueue, TaskHistoryPagesNewestFirstAndAppliesFilters) {
    ScopedTaskQueueDirectory directory{"list-pages"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));

    const std::array requests{
        task_queue::TaskRequest{"decompilation", "decompile_function", "function-A", "function-A", "{}", "a", 1U,
                                10, std::nullopt},
        task_queue::TaskRequest{"decompilation", "decompile_function", "function-B", "function-B", "{}", "b", 1U,
                                10, std::nullopt},
        task_queue::TaskRequest{"decompilation", "source_refresh", "function-A2", "function-A2", "{}", "a2", 1U,
                                10, std::nullopt},
    };
    const auto inserted = (*store)->enqueue_page(requests);
    ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);
    ASSERT_EQ(inserted->size(), requests.size());

    const auto newest = (*store)->list("decompilation", 0, 2U);
    ASSERT_TRUE(newest) << (newest ? "" : newest.error().message);
    ASSERT_EQ(newest->size(), 2U);
    EXPECT_EQ((*newest)[0].task_id, (*inserted)[2].task_id);
    EXPECT_EQ((*newest)[1].task_id, (*inserted)[1].task_id);

    const auto older = (*store)->list("decompilation", newest->back().task_id, 2U);
    ASSERT_TRUE(older) << (older ? "" : older.error().message);
    ASSERT_EQ(older->size(), 1U);
    EXPECT_EQ(older->front().task_id, inserted->front().task_id);

    const auto filtered = (*store)->list("decompilation", 0, 10U, "pending", "function-A");
    ASSERT_TRUE(filtered) << (filtered ? "" : filtered.error().message);
    ASSERT_EQ(filtered->size(), 2U);
    EXPECT_EQ(filtered->front().function_identity, "function-A2");
    EXPECT_EQ(filtered->back().function_identity, "function-A");

    const auto kind_filtered = (*store)->list("decompilation", 0, 10U, std::nullopt, std::nullopt, std::nullopt,
                                               "source_refresh");
    ASSERT_TRUE(kind_filtered) << (kind_filtered ? "" : kind_filtered.error().message);
    ASSERT_EQ(kind_filtered->size(), 1U);
    EXPECT_EQ(kind_filtered->front().task_kind, "source_refresh");
}

/// Verifies one task-history page uses a single lean SELECT instead of one follow-up row query per task.
TEST(RuntimeTaskQueue, TaskHistoryPageUsesOneLeanSqlRead) {
    telemetry::initialize("runtime-task-history-page-test");
    ScopedTaskQueueDirectory directory{"page-single-read"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));
    const std::array requests{
        task_queue::TaskRequest{"decompilation", "decompile_function", "function-page-a", "function-page-a", "{}",
                                "input-page-a", 1U, 10, std::nullopt},
        task_queue::TaskRequest{"decompilation", "decompile_function", "function-page-b", "function-page-b", "{}",
                                "input-page-b", 1U, 10, std::nullopt},
        task_queue::TaskRequest{"decompilation", "decompile_function", "function-page-c", "function-page-c", "{}",
                                "input-page-c", 1U, 10, std::nullopt},
    };
    const auto inserted = (*store)->enqueue_page(requests);
    ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);

    std::vector<task_queue::TaskPageRecord> page;
    std::size_t select_count{};
    {
        telemetry::SqliteQuerySpanCaptureScope capture_sql_statements;
        telemetry::SpanCaptureScope captured_spans;
        const auto result = (*store)->list("decompilation", 0, 100U);
        ASSERT_TRUE(result) << (result ? "" : result.error().message);
        page = *result;
        select_count = static_cast<std::size_t>(std::ranges::count(captured_spans.spans(), std::string_view{"SELECT"},
                                                                    &telemetry::CapturedSpanRecord::name));
        EXPECT_EQ(captured_spans.truncated_span_count(), 0U);
    }

    ASSERT_EQ(page.size(), requests.size());
    EXPECT_EQ(page.front().function_identity, "function-page-c");
    EXPECT_EQ(select_count, 1U);
}

/// Verifies persisted generic task names are indexed and may be refreshed without changing stable task identity.
TEST(RuntimeTaskQueue, TaskNameIsSearchableAndExcludedFromStableIdentity) {
    ScopedTaskQueueDirectory directory{"task-name-search"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));

    task_queue::TaskRequest request{
        .queue_name = "decompilation",
        .task_kind = "decompile_function",
        .deduplication_key = "fn.task-name-search",
        .function_identity = "fn.task-name-search",
        .payload_json = "{}",
        .input_fingerprint = "input-v1",
        .requested_revision = 7U,
        .parameters_json = R"({"functionIdentity":"fn.task-name-search"})",
        .task_name = "Decompile function old_title_marker (ram:0x401000)",
    };
    const auto first = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    ASSERT_EQ(first->size(), 1U);
    const auto old_name = (*store)->list("decompilation", 0, 10U, std::nullopt, std::nullopt, "old_title_marker");
    ASSERT_TRUE(old_name) << (old_name ? "" : old_name.error().message);
    ASSERT_EQ(old_name->size(), 1U);
    EXPECT_EQ(old_name->front().task_name, request.task_name);

    request.task_name = "Decompile function new_title_marker (ram:0x401000)";
    const auto renamed = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(renamed) << (renamed ? "" : renamed.error().message);
    ASSERT_EQ(renamed->size(), 1U);
    EXPECT_EQ(renamed->front().task_id, first->front().task_id);
    EXPECT_FALSE(renamed->front().new_run);

    const auto old_name_after_update =
        (*store)->list("decompilation", 0, 10U, std::nullopt, std::nullopt, "old_title_marker");
    ASSERT_TRUE(old_name_after_update) << (old_name_after_update ? "" : old_name_after_update.error().message);
    EXPECT_TRUE(old_name_after_update->empty());
    const auto new_name = (*store)->list("decompilation", 0, 10U, std::nullopt, std::nullopt, "new_title_marker");
    ASSERT_TRUE(new_name) << (new_name ? "" : new_name.error().message);
    ASSERT_EQ(new_name->size(), 1U);
    EXPECT_EQ(new_name->front().task_id, first->front().task_id);
    EXPECT_EQ(new_name->front().task_name, request.task_name);
}

/// Measures the indexed task-name search near the 200,000-function planning scale; kept opt-in because it creates a
/// large temporary SQLite/FTS fixture. Run with --gtest_also_run_disabled_tests and this exact test filter.
TEST(RuntimeTaskQueue, DISABLED_TaskNameSearchPlanningScaleDiagnostic) {
    ScopedTaskQueueDirectory directory{"task-name-planning-scale"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));

    constexpr std::uint64_t task_count = 200'000U;
    auto schema = recode::runtime::storage::SqliteConnection::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(schema) << (schema ? "" : schema.error().message);
    const auto inserted = (*schema)->execute(
        "BEGIN IMMEDIATE;"
        "WITH RECURSIVE sequence(task_number) AS ("
        "SELECT 1 UNION ALL SELECT task_number+1 FROM sequence WHERE task_number<200000) "
        "INSERT INTO runtime_tasks(queue_name,task_kind,deduplication_key,function_identity,payload_json,"
        "input_fingerprint,requested_revision,status,priority,created_at_ms,updated_at_ms,task_name) "
        "SELECT 'decompilation',CASE WHEN task_number%2=0 THEN 'decompile_function' ELSE 'source_refresh' END,"
        "'planning-scale:'||task_number,'fn.planning-scale.'||task_number,'{}','',1,'pending',100,1,1,"
        "'' FROM sequence;"
        "COMMIT;");
    ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);

    const auto checkpoint_before_names = (*schema)->execute("PRAGMA wal_checkpoint(TRUNCATE);");
    ASSERT_TRUE(checkpoint_before_names) << (checkpoint_before_names ? "" : checkpoint_before_names.error().message);
    const auto task_queue_file_bytes = [&] {
        std::uintmax_t bytes{};
        for (const auto& entry : std::filesystem::directory_iterator{directory.path()})
            if (entry.is_regular_file())
                bytes += entry.file_size();
        return bytes;
    };
    const auto bytes_without_names = task_queue_file_bytes();
    const auto names_added = (*schema)->execute(
        "BEGIN IMMEDIATE;"
        "UPDATE runtime_tasks SET task_name=CASE WHEN task_id=200000 "
        "THEN 'Decompile function perf_target_name_needle (ram:0x401000)' "
        "ELSE 'Decompile function ns::routine_'||task_id||' (ram:0x401000)' END;"
        "COMMIT;");
    ASSERT_TRUE(names_added) << (names_added ? "" : names_added.error().message);
    const auto checkpoint_after_names = (*schema)->execute("PRAGMA wal_checkpoint(TRUNCATE);");
    ASSERT_TRUE(checkpoint_after_names) << (checkpoint_after_names ? "" : checkpoint_after_names.error().message);
    const auto bytes_with_names = task_queue_file_bytes();

    std::string plan_text;
    const auto plan = (*schema)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT t.task_id FROM runtime_tasks t "
        "JOIN runtime_task_search_fts search ON search.rowid=t.task_id "
        "WHERE t.queue_name='decompilation' AND t.status='pending' AND t.task_kind='decompile_function' "
        "AND search.search_text LIKE '%perf_target_name_needle%' "
        "AND search.search_text LIKE '%perf_target_name_needle%' ESCAPE '\\' "
        "ORDER BY t.task_id DESC LIMIT 100;");
    ASSERT_TRUE(plan) << (plan ? "" : plan.error().message);
    for (const auto& row : *plan)
        for (const auto& detail : row)
            plan_text.append(detail).push_back(' ');
    EXPECT_NE(plan_text.find("VIRTUAL TABLE INDEX"), std::string::npos) << plan_text;

    constexpr std::size_t sample_count = 10U;
    std::chrono::nanoseconds total_duration{};
    std::chrono::nanoseconds maximum_duration{};
    for (std::size_t sample{}; sample < sample_count; ++sample) {
        const auto started = std::chrono::steady_clock::now();
        const auto page = (*store)->list("decompilation", 0, 100U, "pending", std::nullopt,
                                          "perf_target_name_needle", "decompile_function");
        const auto elapsed = std::chrono::steady_clock::now() - started;
        ASSERT_TRUE(page) << (page ? "" : page.error().message);
        ASSERT_EQ(page->size(), 1U);
        EXPECT_EQ(page->front().task_name, "Decompile function perf_target_name_needle (ram:0x401000)");
        total_duration += elapsed;
        maximum_duration = std::max(maximum_duration,
                                    std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed));
    }
    const auto average_duration = total_duration / sample_count;
    EXPECT_LT(average_duration, std::chrono::seconds{1});
    EXPECT_LT(maximum_duration, std::chrono::seconds{3});
    std::chrono::nanoseconds broad_total_duration{};
    std::chrono::nanoseconds broad_maximum_duration{};
    for (std::size_t sample{}; sample < sample_count; ++sample) {
        const auto started = std::chrono::steady_clock::now();
        const auto page = (*store)->list("decompilation", 0, 100U, "pending", std::nullopt,
                                          "Decompile function", "decompile_function");
        const auto elapsed = std::chrono::steady_clock::now() - started;
        ASSERT_TRUE(page) << (page ? "" : page.error().message);
        ASSERT_EQ(page->size(), 100U);
        broad_total_duration += elapsed;
        broad_maximum_duration = std::max(broad_maximum_duration,
                                          std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed));
    }
    const auto broad_average_duration = broad_total_duration / sample_count;
    EXPECT_LT(broad_average_duration, std::chrono::seconds{1});
    EXPECT_LT(broad_maximum_duration, std::chrono::seconds{3});
    std::cout << "task_queue_name_search_rows=" << task_count << " samples=" << sample_count
              << " average_ms=" << std::chrono::duration<double, std::milli>{average_duration}.count()
              << " max_ms=" << std::chrono::duration<double, std::milli>{maximum_duration}.count()
              << " broad_average_ms=" << std::chrono::duration<double, std::milli>{broad_average_duration}.count()
              << " broad_max_ms=" << std::chrono::duration<double, std::milli>{broad_maximum_duration}.count()
              << " task_name_added_disk_bytes=" << (bytes_with_names - bytes_without_names)
              << " plan=" << plan_text << '\n';
}

/// Verifies historical substring search stays inside SQLite, reaches rows beyond the newest page, escapes LIKE
/// metacharacters literally, composes with existing filters, and rebuilds the index during a v2-to-v3 migration.
TEST(RuntimeTaskQueue, TaskHistorySearchUsesTheDurableTrigramIndexAcrossTheFullBacklog) {
    ScopedTaskQueueDirectory directory{"history-search"};
    const auto database_path = directory.path() / "runtime.sqlite";
    auto store = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));

    constexpr std::size_t history_size = 1'200U;
    std::vector<task_queue::TaskRequest> requests;
    requests.reserve(history_size);
    for (std::size_t index = 0U; index < history_size; ++index) {
        const auto key = index == 0U ? std::string{"function:old%history-needle"}
                                     : "function:history:" + std::to_string(index);
        requests.push_back(task_queue::TaskRequest{"decompilation", "decompile_function", key, key, "{}",
                                                   "input:" + std::to_string(index), 1U, 10, std::nullopt});
    }
    const auto inserted = (*store)->enqueue_page(requests);
    ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);
    ASSERT_EQ(inserted->size(), history_size);

    const auto newest = (*store)->list("decompilation", 0, 100U);
    ASSERT_TRUE(newest) << (newest ? "" : newest.error().message);
    EXPECT_EQ(newest->size(), 100U);
    EXPECT_TRUE(std::ranges::none_of(*newest, [](const auto& record) {
        return record.deduplication_key == "function:old%history-needle";
    }));

    const auto historical_match = (*store)->list("decompilation", 0, 10U, "pending", std::nullopt,
                                                  "old%history-needle");
    ASSERT_TRUE(historical_match) << (historical_match ? "" : historical_match.error().message);
    ASSERT_EQ(historical_match->size(), 1U);
    EXPECT_EQ(historical_match->front().task_id, inserted->front().task_id);
    EXPECT_EQ(historical_match->front().deduplication_key, "function:old%history-needle");

    // Simulate an existing v2 sidecar missing the new index; startup must rebuild all postings before exposing v3.
    auto migration_connection = recode::runtime::storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(migration_connection) << (migration_connection ? "" : migration_connection.error().message);
    ASSERT_TRUE((*migration_connection)->execute(
        "UPDATE runtime_schema_versions SET version='2' WHERE component='task_queue';"
        "DELETE FROM runtime_task_search_fts;"));
    auto reopened = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(reopened) << (reopened ? "" : reopened.error().message);
    const auto rebuilt_match = (*reopened)->list("decompilation", 0, 10U, std::nullopt, std::nullopt,
                                                  "old%history-needle");
    ASSERT_TRUE(rebuilt_match) << (rebuilt_match ? "" : rebuilt_match.error().message);
    ASSERT_EQ(rebuilt_match->size(), 1U);
    EXPECT_EQ(rebuilt_match->front().task_id, inserted->front().task_id);
}

/// Verifies two independent SQLite connections can claim and complete one backlog without duplicate cross-owner work.
TEST(RuntimeTaskQueue, IndependentConnectionsClaimEachDurableTaskAtMostOnce) {
    ScopedTaskQueueDirectory directory{"independent-claims"};
    const auto database_path = directory.path() / "runtime.sqlite";
    auto first = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    auto second = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(second) << (second ? "" : second.error().message);
    ASSERT_TRUE((*first)->configure_queue("decompilation", 4U));

    constexpr std::size_t task_count = 64U;
    std::vector<task_queue::TaskRequest> requests;
    requests.reserve(task_count);
    for (std::size_t index = 0U; index < task_count; ++index) {
        const auto identity = "function:independent:" + std::to_string(index);
        requests.push_back(task_queue::TaskRequest{"decompilation", "decompile_function", identity, identity,
                                                   "{}", "input:" + std::to_string(index), 1U, 10, std::nullopt});
    }
    const auto enqueued = (*first)->enqueue_page(requests);
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    ASSERT_EQ(enqueued->size(), task_count);

    std::barrier start_together{3};
    std::mutex completed_mutex;
    std::vector<std::int64_t> completed_ids;
    std::atomic_bool operation_failed{};
    // Independent owners repeatedly claim and release capacity so the same queue can drain through either SQLite handle.
    const auto claim_and_complete = [&](std::shared_ptr<task_queue::SqliteTaskQueue> store, std::string owner) {
        start_together.arrive_and_wait();
        for (;;) {
            const auto claimed = store->claim_next("decompilation", owner, std::chrono::minutes{1});
            if (!claimed) {
                operation_failed.store(true, std::memory_order_relaxed);
                return;
            }
            if (!claimed->has_value())
                return;
            {
                std::scoped_lock lock{completed_mutex};
                completed_ids.push_back(claimed->value().task_id);
            }
            if (const auto completed = store->complete(claimed->value().task_id, owner, "artifact:independent");
                !completed) {
                operation_failed.store(true, std::memory_order_relaxed);
                return;
            }
        }
    };
    std::jthread first_worker{claim_and_complete, *first, "owner:first"};
    std::jthread second_worker{claim_and_complete, *second, "owner:second"};
    start_together.arrive_and_wait();
    first_worker.join();
    second_worker.join();

    EXPECT_FALSE(operation_failed.load(std::memory_order_relaxed));
    ASSERT_EQ(completed_ids.size(), task_count);
    std::ranges::sort(completed_ids);
    EXPECT_EQ(std::ranges::adjacent_find(completed_ids), completed_ids.end());
    const auto counts = (*first)->counts("decompilation");
    ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
    EXPECT_EQ(counts->completed, task_count);
    EXPECT_EQ(counts->running, 0U);
}

/// Verifies separate OS processes use the SQLite lease transaction to drain one shared queue without duplicate claims.
/// Both children contend through fresh process-local connections and leave their claimed task IDs for the parent to
/// compare against the complete durable backlog after the two processes exit.
TEST(RuntimeTaskQueue, IndependentProcessesClaimEachDurableTaskAtMostOnce) {
#ifdef _WIN32
    ScopedTaskQueueDirectory directory{"process-claims"};
    const auto database_path = directory.path() / "runtime.sqlite";
    auto store = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 4U));

    constexpr std::size_t task_count = 128U;
    std::vector<task_queue::TaskRequest> requests;
    requests.reserve(task_count);
    for (std::size_t index = 0U; index < task_count; ++index) {
        const auto identity = "function:process:" + std::to_string(index);
        requests.push_back(task_queue::TaskRequest{"decompilation", "decompile_function", identity, identity,
                                                   "{}", "input:" + std::to_string(index), 1U, 10, std::nullopt});
    }
    const auto enqueued = (*store)->enqueue_page(requests);
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    ASSERT_EQ(enqueued->size(), task_count);

    const auto executable = current_test_executable_path();
    ASSERT_TRUE(executable) << "Unable to resolve the runtime test executable; Win32 error=" << executable.error();
    std::array<std::filesystem::path, 2U> manifest_paths;
    std::array<std::filesystem::path, 2U> result_paths;
    std::array<std::filesystem::path, 2U> diagnostic_paths;
    for (std::size_t worker = 0U; worker < manifest_paths.size(); ++worker) {
        manifest_paths[worker] = directory.path() / ("worker-" + std::to_string(worker) + ".manifest");
        result_paths[worker] = directory.path() / ("worker-" + std::to_string(worker) + ".claims");
        diagnostic_paths[worker] = directory.path() / ("worker-" + std::to_string(worker) + ".xml");
        std::ofstream manifest{manifest_paths[worker], std::ios::binary | std::ios::trunc};
        ASSERT_TRUE(manifest.is_open()) << "Unable to create a queue worker manifest";
        manifest << database_path.filename().string() << '\n' << result_paths[worker].filename().string() << '\n'
                 << "process-owner:" << worker << '\n';
        ASSERT_TRUE(manifest.good()) << "Unable to persist a queue worker manifest";
    }

    std::barrier start_together{3};
    std::array<ChildProcessOutcome, 2U> outcomes{};
    std::array<std::jthread, 2U> launchers;
    for (std::size_t worker = 0U; worker < launchers.size(); ++worker) {
        launchers[worker] = std::jthread{[&, worker] {
            const auto arguments = std::wstring{L"--gtest_filter=RuntimeTaskQueueProcessClaim.ChildDrainsQueue "
                                                 L"--gtest_output=xml:\""} +
                                   diagnostic_paths[worker].wstring() + L"\" "
                                   L"--task-queue-worker-manifest=\"" +
                                   manifest_paths[worker].wstring() + L"\"";
            start_together.arrive_and_wait();
            outcomes[worker] = run_runtime_test_child(*executable, arguments, directory.path(),
                                                       std::chrono::seconds{20});
        }};
    }
    start_together.arrive_and_wait();
    for (auto& launcher : launchers)
        launcher.join();

    std::vector<std::int64_t> claimed_ids;
    claimed_ids.reserve(task_count);
    for (std::size_t worker = 0U; worker < outcomes.size(); ++worker) {
        ASSERT_TRUE(outcomes[worker].launched) << "Unable to launch queue worker process " << worker
                                               << "; Win32 error=" << outcomes[worker].win32_error;
        ASSERT_FALSE(outcomes[worker].timed_out) << "Queue worker process " << worker << " exceeded its time bound";
        std::ifstream diagnostic_file{diagnostic_paths[worker], std::ios::binary};
        std::string diagnostic_report;
        if (diagnostic_file) {
            std::ostringstream content;
            content << diagnostic_file.rdbuf();
            diagnostic_report = content.str();
        }
        ASSERT_EQ(outcomes[worker].exit_code, 0U) << "Queue worker process " << worker
                                                  << " failed; Win32 error=" << outcomes[worker].win32_error
                                                  << "; GoogleTest XML=" << diagnostic_report;
        std::ifstream claims{result_paths[worker], std::ios::binary};
        ASSERT_TRUE(claims.is_open()) << "Queue worker process did not create its claim record";
        std::int64_t task_id{};
        while (claims >> task_id)
            claimed_ids.push_back(task_id);
        ASSERT_TRUE(claims.eof()) << "Queue worker claim record contains malformed task IDs";
    }
    ASSERT_EQ(claimed_ids.size(), task_count);
    std::ranges::sort(claimed_ids);
    EXPECT_EQ(std::ranges::adjacent_find(claimed_ids), claimed_ids.end());
    for (std::size_t index = 0U; index < enqueued->size(); ++index)
        EXPECT_EQ(claimed_ids[index], (*enqueued)[index].task_id);

    const auto counts = (*store)->counts("decompilation");
    ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
    EXPECT_EQ(counts->completed, task_count);
    EXPECT_EQ(counts->running, 0U);
#else
    GTEST_SKIP() << "The runtime process-claim fixture currently uses the Win32 child-process harness";
#endif
}

#ifdef _WIN32
/// Drains the durable decompilation lane for a parent test launched in a separate process.
/// The manifest supplies only local filenames and a distinct owner token, so the scenario tests process-level SQLite
/// claim atomicity without placing test-only queue data or behavior in production startup paths.
TEST(RuntimeTaskQueueProcessClaim, ChildDrainsQueue) {
    const auto manifest_path = task_queue_worker_manifest_from_command_line();
    if (!manifest_path)
        GTEST_SKIP() << "Only the process-claim parent test supplies a queue worker manifest";

    std::ifstream manifest{*manifest_path, std::ios::binary};
    ASSERT_TRUE(manifest.is_open()) << "Unable to open the queue worker manifest";
    std::string database_name;
    std::string output_name;
    std::string owner;
    ASSERT_TRUE(std::getline(manifest, database_name));
    ASSERT_TRUE(std::getline(manifest, output_name));
    ASSERT_TRUE(std::getline(manifest, owner));
    ASSERT_FALSE(database_name.empty());
    ASSERT_FALSE(output_name.empty());
    ASSERT_FALSE(owner.empty());

    const auto database_path = manifest_path->parent_path() / database_name;
    auto store = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    std::ofstream claimed_file{manifest_path->parent_path() / output_name, std::ios::binary | std::ios::trunc};
    ASSERT_TRUE(claimed_file.is_open()) << "Unable to create the queue worker claim record";

    for (;;) {
        const auto claimed = (*store)->claim_next("decompilation", owner, std::chrono::seconds{30});
        ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
        if (!claimed->has_value()) {
            const auto counts = (*store)->counts("decompilation");
            ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
            if (counts->pending == 0U && counts->running == 0U)
                break;
            // One process can observe a full cross-process concurrency window and must retry after another lease ends.
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
            continue;
        }

        claimed_file << claimed->value().task_id << '\n';
        claimed_file.flush();
        ASSERT_TRUE(claimed_file.good()) << "Unable to persist a claimed task identity";
        // Keep each process's claims interleaved long enough to exercise independent SQLite connections concurrently.
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
        ASSERT_TRUE((*store)->complete(claimed->value().task_id, owner, "artifact:process-claim"));
    }
}
#endif

/// Verifies the dispatcher claims durable work, invokes its handler without payload leakage, and records completion.
TEST(RuntimeTaskQueueDispatcher, ExecutesClaimedHandlerAndPersistsItsResult) {
    telemetry::initialize("runtime-task-queue-dispatch-context-test");
    ScopedTaskQueueDirectory directory{"dispatcher"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));
    ASSERT_TRUE((*store)->register_session("session-dispatcher"));
    const task_queue::TaskRequest request{"decompilation", "test_handler", "function-dispatch", "function-dispatch",
                                          R"({"functionId":"function-dispatch"})", "fingerprint-1", 4U, 10,
                                          std::nullopt};
    const core::OperationId caller_operation_id{"op_dispatcher_bulk_caller"};
    std::string caller_trace_id;
    std::int64_t task_id{};
    {
        telemetry::Span caller_span{"test.task_queue.dispatch_caller", caller_operation_id,
                                    telemetry::SpanKind::internal, "task_queue"};
        ASSERT_TRUE(caller_span.valid());
        caller_trace_id = caller_span.trace_id();
        const auto enqueued = (*store)->enqueue_page(std::span{&request, 1U});
        ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
        ASSERT_EQ(enqueued->size(), 1U);
        task_id = enqueued->front().task_id;
    }
    const auto persisted = (*store)->read_task(task_id);
    ASSERT_TRUE(persisted) << (persisted ? "" : persisted.error().message);
    const auto expected_task_context = telemetry::extract_context(
        persisted->traceparent, "", core::OperationId{persisted->operation_id});
    ASSERT_TRUE(expected_task_context.valid());

    std::mutex observed_mutex;
    std::string observed_operation_id;
    std::string observed_trace_id;
    std::atomic_uint32_t executions{};
    task_queue::DurableTaskDispatcher dispatcher{
        *store, "decompilation", "session-dispatcher", "session-dispatcher:worker",
        [&](const task_queue::TaskRecord& record, std::stop_token) {
            if (record.function_identity != "function-dispatch" || record.task_kind != "test_handler")
                return recode::core::Result<task_queue::TaskHandlerResult>{std::unexpected(recode::core::Error::make(
                    recode::core::DiagnosticCode::invalid_argument, "Dispatcher delivered the wrong durable row"))};
            const auto observed_context = telemetry::capture_context(core::OperationId{record.operation_id});
            {
                std::scoped_lock observed_lock{observed_mutex};
                observed_operation_id = telemetry::current_operation_id().value();
                observed_trace_id = observed_context.trace_id();
            }
            executions.fetch_add(1U, std::memory_order_relaxed);
            return recode::core::Result<task_queue::TaskHandlerResult>{
                task_queue::TaskHandlerResult{"artifact:function-dispatch:fingerprint-1", false}};
        }};
    ASSERT_TRUE(dispatcher.start());
    dispatcher.wake();

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{3};
    recode::core::Result<task_queue::QueueCounts> counts = (*store)->counts("decompilation");
    while (counts && counts->completed == 0U && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds{10});
        counts = (*store)->counts("decompilation");
    }
    dispatcher.stop();
    ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
    EXPECT_EQ(counts->completed, 1U);
    EXPECT_EQ(counts->running, 0U);
    EXPECT_EQ(executions.load(std::memory_order_relaxed), 1U);
    {
        std::scoped_lock observed_lock{observed_mutex};
        EXPECT_EQ(observed_operation_id, persisted->operation_id);
        EXPECT_NE(observed_operation_id, caller_operation_id.value());
        EXPECT_EQ(observed_trace_id, expected_task_context.trace_id());
        EXPECT_NE(observed_trace_id, caller_trace_id);
    }
}

/// Verifies required generated-source failures are terminal instead of consuming coordinator retry slots.
TEST(RuntimeTaskQueueDispatcher, GeneratedArtifactFailureDoesNotRetryIdenticalInput) {
    ScopedTaskQueueDirectory directory{"dispatcher-terminal-failure"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 1U));
    ASSERT_TRUE((*store)->register_session("session-terminal-failure"));
    const task_queue::TaskRequest request{"decompilation", "decompile_function", "function-stable-failure",
                                          "function-stable-failure", "{}", "fingerprint-stable", 4U, 10,
                                          std::nullopt};
    const auto enqueued = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    ASSERT_EQ(enqueued->size(), 1U);

    std::atomic_uint32_t executions{};
    task_queue::DurableTaskDispatcher dispatcher{
        *store, "decompilation", "session-terminal-failure", "session-terminal-failure:worker",
        [&](const task_queue::TaskRecord&, std::stop_token) {
            executions.fetch_add(1U, std::memory_order_relaxed);
            return core::Result<task_queue::TaskHandlerResult>{std::unexpected(core::Error::make(
                core::DiagnosticCode::generation_failed,
                "Project header generation failed for 1 generated file",
                "The global definition layout contains an unmaterialized import cell."))};
        }};
    ASSERT_TRUE(dispatcher.start());
    dispatcher.wake();

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{3};
    auto counts = (*store)->counts("decompilation");
    while (counts && counts->failed == 0U && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds{10});
        counts = (*store)->counts("decompilation");
    }
    dispatcher.stop();
    ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
    EXPECT_EQ(counts->failed, 1U);
    EXPECT_EQ(counts->retry_wait, 0U);
    EXPECT_EQ(counts->pending, 0U);
    EXPECT_EQ(counts->running, 0U);
    EXPECT_EQ(executions.load(std::memory_order_relaxed), 1U);
    const auto persisted = (*store)->read_task(enqueued->front().task_id);
    ASSERT_TRUE(persisted) << (persisted ? "" : persisted.error().message);
    EXPECT_EQ(persisted->attempt_count, 1U);
    EXPECT_EQ(persisted->status, "failed");
    EXPECT_EQ(persisted->last_error,
              "Project header generation failed for 1 generated file: The global definition layout contains an "
              "unmaterialized import cell.");
}

/// Verifies the persisted queue concurrency limit admits multiple workers and no slot is lost to a blocked handler.
TEST(RuntimeTaskQueueDispatcher, RunsUpToConfiguredConcurrencyAndDistributesClaimsAcrossSlots) {
    ScopedTaskQueueDirectory directory{"dispatcher-concurrency"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 2U));
    ASSERT_TRUE((*store)->register_session("session-dispatcher-concurrency"));

    const std::array requests{
        task_queue::TaskRequest{"decompilation", "test_handler", "function-concurrent-a", "function-concurrent-a",
                                "{}", "fingerprint-a", 1U, 10, std::nullopt},
        task_queue::TaskRequest{"decompilation", "test_handler", "function-concurrent-b", "function-concurrent-b",
                                "{}", "fingerprint-b", 1U, 10, std::nullopt},
    };
    const auto enqueued = (*store)->enqueue_page(requests);
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    ASSERT_EQ(enqueued->size(), requests.size());

    std::mutex handler_mutex;
    std::condition_variable handler_changed;
    std::size_t started_handlers{};
    bool release_handlers{};
    std::atomic_size_t active_handlers{};
    std::atomic_size_t maximum_active_handlers{};
    task_queue::DurableTaskDispatcher dispatcher{
        *store, "decompilation", "session-dispatcher-concurrency", "session-dispatcher-concurrency:worker",
        [&](const task_queue::TaskRecord&, std::stop_token) {
            const auto active = active_handlers.fetch_add(1U, std::memory_order_relaxed) + 1U;
            auto observed_maximum = maximum_active_handlers.load(std::memory_order_relaxed);
            while (observed_maximum < active && !maximum_active_handlers.compare_exchange_weak(
                                                     observed_maximum, active, std::memory_order_relaxed)) {}
            {
                std::unique_lock lock{handler_mutex};
                ++started_handlers;
                handler_changed.notify_all();
                handler_changed.wait(lock, [&] { return release_handlers; });
            }
            active_handlers.fetch_sub(1U, std::memory_order_relaxed);
            return recode::core::Result<task_queue::TaskHandlerResult>{
                task_queue::TaskHandlerResult{"artifact:concurrent", false}};
        },
        std::chrono::milliseconds{20}};
    ASSERT_TRUE(dispatcher.start());
    dispatcher.wake();

    bool reached_configured_parallelism{};
    {
        std::unique_lock lock{handler_mutex};
        reached_configured_parallelism = handler_changed.wait_for(
            lock, std::chrono::seconds{3}, [&] { return started_handlers == 2U; });
        release_handlers = true;
    }
    handler_changed.notify_all();
    dispatcher.stop();

    const auto counts = (*store)->counts("decompilation");
    ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
    EXPECT_TRUE(reached_configured_parallelism);
    EXPECT_EQ(maximum_active_handlers.load(std::memory_order_relaxed), 2U);
    EXPECT_EQ(counts->completed, 2U);
    EXPECT_EQ(counts->running, 0U);
}

/// Verifies a worker lane that has already settled into idle waits still claims a task inserted later.
TEST(RuntimeTaskQueueDispatcher, WakesIdleSlotsForLaterDurableWork) {
    ScopedTaskQueueDirectory directory{"dispatcher-late-enqueue"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 15U));
    ASSERT_TRUE((*store)->register_session("session-dispatcher-late-enqueue"));

    std::atomic_uint32_t executions{};
    task_queue::DurableTaskDispatcher dispatcher{
        *store, "decompilation", "session-dispatcher-late-enqueue", "session-dispatcher-late-enqueue:worker",
        [&](const task_queue::TaskRecord&, std::stop_token) {
            executions.fetch_add(1U, std::memory_order_relaxed);
            return recode::core::Result<task_queue::TaskHandlerResult>{
                task_queue::TaskHandlerResult{"artifact:late-enqueue", false}};
        }};
    ASSERT_TRUE(dispatcher.start());
    // The queue starts empty, so every worker must traverse an idle claim cycle before the producer arrives.
    std::this_thread::sleep_for(std::chrono::milliseconds{400});

    const task_queue::TaskRequest request{"decompilation", "test_handler", "function-late-enqueue",
                                          "function-late-enqueue", "{}", "fingerprint-late-enqueue", 1U, 0,
                                          std::nullopt};
    const auto enqueued = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    ASSERT_EQ(enqueued->size(), 1U);
    dispatcher.wake();

    recode::core::Result<task_queue::QueueCounts> counts = (*store)->counts("decompilation");
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{3};
    while (counts && counts->completed == 0U && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds{10});
        counts = (*store)->counts("decompilation");
    }
    dispatcher.stop();

    ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
    EXPECT_EQ(counts->completed, 1U);
    EXPECT_EQ(counts->running, 0U);
    EXPECT_EQ(executions.load(std::memory_order_relaxed), 1U);
}

/// Verifies an urgent task is dispatched promptly ahead of a large SQLite backlog under maximum lane concurrency.
TEST(RuntimeTaskQueueDispatcher, ClaimsPriorityWorkAheadOfLargeBacklog) {
    ScopedTaskQueueDirectory directory{"dispatcher-priority-backlog"};
    const auto database_path = directory.path() / "runtime.sqlite";
    auto store = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 15U));
    ASSERT_TRUE((*store)->register_session("session-dispatcher-priority-backlog"));

    constexpr std::size_t backlog_size = 512U;
    std::vector<task_queue::TaskRequest> backlog;
    backlog.reserve(backlog_size);
    for (std::size_t index = 0U; index < backlog_size; ++index) {
        const auto function_identity = "function-background-" + std::to_string(index);
        backlog.push_back(task_queue::TaskRequest{"decompilation", "test_handler", function_identity,
                                                  function_identity, "{}", "fingerprint-background", 1U, 20,
                                                  std::nullopt});
    }
    const auto queued_backlog = (*store)->enqueue_page(backlog);
    ASSERT_TRUE(queued_backlog) << (queued_backlog ? "" : queued_backlog.error().message);
    ASSERT_EQ(queued_backlog->size(), backlog_size);

    const task_queue::TaskRequest priority_request{"decompilation", "test_handler", "function-interactive",
                                                   "function-interactive", "{}", "fingerprint-interactive", 2U, 0,
                                                   std::nullopt};
    const auto queued_priority = (*store)->enqueue_page(std::span{&priority_request, 1U});
    ASSERT_TRUE(queued_priority) << (queued_priority ? "" : queued_priority.error().message);

    std::mutex handler_mutex;
    std::condition_variable handler_changed;
    std::size_t started_handlers{};
    bool priority_handler_started{};
    bool release_handlers{};
    task_queue::DurableTaskDispatcher dispatcher{
        *store, "decompilation", "session-dispatcher-priority-backlog", "session-dispatcher-priority-backlog:worker",
        [&](const task_queue::TaskRecord& record, std::stop_token) {
            {
                std::unique_lock lock{handler_mutex};
                ++started_handlers;
                priority_handler_started = priority_handler_started || record.function_identity == "function-interactive";
                handler_changed.notify_all();
                handler_changed.wait(lock, [&] { return release_handlers; });
            }
            return recode::core::Result<task_queue::TaskHandlerResult>{
                task_queue::TaskHandlerResult{"artifact:priority-backlog", false}};
        }};
    ASSERT_TRUE(dispatcher.start());
    dispatcher.wake();

    bool filled_lane{};
    {
        std::unique_lock lock{handler_mutex};
        filled_lane = handler_changed.wait_for(lock, std::chrono::seconds{3}, [&] { return started_handlers == 15U; });
        release_handlers = true;
    }
    handler_changed.notify_all();
    dispatcher.stop();

    EXPECT_TRUE(filled_lane);
    EXPECT_TRUE(priority_handler_started);
}

/// Verifies startup recovery wakes paused workers immediately after a long-poll dispatcher is enabled.
TEST(RuntimeTaskQueueDispatcher, EnablesPausedSlotsForDurableWorkWithoutPollingDelay) {
    ScopedTaskQueueDirectory directory{"dispatcher-paused-enable"};
    auto store = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(store) << (store ? "" : store.error().message);
    ASSERT_TRUE((*store)->configure_queue("decompilation", 4U));
    ASSERT_TRUE((*store)->register_session("session-dispatcher-paused-enable"));

    std::atomic_uint32_t executions{};
    task_queue::DurableTaskDispatcher dispatcher{
        *store, "decompilation", "session-dispatcher-paused-enable", "session-dispatcher-paused-enable:worker",
        [&](const task_queue::TaskRecord&, std::stop_token) {
            executions.fetch_add(1U, std::memory_order_relaxed);
            return recode::core::Result<task_queue::TaskHandlerResult>{
                task_queue::TaskHandlerResult{"artifact:paused-enable", false}};
        },
        std::chrono::seconds{5}};
    ASSERT_TRUE(dispatcher.start(true));
    std::this_thread::sleep_for(std::chrono::milliseconds{100});

    const task_queue::TaskRequest request{"decompilation", "test_handler", "function-paused-enable",
                                          "function-paused-enable", "{}", "fingerprint-paused-enable", 1U, 0,
                                          std::nullopt};
    const auto enqueued = (*store)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    dispatcher.wake();
    std::this_thread::sleep_for(std::chrono::milliseconds{100});
    dispatcher.enable_dispatch();

    recode::core::Result<task_queue::QueueCounts> counts = (*store)->counts("decompilation");
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{3};
    while (counts && counts->completed == 0U && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds{10});
        counts = (*store)->counts("decompilation");
    }
    dispatcher.stop();

    ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
    EXPECT_EQ(counts->completed, 1U);
    EXPECT_EQ(counts->running, 0U);
    EXPECT_EQ(executions.load(std::memory_order_relaxed), 1U);
}

} // namespace recode::runtime::tests
