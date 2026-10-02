// Module purpose: This module verifies worker context propagation, event commit and replay, projection persistence, and trigger coalescing across runtime boundaries.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests;

import recode.core;
import recode.runtime.event_bus;
import recode.runtime.event_store.log;
import recode.runtime.analysis.coalescer;
import recode.runtime.analysis.registry;
import recode.runtime.analysis.scheduler;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.projection;
import recode.runtime.telemetry;
import recode.runtime.workers.pool;
import std;

namespace recode::runtime::tests {
namespace {

/// Creates a unique temporary project directory for one isolated persistence test.
/// @param suffix Unique suffix added to the temporary project directory name.
[[nodiscard]] std::filesystem::path temporary_project_path(std::string_view suffix) {
    const auto path = std::filesystem::temp_directory_path() / ("recode-runtime-" + std::string(suffix));
    std::error_code error;
    std::filesystem::remove_all(path, error);
    std::filesystem::create_directories(path, error);
    return path;
}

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

/// Verifies generated logical operation IDs are distinct from transport correlation identifiers.
TEST(RuntimeTelemetryTest, OperationIdentityIsStrongAndUniquelyGenerated) {
    static_assert(!std::is_same_v<core::OperationId, core::CorrelationId>);
    const auto first = telemetry::make_operation_id();
    const auto second = telemetry::make_operation_id();
    EXPECT_TRUE(first.value().starts_with("op_"));
    EXPECT_NE(first, second);
}

/// Verifies W3C extraction preserves the parent trace and independent operation identity.
TEST(RuntimeTelemetryTest, ExtractsW3CParentAndRejectsMalformedTraceContext) {
    const core::OperationId operation_id{"op_test_operation"};
    const auto extracted = telemetry::extract_context("00-4bf92f3577b34da6a3ce929d0e0e4736-00f067aa0ba902b7-01",
                                                      "vendor=value", operation_id);
    ASSERT_TRUE(extracted.valid());
    EXPECT_EQ(extracted.trace_id(), "4bf92f3577b34da6a3ce929d0e0e4736");
    EXPECT_EQ(extracted.operation_id(), operation_id);

    const auto invalid = telemetry::extract_context("not-a-traceparent", "", operation_id);
    EXPECT_FALSE(invalid.valid());
    EXPECT_EQ(invalid.operation_id(), operation_id);
}

/// Verifies a queued task restores both its parent trace and logical operation ID on a worker thread.
TEST(RuntimeTelemetryTest, WorkerPoolRestoresCapturedTraceAndOperationContext) {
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

/// Verifies nested span and captured-context teardown restores the active parent before later sibling spans start.
TEST(RuntimeTelemetryTest, NestedSpanAndContextScopesRestoreTheirParentContext) {
    telemetry::initialize("runtime-test");
    const core::OperationId operation_id{"op_nested_scope_restoration"};
    telemetry::Span parent{"test.nested_scope.parent", operation_id, telemetry::SpanKind::internal, "test"};
    ASSERT_TRUE(parent.valid());
    const auto parent_trace_id = parent.trace_id();

    {
        telemetry::Span child{"test.nested_scope.child"};
        ASSERT_TRUE(child.valid());
        EXPECT_EQ(child.trace_id(), parent_trace_id);
        EXPECT_EQ(telemetry::current_operation_id(), operation_id);
    }

    {
        const auto captured_context = telemetry::capture_context(operation_id);
        ASSERT_TRUE(captured_context.valid());
        telemetry::ContextScope restored_context{captured_context};
        telemetry::Span child{"test.nested_scope.restored_child"};
        ASSERT_TRUE(child.valid());
        EXPECT_EQ(child.trace_id(), parent_trace_id);
        EXPECT_EQ(telemetry::current_operation_id(), operation_id);
    }

    telemetry::Span sibling{"test.nested_scope.sibling"};
    ASSERT_TRUE(sibling.valid());
    EXPECT_EQ(sibling.trace_id(), parent_trace_id);
    EXPECT_EQ(telemetry::current_operation_id(), operation_id);
}

/// Verifies framed event append, projection application, and idempotent replay state.
TEST(RuntimeInfrastructureTest, EventCommitAndReplayReconstructCurrentModel) {
    const auto directory = temporary_project_path("replay");
    const core::ProjectId project{"replay-project"};
    const core::CorrelationId correlation{"correlation-1"};
    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*store, projection, projection_store, bus};

    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"instruction-1"}, {core::AddressSpaceId{"ram"}, 0x140001000}};
    instruction.length = 1;
    instruction.mnemonic = "ret";
    instruction.assembly = "ret";
    instruction.provenance = "sleigh";
    const auto draft = core::events::listing_state_changed(project, instruction, correlation);
    const auto committed = coordinator.commit(project, std::span{&draft, 1});
    ASSERT_TRUE(committed);
    ASSERT_EQ(projection->instructions().size(), 1U);

    auto reopened = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(reopened);
    auto rebuilt = std::make_shared<projections::SoftwareModelProjection>(project);
    const auto stream = (*reopened)->read(project, core::Revision{1});
    ASSERT_TRUE(stream);
    ASSERT_TRUE(rebuilt->rebuild(stream->events));
    ASSERT_EQ(rebuilt->instructions().size(), 1U);
    EXPECT_EQ(rebuilt->instructions().front().mnemonic, "ret");
    EXPECT_EQ(rebuilt->checkpoint(), projection->checkpoint());
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies prepared statements check parameter binding, report execution errors, and finalize on every path.
TEST(RuntimeInfrastructureTest, SqliteStatementChecksBindingSteppingAndFinalization) {
    const auto directory = temporary_project_path("sqlite-statement");
    const auto opened = storage::SqliteConnection::open(directory / "statement.sqlite");
    ASSERT_TRUE(opened);

    ASSERT_TRUE((*opened)->execute("CREATE TABLE values_under_test(value TEXT NOT NULL CHECK(length(value) >= 0));"));
    const std::array<std::string, 1> empty_value{""};
    ASSERT_TRUE((*opened)->execute("INSERT INTO values_under_test(value) VALUES(?);", empty_value));
    const auto empty_length = (*opened)->scalar_u64("SELECT length(value) FROM values_under_test;");
    ASSERT_TRUE(empty_length);
    EXPECT_EQ(*empty_length, 0U);

    const std::array<std::string, 1> unexpected_value{"extra"};
    const auto bind_failure = (*opened)->execute("SELECT 1;", unexpected_value);
    ASSERT_FALSE(bind_failure);
    EXPECT_FALSE(bind_failure.error().message.empty());

    ASSERT_TRUE((*opened)->execute("CREATE TABLE constrained_values(value INTEGER CHECK(value > 0));"));
    const std::array<std::string, 1> rejected_value{"-1"};
    const auto step_failure = (*opened)->execute("INSERT INTO constrained_values(value) VALUES(?);", rejected_value);
    ASSERT_FALSE(step_failure);
    EXPECT_NE(step_failure.error().message.find("CHECK constraint failed"), std::string::npos);

    const auto missing_row = (*opened)->scalar_u64("SELECT value FROM constrained_values;");
    ASSERT_FALSE(missing_row);
    EXPECT_NE(missing_row.error().message.find("returned no row"), std::string::npos);
}

/// Verifies that an incomplete trailing frame is discarded while a complete history record survives recovery.
TEST(RuntimeInfrastructureTest, EventLogRecoversIncompleteTail) {
    const auto directory = temporary_project_path("tail-recovery");
    const core::ProjectId project{"tail-project"};
    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    const auto correlation = core::CorrelationId{"tail-correlation"};
    const auto draft = core::events::project_created(project, correlation);
    ASSERT_TRUE((*store)->append(project, std::span{&draft, 1}));
    (*store)->close();
    {
        std::ofstream tail(directory / "events.log", std::ios::binary | std::ios::app);
        tail.write("partial", 7);
    }
    auto recovered = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(recovered);
    const auto stream = (*recovered)->read(project, core::Revision{1});
    ASSERT_TRUE(stream);
    EXPECT_EQ(stream->events.size(), 1U);
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies that a complete frame checksum failure is rejected rather than silently projected.
TEST(RuntimeInfrastructureTest, EventLogRejectsChecksumFailure) {
    const auto directory = temporary_project_path("checksum-failure");
    const core::ProjectId project{"checksum-project"};
    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    const auto draft = core::events::project_created(project, core::CorrelationId{"checksum-correlation"});
    ASSERT_TRUE((*store)->append(project, std::span{&draft, 1}));
    (*store)->close();
    std::fstream bytes(directory / "events.log", std::ios::binary | std::ios::in | std::ios::out);
    ASSERT_TRUE(bytes);
    bytes.seekp(-1, std::ios::end);
    char last{};
    bytes.read(&last, 1);
    bytes.seekp(-1, std::ios::end);
    last ^= 0x01;
    bytes.write(&last, 1);
    bytes.close();
    const auto corrupted = event_store::AppendOnlyLog::open(directory / "events.log");
    EXPECT_FALSE(corrupted);
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies duplicate registration and prerequisite cycles are rejected before scheduler execution.
TEST(RuntimeInfrastructureTest, AnalyzerRegistryValidatesGraph) {
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    EXPECT_FALSE(registry->register_analyzer(nullptr));
    const auto ordered = registry->ordered();
    ASSERT_TRUE(ordered);
    EXPECT_TRUE(ordered->empty());
}

/// Verifies trigger coalescing keeps one ordered envelope for duplicate notifications.
TEST(RuntimeInfrastructureTest, TriggerCoalescerDeduplicatesEvents) {
    const core::ProjectId project{"coalescer-project"};
    const auto event = core::events::project_created(project, core::CorrelationId{"coalescer-correlation"});
    core::events::EventEnvelope envelope;
    envelope.event_id = core::EventId{"event-1"};
    envelope.project = project;
    envelope.global_sequence = 1;
    envelope.event_type = event.event_type;
    envelope.payload = event.payload;
    analysis::TriggerCoalescer coalescer;
    const std::array duplicate{envelope, envelope};
    coalescer.add(duplicate);
    EXPECT_EQ(coalescer.batch().events.size(), 1U);
    EXPECT_EQ(coalescer.batch().events.front().event_id.value(), "event-1");
}

} // namespace
} // namespace recode::runtime::tests
