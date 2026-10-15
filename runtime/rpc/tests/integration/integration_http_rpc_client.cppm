// Module purpose: Routes debugger test calls through the production JSON-RPC server's HTTP dispatch mode.
// The declarations here are test-only collaborators imported by focused RPC integration scenarios.
module;

export module recode.runtime.rpc.backend_service.integration_http_rpc_client;

import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import std;

export namespace recode::runtime::rpc::tests {
/// Sends debugger integration calls through the JSON-RPC processor using its HTTP transport path.
class HttpRpcTestClient final {
public:
    /// Binds one test client to the shared stdio/HTTP request dispatcher.
    /// @param server RPC server instance being configured.
    explicit HttpRpcTestClient(Server& server) : server_{server} {}

    /// Dispatches one metadata-bearing JSON-RPC request through the production HTTP transport path.
    /// @param method RPC method name or HTTP verb selected for dispatch.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @return The result value from a successful response.
    /// @throws RpcError If dispatch returns no response or a malformed/error response.
    [[nodiscard]] JsonValue handle(std::string_view method, const JsonValue& params) {
        auto request_params = params;
        const auto current_id = request_id_.fetch_add(1U, std::memory_order_relaxed) + 1U;
        request_params.object().insert_or_assign(
            "__recode", object({{"operation_id", "op_debugger_http_" + std::to_string(current_id)},
                                {"traceparent", "00-4bf92f3577b34da6a3ce929d0e0e4736-00f067aa0ba902b7-01"}}));
        const auto response = server_.process(object({{"jsonrpc", "2.0"},
                                                      {"id", static_cast<std::int64_t>(current_id)},
                                                      {"method", std::string{method}},
                                                      {"params", std::move(request_params)}}),
                                              "http");
        if (!response)
            throw RpcError{-32001, "HTTP-style debugger request returned no response"};
        if (const auto* error = response->find("error")) {
            const auto* code = error->find("code");
            const auto* message = error->find("message");
            const auto* data = error->find("data");
            if (code == nullptr || message == nullptr)
                throw RpcError{-32001, "HTTP-style debugger request returned a malformed JSON-RPC error"};
            throw RpcError{code->integer(), message->string(),
                           data == nullptr ? std::nullopt : std::optional<JsonValue>{*data}};
        }
        return response->at("result");
    }

private:
    /// HTTP test server that dispatches this clientвЂ™s JSON-RPC requests.
    Server& server_;
    /// Gives concurrent test requests unique JSON-RPC IDs without coupling their dispatch order.
    std::atomic_uint64_t request_id_{};
};

/// Continues one session until the requested native breakpoint fires and its asynchronous operation completes.
/// The backend uses HTTP-mode RPC dispatch and consumes queued events rather than reading DbgEng state directly.
/// @param backend HTTP-style test client bound to the production RPC dispatcher.
/// @param session_id Owning debug session whose continuation and events are observed.
/// @param runtime_address Exact absolute address expected in the native breakpoint-hit event.
/// @param timeout Maximum total duration for all loader stops and continuation events.
/// @return True when the requested breakpoint hit is observed before the timeout; false otherwise.
/// @throws std::runtime_error If continuation fails or does not enter the running state.
[[nodiscard]] bool continue_until_breakpoint_hit(HttpRpcTestClient& backend, std::string_view session_id,
                                                 std::string_view runtime_address, std::chrono::seconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto continued =
            backend.handle("debug/session/continue", object({{"sessionId", std::string{session_id}}}));
        if (!continued.at("running").boolean())
            throw std::runtime_error("debug/session/continue did not start the selected session");

        bool continuation_completed = false;
        bool requested_breakpoint_hit = false;
        while (!continuation_completed && std::chrono::steady_clock::now() < deadline) {
            const auto events =
                backend.handle("debug/session/events", object({{"sessionId", std::string{session_id}}}));
            for (const auto& event : events.array()) {
                if (event.at("kind").string() == "breakpointHit" && event.at("address").string() == runtime_address)
                    requested_breakpoint_hit = true;
                if (event.at("kind").string() != "operationCompleted")
                    continue;
                const auto& result = event.at("result");
                if (result.at("operation").string() != "continue")
                    continue;
                if (!result.at("success").boolean())
                    throw std::runtime_error("debug/session/continue failed before the listing breakpoint hit");
                continuation_completed = true;
            }
            if (!continuation_completed)
                std::this_thread::sleep_for(std::chrono::milliseconds{10});
        }
        if (requested_breakpoint_hit && continuation_completed)
            return true;
        if (!continuation_completed)
            return false;
    }
    return false;
}
} // namespace recode::runtime::rpc::tests
