// Module purpose: Compact streaming persistence for trace invocation statistics. It writes sorted rows directly to an
// output stream and parses the versioned schema incrementally without a DOM or input-sized temporary string.
export module recode.service.trace_analysis_json;

import std;
import recode.core.trace_analysis;
import recode.core.diagnostics;

export namespace recode::services::trace_analysis {

namespace core = recode::core;

namespace detail {

/// Validates a lowercase SHA-256 image identity used by compact trace-statistics documents.
/// @param value Candidate image digest.
/// @return True when `value` contains exactly 64 lowercase hexadecimal characters.
[[nodiscard]] inline bool is_image_digest(std::string_view value) noexcept {
    return value.size() == 64U && std::ranges::all_of(value, [](char character) {
               return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
           });
}

/// Checks that a sparse statistics value is safe to serialize and set-operate on.
/// @param statistics Address/count rows and their image identity.
/// @return Success for a canonical value; otherwise an invalid-argument diagnostic.
[[nodiscard]] inline core::Result<void> validate_statistics(const core::TraceInvocationStatistics& statistics) {
    if (!is_image_digest(statistics.image_sha256))
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Trace statistics require a lowercase SHA-256 image identity"));
    std::uint64_t previous_address{};
    bool has_previous = false;
    for (const auto& entry : statistics.entries) {
        if (entry.call_count == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Trace statistics cannot contain zero-count entries"));
        if (has_previous && entry.address <= previous_address)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Trace statistics addresses must be strictly increasing"));
        previous_address = entry.address;
        has_previous = true;
    }
    return {};
}

/// Writes an unsigned JSON integer without locale-dependent formatting or an intermediate string.
/// @param output Destination stream.
/// @param value Unsigned value to append as base-10 digits.
void write_unsigned(std::ostream& output, std::uint64_t value) {
    std::array<char, 20> digits{};
    const auto conversion = std::to_chars(digits.data(), digits.data() + digits.size(), value);
    if (conversion.ec != std::errc{})
        throw std::runtime_error("Could not format an unsigned trace-statistics value");
    output.write(digits.data(), conversion.ptr - digits.data());
}

/// Holds one fully parsed version 1 document without retaining its source text or an intermediate JSON tree.
struct ParsedStatisticsDocument {
    /// Identity of the binary whose addresses are stored in the rows.
    std::string image_sha256;
    /// Function-entry rows when the document contains the complete analysis shape.
    std::vector<core::TraceInvocationCount> functions;
    /// Basic-block-entry rows when the document contains the complete analysis shape.
    std::vector<core::TraceInvocationCount> blocks;
    /// Rows when the document contains one standalone generic address set.
    std::vector<core::TraceInvocationCount> generic_rows;
    /// True when the root object contains both analysis arrays rather than `r`.
    bool analysis_document{};
};

/// Reads the compact statistics JSON schema directly from a buffered stream with bounded parser state.
/// The parser understands only this versioned schema, so it rejects unsupported values while appending output rows.
class StatisticsJsonParser {
public:
    /// Binds a parser to an existing input stream without copying the complete document.
    explicit StatisticsJsonParser(std::istream& input) noexcept : input_{input} {}

    /// Parses one complete compact statistics document and rejects non-whitespace trailing bytes.
    /// @return Parsed output rows or a structured parse/I/O diagnostic.
    [[nodiscard]] core::Result<ParsedStatisticsDocument> parse() {
        skip_whitespace();
        if (!expect('{', "Trace statistics JSON must start with an object"))
            return failure();

        bool version_seen = false;
        bool image_seen = false;
        bool functions_seen = false;
        bool blocks_seen = false;
        bool generic_seen = false;
        bool first_field = true;
        while (true) {
            skip_whitespace();
            if (consume('}'))
                break;
            if (!first_field && !expect(',', "Expected a comma between trace statistics fields"))
                return failure();
            first_field = false;
            skip_whitespace();

            std::string key;
            if (!parse_string(key, "Invalid trace statistics field name"))
                return failure();
            skip_whitespace();
            if (!expect(':', "Expected a colon after a trace statistics field name"))
                return failure();
            skip_whitespace();

            if (key == "v") {
                if (version_seen)
                    return reject("Duplicate version field in trace statistics JSON");
                version_seen = true;
                std::uint64_t version{};
                if (!parse_unsigned(version, "Trace statistics version must be an unsigned integer"))
                    return failure();
                if (version != 1U)
                    return reject("Unsupported trace statistics JSON version");
            } else if (key == "i") {
                if (image_seen)
                    return reject("Duplicate image field in trace statistics JSON");
                image_seen = true;
                if (!parse_string(document_.image_sha256, "Trace image identity must be a JSON string"))
                    return failure();
                if (!is_image_digest(document_.image_sha256))
                    return reject("Trace statistics JSON has an invalid image SHA-256 identity");
            } else if (key == "f") {
                if (functions_seen || generic_seen)
                    return reject("Duplicate or incompatible statistics array field in trace statistics JSON");
                functions_seen = true;
                if (!parse_rows(document_.functions, previous_function_, has_previous_function_))
                    return failure();
            } else if (key == "b") {
                if (blocks_seen || generic_seen)
                    return reject("Duplicate or incompatible statistics array field in trace statistics JSON");
                blocks_seen = true;
                if (!parse_rows(document_.blocks, previous_block_, has_previous_block_))
                    return failure();
            } else if (key == "r") {
                if (generic_seen || functions_seen || blocks_seen)
                    return reject("Duplicate or incompatible statistics array field in trace statistics JSON");
                generic_seen = true;
                if (!parse_rows(document_.generic_rows, previous_generic_, has_previous_generic_))
                    return failure();
            } else {
                return reject("Unknown field in trace statistics JSON");
            }

            skip_whitespace();
            if (consume('}'))
                break;
            if (!at(','))
                return reject("Expected a comma or closing brace after a trace statistics field");
        }

        const bool complete_analysis = functions_seen && blocks_seen && !generic_seen;
        const bool complete_generic = generic_seen && !functions_seen && !blocks_seen;
        if (!version_seen || !image_seen || (!complete_analysis && !complete_generic))
            return reject("Trace statistics JSON must contain version, image, and either f+b or r arrays");
        document_.analysis_document = complete_analysis;

        skip_whitespace();
        if (!at_eof())
            return reject("Trace statistics JSON contains trailing content");
        if (io_error_ || input_.bad())
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Could not read trace statistics JSON"));
        return std::move(document_);
    }

private:
    using Traits = std::char_traits<char>;

    /// Fills the fixed parser buffer from the source stream when the previous chunk is exhausted.
    [[nodiscard]] bool fill_buffer() {
        if (buffer_position_ < buffer_size_)
            return true;
        if (source_eof_)
            return false;
        try {
            input_.read(buffer_.data(), static_cast<std::streamsize>(buffer_.size()));
        } catch (const std::ios_base::failure&) {
            // EOF can throw when callers enable stream exceptions; the partial read is still parseable.
        }
        buffer_size_ = static_cast<std::size_t>(input_.gcount());
        buffer_position_ = 0U;
        if (input_.bad() || (input_.fail() && !input_.eof()))
            io_error_ = true;
        source_eof_ = input_.eof();
        return buffer_size_ != 0U;
    }

    /// Returns the next byte without consuming it, reading fixed 64-KiB chunks as needed.
    [[nodiscard]] Traits::int_type peek() {
        if (!fill_buffer())
            return Traits::eof();
        return Traits::to_int_type(buffer_[buffer_position_]);
    }

    /// Consumes and returns the next byte.
    [[nodiscard]] Traits::int_type take() {
        const auto value = peek();
        if (!Traits::eq_int_type(value, Traits::eof()))
            ++buffer_position_;
        return value;
    }

    /// Checks the next byte without consuming it.
    [[nodiscard]] bool at(char expected) { return Traits::eq_int_type(peek(), Traits::to_int_type(expected)); }

    /// Consumes one expected punctuation byte.
    [[nodiscard]] bool consume(char expected) {
        if (!at(expected))
            return false;
        static_cast<void>(take());
        return true;
    }

    /// Skips the four JSON whitespace bytes.
    void skip_whitespace() {
        while (true) {
            const auto value = peek();
            if (Traits::eq_int_type(value, Traits::to_int_type(' ')) ||
                Traits::eq_int_type(value, Traits::to_int_type('\t')) ||
                Traits::eq_int_type(value, Traits::to_int_type('\r')) ||
                Traits::eq_int_type(value, Traits::to_int_type('\n')))
                static_cast<void>(take());
            else
                return;
        }
    }

    /// Reports whether the source is exhausted.
    [[nodiscard]] bool at_eof() { return Traits::eq_int_type(peek(), Traits::eof()); }

    /// Returns a parse diagnostic for a schema or lexical error.
    [[nodiscard]] core::Result<ParsedStatisticsDocument> reject(std::string message) {
        return std::unexpected(core::Error::make(core::DiagnosticCode::parse_failure, std::move(message)));
    }

    /// Requires one punctuation token, retaining a contextual parse error otherwise.
    [[nodiscard]] bool expect(char expected, std::string_view message) {
        if (consume(expected))
            return true;
        error_ = message;
        return false;
    }

    /// Returns the currently accumulated lexical error.
    [[nodiscard]] core::Result<ParsedStatisticsDocument> failure() {
        if (io_error_ || input_.bad())
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Could not read trace statistics JSON"));
        return reject(error_.empty() ? "Malformed trace statistics JSON" : std::move(error_));
    }

    /// Parses a bounded JSON string and decodes the ASCII escapes used by schema keys and image digests.
    [[nodiscard]] bool parse_string(std::string& output, std::string_view message) {
        if (!consume('"')) {
            error_ = message;
            return false;
        }
        output.clear();
        while (true) {
            const auto raw = take();
            if (Traits::eq_int_type(raw, Traits::eof())) {
                error_ = "Unterminated string in trace statistics JSON";
                return false;
            }
            const auto character = Traits::to_char_type(raw);
            if (character == '"')
                return true;
            if (static_cast<unsigned char>(character) < 0x20U) {
                error_ = "Unescaped control byte in trace statistics JSON string";
                return false;
            }
            char decoded = character;
            if (character == '\\') {
                const auto escape_raw = take();
                if (Traits::eq_int_type(escape_raw, Traits::eof())) {
                    error_ = "Incomplete string escape in trace statistics JSON";
                    return false;
                }
                switch (Traits::to_char_type(escape_raw)) {
                    case '"': decoded = '"'; break;
                    case '\\': decoded = '\\'; break;
                    case '/': decoded = '/'; break;
                    case 'b': decoded = '\b'; break;
                    case 'f': decoded = '\f'; break;
                    case 'n': decoded = '\n'; break;
                    case 'r': decoded = '\r'; break;
                    case 't': decoded = '\t'; break;
                    case 'u': {
                        std::uint32_t code_point{};
                        for (unsigned index = 0U; index < 4U; ++index) {
                            const auto hex_raw = take();
                            if (Traits::eq_int_type(hex_raw, Traits::eof())) {
                                error_ = "Incomplete Unicode escape in trace statistics JSON";
                                return false;
                            }
                            const auto hex = Traits::to_char_type(hex_raw);
                            const auto value = hex >= '0' && hex <= '9' ? static_cast<std::uint32_t>(hex - '0')
                                              : hex >= 'a' && hex <= 'f' ? static_cast<std::uint32_t>(hex - 'a' + 10)
                                              : hex >= 'A' && hex <= 'F' ? static_cast<std::uint32_t>(hex - 'A' + 10)
                                                                         : 16U;
                            if (value >= 16U) {
                                error_ = "Invalid Unicode escape in trace statistics JSON";
                                return false;
                            }
                            code_point = (code_point << 4U) | value;
                        }
                        if (code_point > 0x7fU) {
                            error_ = "Non-ASCII text is not supported in trace statistics JSON strings";
                            return false;
                        }
                        decoded = static_cast<char>(code_point);
                        break;
                    }
                    default:
                        error_ = "Invalid string escape in trace statistics JSON";
                        return false;
                }
            }
            if (output.size() == 64U) {
                error_ = "Trace statistics JSON strings exceed the schema limit";
                return false;
            }
            output.push_back(decoded);
        }
    }

    /// Parses one nonnegative base-10 JSON integer with leading-zero and uint64 overflow checks.
    [[nodiscard]] bool parse_unsigned(std::uint64_t& output, std::string_view message) {
        if (at('-') || at('+') || at_eof() || peek() < Traits::to_int_type('0') || peek() > Traits::to_int_type('9')) {
            error_ = message;
            return false;
        }
        output = 0U;
        if (Traits::to_char_type(peek()) == '0') {
            static_cast<void>(take());
            if (!at(',') && !at(']') && !at('}') && !at(' ') && !at('\t') && !at('\r') && !at('\n')) {
                error_ = "JSON integers must not contain leading zeros, fractions, or exponents";
                return false;
            }
            return true;
        }
        while (!at_eof()) {
            const auto value = peek();
            if (value < Traits::to_int_type('0') || value > Traits::to_int_type('9'))
                break;
            const auto digit = static_cast<std::uint64_t>(Traits::to_char_type(value) - '0');
            if (output > (std::numeric_limits<std::uint64_t>::max() - digit) / 10U) {
                error_ = "Trace statistics JSON integer exceeds uint64 capacity";
                return false;
            }
            output = output * 10U + digit;
            static_cast<void>(take());
        }
        return true;
    }

    /// Parses sorted positive-count `[address,count]` rows directly into one output vector.
    [[nodiscard]] bool parse_rows(std::vector<core::TraceInvocationCount>& entries, std::uint64_t& previous_address,
                                  bool& has_previous) {
        if (!consume('[')) {
            error_ = "Trace statistics arrays must contain address/count rows";
            return false;
        }
        skip_whitespace();
        if (consume(']'))
            return true;
        while (true) {
            if (!consume('[')) {
                error_ = "Each trace statistics row must be a two-integer array";
                return false;
            }
            skip_whitespace();
            std::uint64_t address{};
            if (!parse_unsigned(address, "Trace statistics addresses must be unsigned integers"))
                return false;
            skip_whitespace();
            if (!consume(',')) {
                error_ = "Each trace statistics row must contain exactly two integers";
                return false;
            }
            skip_whitespace();
            std::uint64_t count{};
            if (!parse_unsigned(count, "Trace statistics counts must be unsigned integers"))
                return false;
            skip_whitespace();
            if (!consume(']')) {
                error_ = "Each trace statistics row must contain exactly two integers";
                return false;
            }
            if (count == 0U) {
                error_ = "Trace statistics rows must have a positive count";
                return false;
            }
            if (has_previous && address <= previous_address) {
                error_ = "Trace statistics rows must be strictly address-ordered and unique";
                return false;
            }
            entries.push_back(core::TraceInvocationCount{address, count});
            previous_address = address;
            has_previous = true;

            skip_whitespace();
            if (consume(']'))
                return true;
            if (!consume(',')) {
                error_ = "Expected a comma or closing bracket after a trace statistics row";
                return false;
            }
            skip_whitespace();
        }
    }

    std::istream& input_;
    std::array<char, 64U * 1024U> buffer_{};
    std::size_t buffer_position_{};
    std::size_t buffer_size_{};
    bool source_eof_{};
    bool io_error_{};
    ParsedStatisticsDocument document_;
    std::uint64_t previous_function_{};
    std::uint64_t previous_block_{};
    std::uint64_t previous_generic_{};
    bool has_previous_function_{};
    bool has_previous_block_{};
    bool has_previous_generic_{};
    std::string error_;
};

} // namespace detail

/// Writes the compact version 1 JSON document directly to an output stream.
/// @param output Destination stream, commonly an `std::ofstream`.
/// @param statistics Canonical function and basic-block statistics for one image.
/// @return Success when all bytes were written, otherwise an invalid-data or I/O diagnostic.
[[nodiscard]] inline core::Result<void>
write_statistics(std::ostream& output, const core::TraceAnalysisStatistics& statistics) {
    if (statistics.functions.image_sha256 != statistics.basic_blocks.image_sha256)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                 "Function and basic-block statistics must identify the same image"));
    if (auto valid = detail::validate_statistics(statistics.functions); !valid)
        return valid;
    if (auto valid = detail::validate_statistics(statistics.basic_blocks); !valid)
        return valid;

    try {
        output << "{\"v\":1,\"i\":\"" << statistics.functions.image_sha256 << "\",\"f\":[";
        const auto write_rows = [&](const auto& entries) {
            bool first = true;
            for (const auto& entry : entries) {
                if (!first)
                    output.put(',');
                first = false;
                output.put('[');
                detail::write_unsigned(output, entry.address);
                output.put(',');
                detail::write_unsigned(output, entry.call_count);
                output.put(']');
            }
        };
        write_rows(statistics.functions.entries);
        output << "],\"b\":[";
        write_rows(statistics.basic_blocks.entries);
        output << "]}";
        if (!output)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Could not write trace statistics JSON"));
    } catch (const std::exception& exception) {
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Could not write trace statistics JSON: " +
                                                     std::string(exception.what())));
    }
    return {};
}

/// Parses the compact version 1 JSON document from an input stream without building a DOM.
/// @param input Source stream, commonly an `std::ifstream`.
/// @return Validated, sorted statistics or a parse diagnostic.
[[nodiscard]] inline core::Result<core::TraceAnalysisStatistics> read_statistics(std::istream& input) {
    detail::StatisticsJsonParser parser{input};
    auto parsed = parser.parse();
    if (!parsed)
        return std::unexpected(parsed.error());
    if (!parsed->analysis_document)
        return std::unexpected(core::Error::make(core::DiagnosticCode::parse_failure,
                                                 "Expected complete function and basic-block statistics arrays"));
    core::TraceInvocationStatistics functions{parsed->image_sha256, std::move(parsed->functions)};
    core::TraceInvocationStatistics blocks{std::move(parsed->image_sha256), std::move(parsed->blocks)};
    return core::TraceAnalysisStatistics{std::move(functions), std::move(blocks)};
}

/// Writes one generic address/count set, including sets produced by cross-granularity Boolean operations.
/// @param output Destination stream.
/// @param statistics Canonical address/count rows and their image identity.
/// @return Success when all bytes were written, otherwise an invalid-data or I/O diagnostic.
[[nodiscard]] inline core::Result<void>
write_invocation_statistics(std::ostream& output, const core::TraceInvocationStatistics& statistics) {
    if (auto valid = detail::validate_statistics(statistics); !valid)
        return valid;
    try {
        output << "{\"v\":1,\"i\":\"" << statistics.image_sha256 << "\",\"r\":[";
        bool first = true;
        for (const auto& entry : statistics.entries) {
            if (!first)
                output.put(',');
            first = false;
            output.put('[');
            detail::write_unsigned(output, entry.address);
            output.put(',');
            detail::write_unsigned(output, entry.call_count);
            output.put(']');
        }
        output << "]}";
        if (!output)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Could not write trace invocation JSON"));
    } catch (const std::exception& exception) {
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Could not write trace invocation JSON: " +
                                                     std::string(exception.what())));
    }
    return {};
}

/// Reads one generic address/count set from a stream without constructing a JSON DOM.
/// @param input Source stream.
/// @return Validated rows or a parse diagnostic.
[[nodiscard]] inline core::Result<core::TraceInvocationStatistics>
read_invocation_statistics(std::istream& input) {
    detail::StatisticsJsonParser parser{input};
    auto parsed = parser.parse();
    if (!parsed)
        return std::unexpected(parsed.error());
    if (parsed->analysis_document)
        return std::unexpected(core::Error::make(core::DiagnosticCode::parse_failure,
                                                 "Expected a standalone trace invocation row array"));
    return core::TraceInvocationStatistics{std::move(parsed->image_sha256), std::move(parsed->generic_rows)};
}

/// Encodes statistics into one compact JSON string for callers that need an owned text value.
/// @param statistics Canonical function and basic-block statistics.
/// @return Compact JSON text or a validation/write error.
[[nodiscard]] inline core::Result<std::string> serialize_statistics(const core::TraceAnalysisStatistics& statistics) {
    std::ostringstream output;
    if (auto written = write_statistics(output, statistics); !written)
        return std::unexpected(written.error());
    return std::move(output).str();
}

/// Encodes one generic address/count set as compact JSON.
/// @param statistics Canonical address/count rows.
/// @return Compact JSON text or a validation/write error.
[[nodiscard]] inline core::Result<std::string>
serialize_invocation_statistics(const core::TraceInvocationStatistics& statistics) {
    std::ostringstream output;
    if (auto written = write_invocation_statistics(output, statistics); !written)
        return std::unexpected(written.error());
    return std::move(output).str();
}

/// Parses a compact JSON string using the streaming reader.
/// @param document Complete JSON document to validate.
/// @return Validated statistics or a parse diagnostic.
[[nodiscard]] inline core::Result<core::TraceAnalysisStatistics> deserialize_statistics(std::string_view document) {
    std::istringstream input{std::string(document)};
    return read_statistics(input);
}

/// Parses one generic set from a compact JSON string.
/// @param document Complete standalone statistics document.
/// @return Validated rows or a parse diagnostic.
[[nodiscard]] inline core::Result<core::TraceInvocationStatistics>
deserialize_invocation_statistics(std::string_view document) {
    std::istringstream input{std::string(document)};
    return read_invocation_statistics(input);
}

} // namespace recode::services::trace_analysis
