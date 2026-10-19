/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: execute the selected translated analyzer registrations in a
// headless priority/FIFO queue with accumulated category events and real deferred
// disassembly/function commands. UI tool, persistence and worker dialogs are not
// reproduced; callbacks run synchronously and all queued work must drain before completion.
export module analyzers_new.analysis;
import std;
import analyzers_new.model;
import analyzers_new.analyzer;
import analyzers_new.command;
import analyzers_new.concurrent;
import analyzers_new.PriorityQueue;
import analyzers_new.AnalysisScheduler;
import analyzers_new.CreateFunctionCmd;
import analyzers_new.DisassembleCommand;
import recode.observability.telemetry;

export namespace ghidra::app::plugin::core::analysis {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using ghidra::app::services::Analyzer;
using ghidra::app::services::AnalyzerType;
using ghidra::app::services::AnalysisPriority;
using ghidra::app::util::importer::MessageLog;
using ghidra::util::task::TaskMonitor;
using ghidra::framework::cmd::BackgroundCommand;
using ghidra::framework::model::DomainObjectListener;
using ghidra::framework::model::DomainObjectChangedEvent;

/// Program-scoped headless scheduler; registry retains it until explicit disposal.
class AutoAnalysisManager final : public DomainObjectListener, public std::enable_shared_from_this<AutoAnalysisManager> {
    /// One queue item, preserving FIFO identity independent of analyzer-name task-list sorting.
    struct Task {
        /// Stable command/registration diagnostic name.
        std::string name;
        /// Callback invoked once after queue removal.
        std::function<bool(TaskMonitor&)> apply;
        /// Original command disposal callback used when cancellation clears the queue.
        std::function<void()> dispose;
    };
    /// Borrowed Program; disposed before its destruction.
    Program& program_;
    /// Program-to-manager identity registry replacing Java's Program property/service lookup.
    inline static std::unordered_map<Program*, std::shared_ptr<AutoAnalysisManager>> managers_;
    /// Priority buckets retain enqueue order.
    ghidra::util::datastruct::PriorityQueue<std::shared_ptr<Task>> queue_;
    /// Sorted scheduler registrations; insertion tie handling mirrors Java binarySearch.
    std::vector<std::shared_ptr<AnalysisScheduler>> registrations_;
    /// Source diagnostics shared by all registrations and one-shot commands.
    MessageLog log_;
    /// Accumulated per-analysis protected code locations.
    AddressSet protected_;
    /// One-shot analyzers notified of session completion after all work drains.
    std::vector<std::shared_ptr<Analyzer>> oneShot_;
    /// Monotonic invocation count for bounded summary/progress evidence.
    std::uint64_t invocations_ = 0;
    /// Actual dispatched task names/counts, independent of configured registrations.
    std::map<std::string, std::uint64_t, std::less<>> invocationCounts_;
    /// Prevent recursive whole-queue entry from user/CLI callers.
    bool running_ = false;
    /// Explicit lifecycle flag guards stale registry use.
    bool disposed_ = false;

    /// Bind a manager without registering incomplete analyzer lists from its constructor.
    /// @param program Borrowed target whose lifetime surrounds this manager.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (<init>)
    explicit AutoAnalysisManager(Program& program) : program_(program) {}
    /// Notify one category in source task-list priority/name order.
    /// @param type Original category. @param set Inclusive affected range union. @param removed Removal/addition selector.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisTaskList.java (notifyAdded/notifyRemoved)
    void notify(const AnalyzerType& type, const AddressSetView& set, bool removed = false) {
        if (disposed_ || set.isEmpty()) return;
        for (const auto& registration : registrations_) {
            if (registration->getAnalyzer()->getAnalysisType() == type) {
                if (removed) registration->removed(set); else registration->added(set);
            }
        }
    }
public:
    /// Release queued work; callers must dispose before the borrowed Program is destroyed.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (native lifetime mapping)
    ~AutoAnalysisManager() override = default;
    /// Resolve one manager identity per Program and subscribe its source domain listener.
    /// @param program Active target. @return Registry-retained manager reference.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (getAnalysisManager)
    static AutoAnalysisManager& getAnalysisManager(Program& program) {
        if (auto found = managers_.find(&program); found != managers_.end()) return *found->second;
        auto manager = std::shared_ptr<AutoAnalysisManager>(new AutoAnalysisManager(program));
        managers_.emplace(&program, manager); program.addListener(manager);
        return *manager;
    }
    /// Return the source shared Analysis pool without introducing old analyzer dependencies.
    /// @return Existing named pool with configured source default size.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (getSharedAnalsysThreadPool)
    static auto getSharedAnalsysThreadPool() { return generic::concurrent::getSharedAnalsysThreadPool(); }
    /// Read the borrowed analysis target.
    /// @return Program owned by the CLI/session.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (getProgram)
    Program& getProgram() const { return program_; }
    /// Read shared command/analyzer diagnostics.
    /// @return Mutable session log.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (getMessageLog)
    MessageLog& getMessageLog() { return log_; }
    /// Register an explicitly selected source class instead of Java classpath discovery.
    /// @param analyzer Original translated class identity; inapplicable analyzers are rejected.
    /// @return True if the class applies to this Program.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (initializeAnalyzers)
    bool addAnalyzer(std::shared_ptr<Analyzer> analyzer) {
        if (!analyzer || !analyzer->canAnalyze(program_)) return false;
        auto weakHolder = std::make_shared<std::weak_ptr<AnalysisScheduler>>();
        auto scheduler = std::make_shared<AnalysisScheduler>(program_, std::move(analyzer), [this, weakHolder] {
            auto registration = weakHolder->lock();
            if (!registration) throw std::logic_error("Analyzer scheduler lifetime expired");
            auto task = std::make_shared<Task>(Task{registration->getName(),
                [this, registration](TaskMonitor& monitor) { return registration->runAnalyzer(monitor, log_); },
                [registration] { registration->runCanceled(); }});
            queue_.add(std::move(task), registration->getPriority());
        });
        *weakHolder = scheduler;
        // Java binarySearch returns an encountered equal element, not necessarily the lower/upper bound.
        std::size_t low = 0, high = registrations_.size();
        while (low < high) {
            const auto mid = low + (high - low) / 2;
            const auto& existing = registrations_[mid];
            const auto less = existing->getPriority() < scheduler->getPriority() ||
                (existing->getPriority() == scheduler->getPriority() && existing->getName() < scheduler->getName());
            if (existing->getPriority() == scheduler->getPriority() && existing->getName() == scheduler->getName()) { low = mid; break; }
            if (less) low = mid + 1; else high = mid;
        }
        registrations_.insert(registrations_.begin() + static_cast<std::ptrdiff_t>(low), scheduler);
        scheduler->registerOptions(program_.getOptions(Program::ANALYSIS_PROPERTIES));
        return true;
    }
    /// Apply effective options after CLI profile values have been written.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (initializeOptions)
    void initializeOptions() { for (auto& registration : registrations_) registration->optionsChanged(program_.getOptions(Program::ANALYSIS_PROPERTIES)); }
    /// Route added byte ranges including import/external seeds.
    /// @param set Inclusive event set.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (blockAdded)
    void blockAdded(const AddressSetView& set) { notify(AnalyzerType::BYTE_ANALYZER, set); }
    /// Route explicitly defined instruction ranges; source CODE_ADDED events do not duplicate this notification.
    /// @param set Newly defined instruction bytes.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (codeDefined)
    void codeDefined(const AddressSetView& set) { notify(AnalyzerType::INSTRUCTION_ANALYZER, set); }
    /// Route one explicitly defined instruction address.
    /// @param address Nullable instruction start.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (codeDefined(Address))
    void codeDefined(const AddressPtr& address) { if (address) codeDefined(AddressSet(address)); }
    /// Route newly defined data ranges independently from instruction callbacks.
    /// @param set Defined data byte ranges.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (dataDefined)
    void dataDefined(const AddressSetView& set) { notify(AnalyzerType::DATA_ANALYZER, set); }
    /// Route function entry/body changes.
    /// @param set Function event locations.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (functionDefined)
    void functionDefined(const AddressSetView& set) { notify(AnalyzerType::FUNCTION_ANALYZER, set); }
    /// Route one function entry.
    /// @param address Nullable entry point.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (functionDefined(Address))
    void functionDefined(const AddressPtr& address) { if (address) functionDefined(AddressSet(address)); }
    /// Enqueue a concrete background command preserving ownership through execution/cancellation.
    /// @param command Non-null mutation command. @param priority Original numeric priority.
    /// @return True when queued.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (schedule)
    bool schedule(std::shared_ptr<BackgroundCommand<Program>> command, int priority) {
        if (!command || disposed_) throw std::invalid_argument("Cannot schedule null command or disposed manager");
        queue_.add(std::make_shared<Task>(Task{command->getName(),
            [this, command](TaskMonitor& monitor) { return command->applyTo(program_, monitor); },
            [command] { command->dispose(); }}), priority);
        return true;
    }
    /// Retain a native command value from translated Java new-command sites.
    /// @tparam T Concrete BackgroundCommand subtype. @param command Command value. @param priority Numeric queue key.
    /// @return True when ownership is queued.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (schedule native ownership bridge)
    template<class T> requires std::derived_from<T, BackgroundCommand<Program>>
    bool schedule(T command, int priority) { return schedule(std::make_shared<T>(std::move(command)), priority); }
    /// Schedule explicit one-time callback with its effective options and retained input set.
    /// @param analyzer Retained concrete source class. @param set Inclusive callback input.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (scheduleOneTimeAnalysis)
    void scheduleOneTimeAnalysis(std::shared_ptr<Analyzer> analyzer, const AddressSetView& set) {
        if (!analyzer) throw std::invalid_argument("Cannot schedule null analyzer");
        analyzer->optionsChanged(program_.getOptions(Program::ANALYSIS_PROPERTIES).getOptions(analyzer->getName()), program_);
        auto input = std::make_shared<AddressSet>(set); oneShot_.push_back(analyzer);
        queue_.add(std::make_shared<Task>(Task{analyzer->getName() + " - One Time",
            [this, analyzer, input](TaskMonitor& monitor) { monitor.setMessage(analyzer->getName()); return analyzer->added(program_, *input, monitor, log_); },
            [] {}}), analyzer->getPriority().priority());
    }
    /// Enqueue source disassembly at the default command priority 300.
    /// @param set Target start set.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (disassemble)
    void disassemble(const AddressSetView& set) { disassemble(set, AnalysisPriority::DISASSEMBLY); }
    /// Enqueue disassembly at an explicitly selected source phase priority.
    /// @param set Target starts. @param priority Source phase key.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (disassemble priority)
    void disassemble(const AddressSetView& set, AnalysisPriority priority) {
        schedule(std::make_shared<ghidra::app::cmd::disassemble::DisassembleCommand>(set, nullptr, true), priority.priority());
    }
    /// Enqueue source function creation after disassembly at priority 301.
    /// @param set Target entries. @param findFunctionStarts Original backward-start discovery flag.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (createFunction)
    void createFunction(const AddressSetView& set, bool findFunctionStarts) {
        schedule(std::make_shared<ghidra::app::cmd::function::CreateFunctionCmd>(set, findFunctionStarts), AnalysisPriority::DISASSEMBLY.priority() + 1);
    }
    /// Enqueue function creation for one nullable entry.
    /// @param address Entry point. @param findFunctionStart Source discovery flag.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (createFunction(Address))
    void createFunction(const AddressPtr& address, bool findFunctionStart) { if (address) createFunction(AddressSet(address), findFunctionStart); }
    /// Read the current protected set without cloning semantic addresses.
    /// @return Immutable view valid for this manager lifetime.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (getProtectedLocations)
    const AddressSetView& getProtectedLocations() const { return protected_; }
    /// Union newly established protected code locations.
    /// @param set Inclusive locations retained for this run.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (setProtectedLocations)
    void setProtectedLocations(const AddressSetView& set) { protected_.add(set); }
    /// Translate Program domain events to original analyzer categories in event order.
    /// @param event Borrowed ordered batch; source entity pointers remain live.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (createDomainObjectListener)
    void domainObjectChanged(const DomainObjectChangedEvent& event) override {
        using namespace ghidra::program::util;
        if (disposed_ || program_.isClosed()) return;
        for (const auto& base : event.iterator()) {
            auto record = std::dynamic_pointer_cast<ProgramChangeRecord>(base);
            if (!record) continue;
            const auto& type = record->getEventType();
            if (type == ProgramEvent::CODE_ADDED) {
                const auto value = record->getNewValue();
                if (const auto data = std::any_cast<DataPtr>(&value); data && *data)
                    dataDefined(AddressSet(record->getStart(), record->getEnd()));
                else if (const auto instruction = std::any_cast<InstructionPtr>(&value); instruction && *instruction) {
                    // Java DisassembleCommand calls codeDefined directly; the native model event bridge avoids
                    // a commands/scheduler import cycle while retaining one accumulated notification per batch.
                    codeDefined(AddressSet(record->getStart(), record->getEnd()));
                }
            } else if (type == ProgramEvent::FUNCTION_ADDED || type == ProgramEvent::FUNCTION_BODY_CHANGED) {
                const auto object = record->getObject();
                if (const auto function = std::any_cast<FunctionPtr>(&object); function && *function && !(*function)->isExternal())
                    functionDefined((*function)->getEntryPoint());
            } else if (type == ProgramEvent::FUNCTION_REMOVED) {
                notify(AnalyzerType::FUNCTION_ANALYZER, AddressSet(record->getStart()), true);
            } else if (type == ProgramEvent::FLOW_OVERRIDE_CHANGED || type == ProgramEvent::FALLTHROUGH_CHANGED || type == ProgramEvent::LENGTH_OVERRIDE_CHANGED) {
                codeDefined(record->getStart());
            } else if (type == ProgramEvent::FUNCTION_CHANGED) {
                auto change = std::dynamic_pointer_cast<FunctionChangeRecord>(record);
                if (!change) throw std::logic_error("FUNCTION_CHANGED must carry FunctionChangeRecord");
                const auto entry = AddressSet(change->getFunction()->getEntryPoint());
                if (change->isFunctionSignatureChange()) notify(AnalyzerType::FUNCTION_SIGNATURES_ANALYZER, entry);
                else if (change->isFunctionModifierChange()) notify(AnalyzerType::FUNCTION_MODIFIERS_ANALYZER, entry);
            }
        }
    }
    /// Seed applicable event categories from import state, then drain every deferred command.
    /// @param set Restriction union; caller decides the initial memory scope. @param monitor Borrowed run monitor.
    /// @param maximumTasks Zero means unbounded; reaching a nonzero cap throws instead of claiming queue completion.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (reAnalyzeAll/startAnalysis)
    void analyze(const AddressSetView& set, TaskMonitor& monitor, std::uint64_t maximumTasks = 0) {
        if (running_) throw std::logic_error("Analysis queue is already running");
        blockAdded(set);
        if (program_.getListing().getNumInstructions() != 0) codeDefined(set);
        if (program_.getListing().getNumDefinedData() != 0) dataDefined(set);
        if (program_.getFunctionManager().getFunctions(true).hasNext()) {
            functionDefined(set); notify(AnalyzerType::FUNCTION_SIGNATURES_ANALYZER, set);
        }
        running_ = true;
        const int transaction = program_.startTransaction("Auto Analysis");
        bool transactionOpen = true;
        try {
            program_.flushEvents();
            while (!queue_.isEmpty()) {
                monitor.checkCancelled();
                if (maximumTasks && invocations_ >= maximumTasks) throw std::runtime_error("Analysis task limit reached with pending queue work");
                const auto priority = *queue_.getFirstPriority();
                auto task = *queue_.removeFirst(); ++invocations_;
                ++invocationCounts_[task->name];
                namespace telemetry = recode::observability::telemetry;
                telemetry::Span span{"analyzer.task", {}, telemetry::SpanKind::internal, "analysis"};
                span.attribute("recode.analyzer.name", task->name);
                span.attribute("recode.analyzer.priority", static_cast<std::int64_t>(priority));
                span.attribute("recode.analyzer.invocation", static_cast<std::int64_t>(invocations_));
                const std::array<telemetry::Field, 3> fields{{
                    {"recode.analyzer.name", task->name},
                    {"recode.analyzer.priority", static_cast<std::int64_t>(priority)},
                    {"recode.analyzer.invocation", static_cast<std::int64_t>(invocations_)},
                }};
                telemetry::log(telemetry::Severity::info, "analysis", "Analysis task started", fields);
                try {
                    const auto changed = task->apply(monitor);
                    program_.flushEvents();
                    span.result(changed ? "changed" : "unchanged");
                    telemetry::log(telemetry::Severity::info, "analysis", "Analysis task completed", fields);
                } catch (...) {
                    // Preserve failed queue stage attribution without placing exception payload/binary data in logs.
                    span.fail("Analysis task failed");
                    telemetry::log_required(telemetry::Severity::error, "analysis", "Analysis task failed", fields);
                    throw;
                }
            }
            for (const auto& registration : registrations_) registration->getAnalyzer()->analysisEnded(program_);
            for (const auto& analyzer : oneShot_) analyzer->analysisEnded(program_);
            oneShot_.clear();
            transactionOpen = false;
            program_.endTransaction(transaction, true);
            running_ = false;
        } catch (...) {
            running_ = false;
            while (auto task = queue_.removeFirst()) (*task)->dispose();
            if (transactionOpen) program_.endTransaction(transaction, false);
            throw;
        }
    }
    /// Read real completed callback/command count.
    /// @return Monotonic count, including one-shot work.
    /// Original: native bounded summary adapter for AutoAnalysisManager task statistics.
    std::uint64_t invocationCount() const { return invocations_; }
    /// Expose actual task dispatch frequencies for CLI execution evidence.
    /// @return Stable lexical task names mapped to their real dispatch counts.
    /// Original: native bounded summary adapter for AutoAnalysisManager task statistics.
    const std::map<std::string, std::uint64_t, std::less<>>& invocationCounts() const { return invocationCounts_; }
    /// Read remaining queued work for truthful completion reporting.
    /// @return Number of pending priority/FIFO tasks.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (queue inspection)
    int pendingTasks() const { return queue_.size(); }
    /// Detach listener and registry ownership before Program destruction.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java (dispose)
    void dispose() {
        auto owner = shared_from_this();
        if (disposed_) return;
        disposed_ = true;
        while (auto task = queue_.removeFirst()) (*task)->dispose();
        program_.removeListener(owner); managers_.erase(&program_);
    }
};
}
