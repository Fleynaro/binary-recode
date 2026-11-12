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
import recode.observability.telemetry;
import std;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;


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

/// Maps platform socket failures to stable categories while retaining the exact numeric code separately.
/// @param error Native Winsock or POSIX socket error returned by the failed operation.
/// @return Bounded cross-platform category suitable for structured telemetry.
[[nodiscard]] std::string_view socket_error_name(int error) noexcept {
#if defined(_WIN32)
    if (error == WSAEINTR)
        return "interrupted";
    if (error == WSAEWOULDBLOCK)
        return "would_block";
    if (error == WSAEACCES)
        return "access_denied";
    if (error == WSAEADDRINUSE)
        return "address_in_use";
    if (error == WSAECONNABORTED)
        return "connection_aborted";
    if (error == WSAECONNRESET)
        return "connection_reset";
#else
    if (error == EINTR)
        return "interrupted";
    if (error == EAGAIN || error == EWOULDBLOCK)
        return "would_block";
    if (error == EACCES)
        return "access_denied";
    if (error == EADDRINUSE)
        return "address_in_use";
    if (error == ECONNABORTED)
        return "connection_aborted";
    if (error == ECONNRESET)
        return "connection_reset";
#endif
    return "other";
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

/// Preserves request-framing failure categories while the socket layer translates parser errors.
class HttpRequestReadError final : public std::runtime_error {
public:
    /// Creates a categorized failure for one incomplete or invalid HTTP request.
    /// @param category Stable bounded framing or size-limit category.
    /// @param message Human-readable explanation retained for the HTTP error response.
    /// @param known_body_bytes Declared body length when parsing reached Content-Length.
    HttpRequestReadError(std::string_view category, std::string message,
                         std::optional<std::size_t> known_body_bytes = std::nullopt)
        : std::runtime_error(std::move(message)), category_(category), known_body_bytes_(known_body_bytes) {}

    /// Returns the bounded category selected at the framing boundary.
    [[nodiscard]] std::string_view category() const noexcept {
        return category_;
    }

    /// Returns the declared body length when it was known before the failure.
    [[nodiscard]] std::optional<std::size_t> known_body_bytes() const noexcept {
        return known_body_bytes_;
    }

private:
    /// Stable request failure name that does not depend on parsing message text.
    std::string category_;
    /// Declared body size available before the request was rejected.
    std::optional<std::size_t> known_body_bytes_;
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
            throw HttpRequestReadError{"headers_too_large", "HTTP request headers exceed 8192 bytes"};
        const auto received = ::recv(client, buffer.data(), static_cast<int>(buffer.size()), 0);
        if (received <= 0)
            throw HttpRequestReadError{"incomplete_headers", "HTTP request ended before its headers were complete"};
        wire.append(buffer.data(), static_cast<std::size_t>(received));
    }

    const auto header_end = boundary + 4U;
    http::RequestHead parsed_head;
    try {
        parsed_head = http::RequestParser::parse_head(std::string_view{wire}.substr(0U, boundary));
    } catch (const http::RequestParseError& error) {
        const auto known_body_bytes = error.failure() == http::RequestParseFailure::body_too_large
                                          ? std::optional<std::size_t>{error.known_body_bytes()}
                                          : std::nullopt;
        throw HttpRequestReadError{error.category_name(), error.what(), known_body_bytes};
    }
    HttpRequest request;
    request.method = parsed_head.method;
    request.target = parsed_head.target;
    request.headers = parsed_head.headers;
    const auto body_offset = header_end;
    while (wire.size() - body_offset < parsed_head.content_length) {
        const auto received = ::recv(client, buffer.data(), static_cast<int>(buffer.size()), 0);
        if (received <= 0)
            throw HttpRequestReadError{"body_truncated", "HTTP request body is truncated",
                                       parsed_head.content_length};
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
    explicit HttpServer(Server& server) : server_(server) {
        server_.set_notification_hook([this](const JsonValue& notification) {
            retain_notification(notification);
        });
        server_.set_notification_poller([this](const JsonValue& params) {
            return poll_notifications(params);
        });
    }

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
                                      telemetry::Field{"recode.worktree.configured", !worktree_.empty()}});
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
        if (!started_ && listener_ == invalid_socket) {
            server_.set_notification_hook({});
            server_.set_notification_poller({});
            return;
        }
        telemetry::Span span{"rpc.http.stop", {}, telemetry::SpanKind::internal, "rpc.http"};
        stopping_.store(true, std::memory_order_release);
        notification_changed_.notify_all();
        if (serving_thread_.joinable())
            serving_thread_.join();
        close_socket(listener_);
        listener_ = invalid_socket;
        remove_manifest();
        cleanup_sockets();
        server_.set_notification_hook({});
        server_.set_notification_poller({});
        started_ = false;
        telemetry::log(telemetry::Severity::info, "rpc.http", "HTTP JSON-RPC listener stopped",
                       std::array{telemetry::Field{"recode.instance_id", instance_id_}});
        span.result("ok");
    }

private:
    /// One retained notification with bounded serialized-size accounting.
    struct RetainedNotification final {
        std::uint64_t sequence{};
        JsonValue value;
        std::size_t bytes{};
    };

    /// Copies one published event into the count- and byte-bounded HTTP replay window.
    /// @param notification Complete JSON-RPC notification emitted by the native server.
    void retain_notification(const JsonValue& notification) {
        const auto encoded_size = notification.stringify().size();
        constexpr std::size_t maximum_notification_bytes = 512U * 1024U;
        constexpr std::size_t maximum_retained_bytes = 8U * 1024U * 1024U;
        constexpr std::size_t maximum_retained_count = 2048U;
        const std::scoped_lock lock{notification_mutex_};
        const auto sequence = next_notification_sequence_++;
        if (encoded_size > maximum_notification_bytes)
            return;
        while (!notifications_.empty() &&
               (notifications_.size() >= maximum_retained_count ||
                retained_notification_bytes_ + encoded_size > maximum_retained_bytes)) {
            retained_notification_bytes_ -= notifications_.front().bytes;
            notifications_.pop_front();
        }
        notifications_.push_back(RetainedNotification{sequence, notification, encoded_size});
        retained_notification_bytes_ += encoded_size;
        notification_changed_.notify_all();
    }

    /// Validates and serves one bounded cursor-based notification long poll.
    /// @param params JSON object containing the cursor, wait duration, and requested event limit.
    /// @return A page with a stable cursor and explicit replay-gap metadata.
    [[nodiscard]] JsonValue poll_notifications(const JsonValue& params) {
        if (!params.is_object())
            throw RpcError{-32602, "notifications/next params must be an object"};
        const auto* wait_value = params.find("waitMs");
        const auto* limit_value = params.find("limit");
        if ((wait_value != nullptr && !wait_value->is_integer()) ||
            (limit_value != nullptr && !limit_value->is_integer()))
            throw RpcError{-32602, "notifications/next waitMs must be 0-500 and limit must be 1-64"};
        const auto wait_ms = wait_value == nullptr ? std::int64_t{0} : wait_value->integer();
        const auto limit = limit_value == nullptr ? std::int64_t{64} : limit_value->integer();
        if (wait_ms < 0 || wait_ms > 500 || limit < 1 || limit > 64)
            throw RpcError{-32602, "notifications/next waitMs must be 0-500 and limit must be 1-64"};

        const auto* cursor_value = params.find("afterSequence");
        std::optional<std::uint64_t> requested_cursor;
        if (cursor_value != nullptr) {
            if (!cursor_value->is_string() || cursor_value->string().empty())
                throw RpcError{-32602, "afterSequence must be a non-empty decimal string"};
            std::uint64_t parsed{};
            const auto& encoded = cursor_value->string();
            const auto [end, error] =
                std::from_chars(encoded.data(), encoded.data() + encoded.size(), parsed);
            if (error != std::errc{} || end != encoded.data() + encoded.size())
                throw RpcError{-32602, "afterSequence must be a non-empty decimal string"};
            requested_cursor = parsed;
        }

        std::unique_lock lock{notification_mutex_};
        const auto checkpoint = requested_cursor.value_or(next_notification_sequence_ - 1U);
        if (!requested_cursor || wait_ms == 0) {
            return notification_page(checkpoint, static_cast<std::size_t>(limit), false);
        }
        const auto ready = notification_changed_.wait_for(
            lock, std::chrono::milliseconds{wait_ms}, [&] {
                return stopping_.load(std::memory_order_acquire) ||
                       (!notifications_.empty() && notifications_.back().sequence > checkpoint);
            });
        return notification_page(checkpoint, static_cast<std::size_t>(limit), !ready);
    }

    /// Builds one bounded JSON result while holding the notification queue lock.
    /// @param cursor Highest sequence already consumed by this caller.
    /// @param limit Maximum event count requested by the client.
    /// @param timed_out Whether the bounded wait elapsed without a newer event.
    [[nodiscard]] JsonValue notification_page(std::uint64_t cursor, std::size_t limit, bool timed_out) const {
        const auto oldest = notifications_.empty() ? next_notification_sequence_ : notifications_.front().sequence;
        bool gap = cursor + (cursor != std::numeric_limits<std::uint64_t>::max() ? 1U : 0U) < oldest;
        const auto first_sequence = gap ? oldest : cursor + 1U;
        JsonValue::Array events;
        auto next_sequence = cursor;
        std::size_t result_bytes{};
        constexpr std::size_t maximum_result_bytes = 1024U * 1024U;
        for (const auto& event : notifications_) {
            if (event.sequence < first_sequence)
                continue;
            if (event.sequence > next_sequence +
                                     (next_sequence != std::numeric_limits<std::uint64_t>::max() ? 1U : 0U))
                gap = true;
            if (events.size() >= limit || event.bytes > maximum_result_bytes - 512U - result_bytes)
                break;
            const auto* method = event.value.find("method");
            const auto* event_params = event.value.find("params");
            if (method == nullptr || event_params == nullptr)
                continue;
            events.push_back(object({{"sequence", std::to_string(event.sequence)},
                                     {"method", *method},
                                     {"params", *event_params}}));
            next_sequence = event.sequence;
            result_bytes += event.bytes;
        }
        return object({{"events", JsonValue{std::move(events)}},
                       {"nextSequence", std::to_string(next_sequence)},
                       {"timedOut", timed_out},
                       {"gap", gap},
                       {"oldestAvailableSequence", std::to_string(oldest)}});
    }

    /// Carries bounded rejection counts for one HTTP diagnostic category.
    struct HttpDiagnosticSnapshot final {
        /// Number of times this category has occurred in this listener instance.
        std::uint64_t occurrence_count{};
        /// Number of warning logs suppressed by the periodic sample interval.
        std::uint64_t suppressed_log_count{};
        /// Whether this occurrence should emit its warning summary.
        bool emit_log{};
    };

    /// Counts one finite HTTP diagnostic category and samples repeated warning logs.
    /// @param span Request span receiving the cumulative diagnostic counters.
    /// @param category Stable code-owned category from the HTTP ingress vocabulary.
    /// @return Current occurrence count, prior suppressed-log count, and log sampling decision.
    [[nodiscard]] HttpDiagnosticSnapshot record_http_diagnostic(telemetry::Span& span,
                                                                 std::string_view category) noexcept {
        const auto bucket = http_diagnostic_bucket(category);
        const auto occurrence = http_diagnostic_counts_[bucket].fetch_add(1U, std::memory_order_relaxed) + 1U;
        constexpr std::uint64_t log_interval = 256U;
        const auto emit_log = occurrence == 1U || occurrence % log_interval == 0U;
        const auto sampled_logs = 1U + (occurrence - 1U) / log_interval;
        const auto suppressed = occurrence - sampled_logs;
        span.attribute("rpc.http.diagnostic.category", category);
        span.attribute("rpc.http.diagnostic.category_occurrence_count", static_cast<std::int64_t>(occurrence));
        span.attribute("rpc.http.diagnostic.log_suppressed_count", static_cast<std::int64_t>(suppressed));
        span.attribute("rpc.http.diagnostic.log_sampled", emit_log);
        return HttpDiagnosticSnapshot{occurrence, suppressed, emit_log};
    }

    /// Emits a sampled HTTP warning with category counts and only the byte metadata known at ingress.
    /// @param message Fixed diagnostic text that contains no request payload or credential.
    /// @param category Stable code-owned category associated with the rejected request.
    /// @param snapshot Cumulative category count and sampling decision from the request span.
    /// @param status HTTP status code that will be returned when known.
    /// @param body_bytes Actual body bytes read or declared length when the typed parser exposes it.
    void log_http_diagnostic(std::string_view message, std::string_view category,
                             const HttpDiagnosticSnapshot& snapshot, int status,
                             std::optional<std::size_t> body_bytes = std::nullopt) const {
        if (!snapshot.emit_log)
            return;
        std::vector<telemetry::Field> fields{
            telemetry::Field{"rpc.http.diagnostic.category", std::string{category}},
            telemetry::Field{"rpc.http.diagnostic.category_occurrence_count",
                             static_cast<std::int64_t>(snapshot.occurrence_count)},
            telemetry::Field{"rpc.http.diagnostic.log_suppressed_count",
                             static_cast<std::int64_t>(snapshot.suppressed_log_count)},
            telemetry::Field{"http.response.status_code", static_cast<std::int64_t>(status)}};
        if (body_bytes)
            fields.emplace_back("http.request.body_bytes_known", static_cast<std::int64_t>(*body_bytes));
        telemetry::log(telemetry::Severity::warning, "rpc.http", message, fields);
    }

    /// Maps diagnostic spellings to fixed counters so untrusted input cannot grow metric or memory cardinality.
    /// @param category Stable code-owned category from the HTTP ingress vocabulary.
    /// @return Index into the listener's fixed diagnostic counter array.
    [[nodiscard]] static std::size_t http_diagnostic_bucket(std::string_view category) noexcept {
        constexpr std::array categories{"route_not_found",          "authentication_failed", "invalid_json",
                                        "headers_too_large",         "invalid_request_line",  "malformed_header",
                                        "duplicate_header",          "unsupported_transfer_encoding",
                                        "invalid_content_length",    "body_too_large",        "incomplete_headers",
                                        "body_truncated",            "invalid_http_request",  "rpc_dispatch_failure",
                                        "response_write",            "unknown"};
        for (std::size_t index = 0U; index < categories.size(); ++index) {
            if (category == categories[index])
                return index;
        }
        return categories.size() - 1U;
    }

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

    /// Accepts requests into a fixed-size worker set until shutdown begins.
    void serve() noexcept {
        struct Worker final {
            std::thread thread;
            std::shared_ptr<std::atomic_bool> complete;
        };
        constexpr std::size_t maximum_workers = 8U;
        std::vector<Worker> workers;
        workers.reserve(maximum_workers);
        while (!stopping_.load(std::memory_order_acquire)) {
            std::erase_if(workers, [](Worker& worker) {
                if (!worker.complete->load(std::memory_order_acquire))
                    return false;
                if (worker.thread.joinable())
                    worker.thread.join();
                return true;
            });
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
                                   std::array{telemetry::Field{"rpc.socket.error", static_cast<std::int64_t>(error)},
                                              telemetry::Field{"recode.rpc.socket.error_name",
                                                               std::string{socket_error_name(error)}}});
                break;
            }
            const auto client = ::accept(listener_, nullptr, nullptr);
            if (client == invalid_socket) {
                if (stopping_.load(std::memory_order_acquire))
                    break;
                telemetry::log(
                    telemetry::Severity::warning, "rpc.http", "HTTP client could not be accepted",
                    std::array{telemetry::Field{"rpc.socket.error", static_cast<std::int64_t>(socket_error())},
                               telemetry::Field{"recode.rpc.socket.error_name",
                                                std::string{socket_error_name(socket_error())}}});
                continue;
            }
            if (workers.size() >= maximum_workers) {
                try {
                    write_response(client, 503, "Service Unavailable",
                                   R"({"error":"The HTTP request limit has been reached"})");
                } catch (...) {
                }
                close_socket(client);
                continue;
            }
            auto complete = std::make_shared<std::atomic_bool>(false);
            try {
                workers.push_back(Worker{std::thread([this, client, complete] {
                    serve_client(client);
                    close_socket(client);
                    complete->store(true, std::memory_order_release);
                }), complete});
            } catch (...) {
                close_socket(client);
                telemetry::log(telemetry::Severity::error, "rpc.http", "HTTP request worker could not be started",
                               std::array{telemetry::Field{"recode.result", std::string{"worker_start_failed"}}});
            }
        }
        for (auto& worker : workers) {
            if (worker.thread.joinable())
                worker.thread.join();
        }
    }

    /// Validates one HTTP client, authenticates RPC access, and dispatches the JSON-RPC body.
    /// @param client RPC client connection that receives the response or notification.
    void serve_client(NativeSocket client) noexcept {
        const auto operation_id = telemetry::make_operation_id();
        telemetry::Span span{"rpc.http.request", operation_id, telemetry::SpanKind::server, "rpc.http"};
        std::string_view stage{"request_read"};
        std::size_t request_body_bytes{};
        int response_status{};
        const auto send_response = [&](int status, std::string_view reason, std::string_view body,
                                       std::string_view content_type, std::string_view outcome) {
            // Response writes are a separate boundary because a valid handler result can still fail at the socket.
            stage = "response_write";
            response_status = status;
            span.attribute("http.response.status_code", static_cast<std::int64_t>(status));
            span.attribute("http.response.body_bytes", static_cast<std::int64_t>(body.size()));
            try {
                write_response(client, status, reason, body, content_type);
            } catch (const std::exception& error) {
                span.attribute("rpc.http.failure_stage", "response_write");
                span.exception("std.exception", error.what());
                telemetry::log(telemetry::Severity::error, "rpc.http", "HTTP response could not be delivered",
                               std::array{telemetry::Field{"rpc.http.failure_stage", std::string{"response_write"}},
                                          telemetry::Field{"http.response.status_code",
                                                           static_cast<std::int64_t>(status)}});
                throw;
            } catch (...) {
                span.attribute("rpc.http.failure_stage", "response_write");
                span.exception("unknown", "HTTP response write threw a non-standard exception");
                telemetry::log(telemetry::Severity::error, "rpc.http", "HTTP response could not be delivered",
                               std::array{telemetry::Field{"rpc.http.failure_stage", std::string{"response_write"}},
                                          telemetry::Field{"http.response.status_code",
                                                           static_cast<std::int64_t>(status)}});
                throw;
            }
            span.result(outcome);
        };
        try {
            const auto request = read_request(client);
            request_body_bytes = request.body.size();
            const auto method_category = request.method == "GET" || request.method == "POST" ? request.method : "other";
            const auto route_category = request.method == "GET" && request.target == "/health" ? "health"
                                      : request.method == "POST" && request.target == "/rpc" ? "rpc"
                                                                                             : "other";
            span.attribute("http.request.method", method_category);
            span.attribute("http.route", route_category);
            span.attribute("http.request.body_bytes", static_cast<std::int64_t>(request_body_bytes));
            if (request.method == "GET" && request.target == "/health") {
                stage = "health_response";
                send_response(200, "OK",
                              object({{"status", "ready"}, {"instanceId", instance_id_}, {"worktree", worktree_}})
                                  .stringify(),
                              "application/json; charset=utf-8", "health_response");
                return;
            }
            if (request.method != "POST" || request.target != "/rpc") {
                span.attribute("rpc.http.rejection_category", "route_not_found");
                const auto diagnostic = record_http_diagnostic(span, "route_not_found");
                log_http_diagnostic("HTTP route was rejected", "route_not_found", diagnostic, 404);
                send_response(404, "Not Found", R"({"error":"Use POST /rpc or GET /health"})",
                              "application/json; charset=utf-8", "route_not_found");
                return;
            }
            stage = "authentication";
            const auto authorization = request.headers.find("authorization");
            const auto supplied =
                authorization == request.headers.end() ? std::string_view{} : std::string_view{authorization->second};
            const auto expected = "Bearer " + auth_token_;
            if (!http::Authentication::token_matches(supplied, expected)) {
                span.attribute("rpc.http.rejection_category", "authentication_failed");
                const auto diagnostic = record_http_diagnostic(span, "authentication_failed");
                log_http_diagnostic("HTTP RPC authentication was rejected", "authentication_failed", diagnostic,
                                    401);
                send_response(401, "Unauthorized", R"({"error":"Valid bearer authorization is required"})",
                              "application/json; charset=utf-8", "authentication_failed");
                return;
            }

            JsonValue response;
            std::string_view outcome{"rpc_dispatched"};
            try {
                stage = "json_parse";
                const auto rpc_request = JsonValue::parse(request.body);
                stage = "rpc_dispatch";
                const auto rpc_response = server_.process(rpc_request, "http");
                if (!rpc_response) {
                    send_response(204, "No Content", {}, "application/json; charset=utf-8", "notification_dispatched");
                    return;
                }
                response = *rpc_response;
            } catch (const std::exception& error) {
                if (stage != "json_parse")
                    throw;
                span.attribute("rpc.http.failure_stage", "json_parse");
                span.attribute("rpc.http.rejection_category", "invalid_json");
                span.attribute("http.request.body_bytes", static_cast<std::int64_t>(request_body_bytes));
                const auto diagnostic = record_http_diagnostic(span, "invalid_json");
                log_http_diagnostic("HTTP RPC body contained invalid JSON", "invalid_json", diagnostic, 400,
                                    request_body_bytes);
                outcome = "invalid_json";
                response = object({{"jsonrpc", "2.0"},
                                   {"id", nullptr},
                                   {"error", object({{"code", std::int64_t{-32700}}, {"message", error.what()}})}});
            }
            stage = "response_write";
            send_response(200, "OK", response.stringify(), "application/json; charset=utf-8", outcome);
        } catch (const HttpRequestReadError& error) {
            constexpr int bad_request_status = 400;
            span.attribute("rpc.http.failure_stage", "http_framing");
            span.attribute("rpc.http.failure_category", error.category());
            if (const auto known_body_bytes = error.known_body_bytes())
                span.attribute("http.request.body_bytes_known", static_cast<std::int64_t>(*known_body_bytes));
            const auto diagnostic = record_http_diagnostic(span, error.category());
            log_http_diagnostic("HTTP request framing or size limit was rejected", error.category(), diagnostic,
                                bad_request_status, error.known_body_bytes());
            span.fail("HTTP request framing or size limit was rejected");
            const auto failure_response =
                object({{"error", "Invalid HTTP request"}, {"detail", error.what()}}).stringify();
            try {
                send_response(bad_request_status, "Bad Request", failure_response,
                              "application/json; charset=utf-8", error.category());
            } catch (...) {
                // The typed framing failure is already recorded; contain a second failure while writing its response.
            }
        } catch (const std::exception& error) {
            span.attribute("rpc.http.failure_stage", stage);
            const auto error_category = stage == "response_write" ? std::string_view{"response_write"}
                                         : stage == "rpc_dispatch" ? std::string_view{"rpc_dispatch_failure"}
                                                                   : std::string_view{"invalid_http_request"};
            span.attribute("rpc.http.error_category", error_category);
            span.attribute("http.request.body_bytes", static_cast<std::int64_t>(request_body_bytes));
            if (stage == "response_write") {
                span.fail("HTTP response could not be delivered");
                return;
            }
            const auto diagnostic = record_http_diagnostic(span, error_category);
            log_http_diagnostic("HTTP request processing failed", error_category, diagnostic,
                                response_status == 0 ? 400 : response_status, request_body_bytes);
            span.fail("HTTP request could not be parsed or dispatched");
            const auto failure_response =
                object({{"error", "Invalid HTTP request"}, {"detail", error.what()}}).stringify();
            try {
                send_response(400, "Bad Request", failure_response, "application/json; charset=utf-8",
                              "invalid_http_request");
            } catch (...) {
                // The original request failure is already recorded; a second write failure stays contained here.
            }
        } catch (...) {
            span.attribute("rpc.http.failure_stage", stage);
            span.exception("unknown", "HTTP request processing threw a non-standard exception");
            telemetry::log(telemetry::Severity::error, "rpc.http", "HTTP request processing failed unexpectedly",
                           std::array{telemetry::Field{"rpc.http.failure_stage", std::string{stage}}});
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
    /// Synchronizes event publication with cursor-based HTTP polling.
    mutable std::mutex notification_mutex_;
    /// Releases bounded long-poll requests when a notification arrives or the server stops.
    mutable std::condition_variable notification_changed_;
    /// Retains the bounded replay window for asynchronous runtime notifications.
    std::deque<RetainedNotification> notifications_;
    /// Bytes retained across the current notification window.
    std::size_t retained_notification_bytes_{};
    /// Next monotonically increasing event sequence for this listener lifetime.
    std::uint64_t next_notification_sequence_{1U};
    /// Thread that accepts connections and serves HTTP requests.
    std::thread serving_thread_;
    /// Whether the server is stopping and rejecting new requests.
    std::atomic_bool stopping_{};
    /// Whether the server has completed startup.
    bool started_{};
    /// Whether discovery files receive restricted filesystem permissions.
    bool restrict_discovery_permissions_{};
    /// Fixed per-category occurrence totals used to rate-limit repeated HTTP rejection logs.
    std::array<std::atomic_uint64_t, 16> http_diagnostic_counts_{};
#if defined(_WIN32)
    /// Indicates that Winsock startup succeeded and socket cleanup is required.
    bool sockets_initialized_{};
#endif
};

} // namespace recode::runtime::rpc
