/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: provide the small Base AnalyzerAdapter contract needed by
// Function Start's deferred one-shot analyzer. The headless scheduler invokes
// one-shot callbacks directly, so the non-null C++ analyzer-type requirement is
// satisfied with an inert data category without registering or routing events.
export module analyzers_new.AnalyzerAdapter;
import std;
import analyzers_new.analyzer;

export namespace ghidra::app::services {
/// Original adapter defaults for analyzers created only for one-shot invocation.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalyzerAdapter.java
class AnalyzerAdapter : public AbstractAnalyzer {
public:
    /// Preserve the source declaration as a non-instantiable adapter base.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalyzerAdapter.java
    virtual ~AnalyzerAdapter() = 0;

    /// Retain the source name and priority while leaving description/defaults unset.
    /// @param name Synthetic analyzer name used by the one-time task label and options path.
    /// @param priority Queue priority retained with its original shared identity.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalyzerAdapter.java
    AnalyzerAdapter(std::string name, AnalysisPriority priority)
        : AbstractAnalyzer(std::move(name), std::nullopt, AnalyzerType::DATA_ANALYZER) {
        // The source passes null for AnalyzerType; this type is inert because one-shot tasks bypass event routing.
        setPriority(std::move(priority));
    }

    /// Preserve the adapter's no-op result for unhandled addition callbacks.
    /// @param program Target model, unused by the base adapter.
    /// @param set Input addresses, unused by the base adapter.
    /// @param monitor Cancellation/progress handle, unused by the base adapter.
    /// @param log Diagnostics sink, unused by the base adapter.
    /// @return False, matching the Java adapter implementation.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalyzerAdapter.java
    bool added(ghidra::program::model::listing::Program& program,
        const ghidra::program::model::address::AddressSetView& set,
        ghidra::util::task::TaskMonitor& monitor,
        ghidra::app::util::importer::MessageLog& log) override {
        static_cast<void>(program);
        static_cast<void>(set);
        static_cast<void>(monitor);
        static_cast<void>(log);
        return false;
    }

    /// Keep synthetic one-shot adapters disabled as ordinary registered analyzers.
    /// @param program Program metadata, unused by the adapter.
    /// @return False; scheduleOneTimeAnalysis bypasses this enablement check.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalyzerAdapter.java
    bool getDefaultEnablement(ghidra::program::model::listing::Program& program) override {
        static_cast<void>(program);
        return false;
    }
};

/// Define the pure destructor so concrete delayed analyzers can destroy the base normally.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalyzerAdapter.java (abstract class lifetime)
inline AnalyzerAdapter::~AnalyzerAdapter() = default;
}
