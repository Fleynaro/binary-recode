import std;

import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.observability.telemetry;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;

/// Runs the private stdio-only worker that owns exactly one isolated live debugger session.
/// @param argc Number of command-line arguments supplied by the process launcher.
/// @param argv Argument strings; argv[0] identifies the executable directory when the launcher provides it.
/// @return Process exit status from the worker JSON-RPC server.
int main(int argc, char** argv) {
    using namespace recode::runtime::rpc;
    using recode::observability::telemetry::initialize;
    using recode::observability::telemetry::shutdown;

    std::filesystem::path environment_file;
    if (argc > 0 && argv != nullptr && argv[0] != nullptr && argv[0][0] != '\0') {
        std::error_code executable_path_error;
        const auto executable_path = std::filesystem::absolute(argv[0], executable_path_error);
        if (!executable_path_error)
            environment_file = executable_path.parent_path() / ".env";
    }
    // The isolated worker is a separate process, so load the same backend-local filter settings before RPC setup.
    initialize("recode-debugger-worker", environment_file);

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
