/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: Transfer the original queue builder defaults, fluent mutations,
// pool selection, default FIFO creation, and post-construction monitor attachment.
// The selected native queue supports the original unbounded LinkedList path;
// arbitrary Java BlockingQueue implementations are outside this selected adapter.
export module analyzers_new.concurrent:ConcurrentQBuilder;
import std;
export import :ConcurrentQ;
export namespace generic::concurrent {
/// Source fluent configuration object for one real native concurrent work queue.
/// @tparam I Input item type. @tparam R Callback result type.
template<class I,class R>class ConcurrentQBuilder {
    /// Optional source pending FIFO identity supplied by setQueue.
    std::shared_ptr<std::deque<I>> queue;
    /// Optional exact pool name used only when no explicit pool is supplied.
    std::optional<std::string> threadPoolName;
    /// Optional original executor identity with precedence over its name.
    std::shared_ptr<GThreadPool> threadPool;
    /// Optional original per-completion observer.
    std::shared_ptr<QItemListener<I,R>> listener;
    /// Original default false result collection flag.
    bool collectResults=false;
    /// Original default zero means resolve to pool maximum in the queue constructor.
    std::int32_t maxInProgress=0;
    /// Original default aggregate completion progress behavior.
    bool jobsReportProgress=false;
    /// Original default DUMMY monitor; null explicitly suppresses attachment.
    ghidra::util::task::TaskMonitor* monitor=&ghidra::util::task::TaskMonitor::DUMMY;
    /// Original default cancellation policy clears pending and scheduled jobs.
    bool cancelClearsAllJobs=true;
    /// Select explicit pool, named-private construction, or original missing-pool failure.
    /// @return Original executor identity selected by builder precedence.
    /// @throws std::logic_error When neither a pool nor name was supplied.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQBuilder.java
    std::shared_ptr<GThreadPool> getThreadPool(){if(threadPool)return threadPool;if(threadPoolName)return GThreadPool::getPrivateThreadPool(*threadPoolName);throw std::logic_error("Must either set a GThreadPool or set a thread pool name");}
    /// Select supplied pending FIFO or allocate the original empty LinkedList equivalent.
    /// @return Retained/new mutable FIFO identity.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQBuilder.java
    std::shared_ptr<std::deque<I>> getQueue(){return queue?queue:std::make_shared<std::deque<I>>();}
public:
    /// Retain the supplied original FIFO identity.
    /// @param queue Nullable selected FIFO; null retains default allocation behavior.
    /// @return This builder for source fluent chaining.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQBuilder.java
    ConcurrentQBuilder& setQueue(std::shared_ptr<std::deque<I>> queue){this->queue=std::move(queue);return *this;}
    /// Preserve raw source slot limit without extra builder-side validation.
    /// @param max Requested concurrent slots, zero/negative resolved by constructor.
    /// @return This builder.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQBuilder.java
    ConcurrentQBuilder& setMaxInProgress(std::int32_t max){maxInProgress=max;return *this;}
    /// Set optional source private-pool name.
    /// @param name Exact registry/name text or null. @return This builder.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQBuilder.java
    ConcurrentQBuilder& setThreadPoolName(std::optional<std::string> name){threadPoolName=std::move(name);return *this;}
    /// Retain explicit source pool identity, with precedence over a supplied name.
    /// @param threadPool Nullable pool. @return This builder.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQBuilder.java
    ConcurrentQBuilder& setThreadPool(std::shared_ptr<GThreadPool> threadPool){this->threadPool=std::move(threadPool);return *this;}
    /// Select original result collection behavior.
    /// @param collectResults Whether to retain completion-order QResults.
    /// @return This builder.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQBuilder.java
    ConcurrentQBuilder& setCollectResults(bool collectResults){this->collectResults=collectResults;return *this;}
    /// Select original worker-versus-aggregate progress ownership.
    /// @param reportsProgress Whether worker monitor progress reaches aggregate monitor.
    /// @return This builder.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQBuilder.java
    ConcurrentQBuilder& setJobsReportProgress(bool reportsProgress){jobsReportProgress=reportsProgress;return *this;}
    /// Retain the original optional completion listener identity.
    /// @param listener Nullable completion observer. @return This builder.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQBuilder.java
    ConcurrentQBuilder& setListener(std::shared_ptr<QItemListener<I,R>> listener){this->listener=std::move(listener);return *this;}
    /// Set nullable source monitor attachment.
    /// @param monitor Borrowed monitor, alive through all queued callbacks.
    /// @return This builder.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQBuilder.java
    ConcurrentQBuilder& setMonitor(ghidra::util::task::TaskMonitor* monitor){this->monitor=monitor;return *this;}
    /// Bridge selected nonnull source monitor calls without changing storage/lifetime.
    /// @param monitor Borrowed monitor. @return This builder.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQBuilder.java (C++ reference bridge)
    ConcurrentQBuilder& setMonitor(ghidra::util::task::TaskMonitor& monitor){return setMonitor(&monitor);}
    /// Select whether source cancellation removes pending jobs too.
    /// @param clearAllJobs Original cancellation policy. @return This builder.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQBuilder.java
    ConcurrentQBuilder& setCancelClearsAllJobs(bool clearAllJobs){cancelClearsAllJobs=clearAllJobs;return *this;}
    /// Construct the queue, then attach its monitor exactly as the source does.
    /// @param callback Original result-producing work callback.
    /// @return New shared queue owner; pending tasks retain it through completion.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQBuilder.java
    std::shared_ptr<ConcurrentQ<I,R>> build(QCallback<I,R> callback){auto pending=getQueue();auto pool=getThreadPool();auto result=std::make_shared<ConcurrentQ<I,R>>(std::move(callback),std::move(pending),std::move(pool),listener,collectResults,maxInProgress,jobsReportProgress);if(monitor)result->setMonitor(*monitor,cancelClearsAllJobs);return result;}
};
}
