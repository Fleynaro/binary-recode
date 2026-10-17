// Module purpose: This module applies each committed event to registered read models as one coordinated step, keeping
// query views aligned with event history.
export module recode.runtime.projections.coordinator;

import std;

import recode.core;
import recode.core.contracts.event_bus;
import recode.core.contracts.event_store;
import recode.core.contracts.projection;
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

} // namespace

} // namespace recode::runtime::projections

export namespace recode::runtime::projections {

namespace core = recode::core;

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
           std::optional<core::Revision> expected = std::nullopt) {
        const auto lock_wait_started = std::chrono::steady_clock::now();
        std::unique_lock lock(mutex_);
        const auto lock_wait = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - lock_wait_started);
        return commit_locked(project, drafts, expected, lock_wait);
    }

    /// Commits a large logical operation as ordered bounded frames under one serialized writer lane.
    /// @param project Project identity that scopes this operation.
    /// @param drafts Ordered event drafts split only at complete event boundaries.
    /// @param expected Expected project revision checked before the first chunk when supplied.
    /// @return Compact summary after all chunks publish, or a retryable partial-operation diagnostic.
    [[nodiscard]] core::Result<core::contracts::ChunkedCommitSummary>
    commit_chunked(const core::ProjectId& project, std::span<const core::events::EventDraft> drafts,
                   std::optional<core::Revision> expected = std::nullopt) {
        telemetry::Span span{"projection.commit_chunked", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "projections"};
        span.attribute("recode.project.id", project.value());
        span.attribute("recode.projection.commit.input_event_count", static_cast<std::int64_t>(drafts.size()));
        const auto lock_wait_started = std::chrono::steady_clock::now();
        std::unique_lock lock(mutex_);
        const auto lock_wait = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - lock_wait_started);
        span.attribute("recode.projection.commit.writer_lock_wait_ms", static_cast<std::int64_t>(lock_wait.count()));
        auto current = store_->last_revision(project);
        if (!current) {
            span.fail(current.error(), "read_initial_head");
            return std::unexpected(current.error());
        }
        core::contracts::ChunkedCommitSummary summary{*current, *current, 0U, 0U};
        if (drafts.empty()) {
            // Preserve the ordinary append path's validation and no-op semantics without inventing a physical chunk.
            const auto committed = commit_locked(project, drafts, expected, lock_wait);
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
            auto committed = commit_locked(project, chunk, chunk_expected, chunk_lock_wait);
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
        span.attribute("recode.project.revision.committed", static_cast<std::int64_t>(summary.committed_revision.value));
        span.result("all_chunks_published");
        return summary;
    }

private:
    /// Performs one frame's projection lifecycle while the caller owns the coordinator's writer lock.
    /// @param project Project identity that scopes this operation.
    /// @param drafts Event drafts to append and apply in one atomic frame.
    /// @param expected Expected current project revision for optimistic concurrency.
    /// @param lock_wait Duration spent acquiring the writer lock for this logical operation.
    /// @return Append result after projection visibility and event notification, or a stage-specific diagnostic.
    [[nodiscard]] core::Result<core::contracts::AppendResult>
    commit_locked(const core::ProjectId& project, std::span<const core::events::EventDraft> drafts,
                  std::optional<core::Revision> expected, std::chrono::milliseconds lock_wait) {
        telemetry::Span span{"projection.commit", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "projections"};
        span.attribute("recode.project.id", project.value());
        span.attribute("recode.projection.commit.event_count", static_cast<std::int64_t>(drafts.size()));
        span.attribute("recode.projection.commit.writer_lock_wait_ms", static_cast<std::int64_t>(lock_wait.count()));
        telemetry::Span head_span{"projection.commit.read_head", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "projections"};
        auto current = store_->last_revision(project);
        if (!current) {
            head_span.fail(current.error().message);
            return std::unexpected(record_commit_failure(current.error(), "read_head", false, span));
        }
        head_span.attribute("recode.project.revision", static_cast<std::int64_t>(current->value));
        head_span.result("loaded");
        span.attribute("recode.project.revision.before", static_cast<std::int64_t>(current->value));
        if (expected && expected->value != current->value)
            return std::unexpected(
                record_commit_failure(core::Error::make(core::DiagnosticCode::conflict,
                                                        "Project revision changed before commit (expected " +
                                                            std::to_string(expected->value) + ", current " +
                                                            std::to_string(current->value) + ")",
                                                        "Recapture a current immutable project snapshot."),
                                      "revision_check", false, span));
        if (expected)
            span.attribute("recode.project.revision.expected", static_cast<std::int64_t>(expected->value));
        telemetry::Span append_span{"projection.commit.append", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "projections"};
        auto append = store_->append(project, drafts);
        if (!append) {
            append_span.fail(append.error().message);
            return std::unexpected(record_commit_failure(append.error(), "append", false, span));
        }
        append_span.attribute("recode.projection.commit.returned_event_count",
                              static_cast<std::int64_t>(append->batch.events.size()));
        append_span.attribute("recode.project.revision.previous", static_cast<std::int64_t>(append->previous_revision.value));
        append_span.attribute("recode.project.revision.committed",
                              static_cast<std::int64_t>(append->committed_revision.value));
        const bool history_advanced = append->committed_revision.value > append->previous_revision.value;
        append_span.attribute("recode.projection.commit.history_advanced", history_advanced);
        append_span.attribute("recode.projection.commit.idempotent_replay",
                              !drafts.empty() && !history_advanced);
        append_span.result(history_advanced ? "appended" : "idempotent_replay_or_empty");
        span.attribute("recode.projection.commit.returned_event_count",
                       static_cast<std::int64_t>(append->batch.events.size()));
        span.attribute("recode.project.revision.committed", static_cast<std::int64_t>(append->committed_revision.value));
        span.attribute("recode.projection.commit.history_advanced", history_advanced);
        span.attribute("recode.projection.commit.idempotent_replay", !drafts.empty() && !history_advanced);

        // Persist and flush the authoritative batch before advancing the visible query projection. A later failure
        // therefore leaves readers on the previous complete revision until the same batch is retried or replayed.
        telemetry::Span persist_span{"projection.commit.sqlite_persist", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "storage"};
        persist_span.attribute("recode.projection.commit.event_count",
                               static_cast<std::int64_t>(append->batch.events.size()));
        if (const auto persisted = projection_store_->persist_batch(append->batch.events); !persisted) {
            persist_span.fail(persisted.error().message);
            return std::unexpected(record_commit_failure(persisted.error(), "projection_persist", true, span));
        }
        persist_span.result("persisted");
        telemetry::Span flush_span{"projection.commit.sqlite_flush", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "storage"};
        if (const auto flushed = projection_store_->flush(); !flushed) {
            flush_span.fail(flushed.error().message);
            return std::unexpected(record_commit_failure(flushed.error(), "projection_flush", true, span));
        }
        flush_span.result("passive_checkpoint_requested");
        telemetry::Span apply_span{"projection.commit.apply", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "projections"};
        apply_span.attribute("recode.projection.commit.event_count",
                             static_cast<std::int64_t>(append->batch.events.size()));
        // The event log and SQLite projection are already durable. Do not pass caller cancellation into this step:
        // the visible in-memory head must catch up to the same revision or report a recoverable projection failure.
        if (const auto applied = projection_->apply_batch(append->batch.events); !applied) {
            apply_span.fail(applied.error().message);
            return std::unexpected(record_commit_failure(applied.error(), "projection_apply", true, span));
        }
        apply_span.result("applied");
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
                                  telemetry::Field{"recode.projection.commit.outcome", std::string{"published"}}});
        return append;
    }

public:
    /// Rebuilds the in-memory and durable projection from event history.
    /// @param project Project identity that scopes this operation.
    [[nodiscard]] core::Result<void> rebuild(const core::ProjectId& project) {
        telemetry::Span span{"projection.rebuild", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "projections"};
        span.attribute("recode.project.id", project.value());
        span.attribute("recode.projection.rebuild.strategy", "full_history_rebuild");
        span.attribute("recode.project.revision.checkpoint_before",
                       static_cast<std::int64_t>(projection_->checkpoint().value));
        std::scoped_lock lock(mutex_);
        telemetry::Span read_span{"projection.rebuild.read_history", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "event_store"};
        telemetry::Span apply_span{"projection.rebuild.apply_history", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "projections"};
        telemetry::Span persist_span{"projection.rebuild.persist_history", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "storage"};
        std::size_t event_count{};
        std::size_t batch_count{};
        const core::contracts::EventHistoryReader read_history = [&](
            const core::contracts::EventBatchVisitor& visitor) -> core::Result<void> {
            return store_->for_each_batch(
                project, core::Revision{1U}, core::contracts::target_event_chunk_count,
                [&](std::span<const core::events::EventEnvelope> events) -> core::Result<void> {
                    read_span.attribute("recode.projection.rebuild.event_count",
                                        static_cast<std::int64_t>(event_count + events.size()));
                    if (const auto applied = visitor(events); !applied) {
                        apply_span.fail(applied.error(), "event_batch_apply");
                        return std::unexpected(applied.error());
                    }
                    if (const auto persisted = projection_store_->persist_batch(events); !persisted) {
                        persist_span.fail(persisted.error(), "event_batch_persist");
                        return std::unexpected(persisted.error());
                    }
                    event_count += events.size();
                    ++batch_count;
                    return {};
                });
        };
        if (const auto rebuilt = projection_->rebuild_stream(read_history); !rebuilt) {
            read_span.fail(rebuilt.error(), "history_stream");
            span.attribute("recode.projection.rebuild.failure_stage", "stream_apply_or_persist");
            span.fail("Projection rebuild could not stream, apply, or persist event history");
            return std::unexpected(rebuilt.error());
        }
        read_span.attribute("recode.projection.rebuild.event_count", static_cast<std::int64_t>(event_count));
        read_span.attribute("recode.projection.rebuild.batch_count", static_cast<std::int64_t>(batch_count));
        read_span.result("streamed");
        apply_span.attribute("recode.projection.rebuild.event_count", static_cast<std::int64_t>(event_count));
        apply_span.result("rebuilt");
        persist_span.attribute("recode.projection.rebuild.event_count", static_cast<std::int64_t>(event_count));
        persist_span.attribute("recode.projection.rebuild.batch_count", static_cast<std::int64_t>(batch_count));
        persist_span.result("persisted");
        telemetry::Span flush_span{"projection.rebuild.flush", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "storage"};
        if (const auto flushed = projection_store_->flush(); !flushed) {
            flush_span.fail(flushed.error().message);
            span.attribute("recode.projection.rebuild.failure_stage", "flush");
            span.fail("Projection rebuild checkpoint flush failed");
            return flushed;
        }
        flush_span.result("passive_checkpoint_requested");
        span.attribute("recode.projection.rebuild.event_count", static_cast<std::int64_t>(event_count));
        span.attribute("recode.project.revision.checkpoint_after",
                       static_cast<std::int64_t>(projection_->checkpoint().value));
        span.result("full_history_rebuilt");
        telemetry::log(telemetry::Severity::info, "projections", "Project projection rebuilt from full history",
                       std::array{telemetry::Field{"recode.project.id", project.value()},
                                  telemetry::Field{"recode.projection.rebuild.strategy",
                                                   std::string{"full_history_rebuild"}},
                                  telemetry::Field{"recode.projection.rebuild.event_count",
                                                   static_cast<std::int64_t>(event_count)},
                                  telemetry::Field{"recode.project.revision.checkpoint_after",
                                                   static_cast<std::int64_t>(projection_->checkpoint().value)}});
        return {};
    }

private:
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
