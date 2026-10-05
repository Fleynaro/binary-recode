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
    span.fail(append_committed ? "Committed event batch is awaiting projection publication"
                               : "Projection commit failed before event history committed");
    span.result(outcome);
    const std::array fields{Field{"recode.projection.commit.stage", std::string{stage}},
                            Field{"recode.projection.commit.append_committed", append_committed},
                            Field{"recode.projection.commit.outcome", std::string{outcome}}};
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
        span.attribute("recode.projection.commit.event_count", static_cast<std::int64_t>(drafts.size()));
        std::scoped_lock lock(mutex_);
        auto current = store_->last_revision(project);
        if (!current)
            return std::unexpected(record_commit_failure(current.error(), "read_head", false, span));
        if (expected && expected->value != current->value)
            return std::unexpected(
                record_commit_failure(core::Error::make(core::DiagnosticCode::conflict,
                                                        "Project revision changed before commit (expected " +
                                                            std::to_string(expected->value) + ", current " +
                                                            std::to_string(current->value) + ")",
                                                        "Recapture a current immutable project snapshot."),
                                      "revision_check", false, span));
        auto append = store_->append(project, drafts);
        if (!append)
            return std::unexpected(record_commit_failure(append.error(), "append", false, span));

        // Persist and flush the authoritative batch before advancing the visible query projection. A later failure
        // therefore leaves readers on the previous complete revision until the same batch is retried or replayed.
        for (const auto& event : append->batch.events) {
            if (const auto persisted = projection_store_->persist(event); !persisted)
                return std::unexpected(record_commit_failure(persisted.error(), "projection_persist", true, span));
        }
        if (const auto flushed = projection_store_->flush(); !flushed)
            return std::unexpected(record_commit_failure(flushed.error(), "projection_flush", true, span));
        if (const auto applied = projection_->apply_batch(append->batch.events); !applied)
            return std::unexpected(record_commit_failure(applied.error(), "projection_apply", true, span));
        if (const auto published = bus_->publish(append->batch.events); !published) {
            span.fail("The query projection is published, but event subscriber delivery is incomplete");
            span.result("committed_notification_pending");
            return std::unexpected(published.error());
        }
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
        std::scoped_lock lock(mutex_);
        auto stream = store_->read(project, core::Revision{1});
        if (!stream)
            return std::unexpected(stream.error());
        if (const auto result = projection_->rebuild(stream->events); !result)
            return std::unexpected(result.error());
        for (const auto& event : stream->events)
            if (const auto persisted = projection_store_->persist(event); !persisted)
                return std::unexpected(persisted.error());
        return projection_store_->flush();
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
