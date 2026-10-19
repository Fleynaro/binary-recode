/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve the original monitor interface and the ordering of its
// default operations. In particular increment checks cancellation before progress,
// while incrementProgress never implicitly performs that check.
export module analyzers_new.task:TaskMonitor;
import std;
export import :CancelledException;
export import :CancelledListener;

export namespace ghidra::util::task {
/// Non-owning progress/cancellation interface passed through synchronous analyzer calls.
class TaskMonitor {
public:
    /// Shared original do-nothing monitor; definition follows StubTaskMonitor in the umbrella.
    static TaskMonitor& DUMMY;
    /// Sentinel returned by adapters that deliberately do not store progress.
    static constexpr std::int32_t NO_PROGRESS_VALUE = -1;
    /// Dispose through the interface without implying ownership of an analysis task.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual ~TaskMonitor() = default;
    /// Replace nullable monitor arguments. @param tm Caller-owned monitor or null. @return tm or DUMMY.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    static TaskMonitor& dummyIfNull(TaskMonitor* tm) { return tm == nullptr ? DUMMY : *tm; }
    /// Read cancellation. @return Current task cancellation state.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual bool isCancelled() const = 0;
    /// Control progress text. @param showProgressValue Whether to display the numeric value.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void setShowProgressValue(bool showProgressValue) = 0;
    /// Set status text. @param message Nullable Java message.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void setMessage(std::optional<std::string> message) = 0;
    /// Read status text. @return Nullable last message according to the concrete monitor.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual std::optional<std::string> getMessage() const = 0;
    /// Set completed work. @param value Signed Java long progress, without implicit clamping here.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void setProgress(std::int64_t value) = 0;
    /// Reset progress and maximum. @param max Signed Java long maximum.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void initialize(std::int64_t max) = 0;
    /// Reset before updating the message. @param max Maximum work. @param message Nullable status text.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void initialize(std::int64_t max, std::optional<std::string> message) { initialize(max); setMessage(std::move(message)); }
    /// Change the maximum. @param max Maximum; concrete implementations own clamping behavior.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void setMaximum(std::int64_t max) = 0;
    /// Read maximum. @return Concrete monitor's current maximum.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual std::int64_t getMaximum() const = 0;
    /// Select indeterminate display. @param indeterminate Whether work has no numeric bound.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void setIndeterminate(bool indeterminate) = 0;
    /// Read display state. @return Whether the concrete monitor is indeterminate.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual bool isIndeterminate() const = 0;
    /// Throw CancelledException if cancellation is observed.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void checkCancelled() = 0;
    /// Increment without a cancellation check.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void incrementProgress() { incrementProgress(1); }
    /// Increment without a cancellation check. @param incrementAmount Signed work increment.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void incrementProgress(std::int64_t incrementAmount) = 0;
    /// Check cancellation before incrementing one unit.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void increment() { checkCancelled(); incrementProgress(1); }
    /// Check cancellation before incrementing. @param incrementAmount Signed work increment.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void increment(std::int64_t incrementAmount) { checkCancelled(); incrementProgress(incrementAmount); }
    /// Read completed work. @return Current value or NO_PROGRESS_VALUE.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual std::int64_t getProgress() const = 0;
    /// Request cancellation according to concrete monitor enablement.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void cancel() = 0;
    /// Register a caller-owned weak observer. @param listener Nonnull observer handle.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void addCancelledListener(const std::shared_ptr<CancelledListener>& listener) = 0;
    /// Unregister an observer. @param listener Identity registered earlier.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void removeCancelledListener(const std::shared_ptr<CancelledListener>& listener) = 0;
    /// Control future cancel requests. @param enable Whether cancellation is enabled.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void setCancelEnabled(bool enable) = 0;
    /// Read cancel enablement. @return Whether cancel requests can change state.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual bool isCancelEnabled() const = 0;
    /// Reset cancellation for reuse; notification behavior belongs to the concrete monitor.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
    virtual void clearCancelled() = 0;
};
}
