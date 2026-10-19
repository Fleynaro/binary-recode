/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0.
 */
// Module purpose: retain the data-event pattern companion whose applicability
// depends specifically on parsed data constraints. It shares the underlying
// action semantics but remains a separate registration from After Code.
export module analyzers_new.FunctionStartDataPostAnalyzer;
import std;
import analyzers_new.model;
import analyzers_new.FunctionStartAnalyzer;
import analyzers_new.AnalysisPriority;
import analyzers_new.AnalyzerType;

export namespace ghidra::app::analyzers {
/// Original After Data registration of FunctionStartAnalyzer.
/// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartDataPostAnalyzer.java
class FunctionStartDataPostAnalyzer : public FunctionStartAnalyzer {
protected:
    /// Original protected compatibility title.
    static constexpr std::string_view FUNCTION_START_POST_SEARCH = "Function Start Post Search";
public:
    /// Register the data-triggered phase at the original data-type-propagation-before-before priority.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartDataPostAnalyzer.java
    FunctionStartDataPostAnalyzer() : FunctionStartAnalyzer(std::string(NAME) + " After Data", ghidra::app::services::AnalyzerType::DATA_ANALYZER) {
        setSupportsOneTimeAnalysis(false);
        setPriority(ghidra::app::services::AnalysisPriority::DATA_TYPE_PROPOGATION.before().before());
    }

    /// Cache applicable patterns only when a data constraint was parsed.
    /// @param program Program used by inherited pattern-file selection.
    /// @return True exactly for the original data-constraint companion gate.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartDataPostAnalyzer.java
    bool canAnalyze(ghidra::program::model::listing::Program& program) override {
        if (!FunctionStartAnalyzer::canAnalyze(program)) return false;
        auto localSearcher = initialize(program);
        if (!localSearcher) return false;
        if (hasDataConstraints) {
            patternSearcher = localSearcher;
            return true;
        }
        return false;
    }
};
}
