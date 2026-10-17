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

export namespace recode::core::contracts {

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
                                                   CancellationToken cancellation = {}) = 0;

    /// Returns the last event sequence applied to the projection.
    [[nodiscard]] virtual Revision checkpoint() const = 0;

    /// Rebuilds the projection from an empty state and supplied history.
    /// @param events Committed event envelopes considered by this operation.
    [[nodiscard]] virtual Result<void> rebuild(std::span<const events::EventEnvelope> events) = 0;

    /// Rebuilds from a sequential event source, allowing implementations to hold only one bounded batch at a time.
    /// @param read_history Source that invokes its visitor with ordered, hydrated history batches.
    /// @return Success after the source is fully consumed, or the first read, projection, or rebuild diagnostic.
    /// The default preserves compatibility by materializing history; scalable implementations should override it.
    [[nodiscard]] virtual Result<void> rebuild_stream(const EventHistoryReader& read_history) {
        std::vector<events::EventEnvelope> history;
        const EventBatchVisitor collect = [&history](std::span<const events::EventEnvelope> batch) {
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

    /// Returns the durable projection checkpoint.
    /// @param project Project identity that scopes this operation.
    [[nodiscard]] virtual Result<Revision> checkpoint(const ProjectId& project) const = 0;

    /// Performs an explicit projection-store flush or maintenance checkpoint after a replay or caller-selected boundary.
    /// A durable `persist_batch` implementation must satisfy its own commit guarantee before it returns; this method
    /// is not implicitly required after every committed event batch.
    [[nodiscard]] virtual Result<void> flush() = 0;
};

} // namespace recode::core::contracts
