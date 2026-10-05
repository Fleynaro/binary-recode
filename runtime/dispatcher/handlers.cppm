// Module purpose: This module implements command handlers that translate validated application intent into
// project-facade calls and user-facing outcomes.
export module recode.runtime.dispatcher.handlers;

import std;
import recode.core;
import recode.runtime.project.session;

export namespace recode::runtime::dispatcher {

namespace core = recode::core;

/// Provides a named command-handler boundary for project sessions.
class CommandHandlers final {
public:
    /// Executes one command through the supplied session commit lane.
    /// @param session Project or debugger session that owns the requested state.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    execute(project::ProjectSession& session, const core::contracts::CommandRequest& request) const {
        return session.handle(request);
    }
};

} // namespace recode::runtime::dispatcher
