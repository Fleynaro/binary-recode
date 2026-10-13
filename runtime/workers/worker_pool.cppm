// Module purpose: This module owns bounded worker threads and deterministic priority scheduling, applying queue
// backpressure with a bounded deferred-submission lane and propagating operation and trace context with each work item.
export module recode.runtime.workers.pool;

import std;

import recode.core.contracts.operation;
import recode.core.diagnostics;
import recode.core.identifiers;
import recode.observability.telemetry;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;

export namespace recode::runtime::workers {

namespace core = recode::core;
namespace contracts = recode::core::contracts;
using core::contracts::WorkPriority;

/// Describes bounded shared-pool construction and shutdown behavior.
struct WorkerPoolConfig {
    /// Number of worker threads created by the pool.
    std::size_t worker_count{std::max<std::size_t>(
        1, std::thread::hardware_concurrency() > 1 ? std::thread::hardware_concurrency() - 1 : 1)};
    /// Maximum number of pending tasks held by the queue.
    std::size_t queue_capacity{256};
};

/// Executes runtime tasks in deterministic priority/sequence order and propagates async context.
class WorkerPool final {
public:
    /// Starts the configured worker threads and bounded queue.
    /// @param config Worker-pool capacity and scheduling configuration.
    explicit WorkerPool(WorkerPoolConfig config = {})
        : capacity_(config.queue_capacity), worker_count_(std::max<std::size_t>(1, config.worker_count)) {
        if (capacity_ == 0)
            throw std::invalid_argument("Worker pool queue capacity must be positive");
        workers_.reserve(worker_count_);
        for (std::size_t index = 0; index < worker_count_; ++index)
            workers_.emplace_back([this, index] { worker_loop(index); });
    }

    /// Stops accepting work, resolves every accepted queue entry, and joins the worker threads.
    ~WorkerPool() {
        shutdown();
    }

    /// Prevents copying a thread-owning pool.
    WorkerPool(const WorkerPool& /* Source pool whose worker threads cannot be duplicated. */) = delete;

    /// Prevents copying a thread-owning pool.
    WorkerPool&
    operator=(const WorkerPool& /* Source pool whose worker-thread ownership cannot be reassigned. */) = delete;

    /// Queues a callable with cancellation and captured context; bounded deferral is for non-blocking lifecycle work.
    ///
    /// `project` and `priority` label and schedule the operation; `context` propagates telemetry. When
    /// `wait_for_capacity` is true, only the submitting caller waits for queue space. When `defer_if_full` is true,
    /// a full main queue may accept the task into a second bounded lane of at most `queue_capacity()` items.
    /// It returns a task or a diagnostic if the pool is stopping or both bounded lanes are full.
    /// Waiting callers are notified when a worker removes an item and do not occupy worker threads.
    /// @param project Project identity that scopes this operation.
    /// @param priority Scheduling priority assigned to the work.
    /// @param callable Work function executed by the selected worker-pool task.
    /// @param context Captured telemetry context to attach for the duration of this scope.
    /// @param wait_for_capacity Whether submission waits for queue capacity before returning.
    /// @param defer_if_full Whether a saturated main queue may retain the task in the bounded deferred lane.
    template <class Callable>
    [[nodiscard]] auto submit(core::ProjectId project, WorkPriority priority, Callable&& callable,
                              telemetry::ContextSnapshot context = telemetry::capture_context(),
                              bool wait_for_capacity = false, bool defer_if_full = false)
        -> core::Result<contracts::Task<std::invoke_result_t<Callable, contracts::CancellationToken>>> {
        using ResultType = std::invoke_result_t<Callable, contracts::CancellationToken>;
        auto control = std::make_shared<contracts::OperationControl>();
        auto promise = std::make_shared<std::promise<ResultType>>();
        auto future = promise->get_future().share();
        const auto enqueued_at = std::make_shared<std::chrono::steady_clock::time_point>();
        const auto queue_sequence = std::make_shared<std::atomic_uint64_t>();
        auto work = [control, promise, callable = std::forward<Callable>(callable), context, enqueued_at,
                     queue_sequence, project, priority](std::size_t worker_index) mutable {
            telemetry::ContextScope active_context{context};
            telemetry::Span span{"worker.execute", context.operation_id(), telemetry::SpanKind::internal,
                                 "worker_pool"};
            const auto queue_wait =
                std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - *enqueued_at);
            span.attribute("recode.project.id", project.value());
            span.attribute("recode.worker.priority", static_cast<std::int64_t>(priority));
            span.attribute("recode.worker.index", static_cast<std::int64_t>(worker_index));
            span.attribute("recode.worker.queue_wait_ms", static_cast<std::int64_t>(queue_wait.count()));
            span.attribute("recode.worker.task_sequence", static_cast<std::int64_t>(queue_sequence->load()));
            span.attribute("recode.worker.task_category", "callable");
            if (control->cancellation().stop_requested()) {
                control->set_status(contracts::OperationStatus::cancelled);
                span.result("cancelled");
                span.event("worker.cancelled_before_start");
                promise->set_exception(
                    std::make_exception_ptr(std::runtime_error("Operation was cancelled before start")));
                return;
            }
            control->set_status(contracts::OperationStatus::running);
            try {
                if constexpr (std::is_void_v<ResultType>) {
                    if constexpr (std::is_invocable_v<Callable, contracts::CancellationToken>)
                        std::invoke(callable, control->cancellation());
                    else
                        std::invoke(callable);
                    control->set_status(control->cancellation().stop_requested()
                                            ? contracts::OperationStatus::cancelled
                                            : contracts::OperationStatus::completed);
                    span.result(control->cancellation().stop_requested() ? "cancelled" : "ok");
                    promise->set_value();
                } else {
                    // Publish the operation state before making the shared future
                    // ready. Otherwise wait()/get() can observe a ready result
                    // while status() still reports running.
                    auto value = [&] {
                        if constexpr (std::is_invocable_v<Callable, contracts::CancellationToken>)
                            return std::invoke(callable, control->cancellation());
                        else
                            return std::invoke(callable);
                    }();
                    control->set_status(control->cancellation().stop_requested()
                                            ? contracts::OperationStatus::cancelled
                                            : contracts::OperationStatus::completed);
                    // A future can resolve normally while its domain Result contains an error; keep callable
                    // completion separate from the algorithm's returned success/failure contract.
                    if constexpr (requires {
                                      typename std::remove_cvref_t<ResultType>::error_type;
                                      value.has_value();
                                      value.error();
                                  }) {
                        if (!value.has_value()) {
                            span.attribute("recode.worker.callable_result", "domain_error");
                            span.result("domain_error");
                            telemetry::log(
                                telemetry::Severity::warning, "worker_pool",
                                "Queued callable returned a domain error",
                                std::array{telemetry::Field{"recode.project.id", project.value()},
                                           telemetry::Field{"recode.worker.task_sequence",
                                                            static_cast<std::int64_t>(queue_sequence->load())}});
                        } else {
                            span.attribute("recode.worker.callable_result", "success");
                            span.result(control->cancellation().stop_requested() ? "cancelled" : "ok");
                        }
                    } else {
                        span.attribute("recode.worker.callable_result", "success");
                        span.result(control->cancellation().stop_requested() ? "cancelled" : "ok");
                    }
                    promise->set_value(std::move(value));
                    return;
                }
            } catch (const std::exception& error) {
                control->set_status(contracts::OperationStatus::failed);
                span.exception("std.exception", error.what());
                telemetry::log(telemetry::Severity::error, "worker_pool", "Queued operation failed",
                               std::array{telemetry::Field{"recode.error.type", std::string{"std.exception"}},
                                          telemetry::Field{"recode.project.id", project.value()},
                                          telemetry::Field{"recode.worker.task_sequence",
                                                           static_cast<std::int64_t>(queue_sequence->load())}});
                promise->set_exception(std::current_exception());
            } catch (...) {
                control->set_status(contracts::OperationStatus::failed);
                span.exception("unknown", "Queued operation failed with a non-standard exception");
                telemetry::log(telemetry::Severity::error, "worker_pool",
                               "Queued operation failed with a non-standard exception",
                               std::array{telemetry::Field{"recode.project.id", project.value()},
                                          telemetry::Field{"recode.worker.task_sequence",
                                                           static_cast<std::int64_t>(queue_sequence->load())}});
                promise->set_exception(std::current_exception());
            }
        };
        const auto capacity_wait_started_at = std::chrono::steady_clock::now();
        {
            std::unique_lock lock(mutex_);
            if (wait_for_capacity && queue_.size() >= capacity_) {
                ++capacity_waiters_;
                capacity_condition_.wait(lock, [&] { return stopping_ || queue_.size() < capacity_; });
                --capacity_waiters_;
            }
            if (stopping_) {
                telemetry::Span span{"worker.submit", context.operation_id(), telemetry::SpanKind::internal,
                                     "worker_pool"};
                const auto capacity_wait = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - capacity_wait_started_at);
                span.attribute("recode.worker.capacity_wait_ms", static_cast<std::int64_t>(capacity_wait.count()));
                span.attribute("recode.worker.capacity_waited", wait_for_capacity);
                span.attribute("recode.worker.queue_capacity", static_cast<std::int64_t>(capacity_));
                span.result("rejected");
                span.attribute("recode.result.reason", "pool_stopping");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::project_closed, "Worker pool is shutting down"));
            }
            const bool use_deferred_lane = queue_.size() >= capacity_;
            if (use_deferred_lane && (!defer_if_full || deferred_.size() >= capacity_)) {
                telemetry::Span span{"worker.submit", context.operation_id(), telemetry::SpanKind::internal,
                                     "worker_pool"};
                const auto capacity_wait = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - capacity_wait_started_at);
                span.attribute("recode.worker.capacity_wait_ms", static_cast<std::int64_t>(capacity_wait.count()));
                span.result("rejected");
                span.attribute("recode.worker.queue_depth", static_cast<std::int64_t>(queue_.size()));
                span.attribute("recode.worker.deferred_depth", static_cast<std::int64_t>(deferred_.size()));
                span.attribute("recode.worker.queue_capacity", static_cast<std::int64_t>(capacity_));
                span.attribute("recode.worker.capacity_waited", wait_for_capacity);
                span.attribute("recode.result.reason", "queue_full");
                telemetry::log(telemetry::Severity::warning, "worker_pool", "Worker queue rejected work",
                               std::array{telemetry::Field{"recode.worker.queue_depth",
                                                           static_cast<std::int64_t>(queue_.size())},
                                          telemetry::Field{"recode.worker.deferred_depth",
                                                           static_cast<std::int64_t>(deferred_.size())},
                                          telemetry::Field{"recode.worker.queue_capacity",
                                                           static_cast<std::int64_t>(capacity_)},
                                          telemetry::Field{"recode.worker.capacity_wait_ms",
                                                           static_cast<std::int64_t>(capacity_wait.count())}});
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::queue_full, "Worker pool has no available queue or deferred capacity",
                    "Wait for accepted work to drain or increase the runtime queue capacity."));
            }
            telemetry::Span span{"worker.submit", context.operation_id(), telemetry::SpanKind::internal, "worker_pool"};
            const auto capacity_wait = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - capacity_wait_started_at);
            *enqueued_at = std::chrono::steady_clock::now();
            span.attribute("recode.project.id", project.value());
            span.attribute("recode.worker.capacity_wait_ms", static_cast<std::int64_t>(capacity_wait.count()));
            span.attribute("recode.worker.capacity_waited", wait_for_capacity);
            span.attribute("recode.worker.queue_capacity", static_cast<std::int64_t>(capacity_));
            span.attribute("recode.worker.queue_depth", static_cast<std::int64_t>(queue_.size()));
            span.attribute("recode.worker.deferred_depth", static_cast<std::int64_t>(deferred_.size()));
            span.attribute("recode.worker.priority", static_cast<std::int64_t>(priority));
            *queue_sequence = sequence_++;
            if (use_deferred_lane) {
                span.result("deferred");
                deferred_.push_back(WorkItem{project, priority, *queue_sequence, std::move(work), control,
                                              std::move(context), *enqueued_at});
            } else {
                span.result("queued");
                queue_.push_back(WorkItem{project, priority, *queue_sequence, std::move(work), control,
                                          std::move(context), *enqueued_at});
            }
        }
        condition_.notify_one();
        return contracts::Task<ResultType>{std::move(future), std::move(control)};
    }

    /// Returns the number of queued, not yet running operations.
    [[nodiscard]] std::size_t queued() const noexcept {
        std::scoped_lock lock(mutex_);
        return queue_.size();
    }

    /// Returns the fixed number of worker threads available for bounded fan-out.
    ///
    /// It returns the positive worker count, which remains stable until pool destruction.
    [[nodiscard]] std::size_t worker_count() const noexcept {
        return worker_count_;
    }

    /// Returns the maximum number of not-yet-running queue entries.
    ///
    /// It returns the configured queue capacity, excluding currently running workers.
    [[nodiscard]] std::size_t queue_capacity() const noexcept {
        return capacity_;
    }

    /// Returns the number of external submitters currently blocked on queue capacity.
    [[nodiscard]] std::size_t waiting_for_capacity() const noexcept {
        std::scoped_lock lock(mutex_);
        return capacity_waiters_;
    }

    /// Returns the number of accepted tasks waiting in the bounded deferred-submission lane.
    [[nodiscard]] std::size_t deferred() const noexcept {
        std::scoped_lock lock(mutex_);
        return deferred_.size();
    }

    /// Stops accepting work and joins workers exactly once.
    void shutdown() noexcept {
        std::size_t queued_at_shutdown{};
        std::size_t deferred_at_shutdown{};
        std::size_t waiting_at_shutdown{};
        {
            std::scoped_lock lock(mutex_);
            if (stopping_)
                return;
            stopping_ = true;
            queued_at_shutdown = queue_.size();
            deferred_at_shutdown = deferred_.size();
            waiting_at_shutdown = capacity_waiters_;
        }
        telemetry::Span span{"worker_pool.shutdown", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "worker_pool"};
        span.attribute("recode.worker.worker_count", static_cast<std::int64_t>(worker_count_));
        span.attribute("recode.worker.queue_capacity", static_cast<std::int64_t>(capacity_));
        span.attribute("recode.worker.queue_depth_at_shutdown", static_cast<std::int64_t>(queued_at_shutdown));
        span.attribute("recode.worker.deferred_depth_at_shutdown",
                        static_cast<std::int64_t>(deferred_at_shutdown));
        span.attribute("recode.worker.capacity_waiters_at_shutdown", static_cast<std::int64_t>(waiting_at_shutdown));
        telemetry::log(telemetry::Severity::info, "worker_pool", "Worker pool is draining accepted work",
                       std::array{telemetry::Field{"recode.worker.worker_count",
                                                   static_cast<std::int64_t>(worker_count_)},
                                  telemetry::Field{"recode.worker.queue_capacity",
                                                   static_cast<std::int64_t>(capacity_)},
                                  telemetry::Field{"recode.worker.queue_depth_at_shutdown",
                                                   static_cast<std::int64_t>(queued_at_shutdown)},
                                  telemetry::Field{"recode.worker.deferred_depth_at_shutdown",
                                                   static_cast<std::int64_t>(deferred_at_shutdown)},
                                  telemetry::Field{"recode.worker.capacity_waiters_at_shutdown",
                                                   static_cast<std::int64_t>(waiting_at_shutdown)}});
        condition_.notify_all();
        capacity_condition_.notify_all();
        for (auto& worker : workers_)
            if (worker.joinable())
                worker.join();
        workers_.clear();
        span.result("drained");
    }

private:
    /// Promotes the highest-priority deferred item when a main-queue slot becomes available.
    /// @return True when at least one accepted deferred task moved into the main queue.
    [[nodiscard]] bool promote_deferred_locked() {
        bool promoted{};
        while (!deferred_.empty() && queue_.size() < capacity_) {
            auto selected = deferred_.begin();
            for (auto candidate = std::next(selected); candidate != deferred_.end(); ++candidate) {
                const bool higher_priority = static_cast<std::int32_t>(candidate->priority) <
                                             static_cast<std::int32_t>(selected->priority);
                const bool same_priority = candidate->priority == selected->priority;
                if (higher_priority || (same_priority && candidate->sequence < selected->sequence))
                    selected = candidate;
            }
            queue_.push_back(std::move(*selected));
            deferred_.erase(selected);
            promoted = true;
        }
        return promoted;
    }

    /// Represents one queued operation and its deterministic scheduling keys.
    struct WorkItem {
        /// Project identity that scopes this value or operation.
        core::ProjectId project;
        /// Scheduling priority assigned to the operation.
        WorkPriority priority;
        /// Monotonic sequence number in the event or replay stream.
        std::uint64_t sequence;
        /// Work function invoked by a worker after the item leaves the queue.
        std::function<void(std::size_t)> function;
        /// Shared state used to cancel the task and observe its status.
        std::shared_ptr<contracts::OperationControl> control;
        /// Context captured or propagated by this operation.
        telemetry::ContextSnapshot context;
        /// Time at which this work item entered the queue.
        std::chrono::steady_clock::time_point enqueued_at;
    };

    /// Selects work by priority/sequence and executes it until shutdown and queue drain complete.
    /// @param worker_index Zero-based index of the worker executing this loop.
    void worker_loop(std::size_t worker_index) {
        telemetry::Span lifecycle{"worker.lifecycle", {}, telemetry::SpanKind::internal, "worker_pool"};
        lifecycle.attribute("recode.worker.index", static_cast<std::int64_t>(worker_index));
        lifecycle.attribute("recode.worker.worker_count", static_cast<std::int64_t>(worker_count_));
        lifecycle.attribute("recode.worker.queue_capacity", static_cast<std::int64_t>(capacity_));
        for (;;) {
            WorkItem item;
            bool deferred_promoted{};
            {
                std::unique_lock lock(mutex_);
                condition_.wait(lock, [&] { return stopping_ || !queue_.empty(); });
                if (queue_.empty()) {
                    if (stopping_) {
                        lifecycle.result("stopped");
                        return;
                    }
                    continue;
                }
                auto iterator = queue_.begin();
                for (auto candidate = std::next(iterator); candidate != queue_.end(); ++candidate) {
                    const bool higher_priority =
                        static_cast<std::int32_t>(candidate->priority) < static_cast<std::int32_t>(iterator->priority);
                    const bool same_priority = candidate->priority == iterator->priority;
                    if (higher_priority || (same_priority && candidate->sequence < iterator->sequence))
                        iterator = candidate;
                }
                item = std::move(*iterator);
                queue_.erase(iterator);
                deferred_promoted = promote_deferred_locked();
            }
            capacity_condition_.notify_one();
            if (deferred_promoted)
                condition_.notify_one();
            item.function(worker_index);
        }
    }

    /// Maximum number of queued operations accepted by the worker pool.
    std::size_t capacity_;
    /// Number of worker threads owned by this pool.
    std::size_t worker_count_;
    /// Mutex that protects the associated mutable state from concurrent access.
    mutable std::mutex mutex_;
    /// Wakes workers when work is queued or shutdown begins.
    std::condition_variable condition_;
    /// Wakes blocked submitters when queued work releases capacity.
    std::condition_variable capacity_condition_;
    /// Number of submitters waiting for queue capacity.
    std::size_t capacity_waiters_{};
    /// Worker threads owned by this pool and responsible for executing queued work.
    std::vector<std::thread> workers_;
    /// Pending work items waiting for an available worker thread.
    std::vector<WorkItem> queue_;
    /// Accepted overflow tasks held separately so event callbacks can return without blocking or dropping lifecycle work.
    std::vector<WorkItem> deferred_;
    /// Monotonic sequence number in the event or replay stream.
    std::uint64_t sequence_{};
    /// Whether the pool rejects new tasks and is joining its workers.
    bool stopping_{};
};

} // namespace recode::runtime::workers
