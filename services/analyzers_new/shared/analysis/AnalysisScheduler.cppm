/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve one analyzer's accumulated add/remove event sets,
// default/override enablement and rescheduling-before-callback contract. The
// queue callback replaces only the Java manager reference, avoiding a C++ import cycle.
export module analyzers_new.AnalysisScheduler;
import std;
import analyzers_new.analyzer;
import analyzers_new.model;

export namespace ghidra::app::plugin::core::analysis {
using ghidra::app::services::Analyzer;
using ghidra::program::model::listing::Program;
using ghidra::program::model::address::AddressSet;
using ghidra::program::model::address::AddressSetView;
using ghidra::util::task::TaskMonitor;
using ghidra::app::util::importer::MessageLog;
using ghidra::framework::options::Options;

/// Per-registration event accumulator; manager owns its identity through queued callbacks.
class AnalysisScheduler {
    /// Borrowed program, alive until the manager and queue are destroyed.
    Program& program_;
    /// Original analyzer identity, retained across notifications and callbacks.
    std::shared_ptr<Analyzer> analyzer_;
    /// Pending removal events, independently accumulated from additions.
    AddressSet removeSet_;
    /// Pending addition events, reset before each callback to allow reentrant notifications.
    AddressSet addSet_;
    /// Program-specific default after PSPEC overrides.
    bool defaultEnablement_;
    /// Current profile enablement.
    bool enabled_;
    /// Whether one queue item already owns the current accumulated sets.
    bool scheduled_ = false;
    /// Synchronous native bridge to AutoAnalysisManager.schedule(AnalysisTask,priority).
    std::function<void()> enqueue_;
public:
    /// Bind source registration state to the headless queue.
    /// @param program Borrowed target. @param analyzer Retained registration.
    /// @param enqueue Callback scheduling this accumulator exactly once until dispatch.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisScheduler.java (<init>)
    AnalysisScheduler(Program& program, std::shared_ptr<Analyzer> analyzer, std::function<void()> enqueue)
        : program_(program), analyzer_(std::move(analyzer)), defaultEnablement_(false), enabled_(false),
          enqueue_(std::move(enqueue)) {
        if (!analyzer_ || analyzer_->getName().find('.') != std::string::npos)
            throw std::invalid_argument("Analyzer name must be non-null and contain no period");
        defaultEnablement_ = analyzer_->getDefaultEnablement(program_);
        auto& language = program_.getLanguage();
        const auto override = language.getProperty("Analyzers." + analyzer_->getName());
        if (override) defaultEnablement_ = language.getPropertyAsBoolean("Analyzers." + analyzer_->getName(), defaultEnablement_);
        else if (language.getProperty("DisableAllAnalyzers")) defaultEnablement_ = false;
        enabled_ = defaultEnablement_;
    }
    /// Queue nonempty pending sets only once, preserving notifications received during execution.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisScheduler.java (schedule)
    void schedule() {
        if (!scheduled_ && (!addSet_.isEmpty() || !removeSet_.isEmpty())) {
            enqueue_();
            scheduled_ = true;
        }
    }
    /// Union addition events and schedule only enabled registrations.
    /// @param set Source event range union; caller retains its own set.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisScheduler.java (added)
    void added(const AddressSetView& set) { if (enabled_) { addSet_.add(set); schedule(); } }
    /// Union removal events independently of pending additions.
    /// @param set Source removal range union.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisScheduler.java (removed)
    void removed(const AddressSetView& set) { if (enabled_) { removeSet_.add(set); schedule(); } }
    /// Register source defaults without replacing stored profile values.
    /// @param options Global analysis option collection containing analyzer subgroups.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisScheduler.java (registerOptions)
    void registerOptions(Options& options) {
        options.registerOption(analyzer_->getName(), defaultEnablement_, std::nullopt, analyzer_->getDescription());
        analyzer_->registerOptions(options.getOptions(analyzer_->getName()), program_);
    }
    /// Apply effective enablement and analyzer-specific settings.
    /// @param options Global analysis options; subgroup is selected by display name.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisScheduler.java (optionsChanged)
    void optionsChanged(Options& options) {
        enabled_ = options.getBoolean(analyzer_->getName(), defaultEnablement_);
        analyzer_->optionsChanged(options.getOptions(analyzer_->getName()), program_);
    }
    /// Consume both pending sets before callbacks so callback mutations schedule a new task.
    /// @param monitor Borrowed cancellation/progress monitor. @param log Shared analyzer diagnostics.
    /// @return OR of nonempty add/remove callbacks; cancellation propagates to the queue.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisScheduler.java (runAnalyzer)
    bool runAnalyzer(TaskMonitor& monitor, MessageLog& log) {
        AddressSet additions = std::move(addSet_);
        AddressSet removals = std::move(removeSet_);
        addSet_ = AddressSet{}; removeSet_ = AddressSet{}; scheduled_ = false;
        monitor.setMessage(analyzer_->getName()); monitor.setProgress(0);
        bool result = false;
        if (!additions.isEmpty()) result |= analyzer_->added(program_, additions, monitor, log);
        if (!removals.isEmpty()) result |= analyzer_->removed(program_, removals, monitor, log);
        return result;
    }
    /// Discard accumulated events on cancellation/disposal.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisScheduler.java (runCanceled)
    void runCanceled() { addSet_ = AddressSet{}; removeSet_ = AddressSet{}; scheduled_ = false; }
    /// Expose retained registration for type routing and session-end callbacks.
    /// @return Analyzer shared owner.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisScheduler.java (getAnalyzer)
    std::shared_ptr<Analyzer> getAnalyzer() const { return analyzer_; }
    /// Read current source numeric priority.
    /// @return Smaller values run earlier.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisScheduler.java (getPriority)
    int getPriority() const { return analyzer_->getPriority().priority(); }
    /// Read stable display identity for task ordering.
    /// @return Original analyzer name.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisScheduler.java (getName)
    std::string getName() const { return analyzer_->getName(); }
};
}
