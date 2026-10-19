/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0.
 */
// Module purpose: retain the function-event companion which rechecks only marks
// carrying a pre-function-match breadcrumb. It parses/caches pattern constraints
// independently and enables itself only when existing-function prerequisites occur.
export module analyzers_new.FunctionStartFuncAnalyzer;
import std;
import analyzers_new.model;
import analyzers_new.FunctionStartAnalyzer;
import analyzers_new.AnalysisPriority;
import analyzers_new.AnalyzerType;
import analyzers_new.task;
import analyzers_new.MessageLog;

export namespace ghidra::app::analyzers {
/// Function-triggered prerequisite recheck sharing the normal pattern analyzer's name.
/// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartFuncAnalyzer.java
class FunctionStartFuncAnalyzer : public FunctionStartAnalyzer {
protected:
    /// Original unused protected title, preserved for subclass compatibility.
    static constexpr std::string_view FUNCTION_START_POST_SEARCH = "Function Start Post Search";
public:
    /// Register two priority steps before function analysis and disable direct one-shot selection.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartFuncAnalyzer.java
    FunctionStartFuncAnalyzer() : FunctionStartAnalyzer(std::string(NAME), ghidra::app::services::AnalyzerType::FUNCTION_ANALYZER) {
        setSupportsOneTimeAnalysis(false);
        setPriority(ghidra::app::services::AnalysisPriority::FUNCTION_ANALYSIS.before().before());
    }

    /// Restrict new functions to previously deferred pattern marks before inherited matching.
    /// @param program Program owning the pre-match property map.
    /// @param set Newly defined function addresses.
    /// @param monitor Inherited search monitor.
    /// @param log Inherited analysis message log.
    /// @return True for an empty restriction, otherwise the inherited analyzer result.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartFuncAnalyzer.java
    bool added(ghidra::program::model::listing::Program& program,
        ghidra::program::model::address::AddressSetView const& set, ghidra::util::task::TaskMonitor& monitor,
        ghidra::app::util::importer::MessageLog& log) override {
        auto potentialPreMatches = getOrCreatePotentialMatchPropertyMap(program)->getAddressSet();
        auto restrictedSet = set.intersect(potentialPreMatches);
        if (restrictedSet.isEmpty()) {
            return true;
        }
        return FunctionStartAnalyzer::added(program, restrictedSet, monitor, log);
    }

    /// Enable only if applicable parsed patterns contain an existing-function prerequisite.
    /// @param program Program used by inherited constraint-file selection.
    /// @return True when such a prerequisite exists and a searcher was initialized/cached.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartFuncAnalyzer.java
    bool canAnalyze(ghidra::program::model::listing::Program& program) override {
        if (!FunctionStartAnalyzer::canAnalyze(program)) return false;
        auto localSearcher = initialize(program);
        if (!localSearcher) return false;
        if (hasFunctionStartConstraints) {
            patternSearcher = localSearcher;
            return true;
        }
        return false;
    }
};
}
