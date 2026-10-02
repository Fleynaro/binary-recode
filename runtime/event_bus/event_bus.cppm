// Module purpose: This module publishes committed envelopes after projection application, allowing subscribers to react without becoming a command or persistence channel.
export module recode.runtime.event_bus;

import std;
import recode.core;
import recode.core.contracts.event_bus;
import recode.core.events.event;

export namespace recode::runtime::event_bus {

namespace core = recode::core;

/// Publishes committed envelopes to ordered in-process subscribers.
class EventBus final : public core::contracts::IEventBus {
public:
    /// Adds a project-scoped callback and returns its subscription identity.
    /// @param project Project identity that scopes this operation.
    /// @param callback Callback invoked when the matching event or result is available.
    [[nodiscard]] core::contracts::SubscriptionId
    subscribe(const core::ProjectId& project,
              std::function<void(const core::events::EventEnvelope&)> callback) override {
        std::scoped_lock lock(mutex_);
        const auto id = next_id_++;
        subscribers_.emplace(id, Subscriber{project, std::move(callback)});
        return id;
    }

    /// Removes a callback without changing committed history.
    /// @param subscription Subscription identity to remove from the event bus.
    void unsubscribe(core::contracts::SubscriptionId subscription) override {
        std::scoped_lock lock(mutex_);
        subscribers_.erase(subscription);
    }

    /// Delivers events in the supplied per-project sequence order.
    /// @param events Committed event envelopes considered by this operation.
    void publish(std::span<const core::events::EventEnvelope> events) override {
        for (const auto& event : events) {
            std::vector<std::function<void(const core::events::EventEnvelope&)>> callbacks;
            {
                std::scoped_lock lock(mutex_);
                for (const auto& [unused, subscriber] : subscribers_)
                    if (subscriber.project == event.project)
                        callbacks.push_back(subscriber.callback);
            }
            for (auto& callback : callbacks)
                callback(event);
        }
    }

private:
    /// Groups a callback with the project whose event stream it observes.
    struct Subscriber {
        /// Project identity that scopes this value or operation.
        core::ProjectId project;
        /// Callback invoked with each committed event envelope delivered to the subscriber.
        std::function<void(const core::events::EventEnvelope&)> callback;
    };

    /// Mutex that protects the associated mutable state from concurrent access.
    std::mutex mutex_;
    /// Callbacks registered to receive event batches.
    std::map<core::contracts::SubscriptionId, Subscriber> subscribers_;
    /// Sequence value used to allocate the next subscription identity.
    core::contracts::SubscriptionId next_id_{1};
};

} // namespace recode::runtime::event_bus
