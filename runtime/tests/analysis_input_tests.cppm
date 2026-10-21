// Module purpose: This module verifies that the scheduler gives each analyzer an owned, fingerprinted view of only
// its declared complete project-model collections and derives reusable work identity from those exact inputs.
module;

#include <gtest/gtest.h>

export module recode.runtime.analysis_input_tests;

import recode.core;
import recode.runtime.analysis.registry;
import recode.runtime.analysis.scheduler;
import recode.runtime.projections.software_model;
import recode.runtime.workers.pool;
import recode.runtime.workers.task;
import std;

namespace recode::runtime::tests {
namespace {

/// Builds the core operation value while retaining cancellation only as a read-only view into runtime-owned state.
/// @param project Project identity associated with the analysis run.
/// @param revision Snapshot revision that the analyzer must not outlive.
/// @param operation_id Stable tracing identity assigned by the test caller.
/// @param control Optional runtime operation state used by tests that exercise cancellation.
/// @return Synchronous analyzer context with no worker or task ownership in the core contract.
[[nodiscard]] core::contracts::OperationContext make_analysis_operation_context(
    const core::ProjectId& project, core::Revision revision, std::string operation_id,
    std::shared_ptr<workers::OperationControl> control = {}) {
    core::contracts::CancellationQuery cancellation;
    if (control) {
        const auto token = control->cancellation();
        cancellation = core::contracts::CancellationQuery{[token] { return token.stop_requested(); }};
    }
    return core::contracts::OperationContext{
        .project = project,
        .read_revision = revision,
        .cancellation = std::move(cancellation),
        .operation_id = core::OperationId{std::move(operation_id)},
    };
}

/// Retains the observable input contract delivered to the analyzer during one scheduler invocation.
struct CapturedAnalyzerInput {
    /// Revision owned by the snapshot copied into the input.
    core::Revision revision;
    /// Scope selected from the registered analyzer descriptor.
    core::contracts::AnalysisScope scope{core::contracts::AnalysisScope::project};
    /// Number of complete declared partitions materialized by the scheduler.
    std::size_t partition_count{};
    /// Total changed-event count retained in the shared owned batch.
    std::size_t event_count{};
    /// Work identity derived from stable producer semantics and partition fingerprints.
    std::string work_key;
    /// Stable row totals exposed by complete collection input pages.
    std::vector<std::size_t> collection_counts;
    /// Whether the descriptor-aware overload received the input.
    bool descriptor_input_received{};
    /// Number of actual analyzer invocations, used to distinguish execution from cache reuse.
    std::size_t invocation_count{};
};

/// Returns a scheduler descriptor that reads the complete function and instruction collections.
[[nodiscard]] core::contracts::AnalyzerDescriptor make_collection_analyzer_descriptor() {
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.analyzer.input-contract";
    descriptor.display_name = "Analyzer Input Contract";
    descriptor.scope = core::contracts::AnalysisScope::project;
    descriptor.execution_class = core::contracts::ExecutionClass::read_only;
    descriptor.mutates_project = false;
    descriptor.triggers = {"InputContractChanged"};
    descriptor.semantic_version = "1";
    descriptor.reusable_read_only = true;
    descriptor.input_partitions = {
        {core::contracts::AnalyzerPartitionKind::project_model, "project-model-enumeration.v19:functions"},
        {core::contracts::AnalyzerPartitionKind::project_model, "project-model-enumeration.v112:instructions"}};
    return descriptor;
}

/// Captures `AnalyzerInput` to prove the scheduler materializes declared reads before invoking production code.
class InputContractAnalyzer final : public core::contracts::IAnalyzer {
public:
    /// Creates the test analyzer and its shared observation record.
    /// @param captured Shared record filled by the descriptor-aware scheduler call.
    explicit InputContractAnalyzer(std::shared_ptr<CapturedAnalyzerInput> captured) : captured_(std::move(captured)) {}

    /// Returns the stable collection dependencies registered for this test analyzer.
    /// @return Project-scoped descriptor requiring full function and instruction membership.
    [[nodiscard]] core::contracts::AnalyzerDescriptor descriptor() const override {
        return make_collection_analyzer_descriptor();
    }

    /// Rejects the legacy input route so the test detects any scheduler regression to snapshot-only dispatch.
    /// @param snapshot Legacy snapshot supplied by callers that have not migrated to AnalyzerInput.
    /// @param event_batch Legacy trigger events that would accompany the snapshot.
    /// @param context Operation context supplied by the runtime scheduler.
    /// @return Error because this test requires descriptor-aware dispatch.
    [[nodiscard]] core::Result<core::contracts::AnalyzerResult>
    analyze(const core::contracts::AnalysisSnapshot& snapshot, core::events::EventBatch event_batch,
            core::contracts::OperationContext context) override {
        static_cast<void>(snapshot);
        static_cast<void>(event_batch);
        static_cast<void>(context);
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "Scheduler bypassed the descriptor-aware analyzer input overload"));
    }

    /// Records the owned input slice and returns its captured partition set as the result dependency declaration.
    /// @param input Snapshot, scope, trigger batch, WorkKey, and materialized collection pages for this analyzer.
    /// @param context Parent operation supplied for cancellation and trace identity.
    /// @return Successful result that echoes the exact declared partition tokens.
    [[nodiscard]] core::Result<core::contracts::AnalyzerResult>
    analyze(const core::contracts::AnalyzerInput& input, core::contracts::OperationContext context) override {
        static_cast<void>(context);
        ++captured_->invocation_count;
        captured_->revision = input.snapshot.revision;
        captured_->scope = input.scope;
        captured_->partition_count = input.partitions.size();
        captured_->event_count = input.events ? input.events->events.size() : 0U;
        captured_->work_key = input.work_key;
        captured_->descriptor_input_received = true;
        for (const auto kind : {core::contracts::ProjectModelEnumerationKind::functions,
                                core::contracts::ProjectModelEnumerationKind::instructions}) {
            const auto count = input.project_model_collection_count(kind);
            if (count)
                captured_->collection_counts.push_back(*count);
        }
        core::contracts::AnalyzerResult result{input.snapshot.revision};
        for (const auto& partition : input.partitions)
            result.input_read_set.partitions.push_back(partition.read);
        return result;
    }

private:
    /// Shared destination for assertions after the scheduler finishes invoking the analyzer.
    std::shared_ptr<CapturedAnalyzerInput> captured_;
};

/// Holds identical pure work open so a second scheduler run can prove it joins the leader instead of dispatching twice.
class BlockingReusableAnalyzer final : public core::contracts::IAnalyzer {
public:
    /// Creates one pending result shared by any incorrect duplicate invocations in the regression test.
    BlockingReusableAnalyzer() : result_future_(completion_promise_.get_future().share()) {}

    /// Returns the complete, versioned input contract that allows only exact read-only work to coalesce.
    /// @return Project-scoped analyzer descriptor reading full function and instruction collections.
    [[nodiscard]] core::contracts::AnalyzerDescriptor descriptor() const override {
        return make_collection_analyzer_descriptor();
    }

    /// Rejects the legacy path so this test requires scheduler-owned AnalyzerInput materialization.
    /// @param snapshot Legacy project snapshot not accepted by this analyzer fixture.
    /// @param event_batch Legacy trigger batch not accepted by this analyzer fixture.
    /// @param context Operation context supplied by the runtime scheduler.
    /// @return Diagnostic identifying an incorrect scheduler dispatch path.
    [[nodiscard]] core::Result<core::contracts::AnalyzerResult>
    analyze(const core::contracts::AnalysisSnapshot& snapshot, core::events::EventBatch event_batch,
            core::contracts::OperationContext context) override {
        static_cast<void>(snapshot);
        static_cast<void>(event_batch);
        static_cast<void>(context);
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "Scheduler bypassed the descriptor-aware analyzer input overload"));
    }

    /// Records the leader's revision and waits synchronously for the shared test result.
    /// @param input Exact partitioned input used as the coalescing identity.
    /// @param context Caller operation supplied for cancellation and trace identity.
    /// @return Shared result completed by the coordinating test thread.
    [[nodiscard]] core::Result<core::contracts::AnalyzerResult>
    analyze(const core::contracts::AnalyzerInput& input, core::contracts::OperationContext context) override {
        static_cast<void>(context);
        {
            std::scoped_lock lock{start_mutex_};
            leader_revision_ = input.snapshot.revision;
            invocation_count_.fetch_add(1U, std::memory_order_release);
        }
        started_.notify_all();
        return result_future_.get();
    }

    /// Waits for the scheduler's one allowed leader invocation to reach the pending task.
    /// @param timeout Maximum time to wait before the test reports a stalled dispatch.
    /// @return True when at least one descriptor-aware invocation began before the timeout.
    template <class Rep, class Period>
    [[nodiscard]] bool wait_for_invocation(std::chrono::duration<Rep, Period> timeout) {
        std::unique_lock lock{start_mutex_};
        return started_.wait_for(lock, timeout, [this] { return invocation_count_.load(std::memory_order_acquire) > 0U; });
    }

    /// Returns the number of underlying analyzer invocations observed so far.
    /// @return Atomic count used to distinguish one shared leader from duplicate execution.
    [[nodiscard]] std::size_t invocation_count() const noexcept {
        return invocation_count_.load(std::memory_order_acquire);
    }

    /// Completes the pending leader with an empty successful result at its captured snapshot revision.
    void complete() {
        core::Revision revision;
        {
            std::scoped_lock lock{start_mutex_};
            revision = leader_revision_;
        }
        completion_promise_.set_value(core::contracts::AnalyzerResult{revision});
    }

    /// Resolves the shared leader task with an error so followers must reserve a fresh execution.
    void complete_failure() {
        completion_promise_.set_value(std::unexpected(
            core::Error::make(core::DiagnosticCode::resource_unavailable, "Controlled analyzer failure")));
    }

private:
    /// Promise owned by the test thread that completes the shared leader result once.
    std::promise<core::Result<core::contracts::AnalyzerResult>> completion_promise_;
    /// Shared future returned to the scheduler's single leader task.
    std::shared_future<core::Result<core::contracts::AnalyzerResult>> result_future_;
    /// Guards the captured revision and condition-variable predicate.
    std::mutex start_mutex_;
    /// Wakes the test when the underlying analyzer implementation starts.
    std::condition_variable started_;
    /// Revision copied from the leader's scheduler-owned snapshot.
    core::Revision leader_revision_;
    /// Number of calls to the actual analyzer implementation, excluding coalesced scheduler followers.
    std::atomic_size_t invocation_count_{};
};

/// Creates a committed-looking envelope so the projection can pin a changed function collection for the cache test.
/// @param draft Production event factory output containing the new function state.
/// @param sequence Monotonic projection revision assigned to this single-event fixture.
/// @param event_id Stable identity used by the projection idempotency guard.
/// @return Complete event envelope with the canonical payload checksum.
[[nodiscard]] core::events::EventEnvelope make_projection_test_envelope(core::events::EventDraft draft,
                                                                        std::uint64_t sequence,
                                                                        std::string event_id) {
    core::events::EventEnvelope event;
    event.event_id = core::EventId{std::move(event_id)};
    event.global_sequence = sequence;
    event.project = std::move(draft.project);
    event.aggregate_kind = std::move(draft.aggregate_kind);
    event.aggregate_id = std::move(draft.aggregate_id);
    event.event_type = std::move(draft.event_type);
    event.schema_version = draft.schema_version;
    event.created_at = sequence;
    event.correlation = std::move(draft.correlation);
    event.causation = std::move(draft.causation);
    event.source_service = std::move(draft.source_service);
    event.idempotency_key = std::move(draft.idempotency_key);
    event.payload_length = draft.payload.size();
    event.checksum = core::events::checksum(draft.payload);
    event.payload = std::move(draft.payload);
    return event;
}

/// Verifies descriptor partitions are pinned, paged, and represented in the analyzer's stable WorkKey.
TEST(AnalysisSchedulerInputContract, MaterializesAndReusesExactReadOnlyWorkKeys) {
    const core::ProjectId project{ "analysis-input-contract" };
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    const auto query = projection->pinned_snapshot();
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = project;
    snapshot.revision = query->current_revision();
    snapshot.query = query;

    auto captured = std::make_shared<CapturedAnalyzerInput>();
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(std::make_shared<InputContractAnalyzer>(captured)));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    auto context = make_analysis_operation_context(project, snapshot.revision, "input-contract-run");

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_TRUE(report) << (report ? "" : report.error().message);
    ASSERT_EQ(report->executed_analyzers.size(), 1U);
    EXPECT_TRUE(captured->descriptor_input_received);
    EXPECT_EQ(captured->revision, snapshot.revision);
    EXPECT_EQ(captured->scope, core::contracts::AnalysisScope::project);
    EXPECT_EQ(captured->partition_count, 2U);
    EXPECT_EQ(captured->event_count, 0U);
    ASSERT_EQ(captured->collection_counts.size(), 2U);
    EXPECT_EQ(captured->collection_counts[0], 0U);
    EXPECT_EQ(captured->collection_counts[1], 0U);
    const auto first_work_key = captured->work_key;
    EXPECT_TRUE(first_work_key.starts_with("analyzer-work-key-sha256-v2-"));
    EXPECT_EQ(captured->invocation_count, 1U);

    // The second identical call is safe to reuse because the descriptor opted in and the result had no output,
    // diagnostics, dynamic reads, or prerequisites beyond its exact declared complete collection slices.
    auto repeated_context = make_analysis_operation_context(project, snapshot.revision, "input-contract-repeat");
    const auto repeated = scheduler.run(snapshot, core::events::EventBatch{}, std::move(repeated_context));
    ASSERT_TRUE(repeated) << (repeated ? "" : repeated.error().message);
    EXPECT_EQ(repeated->reused_work_count, 1U);
    EXPECT_EQ(captured->invocation_count, 1U);

    // Trigger envelopes decide whether the analyzer runs but are not semantic inputs when complete partitions are declared.
    core::events::EventEnvelope trigger;
    trigger.project = project;
    trigger.event_id = core::EventId{"input-contract-new-trigger"};
    trigger.global_sequence = 1U;
    trigger.event_type = "InputContractChanged";
    core::events::EventBatch changed_events;
    changed_events.events.push_back(std::move(trigger));
    auto changed_context = make_analysis_operation_context(project, snapshot.revision, "input-contract-changed-event");
    const auto changed = scheduler.run(snapshot, changed_events, std::move(changed_context));
    ASSERT_TRUE(changed) << (changed ? "" : changed.error().message);
    EXPECT_EQ(changed->reused_work_count, 1U);
    EXPECT_EQ(captured->invocation_count, 1U);
    EXPECT_EQ(captured->work_key, first_work_key);

    // Adding a function changes the declared whole-collection token, invalidating the old completed work marker.
    const auto entry = core::Address{core::AddressSpaceId{"ram"}, 0x1000U};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"cache-input-function"}, entry};
    function.name = "cache_input_function";
    function.body.add(core::AddressRange{entry, core::Address{entry.space, 0x1004U}});
    function.analysis_status = "test";
    auto function_draft = core::events::function_state_changed(project, function,
                                                               core::CorrelationId{"cache-input-mutation"}, "test");
    auto function_event = make_projection_test_envelope(std::move(function_draft), 1U, "cache-input-function-event");
    ASSERT_TRUE(projection->apply_batch(std::span{&function_event, 1}));
    auto changed_query = projection->pinned_snapshot();
    auto changed_snapshot = snapshot;
    changed_snapshot.query = changed_query;
    changed_snapshot.revision = changed_query->current_revision();
    ASSERT_NE(changed_snapshot.revision, snapshot.revision);
    auto changed_model_context =
        make_analysis_operation_context(project, changed_snapshot.revision, "input-contract-changed-model");
    const auto changed_model = scheduler.run(changed_snapshot, changed_events, std::move(changed_model_context));
    ASSERT_TRUE(changed_model) << (changed_model ? "" : changed_model.error().message);
    EXPECT_EQ(changed_model->reused_work_count, 0U);
    EXPECT_EQ(captured->invocation_count, 2U);
    EXPECT_NE(captured->work_key, first_work_key);
    workers->shutdown();
}

/// Verifies concurrent schedulers share one pure read-only execution without coupling their cancellation controls.
TEST(AnalysisSchedulerInputContract, CoalescesConcurrentIdenticalReadOnlyWork) {
    const core::ProjectId project{"analysis-input-coalescing"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    const auto query = projection->pinned_snapshot();
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = project;
    snapshot.revision = query->current_revision();
    snapshot.query = query;

    auto analyzer = std::make_shared<BlockingReusableAnalyzer>();
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(analyzer));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    auto create_context = [&](std::string operation_id) {
        return make_analysis_operation_context(project, snapshot.revision, std::move(operation_id));
    };

    auto leader = std::async(std::launch::async, [&] {
        return scheduler.run(snapshot, core::events::EventBatch{}, create_context("coalescing-leader"));
    });
    const bool leader_started = analyzer->wait_for_invocation(std::chrono::seconds{5});
    if (!leader_started) {
        // Resolve the pending future before returning so destruction of the async task cannot block the test thread.
        analyzer->complete();
        static_cast<void>(leader.get());
        workers->shutdown();
        FAIL() << "The first scheduler run did not start its analyzer leader";
        return;
    }

    std::promise<void> follower_entered_promise;
    auto follower_entered = follower_entered_promise.get_future();
    auto follower = std::async(std::launch::async, [&] {
        follower_entered_promise.set_value();
        return scheduler.run(snapshot, core::events::EventBatch{}, create_context("coalescing-follower"));
    });
    const bool follower_started = follower_entered.wait_for(std::chrono::seconds{5}) == std::future_status::ready;
    if (follower_started) {
        // Let the follower reach WorkKey admission while the leader is still deliberately blocked.
        std::this_thread::sleep_for(std::chrono::milliseconds{100});
    }
    const auto invocations_before_release = analyzer->invocation_count();
    analyzer->complete();

    const auto leader_report = leader.get();
    const auto follower_report = follower.get();
    ASSERT_TRUE(leader_report) << (leader_report ? "" : leader_report.error().message);
    ASSERT_TRUE(follower_report) << (follower_report ? "" : follower_report.error().message);
    EXPECT_TRUE(follower_started);
    EXPECT_EQ(invocations_before_release, 1U);
    EXPECT_EQ(leader_report->coalesced_work_count + follower_report->coalesced_work_count, 1U);
    EXPECT_EQ(leader_report->reused_work_count + follower_report->reused_work_count, 0U);
    EXPECT_EQ(analyzer->invocation_count(), 1U);
    workers->shutdown();
}

/// Verifies a failed leader releases its WorkKey and a waiting caller retries instead of inheriting failure as a cache.
TEST(AnalysisSchedulerInputContract, RetriesAfterFailedInFlightReadOnlyWork) {
    const core::ProjectId project{"analysis-input-coalescing-failure"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    const auto query = projection->pinned_snapshot();
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = project;
    snapshot.revision = query->current_revision();
    snapshot.query = query;

    auto analyzer = std::make_shared<BlockingReusableAnalyzer>();
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(analyzer));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    auto create_context = [&](std::string operation_id) {
        return make_analysis_operation_context(project, snapshot.revision, std::move(operation_id));
    };

    auto leader = std::async(std::launch::async, [&] {
        return scheduler.run(snapshot, core::events::EventBatch{}, create_context("coalescing-failure-leader"));
    });
    const bool leader_started = analyzer->wait_for_invocation(std::chrono::seconds{5});
    if (!leader_started) {
        // Resolve the pending future before returning so destruction of the async task cannot block the test thread.
        analyzer->complete_failure();
        static_cast<void>(leader.get());
        workers->shutdown();
        FAIL() << "The first scheduler run did not start its analyzer leader";
        return;
    }

    std::promise<void> follower_entered_promise;
    auto follower_entered = follower_entered_promise.get_future();
    auto follower = std::async(std::launch::async, [&] {
        follower_entered_promise.set_value();
        return scheduler.run(snapshot, core::events::EventBatch{}, create_context("coalescing-failure-follower"));
    });
    const bool follower_started = follower_entered.wait_for(std::chrono::seconds{5}) == std::future_status::ready;
    if (follower_started) {
        // Confirm the follower joined the active key before making the leader fail.
        std::this_thread::sleep_for(std::chrono::milliseconds{100});
    }
    const auto invocations_before_failure = analyzer->invocation_count();
    analyzer->complete_failure();

    const auto leader_report = leader.get();
    const auto follower_report = follower.get();
    EXPECT_TRUE(follower_started);
    EXPECT_EQ(invocations_before_failure, 1U);
    ASSERT_FALSE(leader_report);
    ASSERT_FALSE(follower_report);
    EXPECT_EQ(leader_report.error().code, core::DiagnosticCode::resource_unavailable);
    EXPECT_EQ(follower_report.error().code, core::DiagnosticCode::resource_unavailable);
    EXPECT_EQ(analyzer->invocation_count(), 2U);
    workers->shutdown();
}

/// Verifies cancelling one follower exits its wait promptly while leaving the independent leader execution alive.
TEST(AnalysisSchedulerInputContract, CancellingCoalescedFollowerDoesNotCancelLeader) {
    const core::ProjectId project{"analysis-input-coalescing-cancel"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    const auto query = projection->pinned_snapshot();
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = project;
    snapshot.revision = query->current_revision();
    snapshot.query = query;

    auto analyzer = std::make_shared<BlockingReusableAnalyzer>();
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(analyzer));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    auto leader_operation = std::make_shared<workers::OperationControl>();
    auto leader_context = make_analysis_operation_context(project, snapshot.revision,
                                                          "coalescing-cancel-leader", leader_operation);
    auto leader = std::async(std::launch::async, [&] {
        return scheduler.run(snapshot, core::events::EventBatch{}, leader_context);
    });
    const bool leader_started = analyzer->wait_for_invocation(std::chrono::seconds{5});
    if (!leader_started) {
        // Resolve the pending future before returning so destruction of the async task cannot block the test thread.
        analyzer->complete();
        static_cast<void>(leader.get());
        workers->shutdown();
        FAIL() << "The first scheduler run did not start its analyzer leader";
        return;
    }

    auto follower_operation = std::make_shared<workers::OperationControl>();
    auto follower_context = make_analysis_operation_context(project, snapshot.revision,
                                                            "coalescing-cancel-follower", follower_operation);
    std::promise<void> follower_entered_promise;
    auto follower_entered = follower_entered_promise.get_future();
    auto follower = std::async(std::launch::async, [&] {
        follower_entered_promise.set_value();
        return scheduler.run(snapshot, core::events::EventBatch{}, follower_context);
    });
    const bool follower_started = follower_entered.wait_for(std::chrono::seconds{5}) == std::future_status::ready;
    if (follower_started) {
        // Ensure the follower waits on the leader before its own cancellation is requested.
        std::this_thread::sleep_for(std::chrono::milliseconds{100});
    }
    const auto invocations_before_cancel = analyzer->invocation_count();
    follower_operation->request_cancel();
    const bool follower_cancelled_before_leader = follower.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    analyzer->complete();

    const auto leader_report = leader.get();
    const auto follower_report = follower.get();
    ASSERT_TRUE(leader_report) << (leader_report ? "" : leader_report.error().message);
    EXPECT_TRUE(follower_started);
    EXPECT_TRUE(follower_cancelled_before_leader);
    EXPECT_EQ(invocations_before_cancel, 1U);
    ASSERT_FALSE(follower_report);
    EXPECT_EQ(follower_report.error().code, core::DiagnosticCode::cancelled);
    EXPECT_EQ(analyzer->invocation_count(), 1U);
    workers->shutdown();
}

} // namespace
} // namespace recode::runtime::tests
