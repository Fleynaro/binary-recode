// Module purpose: This module routes application commands to handlers and the project facade, centralizing execution
// without moving domain behavior into transport code.
export module recode.runtime.dispatcher.command;

import std;

import recode.core;
import recode.runtime.project.session;
import recode.observability.telemetry;
import recode.runtime.workers.pool;
import recode.runtime.workers.task;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;

export namespace recode::runtime::dispatcher {

/// Separates inline validation from runtime-owned queued command execution.
class CommandDispatcher final {
public:
    /// Uses the shared worker pool for queued command handling.
    /// @param workers Shared worker pool used to schedule asynchronous work.
    explicit CommandDispatcher(std::shared_ptr<workers::WorkerPool> workers) : workers_(std::move(workers)) {}

    /// Executes a command synchronously on the current runtime caller.
    /// @param session Project or debugger session that owns the requested state.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    dispatch(project::ProjectSession& session, const core::contracts::CommandRequest& request) const {
        return session.handle(request);
    }

    /// Queues one command on the shared runtime pool and preserves its response type.
    /// @param session Project or debugger session that owns the requested state.
    /// @param request Typed request containing the caller's inputs for this operation.
    /// @param priority Runtime scheduling class selected by the command entry point.
    [[nodiscard]] workers::Task<core::Result<core::contracts::CommandResponse>>
    dispatch_async(std::shared_ptr<project::ProjectSession> session, core::contracts::CommandRequest request,
                   workers::WorkPriority priority = workers::WorkPriority::interactive) const {
        telemetry::Span span{"command.dispatch.submit", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.project.id", request.project.value());
        span.attribute("recode.command.id", request.id.value());
        span.attribute("recode.command.correlation_id", request.correlation.value());
        span.attribute("recode.command.kind", core::contracts::command_kind_name(request.payload));
        span.attribute("recode.command.execution_mode", "queued");
        span.attribute("recode.command.priority",
                       priority == workers::WorkPriority::interactive ? "interactive"
                       : priority == workers::WorkPriority::analysis  ? "analysis"
                                                                      : "background");
        auto submitted = workers_->submit(
            request.project, priority,
            [session = std::move(session), request = std::move(request)](workers::CancellationToken token) {
                if (token.stop_requested())
                    return core::Result<core::contracts::CommandResponse>{std::unexpected(
                        core::Error::make(core::DiagnosticCode::cancelled, "Command was cancelled before dispatch"))};
                return session->handle(request);
            });
        if (!submitted) {
            span.fail(submitted.error(), "worker_submission");
            telemetry::log_diagnostic(telemetry::Severity::warning, "worker_pool", "worker_submission",
                                      submitted.error());
            throw std::runtime_error(submitted.error().message);
        }
        // WorkItem captures the active context inside submit(), linking execution to this accepted command request.
        span.result("queued");
        return std::move(*submitted);
    }

private:
    /// Worker pool used to execute asynchronous project commands.
    std::shared_ptr<workers::WorkerPool> workers_;
};

} // namespace recode::runtime::dispatcher
