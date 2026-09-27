import std;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.runtime.telemetry;

/// Runs the private stdio-only worker that owns exactly one isolated live debugger session.
int main() {
    using namespace recode::runtime::rpc;
    using recode::runtime::telemetry::shutdown;

    Transport::configure_binary_stdio();
    Transport transport{std::cin, std::cout, std::cerr};
    BackendService service{DebuggerSessionHosting::in_process_worker};
    Server server{transport,
                  [&](std::string_view method, const JsonValue& params) { return service.handle(method, params); }};
    service.set_debug_event_publisher([&server](JsonValue params) { server.notify("debug/event", std::move(params)); });

    const auto exit_code = server.run("recode-debugger-worker");
    service.shutdown_debugger();
    shutdown();
    return exit_code;
}
