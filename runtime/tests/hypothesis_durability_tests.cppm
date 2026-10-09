// Module purpose: This test-only module injects failures at the real SQLite projection-store boundary after event-log
// commits. It verifies durable append idempotency, recovery of the publication lane, and exact support replay without
// changing production storage behavior or relying on timing-sensitive process crashes.
module;

#include <gtest/gtest.h>

export module recode.runtime.hypothesis_durability_tests;

import std;
import recode.core;
import recode.core.contracts.event_bus;
import recode.core.contracts.projection;
import recode.runtime.event_bus;
import recode.runtime.event_store.log;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.storage.projection;

namespace recode::runtime::tests {
namespace {

/// Wraps the real SQLite projection store with one-shot failures at persist or flush boundaries.
/// The adapter preserves all successful calls and exists only to expose deterministic recovery states in tests.
class FaultingProjectionStore final : public core::contracts::IProjectionStore {
public:
    /// Owns the real SQLite store whose checkpoint and event rows remain observable after injected failures.
    /// @param inner SQLite projection implementation used for every non-injected call.
    explicit FaultingProjectionStore(std::shared_ptr<storage::SqliteProjectionStore> inner)
        : inner_(std::move(inner)) {}

    /// Opens the wrapped database for the selected project.
    /// @param project Project identity that scopes the SQLite metadata.
    [[nodiscard]] core::Result<void> open(const core::ProjectId& project) override {
        return inner_->open(project);
    }

    /// Persists one event unless the configured one-shot failure fires before SQLite sees it.
    /// @param event Committed event whose checkpoint and payload the real store would persist.
    /// @return The wrapped SQLite result, or the deterministic injected projection failure.
    [[nodiscard]] core::Result<void> persist(const core::events::EventEnvelope& event) override {
        if (persist_successes_before_failure_) {
            if (*persist_successes_before_failure_ == 0U) {
                persist_successes_before_failure_.reset();
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Injected SQLite failure before persist"));
            }
            --*persist_successes_before_failure_;
        }
        return inner_->persist(event);
    }

    /// Reads the actual checkpoint from the wrapped SQLite store.
    /// @param project Project identity that scopes the checkpoint row.
    /// @return Last sequence persisted by SQLite.
    [[nodiscard]] core::Result<core::Revision> checkpoint(const core::ProjectId& project) const override {
        return inner_->checkpoint(project);
    }

    /// Flushes the wrapped SQLite database and can then report an injected lost-ack condition.
    /// @return The actual SQLite flush result or a synthetic post-flush uncertainty signal.
    [[nodiscard]] core::Result<void> flush() override {
        if (const auto flushed = inner_->flush(); !flushed)
            return std::unexpected(flushed.error());
        if (fail_after_next_successful_flush_) {
            fail_after_next_successful_flush_ = false;
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::projection_failure,
                                  "Injected acknowledgement loss after the underlying SQLite flush completed"));
        }
        return {};
    }

    /// Fails before an event reaches SQLite after the requested count of successful persists.
    /// @param successful_persists Number of real event persists allowed before the one-shot failure.
    void fail_before_persist_after(std::size_t successful_persists) {
        persist_successes_before_failure_ = successful_persists;
    }

    /// Injects a lost acknowledgement after the next successful underlying SQLite flush.
    void fail_after_next_successful_flush() {
        fail_after_next_successful_flush_ = true;
    }

private:
    /// Real durable projection store delegated to whenever a failure is not being injected.
    std::shared_ptr<storage::SqliteProjectionStore> inner_;
    /// Successful event writes remaining before the configured one-shot SQLite failure.
    std::optional<std::size_t> persist_successes_before_failure_;
    /// One-shot switch that returns an error after the real SQLite flush has succeeded.
    bool fail_after_next_successful_flush_{};
};

/// Holds one durable hypothesis batch with fixed identity and idempotency metadata for retry comparisons.
struct DurableHypothesisBatch {
    /// Proposition whose eligibility must survive the injected projection failure.
    core::HypothesisRecord hypothesis;
    /// Empty-premise derivation that supplies independent root proof for the proposition.
    core::DerivationRecord derivation;
    /// One-shot support tag that must appear exactly once after retry and replay.
    core::SupportActivationId activation;
    /// The exact immutable event drafts retried with the same idempotency keys.
    std::array<core::events::EventDraft, 3> drafts;
};

/// Captures measured heads and deliveries at each durable retry boundary for complete report rows.
struct DurableRecoveryObservation {
    /// Authoritative log head after the failed first attempt.
    core::Revision history_after_failure;
    /// In-memory projection head after the failed first attempt.
    core::Revision memory_after_failure;
    /// SQLite checkpoint after the failed first attempt.
    core::Revision sqlite_after_failure;
    /// Subscriber delivery count after the failed first attempt.
    std::size_t notifications_after_failure{};
    /// Whether the proposition appears eligible on the still-published query head after failure.
    bool eligible_after_failure{};
    /// Authoritative log head after retrying the identical drafts.
    core::Revision history_after_retry;
    /// In-memory projection head after retrying the identical drafts.
    core::Revision memory_after_retry;
    /// SQLite checkpoint after retrying the identical drafts.
    core::Revision sqlite_after_retry;
    /// Subscriber delivery count after retrying the identical drafts.
    std::size_t notifications_after_retry{};
    /// Checkpoint rebuilt from a freshly reopened event log.
    core::Revision replay_head;
    /// Number of active assertion tags on the replayed root derivation.
    std::size_t replay_active_tags{};
    /// Whether the replayed proposition is independently reported as eligible.
    bool replay_eligible{};
    /// Whether the proposition appears eligible on the query head after retry publication.
    bool eligible_after_retry{};
};

/// Constructs a three-event hypothesis publication batch with stable retry keys.
/// @param project Project identity that scopes all generated event drafts.
/// @param correlation Stable correlation identity shared by the batch.
/// @return Complete proposition, root recipe, activation tag, and drafts or an event-validation diagnostic.
[[nodiscard]] core::Result<DurableHypothesisBatch>
make_durable_hypothesis_batch(const core::ProjectId& project, const core::CorrelationId& correlation) {
    auto hypothesis = core::HypothesisRecord::create(core::HypothesisIdentity{
        "DurableFaultHypothesis.v1", core::SubjectRef{"durable:fault:subject"}, "candidate:body-A", {}, {}});
    auto derivation = core::DerivationRecord::create(hypothesis.id, "durable-fault-root-rule", {});
    const core::SupportActivationId activation{"durable-fault-support"};
    auto hypothesis_event = core::events::hypothesis_recorded(project, hypothesis, correlation);
    auto derivation_event = core::events::derivation_recorded(project, derivation, correlation);
    auto activation_event = core::events::support_activated(project, derivation.id, activation, correlation);
    if (!hypothesis_event || !derivation_event || !activation_event)
        return std::unexpected(!hypothesis_event   ? hypothesis_event.error()
                               : !derivation_event ? derivation_event.error()
                                                   : activation_event.error());
    return DurableHypothesisBatch{
        hypothesis, derivation, activation, {*hypothesis_event, *derivation_event, *activation_event}};
}

/// Locates the first differing report line and includes compact fixed/generated context.
/// @param expected Reviewed baseline report bytes.
/// @param actual Report generated by this durability scenario.
/// @return First differing line and a unified-diff-style representation of the divergent row.
[[nodiscard]] std::pair<std::size_t, std::string> durability_report_difference(std::string_view expected,
                                                                               std::string_view actual) {
    const auto lines = [](std::string_view document) {
        std::vector<std::string_view> result;
        while (true) {
            const auto newline = document.find('\n');
            result.push_back(document.substr(0, newline));
            if (newline == std::string_view::npos)
                return result;
            document.remove_prefix(newline + 1U);
        }
    };
    const auto expected_lines = lines(expected);
    const auto actual_lines = lines(actual);
    for (std::size_t index = 0; index < std::max(expected_lines.size(), actual_lines.size()); ++index) {
        const auto old_line = index < expected_lines.size() ? expected_lines[index] : std::string_view{};
        const auto new_line = index < actual_lines.size() ? actual_lines[index] : std::string_view{};
        if (old_line != new_line)
            return {index + 1U,
                    "--- fixed\n- " + std::string{old_line} + "\n+++ generated\n+ " + std::string{new_line}};
    }
    return {0U, "No differing line."};
}

/// Writes one generated durability report below the build tree and compares its complete text with a fixed golden.
/// @param report_name Safe fixed filename under the runtime durability report directory.
/// @param report Complete deterministic Markdown output from the scenario.
void expect_durability_report(std::string_view report_name, std::string_view report) {
    const auto source_path =
        std::filesystem::path{RECODE_RUNTIME_TEST_SOURCE_DIR} / "reports" / "durability" / report_name;
    const auto generated_path = std::filesystem::path{RECODE_HYPOTHESIS_TEST_REPORT_DIR} / "durability" / report_name;
    std::error_code filesystem_error;
    std::filesystem::create_directories(generated_path.parent_path(), filesystem_error);
    ASSERT_FALSE(filesystem_error) << "Unable to create durability report directory: " << filesystem_error.message();
    {
        std::ofstream output(generated_path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(output) << "Unable to open generated durability report: " << generated_path.string();
        output.write(report.data(), static_cast<std::streamsize>(report.size()));
        output.flush();
        ASSERT_TRUE(output) << "Unable to write generated durability report: " << generated_path.string();
    }
    // Text mode removes checkout-only CRLF conversion while preserving every semantic report character.
    std::ifstream input(source_path);
    ASSERT_TRUE(input) << "Missing reviewed durability report baseline: " << source_path.string()
                       << "; generated report: " << generated_path.string();
    const std::string expected{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    if (report != expected) {
        const auto [line, difference] = durability_report_difference(expected, report);
        ADD_FAILURE() << "Durability report differs at line " << line << ".\n"
                      << difference << "\nFixed: " << source_path.string()
                      << "\nGenerated: " << generated_path.string();
    }
}

/// Captures delivery and deduplicated action counts at the notification retry boundary.
struct NotificationRecoveryObservation {
    /// Authoritative event-history revision after the callback failure.
    core::Revision history_after_failure;
    /// Visible hypothesis-projection revision after the callback failure.
    core::Revision projection_after_failure;
    /// Durable SQLite checkpoint after the callback failure.
    core::Revision sqlite_after_failure;
    /// Total callback invocations across the failing and healthy subscribers after failure.
    std::size_t callback_attempts_after_failure{};
    /// Unique application effects retained by the idempotent subscriber after failure.
    std::size_t unique_actions_after_failure{};
    /// Events received by the healthy subscriber after failure.
    std::size_t healthy_deliveries_after_failure{};
    /// Authoritative event-history revision after same-ID retry.
    core::Revision history_after_retry;
    /// Visible hypothesis-projection revision after same-ID retry.
    core::Revision projection_after_retry;
    /// Durable SQLite checkpoint after same-ID retry.
    core::Revision sqlite_after_retry;
    /// Total callback invocations across both subscribers after same-ID retry.
    std::size_t callback_attempts_after_retry{};
    /// Unique application effects retained by the idempotent subscriber after retry.
    std::size_t unique_actions_after_retry{};
    /// Events received by the healthy subscriber after same-ID retry.
    std::size_t healthy_deliveries_after_retry{};
    /// Revision reconstructed by a fresh projection replay.
    core::Revision replay_head;
    /// Active support tags reconstructed by the fresh projection replay.
    std::size_t replay_active_tags{};
    /// Whether the replayed proposition is eligible under its active root support.
    bool replay_eligible{};
};

/// Renders stable event IDs, duplicate at-least-once callbacks, and deduplicated actions for notification recovery.
/// @param first_error Diagnostic returned after the committed projection's subscriber failed.
/// @param observation Measured history, projection, subscriber, and replay values for the retry.
/// @param history Complete committed event stream after retry.
/// @param retry Successful append result for the repeated idempotency keys.
/// @param batch Immutable hypothesis, recipe, activation, and draft identities used by the scenario.
/// @return Complete deterministic report with before/after delivery and action ledgers.
[[nodiscard]] std::string render_notification_recovery_report(const core::Error& first_error,
                                                              const NotificationRecoveryObservation& observation,
                                                              const core::contracts::EventStream& history,
                                                              const core::contracts::AppendResult& retry,
                                                              const DurableHypothesisBatch& batch) {
    std::string report = "# HIST-02-notification-retry - Subscriber failure retries by stable event identity\n\n";
    report += "## Scenario and contract\n\n";
    report += "- Fault boundary: one subscriber applies the middle event, then loses its acknowledgement.\n";
    report +=
        "- First result: event history and the full query projection are committed; one subscriber reports failure.\n";
    report += "- Retry contract: the same immutable drafts return the same EventIds and idempotency keys.\n";
    report += "- Delivery contract: callbacks are at-least-once; consumers deduplicate side effects by EventId.\n\n";
    report += "## Snapshot and delivery ledger\n\n";
    report += "| Step | History head | Query head | SQLite checkpoint | Callback attempts | Unique actions | Healthy "
              "deliveries |\n";
    report += "|---|---:|---:|---:|---:|---:|---:|\n";
    report += "| After callback failure | " + std::to_string(observation.history_after_failure.value) + " | " +
              std::to_string(observation.projection_after_failure.value) + " | " +
              std::to_string(observation.sqlite_after_failure.value) + " | " +
              std::to_string(observation.callback_attempts_after_failure) + " | " +
              std::to_string(observation.unique_actions_after_failure) + " | " +
              std::to_string(observation.healthy_deliveries_after_failure) + " |\n";
    report += "| After same-ID retry | " + std::to_string(observation.history_after_retry.value) + " | " +
              std::to_string(observation.projection_after_retry.value) + " | " +
              std::to_string(observation.sqlite_after_retry.value) + " | " +
              std::to_string(observation.callback_attempts_after_retry) + " | " +
              std::to_string(observation.unique_actions_after_retry) + " | " +
              std::to_string(observation.healthy_deliveries_after_retry) + " |\n";
    report += "| Fresh replay | " + std::to_string(observation.replay_head.value) + " | " +
              std::to_string(observation.replay_head.value) + " | " + std::to_string(observation.replay_head.value) +
              " | unchanged | unchanged | unchanged |\n\n";
    report += "- First diagnostic code: committed_notification_pending.\n";
    report += "- First diagnostic: " + first_error.message + "\n";
    report += "- Client remediation: " + first_error.remediation + "\n";
    report += "- Retry's previous revision: " + std::to_string(retry.previous_revision.value) + ".\n";
    report += "- Retry's committed revision: " + std::to_string(retry.committed_revision.value) + ".\n\n";
    report += "## Committed EventId ledger\n\n| Sequence | EventId | Event type | Idempotency key |\n";
    report += "|---:|---|---|---|\n";
    for (const auto& event : history.events)
        report += "| " + std::to_string(event.global_sequence) + " | " + event.event_id.value() + " | " +
                  event.event_type + " | " + event.idempotency_key + " |\n";
    report += "\n## Hypothesis and support state\n\n";
    report += "| Proposition | Derivation | Activation | Eligible after replay |\n|---|---|---|---|\n";
    report += "| " + batch.hypothesis.id.value() + " | " + batch.derivation.id.value() + " | " +
              batch.activation.value() + " | " + (observation.replay_eligible ? "yes" : "no") + " |\n";
    report += "\n- Replayed active support tags: " + std::to_string(observation.replay_active_tags) + ".\n";
    report +=
        "- Same-ID retry replays callback deliveries but does not repeat the subscriber's unique action effects.\n";
    return report;
}

/// Renders the durable append, in-memory publication, SQLite checkpoint, and notification outcomes for a retry.
/// @param case_id Stable test case identifier shown in the report heading.
/// @param title English report title explaining the injected boundary.
/// @param fault_description Boundary at which the test adapter returned its first error.
/// @param first_error Exact diagnostic returned by the first commit attempt.
/// @param observation Measured history, projection, persistence, notification, and replay values at each boundary.
/// @param history Committed event history after the retry, in global sequence order.
/// @param retry Successful idempotent append result returned after retry.
/// @param batch Fixed proposition/recipe/support identities used by the scenario.
/// @return Complete deterministic report with failure, retry, history, support, and replay tables.
[[nodiscard]] std::string render_durability_report(std::string_view case_id, std::string_view title,
                                                   std::string_view fault_description, const core::Error& first_error,
                                                   const DurableRecoveryObservation& observation,
                                                   const core::contracts::EventStream& history,
                                                   const core::contracts::AppendResult& retry,
                                                   const DurableHypothesisBatch& batch) {
    std::string report = "# " + std::string{case_id} + " - " + std::string{title} + "\n\n";
    report += "## Scenario and contract\n\n";
    report += "- Fault boundary: " + std::string{fault_description} + "\n";
    report += "- First result: error after the event batch is committed to the append-only history.\n";
    report += "- Retry contract: the same immutable drafts and idempotency keys return the recorded events.\n";
    report += "- Recovery contract: replay reconstructs the proposition and its one active support tag.\n\n";

    report += "## Snapshot ledger\n\n";
    report += "| Step | History head | In-memory projection | SQLite checkpoint | Published notifications | "
              "Proposition eligible |\n";
    report += "|---|---:|---:|---:|---:|---|\n";
    report += "| Before same-ID retry | " + std::to_string(observation.history_after_failure.value) + " | " +
              std::to_string(observation.memory_after_failure.value) + " | " +
              std::to_string(observation.sqlite_after_failure.value) + " | " +
              std::to_string(observation.notifications_after_failure) + " | " +
              (observation.eligible_after_failure ? "yes" : "no") + " |\n";
    report += "| After retry | " + std::to_string(observation.history_after_retry.value) + " | " +
              std::to_string(observation.memory_after_retry.value) + " | " +
              std::to_string(observation.sqlite_after_retry.value) + " | " +
              std::to_string(observation.notifications_after_retry) + " | " +
              (observation.eligible_after_retry ? "yes" : "no") + " |\n";
    report += "| Fresh replay | " + std::to_string(observation.replay_head.value) + " | " +
              std::to_string(observation.replay_head.value) + " | " + std::to_string(observation.replay_head.value) +
              " | unchanged | " + (observation.replay_eligible ? "yes" : "no") + " |\n\n";
    report += "- First diagnostic code: committed_projection_pending.\n";
    report += "- First diagnostic: " + first_error.message + "\n";
    report += "- Client remediation: " + first_error.remediation + "\n";
    report += "- Retry's previous revision: " + std::to_string(retry.previous_revision.value) + ".\n";
    report += "- Retry's committed revision: " + std::to_string(retry.committed_revision.value) + ".\n\n";

    report += "## Committed event ledger\n\n| Sequence | Event ID | Event type | Idempotency key |\n";
    report += "|---:|---|---|---|\n";
    for (const auto& event : history.events)
        report += "| " + std::to_string(event.global_sequence) + " | " + event.event_id.value() + " | " +
                  event.event_type + " | " + event.idempotency_key + " |\n";
    report += "\n## Hypothesis and support state\n\n";
    report += "| Proposition | Derivation | Activation | Eligible after replay |\n|---|---|---|---|\n";
    report += "| " + batch.hypothesis.id.value() + " | " + batch.derivation.id.value() + " | " +
              batch.activation.value() + " | " + (observation.replay_eligible ? "yes" : "no") + " |\n";
    report += "\n- Event count after same-ID retry: " + std::to_string(history.events.size()) +
              "; no duplicate event or support activation was appended.\n";
    report += "- Replayed active support tags: " + std::to_string(observation.replay_active_tags) + ".\n";
    report += "- This adapter models a deterministic projection-boundary failure; it does not claim to simulate a "
              "Windows power-loss or filesystem flush guarantee.\n";
    return report;
}

/// Verifies a SQLite persist failure leaves one complete committed event batch recoverable by an identical retry.
TEST(HypothesisDurability, PersistFailureRetriesTheCommittedBatchExactlyOnce) {
    const auto directory = std::filesystem::temp_directory_path() / "recode-hypothesis-persist-fault";
    std::error_code filesystem_error;
    std::filesystem::remove_all(directory, filesystem_error);
    std::filesystem::create_directories(directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    const core::ProjectId project{"durable-fault-project"};
    const core::CorrelationId correlation{"durable-fault-persist-correlation"};
    auto event_log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(event_log);
    auto in_memory = std::make_shared<projections::SoftwareModelProjection>(project);
    auto sqlite = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    auto persisted = std::make_shared<FaultingProjectionStore>(sqlite);
    ASSERT_TRUE(persisted->open(project));
    auto bus = std::make_shared<event_bus::EventBus>();
    std::vector<core::events::EventEnvelope> notifications;
    const auto subscription = bus->subscribe(project, [&](const auto& event) { notifications.push_back(event); });
    auto coordinator = projections::ProjectionCoordinator{*event_log, in_memory, persisted, bus};
    auto batch = make_durable_hypothesis_batch(project, correlation);
    ASSERT_TRUE(batch);

    persisted->fail_before_persist_after(1U);
    const auto first = coordinator.commit(project, batch->drafts);
    ASSERT_FALSE(first);
    EXPECT_EQ(first.error().code, core::DiagnosticCode::committed_projection_pending);
    EXPECT_NE(first.error().remediation.find("same command with identical idempotency keys"), std::string::npos);
    const auto history_before_retry = (*event_log)->read(project, core::Revision{1});
    ASSERT_TRUE(history_before_retry);
    const auto history_head_before_retry = (*event_log)->last_revision(project);
    ASSERT_TRUE(history_head_before_retry);
    const auto sqlite_head_before_retry = persisted->checkpoint(project);
    ASSERT_TRUE(sqlite_head_before_retry);
    const auto query_before_retry = in_memory->hypothesis_query();
    const auto eligible_before_retry = query_before_retry->eligible_hypotheses();
    const auto memory_head_before_retry = in_memory->checkpoint();
    const auto notifications_before_retry = notifications.size();

    const auto retry = coordinator.commit(project, batch->drafts);
    ASSERT_TRUE(retry);
    const auto history_after_retry = (*event_log)->read(project, core::Revision{1});
    ASSERT_TRUE(history_after_retry);
    const auto history_head_after_retry = (*event_log)->last_revision(project);
    ASSERT_TRUE(history_head_after_retry);
    const auto sqlite_head_after_retry = persisted->checkpoint(project);
    ASSERT_TRUE(sqlite_head_after_retry);
    const auto memory_head_after_retry = in_memory->checkpoint();
    (*event_log)->close();

    auto reopened_log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(reopened_log);
    auto replay = std::make_shared<projections::SoftwareModelProjection>(project);
    auto replay_coordinator = projections::ProjectionCoordinator{*reopened_log, replay, persisted, bus};
    ASSERT_TRUE(replay_coordinator.rebuild(project));
    const auto replay_query = replay->hypothesis_query();
    const auto replay_eligible = replay_query->eligible_hypotheses();
    const auto activation_tags = replay_query->active_activations_of(batch->derivation.id);
    const bool replay_is_eligible = replay_eligible == std::vector<core::HypothesisId>{batch->hypothesis.id};
    const bool same_retried_event_ids =
        retry->batch.events.size() == history_after_retry->events.size() &&
        std::ranges::equal(
            retry->batch.events, history_after_retry->events, [](const auto& retried, const auto& recorded) {
                return retried.event_id == recorded.event_id && retried.global_sequence == recorded.global_sequence &&
                       retried.idempotency_key == recorded.idempotency_key;
            });
    const DurableRecoveryObservation observation{
        *history_head_before_retry,
        memory_head_before_retry,
        *sqlite_head_before_retry,
        notifications_before_retry,
        eligible_before_retry == std::vector<core::HypothesisId>{batch->hypothesis.id},
        *history_head_after_retry,
        memory_head_after_retry,
        *sqlite_head_after_retry,
        notifications.size(),
        replay->checkpoint(),
        activation_tags.size(),
        replay_is_eligible,
        in_memory->hypothesis_query()->eligible_hypotheses() == std::vector<core::HypothesisId>{batch->hypothesis.id}};

    const bool valid_outcome =
        history_before_retry->events.size() == 3U && history_head_before_retry->value == 3U &&
        sqlite_head_before_retry->value == 1U && memory_head_before_retry.value == 0U &&
        notifications_before_retry == 0U && eligible_before_retry.empty() && retry->batch.events.size() == 3U &&
        retry->previous_revision.value == 3U && retry->committed_revision.value == 3U &&
        history_after_retry->events.size() == 3U && same_retried_event_ids && history_head_after_retry->value == 3U &&
        memory_head_after_retry.value == 3U && sqlite_head_after_retry->value == 3U && notifications.size() == 3U &&
        observation.replay_head.value == 3U && observation.eligible_after_retry && replay_is_eligible &&
        activation_tags == std::vector<core::SupportActivationId>{batch->activation};
    EXPECT_TRUE(valid_outcome) << "The persist-failure retry must retain one committed batch and one active tag.";

    const auto report = render_durability_report(
        "HIST-02-persist-failure", "SQLite persistence failure keeps the committed batch retryable",
        "before the second SQLite event transaction, after the first event checkpoint committed", first.error(),
        observation, *history_after_retry, *retry, *batch);
    expect_durability_report("persist-failure-retry.md", report);
    bus->unsubscribe(subscription);
    std::filesystem::remove_all(directory, filesystem_error);
}

/// Verifies an acknowledgement lost after completed SQLite flush recovers the same history without duplicate action.
TEST(HypothesisDurability, PostFlushLostAcknowledgementReusesTheRecordedOutcome) {
    const auto directory = std::filesystem::temp_directory_path() / "recode-hypothesis-flush-ack-fault";
    std::error_code filesystem_error;
    std::filesystem::remove_all(directory, filesystem_error);
    std::filesystem::create_directories(directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    const core::ProjectId project{"durable-fault-project"};
    const core::CorrelationId correlation{"durable-fault-flush-correlation"};
    auto event_log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(event_log);
    auto in_memory = std::make_shared<projections::SoftwareModelProjection>(project);
    auto sqlite = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    auto persisted = std::make_shared<FaultingProjectionStore>(sqlite);
    ASSERT_TRUE(persisted->open(project));
    auto bus = std::make_shared<event_bus::EventBus>();
    std::vector<core::events::EventEnvelope> notifications;
    const auto subscription = bus->subscribe(project, [&](const auto& event) { notifications.push_back(event); });
    auto coordinator = projections::ProjectionCoordinator{*event_log, in_memory, persisted, bus};
    auto batch = make_durable_hypothesis_batch(project, correlation);
    ASSERT_TRUE(batch);

    persisted->fail_after_next_successful_flush();
    const auto first = coordinator.commit(project, batch->drafts);
    ASSERT_FALSE(first);
    EXPECT_EQ(first.error().code, core::DiagnosticCode::committed_projection_pending);
    EXPECT_NE(first.error().remediation.find("same command with identical idempotency keys"), std::string::npos);
    const auto history_before_retry = (*event_log)->read(project, core::Revision{1});
    ASSERT_TRUE(history_before_retry);
    const auto sqlite_head_before_retry = persisted->checkpoint(project);
    ASSERT_TRUE(sqlite_head_before_retry);
    const auto history_head_before_retry = (*event_log)->last_revision(project);
    ASSERT_TRUE(history_head_before_retry);
    const auto memory_head_before_retry = in_memory->checkpoint();
    const auto eligible_before_retry = in_memory->hypothesis_query()->eligible_hypotheses();
    const auto notifications_before_retry = notifications.size();

    const auto retry = coordinator.commit(project, batch->drafts);
    ASSERT_TRUE(retry);
    const auto history_after_retry = (*event_log)->read(project, core::Revision{1});
    ASSERT_TRUE(history_after_retry);
    const auto history_head_after_retry = (*event_log)->last_revision(project);
    ASSERT_TRUE(history_head_after_retry);
    const auto sqlite_head_after_retry = persisted->checkpoint(project);
    ASSERT_TRUE(sqlite_head_after_retry);
    const auto memory_head_after_retry = in_memory->checkpoint();
    (*event_log)->close();

    auto reopened_log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(reopened_log);
    auto replay = std::make_shared<projections::SoftwareModelProjection>(project);
    auto replay_coordinator = projections::ProjectionCoordinator{*reopened_log, replay, persisted, bus};
    ASSERT_TRUE(replay_coordinator.rebuild(project));
    const auto replay_query = replay->hypothesis_query();
    const auto replay_eligible = replay_query->eligible_hypotheses();
    const auto activation_tags = replay_query->active_activations_of(batch->derivation.id);
    const bool replay_is_eligible = replay_eligible == std::vector<core::HypothesisId>{batch->hypothesis.id};
    const bool same_retried_event_ids =
        retry->batch.events.size() == history_after_retry->events.size() &&
        std::ranges::equal(
            retry->batch.events, history_after_retry->events, [](const auto& retried, const auto& recorded) {
                return retried.event_id == recorded.event_id && retried.global_sequence == recorded.global_sequence &&
                       retried.idempotency_key == recorded.idempotency_key;
            });
    const auto eligible_after_retry = in_memory->hypothesis_query()->eligible_hypotheses();
    const DurableRecoveryObservation observation{
        *history_head_before_retry,
        memory_head_before_retry,
        *sqlite_head_before_retry,
        notifications_before_retry,
        eligible_before_retry == std::vector<core::HypothesisId>{batch->hypothesis.id},
        *history_head_after_retry,
        memory_head_after_retry,
        *sqlite_head_after_retry,
        notifications.size(),
        replay->checkpoint(),
        activation_tags.size(),
        replay_is_eligible,
        eligible_after_retry == std::vector<core::HypothesisId>{batch->hypothesis.id}};

    const bool valid_outcome =
        history_before_retry->events.size() == 3U && sqlite_head_before_retry->value == 3U &&
        history_head_before_retry->value == 3U && memory_head_before_retry.value == 0U &&
        eligible_before_retry.empty() && notifications_before_retry == 0U && retry->batch.events.size() == 3U &&
        retry->previous_revision.value == 3U && retry->committed_revision.value == 3U &&
        history_after_retry->events.size() == 3U && sqlite_head_after_retry->value == 3U && same_retried_event_ids &&
        history_head_after_retry->value == 3U && memory_head_after_retry.value == 3U && notifications.size() == 3U &&
        replay->checkpoint().value == 3U && observation.eligible_after_retry && replay_is_eligible &&
        activation_tags == std::vector<core::SupportActivationId>{batch->activation};
    EXPECT_TRUE(valid_outcome)
        << "The completed-flush retry must retain the old read head until same-ID retry publishes.";

    const auto report = render_durability_report("HIST-05-post-flush-retry",
                                                 "A lost acknowledgement after flush reuses the recorded outcome",
                                                 "after the real SQLite WAL checkpoint succeeded", first.error(),
                                                 observation, *history_after_retry, *retry, *batch);
    expect_durability_report("post-flush-lost-ack-retry.md", report);
    bus->unsubscribe(subscription);
    std::filesystem::remove_all(directory, filesystem_error);
}

/// Verifies callback failure returns a committed notification outcome and same-ID retry is safe for subscribers.
TEST(HypothesisDurability, SubscriberFailureRetriesAtLeastOnceByStableEventIds) {
    const auto directory = std::filesystem::temp_directory_path() / "recode-hypothesis-notification-fault";
    std::error_code filesystem_error;
    std::filesystem::remove_all(directory, filesystem_error);
    std::filesystem::create_directories(directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    const core::ProjectId project{"durable-fault-project"};
    const core::CorrelationId correlation{"durable-fault-notification-correlation"};
    auto event_log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(event_log);
    auto in_memory = std::make_shared<projections::SoftwareModelProjection>(project);
    auto sqlite = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    auto persisted = std::make_shared<FaultingProjectionStore>(sqlite);
    ASSERT_TRUE(persisted->open(project));
    auto bus = std::make_shared<event_bus::EventBus>();
    std::vector<std::string> callback_attempts;
    std::set<std::string> unique_actions;
    std::vector<std::string> healthy_deliveries;
    bool acknowledge_middle_event{true};
    const auto flaky_subscription = bus->subscribe(project, [&](const auto& event) {
        const auto stable_id = event.event_id.value();
        callback_attempts.push_back(stable_id);
        unique_actions.insert(stable_id);
        // The side effect is stored before the one-shot exception, so a retry must deduplicate by EventId.
        if (event.event_type == "DerivationRecorded" && acknowledge_middle_event) {
            acknowledge_middle_event = false;
            throw std::runtime_error("simulated subscriber acknowledgement loss");
        }
    });
    const auto healthy_subscription =
        bus->subscribe(project, [&](const auto& event) { healthy_deliveries.push_back(event.event_id.value()); });
    auto coordinator = projections::ProjectionCoordinator{*event_log, in_memory, persisted, bus};
    auto batch = make_durable_hypothesis_batch(project, correlation);
    ASSERT_TRUE(batch);

    const auto first = coordinator.commit(project, batch->drafts);
    ASSERT_FALSE(first);
    ASSERT_EQ(first.error().code, core::DiagnosticCode::committed_notification_pending);
    const auto history_before_retry = (*event_log)->read(project, core::Revision{1});
    ASSERT_TRUE(history_before_retry);
    const auto history_head_before_retry = (*event_log)->last_revision(project);
    ASSERT_TRUE(history_head_before_retry);
    const auto sqlite_head_before_retry = persisted->checkpoint(project);
    ASSERT_TRUE(sqlite_head_before_retry);
    const auto projection_head_before_retry = in_memory->checkpoint();
    const auto eligible_before_retry = in_memory->hypothesis_query()->eligible_hypotheses();
    const auto callback_attempts_before_retry = callback_attempts.size();
    const auto unique_actions_before_retry = unique_actions.size();
    const auto healthy_deliveries_before_retry = healthy_deliveries.size();

    const auto retry = coordinator.commit(project, batch->drafts);
    ASSERT_TRUE(retry);
    const auto history_after_retry = (*event_log)->read(project, core::Revision{1});
    ASSERT_TRUE(history_after_retry);
    const auto history_head_after_retry = (*event_log)->last_revision(project);
    ASSERT_TRUE(history_head_after_retry);
    const auto sqlite_head_after_retry = persisted->checkpoint(project);
    ASSERT_TRUE(sqlite_head_after_retry);
    const auto projection_head_after_retry = in_memory->checkpoint();
    const auto eligible_after_retry = in_memory->hypothesis_query()->eligible_hypotheses();
    const bool same_event_ids = retry->batch.events.size() == history_after_retry->events.size() &&
                                std::ranges::equal(retry->batch.events, history_after_retry->events,
                                                   [](const auto& retried, const auto& recorded) {
                                                       return retried.event_id == recorded.event_id &&
                                                              retried.global_sequence == recorded.global_sequence &&
                                                              retried.idempotency_key == recorded.idempotency_key;
                                                   });
    const bool callbacks_replayed_same_ids =
        callback_attempts.size() == 6U && std::equal(callback_attempts.begin(), callback_attempts.begin() + 3,
                                                     callback_attempts.begin() + 3, callback_attempts.end());
    const bool first_delivery_matches_history =
        callback_attempts.size() >= 3U && history_before_retry->events.size() == 3U &&
        std::equal(callback_attempts.begin(), callback_attempts.begin() + 3, history_before_retry->events.begin(),
                   history_before_retry->events.end(),
                   [](const auto& delivered, const auto& recorded) { return delivered == recorded.event_id.value(); });
    (*event_log)->close();

    auto reopened_log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(reopened_log);
    auto replay = std::make_shared<projections::SoftwareModelProjection>(project);
    auto replay_coordinator = projections::ProjectionCoordinator{*reopened_log, replay, persisted, bus};
    ASSERT_TRUE(replay_coordinator.rebuild(project));
    const auto replay_query = replay->hypothesis_query();
    const auto replay_eligible = replay_query->eligible_hypotheses();
    const auto activation_tags = replay_query->active_activations_of(batch->derivation.id);
    const bool replay_is_eligible = replay_eligible == std::vector<core::HypothesisId>{batch->hypothesis.id};
    const NotificationRecoveryObservation observation{
        *history_head_before_retry,  projection_head_before_retry,
        *sqlite_head_before_retry,   callback_attempts_before_retry + healthy_deliveries_before_retry,
        unique_actions_before_retry, healthy_deliveries_before_retry,
        *history_head_after_retry,   projection_head_after_retry,
        *sqlite_head_after_retry,    callback_attempts.size() + healthy_deliveries.size(),
        unique_actions.size(),       healthy_deliveries.size(),
        replay->checkpoint(),        activation_tags.size(),
        replay_is_eligible};

    const bool valid_outcome = history_before_retry->events.size() == 3U && history_head_before_retry->value == 3U &&
                               projection_head_before_retry.value == 3U && sqlite_head_before_retry->value == 3U &&
                               callback_attempts_before_retry == 3U && unique_actions_before_retry == 3U &&
                               healthy_deliveries_before_retry == 3U && retry->previous_revision.value == 3U &&
                               retry->committed_revision.value == 3U && history_after_retry->events.size() == 3U &&
                               same_event_ids && callbacks_replayed_same_ids && first_delivery_matches_history &&
                               history_head_after_retry->value == 3U && projection_head_after_retry.value == 3U &&
                               sqlite_head_after_retry->value == 3U && callback_attempts.size() == 6U &&
                               unique_actions.size() == 3U && healthy_deliveries.size() == 6U &&
                               eligible_before_retry.size() == 1U &&
                               eligible_after_retry == std::vector<core::HypothesisId>{batch->hypothesis.id} &&
                               replay->checkpoint().value == 3U && replay_is_eligible &&
                               activation_tags == std::vector<core::SupportActivationId>{batch->activation};
    EXPECT_TRUE(valid_outcome) << "At-least-once callback retries must preserve the committed action by EventId.";

    const auto report =
        render_notification_recovery_report(first.error(), observation, *history_after_retry, *retry, *batch);
    expect_durability_report("notification-failure-retry.md", report);
    bus->unsubscribe(flaky_subscription);
    bus->unsubscribe(healthy_subscription);
    std::filesystem::remove_all(directory, filesystem_error);
}

} // namespace
} // namespace recode::runtime::tests
