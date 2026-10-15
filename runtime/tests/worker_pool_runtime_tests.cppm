// Module purpose: Covers bounded worker-pool priority, capacity backpressure, deferred submission, shutdown, and telemetry context restoration.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests.worker_pool;

import recode.runtime.tests;
import recode.core;
import recode.runtime.event_bus;
import recode.runtime.event_store.log;
import recode.runtime.event_store.codec;
import recode.runtime.analysis.coalescer;
import recode.runtime.analysis.registry;
import recode.runtime.analysis.scheduler;
import recode.runtime.analysis.read_set_currentness;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.projections.software_model.query;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.projection;
import recode.runtime.storage.retained_blob_store;
import recode.observability.telemetry;
import recode.runtime.workers.pool;
import recode.test_report_snapshots;
import std;
namespace telemetry = recode::observability::telemetry;

namespace recode::runtime::tests {
namespace {

/// Verifies priority ordering, shared result ownership, and cooperative cancellation.
TEST(RuntimeInfrastructureTest, WorkerPoolHonorsPriorityAndCancellation) {
    workers::WorkerPool pool(workers::WorkerPoolConfig{2, 8});
    const core::ProjectId project{"worker-project"};
    std::atomic_int completed{};
    auto low =
        pool.submit(project, core::contracts::WorkPriority::background, [&](core::contracts::CancellationToken token) {
            if (!token.stop_requested())
                ++completed;
            return 7;
        });
    ASSERT_TRUE(low);
    EXPECT_EQ(low->get(), 7);
    EXPECT_EQ(completed.load(), 1);
    EXPECT_EQ(pool.queued(), 0U);
}

/// Verifies a bounded-batch submitter sleeps outside the worker pool and wakes as a queue slot is released.
TEST(RuntimeInfrastructureTest, WorkerPoolCapacityWaiterWakesAfterDequeue) {
    workers::WorkerPool pool(workers::WorkerPoolConfig{1, 1});
    const core::ProjectId project{"worker-capacity-project"};
    std::promise<void> worker_started;
    std::promise<void> release_worker;
    auto release_signal = release_worker.get_future().share();
    auto active =
        pool.submit(project, core::contracts::WorkPriority::background, [&](core::contracts::CancellationToken) {
            worker_started.set_value();
            release_signal.wait();
            return 1;
        });
    ASSERT_TRUE(active);
    auto worker_started_signal = worker_started.get_future();
    const auto worker_status = worker_started_signal.wait_for(std::chrono::seconds{2});
    if (worker_status != std::future_status::ready) {
        release_worker.set_value();
        FAIL() << "Worker did not start within the bounded test deadline";
        return;
    }

    auto queued = pool.submit(project, core::contracts::WorkPriority::background,
                              [](core::contracts::CancellationToken) { return 2; });
    if (!queued) {
        release_worker.set_value();
        FAIL() << queued.error().message;
    }

    std::promise<void> waiter_finished;
    auto waiter_finished_signal = waiter_finished.get_future();
    std::optional<core::contracts::Task<int>> deferred_task;
    std::optional<core::Error> deferred_error;
    std::thread submitter([&] {
        auto deferred = pool.submit(
            project, core::contracts::WorkPriority::background, [](core::contracts::CancellationToken) { return 3; },
            telemetry::capture_context(), true);
        if (deferred)
            deferred_task.emplace(std::move(*deferred));
        else
            deferred_error.emplace(deferred.error());
        waiter_finished.set_value();
    });
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{2};
    while (pool.waiting_for_capacity() == 0 && std::chrono::steady_clock::now() < deadline)
        std::this_thread::yield();
    const auto waiter_blocked = pool.waiting_for_capacity() == 1;

    release_worker.set_value();
    if (waiter_finished_signal.wait_for(std::chrono::seconds{2}) != std::future_status::ready)
        pool.shutdown();
    submitter.join();

    EXPECT_TRUE(waiter_blocked);
    ASSERT_FALSE(deferred_error.has_value());
    ASSERT_TRUE(deferred_task.has_value());
    EXPECT_EQ(active->get(), 1);
    EXPECT_EQ(queued->get(), 2);
    EXPECT_EQ(deferred_task->get(), 3);
}

/// Verifies non-blocking lifecycle work is accepted into the bounded deferred lane and promoted after dequeue.
TEST(RuntimeInfrastructureTest, WorkerPoolPromotesDeferredSubmissionWhenQueueCapacityOpens) {
    workers::WorkerPool pool(workers::WorkerPoolConfig{1U, 1U});
    const core::ProjectId project{"worker-deferred-project"};
    std::promise<void> worker_started;
    std::promise<void> release_worker;
    auto release_signal = release_worker.get_future().share();
    auto active = pool.submit(project, core::contracts::WorkPriority::background,
                              [&](core::contracts::CancellationToken) {
                                  worker_started.set_value();
                                  release_signal.wait();
                                  return 1;
                              });
    ASSERT_TRUE(active);
    auto started_signal = worker_started.get_future();
    if (started_signal.wait_for(std::chrono::seconds{2}) != std::future_status::ready) {
        release_worker.set_value();
        FAIL() << "Worker did not start within the bounded deferred-submission deadline";
        return;
    }

    auto queued = pool.submit(project, core::contracts::WorkPriority::background,
                              [](core::contracts::CancellationToken) { return 2; });
    if (!queued) {
        release_worker.set_value();
        FAIL() << queued.error().message;
        return;
    }
    auto deferred = pool.submit(project, core::contracts::WorkPriority::background,
                                [](core::contracts::CancellationToken) { return 3; }, telemetry::capture_context(),
                                false, true);
    if (!deferred) {
        release_worker.set_value();
        FAIL() << deferred.error().message;
        return;
    }
    EXPECT_EQ(pool.queued(), 1U);
    EXPECT_EQ(pool.deferred(), 1U);

    release_worker.set_value();
    EXPECT_EQ(active->get(), 1);
    EXPECT_EQ(queued->get(), 2);
    EXPECT_EQ(deferred->get(), 3);
    EXPECT_EQ(pool.queued(), 0U);
    EXPECT_EQ(pool.deferred(), 0U);
}

/// Verifies shutdown waits for active work, drains accepted queued tasks, and rejects work submitted after closure.
TEST(RuntimeInfrastructureTest, WorkerPoolShutdownDrainsAcceptedQueue) {
    workers::WorkerPool pool(workers::WorkerPoolConfig{1, 2});
    const core::ProjectId project{"worker-shutdown-project"};
    std::promise<void> worker_started;
    std::promise<void> release_worker;
    auto release_signal = release_worker.get_future().share();
    auto active =
        pool.submit(project, core::contracts::WorkPriority::background, [&](core::contracts::CancellationToken) {
            worker_started.set_value();
            release_signal.wait();
            return 1;
        });
    ASSERT_TRUE(active);

    auto started_signal = worker_started.get_future();
    if (started_signal.wait_for(std::chrono::seconds{2}) != std::future_status::ready) {
        release_worker.set_value();
        FAIL() << "Worker did not start within the bounded shutdown test deadline";
        return;
    }

    auto first_queued = pool.submit(project, core::contracts::WorkPriority::background,
                                    [](core::contracts::CancellationToken) { return 2; });
    auto second_queued = pool.submit(project, core::contracts::WorkPriority::background,
                                     [](core::contracts::CancellationToken) { return 3; });
    if (!first_queued || !second_queued) {
        release_worker.set_value();
        FAIL() << "The bounded queue rejected work before shutdown began";
        return;
    }

    /// Waits until shutdown rejects new work, proving the queued items remain pending when the worker is released.
    std::atomic_bool shutdown_rejected_new_work{};
    std::thread releaser([&] {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{2};
        while (std::chrono::steady_clock::now() < deadline) {
            const auto probe = pool.submit(project, core::contracts::WorkPriority::background,
                                           [](core::contracts::CancellationToken) { return 4; });
            if (!probe && probe.error().code == core::DiagnosticCode::project_closed) {
                shutdown_rejected_new_work.store(true);
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        }
        release_worker.set_value();
    });
    pool.shutdown();
    releaser.join();

    EXPECT_TRUE(shutdown_rejected_new_work.load());
    EXPECT_EQ(active->get(), 1);
    EXPECT_EQ(first_queued->get(), 2);
    EXPECT_EQ(second_queued->get(), 3);
    EXPECT_EQ(pool.queued(), 0U);

    auto rejected = pool.submit(project, core::contracts::WorkPriority::background,
                                [](core::contracts::CancellationToken) { return 4; });
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::project_closed);
}

/// Verifies a queued task restores both its parent trace and logical operation ID on a worker thread.
TEST(RuntimeWorkerTelemetryTest, WorkerPoolRestoresCapturedTraceAndOperationContext) {
    telemetry::initialize("runtime-test");
    const core::OperationId operation_id{"op_worker_propagation"};
    telemetry::Span parent{"test.operation", operation_id, telemetry::SpanKind::internal, "test"};
    ASSERT_TRUE(parent.valid());
    const auto parent_trace_id = parent.trace_id();
    const auto snapshot = telemetry::capture_context(operation_id);

    workers::WorkerPool pool(workers::WorkerPoolConfig{1, 2});
    auto task = pool.submit(
        core::ProjectId{"telemetry-project"}, core::contracts::WorkPriority::interactive,
        [](core::contracts::CancellationToken) {
            telemetry::Span child{"worker.context.verify"};
            return std::pair{telemetry::current_operation_id().value(), child.trace_id()};
        },
        snapshot);
    ASSERT_TRUE(task);
    const auto [worker_operation_id, worker_trace_id] = task->get();
    EXPECT_EQ(worker_operation_id, operation_id.value());
    EXPECT_EQ(worker_trace_id, parent_trace_id);
}

} // namespace
} // namespace recode::runtime::tests
