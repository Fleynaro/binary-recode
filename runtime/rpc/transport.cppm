// Module purpose: This module implements binary stdin/stdout framing and protocol-safe diagnostics, keeping RPC
// payloads on stdout and operational logs on stderr.
module;

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#endif

export module recode.runtime.rpc.transport;

import recode.runtime.rpc.json;
import recode.observability.telemetry;
import std;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;


export namespace recode::runtime::rpc {

/// Classifies a failure that prevents the transport from yielding one complete JSON-RPC body.
enum class TransportReadFailure : std::uint8_t {
    /// The Content-Length header block exceeded the transport limit.
    headers_too_large,
    /// No Content-Length header was available to frame the body.
    missing_content_length,
    /// Content-Length was present but was empty or malformed.
    invalid_content_length,
    /// The declared JSON-RPC body exceeded the transport limit.
    body_too_large,
    /// The input ended before the declared body length arrived.
    truncated_body,
};

/// Carries a stable transport framing category and any declared body size known at failure time.
class TransportReadError final : public std::runtime_error {
public:
    /// Creates a typed framing failure with optional declared body length.
    /// @param failure Bounded transport failure category.
    /// @param message Human-readable transport detail.
    /// @param known_body_bytes Declared body length when parsing reached a valid Content-Length value.
    TransportReadError(TransportReadFailure failure, std::string message,
                       std::optional<std::size_t> known_body_bytes = std::nullopt)
        : std::runtime_error(std::move(message)), failure_(failure), known_body_bytes_(known_body_bytes) {}

    /// Returns the typed framing failure category.
    [[nodiscard]] TransportReadFailure failure() const noexcept {
        return failure_;
    }

    /// Returns a stable readable category for logs and span attributes.
    [[nodiscard]] std::string_view category_name() const noexcept {
        switch (failure_) {
            case TransportReadFailure::headers_too_large:
                return "headers_too_large";
            case TransportReadFailure::missing_content_length:
                return "missing_content_length";
            case TransportReadFailure::invalid_content_length:
                return "invalid_content_length";
            case TransportReadFailure::body_too_large:
                return "body_too_large";
            case TransportReadFailure::truncated_body:
                return "truncated_body";
        }
        return "unknown";
    }

    /// Returns the declared body length when it was available before the framing failure.
    [[nodiscard]] std::optional<std::size_t> known_body_bytes() const noexcept {
        return known_body_bytes_;
    }

private:
    /// Typed failure value retained independently of the human-readable message.
    TransportReadFailure failure_;
    /// Declared body length available at the failure boundary.
    std::optional<std::size_t> known_body_bytes_;
};

/// Owns the byte-level JSON-RPC stream contract used by the backend process.
/// Input framing is single-reader, while output framing is mutex-protected so
/// concurrent search workers cannot interleave headers or bodies.
class Transport final {
public:
    /// Binds the transport to process streams without taking ownership of them.
    /// @param input Input stream read by the transport.
    /// @param output Output stream that receives the encoded text.
    /// @param diagnostics Diagnostics to include in the result.
    Transport(std::istream& input, std::ostream& output, std::ostream& diagnostics)
        : input_(input), output_(output), diagnostics_(diagnostics) {}

    /// Configures Windows streams for byte-accurate Content-Length framing.
    static void configure_binary_stdio() noexcept {
#if defined(_WIN32)
        static_cast<void>(_setmode(_fileno(stdin), _O_BINARY));
        static_cast<void>(_setmode(_fileno(stdout), _O_BINARY));
#endif
    }

    /// Reads one framed UTF-8 JSON body, returning false only on clean EOF.
    [[nodiscard]] std::optional<std::string> read_body() {
        std::string headers;
        char character{};
        while (input_.get(character)) {
            headers.push_back(character);
            if (headers.size() >= 4U && headers.ends_with("\r\n\r\n"))
                break;
            if (headers.size() >= 2U && headers.ends_with("\n\n"))
                break;
            if (headers.size() > 8192U)
                throw TransportReadError{TransportReadFailure::headers_too_large,
                                         "JSON-RPC headers are too large"};
        }
        if (headers.empty() && input_.eof())
            return std::nullopt;
        const auto length = content_length(headers);
        if (*length > 64U * 1024U * 1024U)
            throw TransportReadError{TransportReadFailure::body_too_large, "JSON-RPC body is too large", *length};
        std::string body(*length, '\0');
        input_.read(body.data(), static_cast<std::streamsize>(*length));
        if (input_.gcount() != static_cast<std::streamsize>(*length))
            throw TransportReadError{TransportReadFailure::truncated_body, "truncated JSON-RPC body", *length};
        return body;
    }

    /// Writes one complete framed JSON value and flushes it before returning.
    /// @param value JSON value to encode, validate, or store.
    /// @remarks The span separates JSON serialization cost from downstream stdio backpressure and records only the
    /// encoded byte count and logical operation ID, never request or response contents.
    void write(const JsonValue& value) {
        const auto parent_context = telemetry::capture_context();
        auto operation_id = parent_context.operation_id();
        if (operation_id.value().empty())
            operation_id = telemetry::make_operation_id();
        if (const auto* metadata = value.find("recode"); metadata != nullptr) {
            if (const auto* id = metadata->find("operation_id"); id != nullptr && id->is_string() &&
                !id->string().empty())
                operation_id = decltype(operation_id){id->string()};
        }
        const auto* parent = parent_context.valid() ? &parent_context : nullptr;
        telemetry::Span span{"rpc.transport.write", operation_id, telemetry::SpanKind::server, "rpc", parent};
        span.attribute("rpc.transport", "stdio");
        span.attribute("rpc.message.kind", value.find("id") != nullptr ? "response" : "notification");

        const auto serialization_started = std::chrono::steady_clock::now();
        const auto body = value.stringify();
        const auto serialization_elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
                                              std::chrono::steady_clock::now() - serialization_started)
                                              .count();
        span.attribute("rpc.transport.serialization_us", static_cast<std::int64_t>(serialization_elapsed));
        span.attribute("rpc.message.body_bytes", static_cast<std::int64_t>(body.size()));

        const auto output_started = std::chrono::steady_clock::now();
        {
            // A single frame must reach the stream atomically even when background notifications share stdout.
            const std::scoped_lock lock(output_mutex_);
            output_ << "Content-Length: " << body.size() << "\r\n\r\n" << body << std::flush;
        }
        const auto output_elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
                                        std::chrono::steady_clock::now() - output_started)
                                        .count();
        span.attribute("rpc.transport.output_us", static_cast<std::int64_t>(output_elapsed));
        span.result("written");
    }

    /// Writes a human-readable diagnostic without contaminating stdout.
    /// @param message Message text to include in the diagnostic or log record.
    void log(std::string_view message) {
        const std::scoped_lock lock(diagnostic_mutex_);
        const auto occurrence = ++diagnostic_count_;
        constexpr std::uint64_t log_interval = 256U;
        const auto emit_diagnostic = occurrence == 1U || occurrence % log_interval == 0U;
        if (emit_diagnostic) {
            const auto logged_count = 1U + (occurrence - 1U) / log_interval;
            telemetry::log(telemetry::Severity::warning, "rpc.transport", "JSON-RPC transport diagnostic",
                           std::array{telemetry::Field{"rpc.transport.diagnostic_occurrence_count",
                                                       static_cast<std::int64_t>(occurrence)},
                                      telemetry::Field{"rpc.transport.diagnostic_log_suppressed_count",
                                                       static_cast<std::int64_t>(occurrence - logged_count)}});
            diagnostics_ << "[backend] " << message << " (occurrence " << occurrence << ", suppressed logs "
                        << occurrence - logged_count << ")\n"
                        << std::flush;
        }
    }

private:
    /// Parses and validates the required Content-Length header.
    /// @param headers HTTP headers used to determine the request body length.
    [[nodiscard]] static std::optional<std::size_t> content_length(std::string_view headers) {
        std::size_t line_start = 0;
        while (line_start < headers.size()) {
            const auto line_end = headers.find_first_of("\r\n", line_start);
            const auto line = headers.substr(line_start, line_end == std::string_view::npos ? std::string_view::npos
                                                                                            : line_end - line_start);
            constexpr std::string_view prefix = "Content-Length:";
            if (line.size() >= prefix.size() && line.substr(0, prefix.size()) == prefix) {
                const auto number = line.substr(prefix.size());
                std::size_t index = 0;
                while (index < number.size() && std::isspace(static_cast<unsigned char>(number[index])))
                    ++index;
                if (index == number.size())
                    throw TransportReadError{TransportReadFailure::invalid_content_length,
                                             "Content-Length is empty"};
                std::size_t result{};
                const auto [end, error] = std::from_chars(number.data() + index, number.data() + number.size(), result);
                if (error != std::errc{} || end != number.data() + number.size())
                    throw TransportReadError{TransportReadFailure::invalid_content_length,
                                             "Content-Length is invalid"};
                return result;
            }
            if (line_end == std::string_view::npos)
                break;
            line_start = line_end + 1U;
            if (line_start < headers.size() && headers[line_start] == '\n' && headers[line_end] == '\r')
                ++line_start;
        }
        throw TransportReadError{TransportReadFailure::missing_content_length,
                                 "missing Content-Length header"};
    }

    /// Input stream from which framed JSON-RPC requests are read.
    std::istream& input_;
    /// Output stream that receives framed JSON-RPC responses and notifications.
    std::ostream& output_;
    /// Diagnostic stream for transport-level protocol and I/O failures.
    std::ostream& diagnostics_;
    /// Serializes writes so concurrent responses and notifications remain framed.
    std::mutex output_mutex_;
    /// Serializes diagnostic writes from concurrent transport operations.
    std::mutex diagnostic_mutex_;
    /// Counts all transport diagnostics while bounding structured warning output.
    std::uint64_t diagnostic_count_{};
};

} // namespace recode::runtime::rpc
