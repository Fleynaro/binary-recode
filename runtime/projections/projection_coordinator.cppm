// Module purpose: This module applies each committed event to registered read models as one coordinated step, keeping
// query views aligned with event history.
export module recode.runtime.projections.coordinator;

import std;
import recode.core;
import recode.core.contracts.event_bus;
import recode.core.contracts.event_store;
import recode.core.contracts.projection;
import recode.runtime.telemetry;

namespace recode::runtime::projections {
namespace {

/// Records a bounded commit-stage failure and distinguishes post-append recovery from an uncommitted rejection.
/// @param cause Diagnostic returned by the event or projection boundary.
/// @param stage Low-cardinality coordinator stage where the failure happened.
/// @param append_committed Whether the authoritative event history already accepted this batch.
/// @param span Active coordinator span that owns the structured outcome.
/// @return Original failure before append, or a machine-readable committed-but-pending diagnostic afterward.
[[nodiscard]] recode::core::Error record_commit_failure(const recode::core::Error& cause, std::string_view stage,
                                                        bool append_committed, recode::runtime::telemetry::Span& span) {
    using recode::runtime::telemetry::Field;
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
                              ? recode::runtime::telemetry::Severity::warning
                              : recode::runtime::telemetry::Severity::error;
    recode::runtime::telemetry::log(severity, "projections", "Project event commit did not publish a new read head",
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
        telemetry::Span span{"projection.commit", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "projections"};
        const auto lock_wait_started = std::chrono::steady_clock::now();
        span.attribute("recode.project.id", project.value());
        span.attribute("recode.projection.commit.event_count", static_cast<std::int64_t>(drafts.size()));
        std::scoped_lock lock(mutex_);
        const auto lock_wait = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - lock_wait_started);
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
        for (const auto& event : append->batch.events) {
            if (const auto persisted = projection_store_->persist(event); !persisted) {
                persist_span.attribute("recode.event.sequence", static_cast<std::int64_t>(event.global_sequence));
                persist_span.attribute("recode.event.type", event.event_type);
                persist_span.fail(persisted.error().message);
                return std::unexpected(record_commit_failure(persisted.error(), "projection_persist", true, span));
            }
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
        auto stream = store_->read(project, core::Revision{1});
        if (!stream) {
            read_span.fail(stream.error().message);
            span.attribute("recode.projection.rebuild.failure_stage", "read_history");
            span.fail("Projection rebuild could not read event history");
            return std::unexpected(stream.error());
        }
        read_span.attribute("recode.projection.rebuild.event_count", static_cast<std::int64_t>(stream->events.size()));
        read_span.result("loaded");
        telemetry::Span apply_span{"projection.rebuild.apply_history", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "projections"};
        if (const auto result = projection_->rebuild(stream->events); !result) {
            apply_span.fail(result.error().message);
            span.attribute("recode.projection.rebuild.failure_stage", "apply_history");
            span.fail("Projection rebuild could not apply event history");
            return std::unexpected(result.error());
        }
        apply_span.result("rebuilt");
        telemetry::Span persist_span{"projection.rebuild.persist_history", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "storage"};
        persist_span.attribute("recode.projection.rebuild.event_count", static_cast<std::int64_t>(stream->events.size()));
        for (std::size_t index = 0; index < stream->events.size(); ++index) {
            const auto& event = stream->events[index];
            if (const auto persisted = projection_store_->persist(event); !persisted) {
                persist_span.attribute("recode.projection.rebuild.failure_event_index", static_cast<std::int64_t>(index));
                persist_span.attribute("recode.event.sequence", static_cast<std::int64_t>(event.global_sequence));
                persist_span.attribute("recode.event.type", event.event_type);
                persist_span.fail(persisted.error().message);
                span.attribute("recode.projection.rebuild.failure_stage", "persist_history");
                span.fail("Projection rebuild could not persist a replayed event");
                return std::unexpected(persisted.error());
            }
        }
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
        span.attribute("recode.projection.rebuild.event_count", static_cast<std::int64_t>(stream->events.size()));
        span.attribute("recode.project.revision.checkpoint_after",
                       static_cast<std::int64_t>(projection_->checkpoint().value));
        span.result("full_history_rebuilt");
        telemetry::log(telemetry::Severity::info, "projections", "Project projection rebuilt from full history",
                       std::array{telemetry::Field{"recode.project.id", project.value()},
                                  telemetry::Field{"recode.projection.rebuild.strategy",
                                                   std::string{"full_history_rebuild"}},
                                  telemetry::Field{"recode.projection.rebuild.event_count",
                                                   static_cast<std::int64_t>(stream->events.size())},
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
