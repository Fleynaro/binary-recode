import std;

import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.http_server;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.observability.telemetry;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;

/// Runs stdio JSON-RPC and the authenticated HTTP RPC listener in one backend process.
/// @param argc Number of command-line arguments supplied by the process launcher.
/// @param argv Argument strings; argv[0] identifies the executable directory when the launcher provides it.
/// @return Process exit status from the JSON-RPC server or startup failure handling.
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
    // Resolve telemetry before service construction so its one-time filter snapshot includes local configuration.
    initialize("recode-backend", environment_file);

    Transport::configure_binary_stdio();
    Transport transport{std::cin, std::cout, std::cerr};
    BackendService service;
    Server* active_server = nullptr;
    Server server{transport,
                  [&](std::string_view method, const JsonValue& params) { return service.handle(method, params); }};
    active_server = &server;
    service.set_debug_event_publisher([&server](JsonValue params) { server.notify("debug/event", std::move(params)); });
    service.set_analysis_progress_publisher(
        [&server](JsonValue params) { server.notify("analysis/progress", std::move(params)); });
    // Adds precise generated-file invalidation alongside the server's universal write event.
    server.set_write_completed_hook([&](std::string_view method, const JsonValue& result) {
        if (active_server == nullptr)
            return;
        if (!Server::is_source_change_method(method))
            return;
        active_server->notify("source/changed", object({{"changedFiles", result.at("changedFiles")},
                                                        {"removedFiles", result.at("removedFiles")},
                                                        {"invalidatedFiles", result.at("invalidatedFiles")},
                                                        {"sourceVersion", result.at("sourceVersion")}}));
    });
    HttpServer http_server{server};
    int exit_code = 1;
    try {
        http_server.start();
        exit_code = server.run();
    } catch (const std::exception& error) {
        transport.log(error.what());
    }
    http_server.stop();
    service.shutdown_trace_recording();
    service.shutdown_debugger();
    shutdown();
    return exit_code;
}
