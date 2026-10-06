// Module purpose: This module owns the platform socket listener for authenticated HTTP JSON-RPC requests, joining
// bounded parsing with the shared processor while keeping networking out of endpoint services.
module;

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <cerrno>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#endif

export module recode.runtime.rpc.http_server;

import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import recode.runtime.rpc.http.authentication;
import recode.runtime.rpc.http.request_parser;
import recode.runtime.telemetry;
import std;

namespace recode::runtime::rpc {

namespace {

/// Uses an all-bits-one sentinel that matches `INVALID_SOCKET` and POSIX `-1`.
using NativeSocket = std::uintptr_t;
constexpr NativeSocket invalid_socket = std::numeric_limits<NativeSocket>::max();

/// Closes one platform socket without throwing during cleanup.
/// @param socket Accepted socket whose HTTP request is being served.
void close_socket(NativeSocket socket) noexcept {
    if (socket == invalid_socket)
        return;
#if defined(_WIN32)
    static_cast<void>(closesocket(socket));
#else
    static_cast<void>(::close(socket));
#endif
}

/// Returns the platform's most recent socket error code.
[[nodiscard]] int socket_error() noexcept {
#if defined(_WIN32)
    return WSAGetLastError();
#else
    return errno;
#endif
}

/// Returns true when the listener's readiness wait was interrupted by a signal.
/// @param error Failure value to format or propagate.
[[nodiscard]] bool is_interrupted_socket_error(int error) noexcept {
#if defined(_WIN32)
    return error == WSAEINTR;
#else
    return error == EINTR;
#endif
}

/// Returns a borrowed environment value or an empty string when it is unset.
/// @param name Name to resolve, look up, or assign.
[[nodiscard]] std::string environment_value(const char* name) {
    const auto* value = std::getenv(name);
    return value == nullptr ? std::string{} : std::string{value};
}

/// Converts a filesystem path to UTF-8 for the JSON discovery record.
/// @param path Filesystem path of the selected artifact or resource.
[[nodiscard]] std::string path_utf8(const std::filesystem::path& path) {
    const auto encoded = path.u8string();
    return {reinterpret_cast<const char*>(encoded.data()), encoded.size()};
}

/// Resolves the per-user discovery directory unless an explicit path is configured.
[[nodiscard]] std::filesystem::path discovery_directory() {
    const auto configured = environment_value("RECODE_RPC_DISCOVERY_DIR");
    if (!configured.empty())
        return std::filesystem::absolute(std::filesystem::path(configured)).lexically_normal();
#if defined(_WIN32)
    const auto local_app_data = environment_value("LOCALAPPDATA");
    if (local_app_data.empty())
        return std::filesystem::temp_directory_path() / "recode-runtime-rpc";
    return std::filesystem::path(local_app_data) / "ReCode" / "runtime-rpc";
#else
    const auto state_home = environment_value("XDG_STATE_HOME");
    if (!state_home.empty())
        return std::filesystem::path(state_home) / "recode" / "runtime-rpc";
    const auto home = environment_value("HOME");
    if (!home.empty())
        return std::filesystem::path(home) / ".local" / "state" / "recode" / "runtime-rpc";
    return std::filesystem::temp_directory_path() / "recode-runtime-rpc";
#endif
}

/// Returns the process ID for diagnostics and discovery without platform-specific call sites.
[[nodiscard]] std::int64_t process_id() noexcept {
#if defined(_WIN32)
    return static_cast<std::int64_t>(GetCurrentProcessId());
#else
    return static_cast<std::int64_t>(::getpid());
#endif
}

/// Owns one bounded, single-request HTTP envelope accepted by the local RPC listener.
struct HttpRequest {
    /// HTTP or RPC method name selected for dispatch.
    std::string method;
    /// Target address or value affected by this operation.
    std::string target;
    /// Normalized HTTP header names and their values.
    std::unordered_map<std::string, std::string> headers;
    /// Text representing the body in this HTTP request.
    std::string body;
};

/// Reads one HTTP request and enforces bounded headers and JSON body framing.
/// @param client RPC client connection that receives the response or notification.
[[nodiscard]] HttpRequest read_request(NativeSocket client) {
    std::string wire;
    wire.reserve(8192U);
    std::array<char, 8192> buffer{};
    auto boundary = std::string::npos;
    while ((boundary = wire.find("\r\n\r\n")) == std::string::npos) {
        if (wire.size() >= 8192U)
            throw std::runtime_error("HTTP request headers exceed 8192 bytes");
        const auto received = ::recv(client, buffer.data(), static_cast<int>(buffer.size()), 0);
        if (received <= 0)
            throw std::runtime_error("HTTP request ended before its headers were complete");
        wire.append(buffer.data(), static_cast<std::size_t>(received));
    }

    const auto header_end = boundary + 4U;
    const auto parsed_head = http::RequestParser::parse_head(std::string_view{wire}.substr(0U, boundary));
    HttpRequest request;
    request.method = parsed_head.method;
    request.target = parsed_head.target;
    request.headers = parsed_head.headers;
    const auto body_offset = header_end;
    while (wire.size() - body_offset < parsed_head.content_length) {
        const auto received = ::recv(client, buffer.data(), static_cast<int>(buffer.size()), 0);
        if (received <= 0)
            throw std::runtime_error("HTTP request body is truncated");
        wire.append(buffer.data(), static_cast<std::size_t>(received));
    }
    request.body = wire.substr(body_offset, parsed_head.content_length);
    return request;
}

/// Sends all bytes of a bounded HTTP response, retrying partial socket writes.
/// @param socket Accepted socket whose HTTP request is being served.
/// @param content Response or request bytes to send through the socket.
void send_all(NativeSocket socket, std::string_view content) {
    std::size_t offset = 0;
    while (offset < content.size()) {
        const auto remaining = content.size() - offset;
        const auto chunk =
            static_cast<int>((std::min)(remaining, static_cast<std::size_t>(std::numeric_limits<int>::max())));
        const auto sent = ::send(socket, content.data() + offset, chunk, 0);
        if (sent <= 0)
            throw std::runtime_error("HTTP response could not be written to the client");
        offset += static_cast<std::size_t>(sent);
    }
}

/// Writes one close-delimited HTTP/1.1 response with an exact byte length.
/// @param socket Accepted socket whose HTTP request is being served.
/// @param status Operation status to publish to task observers.
/// @param reason HTTP reason phrase associated with the response status.
/// @param body HTTP response body to send to the client.
/// @param content_type MIME content type written in the HTTP response headers.
void write_response(NativeSocket socket, int status, std::string_view reason, std::string_view body,
                    std::string_view content_type = "application/json; charset=utf-8") {
    std::string response = "HTTP/1.1 " + std::to_string(status) + " " + std::string(reason) + "\r\n";
    response += "Content-Type: " + std::string(content_type) + "\r\n";
    response += "Content-Length: " + std::to_string(body.size()) + "\r\n";
    response += "Connection: close\r\n\r\n";
    response.append(body);
    send_all(socket, response);
}

/// Formats the UTC launch timestamp as Unix epoch milliseconds for manifest consumers.
[[nodiscard]] std::int64_t epoch_milliseconds() noexcept {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch())
        .count();
}

} // namespace

} // namespace recode::runtime::rpc

export namespace recode::runtime::rpc {

/// Serves the shared runtime JSON-RPC dispatcher over loopback HTTP and owns its discovery manifest.
/// The listener is created before the serving thread and stopped before the backend telemetry provider is shut down.
class HttpServer final {
public:
    /// Retains the shared JSON-RPC dispatcher without taking ownership of it.
    /// @param server RPC server instance being configured.
    explicit HttpServer(Server& server) : server_(server) {}

    /// Stops the listener and removes only this server's discovery record.
    ~HttpServer() {
        stop();
    }

    /// Starts an authenticated HTTP listener and atomically publishes its discovery manifest.
    void start() {
        if (started_)
            return;
        telemetry::initialize("recode-backend");
        telemetry::Span span{"rpc.http.start", {}, telemetry::SpanKind::internal, "rpc.http"};
        try {
            configure();
            initialize_sockets();
            bind_listener();
            publish_manifest();
            stopping_.store(false, std::memory_order_release);
            serving_thread_ = std::thread([this] { serve(); });
            started_ = true;
            span.attribute("rpc.http.host", host_);
            span.attribute("rpc.http.port", static_cast<std::int64_t>(port_));
            span.result("ok");
            telemetry::log(telemetry::Severity::info, "rpc.http", "HTTP JSON-RPC listener started",
                           std::array{telemetry::Field{"rpc.http.host", host_},
                                      telemetry::Field{"rpc.http.port", static_cast<std::int64_t>(port_)},
                                      telemetry::Field{"recode.instance_id", instance_id_},
                                      telemetry::Field{"recode.worktree", worktree_}});
        } catch (const std::exception& error) {
            span.fail("HTTP JSON-RPC listener startup failed");
            close_socket(listener_);
            listener_ = invalid_socket;
            remove_manifest();
            cleanup_sockets();
            telemetry::log(telemetry::Severity::error, "rpc.http", "HTTP JSON-RPC listener failed to start");
            throw std::runtime_error(std::string("Unable to start the local HTTP JSON-RPC listener: ") + error.what());
        }
    }

    /// Stops accepting requests, waits for the active request, and removes the owned manifest.
    void stop() noexcept {
        if (!started_ && listener_ == invalid_socket)
            return;
        telemetry::Span span{"rpc.http.stop", {}, telemetry::SpanKind::internal, "rpc.http"};
        stopping_.store(true, std::memory_order_release);
        if (serving_thread_.joinable())
            serving_thread_.join();
        close_socket(listener_);
        listener_ = invalid_socket;
        remove_manifest();
        cleanup_sockets();
        started_ = false;
        telemetry::log(telemetry::Severity::info, "rpc.http", "HTTP JSON-RPC listener stopped",
                       std::array{telemetry::Field{"recode.instance_id", instance_id_}});
        span.result("ok");
    }

private:
    /// Loads bounded listener settings and captures the owning worktree identity.
    void configure() {
        host_ = environment_value("RECODE_RPC_HTTP_HOST");
        if (host_.empty())
            host_ = "127.0.0.1";
        if (host_.size() > 255U)
            throw std::runtime_error("RECODE_RPC_HTTP_HOST must be at most 255 characters");

        port_ = 0;
        const auto configured_port = environment_value("RECODE_RPC_HTTP_PORT");
        if (!configured_port.empty()) {
            unsigned int parsed{};
            const auto [end, error] =
                std::from_chars(configured_port.data(), configured_port.data() + configured_port.size(), parsed);
            if (error != std::errc{} || end != configured_port.data() + configured_port.size() || parsed > 65535U)
                throw std::runtime_error("RECODE_RPC_HTTP_PORT must be an integer between 0 and 65535");
            port_ = static_cast<std::uint16_t>(parsed);
        }

        discovery_directory_ = discovery_directory();
        restrict_discovery_permissions_ = environment_value("RECODE_RPC_DISCOVERY_DIR").empty();
        const auto workspace = environment_value("RECODE_RPC_WORKSPACE");
        worktree_ = workspace.empty() ? path_utf8(std::filesystem::current_path()) : workspace;
        instance_id_ = telemetry::make_operation_id().value();
        auth_token_ = telemetry::make_operation_id().value();
    }

    /// Initializes the platform socket runtime once for this listener.
    void initialize_sockets() {
#if defined(_WIN32)
        WSADATA data{};
        const auto result = WSAStartup(MAKEWORD(2, 2), &data);
        if (result != 0)
            throw std::runtime_error("Winsock initialization failed with code " + std::to_string(result));
        sockets_initialized_ = true;
#endif
    }

    /// Releases the platform socket runtime after the listening socket is closed.
    void cleanup_sockets() noexcept {
#if defined(_WIN32)
        if (sockets_initialized_) {
            static_cast<void>(WSACleanup());
            sockets_initialized_ = false;
        }
#endif
    }

    /// Binds the requested host/port, resolves ephemeral ports, and starts listening.
    void bind_listener() {
        addrinfo hints{};
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
        hints.ai_protocol = IPPROTO_TCP;
        addrinfo* addresses = nullptr;
        const auto service = std::to_string(port_);
        const auto lookup = getaddrinfo(host_.c_str(), service.c_str(), &hints, &addresses);
        if (lookup != 0)
            throw std::runtime_error("RECODE_RPC_HTTP_HOST could not be resolved");
        std::unique_ptr<addrinfo, decltype(&freeaddrinfo)> address_guard{addresses, freeaddrinfo};
        for (auto* address = addresses; address != nullptr; address = address->ai_next) {
            const auto candidate = ::socket(address->ai_family, address->ai_socktype, address->ai_protocol);
            if (candidate == invalid_socket)
                continue;
            const int enabled = 1;
            static_cast<void>(setsockopt(candidate, SOL_SOCKET, SO_REUSEADDR,
#if defined(_WIN32)
                                         reinterpret_cast<const char*>(&enabled),
#else
                                         &enabled,
#endif
                                         sizeof(enabled)));
            if (::bind(candidate, address->ai_addr, static_cast<int>(address->ai_addrlen)) == 0 &&
                ::listen(candidate, SOMAXCONN) == 0) {
                listener_ = candidate;
                break;
            }
            close_socket(candidate);
        }
        if (listener_ == invalid_socket)
            throw std::runtime_error("the configured HTTP host/port is unavailable");

        sockaddr_storage bound_address{};
#if defined(_WIN32)
        int address_size = sizeof(bound_address);
#else
        socklen_t address_size = sizeof(bound_address);
#endif
        if (getsockname(listener_, reinterpret_cast<sockaddr*>(&bound_address), &address_size) != 0)
            throw std::runtime_error("the bound HTTP port could not be determined");
        if (bound_address.ss_family == AF_INET)
            port_ = ntohs(reinterpret_cast<const sockaddr_in*>(&bound_address)->sin_port);
        else if (bound_address.ss_family == AF_INET6)
            port_ = ntohs(reinterpret_cast<const sockaddr_in6*>(&bound_address)->sin6_port);
        else
            throw std::runtime_error("the HTTP listener bound an unsupported address family");
    }

    /// Atomically writes this instance's endpoint, worktree, and bearer token for local discovery.
    void publish_manifest() {
        std::filesystem::create_directories(discovery_directory_);
        if (restrict_discovery_permissions_) {
            std::error_code permission_error;
            std::filesystem::permissions(discovery_directory_, std::filesystem::perms::owner_all,
                                         std::filesystem::perm_options::replace, permission_error);
            if (permission_error)
                throw std::runtime_error("the private discovery directory permissions could not be set: " +
                                         permission_error.message());
        }
        manifest_path_ = discovery_directory_ / (instance_id_ + ".json");
        auto temporary_path = manifest_path_;
        temporary_path += ".tmp";
        const auto manifest = object({{"protocolVersion", std::int64_t{1}},
                                      {"instanceId", instance_id_},
                                      {"pid", process_id()},
                                      {"processName", "recode-backend"},
                                      {"host", host_},
                                      {"port", static_cast<std::int64_t>(port_)},
                                      {"worktree", worktree_},
                                      {"startedAtEpochMs", epoch_milliseconds()},
                                      {"authToken", auth_token_}});
        try {
            std::ofstream output(temporary_path, std::ios::binary | std::ios::trunc);
            if (!output)
                throw std::runtime_error("the discovery manifest could not be created");
#if !defined(_WIN32)
            if (restrict_discovery_permissions_) {
                std::error_code permission_error;
                std::filesystem::permissions(temporary_path,
                                             std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
                                             std::filesystem::perm_options::replace, permission_error);
                if (permission_error)
                    throw std::runtime_error("the private discovery manifest permissions could not be set: " +
                                             permission_error.message());
            }
#endif
            output << manifest.stringify();
            output.flush();
            if (!output)
                throw std::runtime_error("the discovery manifest could not be written");
            output.close();
            if (!output)
                throw std::runtime_error("the discovery manifest could not be closed cleanly");
            std::error_code rename_error;
            std::filesystem::rename(temporary_path, manifest_path_, rename_error);
            if (rename_error)
                throw std::runtime_error("the discovery manifest could not be published: " + rename_error.message());
        } catch (...) {
            std::error_code ignored;
            std::filesystem::remove(temporary_path, ignored);
            throw;
        }
    }

    /// Removes only the manifest path owned by this server instance.
    void remove_manifest() noexcept {
        if (manifest_path_.empty())
            return;
        std::error_code ignored;
        std::filesystem::remove(manifest_path_, ignored);
        manifest_path_.clear();
    }

    /// Accepts and serves one bounded HTTP request at a time until shutdown begins.
    void serve() noexcept {
        while (!stopping_.load(std::memory_order_acquire)) {
            fd_set readable;
            FD_ZERO(&readable);
            FD_SET(listener_, &readable);
            timeval timeout{0, 200000};
#if defined(_WIN32)
            const auto ready = ::select(0, &readable, nullptr, nullptr, &timeout);
#else
            const auto ready = ::select(listener_ + 1, &readable, nullptr, nullptr, &timeout);
#endif
            if (ready == 0)
                continue;
            if (ready < 0) {
                const auto error = socket_error();
                if (is_interrupted_socket_error(error))
                    continue;
                if (!stopping_.load(std::memory_order_acquire))
                    telemetry::log(telemetry::Severity::warning, "rpc.http", "HTTP listener accept polling failed",
                                   std::array{telemetry::Field{"rpc.socket.error", static_cast<std::int64_t>(error)}});
                break;
            }
            const auto client = ::accept(listener_, nullptr, nullptr);
            if (client == invalid_socket) {
                if (stopping_.load(std::memory_order_acquire))
                    break;
                telemetry::log(
                    telemetry::Severity::warning, "rpc.http", "HTTP client could not be accepted",
                    std::array{telemetry::Field{"rpc.socket.error", static_cast<std::int64_t>(socket_error())}});
                continue;
            }
            serve_client(client);
            close_socket(client);
        }
    }

    /// Validates one HTTP client, authenticates RPC access, and dispatches the JSON-RPC body.
    /// @param client RPC client connection that receives the response or notification.
    void serve_client(NativeSocket client) noexcept {
        try {
            const auto request = read_request(client);
            if (request.method == "GET" && request.target == "/health") {
                write_response(
                    client, 200, "OK",
                    object({{"status", "ready"}, {"instanceId", instance_id_}, {"worktree", worktree_}}).stringify());
                return;
            }
            if (request.method != "POST" || request.target != "/rpc") {
                write_response(client, 404, "Not Found", R"({"error":"Use POST /rpc or GET /health"})");
                return;
            }
            const auto authorization = request.headers.find("authorization");
            const auto supplied =
                authorization == request.headers.end() ? std::string_view{} : std::string_view{authorization->second};
            const auto expected = "Bearer " + auth_token_;
            if (!http::Authentication::token_matches(supplied, expected)) {
                write_response(client, 401, "Unauthorized", R"({"error":"Valid bearer authorization is required"})");
                return;
            }

            JsonValue response;
            try {
                const auto rpc_request = JsonValue::parse(request.body);
                const auto rpc_response = server_.process(rpc_request, "http");
                if (!rpc_response) {
                    write_response(client, 204, "No Content", {}, "application/json; charset=utf-8");
                    return;
                }
                response = *rpc_response;
            } catch (const std::exception& error) {
                response = object({{"jsonrpc", "2.0"},
                                   {"id", nullptr},
                                   {"error", object({{"code", std::int64_t{-32700}}, {"message", error.what()}})}});
            }
            write_response(client, 200, "OK", response.stringify());
        } catch (const std::exception& error) {
            telemetry::log(telemetry::Severity::warning, "rpc.http", "HTTP request was rejected",
                           std::array{telemetry::Field{"rpc.error.type", std::string{"invalid_http_request"}}});
            try {
                write_response(client, 400, "Bad Request",
                               object({{"error", "Invalid HTTP request"}, {"detail", error.what()}}).stringify());
            } catch (...) {
            }
        } catch (...) {
            telemetry::log(telemetry::Severity::warning, "rpc.http", "HTTP request failed unexpectedly");
        }
    }

    /// RPC server that dispatches authenticated HTTP requests.
    Server& server_;
    /// Directory where this server publishes its instance discovery manifest.
    std::filesystem::path discovery_directory_;
    /// Path of the discovery manifest created for this server instance.
    std::filesystem::path manifest_path_;
    /// Host interface used for the HTTP listener binding.
    std::string host_;
    /// Repository worktree path recorded in the discovery manifest.
    std::string worktree_;
    /// Unique identity used to distinguish this server from other backend instances.
    std::string instance_id_;
    /// Bearer token required before the listener dispatches an RPC request.
    std::string auth_token_;
    /// Loopback TCP port on which the server listens.
    std::uint16_t port_{};
    /// Bound TCP socket that accepts HTTP client connections.
    NativeSocket listener_{invalid_socket};
    /// Thread that accepts connections and serves HTTP requests.
    std::thread serving_thread_;
    /// Whether the server is stopping and rejecting new requests.
    std::atomic_bool stopping_{};
    /// Whether the server has completed startup.
    bool started_{};
    /// Whether discovery files receive restricted filesystem permissions.
    bool restrict_discovery_permissions_{};
#if defined(_WIN32)
    /// Indicates that Winsock startup succeeded and socket cleanup is required.
    bool sockets_initialized_{};
#endif
};

} // namespace recode::runtime::rpc
