/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: implement the intentionally inert original TaskMonitor.DUMMY.
// These empty operations are the source behavior of StubTaskMonitor, not omitted
// analysis work. It never stores listeners, messages, progress, or cancellation.
export module analyzers_new.task:StubTaskMonitor;
import std;
export import :TaskMonitor;

export namespace ghidra::util::task {
/// Stateless monitor used only when callers explicitly select the original DUMMY behavior.
class StubTaskMonitor final : public TaskMonitor {
public:
    using TaskMonitor::initialize;
    using TaskMonitor::incrementProgress;
    /// @return False, regardless of cancel requests.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    bool isCancelled() const override { return false; }
    /// Ignore display controls. @param showProgressValue Unused in this original inert monitor.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    void setShowProgressValue(bool showProgressValue) override {}
    /// Ignore text. @param message Nullable value deliberately not retained.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    void setMessage(std::optional<std::string> message) override {}
    /// @return Java null; this monitor never stores a message.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    std::optional<std::string> getMessage() const override { return std::nullopt; }
    /// Ignore completed work. @param value Original unused signed progress.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    void setProgress(std::int64_t value) override {}
    /// Ignore maximum/reset. @param max Original unused bound.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    void initialize(std::int64_t max) override {}
    /// Ignore maximum. @param max Original unused bound.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    void setMaximum(std::int64_t max) override {}
    /// @return Zero, distinct from TaskMonitorAdapter's progress sentinel.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    std::int64_t getMaximum() const override { return 0; }
    /// Ignore indeterminate display. @param indeterminate Original unused setting.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    void setIndeterminate(bool indeterminate) override {}
    /// @return False; this monitor has no display state.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    bool isIndeterminate() const override { return false; }
    /// Never throw: cancellation cannot be requested on DUMMY.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    void checkCancelled() override {}
    /// Ignore progress. @param incrementAmount Original unused increment.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    void incrementProgress(std::int64_t incrementAmount) override {}
    /// @return Zero, as explicitly returned by StubTaskMonitor.java.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    std::int64_t getProgress() const override { return 0; }
    /// Ignore cancellation requests by original design.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    void cancel() override {}
    /// Do not retain observers. @param listener Original unused observer handle.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    void addCancelledListener(const std::shared_ptr<CancelledListener>& listener) override {}
    /// No observer was retained. @param listener Original unused observer handle.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    void removeCancelledListener(const std::shared_ptr<CancelledListener>& listener) override {}
    /// Ignore enablement. @param enable Original unused enablement flag.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    void setCancelEnabled(bool enable) override {}
    /// @return False; DUMMY cannot be enabled for cancellation.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    bool isCancelEnabled() const override { return false; }
    /// Nothing is stored, so clearing has no side effects.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/StubTaskMonitor.java
    void clearCancelled() override {}
};
}
