// Module purpose: Collects delayed byte-pattern candidates and applies Function Start actions when their context
// constraints become true. The phase analyzers own candidate timing, while AnalysisContext owns function creation,
// instruction flow, candidate properties, and the progress stream observed by the benchmark CLI.

export module analyzer_function_start_search;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the six delayed Function Start Search phase declarations and implementations.
export namespace recode::analyzer {
class FunctionStartPreAnalyzer final : public Analyzer {
public:
    /// Returns the pre-function pattern analyzer contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Searches executable boundaries before ordinary function creation.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};

class FunctionStartAnalyzer final : public Analyzer {
public:
    /// Returns the byte-analysis pattern analyzer contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Validates candidates, disassembles non-overlapping code, and creates functions or one-byte boundaries.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};

class FunctionStartFunctionAnalyzer final : public Analyzer {
public:
    /// Returns the function-constrained pattern analyzer contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Re-evaluates retained candidates after function events.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};

class FunctionStartPostAnalyzer final : public Analyzer {
public:
    /// Returns the post-code pattern analyzer contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Rechecks unresolved candidates after code analysis.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};

class FunctionStartDataPostAnalyzer final : public Analyzer {
public:
    /// Returns the post-data pattern analyzer contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Rechecks unresolved candidates after data analysis.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Captures only aggregate listing state needed to describe Function Start phase effects.
struct FunctionStartSnapshot {
    /// Number of addresses retained for a later Function Start phase.
    std::size_t pending_candidates{};
    /// Number of addresses with candidate validity/action properties attached.
    std::size_t candidate_properties{};
    /// Number of known function bodies at snapshot time.
    std::size_t functions{};
    /// Number of decoded instructions at snapshot time.
    std::size_t instructions{};
    /// Number of reference records at snapshot time.
    std::size_t references{};
};

/// Reads aggregate state without retaining references across analyzer mutations.
/// @param context Current mutable analysis state whose candidate and listing totals are observed.
/// @return A value snapshot that can be compared after one Function Start phase.
[[nodiscard]] FunctionStartSnapshot capture_function_start_snapshot(const AnalysisContext& context) {
    return {context.potential_function_starts().size(), context.potential_function_properties().size(),
            context.functions().size(), context.instructions().size(), context.references().size()};
}

/// Records phase-level state deltas and a bounded lifecycle log for one Function Start phase.
/// @param span Active phase span that receives aggregate inputs, outputs, cancellation, and outcome.
/// @param phase Stable low-cardinality phase identifier used in the structured log.
/// @param before State snapshot captured immediately before the phase runs.
/// @param after State snapshot captured after normal completion or cooperative cancellation.
/// @param cancelled Whether the analyzer's cancellation token was set at phase exit.
void finish_function_start_phase(telemetry::Span& span, std::string_view phase,
                                 const FunctionStartSnapshot& before, const FunctionStartSnapshot& after,
                                 bool cancelled) {
    span.attribute("recode.analyzer.pending_candidates_before", static_cast<std::int64_t>(before.pending_candidates));
    span.attribute("recode.analyzer.pending_candidates_after", static_cast<std::int64_t>(after.pending_candidates));
    span.attribute("recode.analyzer.candidate_properties_before",
                   static_cast<std::int64_t>(before.candidate_properties));
    span.attribute("recode.analyzer.candidate_properties_after",
                   static_cast<std::int64_t>(after.candidate_properties));
    span.attribute("recode.analyzer.functions_before", static_cast<std::int64_t>(before.functions));
    span.attribute("recode.analyzer.functions_after", static_cast<std::int64_t>(after.functions));
    span.attribute("recode.analyzer.instructions_before", static_cast<std::int64_t>(before.instructions));
    span.attribute("recode.analyzer.instructions_after", static_cast<std::int64_t>(after.instructions));
    span.attribute("recode.analyzer.references_before", static_cast<std::int64_t>(before.references));
    span.attribute("recode.analyzer.references_after", static_cast<std::int64_t>(after.references));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled"
                                   : (before.pending_candidates != after.pending_candidates ||
                                      before.candidate_properties != after.candidate_properties ||
                                      before.functions != after.functions || before.instructions != after.instructions ||
                                      before.references != after.references)
                                         ? "state_changed"
                                         : "no_state_change";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : std::string_view{outcome} == "state_changed" ? telemetry::Severity::info
                                                                             : telemetry::Severity::debug,
                   "analyzer", "Function Start phase completed",
                   std::array{telemetry::Field{"recode.analyzer.phase", std::string{phase}},
                              telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.pending_candidates_after",
                                               static_cast<std::int64_t>(after.pending_candidates)},
                              telemetry::Field{"recode.analyzer.functions_after",
                                               static_cast<std::int64_t>(after.functions)}});
}

/// Stores one masked byte from a Ghidra pattern rule.
struct MaskedByte {
    std::uint8_t value{};
    std::uint8_t mask{};
};

/// Stores a complete marked byte pattern and its Function Start action.
struct BytePattern {
    std::vector<MaskedByte> bytes;
    std::size_t mark_offset{};
    FunctionStartProperties properties;
    /// Source XML offset used to restore file-order pattern indexes after pair expansion.
    std::size_t source_offset{};
};

/// Parses one complete hexadecimal or binary token with bit/nibble wildcards.
/// @param token Whitespace-delimited Ghidra pattern token, including `0x` for hexadecimal bytes.
/// @return Parsed bytes, or an empty vector when the token is malformed or incomplete.
[[nodiscard]] std::vector<MaskedByte> parse_pattern_token(std::string token) {
    std::vector<MaskedByte> bytes;
    if (token.starts_with("0x")) {
        token.erase(0, 2);
        if (token.empty() || token.size() % 2U != 0U || std::any_of(token.begin(), token.end(), [](char value) {
                return value != '.' && std::isxdigit(static_cast<unsigned char>(value)) == 0;
            }))
            return {};
        for (std::size_t index = 0; index < token.size(); index += 2) {
            MaskedByte byte;
            const auto nibble = [](char value) -> std::pair<std::uint8_t, std::uint8_t> {
                if (value == '.') {
                    return {0, 0};
                }
                const auto digit =
                    std::isdigit(static_cast<unsigned char>(value))
                        ? static_cast<std::uint8_t>(value - '0')
                        : static_cast<std::uint8_t>(std::tolower(static_cast<unsigned char>(value)) - 'a' + 10);
                return {digit, 0xf};
            };
            const auto high = nibble(token[index]);
            const auto low = nibble(token[index + 1]);
            byte.value = static_cast<std::uint8_t>((high.first << 4U) | low.first);
            byte.mask = static_cast<std::uint8_t>((high.second << 4U) | low.second);
            bytes.push_back(byte);
        }
        return bytes;
    }
    if (token.empty() || token.size() % 8 != 0 || std::any_of(token.begin(), token.end(), [](char value) {
            return value != '0' && value != '1' && value != '.';
        })) {
        return {};
    }
    for (std::size_t index = 0; index < token.size(); index += 8) {
        MaskedByte byte;
        for (std::size_t bit = 0; bit < 8; ++bit) {
            if (token[index + bit] != '.') {
                byte.mask |= static_cast<std::uint8_t>(1U << (7U - bit));
                if (token[index + bit] == '1') {
                    byte.value |= static_cast<std::uint8_t>(1U << (7U - bit));
                }
            }
        }
        bytes.push_back(byte);
    }
    return bytes;
}

/// Retains parsed data and distinguishes an omitted mark from a malformed byte token.
struct ParsedPatternData {
    /// Byte values and masks in source order.
    std::vector<MaskedByte> bytes;
    /// Optional byte offset set by the source data's `*` marker.
    std::optional<std::size_t> mark;
    /// False when any non-comment token violates Ghidra's complete-byte grammar.
    bool valid{true};
};

/// Parses one `<data>` body using Ghidra's byte-token, line-comment, and marker rules.
/// @param body Text content of one XML data element.
/// @return Parsed bytes, optional marker, and whether every token was complete and valid.
[[nodiscard]] ParsedPatternData parse_data_body(std::string_view body) {
    ParsedPatternData parsed_data;
    std::size_t line_start = 0U;
    while (line_start < body.size()) {
        const std::size_t line_end = body.find('\n', line_start);
        const std::size_t length = (line_end == std::string_view::npos ? body.size() : line_end) - line_start;
        std::string_view line = body.substr(line_start, length);
        if (const std::size_t comment = line.find('#'); comment != std::string_view::npos) {
            line = line.substr(0U, comment);
        }
        std::istringstream tokens{std::string{line}};
        std::string token;
        while (tokens >> token) {
            if (token == "*") {
                parsed_data.mark = parsed_data.bytes.size();
                continue;
            }
            const auto bytes = parse_pattern_token(std::move(token));
            if (bytes.empty()) {
                parsed_data.valid = false;
                parsed_data.bytes.clear();
                return parsed_data;
            }
            parsed_data.bytes.insert(parsed_data.bytes.end(), bytes.begin(), bytes.end());
        }
        if (line_end == std::string_view::npos) {
            break;
        }
        line_start = line_end + 1U;
    }
    return parsed_data;
}

/// Counts cared-about bits for Ghidra's minimum pair thresholds.
/// @param bytes Pattern bytes whose masks identify fixed bits.
/// @return Number of fixed bits represented by the sequence.
[[nodiscard]] std::uint64_t fixed_bit_count(std::span<const MaskedByte> bytes) {
    std::uint64_t count = 0U;
    for (const MaskedByte byte : bytes) {
        for (std::uint8_t mask = byte.mask; mask != 0U; mask = static_cast<std::uint8_t>(mask & (mask - 1U))) {
            ++count;
        }
    }
    return count;
}

/// Reads one XML attribute without imposing an XML-library dependency.
[[nodiscard]] std::optional<std::string> xml_attribute(std::string_view tag, std::string_view name) {
    const std::string key = std::string(name) + "=";
    const auto start = tag.find(key);
    if (start == std::string_view::npos || start + key.size() >= tag.size()) {
        return std::nullopt;
    }
    const char quote = tag[start + key.size()];
    if (quote != '\'' && quote != '"') {
        return std::nullopt;
    }
    const auto end = tag.find(quote, start + key.size() + 1);
    if (end == std::string_view::npos) {
        return std::nullopt;
    }
    return std::string(tag.substr(start + key.size() + 1, end - start - key.size() - 1));
}

/// Converts Ghidra's prefix-matched after attribute into the native action enum.
/// @param value XML value whose Java implementation is tested with `startsWith` semantics.
/// @return Native predecessor category, or `none` for an unknown attribute value.
[[nodiscard]] FunctionStartAfter parse_after(std::string_view value) {
    if (value.starts_with("func"))
        return FunctionStartAfter::function;
    if (value.starts_with("inst"))
        return FunctionStartAfter::instruction;
    if (value.starts_with("data"))
        return FunctionStartAfter::data;
    if (value.starts_with("ptr"))
        return FunctionStartAfter::pointer;
    if (value.starts_with("def"))
        return FunctionStartAfter::defined;
    return FunctionStartAfter::none;
}

/// Parses a funcstart or possiblefuncstart XML action and its constraints.
/// @param tag Complete opening action tag including attributes.
/// @param mark_offset Effective address offset relative to the matched first byte.
/// @param alignment Optional Ghidra post-rule offset and alignment-mask bit count.
/// @return Delayed action properties represented by the native candidate model.
[[nodiscard]] FunctionStartProperties parse_action(std::string_view tag, std::size_t mark_offset,
                                                   std::optional<std::pair<std::int64_t, std::uint32_t>> alignment) {
    FunctionStartProperties properties;
    properties.pattern_mark_offset = mark_offset;
    if (tag.starts_with("<possiblefuncstart")) {
        properties.possible = true;
    }
    if (const auto value = xml_attribute(tag, "after")) {
        properties.after = parse_after(*value);
    }
    if (const auto value = xml_attribute(tag, "section"))
        properties.section = *value;
    if (const auto value = xml_attribute(tag, "label"))
        properties.label = *value;
    properties.thunk = xml_attribute(tag, "thunk").has_value();
    properties.no_return = xml_attribute(tag, "noreturn").has_value();
    const auto valid_code = xml_attribute(tag, "validcode");
    // Ghidra normalizes these two textual action values without changing numeric instruction counts.
    const auto lowercase = [](std::string value) {
        std::ranges::transform(value, value.begin(), [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        });
        return value;
    };
    if (valid_code) {
        const auto normalized = lowercase(*valid_code);
        if (normalized == "function") {
            properties.valid_code.existing_function = true;
        } else if (normalized == "true" || normalized == "subroutine") {
            properties.valid_code.subroutine = true;
        } else if (normalized != "false" && normalized != "0") {
            const auto parsed = std::from_chars(valid_code->data(), valid_code->data() + valid_code->size(),
                                                properties.valid_code.minimum_instructions);
            if (parsed.ec == std::errc{} && parsed.ptr == valid_code->data() + valid_code->size()) {
                properties.valid_code.contiguous = true;
            } else {
                properties.valid_code.minimum_instructions = 0U;
            }
        }
    }
    if (const auto value = xml_attribute(tag, "validcodemax")) {
        std::uint32_t maximum = 0;
        const auto parsed = std::from_chars(value->data(), value->data() + value->size(), maximum);
        if (parsed.ec == std::errc{} && parsed.ptr == value->data() + value->size() && maximum > 0U) {
            properties.valid_code.maximum_instructions = maximum;
            if (!valid_code) {
                properties.valid_code.subroutine = true;
            }
        }
    }
    if (const auto value = xml_attribute(tag, "contiguous"))
        properties.valid_code.contiguous = lowercase(*value) != "false";
    if (alignment) {
        properties.alignment_mark = alignment->first;
        properties.alignment_bits = alignment->second;
    }
    return properties;
}

/// Parses a `<align>` post-rule attached to one standalone or paired pattern.
/// @param tag Complete opening alignment tag including its `mark` and `bits` attributes.
/// @return Alignment rule operands when both attributes are unsigned decimal integers.
[[nodiscard]] std::optional<std::pair<std::int64_t, std::uint32_t>> parse_alignment(std::string_view tag) {
    const auto mark = xml_attribute(tag, "mark");
    const auto bits = xml_attribute(tag, "bits");
    if (!mark || !bits) {
        return std::nullopt;
    }
    std::int64_t mark_value{};
    std::uint32_t bit_value{};
    const auto mark_result = std::from_chars(mark->data(), mark->data() + mark->size(), mark_value);
    const auto bit_result = std::from_chars(bits->data(), bits->data() + bits->size(), bit_value);
    if (mark_result.ec != std::errc{} || mark_result.ptr != mark->data() + mark->size() ||
        bit_result.ec != std::errc{} || bit_result.ptr != bits->data() + bits->size() || bit_value > 63U) {
        return std::nullopt;
    }
    return std::pair{mark_value, bit_value};
}

/// Parses a pattern's XML mark attribute unless its data body supplies a `*` marker.
/// @param xml Complete pattern-list source used to find the nearest enclosing pattern start.
/// @param data_begin Offset of the opening `<data>` tag.
/// @param body_mark Optional marker from the data body.
/// @return Effective matched-byte offset, defaulting to Ghidra's zero mark.
[[nodiscard]] std::size_t parse_pattern_mark(std::string_view xml, std::size_t data_begin,
                                             std::optional<std::size_t> body_mark) {
    if (body_mark) {
        return *body_mark;
    }
    const auto pattern_begin = xml.rfind("<pattern", data_begin);
    if (pattern_begin == std::string_view::npos) {
        return 0U;
    }
    const auto pattern_end = xml.find('>', pattern_begin);
    if (pattern_end == std::string_view::npos || pattern_end >= data_begin) {
        return 0U;
    }
    const auto mark = xml_attribute(xml.substr(pattern_begin, pattern_end - pattern_begin + 1U), "mark");
    if (!mark) {
        return 0U;
    }
    std::size_t value{};
    const auto result = std::from_chars(mark->data(), mark->data() + mark->size(), value);
    return result.ec == std::errc{} && result.ptr == mark->data() + mark->size() ? value : 0U;
}

/// Selects the corpus that Ghidra's PE language/compiler constraints assign to one x86 image.
/// @param filename Corpus file name from the repository-local pattern directory.
/// @param machine COFF architecture used to select the x86 or x86-64 Windows pattern family.
/// @param pre_patterns True when loading the early pre-function phase rather than ordinary function patterns.
/// @return True only for files selected by the PE loader's Windows compiler specification.
[[nodiscard]] bool matches_pe_pattern_corpus(std::string_view filename, pe::Machine machine, bool pre_patterns) {
    if (machine == pe::Machine::amd64) {
        // Ghidra's x86:LE:64:default Windows constraints have no pre-pattern file; the x64 pre-corpus is GCC-only.
        return !pre_patterns && filename == "x86-64win_patterns.xml";
    }
    if (machine == pe::Machine::i386) {
        // PE loading selects Ghidra's Windows compiler spec, which maps x86 PE images to the 32-bit Windows corpus.
        return pre_patterns ? filename == "x86win_prepatterns.xml" : filename == "x86win_patterns.xml";
    }
    return false;
}

/// Loads marked byte patterns and action attributes from the corpus selected for a Windows PE image.
/// @param root Directory containing Ghidra-compatible XML pattern files; an empty or missing directory yields none.
/// @param machine COFF architecture used to select the processor-specific pattern files.
/// @param pre_patterns True to load the pre-function corpus; false to load ordinary function-start patterns.
/// @return Parsed patterns in deterministic file and XML order, with an empty result for unsupported machines.
[[nodiscard]] std::vector<BytePattern> load_patterns(const std::filesystem::path& root, pe::Machine machine,
                                                     bool pre_patterns) {
    std::vector<BytePattern> patterns;
    if (root.empty() || !std::filesystem::is_directory(root)) {
        return patterns;
    }
    for (const auto& file : std::filesystem::recursive_directory_iterator(root)) {
        if (!file.is_regular_file() || file.path().extension() != ".xml") {
            continue;
        }
        const auto filename = file.path().filename().string();
        if (!matches_pe_pattern_corpus(filename, machine, pre_patterns)) {
            continue;
        }
        const std::size_t file_patterns_begin = patterns.size();
        std::ifstream input(file.path());
        const std::string xml{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        std::vector<std::pair<std::size_t, std::size_t>> pair_ranges;
        std::size_t pair_cursor = 0U;
        while ((pair_cursor = xml.find("<patternpairs", pair_cursor)) != std::string::npos) {
            const auto pair_open_end = xml.find('>', pair_cursor);
            const auto pair_close = xml.find("</patternpairs>", pair_cursor);
            if (pair_open_end == std::string::npos || pair_close == std::string::npos) {
                break;
            }
            const auto pair_end = pair_close + std::string_view{"</patternpairs>"}.size();
            pair_ranges.emplace_back(pair_cursor, pair_end);
            const std::string_view pair_tag{xml.data() + pair_cursor, pair_open_end - pair_cursor + 1U};
            const auto total_bits_text = xml_attribute(pair_tag, "totalbits");
            const auto post_bits_text = xml_attribute(pair_tag, "postbits");
            std::uint64_t total_bits{};
            std::uint64_t post_bits{};
            if (!total_bits_text || !post_bits_text) {
                pair_cursor = pair_end;
                continue;
            }
            const auto total_result = std::from_chars(total_bits_text->data(),
                                                      total_bits_text->data() + total_bits_text->size(), total_bits);
            const auto post_result = std::from_chars(post_bits_text->data(),
                                                     post_bits_text->data() + post_bits_text->size(), post_bits);
            // Ghidra does not admit an unqualified pair with missing or malformed strength thresholds.
            if (total_result.ec != std::errc{} ||
                total_result.ptr != total_bits_text->data() + total_bits_text->size() ||
                post_result.ec != std::errc{} || post_result.ptr != post_bits_text->data() + post_bits_text->size()) {
                pair_cursor = pair_end;
                continue;
            }

            const auto pre_begin = xml.find("<prepatterns>", pair_open_end);
            const auto pre_end = pre_begin == std::string::npos ? std::string::npos : xml.find("</prepatterns>", pre_begin);
            if (pre_begin == std::string::npos || pre_begin >= pair_close || pre_end == std::string::npos ||
                pre_end >= pair_close) {
                pair_cursor = pair_end;
                continue;
            }
            std::vector<std::vector<MaskedByte>> prefixes;
            for (std::size_t data = pre_begin; data < pre_end;) {
                const auto begin = xml.find("<data", data);
                if (begin == std::string::npos || begin >= pre_end) {
                    break;
                }
                const auto open_end = xml.find('>', begin);
                const auto close = open_end == std::string::npos ? std::string::npos : xml.find("</data>", open_end);
                if (open_end == std::string::npos || close == std::string::npos || close > pre_end) {
                    break;
                }
                auto prefix = parse_data_body(std::string_view{xml}.substr(open_end + 1U, close - open_end - 1U));
                // Invalid tokens cannot participate in a complete Ghidra byte sequence.
                if (prefix.valid && !prefix.bytes.empty()) {
                    prefixes.push_back(std::move(prefix.bytes));
                }
                data = close + std::string_view{"</data>"}.size();
            }

            std::size_t post_block = pre_end + std::string_view{"</prepatterns>"}.size();
            while ((post_block = xml.find("<postpatterns>", post_block)) != std::string::npos && post_block < pair_close) {
                const auto post_open_end = post_block + std::string_view{"<postpatterns>"}.size() - 1U;
                const auto post_end = xml.find("</postpatterns>", post_open_end);
                if (post_end == std::string::npos || post_end > pair_close) {
                    break;
                }
                std::vector<std::vector<MaskedByte>> suffixes;
                for (std::size_t data = post_open_end + 1U; data < post_end;) {
                    const auto begin = xml.find("<data", data);
                    if (begin == std::string::npos || begin >= post_end) {
                        break;
                    }
                    const auto open_end = xml.find('>', begin);
                    const auto close = open_end == std::string::npos ? std::string::npos : xml.find("</data>", open_end);
                    if (open_end == std::string::npos || close == std::string::npos || close > post_end) {
                        break;
                    }
                    auto suffix = parse_data_body(std::string_view{xml}.substr(open_end + 1U, close - open_end - 1U));
                    // postbits filters suffixes before pairing; totalbits is then applied to each combination.
                    if (suffix.valid && !suffix.bytes.empty() && fixed_bit_count(suffix.bytes) >= post_bits) {
                        suffixes.push_back(std::move(suffix.bytes));
                    }
                    data = close + std::string_view{"</data>"}.size();
                }

                const auto function_action = xml.find("<funcstart", post_open_end);
                const auto possible_action = xml.find("<possiblefuncstart", post_open_end);
                const bool has_function_action = function_action != std::string::npos && function_action < post_end;
                const bool has_possible_action = possible_action != std::string::npos && possible_action < post_end;
                const auto action_begin = has_function_action && has_possible_action
                                              ? std::min(function_action, possible_action)
                                              : (has_function_action ? function_action
                                                                     : (has_possible_action ? possible_action
                                                                                           : std::string::npos));
                const auto alignment_begin = xml.find("<align", post_open_end);
                std::optional<std::pair<std::int64_t, std::uint32_t>> alignment;
                if (alignment_begin != std::string::npos && alignment_begin < post_end) {
                    const auto alignment_end = xml.find('>', alignment_begin);
                    if (alignment_end != std::string::npos && alignment_end < post_end) {
                        alignment = parse_alignment(
                            std::string_view{xml}.substr(alignment_begin, alignment_end - alignment_begin + 1U));
                    }
                }
                if (action_begin != std::string::npos) {
                    const auto action_end = xml.find('>', action_begin);
                    if (action_end != std::string::npos && action_end < post_end) {
                        const auto action_tag = std::string_view{xml}.substr(action_begin, action_end - action_begin + 1U);
                        for (const auto& suffix : suffixes) {
                            for (const auto& prefix : prefixes) {
                                if (fixed_bit_count(prefix) + fixed_bit_count(suffix) < total_bits) {
                                    continue;
                                }
                                BytePattern pattern;
                                pattern.mark_offset = prefix.size();
                                pattern.source_offset = pair_cursor;
                                pattern.bytes = prefix;
                                pattern.bytes.insert(pattern.bytes.end(), suffix.begin(), suffix.end());
                                pattern.properties = parse_action(action_tag, pattern.mark_offset, alignment);
                                patterns.push_back(std::move(pattern));
                            }
                        }
                    }
                }
                post_block = post_end + std::string_view{"</postpatterns>"}.size();
            }
            pair_cursor = pair_end;
        }
        std::size_t cursor = 0;
        while ((cursor = xml.find("<data", cursor)) != std::string::npos) {
            const auto data_start = xml.find('>', cursor);
            if (data_start == std::string::npos)
                break;
            const auto end = xml.find("</data>", cursor + 6);
            if (end == std::string::npos) {
                break;
            }
            if (std::any_of(pair_ranges.begin(), pair_ranges.end(),
                            [&](const auto& range) { return cursor >= range.first && cursor < range.second; })) {
                cursor = end + 7;
                continue;
            }
            BytePattern pattern;
            auto parsed_data = parse_data_body(std::string_view{xml}.substr(data_start + 1U, end - data_start - 1U));
            if (!parsed_data.valid || parsed_data.bytes.empty()) {
                cursor = end + std::string_view{"</data>"}.size();
                continue;
            }
            pattern.bytes = std::move(parsed_data.bytes);
            pattern.mark_offset = parse_pattern_mark(xml, cursor, parsed_data.mark);
            pattern.source_offset = xml.rfind("<pattern", cursor);
            const auto pattern_end = xml.find("</pattern>", end);
            const auto action_begin = xml.find("<funcstart", end);
            const auto possible_begin = xml.find("<possiblefuncstart", end);
            const auto action = action_begin != std::string::npos && action_begin < pattern_end
                                    ? std::min(action_begin, possible_begin == std::string::npos ? action_begin
                                                                                               : possible_begin)
                                    : (possible_begin != std::string::npos && possible_begin < pattern_end
                                           ? possible_begin
                                           : std::string::npos);
            if (action != std::string::npos) {
                const auto action_end = xml.find('>', action);
                std::optional<std::pair<std::int64_t, std::uint32_t>> alignment;
                const auto align_begin = xml.find("<align", end);
                if (align_begin != std::string::npos && align_begin < action &&
                    (pattern_end == std::string::npos || align_begin < pattern_end)) {
                    const auto align_end = xml.find('>', align_begin);
                    if (align_end != std::string::npos) {
                        alignment = parse_alignment(
                            std::string_view{xml}.substr(align_begin, align_end - align_begin + 1U));
                    }
                }
                if (action_end != std::string::npos) {
                    pattern.properties = parse_action(std::string_view(xml).substr(action, action_end - action + 1),
                                                      pattern.mark_offset, alignment);
                }
            }
            if (!pattern.bytes.empty())
                patterns.push_back(std::move(pattern));
            cursor = end + 7;
        }
        std::stable_sort(patterns.begin() + static_cast<std::ptrdiff_t>(file_patterns_begin), patterns.end(),
                         [](const BytePattern& left, const BytePattern& right) {
                             return left.source_offset < right.source_offset;
                         });
    }
    return patterns;
}

/// Resolves the processor pattern directory when callers did not override it.
/// The corpus is shipped with this feature, so production analysis never needs
/// an installed Ghidra tree or an environment variable at runtime. The source
/// location is used instead of a repository-root name so the module remains
/// relocatable.
[[nodiscard]] std::filesystem::path resolve_pattern_root(const AnalysisContext& context) {
    if (!context.options().pattern_root.empty()) {
        return context.options().pattern_root;
    }
    const auto bundled = std::filesystem::path(__FILE__).parent_path().parent_path() / "data" / "patterns";
    if (std::filesystem::is_directory(bundled)) {
        return bundled;
    }
    std::vector<std::filesystem::path> candidates;
    candidates.emplace_back(std::filesystem::current_path() / "services" / "analyzers" / "function_start_search" /
                            "data" / "patterns");
    for (const auto& base : candidates) {
        if (std::filesystem::is_directory(base))
            return base;
    }
    return {};
}

/// Tests one masked byte pattern against a bounded view of mapped bytes.
/// @param bytes Mapped byte window beginning at the candidate's first byte.
/// @param pattern Parsed byte values and masks that define one Ghidra pattern.
/// @return True when the complete pattern fits in the window and every masked bit matches.
[[nodiscard]] bool matches_pattern(std::span<const std::uint8_t> bytes, const BytePattern& pattern) {
    if (pattern.bytes.empty() || pattern.bytes.size() > bytes.size()) {
        return false;
    }
    for (std::size_t index = 0; index < pattern.bytes.size(); ++index) {
        if ((bytes[index] & pattern.bytes[index].mask) !=
            (pattern.bytes[index].value & pattern.bytes[index].mask)) {
            return false;
        }
    }
    return true;
}

/// Returns whether bytes preceding a candidate are recognized pattern filler.
[[nodiscard]] bool has_pattern_boundary(const pe::LoadedPeImage& image, Address address) {
    if (const auto region = image.find_memory_region(address); region && address == region->start) {
        return true;
    }
    if (address == 0) {
        return false;
    }
    const auto previous = image.read_byte(address - 1);
    return previous &&
           (*previous == 0xcc || *previous == 0x90 || *previous == 0xc3 || *previous == 0xe9 || *previous == 0xeb);
}

/// Returns whether a candidate begins with a valid instruction pattern.
[[nodiscard]] bool matches_function_pattern(AnalysisContext& context, Address address) {
    if (!has_pattern_boundary(context.image(), address)) {
        return false;
    }
    const auto decoded = context.decode(address);
    if (!decoded || decoded->mnemonic.empty()) {
        return false;
    }
    return decoded->length != 0 && decoded->length <= 15;
}

/// Collects the selected pre- or ordinary-pattern corpus without reading raw data as code.
/// The split corresponds to Ghidra's two constraints files; chunk reads amortize PE mapping copies, while first-byte
/// buckets avoid testing patterns whose first masked byte cannot match the current executable byte.
/// @param context Analysis state whose PE regions and candidate maps are queried and updated.
/// @param events Memory events used to skip executable regions untouched by the current analyzer invocation.
/// @param cancellation Cooperative stop signal checked at chunk and byte-window boundaries.
/// @param pre_patterns Selects the pre-pattern corpus when true and the ordinary corpus otherwise.
/// @param defer_match_decisions Leaves ordinary match rows for materialization so each match and its action stay adjacent.
/// @return Effective addresses matched during this scan, ordered by address.
std::set<Address> collect_candidates(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                     CancellationToken& cancellation, bool pre_patterns,
                                     bool defer_match_decisions = false) {
    std::vector<AddressRange> search_ranges;
    for (const AnalysisEvent& event : events) {
        // Only memory-added callbacks run this corpus search; unrelated event families cannot authorize byte scans.
        if (event.kind != EventKind::memory_added) {
            continue;
        }
        for (const AddressRange& range : event.memory_ranges) {
            if (range.start <= range.end) {
                search_ranges.push_back(range);
            }
        }
        for (const Address address : event.addresses) {
            search_ranges.push_back(AddressRange{address, address});
        }
    }
    std::ranges::sort(search_ranges, {}, &AddressRange::start);
    std::vector<AddressRange> merged_search_ranges;
    for (const AddressRange& range : search_ranges) {
        if (merged_search_ranges.empty()) {
            merged_search_ranges.push_back(range);
            continue;
        }
        AddressRange& previous = merged_search_ranges.back();
        if (range.start <= previous.end ||
            (previous.end != std::numeric_limits<Address>::max() && range.start == previous.end + 1U)) {
            previous.end = std::max(previous.end, range.end);
        } else {
            merged_search_ranges.push_back(range);
        }
    }
    if (merged_search_ranges.empty()) {
        // An empty callback set means no search, not the whole executable image.
        return {};
    }

    std::set<Address> candidates;
    const auto patterns = load_patterns(resolve_pattern_root(context), context.image().coff_header().machine,
                                        pre_patterns);
    if (!patterns.empty()) {
        std::array<std::vector<std::size_t>, 256> patterns_by_first_byte;
        std::size_t maximum_pattern_size{};
        for (std::size_t index = 0; index < patterns.size(); ++index) {
            const auto& pattern = patterns[index];
            if (pattern.bytes.empty()) {
                continue;
            }
            maximum_pattern_size = std::max(maximum_pattern_size, pattern.bytes.size());
            const auto first = pattern.bytes.front();
            // Expanding a masked byte once keeps wildcard and nibble patterns exact while reducing the hot scan to
            // patterns that can actually match this position's first byte.
            for (std::size_t value = 0; value < patterns_by_first_byte.size(); ++value) {
                if ((static_cast<std::uint8_t>(value) & first.mask) == (first.value & first.mask)) {
                    patterns_by_first_byte[value].push_back(index);
                }
            }
        }
        constexpr std::uint64_t scan_chunk_size = 1U << 20U;
        std::uint64_t total_scan_bytes{};
        const auto merge_ranges = [](std::vector<AddressRange> ranges) {
            std::ranges::sort(ranges, {}, &AddressRange::start);
            std::vector<AddressRange> merged;
            for (const AddressRange& range : ranges) {
                if (merged.empty()) {
                    merged.push_back(range);
                    continue;
                }
                AddressRange& previous = merged.back();
                if (range.start <= previous.end ||
                    (previous.end != std::numeric_limits<Address>::max() && range.start == previous.end + 1U)) {
                    previous.end = std::max(previous.end, range.end);
                } else {
                    merged.push_back(range);
                }
            }
            return merged;
        };
        const auto selected_address = [&merged_search_ranges](Address address) {
            const auto range = std::lower_bound(merged_search_ranges.begin(), merged_search_ranges.end(), address,
                                                [](const AddressRange& candidate, Address value) {
                                                    return candidate.end < value;
                                                });
            return range != merged_search_ranges.end() && range->contains(address);
        };
        struct RegionScan {
            /// Inclusive last address; this prevents match lookahead crossing a Ghidra memory block.
            Address end{};
            /// Bounded raw-pattern start ranges whose effective marks belong to the callback AddressSet.
            std::vector<AddressRange> ranges;
        };
        std::vector<RegionScan> region_scans;
        for (const auto& region : context.image().memory_regions()) {
            // Ghidra searches executable initialized blocks independently; ranges never bridge a PE region boundary.
            if (!region.executable || !region.initialized || region.size == 0U ||
                region.start > std::numeric_limits<Address>::max() - static_cast<Address>(region.size - 1U)) {
                continue;
            }
            RegionScan scan{region.start + static_cast<Address>(region.size - 1U), {}};
            for (const BytePattern& pattern : patterns) {
                if (pattern.mark_offset > scan.end - region.start) {
                    continue;
                }
                for (const AddressRange& selected : merged_search_ranges) {
                    if (selected.end < pattern.mark_offset) {
                        continue;
                    }
                    Address first = selected.start > pattern.mark_offset ? selected.start - pattern.mark_offset : 0U;
                    Address last = selected.end - pattern.mark_offset;
                    first = std::max(first, region.start);
                    last = std::min(last, scan.end - pattern.mark_offset);
                    if (first <= last) {
                        scan.ranges.push_back(AddressRange{first, last});
                    }
                }
            }
            scan.ranges = merge_ranges(std::move(scan.ranges));
            for (const AddressRange& range : scan.ranges) {
                const Address length = range.end - range.start + 1U;
                if (length <= std::numeric_limits<std::uint64_t>::max() - total_scan_bytes) {
                    total_scan_bytes += length;
                } else {
                    total_scan_bytes = std::numeric_limits<std::uint64_t>::max();
                }
            }
            if (!scan.ranges.empty()) {
                region_scans.push_back(std::move(scan));
            }
        }
        std::uint64_t scanned_bytes{};
        for (const RegionScan& region_scan : region_scans) {
            for (const AddressRange& scan_range : region_scan.ranges) {
                for (Address chunk_start = scan_range.start; chunk_start <= scan_range.end;) {
                    if (cancellation.is_cancelled()) {
                        return candidates;
                    }
                    const std::uint64_t scan_size = std::min<std::uint64_t>(
                        scan_chunk_size, scan_range.end - chunk_start + 1U);
                    const std::uint64_t region_remaining = region_scan.end - chunk_start + 1U;
                    const std::uint64_t lookahead = static_cast<std::uint64_t>(maximum_pattern_size - 1U);
                    const std::uint64_t available_size = std::min(
                        region_remaining, scan_size > std::numeric_limits<std::uint64_t>::max() - lookahead
                                              ? std::numeric_limits<std::uint64_t>::max()
                                              : scan_size + lookahead);
                    const auto chunk = context.image().read_memory(chunk_start, available_size);
                    if (chunk) {
                        for (std::uint64_t index_in_chunk = 0; index_in_chunk < scan_size; ++index_in_chunk) {
                            if ((index_in_chunk & 0xffffU) == 0U && cancellation.is_cancelled()) {
                                return candidates;
                            }
                            const auto address = chunk_start + index_in_chunk;
                            const auto byte_value = (*chunk)[static_cast<std::size_t>(index_in_chunk)];
                            for (const auto pattern_index : patterns_by_first_byte[byte_value]) {
                                const auto& pattern = patterns[pattern_index];
                                const auto remaining = chunk->size() - static_cast<std::size_t>(index_in_chunk);
                                if (!matches_pattern(std::span<const std::uint8_t>{chunk->data() + index_in_chunk,
                                                                                   remaining},
                                                     pattern)) {
                                    continue;
                                }
                                if (pattern.mark_offset > std::numeric_limits<Address>::max() - address) {
                                    continue;
                                }
                            const Address effective = address + pattern.mark_offset;
                            // The selected set contains effective marks; raw match bytes may legally precede its edge.
                            if (effective > region_scan.end || !selected_address(effective)) {
                                continue;
                            }
                            if (pattern.properties.alignment_bits != 0U) {
                                const Address mask = (std::uint64_t{1} << pattern.properties.alignment_bits) - 1U;
                                const Address aligned_offset =
                                    address + static_cast<Address>(pattern.properties.alignment_mark);
                                // AlignRule is evaluated at the raw match start, not at the effective function mark.
                                if ((aligned_offset & mask) != 0U) {
                                        continue;
                                    }
                                }
                                auto properties = pattern.properties;
                                properties.pattern_mark_offset = pattern.mark_offset;
                                // Retain this match in the trace because delayed action validation can reject it
                                // without ever reaching the shared function-creation routine.
                                if (candidates.insert(effective).second) {
                                    if (!defer_match_decisions) {
                                        const FunctionCandidateDecisionFacts facts{
                                            {"pattern_index", std::to_string(pattern_index)}};
                                        context.report_function_candidate_decision_with_facts(
                                            effective, "Function Start Search", "observed", "byte_pattern_matched",
                                            facts);
                                    }
                                    static_cast<void>(context.mark_potential_function_start(
                                        effective, pattern_index, std::move(properties)));
                                    break;
                                }
                            }
                        }
                    } else {
                        // A malformed or split mapping should preserve the old per-pattern read behavior for this chunk.
                        for (std::uint64_t index_in_chunk = 0; index_in_chunk < scan_size; ++index_in_chunk) {
                            if (cancellation.is_cancelled()) {
                                return candidates;
                            }
                            const Address address = chunk_start + index_in_chunk;
                            for (const auto pattern_index : patterns_by_first_byte[
                                     context.image().read_byte(address).value_or(std::uint8_t{})]) {
                                const auto& pattern = patterns[pattern_index];
                                const auto bytes = context.image().read_memory(address, pattern.bytes.size());
                                if (!bytes || !matches_pattern(std::span<const std::uint8_t>{*bytes}, pattern)) {
                                    continue;
                                }
                                if (pattern.mark_offset > std::numeric_limits<Address>::max() - address) {
                                    continue;
                                }
                                const Address effective = address + pattern.mark_offset;
                                if (effective > region_scan.end || !selected_address(effective)) {
                                    continue;
                                }
                                if (pattern.properties.alignment_bits != 0U) {
                                    const Address mask = (std::uint64_t{1} << pattern.properties.alignment_bits) - 1U;
                                    const Address aligned_offset =
                                        address + static_cast<Address>(pattern.properties.alignment_mark);
                                    // The fallback path must use the same raw-start post-rule as the chunk matcher.
                                    if ((aligned_offset & mask) != 0U) {
                                        continue;
                                    }
                                }
                                auto properties = pattern.properties;
                                properties.pattern_mark_offset = pattern.mark_offset;
                                // Keep the fallback read path's decision evidence aligned with the optimized chunk
                                // path.
                                if (candidates.insert(effective).second) {
                                    if (!defer_match_decisions) {
                                        const FunctionCandidateDecisionFacts facts{
                                            {"pattern_index", std::to_string(pattern_index)}};
                                        context.report_function_candidate_decision_with_facts(
                                            effective, "Function Start Search", "observed", "byte_pattern_matched",
                                            facts);
                                    }
                                    static_cast<void>(context.mark_potential_function_start(
                                        effective, pattern_index, std::move(properties)));
                                    break;
                                }
                            }
                        }
                    }
                    if (scan_size > scan_range.end - chunk_start) {
                        break;
                    }
                    chunk_start += scan_size;
                    scanned_bytes += scan_size;
                    context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                        .analyzer = pre_patterns ? "Function Start Pre Search" : "Function Start Search",
                        .phase = "scanning executable bytes for patterns",
                        .completed = scanned_bytes,
                        .total = total_scan_bytes,
                        .instructions_examined = context.instructions().size(),
                        .references_examined = context.references().size(),
                        .functions_examined = context.functions().size(),
                    });
                }
            }
        }
    }
    return candidates;
}

/// Determines whether any retained instruction covers the requested previous byte without a full-map scan.
/// @param context Analysis state whose decoded instruction starts and encoded lengths establish byte ownership.
/// @param address Byte whose containing instruction is queried.
/// @return True when an instruction starts before `address` and its encoded bytes include it.
[[nodiscard]] bool instruction_contains_byte(const AnalysisContext& context, Address address) {
    const auto machine = context.image().coff_header().machine;
    if (machine == pe::Machine::i386 || machine == pe::Machine::amd64) {
        // No x86 instruction spans more than 15 bytes, so only nearby ordered-map predecessors can own this byte.
        constexpr Address maximum_instruction_length = 15U;
        auto candidate = context.instructions().upper_bound(address);
        while (candidate != context.instructions().begin()) {
            --candidate;
            const Address distance = address - candidate->first;
            if (distance >= maximum_instruction_length) {
                break;
            }
            if (distance < candidate->second.instruction.length) {
                return true;
            }
        }
        return false;
    }
    return std::any_of(context.instructions().begin(), context.instructions().end(), [&](const auto& item) {
        return address >= item.first && address - item.first < item.second.instruction.length;
    });
}

/// Tests whether a candidate's preceding program state satisfies its Ghidra action constraint.
/// @param context Analysis state with ordered instruction, function, data, and incoming-reference indexes.
/// @param address Candidate pattern mark whose preceding byte is validated.
/// @param after Required predecessor category from the parsed Function Start action.
/// @return True when the configured predecessor condition is met or no condition was requested.
[[nodiscard]] bool satisfies_after(const AnalysisContext& context, Address address, FunctionStartAfter after) {
    if (after == FunctionStartAfter::none)
        return true;
    if (const auto region = context.image().find_memory_region(address); region && address == region->start) {
        return true;
    }
    if (address == 0)
        return false;
    const Address previous = address - 1;
    const bool instruction = instruction_contains_byte(context, previous);
    // Function body ranges already own the instructions collected for their function; the shared interval lookup
    // preserves the configured overlap policy while avoiding one complete function-map walk per pattern candidate.
    const bool function = context.function_containing(previous) != nullptr;
    const auto data_candidate = context.data().upper_bound(previous);
    const bool data = data_candidate != context.data().begin() &&
                      [&] {
                          const auto& [start, item] = *std::prev(data_candidate);
                          return previous - start < item.size;
                      }();
    // Incoming references are indexed by target, and the old pointer rule requires every relation at this target
    // to be a data relation rather than merely finding one qualifying reference.
    const auto* incoming = context.reference_indices_to(address);
    const bool pointer = incoming && !incoming->empty() &&
                         std::all_of(incoming->begin(), incoming->end(), [&](std::size_t index) {
                             return context.references()[index].kind == ReferenceKind::data;
                         });
    switch (after) {
        case FunctionStartAfter::function:
            return function;
        case FunctionStartAfter::instruction:
            return instruction;
        case FunctionStartAfter::data:
            return data;
        case FunctionStartAfter::pointer:
            return pointer;
        case FunctionStartAfter::defined:
            return instruction || data || pointer;
        default:
            return true;
    }
}

/// Tests section, alignment, valid-code, and delayed-function constraints.
/// Rejects pattern marks that fall inside an existing instruction without rescanning the complete instruction map.
/// @param context Analysis state whose decoded instructions establish byte ownership.
/// @param address Candidate pattern mark that must align to an instruction boundary.
/// @return True when an earlier instruction contains the mark in its encoded bytes.
[[nodiscard]] bool starts_inside_instruction(const AnalysisContext& context, Address address) {
    const auto machine = context.image().coff_header().machine;
    if (machine == pe::Machine::i386 || machine == pe::Machine::amd64) {
        // Intel architecture limits every instruction to 15 bytes, so only the immediately preceding byte window can
        // overlap this mark; the ordered map skips millions of unrelated instruction records in logarithmic time.
        constexpr Address maximum_instruction_length = 15U;
        auto candidate = context.instructions().lower_bound(address);
        while (candidate != context.instructions().begin()) {
            --candidate;
            const Address distance = address - candidate->first;
            if (distance >= maximum_instruction_length) {
                break;
            }
            if (distance < candidate->second.instruction.length) {
                return true;
            }
        }
        return false;
    }
    for (const auto& [instruction_start, record] : context.instructions()) {
        if (address > instruction_start && address - instruction_start < record.instruction.length) {
            return true;
        }
    }
    return false;
}

/// Checks the section, alignment, code, and existing-function constraints attached to one pattern candidate.
/// @param context Analysis state whose memory, instructions, and function map satisfy candidate prerequisites.
/// @param address Candidate pattern mark whose action properties are being validated.
/// @param properties Ghidra-compatible delayed action constraints retained with the pattern match.
/// @param cancellation Cooperative stop signal used during any bounded disassembly or CFG validation.
/// @param rejection_reason Optional output populated with the first failed predicate for differential diagnostics.
/// @return True when every property permits the associated action at this address.
[[nodiscard]] bool satisfies_properties(AnalysisContext& context, Address address,
                                        const FunctionStartProperties& properties,
                                        CancellationToken& cancellation, std::string* rejection_reason) {
    // Preserve the first failed predicate so one trace event explains why the original early-return path stopped.
    const auto reject = [&](std::string_view reason) {
        if (rejection_reason != nullptr) {
            *rejection_reason = reason;
        }
        return false;
    };
    if (!satisfies_after(context, address, properties.after))
        return reject("predecessor_constraint_failed");
    if (properties.section) {
        const auto region = context.image().find_memory_region(address);
        if (!region)
            return reject("section_constraint_has_no_memory_region");
        std::string expression = *properties.section;
        bool ignore_case = expression.starts_with("(?i)");
        if (ignore_case)
            expression.erase(0, 4);
        try {
            auto flags = std::regex::ECMAScript;
            if (ignore_case)
                flags |= std::regex::icase;
            if (!std::regex_match(region->name, std::regex(expression, flags)))
                return reject("section_name_did_not_match_pattern");
        } catch (const std::regex_error&) {
            return reject("section_pattern_is_invalid");
        }
    }
    if (properties.alignment_bits != 0) {
        const auto mask = (std::uint64_t{1} << std::min(properties.alignment_bits, 63U)) - 1U;
        const Address raw = address - properties.pattern_mark_offset;
        if (((raw + static_cast<Address>(properties.alignment_mark)) & mask) != 0)
            return reject("alignment_constraint_failed");
    }
    // Function Start Search uses a pseudo-disassembler and must never turn a byte-pattern match in the middle of an
    // existing instruction into code; x86 candidates use the architectural 15-byte bound above.
    if (starts_inside_instruction(context, address)) {
        return reject("candidate_starts_inside_existing_instruction");
    }
    if (properties.valid_code.existing_function)
        return context.function_at(address) != nullptr || reject("valid_code_requires_existing_function_entry");
    const bool has_valid_code_constraint = properties.valid_code.minimum_instructions != 0 ||
                                           properties.valid_code.subroutine;
    if (!has_valid_code_constraint)
        return true;
    // FunctionStartAction validates with Ghidra's PseudoDisassembler. This must remain a private proof: decoding
    // through AnalysisContext::disassemble_flow() writes Listing instructions/references before the candidate has
    // passed its prerequisite and changes the later analyzer callback queue even when the pattern is rejected.
    std::uint32_t count = 0;
    bool terminal = false;
    std::deque<Address> work{address};
    std::set<Address> visited;
    const auto maximum = properties.valid_code.maximum_instructions.value_or(
        4000U); // PseudoDisassembler.DEFAULT_MAX_INSTRUCTIONS in Ghidra 12.3.
    while (!work.empty() && count < maximum) {
        if (cancellation.is_cancelled()) {
            return reject("validation_cancelled");
        }
        const Address cursor = work.front();
        work.pop_front();
        if (!visited.insert(cursor).second)
            continue;
        if (!context.can_disassemble(cursor))
            return reject(count == 0U ? "valid_code_entry_not_disassemblable"
                                      : "valid_code_flow_target_not_disassemblable");
        const auto decoded = context.decode(cursor);
        if (!decoded || decoded->length == 0U ||
            decoded->length > std::numeric_limits<Address>::max() - cursor)
            return reject(count == 0U ? "valid_code_entry_has_no_decoded_instruction"
                                      : "valid_code_pseudo_decode_failed");
        ++count;
        const auto& flow = decoded->flow;
        const bool is_call = flow.kind == sleigh_runtime::FlowKind::call ||
                             flow.kind == sleigh_runtime::FlowKind::conditional_call ||
                             flow.kind == sleigh_runtime::FlowKind::indirect_call;
        const bool is_branch = flow.kind == sleigh_runtime::FlowKind::branch ||
                               flow.kind == sleigh_runtime::FlowKind::conditional_branch ||
                               flow.kind == sleigh_runtime::FlowKind::indirect_branch;
        if (is_call && flow.target && context.function_at(flow.target->offset) != nullptr) {
            // PseudoDisassembler accepts a known function call as corroborating subroutine evidence.
            terminal = true;
        }
        if (flow.kind == sleigh_runtime::FlowKind::return_op) {
            terminal = true;
        }
        const Address next = cursor + static_cast<Address>(decoded->length);
        if (flow.has_fallthrough || flow.kind == sleigh_runtime::FlowKind::none) {
            if (context.can_disassemble(next))
                work.push_back(next);
        }
        if (is_branch && flow.target) {
            const auto target = flow.target->offset;
            if (context.function_at(target) != nullptr) {
                terminal = true;
                continue;
            }
            if (!properties.valid_code.contiguous && context.can_disassemble(target))
                work.push_back(target);
        }
        if (properties.valid_code.contiguous && is_branch && !flow.has_fallthrough) {
            // A required contiguous prefix ends at a non-fallthrough branch; that branch is still valid evidence for
            // the subroutine-termination rule when it reaches an already known function.
            continue;
        }
        if (flow.terminal && flow.kind == sleigh_runtime::FlowKind::indirect_branch && !flow.target) {
            terminal = true;
        }
        if (!is_branch && !is_call && flow.terminal &&
            flow.kind != sleigh_runtime::FlowKind::return_op) {
            // A terminal non-returning instruction ends the pseudo walk, but does not by itself prove a return.
            continue;
        }
    }
    if (count < properties.valid_code.minimum_instructions)
        return reject("valid_code_minimum_instruction_count_not_met");
    return !properties.valid_code.subroutine || terminal ||
           reject("valid_code_subroutine_has_no_terminal_instruction");
}

/// Creates validated candidates and applies their delayed Function Start actions in address order.
/// @param context Analysis state whose candidates and resulting functions, instructions, and bookmarks are updated.
/// @param cancellation Cooperative stop signal checked between candidates and in constrained disassembly.
/// @param allow_possible Whether candidates that require a later validity phase may be materialized now.
/// @param only_existing_function Whether only actions explicitly constrained to existing functions are processed.
/// @return No direct value; accepted actions are applied through context and candidate progress is reported.
void materialize_candidates(AnalysisContext& context, CancellationToken& cancellation, bool allow_possible,
                            bool only_existing_function, const std::set<Address>* pattern_hits = nullptr) {
    std::vector<Address> disassembly_targets;
    std::vector<Address> function_creation_targets;
    disassembly_targets.reserve(pattern_hits == nullptr ? context.potential_function_starts().size()
                                                        : pattern_hits->size());
    function_creation_targets.reserve(context.potential_function_starts().size());
    std::size_t candidate_index{};
    const auto candidate_count = context.potential_function_starts().size();
    for (const auto& [address, pattern_index] : context.potential_function_starts()) {
        if ((candidate_index % 1024U) == 0U) {
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Function Start Search",
                .phase = "validating delayed pattern candidates",
                .completed = candidate_index,
                .total = candidate_count,
                .instructions_examined = context.instructions().size(),
                .references_examined = context.references().size(),
                .functions_examined = context.functions().size(),
            });
        }
        ++candidate_index;
        if (cancellation.is_cancelled()) {
            return;
        }
        if (pattern_hits != nullptr && pattern_hits->contains(address)) {
            const FunctionCandidateDecisionFacts facts{{"pattern_index", std::to_string(pattern_index)}};
            context.report_function_candidate_decision_with_facts(
                address, "Function Start Search", "observed", "byte_pattern_matched", facts);
        }
        const auto properties_it = context.potential_function_properties().find(address);
        const FunctionStartProperties properties = properties_it == context.potential_function_properties().end()
                                                       ? FunctionStartProperties{}
                                                       : properties_it->second;
        // These delayed gates intentionally precede function creation; recording them keeps a non-attempt visible.
        if (properties.possible && !allow_possible) {
            context.report_function_candidate_decision(address, "Function Start Search", "deferred",
                                                       "possible_candidate_waits_for_later_validation_phase");
            continue;
        }
        if (only_existing_function &&
            (!properties.valid_code.existing_function || !properties.pending_existing_function_match)) {
            // Ghidra's FunctionStartFuncAnalyzer searches only patterns with validcode="function"; unrelated
            // candidates are outside that phase's input set. Ghidra's pre-function match map also retains only
            // actions that previously failed because the exact function entry did not yet exist.
            continue;
        }
        if (only_existing_function && context.function_at(address) != nullptr) {
            // Ghidra removes the pre-match breadcrumb when this callback reaches a now-defined function.
            context.set_potential_function_start_pending_existing_function_match(address, false);
        }
        if (const Function* owner = context.function_containing(address);
            owner != nullptr && !context.function_at(address)) {
            context.report_function_candidate_decision(address, "Function Start Search", "rejected",
                                                       "pattern_entry_owned_by_another_function_body", owner->entry);
            continue;
        }
        std::string rejection_reason;
        if (!satisfies_properties(context, address, properties, cancellation, &rejection_reason)) {
            if (!only_existing_function && properties.valid_code.existing_function &&
                rejection_reason == "valid_code_requires_existing_function_entry") {
                // FunctionStartAction records a pre-match breadcrumb only for this failed prerequisite. The
                // function-constrained analyzer later intersects its callback address set with those breadcrumbs.
                context.set_potential_function_start_pending_existing_function_match(address, true);
            }
            context.report_function_candidate_decision(address, "Function Start Search", "rejected",
                                                       "pattern_action_rejected:" + rejection_reason);
            continue;
        }
        if (properties.valid_code.existing_function) {
            if (context.instructions().contains(address)) {
                // Ghidra records rejection of a new function boundary at the existing Listing body, then still
                // applies this pattern's name/no-return/thunk actions to the existing function.
                context.report_function_candidate_decision(address, "Function Start Search", "rejected",
                                                           "instruction_already_in_function_body");
            }
            if (properties.label) {
                // Ghidra's FunctionStartAction renames the existing function's primary symbol without creating a
                // second label or reporting a broad FUNCTION_CHANGED event. Its explicit functionDefined(address)
                // call separately requeues function analyzers even though the function body did not change.
                const bool renamed = context.set_function_name(address, *properties.label, SymbolSource::analysis,
                                                               std::nullopt, false);
                if (renamed) {
                    context.notify_function_defined(address);
                }
            }
            if (properties.no_return && context.set_function_no_return(address, true)) {
                static_cast<void>(
                    context.add_bookmark(Bookmark{address, "Function Start Search", "Existing function action"}));
            }
            if (properties.thunk)
                static_cast<void>(context.set_function_thunk(address, true));
            continue;
        }
        // Ghidra's FunctionStartAction checks the Listing code unit and owning function before requesting creation.
        // Avoid routing an already-owned instruction through create_function(), which otherwise emits a redundant
        // creation request and only then rejects the duplicate entry.
        if (context.function_at(address) != nullptr && context.instructions().contains(address)) {
            context.report_function_candidate_decision(address, "Function Start Search", "rejected",
                                                       "instruction_already_in_function_body");
            continue;
        }
        if (!context.instructions().contains(address)) {
            // FunctionStartAction adds undefined-data starts to its disassembly AddressSet, but it does not mutate
            // the Listing while MemoryBytePatternSearcher is still visiting later matches. The manager will run
            // this compound command after the search callback, at active-priority minus two.
            disassembly_targets.push_back(address);
        }
        if (context.options().create_analysis_bookmarks) {
            // Ghidra's bookmarkAction runs as each pattern match is accepted, before deferred disassembly or
            // CreateFunctionCmd execution. Keep that synchronous action inside this search pass.
            static_cast<void>(context.add_bookmark(
                Bookmark{address, "Function Start Search", "Match pattern " + std::to_string(pattern_index)}));
        }
        function_creation_targets.push_back(address);
        context.report_function_candidate_decision(
            address, "Function Start Search", "scheduled",
            context.instructions().contains(address) ? "decoded_instruction_outside_function_body"
                                                     : "undefined_data_pattern_start");
    }
    if (!cancellation.is_cancelled()) {
        context.schedule_disassembly_for_active_analyzer(disassembly_targets);
        // Java calls createFunction(AddressSet, false) once after the whole search. The shared scheduler preserves
        // the equivalent active-priority-minus-one command boundary and lets disassembly at minus two run first.
        context.schedule_function_creations(function_creation_targets, "Function Start Search", true);
    }
}

} // namespace

/// Returns the pre-function pattern analyzer contract.
AnalyzerDescriptor FunctionStartPreAnalyzer::descriptor() const {
    return {"Function Start Pre Search", 199, {EventKind::memory_added}, {}};
}

/// Collects pre-function candidates while preserving delayed constraints.
void FunctionStartPreAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                       CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartPreFuncAnalyzer.java
    // Relevant method: added(). Candidate state mirrors the original property map.
    telemetry::Span span{"analyzer.function_start.pre", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    const auto before = capture_function_start_snapshot(context);
    span.attribute("recode.analyzer.enabled", context.options().function_start_search);
    span.attribute("recode.analyzer.event_count", static_cast<std::int64_t>(events.size()));
    if (context.options().function_start_search) {
        static_cast<void>(collect_candidates(context, events, cancellation, true));
    }
    finish_function_start_phase(span, "pre_function", before, capture_function_start_snapshot(context),
                                cancellation.is_cancelled());
}

/// Returns the ordinary Function Start Search analyzer contract.
AnalyzerDescriptor FunctionStartAnalyzer::descriptor() const {
    // Ghidra's ordinary search can run independently of its optional early pre-function corpus. If both are
    // enabled, their numeric priorities order the callbacks; one is not a prerequisite for the other.
    return {"Function Start Search", 402, {EventKind::memory_added}, {}};
}

/// Validates delayed candidates, disassembles them, and creates function bodies.
void FunctionStartAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                    CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    // Relevant methods: added(), FunctionStartAction.applyActionToSet(), and checkPreRequisites().
    telemetry::Span span{"analyzer.function_start.memory_search", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    const auto before = capture_function_start_snapshot(context);
    span.attribute("recode.analyzer.enabled", context.options().function_start_search);
    span.attribute("recode.analyzer.event_count", static_cast<std::int64_t>(events.size()));
    if (!context.options().function_start_search) {
        finish_function_start_phase(span, "memory_search", before, capture_function_start_snapshot(context),
                                    cancellation.is_cancelled());
        return;
    }
    // Ghidra creates a fresh searcher for this phase even when Pre Search has already retained candidates; both
    // corpora contribute independent matches to the same delayed candidate state.
    const auto pattern_hits = collect_candidates(context, events, cancellation, false, true);
    materialize_candidates(context, cancellation, false, false, &pattern_hits);
    finish_function_start_phase(span, "memory_search", before, capture_function_start_snapshot(context),
                                cancellation.is_cancelled());
}

/// Returns the function-constrained Function Start Search contract.
AnalyzerDescriptor FunctionStartFunctionAnalyzer::descriptor() const {
    AnalyzerDescriptor descriptor{"Function Start Search In Functions", 498,
                                  {EventKind::function_added, EventKind::function_body_changed},
                                  {"Function Start Search"}};
    descriptor.initial_reanalysis_event = EventKind::function_added;
    descriptor.callback_event_aliases.emplace(EventKind::function_body_changed, EventKind::function_added);
    return descriptor;
}

/// Rechecks candidates after a function exists, matching delayed validFunction rules.
void FunctionStartFunctionAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
                                            CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartFuncAnalyzer.java
    // Relevant method: added().
    telemetry::Span span{"analyzer.function_start.function_phase", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    const auto before = capture_function_start_snapshot(context);
    span.attribute("recode.analyzer.enabled", context.options().function_start_search);
    if (context.options().function_start_search) {
        // FunctionStartFuncAnalyzer intersects the pre-search property map
        // and only rechecks actions declared with validcode="function".
        materialize_candidates(context, cancellation, true, true);
    }
    finish_function_start_phase(span, "function_added", before, capture_function_start_snapshot(context),
                                cancellation.is_cancelled());
}

/// Returns the post-code Function Start Search contract.
AnalyzerDescriptor FunctionStartPostAnalyzer::descriptor() const {
    return {"Function Start Search After Code", 898, {EventKind::code_added}, {"Function Start Search"}};
}

/// Runs the post-code candidate pass when explicitly enabled.
void FunctionStartPostAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
                                        CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartPostAnalyzer.java
    // Relevant method: added().
    telemetry::Span span{"analyzer.function_start.post_code", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    const auto before = capture_function_start_snapshot(context);
    span.attribute("recode.analyzer.enabled", context.options().function_start_after_code);
    if (context.options().function_start_after_code) {
        materialize_candidates(context, cancellation, true, false);
    }
    finish_function_start_phase(span, "after_code", before, capture_function_start_snapshot(context),
                                cancellation.is_cancelled());
}

/// Returns the post-data Function Start Search contract.
AnalyzerDescriptor FunctionStartDataPostAnalyzer::descriptor() const {
    return {"Function Start Search After Data", 898, {EventKind::data_added}, {"Function Start Search"}};
}

/// Runs the post-data candidate pass when explicitly enabled.
void FunctionStartDataPostAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
                                            CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartDataPostAnalyzer.java
    // Relevant method: added().
    telemetry::Span span{"analyzer.function_start.post_data", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    const auto before = capture_function_start_snapshot(context);
    span.attribute("recode.analyzer.enabled", context.options().function_start_after_data);
    if (context.options().function_start_after_data) {
        materialize_candidates(context, cancellation, true, false);
    }
    finish_function_start_phase(span, "after_data", before, capture_function_start_snapshot(context),
                                cancellation.is_cancelled());
}

} // namespace recode::analyzer
