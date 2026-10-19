/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve the original analyzer extension contract independently
// of class discovery, persistence, and old analyzer adapters. Shared ownership
// retains Java-like analyzer identity across queued and one-shot invocations.
export module analyzers_new.analyzer:Analyzer;
import std;
export import analyzers_new.AnalysisPriority;
export import analyzers_new.AnalyzerType;
export import analyzers_new.model;
export import analyzers_new.task;
export import analyzers_new.MessageLog;
export import analyzers_new.HelpLocation;

export namespace ghidra::app::plugin::core::analysis {
/// Optional UI migration dependency; ordinary Analyzer.getOptionsUpdater returns null.
class AnalysisOptionsUpdater;
}
export namespace ghidra::app::services {
using ghidra::program::model::listing::Program;
using ghidra::program::model::address::AddressSetView;
using ghidra::framework::options::Options;
using ghidra::util::task::TaskMonitor;
using ghidra::app::util::importer::MessageLog;

/// Original callbacks; shared ownership spans queued and one-shot invocations.
class Analyzer : public std::enable_shared_from_this<Analyzer> {
public:
    /// Release concrete resources through scheduler-owned handles.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/Analyzer.java
    virtual ~Analyzer() = default;
    /// @return Original name used for options and priority tie ordering.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/Analyzer.java
    virtual std::string getName() const = 0;
    /// @return Original event category, distinct from display name.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/Analyzer.java
    virtual AnalyzerType getAnalysisType() const = 0;
    /// Decide enablement. @param program Target. @return Original program-specific default.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/Analyzer.java
    virtual bool getDefaultEnablement(Program& program) = 0;
    /// @return Whether direct one-shot invocation is supported.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/Analyzer.java
    virtual bool supportsOneTimeAnalysis() const = 0;
    /// @return Original registration description.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/Analyzer.java
    virtual std::string getDescription() const = 0;
    /// @return Identity-preserving immutable priority handle.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/Analyzer.java
    virtual AnalysisPriority getPriority() const = 0;
    /// Check applicability. @param program Target. @return Whether it can be analyzed.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/Analyzer.java
    virtual bool canAnalyze(Program& program) = 0;
    /// Analyze additions. @param program Mutable target. @param set Inclusive event set.
    /// @param monitor Borrowed monitor. @param log Borrowed message accumulator.
    /// @return Original callback result; CancelledException propagates.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/Analyzer.java
    virtual bool added(Program& program, const AddressSetView& set, TaskMonitor& monitor, MessageLog& log) = 0;
    /// Analyze removals. @param program Mutable target. @param set Removed event addresses.
    /// @param monitor Borrowed monitor. @param log Borrowed message accumulator. @return Original result.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/Analyzer.java
    virtual bool removed(Program& program, const AddressSetView& set, TaskMonitor& monitor, MessageLog& log) = 0;
    /// Register defaults. @param options Analyzer subgroup. @param program Associated target.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/Analyzer.java
    virtual void registerOptions(Options& options, Program& program) = 0;
    /// @return Null by source default; real migrations must supply a real updater.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/Analyzer.java
    virtual std::shared_ptr<ghidra::app::plugin::core::analysis::AnalysisOptionsUpdater> getOptionsUpdater() { return nullptr; }
    /// Apply options. @param options Analyzer subgroup. @param program Associated target.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/Analyzer.java
    virtual void optionsChanged(Options& options, Program& program) = 0;
    /// Release session state. @param program Target remains alive during notification.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/Analyzer.java
    virtual void analysisEnded(Program& program) = 0;
    /// @return Original experimental/prototype flag.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/Analyzer.java
    virtual bool isPrototype() const = 0;
};
}
