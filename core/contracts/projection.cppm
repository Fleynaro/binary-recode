// Module purpose: This module declares the event-applied projection storage boundary. It keeps shared callers
// independent of runtime infrastructure so implementations can be composed or replaced without changing the core
// interface.
export module recode.core.contracts.projection;

import std;
import recode.core.events.event;
import recode.core.contracts.event_store;
import recode.core.identifiers;
import recode.core.diagnostics;
import recode.core.contracts.operation;
import recode.core.digest;

export namespace recode::core::contracts {

/// Captures the exact authoritative history and object set represented by a durable projection.
struct ProjectionCheckpoint final {
    /// Project whose replaceable current-state rows are represented.
    ProjectId project;
    /// Global event sequence fully applied by the durable projection transaction.
    Revision revision;
    /// Stable identity of the final event; absent only for the empty event history.
    std::optional<EventId> last_event_id;
    /// Branch identity derived from project identity and the exact verified event-log prefix.
    std::string branch_identity;
    /// SHA-256 identity of every committed event through revision, independent of a sequence-only match.
    std::string log_prefix_identity;
    /// Active SQLite projection schema version that produced these materialized rows.
    std::uint32_t schema_version{};
    /// Active reducer/resolver version that produced these materialized rows.
    std::uint32_t resolver_version{};
    /// Digest of the active immutable object references represented by the projection.
    std::string object_manifest_identity;
};

/// Derives a branch identity from one project and its exact authoritative history prefix.
/// @param project Project identifier that scopes one event history.
/// @param prefix_identity SHA-256 identity of the complete verified history prefix.
/// @return Stable SHA-256 branch identity that cannot match another project or a different event prefix.
[[nodiscard]] inline std::string projection_branch_identity(const ProjectId& project,
                                                            std::string_view prefix_identity) {
    std::string canonical{"recode-projection-branch-v1"};
    const auto append_field = [&canonical](std::string_view field) {
        canonical.append(std::to_string(field.size()));
        canonical.push_back(':');
        canonical.append(field);
        canonical.push_back('|');
    };
    append_field(project.value());
    append_field(prefix_identity);
    return sha256_digest_hex(canonical);
}

/// Applies committed state events to a replaceable current query model.
class IProjection {
public:
    /// Releases a projection through its contract.
    virtual ~IProjection() = default;

    /// Applies one event idempotently and advances the checkpoint.
    /// @param event Committed event envelope to encode, apply, or inspect.
    [[nodiscard]] virtual Result<void> apply(const events::EventEnvelope& event) = 0;

    /// Applies a committed batch in global-sequence order as one complete query-head transition.
    /// @param events Committed event envelopes considered by this operation.
    /// @param cancellation Optional cooperative stop request observed before and between event reductions.
    /// @return Success after the entire batch is visible, or a diagnostic after preserving the prior state and
    /// checkpoint. A cancellation request rolls back the complete batch.
    [[nodiscard]] virtual Result<void> apply_batch(std::span<const events::EventEnvelope> events,
                                                   CancellationQuery cancellation = {}) = 0;

    /// Returns the last event sequence applied to the projection.
    [[nodiscard]] virtual Revision checkpoint() const = 0;

    /// Restores a queryable projection from an already verified durable checkpoint without replaying its full history.
    /// @param checkpoint Exact checkpoint whose schema, event-log prefix, and objects were verified by the store.
    /// @return True when this implementation can serve its reads from the durable projection, false when it must
    ///         rebuild its own state from history.
    /// The default preserves in-memory-only projection behavior. Durable implementations may restore only the small
    /// checkpoint cursor and query current rows directly from their persistent store.
    [[nodiscard]] virtual Result<bool> restore_verified_checkpoint(const ProjectionCheckpoint& checkpoint) {
        static_cast<void>(checkpoint);
        return false;
    }

    /// Advances a durable-backed read head after a bulk projection commit without hydrating every committed entity.
    /// @param checkpoint Exact checkpoint just committed by the durable projection store.
    /// @return True when this projection can use its durable reader for current rows, false when event reduction is
    ///         still required to preserve its in-memory model semantics.
    /// The default retains ordinary event-reducer behavior. Implementations may use this only when their durable
    /// current-state tables are already queryable and no existing in-memory rows would be lost.
    [[nodiscard]] virtual Result<bool> advance_from_durable_checkpoint(const ProjectionCheckpoint& checkpoint) {
        static_cast<void>(checkpoint);
        return false;
    }

    /// Rebuilds the projection from an empty state and supplied history.
    /// @param events Committed event envelopes considered by this operation.
    [[nodiscard]] virtual Result<void> rebuild(std::span<const events::EventEnvelope> events) = 0;

    /// Rebuilds from a sequential event source, allowing implementations to hold only one bounded batch at a time.
    /// @param read_history Source that invokes its visitor with ordered, hydrated history batches.
    /// @param cancellation Stop request checked between batches by streaming implementations.
    /// @return Success after the source is fully consumed, or the first read, projection, or rebuild diagnostic.
    /// The default preserves compatibility by materializing history; scalable implementations should override it.
    [[nodiscard]] virtual Result<void> rebuild_stream(const EventHistoryReader& read_history,
                                                       CancellationQuery cancellation = {}) {
        std::vector<events::EventEnvelope> history;
        const EventBatchVisitor collect = [&history, cancellation](std::span<const events::EventEnvelope> batch) {
            if (cancellation.stop_requested())
                return Result<void>{std::unexpected(
                    Error::make(DiagnosticCode::cancelled, "Projection history rebuild was cancelled"))};
            history.insert(history.end(), batch.begin(), batch.end());
            return Result<void>{};
        };
        if (const auto loaded = read_history(collect); !loaded)
            return std::unexpected(loaded.error());
        return rebuild(history);
    }
};

/// Provides optional durable materialization for a projection implementation.
class IProjectionStore {
public:
    /// Releases a projection store through its contract.
    virtual ~IProjectionStore() = default;

    /// Opens or initializes the current projection.
    /// @param project Project identity that scopes this operation.
    [[nodiscard]] virtual Result<void> open(const ProjectId& project) = 0;

    /// Persists one applied event and its checkpoint.
    /// @param event Committed event envelope to encode, apply, or inspect.
    [[nodiscard]] virtual Result<void> persist(const events::EventEnvelope& event) = 0;

    /// Persists a committed batch in input order, allowing durable stores to group its writes.
    /// @param events Committed event envelopes whose durable records and checkpoint must be advanced.
    /// @return Success after the batch is stored, or the first persistence error; callers must retry with the same
    /// event identities because an implementation may have persisted a prefix before reporting failure.
    [[nodiscard]] virtual Result<void> persist_batch(std::span<const events::EventEnvelope> events) {
        // Keep the fallback compatible with stores that only support per-event writes; optimized stores can override
        // this boundary to make their batch durable atomically.
        for (const auto& event : events) {
            if (const auto persisted = persist(event); !persisted)
                return std::unexpected(persisted.error());
        }
        return {};
    }

    /// Persists a batch using the already verified event-log position for its final envelope when available.
    /// @param events Committed event envelopes whose durable records and checkpoint must be advanced.
    /// @param history_position Exact history boundary produced by the event-store visitor, or empty for ordinary writes.
    /// @return Success after the batch is stored, or the first persistence error.
    [[nodiscard]] virtual Result<void>
    persist_batch(std::span<const events::EventEnvelope> events,
                  const std::optional<EventHistoryPosition>& history_position) {
        // Streaming recovery already holds a verified position while the event-log read lock is active; stores that
        // do not need that optimization can keep their original batch implementation.
        static_cast<void>(history_position);
        return persist_batch(events);
    }

    /// Reads the exact durable history identity stored beside the replaceable projection rows.
    /// @param project Project identity that scopes this operation.
    /// @return Persisted checkpoint metadata, empty when no verified checkpoint exists, or a storage diagnostic.
    [[nodiscard]] virtual Result<std::optional<ProjectionCheckpoint>>
    checkpoint_state(const ProjectId& project) const = 0;

    /// Verifies active schema/resolver versions and that the checkpoint's object manifest matches current projection
    /// metadata. Immutable object contents are validated when a query reads their requested ranges, not by scanning
    /// every object during project startup.
    /// @param checkpoint Persisted metadata to compare with this store's current materialized object manifest.
    /// @return True only when the checkpoint and active projection metadata match; false selects a safe rebuild.
    [[nodiscard]] virtual Result<bool>
    checkpoint_state_is_current(const ProjectionCheckpoint& checkpoint) const = 0;

    /// Discards this derived database so a complete active-history materialization can restart from a clean state.
    /// @param project Project identity that will be reopened after the disposable database is removed.
    /// @return Success after the empty projection schema is initialized, or an I/O/SQLite diagnostic.
    [[nodiscard]] virtual Result<void> reset_for_rebuild(const ProjectId& project) = 0;

    /// Returns the durable projection checkpoint.
    /// @param project Project identity that scopes this operation.
    [[nodiscard]] virtual Result<Revision> checkpoint(const ProjectId& project) const = 0;

    /// Performs an explicit projection-store flush or maintenance checkpoint after a replay or caller-selected boundary.
    /// A durable `persist_batch` implementation must satisfy its own commit guarantee before it returns; this method
    /// is not implicitly required after every committed event batch.
    [[nodiscard]] virtual Result<void> flush() = 0;
};

} // namespace recode::core::contracts
