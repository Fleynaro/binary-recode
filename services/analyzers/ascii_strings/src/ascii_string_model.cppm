// Module purpose: This module ports Ghidra's sparse trigram string model so the ASCII Strings analyzer can apply the
// same candidate score and length thresholds when the installed Ghidra model is available. It owns model-file parsing,
// ASCII normalization, Laplace-smoothed likelihood calculation, and pass/fail decisions; it does not scan PE memory or
// mutate listing data, which remain responsibilities of AsciiStringsAnalyzer.
export module analyzer_ascii_string_model;

import std;

export namespace recode::analyzer {

/// Scores candidate ASCII text with Ghidra's StringModel.sng trigram probabilities.
/// The model stores only observed counts; missing entries use Ghidra's count-one smoothing rule.
class AsciiStringModel final {
public:
    /// Loads one model file by explicit path or from the installed Ghidra Base model directory.
    /// @param requested_model Explicit model path or model filename such as StringModel.sng.
    /// @param ghidra_install_dir Optional Ghidra installation root used for basename lookup.
    /// @return Parsed scoring model when the requested file exists, or an empty optional when it cannot be found.
    /// @throws std::runtime_error If an existing model is malformed or cannot be read.
    [[nodiscard]] static std::optional<AsciiStringModel> load(std::string_view requested_model,
                                                              std::string_view ghidra_install_dir) {
        const auto path = resolve_model_path(requested_model, ghidra_install_dir);
        if (!path.has_value()) {
            return std::nullopt;
        }
        AsciiStringModel model;
        model.load_file(*path);
        return model;
    }

    /// Applies Ghidra's ASCII normalization, trigram score, and string-length threshold.
    /// @param value Printable candidate bytes without the terminating zero byte.
    /// @return True when the model score is strictly above Ghidra's threshold for the normalized length.
    [[nodiscard]] bool accepts(std::string_view value) const {
        const std::string normalized = normalize(value);
        if (normalized.size() < 3U) {
            // Ghidra assigns short candidates a fixed score of -20, below its positive short-length thresholds.
            return false;
        }
        const auto code = [](char character) { return static_cast<std::uint8_t>(character); };
        double likelihood = log_probability(begin_counts_, pair_key(code(normalized[0]), code(normalized[1])));
        std::size_t character_index = 1U;
        const std::size_t last_trigram_index = normalized.size() - 3U;
        while (character_index <= last_trigram_index) {
            const auto key = trigram_key(code(normalized[character_index]), code(normalized[character_index + 1U]),
                                         code(normalized[character_index + 2U]));
            likelihood += log_probability(trigram_counts_, key);
            ++character_index;
        }
        likelihood += log_probability(end_counts_, pair_key(code(normalized[character_index]),
                                                            code(normalized[character_index + 1U])));
        const double score = likelihood / static_cast<double>(normalized.size());
        const auto threshold_index = std::min(normalized.size(), length_thresholds_.size() - 1U);
        return score > length_thresholds_[threshold_index];
    }

private:
    /// Stores counts for observed beginning-of-string pairs after model parsing.
    std::unordered_map<std::uint32_t, std::uint64_t> begin_counts_;
    /// Stores counts for observed end-of-string pairs after model parsing.
    std::unordered_map<std::uint32_t, std::uint64_t> end_counts_;
    /// Stores counts for observed interior trigrams after model parsing.
    std::unordered_map<std::uint32_t, std::uint64_t> trigram_counts_;
    /// Denominator after Ghidra fills every missing model cell with count one.
    std::uint64_t smoothed_total_count_{};
    /// Whether Ghidra's model header requests lower-case candidate scoring.
    bool lowercase_model_{true};

    /// Mirrors the threshold table in Ghidra's NGramUtils for the supported model format.
    inline static constexpr std::array<double, 101> length_thresholds_{
        10.0, 10.0, 10.0, 10.0, -2.71, -3.26, -3.52, -3.84, -4.23, -4.49,
        -4.55, -4.74, -4.88, -5.03, -5.06, -5.2,  -5.24, -5.29, -5.29, -5.42,
        -5.51, -5.52, -5.53, -5.6,  -5.6,  -5.62, -5.7,  -5.7,  -5.78, -5.79,
        -5.81, -5.81, -5.84, -5.85, -5.86, -5.88, -5.92, -5.92, -5.93, -5.95,
        -5.99, -6.0,  -6.0,  -6.0,  -6.02, -6.02, -6.02, -6.05, -6.06, -6.07,
        -6.08, -6.1,  -6.12, -6.12, -6.13, -6.13, -6.13, -6.13, -6.13, -6.13,
        -6.13, -6.15, -6.15, -6.16, -6.16, -6.16, -6.17, -6.19, -6.19, -6.21,
        -6.21, -6.21, -6.21, -6.21, -6.25, -6.25, -6.25, -6.25, -6.25, -6.25,
        -6.25, -6.26, -6.26, -6.26, -6.26, -6.26, -6.26, -6.26, -6.26, -6.26,
        -6.26, -6.29, -6.29, -6.3,  -6.3,  -6.3,  -6.3,  -6.3,  -6.3,  -6.3,
        -6.3,
    };

    /// Finds a usable direct model path or the standard Ghidra installation location.
    /// @param requested_model User-selected path or filename from AnalysisOptions.
    /// @param ghidra_install_dir Root directory supplied by GHIDRA_INSTALL_DIR, if set.
    /// @return Existing regular file path, or an empty optional when no model is available.
    [[nodiscard]] static std::optional<std::filesystem::path> resolve_model_path(
        std::string_view requested_model, std::string_view ghidra_install_dir) {
        if (requested_model.empty()) {
            return std::nullopt;
        }
        const std::filesystem::path requested{std::string{requested_model}};
        std::error_code error;
        if (std::filesystem::is_regular_file(requested, error)) {
            return requested;
        }
        if (requested.is_absolute() || requested.has_parent_path() || ghidra_install_dir.empty()) {
            return std::nullopt;
        }
        const auto installed = std::filesystem::path{std::string{ghidra_install_dir}} / "Ghidra" / "Features" / "Base" /
                               "data" / "stringngrams" / requested;
        error.clear();
        return std::filesystem::is_regular_file(installed, error)
                   ? std::optional<std::filesystem::path>{installed}
                   : std::nullopt;
    }

    /// Parses one Ghidra sparse trigram table and computes its smoothing denominator.
    /// @param path Existing model file selected by resolve_model_path.
    /// @throws std::runtime_error For malformed rows, invalid ASCII symbols, overflow, or missing model metadata.
    void load_file(const std::filesystem::path& path) {
        std::ifstream input{path};
        if (!input) {
            throw std::runtime_error{"Could not open ASCII string model file."};
        }
        std::uint64_t raw_total{};
        bool model_type_seen = false;
        bool model_row_seen = false;
        std::string line;
        while (std::getline(input, line)) {
            if (!line.empty() && line.back() == '\r') {
                // Ghidra ships LF files, while user-supplied copies may use CRLF on Windows.
                line.pop_back();
            }
            if (line.starts_with("# Model Type:")) {
                const auto value = line.substr(line.find(':') + 1U);
                lowercase_model_ = value.find("lowercase") != std::string::npos;
                model_type_seen = true;
                continue;
            }
            if (line.empty() || line.front() == '#') {
                continue;
            }
            std::array<std::string, 4> fields;
            std::istringstream row_stream{line};
            for (std::size_t index = 0U; index < fields.size(); ++index) {
                if (!std::getline(row_stream, fields[index], '\t')) {
                    throw std::runtime_error{"ASCII string model row must contain four tab-separated fields."};
                }
            }
            std::string unexpected_field;
            if (std::getline(row_stream, unexpected_field, '\t')) {
                throw std::runtime_error{"ASCII string model row contains more than four fields."};
            }
            const auto count = parse_count(fields[3]);
            const int first = decode_symbol(fields[0]);
            const int second = decode_symbol(fields[1]);
            const int third = decode_symbol(fields[2]);
            if (count > std::numeric_limits<std::uint64_t>::max() - raw_total) {
                throw std::runtime_error{"ASCII string model count total overflowed."};
            }
            raw_total += count;
            model_row_seen = true;
            if (first == beginning_marker) {
                // Ghidra ignores the one-character beginning/end sentinel row while retaining its raw total count.
                if (third != ending_marker) {
                    add_count(begin_counts_, pair_key(static_cast<std::uint8_t>(second),
                                                      static_cast<std::uint8_t>(third)), count);
                }
            } else if (third == ending_marker) {
                add_count(end_counts_, pair_key(static_cast<std::uint8_t>(first),
                                                static_cast<std::uint8_t>(second)), count);
            } else {
                add_count(trigram_counts_,
                          trigram_key(static_cast<std::uint8_t>(first), static_cast<std::uint8_t>(second),
                                      static_cast<std::uint8_t>(third)),
                          count);
            }
        }
        if (!input.eof()) {
            throw std::runtime_error{"Could not read the complete ASCII string model file."};
        }
        if (!model_type_seen || !model_row_seen || raw_total == 0U) {
            throw std::runtime_error{"ASCII string model is missing its type header or count rows."};
        }
        constexpr std::uint64_t pair_cells = 128U * 128U;
        constexpr std::uint64_t trigram_cells = pair_cells * 128U;
        const auto missing_cells = (pair_cells - begin_counts_.size()) + (pair_cells - end_counts_.size()) +
                                   (trigram_cells - trigram_counts_.size());
        if (missing_cells > std::numeric_limits<std::uint64_t>::max() - raw_total) {
            throw std::runtime_error{"ASCII string model smoothed count total overflowed."};
        }
        smoothed_total_count_ = raw_total + missing_cells;
    }

    /// Converts a model token into its ASCII code or one of Ghidra's boundary markers.
    /// @param token One table cell from an .sng row.
    /// @return ASCII value, beginning_marker, or ending_marker.
    /// @throws std::runtime_error For a token absent from the Ghidra model's ASCII vocabulary.
    [[nodiscard]] static int decode_symbol(std::string_view token) {
        if (token == "[^]") {
            return beginning_marker;
        }
        if (token == "[$]") {
            return ending_marker;
        }
        if (token == "[SP]") {
            return 32;
        }
        if (token == "[DEL]") {
            return 127;
        }
        for (std::size_t index = 0U; index < control_character_names_.size(); ++index) {
            if (token == control_character_names_[index]) {
                return static_cast<int>(index);
            }
        }
        if (token.size() == 1U && static_cast<unsigned char>(token.front()) < 128U) {
            return static_cast<unsigned char>(token.front());
        }
        throw std::runtime_error{"ASCII string model contains an unknown character token."};
    }

    /// Parses one positive decimal model count without locale-dependent conversion.
    /// @param text Count field from an .sng row.
    /// @return Nonnegative integer count.
    /// @throws std::runtime_error For malformed or out-of-range count text.
    [[nodiscard]] static std::uint64_t parse_count(std::string_view text) {
        std::uint64_t value{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (error != std::errc{} || end != text.data() + text.size()) {
            throw std::runtime_error{"ASCII string model contains an invalid count."};
        }
        return value;
    }

    /// Adds one model row while detecting invalid integer accumulation.
    /// @param counts Sparse map receiving the row's n-gram count.
    /// @param key Encoded two-character or three-character n-gram.
    /// @param count Count value from the model row.
    /// @throws std::runtime_error If duplicate model rows overflow their accumulated count.
    static void add_count(std::unordered_map<std::uint32_t, std::uint64_t>& counts, std::uint32_t key,
                          std::uint64_t count) {
        if (count == 0U) {
            // Java's zero-filled table treats an explicit zero row like every other missing n-gram cell.
            return;
        }
        auto& current = counts[key];
        if (count > std::numeric_limits<std::uint64_t>::max() - current) {
            throw std::runtime_error{"ASCII string model n-gram count overflowed."};
        }
        current += count;
    }

    /// Normalizes ASCII case and repeated boundary whitespace like StringAndScores.
    /// @param value Original candidate string from the memory scan.
    /// @return Trimmed candidate with Ghidra's optional lower-case conversion and whitespace collapsing.
    [[nodiscard]] std::string normalize(std::string_view value) const {
        std::string normalized{value};
        if (lowercase_model_) {
            for (char& character : normalized) {
                if (character >= 'A' && character <= 'Z') {
                    character = static_cast<char>(character - 'A' + 'a');
                }
            }
        }
        const auto is_trim_character = [](unsigned char character) { return character <= 0x20U; };
        std::size_t first = 0U;
        while (first < normalized.size() && is_trim_character(static_cast<unsigned char>(normalized[first]))) {
            ++first;
        }
        std::size_t last = normalized.size();
        while (last > first && is_trim_character(static_cast<unsigned char>(normalized[last - 1U]))) {
            --last;
        }
        std::string result;
        result.reserve(last - first);
        for (std::size_t index = first; index < last; ++index) {
            const char character = normalized[index];
            if (!result.empty() && ((character == ' ' && result.back() == ' ') ||
                                    (character == '\t' && result.back() == '\t'))) {
                continue;
            }
            result.push_back(character);
        }
        return result;
    }

    /// Reads a sparse probability and applies Ghidra's count-one smoothing for absent cells.
    /// @param counts Sparse model table for beginnings, endings, or interior trigrams.
    /// @param key Encoded n-gram whose smoothed logarithmic probability is needed.
    /// @return Base-10 logarithm of the model probability.
    [[nodiscard]] double log_probability(const std::unordered_map<std::uint32_t, std::uint64_t>& counts,
                                         std::uint32_t key) const {
        const auto iterator = counts.find(key);
        const std::uint64_t count = iterator == counts.end() ? 1U : iterator->second;
        return std::log10(static_cast<double>(count) / static_cast<double>(smoothed_total_count_));
    }

    /// Encodes two ASCII values into one stable sparse table key.
    /// @param first First ASCII code in the n-gram.
    /// @param second Second ASCII code in the n-gram.
    /// @return Unique key in the 128-by-128 pair table.
    [[nodiscard]] static constexpr std::uint32_t pair_key(std::uint8_t first, std::uint8_t second) noexcept {
        return static_cast<std::uint32_t>(first) * 128U + second;
    }

    /// Encodes three ASCII values into one stable sparse table key.
    /// @param first First ASCII code in the n-gram.
    /// @param second Second ASCII code in the n-gram.
    /// @param third Third ASCII code in the n-gram.
    /// @return Unique key in the 128-by-128-by-128 trigram table.
    [[nodiscard]] static constexpr std::uint32_t trigram_key(std::uint8_t first, std::uint8_t second,
                                                             std::uint8_t third) noexcept {
        return pair_key(first, second) * 128U + third;
    }

    /// Token values that Ghidra maps to ASCII control codes zero through unit separator.
    inline static constexpr std::array<std::string_view, 32> control_character_names_{
        "[NUL]", "[SOH]", "[STX]", "[ETX]", "[EOT]", "[ENQ]", "[ACK]", "[BEL]",
        "[BS]",  "[HT]",  "[LF]",  "[VT]",  "[FF]",  "[CR]",  "[SO]",  "[SI]",
        "[DLE]", "[DC1]", "[DC2]", "[DC3]", "[DC4]", "[NAK]", "[SYN]", "[ETB]",
        "[CAN]", "[EM]",  "[SUB]", "[ESC]", "[FS]",  "[GS]",  "[RS]",  "[US]",
    };
    /// Sentinel returned by decode_symbol for Ghidra's beginning-of-string marker.
    static constexpr int beginning_marker = -1;
    /// Sentinel returned by decode_symbol for Ghidra's end-of-string marker.
    static constexpr int ending_marker = -2;
};

} // namespace recode::analyzer
