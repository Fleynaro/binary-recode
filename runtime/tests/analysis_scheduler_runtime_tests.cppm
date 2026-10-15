// Module purpose: Exercises analyzer read-set fingerprints, scheduler publication and failure contracts, registry validation, and trigger coalescing.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests.analysis_scheduler;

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
import recode.runtime.tests.fixed_result_analyzer;
import std;
namespace recode::runtime::tests {
namespace {

/// Builds a complete, stable project-model token for scheduler publication tests.
/// @param stable_key Unique partition identity used to derive a deterministic content fingerprint.
/// @return One complete partition read set suitable for a successful analyzer result.
[[nodiscard]] core::contracts::AnalyzerReadSet make_scheduler_test_read_set(std::string stable_key) {
    const auto content_fingerprint = core::sha256_digest_hex("scheduler-test-partition.v1:" + stable_key);
    core::contracts::AnalyzerReadSet read_set;
    read_set.partitions.push_back(core::contracts::AnalyzerPartitionRead{
        core::contracts::AnalyzerPartitionKind::project_model, std::move(stable_key), content_fingerprint, true});
    return read_set;
}

/// Runs one incomplete analyzer result and checks that its ordinary commands are discarded.
/// @param status Partial or budget-incomplete state to exercise at the scheduler boundary.
/// @param suffix Unique stable suffix used to identify this independent test execution.
void expect_incomplete_analyzer_output_discarded(core::contracts::AnalyzerCompletionStatus status, std::string suffix) {
    const core::Revision revision{7U};
    const auto stable_id = "test.scheduler.incomplete." + suffix;
    core::contracts::AnalyzerResult analyzer_result{revision};
    analyzer_result.completion_status = status;
    analyzer_result.commands.push_back(
        core::contracts::MutationCommand{"test.changed", "test.aggregate", suffix, "test.scheduler", "{}"});
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = stable_id;
    descriptor.scope = core::contracts::AnalysisScope::project;
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result))));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-incomplete-" + suffix};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-incomplete-operation-" + suffix}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_TRUE(report) << (report ? "" : report.error().message);
    ASSERT_EQ(report->executed_analyzers.size(), 1U);
    EXPECT_TRUE(report->commands.empty());
    ASSERT_EQ(report->diagnostics.size(), 1U);
    EXPECT_EQ(report->diagnostics.front().code, core::DiagnosticCode::resource_unavailable);
    workers->shutdown();
}

/// Verifies partial and budget-incomplete runs cannot publish incomplete analyzer results.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerDiscardsIncompleteResults) {
    expect_incomplete_analyzer_output_discarded(core::contracts::AnalyzerCompletionStatus::partial, "partial");
    expect_incomplete_analyzer_output_discarded(core::contracts::AnalyzerCompletionStatus::budget_incomplete, "budget");
}

/// Verifies read-set hashing is order-independent and rejects duplicate or incomplete partition declarations.
TEST(RuntimeInfrastructureTest, AnalyzerReadSetFingerprintIsCanonicalAndComplete) {
    auto first = make_scheduler_test_read_set("resource:one");
    auto second = make_scheduler_test_read_set("resource:two");
    core::contracts::AnalyzerReadSet forward;
    forward.partitions = {first.partitions.front(), second.partitions.front()};
    core::contracts::AnalyzerReadSet reversed;
    reversed.partitions = {second.partitions.front(), first.partitions.front()};
    const auto forward_fingerprint = core::contracts::analyzer_read_set_fingerprint(forward);
    const auto reversed_fingerprint = core::contracts::analyzer_read_set_fingerprint(reversed);
    ASSERT_TRUE(forward_fingerprint);
    ASSERT_TRUE(reversed_fingerprint);
    EXPECT_EQ(*forward_fingerprint, *reversed_fingerprint);

    reversed.partitions.front().content_fingerprint = core::sha256_digest_hex("changed-partition-content");
    const auto changed_fingerprint = core::contracts::analyzer_read_set_fingerprint(reversed);
    ASSERT_TRUE(changed_fingerprint);
    EXPECT_NE(*changed_fingerprint, *forward_fingerprint);

    forward.partitions.push_back(first.partitions.front());
    EXPECT_FALSE(core::contracts::analyzer_read_set_fingerprint(forward));
    forward.partitions.pop_back();
    forward.partitions.front().complete = false;
    EXPECT_FALSE(core::contracts::analyzer_read_set_fingerprint(forward));
}

/// Verifies a complete analyzer cannot expose ordinary mutations without declaring the partitions it read.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerRejectsOutputWithoutTypedReadSet) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{revision};
    analyzer_result.commands.push_back(
        core::contracts::MutationCommand{"test.changed", "test.aggregate", "one", "test.scheduler", "{}"});
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.missing-read-set";
    descriptor.scope = core::contracts::AnalysisScope::project;
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result))));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-missing-read-set-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-missing-read-set-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_EQ(report.error().message, "Analyzer output must declare at least one input partition");
    workers->shutdown();
}

/// Verifies the scheduler rejects results whose revision differs from the immutable input snapshot.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerRejectsStaleAnalyzerRevision) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{core::Revision{8U}};
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.stale";
    descriptor.scope = core::contracts::AnalysisScope::project;
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result))));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-stale-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-stale-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::conflict);
    workers->shutdown();
}

/// Verifies cancellation after an analyzer computes output prevents a successful scheduler report from escaping.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerDiscardsOutputWhenCancelled) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{revision};
    analyzer_result.input_read_set = make_scheduler_test_read_set("cancelled:one");
    analyzer_result.commands.push_back(
        core::contracts::MutationCommand{"test.changed", "test.aggregate", "cancelled", "test.scheduler", "{}"});
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.cancel";
    descriptor.scope = core::contracts::AnalysisScope::project;
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result), true)));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-cancel-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-cancel-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::cancelled);
    workers->shutdown();
}

/// Verifies an analyzer cannot bypass result validation by returning an empty task handle.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerRejectsInvalidTask) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{revision};
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.invalid-task";
    descriptor.scope = core::contracts::AnalysisScope::project;
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result), false, true)));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-invalid-task-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-invalid-task-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::invalid_argument);
    workers->shutdown();
}

/// Verifies an exception from the analyzer future becomes a stable scheduler error instead of escaping the runtime.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerContainsTaskException) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{revision};
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.task-exception";
    descriptor.scope = core::contracts::AnalysisScope::project;
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result), false, false, true)));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-task-exception-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-task-exception-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::unknown);
    EXPECT_EQ(report.error().message, "Analyzer task raised an exception");
    workers->shutdown();
}

/// Verifies a synchronous analyzer entry-point exception becomes a stable scheduler error.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerContainsAnalyzerException) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{revision};
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.analyzer-exception";
    descriptor.scope = core::contracts::AnalysisScope::project;
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(std::make_shared<FixedResultAnalyzer>(
        std::move(descriptor), std::move(analyzer_result), false, false, false, true)));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-analyzer-exception-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-analyzer-exception-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::unknown);
    EXPECT_EQ(report.error().message, "Analyzer threw before returning its task");
    workers->shutdown();
}

/// Verifies a later analyzer failure prevents earlier ordinary commands from escaping as a successful report.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerFailureDiscardsEarlierResults) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult first_result{revision};
    first_result.input_read_set = make_scheduler_test_read_set("first:publication");
    first_result.commands.push_back(
        core::contracts::MutationCommand{"test.changed", "test.aggregate", "first", "test.scheduler", "{}"});
    core::contracts::AnalyzerDescriptor first_descriptor;
    first_descriptor.stable_id = "test.scheduler.first";
    first_descriptor.priority = 0;
    first_descriptor.scope = core::contracts::AnalysisScope::project;
    core::contracts::AnalyzerDescriptor failing_descriptor;
    failing_descriptor.stable_id = "test.scheduler.failure";
    failing_descriptor.priority = 1;
    failing_descriptor.scope = core::contracts::AnalysisScope::project;
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(first_descriptor), std::move(first_result))));
    ASSERT_TRUE(registry->register_analyzer(std::make_shared<FixedResultAnalyzer>(
        std::move(failing_descriptor), core::Result<core::contracts::AnalyzerResult>{std::unexpected(core::Error::make(
                                           core::DiagnosticCode::io_failure, "test analyzer failure"))})));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-failure-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-failure-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::io_failure);
    workers->shutdown();
}

/// Verifies null, missing-ID, and duplicate registrations fail while a valid graph remains ordered.
TEST(RuntimeInfrastructureTest, AnalyzerRegistryValidatesGraph) {
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    EXPECT_FALSE(registry->register_analyzer(nullptr));
    core::contracts::AnalyzerDescriptor missing_stable_id;
    const auto incomplete = registry->register_analyzer(std::make_shared<FixedResultAnalyzer>(
        std::move(missing_stable_id), core::contracts::AnalyzerResult{core::Revision{1U}}));
    ASSERT_FALSE(incomplete);
    EXPECT_EQ(incomplete.error().code, core::DiagnosticCode::invalid_argument);
    core::contracts::AnalyzerDescriptor duplicate_id;
    duplicate_id.stable_id = "test.registry.duplicate";
    ASSERT_TRUE(registry->register_analyzer(std::make_shared<FixedResultAnalyzer>(
        duplicate_id, core::contracts::AnalyzerResult{core::Revision{1U}})));
    const auto duplicate = registry->register_analyzer(std::make_shared<FixedResultAnalyzer>(
        std::move(duplicate_id), core::contracts::AnalyzerResult{core::Revision{1U}}));
    ASSERT_FALSE(duplicate);
    EXPECT_EQ(duplicate.error().code, core::DiagnosticCode::conflict);
    const auto ordered = registry->ordered();
    ASSERT_TRUE(ordered);
    ASSERT_EQ(ordered->size(), 1U);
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
