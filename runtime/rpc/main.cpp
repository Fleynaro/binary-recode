import std;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;

/// Runs the production backend process with stdout reserved for framed RPC.
int main() {
    using namespace recode::runtime::rpc;
    Transport::configure_binary_stdio();
    Transport transport{std::cin, std::cout, std::cerr};
    BackendService service;
    Server* active_server = nullptr;
    Server server{
        transport, [&](std::string_view method, const JsonValue& params) {
            auto result = service.handle(method, params);
            if (active_server != nullptr && (method == "source/renameSymbol" || method == "source/setSymbolType" ||
                                             method == "source/refreshEntity")) {
                active_server->notify("source/changed", object({
                                                            {"changedFiles", result.at("changedFiles")},
                                                            {"removedFiles", result.at("removedFiles")},
                                                            {"invalidatedFiles", result.at("invalidatedFiles")},
                                                            {"sourceVersion", result.at("sourceVersion")},
                                                        }));
            }
            return result;
        }};
    active_server = &server;
    try {
        return server.run();
    } catch (const std::exception& error) {
        transport.log(error.what());
        return 1;
    }
}
