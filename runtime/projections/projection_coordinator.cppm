// Module purpose: This module applies each committed event to registered read models as one coordinated step, keeping
// query views aligned with event history.
export module recode.runtime.projections.coordinator;

import std;

import recode.core;
import recode.core.contracts.event_bus;
import recode.core.contracts.event_store;
import recode.core.contracts.projection;
import recode.core.events.schema_registry;
import recode.observability.telemetry;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;

namespace recode::runtime::projections {
namespace {

/// Records a bounded commit-stage failure and distinguishes post-append recovery from an uncommitted rejection.
/// @param cause Diagnostic returned by the event or projection boundary.
/// @param stage Low-cardinality coordinator stage where the failure happened.
/// @param append_committed Whether the authoritative event history already accepted this batch.
/// @param span Active coordinator span that owns the structured outcome.
/// @return Original failure before append, or a machine-readable committed-but-pending diagnostic afterward.
[[nodiscard]] recode::core::Error record_commit_failure(const recode::core::Error& cause, std::string_view stage,
                                                        bool append_committed, recode::observability::telemetry::Span& span) {
    using recode::observability::telemetry::Field;
    const auto outcome = append_committed ? "committed_projection_pending" : "rejected";
    span.fail(cause, stage);
    span.attribute("recode.projection.commit.outcome", outcome);
    const std::array fields{Field{"recode.projection.commit.stage", std::string{stage}},
                            Field{"recode.projection.commit.append_committed", append_committed},
                            Field{"recode.projection.commit.outcome", std::string{outcome}},
                            Field{"recode.error.code", std::string{recode::core::diagnostic_code_name(cause.code)}},
                            Field{"recode.error.message", cause.message},
                            Field{"recode.error.remediation", cause.remediation}};
    const auto severity = cause.code == recode::core::DiagnosticCode::conflict
                              ? recode::observability::telemetry::Severity::warning
                              : recode::observability::telemetry::Severity::error;
    recode::observability::telemetry::log(severity, "projections", "Project event commit did not publish a new read head",
                                    fields);
    if (!append_committed)
        return cause;

    auto pending = cause;
    pending.code = recode::core::DiagnosticCode::committed_projection_pending;
    pending.message = "The event batch is committed to history, but the live projection is still at its prior "
                      "revision: " +
                      cause.message;
    pending.remediation = "Retry the same command with identical idempotency keys or rebuild the projection from "
                          "event history. Do not submit a new command for the same action.";
    return pending;
}

/// Identifies one canonical migration frame whose current rows are already materialized by SQLite.
[[nodiscard]] bool is_migration_batch(std::span<const recode::core::events::EventEnvelope> events) {
    if (events.empty())
        return false;
    const auto& correlation = events.front().correlation.value();
    return correlation.starts_with("migration-") &&
           std::ranges::all_of(events, [&](const auto& event) { return event.correlation.value() == correlation; });
}

} // namespace

} // namespace recode::runtime::projections

export namespace recode::runtime::projections {

namespace core = recode::core;

/// Names the selected durable-history action used to recover a project projection.
enum class ProjectionRecoveryStrategy {
    /// The stored SQLite checkpoint exactly matches current event and object history.
    verified_projection,
    /// A verified checkpoint is behind history, so only its missing event tail is persisted.
    tail_replay,
    /// The checkpoint is absent or invalid, so disposable SQLite rows are recreated from active history.
    full_rebuild
};

/// Describes progress after one bounded event-history batch has been applied and durably handled.
struct ProjectionRecoveryProgress final {
    /// Number of project events applied to the in-memory model through this batch.
    std::uint64_t events_read_for_memory{};
    /// Number of bounded event batches fully processed so far.
    std::uint64_t batches_completed{};
    /// Global project revision represented at the end of the latest batch.
    core::Revision through_revision;
};

/// Reports progress after a complete bounded history batch.
using ProjectionRecoveryProgressCallback = std::function<void(const ProjectionRecoveryProgress&)>;

/// Controls cancellation and optional progress reporting for a bounded projection recovery.
struct ProjectionRecoveryOptions final {
    /// Stop request checked before recovery and between streamed history events and batches.
    core::contracts::CancellationQuery cancellation;
    /// Optional callback invoked after a complete batch; exceptions fail recovery with a diagnostic.
    ProjectionRecoveryProgressCallback progress;
};

/// Summarizes whether open reused a current projection, replayed its tail, or rebuilt durable rows.
struct ProjectionRecoverySummary final {
    /// Durable history strategy selected after checkpoint and object-manifest validation.
    ProjectionRecoveryStrategy strategy{ProjectionRecoveryStrategy::full_rebuild};
    /// Project events streamed into the in-memory software model, including already durable history.
    std::uint64_t events_read_for_memory{};
    /// Project events newly persisted into SQLite during this recovery.
    std::uint64_t events_persisted_to_sqlite{};
    /// Bounded history batches consumed while restoring the in-memory model.
    std::uint64_t batches_processed{};
    /// Last global project sequence represented by both recovered projections.
    core::Revision final_revision;
};

/// Returns the stable telemetry label assigned to a projection recovery strategy.
/// @param strategy Selected durable-history recovery path.
/// @return Low-cardinality English label suitable for traces, logs, and summaries.
[[nodiscard]] inline std::string_view projection_recovery_strategy_name(ProjectionRecoveryStrategy strategy) {
    switch (strategy) {
    case ProjectionRecoveryStrategy::verified_projection:
        return "verified_projection";
    case ProjectionRecoveryStrategy::tail_replay:
        return "tail_replay";
    case ProjectionRecoveryStrategy::full_rebuild:
        return "full_rebuild";
    }
    return "unknown";
}

/// Coordinates append, projection apply, checkpoint persistence, and publication.
/// Supplies runtime-owned work hooks at the serialized event-log durability boundary.
struct ProjectionCommitHooks final {
    /// Accepts a revision advance only when the caller can prove every intervening event is outside its input set.
    std::function<core::Result<bool>(core::Revision, core::Revision)> rebase_revision;
    /// Produces a bounded canonical draft set after the writer lane and revision fence are held.
    std::function<core::Result<std::optional<std::vector<core::events::EventDraft>>>(
        core::Revision, std::span<const core::events::EventDraft>)>
        transform_drafts;
    /// Runs after validation and optimistic revision checking but before events.log is appended.
    std::function<core::Result<void>(core::Revision, std::span<const core::events::EventDraft>)> before_append;
    /// Runs after a known append/projection boundary; implementations may release a durable dispatch gate.
    std::function<core::Result<void>(std::string_view)> after_boundary;
};

/// Coordinates append, projection apply, checkpoint persistence, and publication.
class ProjectionCoordinator final {
public:
    /// Takes ownership of the project-scoped infrastructure interfaces.
    /// @param store Event store from which the selected project history is read.
    /// @param projection Projection that receives committed event state.
    /// @param projection_store SQLite projection store used by the project commit coordinator.
    /// @param bus Event bus shared by the project sessions.
    ProjectionCoordinator(std::shared_ptr<core::contracts::IEventStore> store,
                          std::shared_ptr<core::contracts::IProjection> projection,
                          std::shared_ptr<core::contracts::IProjectionStore> projection_store,
                          std::shared_ptr<core::contracts::IEventBus> bus)
        : store_(std::move(store)), projection_(std::move(projection)), projection_store_(std::move(projection_store)),
          bus_(std::move(bus)) {}

    /// Commits drafts atomically through the one project writer lane.
    /// @param project Project identity that scopes this operation.
    /// @param drafts Event drafts to append and apply in one commit.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::contracts::AppendResult>
    commit(const core::ProjectId& project, std::span<const core::events::EventDraft> drafts,
           std::optional<core::Revision> expected = std::nullopt, ProjectionCommitHooks hooks = {}) {
        const auto lock_wait_started = std::chrono::steady_clock::now();
        std::unique_lock lock(mutex_);
        const auto lock_wait =
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - lock_wait_started);
        return commit_locked(project, drafts, expected, lock_wait, hooks);
    }

    /// Commits a large logical operation as ordered bounded frames under one serialized writer lane.
    /// @param project Project identity that scopes this operation.
    /// @param drafts Ordered event drafts split only at complete event boundaries.
    /// @param expected Expected project revision checked before the first chunk when supplied.
    /// @return Compact summary after all chunks publish, or a retryable partial-operation diagnostic.
    [[nodiscard]] core::Result<core::contracts::ChunkedCommitSummary>
    commit_chunked(const core::ProjectId& project, std::span<const core::events::EventDraft> drafts,
                   std::optional<core::Revision> expected = std::nullopt, ProjectionCommitHooks hooks = {}) {
        telemetry::Span span{"projection.commit_chunked", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "projections"};
        span.attribute("recode.project.id", project.value());
        span.attribute("recode.projection.commit.input_event_count", static_cast<std::int64_t>(drafts.size()));
        if (const auto valid = validate_active_event_drafts(drafts); !valid) {
            span.fail(valid.error(), "validate_active_event_schema");
            return std::unexpected(valid.error());
        }
        const auto lock_wait_started = std::chrono::steady_clock::now();
        std::unique_lock lock(mutex_);
        const auto lock_wait =
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - lock_wait_started);
        span.attribute("recode.projection.commit.writer_lock_wait_ms", static_cast<std::int64_t>(lock_wait.count()));
        auto current = store_->last_revision(project);
        if (!current) {
            span.fail(current.error(), "read_initial_head");
            return std::unexpected(current.error());
        }
        core::contracts::ChunkedCommitSummary summary{*current, *current, 0U, 0U};
        if (drafts.empty()) {
            // Preserve the ordinary append path's validation and no-op semantics without inventing a physical chunk.
            const auto committed = commit_locked(project, drafts, expected, lock_wait, hooks);
            if (!committed) {
                span.fail(committed.error(), "empty_commit");
                return std::unexpected(committed.error());
            }
            span.attribute("recode.projection.commit.chunk_count", static_cast<std::int64_t>(0));
            span.result("empty");
            return summary;
        }

        std::size_t offset{};
        while (offset < drafts.size()) {
            const auto chunk_start = offset;
            std::uint64_t chunk_input_bytes{};
            while (offset < drafts.size() && offset - chunk_start < core::contracts::target_event_chunk_count) {
                const auto candidate_bytes = core::contracts::estimate_event_draft_storage_bytes(drafts[offset]);
                // A single large event still makes progress alone; metadata and payload both count toward the budget.
                if (offset != chunk_start &&
                    (chunk_input_bytes >= core::contracts::target_event_chunk_input_bytes ||
                     candidate_bytes > core::contracts::target_event_chunk_input_bytes - chunk_input_bytes))
                    break;
                chunk_input_bytes += candidate_bytes;
                ++offset;
                if (chunk_input_bytes >= core::contracts::target_event_chunk_input_bytes)
                    break;
            }
            const auto chunk = drafts.subspan(chunk_start, offset - chunk_start);
            const auto chunk_expected = summary.chunk_count == 0U ? expected : std::nullopt;
            const auto chunk_lock_wait = summary.chunk_count == 0U ? lock_wait : std::chrono::milliseconds{0};
            auto committed = commit_locked(project, chunk, chunk_expected, chunk_lock_wait, hooks);
            if (!committed) {
                auto error = committed.error();
                if (summary.chunk_count != 0U) {
                    // Earlier chunks are already visible, so surface a retryable partial-commit result rather than
                    // claiming the entire logical operation rolled back.
                    error.code = core::DiagnosticCode::committed_projection_pending;
                    error.message = "A prefix of " + std::to_string(summary.committed_event_count) +
                                    " events committed successfully; the chunk starting at draft " +
                                    std::to_string(chunk_start) + " failed: " + committed.error().message;
                    error.remediation = "Retry the entire operation with identical idempotency keys. Completed chunks "
                                        "will be recognized and only the remaining events will be appended.";
                }
                span.attribute("recode.projection.commit.chunk_count", static_cast<std::int64_t>(summary.chunk_count));
                span.attribute("recode.projection.commit.committed_event_count",
                               static_cast<std::int64_t>(summary.committed_event_count));
                span.attribute("recode.projection.commit.failure_offset", static_cast<std::int64_t>(chunk_start));
                span.fail(error, "chunk_commit");
                return std::unexpected(std::move(error));
            }
            summary.committed_event_count += committed->batch.events.size();
            summary.committed_revision = committed->committed_revision;
            ++summary.chunk_count;
        }
        span.attribute("recode.projection.commit.chunk_count", static_cast<std::int64_t>(summary.chunk_count));
        span.attribute("recode.projection.commit.committed_event_count",
                       static_cast<std::int64_t>(summary.committed_event_count));
        span.attribute("recode.project.revision.committed",
                       static_cast<std::int64_t>(summary.committed_revision.value));
        span.result("all_chunks_published");
        return summary;
    }

private:
    /// Rejects draft families or payload schemas the active project runtime cannot reduce.
    /// @param drafts Candidate events that would otherwise become durable in the project log.
    /// @return Success when every draft uses its event family's single active schema.
    [[nodiscard]] static core::Result<void>
    validate_active_event_drafts(std::span<const core::events::EventDraft> drafts) {
        for (const auto& draft : drafts) {
            // Chunked operations validate the full input before writing any prefix, avoiding a partial commit whose
            // later event schema would be rejected by the current projection.
            if (const auto valid = core::events::validate_active_event_schema(draft.event_type, draft.schema_version);
                !valid)
                return std::unexpected(valid.error());
        }
        return {};
    }

    /// Performs one frame's projection lifecycle while the caller owns the coordinator's writer lock.
    /// @param project Project identity that scopes this operation.
    /// @param drafts Event drafts to append and apply in one atomic frame.
    /// @param expected Expected current project revision for optimistic concurrency.
    /// @param lock_wait Duration spent acquiring the writer lock for this logical operation.
    /// @return Append result after projection visibility and event notification, or a stage-specific diagnostic.
    [[nodiscard]] core::Result<core::contracts::AppendResult>
    commit_locked(const core::ProjectId& project, std::span<const core::events::EventDraft> drafts,
                  std::optional<core::Revision> expected, std::chrono::milliseconds lock_wait,
                  const ProjectionCommitHooks& hooks = {}) {
        telemetry::Span span{"projection.commit", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "projections"};
        span.attribute("recode.project.id", project.value());
        span.attribute("recode.projection.commit.event_count", static_cast<std::int64_t>(drafts.size()));
        span.attribute("recode.projection.commit.writer_lock_wait_ms", static_cast<std::int64_t>(lock_wait.count()));
        if (const auto valid = validate_active_event_drafts(drafts); !valid)
            return std::unexpected(record_commit_failure(valid.error(), "validate_active_event_schema", false, span));
        auto current = [&] {
            telemetry::Span head_span{"projection.commit.read_head", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "projections"};
            auto revision = store_->last_revision(project);
            if (!revision) {
                head_span.fail(revision.error().message);
                return revision;
            }
            head_span.attribute("recode.project.revision", static_cast<std::int64_t>(revision->value));
            head_span.result("loaded");
            return revision;
        }();
        if (!current) {
            return std::unexpected(record_commit_failure(current.error(), "read_head", false, span));
        }
        span.attribute("recode.project.revision.before", static_cast<std::int64_t>(current->value));
        if (expected && expected->value != current->value) {
            const auto original_expected = *expected;
            bool rebased{};
            if (hooks.rebase_revision) {
                const auto safe_to_rebase = hooks.rebase_revision(original_expected, *current);
                if (!safe_to_rebase)
                    return std::unexpected(
                        record_commit_failure(safe_to_rebase.error(), "revision_rebase_check", false, span));
                rebased = *safe_to_rebase;
            }
            if (!rebased)
                return std::unexpected(
                    record_commit_failure(core::Error::make(core::DiagnosticCode::conflict,
                                                            "Project revision changed before commit (expected " +
                                                                std::to_string(original_expected.value) + ", current " +
                                                                std::to_string(current->value) + ")",
                                                            "Recapture a current immutable project snapshot."),
                                          "revision_check", false, span));
            expected = *current;
            span.attribute("recode.projection.commit.revision_rebased", true);
            span.attribute("recode.projection.commit.revision_original_expected",
                           static_cast<std::int64_t>(original_expected.value));
            span.attribute("recode.projection.commit.revision_rebased_to", static_cast<std::int64_t>(current->value));
        }
        if (expected)
            span.attribute("recode.project.revision.expected", static_cast<std::int64_t>(expected->value));
        std::vector<core::events::EventDraft> transformed_drafts;
        std::span<const core::events::EventDraft> commit_drafts = drafts;
        if (hooks.transform_drafts) {
            auto transformed = hooks.transform_drafts(*current, drafts);
            if (!transformed)
                return std::unexpected(record_commit_failure(transformed.error(), "transform_drafts", false, span));
            if (*transformed) {
                transformed_drafts = std::move(**transformed);
                commit_drafts = std::span<const core::events::EventDraft>{transformed_drafts};
                span.attribute("recode.projection.commit.transformed_event_count",
                               static_cast<std::int64_t>(commit_drafts.size()));
                if (const auto valid = validate_active_event_drafts(commit_drafts); !valid)
                    return std::unexpected(
                        record_commit_failure(valid.error(), "validate_transformed_event_schema", false, span));
            }
        }
        // Persist runtime refresh requests before the authoritative append while the project writer lock prevents
        // another mutation from interleaving its dependency snapshot or revision with this batch.
        if (hooks.before_append) {
            if (const auto prepared = hooks.before_append(*current, commit_drafts); !prepared)
                return std::unexpected(record_commit_failure(prepared.error(), "before_append_hook", false, span));
        }
        const auto append_started = std::chrono::steady_clock::now();
        auto append = [&] {
            telemetry::Span append_span{"projection.commit.append", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "projections"};
            auto result = store_->append(project, commit_drafts);
            if (!result) {
                append_span.fail(result.error().message);
                return result;
            }
            append_span.attribute("recode.projection.commit.returned_event_count",
                                  static_cast<std::int64_t>(result->batch.events.size()));
            append_span.attribute("recode.project.revision.previous", static_cast<std::int64_t>(result->previous_revision.value));
            append_span.attribute("recode.project.revision.committed", static_cast<std::int64_t>(result->committed_revision.value));
            const bool advanced = result->committed_revision.value > result->previous_revision.value;
            append_span.attribute("recode.projection.commit.history_advanced", advanced);
            append_span.attribute("recode.projection.commit.idempotent_replay",
                                  !commit_drafts.empty() && !advanced);
            append_span.result(advanced ? "appended" : "idempotent_replay_or_empty");
            return result;
        }();
        if (!append) {
            // The project event did not become authoritative, so releasing this batch permits only harmless extra
            // work. If gate release itself fails, startup recovery will release it after replaying the log.
            if (hooks.after_boundary) {
                if (const auto released = hooks.after_boundary("append_failed"); !released)
                    telemetry::log_diagnostic(telemetry::Severity::warning, "task_queue",
                                              "Unable to release refresh work after an event append failure",
                                              released.error());
            }
            return std::unexpected(record_commit_failure(append.error(), "append", false, span));
        }
        const auto append_elapsed_ms = std::chrono::duration<double, std::milli>(
                                           std::chrono::steady_clock::now() - append_started)
                                           .count();
        span.attribute("recode.projection.commit.append_elapsed_ms", append_elapsed_ms);
        const bool history_advanced = append->committed_revision.value > append->previous_revision.value;
        span.attribute("recode.projection.commit.returned_event_count",
                       static_cast<std::int64_t>(append->batch.events.size()));
        span.attribute("recode.project.revision.committed", static_cast<std::int64_t>(append->committed_revision.value));
        span.attribute("recode.projection.commit.history_advanced", history_advanced);
        span.attribute("recode.projection.commit.idempotent_replay",
                       !commit_drafts.empty() && !history_advanced);

        // Commit the replaceable SQLite projection before advancing the visible query model. The authoritative event
        // log is already flushed, and SQLite's FULL-synchronous WAL commit is durable without an extra checkpoint.
        // A passive checkpoint after each batch only rewrites database pages; SQLite's bounded auto-checkpoint keeps
        // the WAL managed while avoiding redundant checkpoint work on every project command.
        const auto persist_started = std::chrono::steady_clock::now();
        const auto persisted = [&] {
            telemetry::Span persist_span{"projection.commit.sqlite_persist", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "storage"};
            persist_span.attribute("recode.projection.commit.event_count",
                                   static_cast<std::int64_t>(append->batch.events.size()));
            auto result = projection_store_->persist_batch(append->batch.events);
            if (!result)
                persist_span.fail(result.error().message);
            else
                persist_span.result("persisted");
            return result;
        }();
        if (!persisted) {
            return std::unexpected(record_commit_failure(persisted.error(), "projection_persist", true, span));
        }
        const auto persist_elapsed_ms = std::chrono::duration<double, std::milli>(
                                            std::chrono::steady_clock::now() - persist_started)
                                            .count();
        span.attribute("recode.projection.commit.sqlite_persist_elapsed_ms", persist_elapsed_ms);
        // The event log and SQLite projection are already durable. Do not pass caller cancellation into this step:
        // the visible in-memory head must catch up to the same revision or report a recoverable projection failure.
        const auto apply_started = std::chrono::steady_clock::now();
        bool advanced_from_sqlite{};
        const auto applied = [&] {
            telemetry::Span apply_span{"projection.commit.apply", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "projections"};
            apply_span.attribute("recode.projection.commit.event_count",
                                 static_cast<std::int64_t>(append->batch.events.size()));
            if (history_advanced && is_migration_batch(append->batch.events)) {
                const auto durable_checkpoint = projection_store_->checkpoint_state(append->batch.events.front().project);
                if (durable_checkpoint && *durable_checkpoint &&
                    (**durable_checkpoint).revision == append->committed_revision &&
                    (**durable_checkpoint).last_event_id ==
                        std::optional<core::EventId>{append->batch.events.back().event_id}) {
                    const auto advanced = projection_->advance_from_durable_checkpoint(**durable_checkpoint);
                    if (!advanced) {
                        apply_span.fail(advanced.error(), "advance_durable_checkpoint");
                        return core::Result<void>{std::unexpected(advanced.error())};
                    }
                    advanced_from_sqlite = *advanced;
                }
            }
            if (advanced_from_sqlite) {
                apply_span.attribute("recode.projection.commit.read_head", "sqlite_checkpoint");
                apply_span.attribute("recode.projection.commit.project_wide_rows_loaded", false);
                apply_span.result("advanced_from_sqlite_checkpoint");
                return core::Result<void>{};
            }
            apply_span.attribute("recode.projection.commit.read_head", "event_reducer");
            auto result = projection_->apply_batch(append->batch.events);
            if (!result)
                apply_span.fail(result.error().message);
            else
                apply_span.result("applied");
            return result;
        }();
        if (!applied) {
            return std::unexpected(record_commit_failure(applied.error(), "projection_apply", true, span));
        }
        const auto apply_elapsed_ms = std::chrono::duration<double, std::milli>(
                                          std::chrono::steady_clock::now() - apply_started)
                                          .count();
        span.attribute("recode.projection.commit.model_apply_elapsed_ms", apply_elapsed_ms);
        span.attribute("recode.projection.commit.model_fast_forwarded_from_sqlite", advanced_from_sqlite);
        // A handler may now capture the committed query revision. Notification delivery is independent of project
        // state visibility, so the queue gate opens after durable and in-memory projection application.
        if (hooks.after_boundary) {
            if (const auto released = hooks.after_boundary("projection_visible"); !released) {
                auto error = released.error();
                error.code = core::DiagnosticCode::committed_projection_pending;
                error.message = "Project state is committed, but queued refresh work could not be released: " +
                                released.error().message;
                error.remediation = "Reopen the project to recover the durable task gate after event-log replay.";
                span.attribute("recode.projection.commit.publication_boundary", "projection_visible");
                span.fail(error, "release_task_gate");
                return std::unexpected(std::move(error));
            }
        }
        // The event bus owns callback details; this phase reports only whether the commit reached notification.
        telemetry::Span notify_span{"projection.commit.notify", telemetry::current_operation_id(),
                                    telemetry::SpanKind::internal, "event_bus"};
        if (const auto published = bus_->publish(append->batch.events); !published) {
            notify_span.attribute("recode.error.code", core::diagnostic_code_name(published.error().code));
            notify_span.fail("Committed projection subscriber delivery failed");
            span.attribute("recode.projection.commit.publication_boundary", "projection_visible");
            span.fail("The query projection is published, but event subscriber delivery is incomplete");
            span.attribute("recode.projection.commit.outcome", "committed_notification_pending");
            return std::unexpected(published.error());
        }
        notify_span.result("delivered");
        span.attribute("recode.projection.commit.publication_boundary", "subscribers_delivered");
        span.attribute("recode.projection.commit.outcome", "published");
        span.result("published");
        telemetry::log(telemetry::Severity::info, "projections", "Project event batch published to the live read head",
                       std::array{telemetry::Field{"recode.projection.commit.event_count",
                                                   static_cast<std::int64_t>(append->batch.events.size())},
                                  telemetry::Field{"recode.projection.commit.append_elapsed_ms", append_elapsed_ms},
                                  telemetry::Field{"recode.projection.commit.sqlite_persist_elapsed_ms", persist_elapsed_ms},
                                  telemetry::Field{"recode.projection.commit.model_apply_elapsed_ms", apply_elapsed_ms},
                                  telemetry::Field{"recode.projection.commit.model_fast_forwarded_from_sqlite",
                                                   advanced_from_sqlite},
                                  telemetry::Field{"recode.projection.commit.outcome", std::string{"published"}}});
        return append;
    }

public:
    /// Reuses a verified durable checkpoint and materializes only any missing SQLite event tail.
    /// @param project Project identity whose event history and projection are recovered.
    /// @param options Cancellation and optional bounded-batch progress callback.
    /// @return Strategy and event counts after recovery, or a history, projection, cancellation, or storage error.
    [[nodiscard]] core::Result<ProjectionRecoverySummary>
    recover(const core::ProjectId& project, ProjectionRecoveryOptions options = {}) {
        return recover_impl(project, false, std::move(options));
    }

    /// Rebuilds the in-memory model and disposable SQLite projection from the complete active event history.
    /// @param project Project identity whose event history and projection are rebuilt.
    /// @return Success after the in-memory and SQLite projections match current history, or the first failure.
    [[nodiscard]] core::Result<void> rebuild(const core::ProjectId& project) {
        // Explicit rebuild callers request repair even when a checkpoint looks current; normal project open uses recover.
        auto rebuilt = recover_impl(project, true, {});
        if (!rebuilt)
            return std::unexpected(rebuilt.error());
        return {};
    }

private:
    /// Validates a durable checkpoint, then restores memory from bounded history batches and persists only its tail.
    /// @param project Project identity whose event history and projection are recovered.
    /// @param force_full_rebuild Whether callers explicitly require an empty SQLite projection before materialization.
    /// @param options Cancellation and optional progress callback kept alive through the synchronous history scan.
    /// @return Recovery strategy and bounded event totals, or an integrity, storage, callback, or cancellation error.
    [[nodiscard]] core::Result<ProjectionRecoverySummary>
    recover_impl(const core::ProjectId& project, bool force_full_rebuild, ProjectionRecoveryOptions options) {
        telemetry::Span span{"projection.recover", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "projections"};
        span.attribute("recode.project.id", project.value());
        const auto cancelled = [] {
            return core::Error::make(core::DiagnosticCode::cancelled, "Project projection recovery was cancelled");
        };
        if (options.cancellation.stop_requested()) {
            span.result("cancelled_before_recovery");
            return std::unexpected(cancelled());
        }

        std::scoped_lock lock(mutex_);
        const auto head = store_->last_revision(project);
        if (!head) {
            span.fail(head.error(), "read_event_history_head");
            return std::unexpected(head.error());
        }
        span.attribute("recode.project.revision.history_head", static_cast<std::int64_t>(head->value));

        std::optional<core::contracts::ProjectionCheckpoint> checkpoint;
        bool checkpoint_is_current{};
        std::string fallback_reason{"checkpoint_missing"};
        if (!force_full_rebuild) {
            const auto loaded = projection_store_->checkpoint_state(project);
            if (!loaded) {
                fallback_reason = "checkpoint_unreadable";
            } else if (*loaded) {
                checkpoint = **loaded;
                if (checkpoint->revision.value > head->value) {
                    fallback_reason = "checkpoint_ahead_of_history";
                } else {
                    const auto position = store_->history_position(project, checkpoint->revision);
                    if (!position) {
                        span.fail(position.error(), "verify_checkpoint_history_prefix");
                        return std::unexpected(position.error());
                    }
                    if (!*position) {
                        fallback_reason = "checkpoint_not_at_event_boundary";
                    } else {
                        const auto& exact_prefix = **position;
                        const auto expected_branch =
                            core::contracts::projection_branch_identity(project, exact_prefix.prefix_identity);
                        if (checkpoint->project != project ||
                            checkpoint->last_event_id != exact_prefix.last_event_id ||
                            checkpoint->log_prefix_identity != exact_prefix.prefix_identity ||
                            checkpoint->branch_identity != expected_branch) {
                            fallback_reason = "checkpoint_history_branch_mismatch";
                        } else {
                            const auto current = projection_store_->checkpoint_state_is_current(*checkpoint);
                            if (!current) {
                                fallback_reason = "checkpoint_object_manifest_unavailable";
                            } else if (!*current) {
                                fallback_reason = "checkpoint_schema_resolver_or_object_manifest_stale";
                            } else {
                                checkpoint_is_current = true;
                                fallback_reason.clear();
                            }
                        }
                    }
                }
            }
        } else {
            fallback_reason = "explicit_full_rebuild";
        }

        if (options.cancellation.stop_requested()) {
            span.result("cancelled_before_materialization");
            return std::unexpected(cancelled());
        }
        if (checkpoint_is_current && checkpoint->revision.value == head->value) {
            auto restored = projection_->restore_verified_checkpoint(*checkpoint);
            if (!restored) {
                span.attribute("recode.projection.recovery.failure_stage", "restore_verified_checkpoint");
                span.fail(restored.error(), "restore_verified_checkpoint");
                return std::unexpected(restored.error());
            }
            if (*restored) {
                const auto durable_head = projection_store_->checkpoint(project);
                if (!durable_head || durable_head->value != head->value) {
                    const auto error = durable_head
                                           ? core::Error::make(
                                                 core::DiagnosticCode::projection_failure,
                                                 "Durable SQLite projection checkpoint changed during restoration")
                                           : durable_head.error();
                    span.fail(error, "validate_restored_checkpoint");
                    return std::unexpected(error);
                }
                ProjectionRecoverySummary summary;
                summary.strategy = ProjectionRecoveryStrategy::verified_projection;
                summary.final_revision = *head;
                span.attribute("recode.projection.recovery.events_read_for_memory", std::int64_t{0});
                span.attribute("recode.projection.recovery.events_persisted_to_sqlite", std::int64_t{0});
                span.attribute("recode.projection.recovery.batch_count", std::int64_t{0});
                span.attribute("recode.projection.recovery.fast_path", true);
                span.attribute("recode.project.revision.checkpoint_after",
                               static_cast<std::int64_t>(summary.final_revision.value));
                span.result("verified_projection_restored_without_history_replay");
                telemetry::log(
                    telemetry::Severity::info, "projections",
                    "Project read model restored from the verified SQLite checkpoint without replaying history",
                    std::array{telemetry::Field{"recode.project.id", project.value()},
                               telemetry::Field{"recode.projection.recovery.strategy",
                                                std::string{"verified_projection"}},
                               telemetry::Field{"recode.projection.recovery.events_read_for_memory", std::int64_t{0}},
                               telemetry::Field{"recode.projection.recovery.fast_path", true},
                               telemetry::Field{"recode.project.revision.checkpoint_after",
                                                static_cast<std::int64_t>(summary.final_revision.value)}});
                return summary;
            }
        }
        if (!checkpoint_is_current) {
            const auto reset = projection_store_->reset_for_rebuild(project);
            if (!reset) {
                span.attribute("recode.projection.recovery.fallback_reason", fallback_reason);
                span.fail(reset.error(), "reset_disposable_projection");
                return std::unexpected(reset.error());
            }
        }

        ProjectionRecoverySummary summary;
        summary.strategy = !checkpoint_is_current
                               ? ProjectionRecoveryStrategy::full_rebuild
                               : (checkpoint->revision.value == head->value
                                      ? ProjectionRecoveryStrategy::verified_projection
                                      : ProjectionRecoveryStrategy::tail_replay);
        const auto durable_revision = checkpoint_is_current ? checkpoint->revision.value : 0U;
        span.attribute("recode.projection.recovery.strategy",
                       projection_recovery_strategy_name(summary.strategy));
        span.attribute("recode.projection.recovery.fallback_reason", fallback_reason);
        span.attribute("recode.project.revision.checkpoint_before",
                       static_cast<std::int64_t>(checkpoint_is_current ? checkpoint->revision.value : 0U));
        telemetry::Span read_span{"projection.recover.read_history", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "event_store"};
        telemetry::Span apply_span{"projection.recover.apply_history", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "projections"};
        telemetry::Span persist_span{"projection.recover.persist_tail", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "storage"};
        std::uint64_t last_read_sequence{};
        const core::contracts::EventHistoryReader read_history = [&](
            const core::contracts::EventBatchVisitor& visitor) -> core::Result<void> {
            return store_->for_each_batch_with_position(
                project, core::Revision{1U}, core::contracts::target_event_chunk_count,
                [&](std::span<const core::events::EventEnvelope> events,
                    const core::contracts::EventHistoryPosition& history_position) -> core::Result<void> {
                    if (options.cancellation.stop_requested())
                        return std::unexpected(cancelled());
                    for (const auto& event : events) {
                        if (event.project != project || event.global_sequence <= last_read_sequence ||
                            event.global_sequence > head->value) {
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "Project history contains a wrong project identity or discontinuous event order"));
                        }
                        last_read_sequence = event.global_sequence;
                    }
                    if (const auto applied = visitor(events); !applied) {
                        apply_span.fail(applied.error(), "event_batch_apply");
                        return std::unexpected(applied.error());
                    }
                    const auto first_pending = std::ranges::upper_bound(
                        events, durable_revision, std::ranges::less{}, &core::events::EventEnvelope::global_sequence);
                    const auto tail = events.subspan(static_cast<std::size_t>(first_pending - events.begin()));
                    if (!tail.empty()) {
                        if (const auto persisted = projection_store_->persist_batch(tail, history_position); !persisted) {
                            persist_span.fail(persisted.error(), "event_batch_persist");
                            return std::unexpected(persisted.error());
                        }
                        summary.events_persisted_to_sqlite += static_cast<std::uint64_t>(tail.size());
                    }
                    summary.events_read_for_memory += static_cast<std::uint64_t>(events.size());
                    ++summary.batches_processed;
                    if (options.progress) {
                        const ProjectionRecoveryProgress progress{
                            summary.events_read_for_memory, summary.batches_processed,
                            events.empty() ? core::Revision{last_read_sequence}
                                           : core::Revision{events.back().global_sequence}};
                        try {
                            options.progress(progress);
                        } catch (const std::exception&) {
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::projection_failure,
                                "Project projection progress callback failed",
                                "Retry recovery without a throwing progress callback."));
                        } catch (...) {
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::projection_failure,
                                "Project projection progress callback failed with an unknown exception",
                                "Retry recovery without a throwing progress callback."));
                        }
                    }
                    return {};
                });
        };
        if (const auto rebuilt = projection_->rebuild_stream(read_history, options.cancellation); !rebuilt) {
            read_span.fail(rebuilt.error(), "history_stream");
            span.attribute("recode.projection.recovery.failure_stage", "stream_apply_or_persist");
            span.fail(rebuilt.error(), "stream_apply_or_persist");
            return std::unexpected(rebuilt.error());
        }
        if (last_read_sequence != head->value || projection_->checkpoint().value != head->value) {
            const auto error = core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Recovered project projection revision does not match the authoritative event-history head");
            span.attribute("recode.projection.recovery.last_streamed_sequence",
                           static_cast<std::int64_t>(last_read_sequence));
            span.fail(error, "validate_recovered_revision");
            return std::unexpected(error);
        }
        read_span.attribute("recode.projection.recovery.events_read_for_memory",
                            static_cast<std::int64_t>(summary.events_read_for_memory));
        read_span.attribute("recode.projection.recovery.batch_count",
                            static_cast<std::int64_t>(summary.batches_processed));
        read_span.result("streamed");
        apply_span.attribute("recode.projection.recovery.events_read_for_memory",
                             static_cast<std::int64_t>(summary.events_read_for_memory));
        apply_span.result("rebuilt");
        persist_span.attribute("recode.projection.recovery.events_persisted_to_sqlite",
                               static_cast<std::int64_t>(summary.events_persisted_to_sqlite));
        persist_span.attribute("recode.projection.recovery.batch_count",
                               static_cast<std::int64_t>(summary.batches_processed));
        persist_span.result(summary.events_persisted_to_sqlite == 0U ? "no_tail" : "tail_persisted");
        if (summary.events_persisted_to_sqlite != 0U) {
            telemetry::Span flush_span{"projection.recover.flush", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "storage"};
            if (const auto flushed = projection_store_->flush(); !flushed) {
                flush_span.fail(flushed.error(), "passive_checkpoint");
                span.attribute("recode.projection.recovery.failure_stage", "flush");
                span.fail(flushed.error(), "flush");
                return std::unexpected(flushed.error());
            }
            flush_span.result("passive_checkpoint_requested");
        }
        const auto durable_head = projection_store_->checkpoint(project);
        if (!durable_head || durable_head->value != head->value) {
            const auto error = durable_head
                                   ? core::Error::make(
                                         core::DiagnosticCode::projection_failure,
                                         "Durable SQLite projection checkpoint does not match the event-history head")
                                   : durable_head.error();
            span.fail(error, "validate_durable_revision");
            return std::unexpected(error);
        }
        summary.final_revision = *head;
        span.attribute("recode.projection.recovery.events_read_for_memory",
                       static_cast<std::int64_t>(summary.events_read_for_memory));
        span.attribute("recode.projection.recovery.events_persisted_to_sqlite",
                       static_cast<std::int64_t>(summary.events_persisted_to_sqlite));
        span.attribute("recode.projection.recovery.batch_count",
                       static_cast<std::int64_t>(summary.batches_processed));
        span.attribute("recode.project.revision.checkpoint_after",
                       static_cast<std::int64_t>(summary.final_revision.value));
        span.result(projection_recovery_strategy_name(summary.strategy));
        telemetry::log(telemetry::Severity::info, "projections", "Project projection recovered from event history",
                       std::array{telemetry::Field{"recode.project.id", project.value()},
                                  telemetry::Field{"recode.projection.recovery.strategy",
                                                   std::string{projection_recovery_strategy_name(summary.strategy)}},
                                  telemetry::Field{"recode.projection.recovery.events_read_for_memory",
                                                   static_cast<std::int64_t>(summary.events_read_for_memory)},
                                  telemetry::Field{"recode.projection.recovery.events_persisted_to_sqlite",
                                                   static_cast<std::int64_t>(summary.events_persisted_to_sqlite)},
                                  telemetry::Field{"recode.project.revision.checkpoint_after",
                                                   static_cast<std::int64_t>(summary.final_revision.value)}});
        return summary;
    }

    /// Serializes event commits with their corresponding projection updates.
    std::mutex mutex_;
    /// The store associated with this projection coordinator.
    std::shared_ptr<core::contracts::IEventStore> store_;
    /// Software-model projection updated by committed events.
    std::shared_ptr<core::contracts::IProjection> projection_;
    /// SQLite store that persists the current project projections.
    std::shared_ptr<core::contracts::IProjectionStore> projection_store_;
    /// Event bus used to publish committed project changes.
    std::shared_ptr<core::contracts::IEventBus> bus_;
};

} // namespace recode::runtime::projections
