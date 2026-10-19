/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve original analyzer registration state, default callbacks,
// and the per-location check/analyze/merge/cancellation sequence. Concurrent queue
// behavior is delegated to its own translated dependency, never an old analyzer.
export module analyzers_new.analyzer:AbstractAnalyzer;
import std;
export import :Analyzer;
import analyzers_new.JavaHashSet;
import analyzers_new.concurrent;

export namespace ghidra::app::services {
using ghidra::program::model::address::AddressPtr;
using ghidra::program::model::address::AddressSet;
using ghidra::program::model::address::AddressSetView;

/// Original reusable base; stores registration state, never discovered entities.
class AbstractAnalyzer : public Analyzer {
    /// Immutable original display name.
    const std::string name;
    /// Immutable event subscription category.
    const AnalyzerType type;
    /// Nullable description; getDescription owns the source fallback.
    const std::optional<std::string> description;
    /// Disabled until a concrete constructor changes the default.
    bool defaultEnablement = false;
    /// Original one-shot support state, initially false.
    bool supportsOneTimeAnalysis_ = false;
    /// Original experimental state, initially false.
    bool isPrototype_ = false;
    /// Copied handles retain singleton identity.
    AnalysisPriority priority = AnalysisPriority::LOW_PRIORITY;
protected:
    /// Shared empty result of the original AddressSetViewAdapter; callers must not mutate it.
    inline static const std::shared_ptr<AddressSetView> EMPTY_ADDRESS_SET = std::make_shared<AddressSet>();
    /// Retain registration. @param name Display name. @param description Nullable explanation. @param type Event category.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    AbstractAnalyzer(std::string name, std::optional<std::string> description, AnalyzerType type)
        : name(std::move(name)), type(type), description(std::move(description)) {}
    /// Set exact priority identity. @param priority Singleton or new priority handle.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    void setPriority(AnalysisPriority priority) { this->priority = std::move(priority); }
    /// Set default enablement. @param b New constructor-level default.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    void setDefaultEnablement(bool b) { defaultEnablement = b; }
    /// Enable one-shot support.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    void setSupportsOneTimeAnalysis() { supportsOneTimeAnalysis_ = true; }
    /// Set one-shot support. @param supportsOneTimeAnalysis New support flag.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    void setSupportsOneTimeAnalysis(bool supportsOneTimeAnalysis) { supportsOneTimeAnalysis_ = supportsOneTimeAnalysis; }
    /// Mark experimental registration.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    void setPrototype() { isPrototype_ = true; }
    /// Run independent entries through the original queue. @param program Target retained until completion.
    /// @param locations Java hash-set traversal. @param restrictedSet Nullable flow restriction.
    /// @param maxThreads Requested concurrency. @param monitor Borrowed aggregate monitor.
    /// @return Union of visited addresses; initial cancellation and worker errors propagate.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    std::shared_ptr<AddressSetView> runParallelAddressAnalysis(Program& program,
            const ghidra::util::datastruct::JavaHashSet<AddressPtr>& locations,
            const AddressSetView* restrictedSet, int maxThreads, TaskMonitor& monitor) {
        using namespace generic::concurrent;
        monitor.checkCancelled();
        auto analyzedSet = std::make_shared<AddressSet>();
        if (locations.isEmpty()) return analyzedSet;
        auto pool = getSharedAnalsysThreadPool();
        monitor.setMaximum(locations.size());
        auto analyzedLock = std::make_shared<std::recursive_mutex>();
        QCallback<AddressPtr, std::shared_ptr<AddressSetView>> callback =
            [this, &program, restrictedSet, analyzedSet, analyzedLock](AddressPtr loc, TaskMonitor& taskMonitor) {
                {
                    std::lock_guard lock(*analyzedLock);
                    if (analyzedSet->contains(loc)) {
                        taskMonitor.incrementProgress(1);
                        return EMPTY_ADDRESS_SET;
                    }
                }
                try {
                    auto result = analyzeLocation(program, loc, restrictedSet, taskMonitor);
                    {
                        std::lock_guard lock(*analyzedLock);
                        analyzedSet->add(result.get());
                    }
                    taskMonitor.incrementProgress(1);
                    return result;
                } catch (const ghidra::util::exception::CancelledException&) {
                    // This callback alone deliberately converts cancellation into Java null.
                    return std::shared_ptr<AddressSetView>{};
                }
            };
        if (maxThreads > pool->getMaxThreadCount()) maxThreads = pool->getMaxThreadCount();
        if (maxThreads < 1) maxThreads = 1;
        auto queue = ConcurrentQBuilder<AddressPtr, std::shared_ptr<AddressSetView>>()
            .setThreadPool(pool).setMaxInProgress(maxThreads).setMonitor(monitor).build(std::move(callback));
        queue->add(locations);
        queue->waitUntilDone();
        return analyzedSet;
    }
public:
    /// @return Immutable original display name.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    std::string getName() const final { return name; }
    /// @return Immutable original event category.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    AnalyzerType getAnalysisType() const final { return type; }
    /// Read enablement. @param program Unused by the source base. @return Constructor-supplied default.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    bool getDefaultEnablement(Program& program) override { return defaultEnablement; }
    /// @return Current one-shot support flag.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    bool supportsOneTimeAnalysis() const final { return supportsOneTimeAnalysis_; }
    /// @return Original description or exactly "No Description" for null.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    std::string getDescription() const final { return description.value_or("No Description"); }
    /// @return Copied priority handle retaining Java object identity.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    AnalysisPriority getPriority() const final { return priority; }
    /// Original base removal does no work. @param program Unused target. @param set Unused addresses.
    /// @param monitor Unused monitor. @param log Unused message log. @return False, exactly as in source.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    bool removed(Program& program, const AddressSetView& set, TaskMonitor& monitor, MessageLog& log) override { return false; }
    /// Original base accepts all programs. @param program Unused target. @return True.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    bool canAnalyze(Program& program) override { return true; }
    /// Source base stores no options. @param options Unused subgroup. @param program Unused target.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    void optionsChanged(Options& options, Program& program) override {}
    /// Source base has no session resources. @param program Original unused target.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    void analysisEnded(Program& program) override {}
    /// @return Original prototype flag.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    bool isPrototype() const final { return isPrototype_; }
    /// Source base registers nothing. @param options Unused subgroup. @param program Unused target.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    void registerOptions(Options& options, Program& program) override {}
    /// Source base returns the shared empty view. @param program Unused target. @param start Unused entry.
    /// @param set Unused nullable restriction. @param monitor Unused monitor. @return Shared empty view.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java
    virtual std::shared_ptr<AddressSetView> analyzeLocation(Program& program, AddressPtr start,
            const AddressSetView* set, TaskMonitor& monitor) { return EMPTY_ADDRESS_SET; }
};
}
