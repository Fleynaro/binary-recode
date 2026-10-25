// Module purpose: Owns debugger sessions created by integration cases and closes them reliably during early test exits.
// The declarations here are test-only collaborators imported by focused RPC integration scenarios.
module;

export module recode.runtime.rpc.backend_service.integration_debug_cleanup;

import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.json;
import std;

export namespace recode::runtime::rpc::tests {
/// Owns live sessions created by an integration test and terminates any session left open on early exit.
class DebugSessionCleanup final {
public:
    /// Retains the shared backend service until the tracked sessions have been closed.
    /// @param service Service instance whose lifecycle or state is being observed.
    explicit DebugSessionCleanup(BackendService& service) : service_{service} {}

    /// Clears the event publisher and closes or terminates every tracked debugger session.
    ~DebugSessionCleanup() {
        service_.set_debug_event_publisher({});
        for (const auto& [session_id, action] : session_ids_) {
            try {
                static_cast<void>(
                    service_.handle("debug/session/close", object({{"sessionId", session_id}, {"action", action}})));
            } catch (...) {
            }
        }
    }

    /// Adds one session ID and its required lifecycle action after successful session creation.
    /// @param session_id Debugger session identity to look up or update.
    /// @param action Cleanup action to run when the debugger session closes.
    void track(std::string session_id, std::string action = "terminate") {
        session_ids_.emplace_back(std::move(session_id), std::move(action));
    }

private:
    /// Backend service used to close debugger sessions created by test cases.
    BackendService& service_;
    /// Backend and frontend session identity pairs to close during cleanup.
    std::vector<std::pair<std::string, std::string>> session_ids_;
};
} // namespace recode::runtime::rpc::tests
