/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0.
 */
// Module purpose: preserve the separate pre-disassembly pattern registration and
// prepatternconstraints.xml tree cache. It retains all inherited pattern actions
// while selecting its own source constraint corpus and priority.
export module analyzers_new.FunctionStartPreFuncAnalyzer;
import std;
import analyzers_new.FunctionStartAnalyzer;
import analyzers_new.Patterns;
import analyzers_new.ProgramDecisionTree;
import analyzers_new.byte_patterns;
import analyzers_new.AnalysisPriority;
import analyzers_new.AnalyzerType;

export namespace ghidra::app::analyzers {
/// Original pre-function pattern analyzer, independent from the normal pattern-tree cache.
/// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartPreFuncAnalyzer.java
class FunctionStartPreFuncAnalyzer : public FunctionStartAnalyzer {
protected:
    /// Original displayed analyzer title.
    static constexpr std::string_view FUNCTION_START_PRE_SEARCH = "Function Start Pre Search";
private:
    /// Original pre-disassembly registration explanation.
    static constexpr std::string_view DESCRIPTION = "Search for architecture/compiler specific patterns that are better found before any code is disassembled, such as known patterns for ARM functions that handle switch tables and don't return.";
    /// Lazily initialized pre-pattern decision tree, retaining original field spelling.
    static inline std::shared_ptr<ghidra::util::constraint::ProgramDecisionTree> prePatternDecisitionTree;

    /// Load the pre-pattern constraint file once per process.
    /// @return Shared original decision tree.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartPreFuncAnalyzer.java
    static std::shared_ptr<ghidra::util::constraint::ProgramDecisionTree> initializePatternDecisionTree() {
        if (!prePatternDecisitionTree) {
            prePatternDecisitionTree = Patterns::getPatternDecisionTree("prepatternconstraints.xml");
        }
        return prePatternDecisitionTree;
    }
public:
    /// Select the pre-pattern tree instead of the ordinary FunctionStartAnalyzer tree.
    /// @return Shared pre-pattern decision tree.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartPreFuncAnalyzer.java
    std::shared_ptr<ghidra::util::constraint::ProgramDecisionTree> getPatternDecisionTree() override {
        return initializePatternDecisionTree();
    }

    /// Register at BLOCK_ANALYSIS.before() with original enablement/one-shot settings.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartPreFuncAnalyzer.java
    FunctionStartPreFuncAnalyzer()
        : FunctionStartAnalyzer(std::string(FUNCTION_START_PRE_SEARCH), std::string(DESCRIPTION), ghidra::app::services::AnalyzerType::BYTE_ANALYZER) {
        setPriority(ghidra::app::services::AnalysisPriority::BLOCK_ANALYSIS.before());
        setDefaultEnablement(true);
        setSupportsOneTimeAnalysis();
    }
};
}
