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
import recode.runtime.telemetry;
import std;

export namespace recode::runtime::rpc {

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
                throw std::runtime_error("JSON-RPC headers are too large");
        }
        if (headers.empty() && input_.eof())
            return std::nullopt;
        const auto length = content_length(headers);
        if (*length > 64U * 1024U * 1024U)
            throw std::runtime_error("JSON-RPC body is too large");
        std::string body(*length, '\0');
        input_.read(body.data(), static_cast<std::streamsize>(*length));
        if (input_.gcount() != static_cast<std::streamsize>(*length))
            throw std::runtime_error("truncated JSON-RPC body");
        return body;
    }

    /// Writes one complete framed JSON value and flushes it before returning.
    /// @param value JSON value to encode, validate, or store.
    void write(const JsonValue& value) {
        const auto body = value.stringify();
        const std::scoped_lock lock(output_mutex_);
        output_ << "Content-Length: " << body.size() << "\r\n\r\n" << body << std::flush;
    }

    /// Writes a human-readable diagnostic without contaminating stdout.
    /// @param message Message text to include in the diagnostic or log record.
    void log(std::string_view message) {
        const std::scoped_lock lock(diagnostic_mutex_);
        telemetry::log(telemetry::Severity::warning, "rpc.transport", "JSON-RPC transport diagnostic");
        diagnostics_ << "[backend] " << message << '\n' << std::flush;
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
                    throw std::runtime_error("Content-Length is empty");
                std::size_t result{};
                const auto [end, error] = std::from_chars(number.data() + index, number.data() + number.size(), result);
                if (error != std::errc{} || end != number.data() + number.size())
                    throw std::runtime_error("Content-Length is invalid");
                return result;
            }
            if (line_end == std::string_view::npos)
                break;
            line_start = line_end + 1U;
            if (line_start < headers.size() && headers[line_start] == '\n' && headers[line_end] == '\r')
                ++line_start;
        }
        throw std::runtime_error("missing Content-Length header");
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
};

} // namespace recode::runtime::rpc
