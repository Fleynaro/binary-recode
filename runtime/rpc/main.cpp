import std;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.http_server;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.runtime.telemetry;

/// Runs stdio JSON-RPC and the authenticated HTTP RPC listener in one backend process.
int main() {
    using namespace recode::runtime::rpc;
    using recode::runtime::telemetry::initialize;
    using recode::runtime::telemetry::shutdown;
    Transport::configure_binary_stdio();
    Transport transport{std::cin, std::cout, std::cerr};
    BackendService service;
    Server* active_server = nullptr;
    Server server{transport,
                  [&](std::string_view method, const JsonValue& params) { return service.handle(method, params); }};
    active_server = &server;
    server.set_after_response([&](std::string_view method, const JsonValue& result) {
        if (active_server == nullptr ||
            !(method == "source/renameSymbol" || method == "source/setSymbolType" || method == "source/refreshEntity" ||
              method == "type/create" || method == "type/update" || method == "type/delete" ||
              method == "type/file/create" || method == "type/file/update" || method == "type/file/delete"))
            return;
        active_server->notify("source/changed", object({
                                                    {"changedFiles", result.at("changedFiles")},
                                                    {"removedFiles", result.at("removedFiles")},
                                                    {"invalidatedFiles", result.at("invalidatedFiles")},
                                                    {"sourceVersion", result.at("sourceVersion")},
                                                }));
    });
    HttpServer http_server{server};
    int exit_code = 1;
    initialize("recode-backend");
    try {
        http_server.start();
        exit_code = server.run();
    } catch (const std::exception& error) {
        transport.log(error.what());
    }
    http_server.stop();
    shutdown();
    return exit_code;
}
