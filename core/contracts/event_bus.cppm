// Module purpose: This module declares the publication boundary for committed events. It keeps shared callers
// independent of runtime infrastructure so implementations can be composed or replaced without changing the core
// interface.
export module recode.core.contracts.event_bus;

import std;
import recode.core.events.event;
import recode.core.identifiers;
import recode.core.diagnostics;

export namespace recode::core::contracts {

/// Identifies an in-process subscription.
using SubscriptionId = std::uint64_t;

/// Publishes committed events to ordered non-projection subscribers.
class IEventBus {
public:
    /// Releases an event bus through its contract.
    virtual ~IEventBus() = default;

    /// Subscribes a callback for one project and returns its handle.
    /// @param project Project identity that scopes this operation.
    /// @param callback Callback invoked when the matching event or result is available.
    [[nodiscard]] virtual SubscriptionId subscribe(const ProjectId& project,
                                                   std::function<void(const events::EventEnvelope&)> callback) = 0;

    /// Removes a subscription without affecting event history.
    /// @param subscription Subscription identity to remove from the event bus.
    virtual void unsubscribe(SubscriptionId subscription) = 0;

    /// Publishes already-committed events in sequence order with at-least-once delivery.
    /// @param events Committed event envelopes considered by this operation.
    /// Consumers must deduplicate retries by stable EventId; a failure can follow partial delivery.
    [[nodiscard]] virtual Result<void> publish(std::span<const events::EventEnvelope> events) = 0;
};

} // namespace recode::core::contracts
