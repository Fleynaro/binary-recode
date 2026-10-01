export module recode.runtime.workers.pool;

import std;
import recode.core.contracts.operation;
import recode.core.diagnostics;
import recode.core.identifiers;
import recode.runtime.telemetry;

export namespace recode::runtime::workers {

namespace core = recode::core;
namespace contracts = recode::core::contracts;
using core::contracts::WorkPriority;

/// Describes bounded shared-pool construction and shutdown behavior.
struct WorkerPoolConfig {
    std::size_t worker_count{std::max<std::size_t>(
        1, std::thread::hardware_concurrency() > 1 ? std::thread::hardware_concurrency() - 1 : 1)};
    std::size_t queue_capacity{256};
};

/// Executes runtime tasks in deterministic priority/sequence order and propagates async context.
class WorkerPool final {
public:
    /// Starts the configured worker threads and bounded queue.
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
    WorkerPool(const WorkerPool&) = delete;

    /// Prevents copying a thread-owning pool.
    WorkerPool& operator=(const WorkerPool&) = delete;

    /// Queues a callable with cancellation and captured context; optional capacity waiting is for bounded batches.
    ///
    /// `project` and `priority` label and schedule the operation; `context` propagates telemetry. When
    /// `wait_for_capacity` is true, only the submitting caller waits for queue space.
    /// It returns a task or a diagnostic if the pool is stopping or a non-blocking queue is full.
    /// Waiting callers are notified when a worker removes an item and do not occupy worker threads.
    template <class Callable>
    [[nodiscard]] auto submit(core::ProjectId project, WorkPriority priority, Callable&& callable,
                              telemetry::ContextSnapshot context = telemetry::capture_context(),
                              bool wait_for_capacity = false)
        -> core::Result<contracts::Task<std::invoke_result_t<Callable, contracts::CancellationToken>>> {
        using ResultType = std::invoke_result_t<Callable, contracts::CancellationToken>;
        auto control = std::make_shared<contracts::OperationControl>();
        auto promise = std::make_shared<std::promise<ResultType>>();
        auto future = promise->get_future().share();
        const auto enqueued_at = std::chrono::steady_clock::now();
        auto work = [control, promise, callable = std::forward<Callable>(callable), context, enqueued_at,
                     priority](std::size_t worker_index) mutable {
            telemetry::ContextScope active_context{context};
            telemetry::Span span{"worker.execute", context.operation_id(), telemetry::SpanKind::internal,
                                 "worker_pool"};
            const auto queue_wait =
                std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - enqueued_at);
            span.attribute("recode.worker.priority", static_cast<std::int64_t>(priority));
            span.attribute("recode.worker.index", static_cast<std::int64_t>(worker_index));
            span.attribute("recode.worker.queue_wait_ms", static_cast<std::int64_t>(queue_wait.count()));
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
                    span.result(control->cancellation().stop_requested() ? "cancelled" : "ok");
                    promise->set_value(std::move(value));
                    return;
                }
            } catch (const std::exception& error) {
                control->set_status(contracts::OperationStatus::failed);
                span.fail(error.what());
                telemetry::log(telemetry::Severity::error, "worker_pool", "Queued operation failed",
                               std::array{telemetry::Field{"recode.error.type", std::string{"exception"}}});
                promise->set_exception(std::current_exception());
            } catch (...) {
                control->set_status(contracts::OperationStatus::failed);
                span.fail("Queued operation failed with a non-standard exception");
                telemetry::log(telemetry::Severity::error, "worker_pool",
                               "Queued operation failed with a non-standard exception");
                promise->set_exception(std::current_exception());
            }
        };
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
                span.result("rejected");
                span.attribute("recode.result.reason", "pool_stopping");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::project_closed, "Worker pool is shutting down"));
            }
            if (queue_.size() >= capacity_) {
                telemetry::Span span{"worker.submit", context.operation_id(), telemetry::SpanKind::internal,
                                     "worker_pool"};
                span.result("rejected");
                span.attribute("recode.worker.queue_depth", static_cast<std::int64_t>(queue_.size()));
                span.attribute("recode.result.reason", "queue_full");
                telemetry::log(telemetry::Severity::warning, "worker_pool", "Worker queue rejected work",
                               std::array{telemetry::Field{"recode.worker.queue_depth",
                                                           static_cast<std::int64_t>(queue_.size())}});
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::queue_full, "Worker pool queue is full",
                                      "Wait for an active task or increase the runtime queue capacity."));
            }
            telemetry::Span span{"worker.submit", context.operation_id(), telemetry::SpanKind::internal, "worker_pool"};
            span.attribute("recode.worker.queue_depth", static_cast<std::int64_t>(queue_.size()));
            span.attribute("recode.worker.priority", static_cast<std::int64_t>(priority));
            span.result("queued");
            queue_.push_back(
                WorkItem{project, priority, sequence_++, std::move(work), control, std::move(context), enqueued_at});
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

    /// Stops accepting work and joins workers exactly once.
    void shutdown() noexcept {
        {
            std::scoped_lock lock(mutex_);
            if (stopping_)
                return;
            stopping_ = true;
        }
        condition_.notify_all();
        capacity_condition_.notify_all();
        for (auto& worker : workers_)
            if (worker.joinable())
                worker.join();
        workers_.clear();
    }

private:
    /// Represents one queued operation and its deterministic scheduling keys.
    struct WorkItem {
        core::ProjectId project;
        WorkPriority priority;
        std::uint64_t sequence;
        std::function<void(std::size_t)> function;
        std::shared_ptr<contracts::OperationControl> control;
        telemetry::ContextSnapshot context;
        std::chrono::steady_clock::time_point enqueued_at;
    };

    /// Selects work by priority/sequence and executes it until shutdown and queue drain complete.
    void worker_loop(std::size_t worker_index) {
        for (;;) {
            WorkItem item;
            {
                std::unique_lock lock(mutex_);
                condition_.wait(lock, [&] { return stopping_ || !queue_.empty(); });
                if (queue_.empty()) {
                    if (stopping_)
                        return;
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
            }
            capacity_condition_.notify_one();
            item.function(worker_index);
        }
    }

    std::size_t capacity_;
    std::size_t worker_count_;
    mutable std::mutex mutex_;
    std::condition_variable condition_;
    std::condition_variable capacity_condition_;
    std::size_t capacity_waiters_{};
    std::vector<std::thread> workers_;
    std::vector<WorkItem> queue_;
    std::uint64_t sequence_{};
    bool stopping_{};
};

} // namespace recode::runtime::workers
