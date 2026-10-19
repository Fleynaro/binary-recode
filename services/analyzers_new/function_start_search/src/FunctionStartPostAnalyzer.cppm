/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0.
 */
// Module purpose: retain the instruction-event pattern companion that revisits
// predecessor-sensitive matches after code becomes defined. Its enablement is
// based on parsed pattern constraints rather than an unconditional native pass.
export module analyzers_new.FunctionStartPostAnalyzer;
import std;
import analyzers_new.model;
import analyzers_new.FunctionStartAnalyzer;
import analyzers_new.AnalysisPriority;
import analyzers_new.AnalyzerType;

export namespace ghidra::app::analyzers {
/// Original After Code registration of FunctionStartAnalyzer.
/// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartPostAnalyzer.java
class FunctionStartPostAnalyzer : public FunctionStartAnalyzer {
protected:
    /// Original protected compatibility title.
    static constexpr std::string_view FUNCTION_START_POST_SEARCH = "Function Start Post Search";
public:
    /// Register the instruction-triggered phase two priority steps before data-type propagation.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartPostAnalyzer.java
    FunctionStartPostAnalyzer() : FunctionStartAnalyzer(std::string(NAME) + " After Code", ghidra::app::services::AnalyzerType::INSTRUCTION_ANALYZER) {
        setSupportsOneTimeAnalysis(false);
        setPriority(ghidra::app::services::AnalysisPriority::DATA_TYPE_PROPOGATION.before().before());
    }

    /// Parse/caches patterns only when they contain a code or data predecessor constraint.
    /// @param program Program used by the original pattern decision tree.
    /// @return True when the original companion enablement predicate passes.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartPostAnalyzer.java
    bool canAnalyze(ghidra::program::model::listing::Program& program) override {
        if (!FunctionStartAnalyzer::canAnalyze(program)) return false;
        auto localSearcher = initialize(program);
        if (!localSearcher) return false;
        if (hasCodeConstraints || hasDataConstraints) {
            patternSearcher = localSearcher;
            return true;
        }
        return false;
    }
};
}
