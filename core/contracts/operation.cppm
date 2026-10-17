// Module purpose: This module declares operation identity, cancellation, priorities, and asynchronous task results. It
// keeps shared callers independent of runtime infrastructure so implementations can be composed or replaced without
// changing the core interface.
export module recode.core.contracts.operation;

import std;
import recode.core.diagnostics;
import recode.core.identifiers;

export namespace recode::core::contracts {

/// Selects whether a command executes inline or through the runtime pool.
enum class ExecutionMode : std::uint8_t { inline_mode, queued };

/// Orders queued work; lower numeric values are more urgent.
enum class WorkPriority : std::int32_t { interactive = 0, analysis = 100, background = 200 };

/// Represents the terminal state of a runtime-owned operation.
enum class OperationStatus : std::uint8_t { queued, running, completed, cancelled, failed, rejected };

/// Provides a thread-safe read-only cancellation query.
class CancellationToken final {
public:
    /// Constructs a non-cancelable token without allocating shared operation state.
    CancellationToken() = default;

    /// Constructs a token observing shared cancellation state.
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

/// Owns cancellation and terminal status for one queued operation.
class OperationControl final {
public:
    /// Constructs a fresh queued operation state.
    OperationControl() : cancelled_(std::make_shared<std::atomic_bool>(false)) {}

    /// Requests cooperative cancellation.
    void request_cancel() noexcept {
        cancelled_->store(true, std::memory_order_release);
    }

    /// Returns the read-only cancellation token.
    [[nodiscard]] CancellationToken cancellation() const noexcept {
        return CancellationToken{cancelled_};
    }

    /// Updates the operation status for observers.
    /// @param value Operation status to publish to task observers.
    void set_status(OperationStatus value) noexcept {
        status_.store(value, std::memory_order_release);
    }

    /// Reads the current operation status.
    [[nodiscard]] OperationStatus status() const noexcept {
        return status_.load(std::memory_order_acquire);
    }

private:
    /// Shared atomic cancellation flag updated by this operation control.
    std::shared_ptr<std::atomic_bool> cancelled_;
    /// Current lifecycle or completion state.
    std::atomic<OperationStatus> status_{OperationStatus::queued};
};

/// Carries a shareable result produced by the runtime worker pool.
template <class T> class Task final {
public:
    /// Constructs an invalid task used as a default value.
    Task() = default;

    /// Takes ownership of a shared future and its operation state.
    /// @param future Shared future carrying the task result.
    /// @param control Shared task state used for cancellation and completion reporting.
    Task(std::shared_future<T> future, std::shared_ptr<OperationControl> control)
        : future_(std::move(future)), control_(std::move(control)) {}

    /// Reports whether a result state is attached.
    [[nodiscard]] bool valid() const noexcept {
        return future_.valid();
    }

    /// Waits for completion without consuming the result.
    void wait() const {
        future_.wait();
    }

    /// Waits for at most the requested duration and reports whether the result is ready.
    template <class Rep, class Period> [[nodiscard]] bool wait_for(std::chrono::duration<Rep, Period> timeout) const {
        return future_.wait_for(timeout) == std::future_status::ready;
    }

    /// Returns the result, propagating the worker's exception if one escaped.
    [[nodiscard]] T get() const {
        return future_.get();
    }

    /// Requests cooperative cancellation of this operation.
    void cancel() const noexcept {
        if (control_)
            control_->request_cancel();
    }

    /// Returns the shared operation state for status/progress observation.
    [[nodiscard]] std::shared_ptr<OperationControl> control() const noexcept {
        return control_;
    }

private:
    /// Shared future containing the task result and allowing multiple waiters.
    std::shared_future<T> future_;
    /// Shared state used to cancel the task and observe its status.
    std::shared_ptr<OperationControl> control_;
};

/// Carries project, cancellation, and logical operation identity into a service invocation.
struct OperationContext {
    /// Project identity that scopes this value or operation.
    ProjectId project;
    /// Project revision captured for consistent read-only work.
    Revision read_revision;
    /// Cooperative cancellation signal observed by the operation.
    CancellationToken cancellation;
    /// Shared state used to report and cancel the operation.
    std::shared_ptr<OperationControl> operation;
    /// Logical identity for distributed tracing; it is not a trace or JSON-RPC request ID.
    OperationId operation_id;
};

} // namespace recode::core::contracts
