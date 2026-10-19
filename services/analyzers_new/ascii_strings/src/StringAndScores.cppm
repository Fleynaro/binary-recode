/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * See http://www.apache.org/licenses/LICENSE-2.0.
 */
// Module purpose: preserve the candidate text, lowercase-model normalization, ASCII
// score codes, n-gram result, and threshold state consumed by StringsAnalyzer.
export module analyzers_new.StringAndScores;
import std;

export namespace ghidra::app::plugin::core::string {

/// Candidate text plus the exact normalized integer sequence scored by NGramUtils.
class StringAndScores final {
    /// Original decoded contents retained for source equality and diagnostics.
    std::string originalString_;
    /// Case-adjusted and whitespace-normalized text sent to the language model.
    std::string scoredString_;
    /// ASCII code points corresponding one-for-one with scoredString_.
    std::vector<std::int32_t> asciiCodes_;
    /// Mean log10 probability assigned by the current trigram model.
    double ngramScore_ = -100.0;
    /// Per-length source acceptance threshold; default rejects unscored candidates.
    double scoreThreshold_ = 10.0;

    /// Convert source ASCII characters to the integer sequence used by Java scoring.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringAndScores.java
    void normalizeAndStoreAsciiCodes() {
        std::string normalized;
        normalized.reserve(scoredString_.size());
        for (unsigned char c : scoredString_) {
            if (c > 0x7f) {
                // The original replaces unexpected non-ASCII UTF-16 units with spaces.
                normalized.push_back(' ');
            }
            else normalized.push_back(static_cast<char>(c));
        }
        std::size_t first = 0;
        while (first < normalized.size() && static_cast<unsigned char>(normalized[first]) <= 0x20) ++first;
        std::size_t last = normalized.size();
        while (last > first && static_cast<unsigned char>(normalized[last - 1]) <= 0x20) --last;
        scoredString_.clear();
        scoredString_.reserve(last - first);
        bool inSpace = false;
        bool inTab = false;
        for (std::size_t i = first; i < last; ++i) {
            const char c = normalized[i];
            if (c == ' ') {
                if (!inSpace) scoredString_.push_back(c);
                inSpace = true;
                inTab = false;
            }
            else if (c == '\t') {
                if (!inTab) scoredString_.push_back(c);
                inTab = true;
                inSpace = false;
            }
            else {
                scoredString_.push_back(c);
                inSpace = false;
                inTab = false;
            }
        }
        asciiCodes_.reserve(scoredString_.size());
        for (unsigned char c : scoredString_) asciiCodes_.push_back(static_cast<std::int32_t>(c));
    }

public:
    /// Normalize candidate contents using the original StringAndScores construction path.
    /// @param value Original decoded candidate string.
    /// @param isLowerCaseModel Whether the model requires locale-independent ASCII lowercasing.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringAndScores.java
    StringAndScores(std::string value, bool isLowerCaseModel)
        : originalString_(std::move(value)), scoredString_(originalString_) {
        if (isLowerCaseModel) {
            for (char& c : scoredString_) {
                const auto u = static_cast<unsigned char>(c);
                if (u >= 'A' && u <= 'Z') c = static_cast<char>(u + ('a' - 'A'));
            }
        }
        normalizeAndStoreAsciiCodes();
    }

    /// Store the computed source average log probability.
    /// @param value Mean trigram score, or the source bad-string sentinel.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringAndScores.java
    void setNgramScore(double value) { ngramScore_ = value; }

    /// Store the source threshold selected by normalized string length.
    /// @param value Minimum strictly exceeded score.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringAndScores.java
    void setScoreThreshold(double value) { scoreThreshold_ = value; }

    /// Read unmodified candidate contents.
    /// @return Original string before lowercase/whitespace normalization.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringAndScores.java
    const std::string& getOriginalString() const { return originalString_; }

    /// Read the exact string presented to the language model.
    /// @return Lowercase/normalized score input.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringAndScores.java
    const std::string& getScoredString() const { return scoredString_; }

    /// Read the stored mean log probability.
    /// @return Current n-gram score.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringAndScores.java
    double getNgramScore() const { return ngramScore_; }

    /// Read the threshold for the normalized input length.
    /// @return Score threshold that must be strictly exceeded.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringAndScores.java
    double getScoreThreshold() const { return scoreThreshold_; }

    /// Read model input length after whitespace and non-ASCII normalization.
    /// @return Number of scored ASCII code units.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringAndScores.java
    std::int32_t getScoredStringLength() const { return static_cast<std::int32_t>(asciiCodes_.size()); }

    /// Expose model input codes without copying the candidate.
    /// @return Immutable ASCII code sequence.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringAndScores.java
    const std::vector<std::int32_t>& getAsciiCodes() const { return asciiCodes_; }

    /// Apply the original strict score comparison.
    /// @return True only when score is greater than, not equal to, its threshold.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringAndScores.java
    bool isScoreAboveThreshold() const { return ngramScore_ > scoreThreshold_; }
};
}
