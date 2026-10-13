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
import analyzer;
import std;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;


namespace recode::runtime::project::tests {
namespace {

/// Records each complete function count observed while coordinator retries refresh their pinned query.
struct RetryObservation {
    /// Collection totals read by each scheduled analyzer invocation, in execution order.
    std::vector<std::size_t> function_counts;
    /// Stable output identity whose publication proves that the scheduler result crossed the coordinator commit lane.
    core::HypothesisId published_hypothesis;
};

/// Reads the complete project function collection and emits one typed producer replacement for currentness checks.
class RetryInputAnalyzer final : public core::contracts::IAnalyzer {
public:
    /// Creates the test analyzer that records the function collection visible to each attempt.
    /// @param observation Shared test observation populated once per actual analyzer invocation.
    explicit RetryInputAnalyzer(std::shared_ptr<RetryObservation> observation) : observation_(std::move(observation)) {}

    /// Declares the complete function collection that controls the producer's completed output set.
    /// @return Project-scoped descriptor triggered by both coordinator markers and concurrent function writes.
    [[nodiscard]] core::contracts::AnalyzerDescriptor descriptor() const override {
        core::contracts::AnalyzerDescriptor descriptor;
        descriptor.stable_id = "test.analysis-coordinator-retry";
        descriptor.display_name = "Analysis Coordinator Retry Fixture";
        descriptor.producer_namespace = "test.analysis-coordinator-retry";
        descriptor.producer_version = "1";
        descriptor.triggers = {"AnalysisRunStateChanged", "FunctionStateChanged"};
        descriptor.execution_class = core::contracts::ExecutionClass::read_only;
        descriptor.mutates_project = false;
        descriptor.input_partitions = {
            {core::contracts::AnalyzerPartitionKind::project_model, "project-model-enumeration.v19:functions"}};
        return descriptor;
    }

    /// Rejects snapshot-only dispatch because the retry contract requires the scheduler's owned partition slice.
    /// @param snapshot Legacy snapshot path that cannot prove the declared input was materialized.
    /// @param event_batch Trigger batch supplied to the obsolete analyzer overload.
    /// @param context Caller operation whose control handle remains attached to the task.
    /// @return Ready diagnostic task indicating that the descriptor-aware contract was bypassed.
    [[nodiscard]] core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>
    analyze(const core::contracts::AnalysisSnapshot& snapshot, core::events::EventBatch event_batch,
            core::contracts::OperationContext context) override {
        static_cast<void>(snapshot);
        static_cast<void>(event_batch);
        return ready_task(std::unexpected(core::Error::make(
                              core::DiagnosticCode::invalid_argument,
                              "Coordinator retry fixture requires materialized AnalyzerInput")),
                          std::move(context.operation));
    }

    /// Returns one completed producer set whose read set lets the coordinator detect function-membership changes.
    /// @param input Snapshot, trigger batch, scope, and bounded declared collection pages for this attempt.
    /// @param context Operation context whose cancellation governs this analyzer invocation.
    /// @return Complete result pinned to the input revision with its exact function-collection dependency.
    [[nodiscard]] core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>
    analyze(const core::contracts::AnalyzerInput& input, core::contracts::OperationContext context) override {
        if (context.cancellation.stop_requested())
            return ready_task(std::unexpected(core::Error::make(
                                  core::DiagnosticCode::cancelled, "Coordinator retry fixture was cancelled")),
                              std::move(context.operation));
        const auto count =
            input.project_model_collection_count(core::contracts::ProjectModelEnumerationKind::functions);
        if (!count)
            return ready_task(std::unexpected(core::Error::make(
                                  core::DiagnosticCode::invalid_argument,
                                  "Coordinator retry fixture did not receive its declared function collection")),
                              std::move(context.operation));
        observation_->function_counts.push_back(*count);
        core::contracts::AnalyzerResult result{input.snapshot.revision};
        for (const auto& partition : input.partitions)
            result.input_read_set.partitions.push_back(partition.read);
        const auto read_set_fingerprint = core::contracts::analyzer_read_set_fingerprint(result.input_read_set);
        if (!read_set_fingerprint)
            return ready_task(std::unexpected(read_set_fingerprint.error()), std::move(context.operation));
        const auto scope = core::ScopeRef{"analysis-coordinator-retry"};
        const auto record = core::HypothesisRecord::create(core::HypothesisIdentity{
            "CoordinatorRetryHypothesis.v1", core::SubjectRef{"analysis-coordinator-retry"},
            "completed-output", scope, {}});
        observation_->published_hypothesis = record.id;
        const auto derivation = core::DerivationRecord::create(record.id, "coordinator-retry-producer.v1", {}, scope);
        const auto activation = core::SupportActivationId{
            "test.analysis-coordinator-retry:activation:v1:" + core::hypothesis_digest_hex(derivation.id.value())};
        result.hypothesis_events.emplace_back(record);
        result.hypothesis_events.emplace_back(derivation);
        result.hypothesis_events.emplace_back(core::events::HypothesisProducerPublicationSet{
            "test.analysis-coordinator-retry", "1", scope, *read_set_fingerprint, {{derivation.id, activation}}});
        return ready_task(std::move(result), std::move(context.operation));
    }

private:
    /// Wraps one test result in the shared-future task shape consumed by the production scheduler.
    /// @param result Analyzer result or intentional fixture diagnostic to deliver immediately.
    /// @param operation Operation control observed by the scheduler after task completion.
    /// @return Ready task retaining the caller's operation handle.
    [[nodiscard]] static core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>
    ready_task(core::Result<core::contracts::AnalyzerResult> result,
               std::shared_ptr<core::contracts::OperationControl> operation) {
        auto promise = std::make_shared<std::promise<core::Result<core::contracts::AnalyzerResult>>>();
        auto future = promise->get_future().share();
        promise->set_value(std::move(result));
        return core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>{std::move(future),
                                                                                    std::move(operation)};
    }

    /// Shared record that outlives the scheduler invocations for final scenario assertions.
    std::shared_ptr<RetryObservation> observation_;
};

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

/// Verifies typed producer publication survives native stale retry and a concurrent legacy-window commit restarts
/// native and compatibility analysis together before any result is published.
TEST(AnalysisCoordinatorRetry, RefreshesNativeInputsAndRestartsFullProfileAfterUnlockedProjectChanges) {
    const auto project = core::ProjectId{"analysis-coordinator-retry-project"};
    const auto directory = std::filesystem::temp_directory_path() / "recode-analysis-coordinator-retry";
    std::error_code filesystem_error;
    std::filesystem::remove_all(directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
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
    const auto fixture = std::filesystem::path{RECODE_HYPOTHESIS_F10_FIXTURE_PATH};
    config.primary_artifact = core::BinaryArtifact{core::ArtifactId{"retry-fixture"}, "retry-fixture.exe", "PE",
                                                   fixture.string(), 0U, "", "x86-64", true};
    config.sleigh_specification = std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "sleigh" /
                                  "specifications" / "x86-64.sla";
    ASSERT_TRUE(std::filesystem::exists(fixture));
    ASSERT_TRUE(std::filesystem::exists(config.sleigh_specification));

    auto registry = std::make_shared<recode::runtime::analysis::AnalyzerRegistry>();
    auto observation = std::make_shared<RetryObservation>();
    ASSERT_TRUE(registry->register_analyzer(std::make_shared<RetryInputAnalyzer>(observation)));
    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{1U, 1U});
    recode::runtime::analysis::AnalysisScheduler scheduler{registry, workers};

    const auto commit = [&](std::span<const core::events::EventDraft> drafts,
                            std::optional<core::Revision> expected) {
        return append_and_apply(*log, *projection, state, project, drafts, expected);
    };
    std::size_t publish_count{};
    const auto publish = [&](std::span<const core::events::EventDraft> ordinary,
                             std::span<const core::events::HypothesisEvent> hypotheses,
                             std::optional<core::Revision> expected,
                             const core::CorrelationId& correlation) -> core::Result<core::Revision> {
        std::vector<core::events::EventDraft> drafts{ordinary.begin(), ordinary.end()};
        for (const auto& event : hypotheses) {
            auto encoded = std::visit(
                [&](const auto& value) -> core::Result<core::events::EventDraft> {
                    using Event = std::remove_cvref_t<decltype(value)>;
                    if constexpr (std::is_same_v<Event, core::HypothesisRecord>)
                        return core::events::hypothesis_recorded(project, value, correlation, "retry-fixture");
                    else if constexpr (std::is_same_v<Event, core::DerivationRecord>)
                        return core::events::derivation_recorded(project, value, correlation, "retry-fixture");
                    else if constexpr (std::is_same_v<Event, core::events::HypothesisSupportActivation>)
                        return core::events::support_activated(project, value.derivation_id, value.activation_id,
                                                               correlation, "retry-fixture");
                    else if constexpr (std::is_same_v<Event, core::events::HypothesisSupportWithdrawal>)
                        return core::events::support_withdrawn(project, value.activation_id, correlation,
                                                               "retry-fixture");
                    else
                        return core::events::producer_publication_set_recorded(project, value, correlation,
                                                                               "retry-fixture");
                },
                event);
            if (!encoded)
                return std::unexpected(encoded.error());
            drafts.push_back(std::move(*encoded));
        }
        ++publish_count;
        return append_and_apply(*log, *projection, state, project, drafts, expected);
    };
    std::size_t unlock_count{};
    std::size_t relock_count{};
    // Each injected function models a real commit from another caller while analysis has released the session lane.
    const auto inject_function = [&](std::string id, std::string name, std::uint64_t entry_offset) {
        const auto entry = core::Address{core::AddressSpaceId{"ram"}, entry_offset};
        core::FunctionSnapshot injected;
        injected.key = core::FunctionKey{core::EntityId{std::move(id)}, entry};
        injected.name = std::move(name);
        injected.body.add(core::AddressRange{entry, core::Address{entry.space, entry.offset + 4U}});
        injected.analysis_status = "concurrent-test-write";
        const auto draft = core::events::function_state_changed(project, injected, core::CorrelationId{"retry-fixture"},
                                                                "retry-fixture");
        const auto committed = append_and_apply(*log, *projection, state, project, std::span{&draft, 1}, state.revision);
        ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);
    };
    const auto unlock_commit_lane = [&] {
        ++unlock_count;
        if (unlock_count == 1U)
            inject_function("concurrent-function", "concurrent_function", 0x1000U);
        else if (unlock_count == 5U)
            inject_function("legacy-concurrent-function", "legacy_concurrent_function", 0x1100U);
        else if (unlock_count == 9U)
            inject_function("legacy-retry-function-1", "legacy_retry_function_1", 0x1200U);
        else if (unlock_count == 11U)
            inject_function("legacy-retry-function-2", "legacy_retry_function_2", 0x1300U);
        else if (unlock_count == 13U)
            inject_function("legacy-retry-function-3", "legacy_retry_function_3", 0x1400U);
    };
    const auto relock_commit_lane = [&] { ++relock_count; };
    auto selected_options = recode::analyzer::AnalysisOptions{};
    recode::observability::telemetry::Span span{"test.analysis_coordinator_retry", core::OperationId{"retry-fixture-run"},
                                          recode::observability::telemetry::SpanKind::internal, "analysis"};
    const auto summary = recode::runtime::project::analysis::AnalysisCoordinator::run(
        config, state, next_operation, *log, scheduler, {}, projection, {}, {}, selected_options,
        core::OperationId{"retry-fixture-run"}, span, unlock_commit_lane, relock_commit_lane, commit, publish);
    ASSERT_TRUE(summary) << (summary ? "" : summary.error().message);

    EXPECT_EQ(unlock_count, 3U);
    EXPECT_EQ(relock_count, 3U);
    EXPECT_EQ(publish_count, 1U);
    ASSERT_EQ(observation->function_counts.size(), 2U);
    EXPECT_EQ(observation->function_counts[0], 0U);
    EXPECT_EQ(observation->function_counts[1], 1U);
    EXPECT_EQ(summary->read_revision.value, 2U);
    EXPECT_EQ(state.status, recode::runtime::project::ProjectStatus::ready);
    const auto published_view = projection->hypothesis_query();
    ASSERT_FALSE(observation->published_hypothesis.empty());
    EXPECT_TRUE(published_view->hypothesis(observation->published_hypothesis).has_value());
    const auto eligible_hypotheses = published_view->eligible_hypotheses();
    EXPECT_TRUE(std::ranges::find(eligible_hypotheses, observation->published_hypothesis) != eligible_hypotheses.end());
    EXPECT_EQ(published_view->producer_publication_activations("test.analysis-coordinator-retry",
                                                               core::ScopeRef{"analysis-coordinator-retry"})
                  .size(),
              1U);

    const auto revision_before_legacy_interference = state.revision;
    recode::observability::telemetry::Span second_span{
        "test.analysis_coordinator_retry", core::OperationId{"retry-fixture-run-2"},
        recode::observability::telemetry::SpanKind::internal, "analysis"};
    const auto retried_legacy_summary = recode::runtime::project::analysis::AnalysisCoordinator::run(
        config, state, next_operation, *log, scheduler, {}, projection, {}, {}, selected_options,
        core::OperationId{"retry-fixture-run-2"}, second_span, unlock_commit_lane, relock_commit_lane, commit, publish);
    ASSERT_TRUE(retried_legacy_summary) << (retried_legacy_summary ? "" : retried_legacy_summary.error().message);
    EXPECT_EQ(unlock_count, 7U);
    EXPECT_EQ(relock_count, 7U);
    EXPECT_EQ(publish_count, 2U);
    EXPECT_GT(state.revision.value, revision_before_legacy_interference.value);
    EXPECT_EQ(state.status, recode::runtime::project::ProjectStatus::ready);
    ASSERT_EQ(observation->function_counts.size(), 4U);
    EXPECT_EQ(observation->function_counts[2], 1U);
    EXPECT_EQ(observation->function_counts[3], 2U);

    // Repeated legacy-window mutations must stop at the retry budget without publishing any stale attempt.
    recode::observability::telemetry::Span churn_span{
        "test.analysis_coordinator_retry", core::OperationId{"retry-fixture-run-churn"},
        recode::observability::telemetry::SpanKind::internal, "analysis"};
    const auto churn_summary = recode::runtime::project::analysis::AnalysisCoordinator::run(
        config, state, next_operation, *log, scheduler, {}, projection, {}, {}, selected_options,
        core::OperationId{"retry-fixture-run-churn"}, churn_span, unlock_commit_lane, relock_commit_lane, commit,
        publish);
    ASSERT_FALSE(churn_summary);
    EXPECT_EQ(churn_summary.error().code, core::DiagnosticCode::conflict);
    EXPECT_EQ(unlock_count, 13U);
    EXPECT_EQ(relock_count, 13U);
    EXPECT_EQ(publish_count, 2U);
    EXPECT_EQ(state.status, recode::runtime::project::ProjectStatus::ready);

    // The newest successful set survives replay; later exhausted retries publish no replacement.
    auto recorded_history = log->read(project, core::Revision{1});
    ASSERT_TRUE(recorded_history) << (recorded_history ? "" : recorded_history.error().message);
    auto replayed_projection =
        std::make_shared<recode::runtime::projections::SoftwareModelProjection>(project);
    ASSERT_TRUE(replayed_projection->rebuild(recorded_history->events));
    const auto replayed_view = replayed_projection->hypothesis_query();
    EXPECT_TRUE(replayed_view->hypothesis(observation->published_hypothesis).has_value());
    EXPECT_EQ(replayed_view->producer_publication_activations("test.analysis-coordinator-retry",
                                                              core::ScopeRef{"analysis-coordinator-retry"})
                  .size(),
              1U);
    workers->shutdown();
    log->close();
    std::filesystem::remove_all(directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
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
    /// Commits the result batch; this no-analyzer fixture expects no hypothesis proposals.
    /// @param ordinary Ordinary result events to publish with a successful run.
    /// @param hypotheses Typed hypothesis events produced by native analyzers.
    /// @param expected Project revision that the result batch was built from.
    /// @param correlation Correlation identity shared by the analysis operation.
    /// @return The committed revision, or a diagnostic if the empty fixture unexpectedly proposes hypotheses.
    const auto publish = [&](std::span<const core::events::EventDraft> ordinary,
                             std::span<const core::events::HypothesisEvent> hypotheses,
                             std::optional<core::Revision> expected,
                             const core::CorrelationId& correlation) -> core::Result<core::Revision> {
        static_cast<void>(correlation);
        if (!hypotheses.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Terminal-state fixture unexpectedly received native hypothesis output"));
        return append_and_apply(*log, *projection, state, project, ordinary, expected);
    };
    // The fixture has no native or legacy callback side effects beyond the injected lifecycle commit.
    const auto no_op = [] {};
    recode::observability::telemetry::Span span{
        "test.analysis_coordinator_terminal", core::OperationId{"terminal-marker-test"},
        recode::observability::telemetry::SpanKind::internal, "analysis"};
    const auto result = recode::runtime::project::analysis::AnalysisCoordinator::run(
        config, state, next_operation, *log, scheduler, {}, projection, {}, {}, std::nullopt,
        core::OperationId{"terminal-marker-test"}, span, no_op, no_op, commit, publish, std::nullopt, false);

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
    auto operation = std::make_shared<core::contracts::OperationControl>();

    /// Commits lifecycle events while emulating ProjectSession's journal-preserving close sequence.
    /// @param drafts Ordered event batch the coordinator wants to make durable.
    /// @param expected Optimistic revision the event batch must observe.
    /// @return The committed revision or the project-projection diagnostic.
    const auto commit = [&](std::span<const core::events::EventDraft> drafts,
                            std::optional<core::Revision> expected) -> core::Result<core::Revision> {
        return append_and_apply(*log, *projection, state, project, drafts, expected);
    };
    /// Rejects unexpected output because the shutdown fixture registers no analyzer.
    /// @param ordinary Ordinary result events that should never reach publication.
    /// @param hypotheses Typed hypothesis proposals that should never reach publication.
    /// @param expected Project revision used to construct the result batch.
    /// @param correlation Operation correlation retained by the result batch.
    /// @return Rejection diagnostic if the coordinator attempts to publish after close cancellation.
    const auto publish = [&](std::span<const core::events::EventDraft> ordinary,
                             std::span<const core::events::HypothesisEvent> hypotheses,
                             std::optional<core::Revision> expected,
                             const core::CorrelationId& correlation) -> core::Result<core::Revision> {
        static_cast<void>(ordinary);
        static_cast<void>(hypotheses);
        static_cast<void>(expected);
        static_cast<void>(correlation);
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "Closing-project fixture unexpectedly reached result publication"));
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

    const auto result = recode::runtime::project::analysis::AnalysisCoordinator::run(
        config, state, next_operation, *log, scheduler, {}, projection, {}, {}, std::nullopt,
        core::OperationId{"closing-run-test"}, span, unlock_and_request_close, relock, commit, publish,
        std::nullopt, false, 0U, operation);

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
