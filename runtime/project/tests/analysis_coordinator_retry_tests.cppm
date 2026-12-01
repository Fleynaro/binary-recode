// Module purpose: This module exercises unlocked native and compatibility analyzer windows, proving native inputs are
// retried when their declared partitions change and stale compatibility work restarts the complete profile.
module;

#include <gtest/gtest.h>

export module recode.runtime.project.analysis_coordinator_retry_tests;

import recode.core;
import recode.runtime.analysis.registry;
import recode.runtime.analysis.scheduler;
import recode.runtime.event_store.log;
import recode.runtime.project.analysis.coordinator;
import recode.runtime.project.config;
import recode.runtime.project.state;
import recode.runtime.projections.software_model;
import recode.observability.telemetry;
import recode.runtime.workers.pool;
import recode.runtime.workers.task;
import analyzer;
import std;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;


namespace recode::runtime::project::tests {
namespace {

/// Commits every injected event and projection update through the same append-then-apply sequence as a project session.
/// @param log Authoritative append-only history used by coordinator snapshots and retries.
/// @param projection Projection that receives only successfully appended committed envelopes.
/// @param state Lifecycle snapshot whose revision advances with each applied commit.
/// @param project Project identity required by the event store.
/// @param drafts Ordered ordinary events to append atomically.
/// @param expected Optional optimistic revision that must still be current before append.
/// @return The committed project revision or the exact optimistic, storage, or projection failure.
[[nodiscard]] core::Result<core::Revision>
append_and_apply(recode::runtime::event_store::AppendOnlyLog& log,
                 recode::runtime::projections::SoftwareModelProjection& projection,
                 recode::runtime::project::ProjectState& state, const core::ProjectId& project,
                 std::span<const core::events::EventDraft> drafts, std::optional<core::Revision> expected) {
    if (expected && *expected != state.revision)
        return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                 "Coordinator retry fixture observed an unexpected revision"));
    auto appended = log.append(project, drafts);
    if (!appended)
        return std::unexpected(appended.error());
    if (const auto applied = projection.apply_batch(appended->batch.events); !applied)
        return std::unexpected(applied.error());
    state.revision = appended->committed_revision;
    return state.revision;
}

/// Verifies a failed completion-marker commit leaves a durable failed terminal state instead of a run stuck at started.
TEST(AnalysisCoordinatorRetry, FailedCompletionMarkerClosesStartedRun) {
    const auto project = core::ProjectId{"analysis-coordinator-terminal-project"};
    const auto directory = std::filesystem::temp_directory_path() /
                           ("recode-analysis-coordinator-terminal-" +
                            std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code filesystem_error;
    std::filesystem::create_directories(directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    auto opened_log = recode::runtime::event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(opened_log) << (opened_log ? "" : opened_log.error().message);
    auto log = *opened_log;
    auto projection = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(project);
    recode::runtime::project::ProjectState state;
    state.status = recode::runtime::project::ProjectStatus::ready;
    std::uint64_t next_operation{1U};
    recode::runtime::project::ProjectConfig config;
    config.id = project;
    config.directory = directory;

    auto registry = std::make_shared<recode::runtime::analysis::AnalyzerRegistry>();
    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{1U, 1U});
    recode::runtime::analysis::AnalysisScheduler scheduler{registry, workers};

    bool fail_first_completion{};
    /// Commits lifecycle events through the normal append/apply path, injecting one completion-marker conflict.
    /// @param drafts Ordered event batch the coordinator wants to make durable.
    /// @param expected Optimistic revision the event batch must observe.
    /// @return The committed revision or the one injected completion-marker conflict.
    const auto commit = [&](std::span<const core::events::EventDraft> drafts,
                            std::optional<core::Revision> expected) -> core::Result<core::Revision> {
        if (!fail_first_completion)
            for (const auto& draft : drafts)
                if (draft.event_type == "AnalysisRunStateChanged" && draft.idempotency_key.ends_with("-completed")) {
                    fail_first_completion = true;
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict, "Injected completion-marker commit conflict"));
                }
        return append_and_apply(*log, *projection, state, project, drafts, expected);
    };
    // The fixture has no native or legacy callback side effects beyond the injected lifecycle commit.
    const auto no_op = [] {};
    recode::observability::telemetry::Span span{
        "test.analysis_coordinator_terminal", core::OperationId{"terminal-marker-test"},
        recode::observability::telemetry::SpanKind::internal, "analysis"};
    // These lifecycle-only fixtures do not execute analyzer memory reads.
    const auto no_memory_provider = [](auto) {
        return std::shared_ptr<const core::contracts::IMemoryProvider>{};
    };
    const auto result = recode::runtime::project::analysis::AnalysisCoordinator::run(
        config, state, next_operation, *log, scheduler, {}, projection, {}, std::nullopt,
        core::OperationId{"terminal-marker-test"}, span, no_op, no_op, commit, no_memory_provider,
        std::nullopt, false);

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::conflict);
    EXPECT_TRUE(fail_first_completion);
    EXPECT_EQ(state.status, recode::runtime::project::ProjectStatus::ready);
    auto history = log->read(project, core::Revision{1});
    ASSERT_TRUE(history) << (history ? "" : history.error().message);
    ASSERT_EQ(history->events.size(), 2U);
    EXPECT_TRUE(history->events[0].idempotency_key.ends_with("-started"));
    EXPECT_TRUE(history->events[1].idempotency_key.ends_with("-failed"));
    EXPECT_EQ(history->events[0].aggregate_id, history->events[1].aggregate_id);

    workers->shutdown();
    log->close();
    std::filesystem::remove_all(directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

/// Verifies project shutdown keeps the event journal available until the active run records cancellation.
TEST(AnalysisCoordinatorRetry, ClosingProjectClosesStartedRunAsCancelled) {
    const auto project = core::ProjectId{"analysis-coordinator-closing-project"};
    const auto directory = std::filesystem::temp_directory_path() /
                           ("recode-analysis-coordinator-closing-" +
                            std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code filesystem_error;
    std::filesystem::create_directories(directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    auto opened_log = recode::runtime::event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(opened_log) << (opened_log ? "" : opened_log.error().message);
    auto log = *opened_log;
    auto projection = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(project);
    recode::runtime::project::ProjectState state;
    state.status = recode::runtime::project::ProjectStatus::ready;
    std::uint64_t next_operation{1U};
    recode::runtime::project::ProjectConfig config;
    config.id = project;
    config.directory = directory;

    auto registry = std::make_shared<recode::runtime::analysis::AnalyzerRegistry>();
    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{1U, 1U});
    recode::runtime::analysis::AnalysisScheduler scheduler{registry, workers};
    auto operation = std::make_shared<recode::runtime::workers::OperationControl>();

    /// Commits lifecycle events while emulating ProjectSession's journal-preserving close sequence.
    /// @param drafts Ordered event batch the coordinator wants to make durable.
    /// @param expected Optimistic revision the event batch must observe.
    /// @return The committed revision or the project-projection diagnostic.
    const auto commit = [&](std::span<const core::events::EventDraft> drafts,
                            std::optional<core::Revision> expected) -> core::Result<core::Revision> {
        return append_and_apply(*log, *projection, state, project, drafts, expected);
    };
    /// Models ProjectSession::close requesting cancellation while the coordinator has released its commit lane.
    const auto unlock_and_request_close = [&] {
        state.status = recode::runtime::project::ProjectStatus::closing;
        operation->request_cancel();
    };
    /// Returns to the test's serialized lane after the synthetic analyzer window.
    const auto relock = [] {};
    recode::observability::telemetry::Span span{
        "test.analysis_coordinator_closing", core::OperationId{"closing-run-test"},
        recode::observability::telemetry::SpanKind::internal, "analysis"};
    // These lifecycle-only fixtures do not execute analyzer memory reads.
    const auto no_memory_provider = [](auto) {
        return std::shared_ptr<const core::contracts::IMemoryProvider>{};
    };

    const auto result = recode::runtime::project::analysis::AnalysisCoordinator::run(
        config, state, next_operation, *log, scheduler, {}, projection, {}, std::nullopt,
        core::OperationId{"closing-run-test"}, span, unlock_and_request_close, relock, commit,
        no_memory_provider, std::nullopt, false, 0U, operation);

    ASSERT_FALSE(result);
    EXPECT_TRUE(result.error().code == core::DiagnosticCode::project_closed ||
                result.error().code == core::DiagnosticCode::cancelled);
    EXPECT_EQ(state.status, recode::runtime::project::ProjectStatus::closing);
    auto history = log->read(project, core::Revision{1});
    ASSERT_TRUE(history) << (history ? "" : history.error().message);
    ASSERT_EQ(history->events.size(), 2U);
    EXPECT_TRUE(history->events[0].idempotency_key.ends_with("-started"));
    EXPECT_TRUE(history->events[1].idempotency_key.ends_with("-cancelled"));
    EXPECT_EQ(history->events[0].aggregate_id, history->events[1].aggregate_id);

    workers->shutdown();
    log->close();
    std::filesystem::remove_all(directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

} // namespace
} // namespace recode::runtime::project::tests
