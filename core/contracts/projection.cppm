// Module purpose: This module declares the event-applied projection storage boundary. It keeps shared callers
// independent of runtime infrastructure so implementations can be composed or replaced without changing the core
// interface.
export module recode.core.contracts.projection;

import std;
import recode.core.events.event;
import recode.core.identifiers;
import recode.core.diagnostics;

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
    /// On failure, implementations must preserve the complete prior state and checkpoint.
    [[nodiscard]] virtual Result<void> apply_batch(std::span<const events::EventEnvelope> events) = 0;

    /// Returns the last event sequence applied to the projection.
    [[nodiscard]] virtual Revision checkpoint() const = 0;

    /// Rebuilds the projection from an empty state and supplied history.
    /// @param events Committed event envelopes considered by this operation.
    [[nodiscard]] virtual Result<void> rebuild(std::span<const events::EventEnvelope> events) = 0;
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

    /// Returns the durable projection checkpoint.
    /// @param project Project identity that scopes this operation.
    [[nodiscard]] virtual Result<Revision> checkpoint(const ProjectId& project) const = 0;

    /// Flushes current projection writes.
    [[nodiscard]] virtual Result<void> flush() = 0;
};

} // namespace recode::core::contracts
