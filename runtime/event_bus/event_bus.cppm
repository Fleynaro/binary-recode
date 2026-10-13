// Module purpose: This module publishes committed envelopes after projection application, allowing subscribers to react
// without becoming a command or persistence channel.
export module recode.runtime.event_bus;

import std;

import recode.core;
import recode.core.contracts.event_bus;
import recode.core.events.event;
import recode.observability.telemetry;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;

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
        telemetry::Span span{"event_bus.subscribe", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "event_bus"};
        span.attribute("recode.project.id", project.value());
        core::contracts::SubscriptionId id{};
        std::size_t subscriber_count{};
        {
            // Keep telemetry emission outside the registry lock so exporter work cannot delay subscription changes.
            std::scoped_lock lock(mutex_);
            id = next_id_++;
            subscribers_.emplace(id, Subscriber{project, std::move(callback)});
            subscriber_count = subscribers_.size();
        }
        span.attribute("recode.event_bus.subscription_id", static_cast<std::int64_t>(id));
        span.attribute("recode.event_bus.subscriber_count", static_cast<std::int64_t>(subscriber_count));
        span.result("subscribed");
        telemetry::log(telemetry::Severity::debug, "event_bus", "Event subscriber registered",
                       std::array{telemetry::Field{"recode.project.id", project.value()},
                                  telemetry::Field{"recode.event_bus.subscription_id", static_cast<std::int64_t>(id)},
                                  telemetry::Field{"recode.event_bus.subscriber_count",
                                                   static_cast<std::int64_t>(subscriber_count)}});
        return id;
    }

    /// Removes a callback without changing committed history.
    /// @param subscription Subscription identity to remove from the event bus.
    void unsubscribe(core::contracts::SubscriptionId subscription) override {
        telemetry::Span span{"event_bus.unsubscribe", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "event_bus"};
        std::size_t remaining{};
        bool removed{};
        {
            std::scoped_lock lock(mutex_);
            removed = subscribers_.erase(subscription) != 0U;
            remaining = subscribers_.size();
        }
        span.attribute("recode.event_bus.subscription_id", static_cast<std::int64_t>(subscription));
        span.attribute("recode.event_bus.subscriber_count", static_cast<std::int64_t>(remaining));
        span.result(removed ? "unsubscribed" : "not_found");
        if (removed)
            telemetry::log(telemetry::Severity::debug, "event_bus", "Event subscriber removed",
                           std::array{telemetry::Field{"recode.event_bus.subscription_id",
                                                       static_cast<std::int64_t>(subscription)},
                                      telemetry::Field{"recode.event_bus.subscriber_count",
                                                       static_cast<std::int64_t>(remaining)}});
    }

    /// Delivers events in order and returns a retryable error if any subscriber callback fails.
    /// @param events Committed event envelopes considered by this operation.
    /// @return Success when every callback completes, or a committed-notification-pending diagnostic after failures.
    [[nodiscard]] core::Result<void> publish(std::span<const core::events::EventEnvelope> events) override {
        telemetry::Span span{"event_bus.publish", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "event_bus"};
        span.attribute("recode.event_bus.publish.event_count", static_cast<std::int64_t>(events.size()));
        std::size_t delivery_failures{};
        std::size_t exception_failures{};
        std::size_t nonstandard_failures{};
        std::size_t delivery_attempts{};
        std::map<std::string, std::size_t> event_type_counts;
        for (const auto& event : events) {
            if (event_type_counts.size() < 16U || event_type_counts.contains(event.event_type))
                ++event_type_counts[event.event_type];
            else
                ++event_type_counts["other"];
            if (!event.project.empty())
                span.attribute("recode.project.id", event.project.value());
            std::vector<std::function<void(const core::events::EventEnvelope&)>> callbacks;
            {
                std::scoped_lock lock(mutex_);
                for (const auto& [unused, subscriber] : subscribers_)
                    if (subscriber.project == event.project)
                        callbacks.push_back(subscriber.callback);
            }
            delivery_attempts += callbacks.size();
            for (auto& callback : callbacks) {
                try {
                    callback(event);
                } catch (const std::exception&) {
                    // Continue the committed batch so one faulty observer cannot starve other IDs/subscribers.
                    ++delivery_failures;
                    ++exception_failures;
                } catch (...) {
                    ++delivery_failures;
                    ++nonstandard_failures;
                }
            }
        }
        std::string event_type_summary;
        for (const auto& [event_type, count] : event_type_counts) {
            if (!event_type_summary.empty())
                event_type_summary.push_back(',');
            event_type_summary.append(event_type);
            event_type_summary.push_back('=');
            event_type_summary.append(std::to_string(count));
        }
        span.attribute("recode.event_bus.publish.delivery_attempt_count",
                       static_cast<std::int64_t>(delivery_attempts));
        span.attribute("recode.event_bus.publish.event_type_counts", event_type_summary);
        if (delivery_failures > 0U) {
            span.attribute("recode.event_bus.publish.failure_count", static_cast<std::int64_t>(delivery_failures));
            span.attribute("recode.event_bus.publish.exception_failure_count",
                           static_cast<std::int64_t>(exception_failures));
            span.attribute("recode.event_bus.publish.nonstandard_failure_count",
                           static_cast<std::int64_t>(nonstandard_failures));
            span.fail("One or more subscriber callbacks failed during at-least-once event delivery");
            const auto error = core::Error::make(
                core::DiagnosticCode::committed_notification_pending,
                "The event history and live projection are committed, but one or more event subscribers failed",
                "Retry the same command with identical idempotency keys. Subscribers must deduplicate events by "
                "EventId because already-delivered events can be replayed.");
            telemetry::log(telemetry::Severity::warning, "event_bus", "Committed event delivery needs retry",
                           std::array{telemetry::Field{"recode.event_bus.publish.failure_count",
                                                       static_cast<std::int64_t>(delivery_failures)},
                                      telemetry::Field{"recode.event_bus.publish.delivery_attempt_count",
                                                       static_cast<std::int64_t>(delivery_attempts)},
                                      telemetry::Field{"recode.event_bus.publish.exception_failure_count",
                                                       static_cast<std::int64_t>(exception_failures)},
                                      telemetry::Field{"recode.event_bus.publish.nonstandard_failure_count",
                                                       static_cast<std::int64_t>(nonstandard_failures)},
                                      telemetry::Field{"recode.event_bus.publish.event_type_counts", event_type_summary},
                                      telemetry::Field{"recode.event_bus.publish.outcome",
                                                       std::string{"committed_notification_pending"}}});
            return std::unexpected(error);
        }
        span.result("delivered");
        telemetry::log(telemetry::Severity::info, "event_bus", "Committed event batch delivered to subscribers",
                       std::array{telemetry::Field{"recode.event_bus.publish.event_count",
                                                   static_cast<std::int64_t>(events.size())},
                                  telemetry::Field{"recode.event_bus.publish.delivery_attempt_count",
                                                   static_cast<std::int64_t>(delivery_attempts)},
                                  telemetry::Field{"recode.event_bus.publish.event_type_counts", event_type_summary},
                                  telemetry::Field{"recode.event_bus.publish.outcome", std::string{"delivered"}}});
        return {};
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
