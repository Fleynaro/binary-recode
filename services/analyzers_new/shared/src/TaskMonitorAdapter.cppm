/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: translate Ghidra's cancellation-only adapter, including disabled
// cancellation by default, weak observers, reentrant notification, and the unusual
// notification when clearing cancellation. Progress remains inert in the original.
export module analyzers_new.task:TaskMonitorAdapter;
import std;
export import :TaskMonitor;

export namespace ghidra::util::task {
/// Cancellation adapter; callers own listeners, and the adapter holds only weak handles.
class TaskMonitorAdapter : public TaskMonitor {
    /// Guards enablement and observer snapshots; recursive to match Java synchronized reentrancy.
    mutable std::recursive_mutex mutex_;
    /// Weak membership avoids retaining listeners after their owner releases them.
    std::vector<std::weak_ptr<CancelledListener>> listeners_;
    /// Requests made while disabled must leave cancelled_ unchanged.
    bool cancelEnabled_ = false;
    /// Java volatile boolean; reads need not acquire the observer monitor lock.
    std::atomic_bool cancelled_ = false;
protected:
    /// Notify a strong snapshot while preserving reentrant listener changes.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    virtual void notifyChangeListeners() {
        std::lock_guard lock(mutex_);
        std::vector<std::shared_ptr<CancelledListener>> snapshot;
        for (const auto& listener : listeners_) {
            if (auto strong = listener.lock()) snapshot.push_back(std::move(strong));
        }
        // A copy-on-read snapshot prevents callbacks from invalidating iteration.
        for (const auto& listener : snapshot) listener->cancelled();
    }
public:
    using TaskMonitor::initialize;
    using TaskMonitor::incrementProgress;
    /// Construct with cancellation disabled, as in the original zero-argument constructor.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    TaskMonitorAdapter() = default;
    /// Choose initial cancel enablement. @param cancelEnabled Whether requests are initially accepted.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    explicit TaskMonitorAdapter(bool cancelEnabled) : cancelEnabled_(cancelEnabled) {}
    /// @return Current volatile cancellation state.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    bool isCancelled() const override { return cancelled_.load(); }
    /// Throw the original default cancellation exception only when cancelled.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    void checkCancelled() override { if (cancelled_.load()) throw exception::CancelledException(); }
    /// Discard text by original design. @param message Nullable status text, not retained.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    void setMessage(std::optional<std::string> message) override {}
    /// @return Java null, because this adapter does not store messages.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    std::optional<std::string> getMessage() const override { return std::nullopt; }
    /// Ignore progress. @param value Original unused progress value.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    void setProgress(std::int64_t value) override {}
    /// @return Zero, the original compatibility minimum.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    int getMinimum() const { return 0; }
    /// Ignore compatibility minimum. @param min Original unused lower bound.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    void setMinimum(int min) {}
    /// @return Zero; this adapter does not track a maximum.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    std::int64_t getMaximum() const override { return 0; }
    /// Ignore reset/maximum. @param max Original unused upper bound.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    void initialize(std::int64_t max) override {}
    /// Ignore maximum. @param max Original unused upper bound.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    void setMaximum(std::int64_t max) override {}
    /// Ignore display. @param showProgressValue Original unused display flag.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    void setShowProgressValue(bool showProgressValue) override {}
    /// Ignore display. @param indeterminate Original unused display flag.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    void setIndeterminate(bool indeterminate) override {}
    /// @return False; no indeterminate display is stored.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    bool isIndeterminate() const override { return false; }
    /// Change future request acceptance. @param enable New cancellation enablement.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    void setCancelEnabled(bool enable) override { std::lock_guard lock(mutex_); cancelEnabled_ = enable; }
    /// @return Synchronized cancellation enablement.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    bool isCancelEnabled() const override { std::lock_guard lock(mutex_); return cancelEnabled_; }
    /// Set cancellation once when enabled, then notify outside the mutation lock.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    void cancel() override {
        {
            std::lock_guard lock(mutex_);
            if (cancelled_.load() || !cancelEnabled_) return;
            cancelled_.store(true);
        }
        notifyChangeListeners();
    }
    /// Clear a set cancellation flag and notify, preserving the original documented oddity.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    void clearCancelled() override {
        {
            std::lock_guard lock(mutex_);
            if (!cancelled_.load()) return;
            cancelled_.store(false);
        }
        // The Java source explicitly notes this notification may be a mistake; preserve it.
        notifyChangeListeners();
    }
    /// Ignore progress. @param incrementAmount Original unused increment.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    void incrementProgress(std::int64_t incrementAmount) override {}
    /// @return The original NO_PROGRESS_VALUE sentinel (-1), unlike DUMMY's zero.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    std::int64_t getProgress() const override { return NO_PROGRESS_VALUE; }
    /// Add weak membership once. @param listener Nonnull caller-owned observer.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    void addCancelledListener(const std::shared_ptr<CancelledListener>& listener) override {
        std::lock_guard lock(mutex_);
        for (const auto& old : listeners_) if (old.lock() == listener) return;
        listeners_.push_back(listener);
    }
    /// Remove matching membership and expired handles. @param listener Original observer identity.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/task/TaskMonitorAdapter.java
    void removeCancelledListener(const std::shared_ptr<CancelledListener>& listener) override {
        std::lock_guard lock(mutex_);
        std::erase_if(listeners_, [&listener](const auto& old) { auto strong = old.lock(); return !strong || strong == listener; });
    }
};
}
