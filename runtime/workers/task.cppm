// Module purpose: This module owns runtime-only cancellation, scheduling, and asynchronous result values. Keeping these
// controls beside the worker pool prevents synchronous core and service contracts from depending on execution policy.
export module recode.runtime.workers.task;

import std;

export namespace recode::runtime::workers {

/// Selects whether a runtime command executes inline or through its worker scheduler.
enum class ExecutionMode : std::uint8_t {
    inline_mode, ///< Run validation and handling on the current runtime caller.
    queued       ///< Submit the command to runtime-owned bounded worker capacity.
};

/// Orders runtime-scheduled work; lower numeric values are more urgent.
enum class WorkPriority : std::int32_t {
    interactive = 0, ///< User-requested operations should begin before analysis and background refreshes.
    analysis = 100,   ///< Project analysis runs after interactive requests and before maintenance work.
    background = 200 ///< Durable cache refresh and optional materialization use spare capacity.
};

/// Represents the current lifecycle state of one runtime-owned operation.
enum class OperationStatus : std::uint8_t {
    queued,     ///< Accepted by runtime scheduling but not yet executing.
    running,    ///< Currently executing on a runtime worker or service thread.
    completed,  ///< Callable returned normally, regardless of its domain result value.
    cancelled,  ///< Cooperative cancellation was observed before or during execution.
    failed,     ///< Callable threw and its exception was captured by the runtime worker.
    rejected    ///< Runtime capacity or shutdown prevented execution from starting.
};

/// Provides a thread-safe read-only cancellation query backed by runtime-owned shared state.
class CancellationToken final {
public:
    /// Constructs a non-cancelable token without allocating shared operation state.
    CancellationToken() = default;

    /// Constructs a token observing shared runtime cancellation state.
    /// @param state Shared atomic cancellation flag observed by this token.
    explicit CancellationToken(std::shared_ptr<std::atomic_bool> state) : cancelled_(std::move(state)) {}

    /// Reports whether cancellation has been requested; an empty token is a non-cancelable operation.
    /// @return True when shared operation state is stopped, otherwise false.
    [[nodiscard]] bool stop_requested() const noexcept {
        return cancelled_ && cancelled_->load(std::memory_order_acquire);
    }

private:
    /// Shared cancellation flag, empty when this token represents non-cancelable work.
    std::shared_ptr<std::atomic_bool> cancelled_;
};

/// Owns cancellation and terminal status for one runtime-scheduled operation.
class OperationControl final {
public:
    /// Constructs a fresh queued operation state.
    OperationControl() : cancelled_(std::make_shared<std::atomic_bool>(false)) {}

    /// Requests cooperative cancellation.
    void request_cancel() noexcept {
        cancelled_->store(true, std::memory_order_release);
    }

    /// Returns the read-only cancellation token used by workers and synchronous adapters.
    /// @return Token sharing this control's cancellation flag.
    [[nodiscard]] CancellationToken cancellation() const noexcept {
        return CancellationToken{cancelled_};
    }

    /// Updates the operation status for runtime observers.
    /// @param value Operation status to publish to task observers.
    void set_status(OperationStatus value) noexcept {
        status_.store(value, std::memory_order_release);
    }

    /// Reads the current runtime operation status.
    /// @return Most recently published operation state.
    [[nodiscard]] OperationStatus status() const noexcept {
        return status_.load(std::memory_order_acquire);
    }

private:
    /// Shared atomic cancellation flag updated by this operation control.
    std::shared_ptr<std::atomic_bool> cancelled_;
    /// Current lifecycle or completion state.
    std::atomic<OperationStatus> status_{OperationStatus::queued};
};

/// Carries a shareable asynchronous result produced by runtime scheduling.
template <class T> class Task final {
public:
    /// Constructs an invalid task used as a default value.
    Task() = default;

    /// Takes ownership of a shared future and its runtime operation state.
    /// @param future Shared future carrying the task result.
    /// @param control Shared task state used for cancellation and completion reporting.
    Task(std::shared_future<T> future, std::shared_ptr<OperationControl> control)
        : future_(std::move(future)), control_(std::move(control)) {}

    /// Reports whether a result state is attached.
    /// @return True when the task owns a valid shared future.
    [[nodiscard]] bool valid() const noexcept {
        return future_.valid();
    }

    /// Waits for completion without consuming the shared result.
    void wait() const {
        future_.wait();
    }

    /// Waits for at most the requested duration and reports whether the result is ready.
    /// @tparam Rep Clock duration representation.
    /// @tparam Period Clock duration unit.
    /// @param timeout Maximum wait duration before returning false.
    /// @return True when the task completed before the timeout.
    template <class Rep, class Period> [[nodiscard]] bool wait_for(std::chrono::duration<Rep, Period> timeout) const {
        return future_.wait_for(timeout) == std::future_status::ready;
    }

    /// Returns the result, propagating the worker's exception if one escaped.
    /// @return Shared result value.
    [[nodiscard]] T get() const {
        return future_.get();
    }

    /// Requests cooperative cancellation of this operation.
    void cancel() const noexcept {
        if (control_)
            control_->request_cancel();
    }

    /// Returns the shared operation state for status and cancellation observation.
    /// @return Operation control, or no value for an invalid default task.
    [[nodiscard]] std::shared_ptr<OperationControl> control() const noexcept {
        return control_;
    }

private:
    /// Shared future containing the task result and allowing multiple runtime waiters.
    std::shared_future<T> future_;
    /// Shared runtime state used to cancel the task and observe its lifecycle.
    std::shared_ptr<OperationControl> control_;
};

} // namespace recode::runtime::workers
