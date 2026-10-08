// Module purpose: This module parses bounded HTTP request heads into validated values, making framing and size checks
// testable without sockets or RPC dispatch.
export module recode.runtime.rpc.http.request_parser;

import std;

export namespace recode::runtime::rpc::http {

/// Contains the validated request line and headers needed by the socket-level body reader.
/// Header names are lower-case, values have HTTP optional whitespace removed, and the body remains unread.
struct RequestHead final {
    /// HTTP or RPC method name selected for dispatch.
    std::string method;
    /// Target address or value affected by this operation.
    std::string target;
    /// Normalized HTTP header names and their values.
    std::unordered_map<std::string, std::string> headers;
    /// Number of bytes in the HTTP request body.
    std::size_t content_length{};
};

/// Classifies a rejected request head without requiring callers to inspect human-readable error text.
enum class RequestParseFailure : std::uint8_t {
    /// The encoded header block exceeded its configured byte limit.
    header_too_large,
    /// The request line did not match the supported HTTP/1.x shape.
    invalid_request_line,
    /// A header line omitted its name/value separator.
    malformed_header,
    /// The request repeated a header whose value must be unique.
    duplicate_header,
    /// The request used transfer framing that this server does not support.
    unsupported_transfer_encoding,
    /// The Content-Length field was absent, malformed, or not numeric.
    invalid_content_length,
    /// The declared JSON-RPC body exceeded its configured byte limit.
    body_too_large,
};

/// Carries a stable framing category and known body size alongside a client-safe parser message.
class RequestParseError final : public std::runtime_error {
public:
    /// Creates a typed parse failure for one rejected HTTP request head.
    /// @param failure Bounded reason code describing the framing or limit rejection.
    /// @param message Human-readable parse detail returned to the caller.
    /// @param known_body_bytes Declared Content-Length when parsing reached that field, otherwise zero.
    RequestParseError(RequestParseFailure failure, std::string message, std::size_t known_body_bytes = 0U)
        : std::runtime_error(std::move(message)), failure_(failure), known_body_bytes_(known_body_bytes) {}

    /// Returns the stable failure category used in telemetry.
    [[nodiscard]] RequestParseFailure failure() const noexcept {
        return failure_;
    }

    /// Returns the declared body size when it was available before rejection.
    [[nodiscard]] std::size_t known_body_bytes() const noexcept {
        return known_body_bytes_;
    }

    /// Returns a bounded readable category without parsing the exception message.
    [[nodiscard]] std::string_view category_name() const noexcept {
        switch (failure_) {
            case RequestParseFailure::header_too_large:
                return "headers_too_large";
            case RequestParseFailure::invalid_request_line:
                return "invalid_request_line";
            case RequestParseFailure::malformed_header:
                return "malformed_header";
            case RequestParseFailure::duplicate_header:
                return "duplicate_header";
            case RequestParseFailure::unsupported_transfer_encoding:
                return "unsupported_transfer_encoding";
            case RequestParseFailure::invalid_content_length:
                return "invalid_content_length";
            case RequestParseFailure::body_too_large:
                return "body_too_large";
        }
        return "unknown";
    }

private:
    /// Typed reason retained after the parser's user-facing message is translated or sanitized.
    RequestParseFailure failure_;
    /// Declared body length available before the request was rejected.
    std::size_t known_body_bytes_{};
};

/// Parses one bounded HTTP/1.x header block without depending on sockets or mutable server state.
class RequestParser final {
public:
    /// Returns the maximum complete request-header size, including the terminating CRLF pair.
    [[nodiscard]] static constexpr std::size_t maximum_header_bytes() noexcept {
        return 8192U;
    }

    /// Returns the maximum supported body length for a single JSON-RPC request.
    [[nodiscard]] static constexpr std::size_t maximum_body_bytes() noexcept {
        return 64U * 1024U * 1024U;
    }

    /// Parses bytes preceding the `\r\n\r\n` header terminator and rejects ambiguous framing.
    /// @param header_block Header bytes without the final four-byte terminator.
    /// @return A validated request head with normalized header lookup keys.
    /// @throws std::runtime_error when the request line, headers, or content length are invalid or oversized.
    [[nodiscard]] static RequestHead parse_head(std::string_view header_block) {
        if (header_block.size() > maximum_header_bytes() - 4U)
            throw RequestParseError{RequestParseFailure::header_too_large,
                                    "HTTP request headers exceed 8192 bytes"};

        std::istringstream lines{std::string{header_block}};
        RequestHead request;
        std::string line;
        if (!std::getline(lines, line))
            throw std::runtime_error("HTTP request line is missing");
        remove_carriage_return(line);

        std::istringstream request_line{line};
        std::string http_version;
        std::string trailing;
        request_line >> request.method >> request.target >> http_version;
        if (request.method.empty() || request.target.empty() ||
            (http_version != "HTTP/1.0" && http_version != "HTTP/1.1") || (request_line >> trailing))
            throw RequestParseError{RequestParseFailure::invalid_request_line, "HTTP request line is invalid"};

        std::string content_length_text;
        while (std::getline(lines, line)) {
            remove_carriage_return(line);
            const auto separator = line.find(':');
            if (separator == std::string::npos || separator == 0U)
                throw RequestParseError{RequestParseFailure::malformed_header, "HTTP header is malformed"};

            auto name = lowercase_ascii(std::string_view{line}.substr(0U, separator));
            const auto value = trim_optional_whitespace(std::string_view{line}.substr(separator + 1U));
            const auto [iterator, inserted] = request.headers.emplace(std::move(name), std::string{value});
            if (!inserted)
                throw RequestParseError{RequestParseFailure::duplicate_header,
                                        "duplicate HTTP headers are not accepted"};
            if (iterator->first == "content-length")
                content_length_text = value;
            if (iterator->first == "transfer-encoding")
                throw RequestParseError{RequestParseFailure::unsupported_transfer_encoding,
                                        "chunked HTTP requests are not supported; send Content-Length"};
        }

        if (!content_length_text.empty()) {
            const auto [end, error] =
                std::from_chars(content_length_text.data(), content_length_text.data() + content_length_text.size(),
                                request.content_length);
            if (error != std::errc{} || end != content_length_text.data() + content_length_text.size())
                throw RequestParseError{RequestParseFailure::invalid_content_length,
                                        "HTTP Content-Length is invalid"};
        } else if (request.headers.contains("content-length")) {
            throw RequestParseError{RequestParseFailure::invalid_content_length,
                                    "HTTP Content-Length is invalid"};
        }

        if (request.content_length > maximum_body_bytes())
            throw RequestParseError{RequestParseFailure::body_too_large,
                                    "HTTP JSON-RPC body exceeds 64 MiB", request.content_length};
        return request;
    }

private:
    /// Removes the CR left by `std::getline` when parsing HTTP CRLF-delimited lines.
    /// @param line Source line or log line to process.
    static void remove_carriage_return(std::string& line) noexcept {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
    }

    /// Removes HTTP optional whitespace from both ends of one field value.
    /// @param value HTTP field value whose optional whitespace is removed.
    [[nodiscard]] static std::string_view trim_optional_whitespace(std::string_view value) noexcept {
        while (!value.empty() && (value.front() == ' ' || value.front() == '\t'))
            value.remove_prefix(1U);
        while (!value.empty() && (value.back() == ' ' || value.back() == '\t'))
            value.remove_suffix(1U);
        return value;
    }

    /// Normalizes an ASCII field name for case-insensitive HTTP header lookup.
    /// @param value HTTP field name to normalize for case-insensitive lookup.
    [[nodiscard]] static std::string lowercase_ascii(std::string_view value) {
        std::string result(value);
        std::ranges::transform(result, result.begin(),
                               [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
        return result;
    }
};

} // namespace recode::runtime::rpc::http
