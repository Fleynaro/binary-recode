/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * See http://www.apache.org/licenses/LICENSE-2.0.
 */
// Module purpose: load Ghidra .sng trigram count resources, apply the original
// add-one smoothing and log10 scoring, and retain process-level model cache state.
// This is the analyzer's real acceptance model; a missing/invalid resource is an
// I/O failure, never a permissive score fallback.
export module analyzers_new.NGramUtils;
import std;
import analyzers_new.StringAndScores;
import analyzers_new.IOException;

export namespace ghidra::app::plugin::core::string {
// The module import preserves the Java package namespace instead of injecting its names.
using java::io::IOException;

/// Shared original .sng model loader and trigram scorer.
class NGramUtils final {
    /// Model dimensions and file grammar retained from the Java implementation.
    static constexpr std::int32_t ASCII_CHAR_COUNT = 128;
    /// Source bad score assigned to inputs too short for trigram calculation.
    static constexpr double BAD_LOG_VALUE = -20.0;
    /// Fixed upper score threshold for normalized strings over one hundred chars.
    static constexpr double MAX_NG_THRESHOLD = -6.3;
    /// Exact source thresholds indexed by normalized scored-string length.
    inline static constexpr std::array<double, 101> NG_THRESHOLDS = {
        10.0,10.0,10.0,10.0,-2.71,-3.26,-3.52,-3.84,-4.23,-4.49,
        -4.55,-4.74,-4.88,-5.03,-5.06,-5.2,-5.24,-5.29,-5.29,-5.42,
        -5.51,-5.52,-5.53,-5.6,-5.6,-5.62,-5.7,-5.7,-5.78,-5.79,
        -5.81,-5.81,-5.84,-5.85,-5.86,-5.88,-5.92,-5.92,-5.93,-5.95,
        -5.99,-6.0,-6.0,-6.0,-6.02,-6.02,-6.02,-6.05,-6.06,-6.07,
        -6.08,-6.1,-6.12,-6.12,-6.13,-6.13,-6.13,-6.13,-6.13,-6.13,
        -6.13,-6.15,-6.15,-6.16,-6.16,-6.16,-6.17,-6.19,-6.19,-6.21,
        -6.21,-6.21,-6.21,-6.21,-6.21,-6.25,-6.25,-6.25,-6.25,-6.25,
        -6.25,-6.25,-6.26,-6.26,-6.26,-6.26,-6.26,-6.26,-6.26,-6.26,
        -6.26,-6.29,-6.29,-6.3,-6.3,-6.3,-6.3,-6.3,-6.3,-6.3,-6.3
    };
    /// Boundary trigram log probabilities for start/end of a string.
    inline static std::vector<double> beginLogTrigrams_;
    /// Boundary trigram log probabilities for end of a string.
    inline static std::vector<double> endLogTrigrams_;
    /// Interior trigram log probabilities flattened in [first][second][third] order.
    inline static std::vector<double> logTrigrams_;
    /// Model filename from the last successful source session.
    inline static std::string lastLoadedTrigramModel_;
    /// Actual resolved resource path from the last successful file load.
    inline static std::string lastLoadedTrigramModelPath_;
    /// Source model-type header, used to select lowercase normalization.
    inline static std::string modelType_;
    /// First-session initialization guard for the source minimum-length table.
    inline static bool initializationsDone_ = false;
    /// Source minimum threshold length, initialized from the threshold table once.
    inline static std::int32_t minimumStringLength_ = 3;

    /// Preserve Java int addition wrap while ingesting model frequency counts.
    /// @param left Previously accumulated signed count.
    /// @param right New signed count.
    /// @return Low signed 32 bits of the source Java addition.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/NGramUtils.java (int count accumulation)
    static std::int32_t addCount(std::int32_t left, std::int32_t right) {
        return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(left) + static_cast<std::uint32_t>(right));
    }

    /// Parse Java Integer.parseInt-compatible decimal data with complete consumption.
    /// @param text Nonempty signed decimal field.
    /// @return Parsed signed Java int.
    /// @throws IOException When any character is not part of the decimal integer.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/NGramUtils.java (Integer.parseInt)
    static std::int32_t parseInt(std::string_view text) {
        std::int32_t value{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (text.empty() || error != std::errc{} || end != text.data() + text.size())
            throw IOException("Can not parse integer field in string model file");
        return value;
    }

    /// Translate model control-code names and ordinary one-byte characters to ASCII indices.
    /// @param token One model character field, or the start/end marker.
    /// @return ASCII table index, `[^]`, or `[$]` unchanged.
    /// @throws IOException When the token is not an ASCII character or source marker.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/NGramUtils.java
    static std::string convertToAsciiNumber(std::string_view token) {
        static const std::unordered_map<std::string_view, std::int32_t> controlCodes = {
            {"[NUL]",0},{"[SOH]",1},{"[STX]",2},{"[ETX]",3},{"[EOT]",4},{"[ENQ]",5},
            {"[ACK]",6},{"[BEL]",7},{"[BS]",8},{"[HT]",9},{"[LF]",10},{"[VT]",11},
            {"[FF]",12},{"[CR]",13},{"[SO]",14},{"[SI]",15},{"[DLE]",16},{"[DC1]",17},
            {"[DC2]",18},{"[DC3]",19},{"[DC4]",20},{"[NAK]",21},{"[SYN]",22},{"[ETB]",23},
            {"[CAN]",24},{"[EM]",25},{"[SUB]",26},{"[ESC]",27},{"[FS]",28},{"[GS]",29},
            {"[RS]",30},{"[US]",31},{"[SP]",32},{"[DEL]",127}
        };
        if (token == "[^]" || token == "[$]") return std::string(token);
        if (auto found = controlCodes.find(token); found != controlCodes.end())
            return std::to_string(found->second);
        if (token.size() == 1 && static_cast<unsigned char>(token.front()) < ASCII_CHAR_COUNT)
            return std::to_string(static_cast<unsigned char>(token.front()));
        throw IOException("Can not parse a character in string model file (expected ASCII)");
    }

    /// Resolve a requested source resource name to the installed Ghidra string model.
    /// @param modelName Configured .sng filename or explicit filesystem path.
    /// @return First existing candidate in explicit, working-directory, or install-tree order.
    /// @throws IOException When no requested resource exists.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/NGramUtils.java (Application.findFilesByExtensionInApplication)
    static std::filesystem::path resolveModelPath(const std::string& modelName) {
        std::vector<std::filesystem::path> candidates;
        const std::filesystem::path requested(modelName);
        if (requested.is_absolute() || requested.has_parent_path()) candidates.push_back(requested);
        else {
            candidates.push_back(std::filesystem::current_path() / requested);
            if (const char* install = std::getenv("GHIDRA_INSTALL_DIR"); install != nullptr && *install != '\0')
                candidates.push_back(std::filesystem::path(install) / "Ghidra" / "Features" / "Base" / "data" / "stringngrams" / requested);
        }
        for (const auto& path : candidates) {
            std::error_code error;
            if (std::filesystem::is_regular_file(path, error) && !error) return path;
        }
        throw IOException("Was not able to load the strings model file (" + modelName + ")");
    }

    /// Smooth all absent source trigrams and convert their frequencies to log10 probabilities.
    /// @param begin Counts indexed by the second and third source characters.
    /// @param end Counts indexed by the first and second source characters.
    /// @param interior Counts indexed by each three-character tuple.
    /// @param totalTrigrams Number of observed counts before add-one smoothing.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/NGramUtils.java
    static void smoothCountsAndCalculateLogProbs(const std::vector<std::int32_t>& begin,
        const std::vector<std::int32_t>& end, const std::vector<std::int32_t>& interior,
        std::int64_t totalTrigrams) {
        auto smooth = [&totalTrigrams](std::int32_t count) {
            if (count == 0) ++totalTrigrams;
            return count == 0 ? 1 : count;
        };
        beginLogTrigrams_.resize(ASCII_CHAR_COUNT * ASCII_CHAR_COUNT);
        endLogTrigrams_.resize(ASCII_CHAR_COUNT * ASCII_CHAR_COUNT);
        logTrigrams_.resize(ASCII_CHAR_COUNT * ASCII_CHAR_COUNT * ASCII_CHAR_COUNT);
        std::vector<std::int32_t> smoothedBegin(begin.size()), smoothedEnd(end.size());
        std::vector<std::int32_t> smoothedInterior(interior.size());
        for (std::size_t i = 0; i < begin.size(); ++i) smoothedBegin[i] = smooth(begin[i]);
        for (std::size_t i = 0; i < end.size(); ++i) smoothedEnd[i] = smooth(end[i]);
        for (std::size_t i = 0; i < interior.size(); ++i) smoothedInterior[i] = smooth(interior[i]);
        for (std::size_t i = 0; i < smoothedBegin.size(); ++i)
            beginLogTrigrams_[i] = std::log10(static_cast<double>(smoothedBegin[i]) / static_cast<double>(totalTrigrams));
        for (std::size_t i = 0; i < smoothedEnd.size(); ++i)
            endLogTrigrams_[i] = std::log10(static_cast<double>(smoothedEnd[i]) / static_cast<double>(totalTrigrams));
        for (std::size_t i = 0; i < smoothedInterior.size(); ++i)
            logTrigrams_[i] = std::log10(static_cast<double>(smoothedInterior[i]) / static_cast<double>(totalTrigrams));
    }

    /// Parse a .sng stream, preserve source markers, apply smoothing, and capture model type.
    /// @param input Open model stream positioned at its first line.
    /// @param filename Name included in source-compatible diagnostics.
    /// @throws IOException On malformed model grammar, invalid counts, or stream failure.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/NGramUtils.java
    static void ingestModel(std::istream& input, const std::string& filename) {
        const auto tableSize = static_cast<std::size_t>(ASCII_CHAR_COUNT);
        std::vector<std::int32_t> begin(tableSize * tableSize, 0);
        std::vector<std::int32_t> end(tableSize * tableSize, 0);
        std::vector<std::int32_t> interior(tableSize * tableSize * tableSize, 0);
        std::int64_t totalTrigrams = 0;
        std::string line;
        while (std::getline(input, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.starts_with("#")) {
                constexpr std::string_view header = "Model Type: ";
                const auto marker = line.find(header);
                if (marker != std::string::npos) modelType_ = line.substr(marker + header.size());
                continue;
            }
            const auto firstNonSpace = line.find_first_not_of(" \t\r\n\f\v");
            if (firstNonSpace == std::string::npos) continue;
            std::array<std::string_view, 4> fields{};
            std::size_t fieldCount = 0;
            std::size_t start = 0;
            while (true) {
                const auto tab = line.find('\t', start);
                if (fieldCount == fields.size())
                    throw IOException("In model file " + filename + ", this line should split into 4 parts: " + line);
                fields[fieldCount++] = std::string_view(line).substr(start,
                    tab == std::string::npos ? std::string::npos : tab - start);
                if (tab == std::string::npos) break;
                start = tab + 1;
            }
            if (fieldCount != 4)
                throw IOException("In model file " + filename + ", this line should split into 4 parts: " + line);
            const auto count = parseInt(fields[3]);
            const auto a = convertToAsciiNumber(fields[0]);
            const auto b = convertToAsciiNumber(fields[1]);
            const auto c = convertToAsciiNumber(fields[2]);
            auto indexOf = [](std::string_view text) {
                const auto index = parseInt(text);
                if (index < 0 || index >= ASCII_CHAR_COUNT)
                    throw IOException("String model character index is outside ASCII range");
                return static_cast<std::size_t>(index);
            };
            if (a == "[^]") {
                if (c != "[$]") begin[indexOf(b) * tableSize + indexOf(c)] = addCount(begin[indexOf(b) * tableSize + indexOf(c)], count);
            }
            else if (c == "[$]") {
                const auto slot = indexOf(a) * tableSize + indexOf(b);
                end[slot] = addCount(end[slot], count);
            }
            else {
                const auto slot = (indexOf(a) * tableSize + indexOf(b)) * tableSize + indexOf(c);
                interior[slot] = addCount(interior[slot], count);
            }
            totalTrigrams += count;
        }
        if (input.bad()) throw IOException("Error reading string model file " + filename);
        if (modelType_.empty()) throw IOException("Model file: " + filename + " does not contain the model type.");
        smoothCountsAndCalculateLogProbs(begin, end, interior, totalTrigrams);
    }

public:
    /// Start/reuse the configured source model session, loading only on name change or force.
    /// @param trigramFile Source .sng name or explicit path.
    /// @param forceReload Whether to bypass the original same-name cache.
    /// @throws IOException If the requested model cannot be opened or parsed.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/NGramUtils.java
    static void startNewSession(const std::string& trigramFile, bool forceReload) {
        if (!initializationsDone_) {
            for (std::size_t i = 0; i < NG_THRESHOLDS.size(); ++i) {
                if (NG_THRESHOLDS[i] < 0) {
                    minimumStringLength_ = static_cast<std::int32_t>(i);
                    break;
                }
            }
            initializationsDone_ = true;
        }
        if (!forceReload && lastLoadedTrigramModel_ == trigramFile) return;
        const auto path = resolveModelPath(trigramFile);
        std::ifstream input(path, std::ios::binary);
        if (!input) {
            lastLoadedTrigramModel_.clear();
            lastLoadedTrigramModelPath_.clear();
            throw IOException("Was not able to load the strings model file (" + trigramFile + ")");
        }
        ingestModel(input, path.filename().string());
        lastLoadedTrigramModel_ = trigramFile;
        lastLoadedTrigramModelPath_ = path.string();
    }

    /// Score one candidate and install the source threshold selected by normalized length.
    /// @param candidate Mutable text/score object populated by StringsAnalyzer.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/NGramUtils.java
    static void scoreString(StringAndScores& candidate) {
        const auto& codes = candidate.getAsciiCodes();
        double score = BAD_LOG_VALUE;
        if (codes.size() >= 3) {
            if (beginLogTrigrams_.empty()) throw std::logic_error("String model session has not been initialized");
            double likelihood = beginLogTrigrams_[static_cast<std::size_t>(codes[0] * ASCII_CHAR_COUNT + codes[1])];
            std::size_t index = 1;
            const auto maxNgram = codes.size() - 3;
            while (index <= maxNgram) {
                const auto slot = (static_cast<std::size_t>(codes[index]) * ASCII_CHAR_COUNT +
                    static_cast<std::size_t>(codes[index + 1])) * ASCII_CHAR_COUNT +
                    static_cast<std::size_t>(codes[index + 2]);
                likelihood += logTrigrams_[slot];
                ++index;
            }
            likelihood += endLogTrigrams_[static_cast<std::size_t>(codes[index] * ASCII_CHAR_COUNT + codes[index + 1])];
            score = likelihood / static_cast<double>(codes.size());
        }
        candidate.setNgramScore(score);
        const auto length = candidate.getScoredStringLength();
        candidate.setScoreThreshold(length >= static_cast<std::int32_t>(NG_THRESHOLDS.size())
            ? MAX_NG_THRESHOLD : NG_THRESHOLDS[static_cast<std::size_t>(length)]);
    }

    /// Preserve the class-initialization minimum queried by StringsAnalyzer.
    /// @return Source minimum discovered from the threshold table.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/NGramUtils.java
    static std::int32_t getMinimumStringLength() { return minimumStringLength_; }

    /// Test source model type using locale-independent ASCII case folding.
    /// @return True only for a case-insensitive `lowercase` model declaration.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/NGramUtils.java
    static bool isLowerCaseModel() {
        std::string folded = modelType_;
        for (char& c : folded) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + ('a' - 'A'));
        return folded == "lowercase";
    }

    /// Read the last successfully cached model option name.
    /// @return Configured source filename, or empty before a successful load.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/NGramUtils.java
    static const std::string& getLastLoadedTrigramModel() { return lastLoadedTrigramModel_; }

    /// Read the resolved path of the last successful model resource.
    /// @return Absolute or working-directory resource path, or empty before load.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/NGramUtils.java
    static const std::string& getLastLoadedTrigramModelPath() { return lastLoadedTrigramModelPath_; }
};
}
