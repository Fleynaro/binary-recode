/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: Retain source worker progress/message demultiplexing by task ID
// and item without changing aggregate versus per-task monitor behavior.
export module analyzers_new.concurrent:QProgressListener;
import std;
export namespace generic::concurrent {
/// Source observer for per-worker status and aggregate completion.
/// @tparam I Source item type retained in every notification.
template<class I>class QProgressListener {
public:
    /// Destroy concrete observers through the retained interface.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QProgressListener.java (C++ lifetime bridge)
    virtual ~QProgressListener()=default;
    /// Observe current worker progress.
    /// @param id Source task ID. @param item Submitted item. @param progress Current work.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QProgressListener.java
    virtual void progressChanged(std::int64_t id,I item,std::int64_t progress)=0;
    /// Observe source submission before the task is handed to its pool.
    /// @param id Source task ID. @param item Submitted item.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QProgressListener.java
    virtual void taskStarted(std::int64_t id,I item)=0;
    /// Observe a completed task after the queue has filled newly available slots.
    /// @param id Source task ID. @param item Submitted item.
    /// @param total Total submitted count. @param completed Count completed/removed.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QProgressListener.java
    virtual void taskEnded(std::int64_t id,I item,std::int64_t total,std::int64_t completed)=0;
    /// Observe source worker indeterminate-mode changes.
    /// @param id Task ID. @param item Submitted item. @param indeterminate New mode.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QProgressListener.java
    virtual void progressModeChanged(std::int64_t id,I item,bool indeterminate)=0;
    /// Observe nullable source worker messages.
    /// @param id Task ID. @param item Submitted item. @param message Nullable text.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QProgressListener.java
    virtual void progressMessageChanged(std::int64_t id,I item,std::optional<std::string> message)=0;
    /// Observe source worker maximum changes.
    /// @param id Task ID. @param item Submitted item. @param maximum New maximum.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/QProgressListener.java
    virtual void maxProgressChanged(std::int64_t id,I item,std::int64_t maximum)=0;
};
}
