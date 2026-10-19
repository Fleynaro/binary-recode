/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: Translate the original concurrent work queue's insertion,
// submission, completion, exception, cancellation, progress, and result boundaries.
// One recursive source lock is shared with ProgressTracker; conditions release
// its complete hold count. Default pending storage is an unbounded FIFO, exactly
// the configuration used by the selected analysis callbacks.
export module analyzers_new.concurrent:ConcurrentQ;
import std;
export import :GThreadPool;
export import :ProgressTracker;
export import :QItemListener;
export import :QProgressListener;
export import :FutureTaskMonitor;
import analyzers_new.JavaHashSet;

export namespace generic::concurrent {
using ghidra::util::task::TaskMonitor;
using ghidra::util::task::CancelledListener;

/// Source work queue whose callbacks/results retain their exact item identities.
/// @tparam I Input item type. @tparam R Callback result type.
template<class I,class R>class ConcurrentQ:public std::enable_shared_from_this<ConcurrentQ<I,R>> {
    /// Source pending LinkedList queue in the selected analyzer configuration.
    std::shared_ptr<std::deque<I>> queue;
    /// Original shared/private-named executor identity.
    const std::shared_ptr<GThreadPool> threadPool;
    /// Original process callback, reused by every per-item task.
    const QCallback<I,R> callback;
    /// Optional source completion observer, called before queue counter mutation.
    std::shared_ptr<QItemListener<I,R>> itemListener;
    /// Optional source progress observer or an ordered chained listener tree.
    std::shared_ptr<QProgressListener<I>> progressListener;
    /// Result list in completion order, collected only when requested.
    std::deque<std::shared_ptr<QResult<I,R>>> resultList;
    /// Scheduled source task identities, not-yet-reported through run().
    std::vector<std::shared_ptr<FutureTaskMonitor<I,R>>> taskSet;
    /// Source task submission limit, resolved once in the constructor.
    const std::int32_t maxInProgress;
    /// Original optional result collection flag.
    const bool collectResults;
    /// Original distinction between per-worker progress and aggregate completion progress.
    const bool jobsReportProgress;
    /// First unhandled ordinary task exception, retained until explicitly observed.
    std::exception_ptr unhandledException;
    /// Original nonfair queue lock, shared with its tracker.
    ReentrantLock lock;
    /// Serializes source synchronized progress listener updates.
    std::recursive_mutex listenerMutex;
    /// Original counters and completion/per-item conditions.
    ProgressTracker tracker;

    /// Ordered source listener chain, preserving original identity-removal branches.
    class ChainedProgressListener final:public QProgressListener<I> {
        /// Original first listener/subchain.
        std::shared_ptr<QProgressListener<I>> listener1;
        /// Original second listener/subchain.
        std::shared_ptr<QProgressListener<I>> listener2;
    public:
        /// Retain old then newly added source listeners.
        /// @param a Prior listener/subchain. @param b Newly added listener.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        ChainedProgressListener(std::shared_ptr<QProgressListener<I>> a,std::shared_ptr<QProgressListener<I>> b):listener1(std::move(a)),listener2(std::move(b)){}
        /// Remove exact listener identity while retaining the source chain shape.
        /// @param listener Target identity. @param self Current chain identity.
        /// @return Replacement listener/subchain.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        std::shared_ptr<QProgressListener<I>> removeListener(const std::shared_ptr<QProgressListener<I>>& listener,const std::shared_ptr<QProgressListener<I>>& self){if(listener1==listener)return listener2;else if(listener2==listener)return listener1;if(auto c=std::dynamic_pointer_cast<ChainedProgressListener>(listener1))listener1=c->removeListener(listener,listener1);if(auto c=std::dynamic_pointer_cast<ChainedProgressListener>(listener2))listener2=c->removeListener(listener,listener2);return self;}
        /// Forward progress in source listener order.
        /// @param id Task ID. @param item Source input. @param progress Current work.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        void progressChanged(std::int64_t id,I item,std::int64_t progress)override{listener1->progressChanged(id,item,progress);listener2->progressChanged(id,item,progress);}
        /// Forward task-start in source listener order.
        /// @param id Task ID. @param item Source input.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        void taskStarted(std::int64_t id,I item)override{listener1->taskStarted(id,item);listener2->taskStarted(id,item);}
        /// Forward task completion in source listener order.
        /// @param id Task ID. @param item Source input. @param total Submitted count.
        /// @param completed Completed/removed count.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        void taskEnded(std::int64_t id,I item,std::int64_t total,std::int64_t completed)override{listener1->taskEnded(id,item,total,completed);listener2->taskEnded(id,item,total,completed);}
        /// Forward indeterminate mode in source listener order.
        /// @param id Task ID. @param item Source input. @param mode New mode.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        void progressModeChanged(std::int64_t id,I item,bool mode)override{listener1->progressModeChanged(id,item,mode);listener2->progressModeChanged(id,item,mode);}
        /// Forward nullable message in source listener order.
        /// @param id Task ID. @param item Source input. @param message Source text.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        void progressMessageChanged(std::int64_t id,I item,std::optional<std::string> message)override{listener1->progressMessageChanged(id,item,message);listener2->progressMessageChanged(id,item,std::move(message));}
        /// Forward maximum changes in source listener order.
        /// @param id Task ID. @param item Source input. @param maximum Source maximum.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        void maxProgressChanged(std::int64_t id,I item,std::int64_t maximum)override{listener1->maxProgressChanged(id,item,maximum);listener2->maxProgressChanged(id,item,maximum);}
    };

    /// Source adapter retaining the monitor cancellation/progress contract.
    class QMonitorAdapter final:public QProgressListener<I>,public CancelledListener {
        /// Parent queue outlives its adapter; nonowning avoids a permanent ownership cycle.
        ConcurrentQ& owner;
        /// Borrowed original aggregate monitor, reset to DUMMY on dispose.
        TaskMonitor* monitor;
    public:
        /// Original policy for cancelling pending versus only scheduled jobs.
        const bool cancelClearsAllJobs;
        /// Retain source monitor; attach is delayed until shared construction is complete.
        /// @param owner Parent queue. @param monitor Borrowed aggregate monitor.
        /// @param clearAll Original cancellation policy.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        QMonitorAdapter(ConcurrentQ& owner,TaskMonitor& monitor,bool clearAll):owner(owner),monitor(&monitor),cancelClearsAllJobs(clearAll){}
        /// Attach the source progress and cancellation observer identity in original order.
        /// @param self This fully constructed adapter shared handle.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java (constructor publication bridge)
        void attach(const std::shared_ptr<QMonitorAdapter>& self){owner.addProgressListener(self);monitor->addCancelledListener(self);}
        /// Apply the exact source cancellation branch, including parent clear for scheduled-only.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        void cancelled()override{if(cancelClearsAllJobs)owner.cancelAllTasks(true);else{owner.cancelScheduledJobs();monitor->clearCancelled();}}
        /// Forward per-task progress only when jobsReportProgress was enabled.
        /// @param id Task ID. @param item Source input. @param progress Worker progress.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        void progressChanged(std::int64_t id,I item,std::int64_t progress)override{if(owner.jobsReportProgress)monitor->setProgress(progress);}
        /// Forward display mode only when jobsReportProgress was enabled.
        /// @param id Task ID. @param item Source input. @param mode Worker display mode.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        void progressModeChanged(std::int64_t id,I item,bool mode)override{if(owner.jobsReportProgress)monitor->setIndeterminate(mode);}
        /// Always forward source worker status messages.
        /// @param id Task ID. @param item Source input. @param message Nullable worker text.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        void progressMessageChanged(std::int64_t id,I item,std::optional<std::string> message)override{monitor->setMessage(std::move(message));}
        /// Forward per-task maximum only when jobsReportProgress was enabled.
        /// @param id Task ID. @param item Source input. @param maximum Worker maximum.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        void maxProgressChanged(std::int64_t id,I item,std::int64_t maximum)override{if(owner.jobsReportProgress)monitor->setMaximum(maximum);}
        /// Preserve the source intentional task-start no-op.
        /// @param id Task ID. @param item Source input.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        void taskStarted(std::int64_t id,I item)override{}
        /// Update aggregate maximum only upward, then set total completed progress.
        /// @param id Task ID. @param item Source input. @param total Submitted count.
        /// @param progress Completed/removed count.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        void taskEnded(std::int64_t id,I item,std::int64_t total,std::int64_t progress)override{if(!owner.jobsReportProgress){if(total>monitor->getMaximum())monitor->setMaximum(total);monitor->setProgress(progress);}}
        /// Detach source listener identity and replace its borrowed monitor with DUMMY.
        /// @param self This attached observer shared identity.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        void dispose(const std::shared_ptr<QMonitorAdapter>& self){owner.removeProgressListener(self);monitor->removeCancelledListener(self);monitor=&TaskMonitor::DUMMY;}
    };
    /// Original optional attached monitor adapter retained by the queue.
    std::shared_ptr<QMonitorAdapter> monitorAdapter;

    /// Original callable wrapper binding source item and its task monitor.
    class CallbackCallable final {
        /// Source owning queue retained by the task during call().
        ConcurrentQ& owner;
        /// Original submitted item.
        I item;
        /// Weak native analogue avoids a GC-only callable/future ownership cycle.
        std::weak_ptr<FutureTaskMonitor<I,R>> future;
    public:
        /// Bind source item before its future monitor is constructed.
        /// @param owner Parent queue. @param item Submitted item.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        CallbackCallable(ConcurrentQ& owner,I item):owner(owner),item(std::move(item)){}
        /// Invoke the exact original QCallback with the task-local monitor.
        /// @return Original callback result or propagated exception.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        R call(){auto task=future.lock();if(!task)throw std::logic_error("Future task lifetime ended before callback");return owner.callback(item,*task);}
        /// Complete source callable/future binding before pool submission.
        /// @param task Fully constructed source future monitor.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
        void setFutureTask(const std::shared_ptr<FutureTaskMonitor<I,R>>& task){future=task;}
    };
    /// Snapshot source volatile progress listener without holding it across callbacks.
    /// @return Current listener/subchain or null.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java (native publication bridge)
    std::shared_ptr<QProgressListener<I>> listenerSnapshot(){std::lock_guard guard(listenerMutex);return progressListener;}
    /// Cancel remaining work and rethrow the first unhandled source future error.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void checkException(){if(unhandledException){cancelAllTasks(true);std::rethrow_exception(unhandledException);}}
    /// Submit original FIFO tasks while slots remain, preserving every notification boundary.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void fillOpenProcessingSlots(){while(!queue->empty()&&getInProgressCount()<maxInProgress){I item=std::move(queue->front());queue->pop_front();tracker.itemStarted();auto qCall=std::make_shared<CallbackCallable>(*this,item);auto task=std::make_shared<FutureTaskMonitor<I,R>>(this->shared_from_this(),[qCall](){return qCall->call();},item,tracker.getNextID());qCall->setFutureTask(task);taskSet.push_back(task);notifyTaskStarted(task);threadPool->submit(task);}}
    /// Release exactly one source lock hold around the task-start observer callback.
    /// @param task Newly created source task monitor.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void notifyTaskStarted(const std::shared_ptr<FutureTaskMonitor<I,R>>& task){auto listener=listenerSnapshot();if(!listener)return;lock.unlock();try{listener->taskStarted(task->getID(),task->getItem());}catch(...){lock.lock();throw;}lock.lock();}
    /// Read original tracker in-progress count under its common recursive lock.
    /// @return Scheduled items not yet reported complete by run().
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    std::int64_t getInProgressCount(){return tracker.getItemsInProgressCount();}

public:
    /// Construct a source named-private queue with original default flags/storage.
    /// @param name Source pool name. @param callback Original process callback.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    ConcurrentQ(std::string name,QCallback<I,R> callback):ConcurrentQ(std::move(callback),std::make_shared<std::deque<I>>(),GThreadPool::getPrivateThreadPool(std::move(name)),nullptr,false,0,false){}
    /// Retain all source constructor configuration without starting pending jobs.
    /// @param callback Original process callback. @param queue Selected pending FIFO.
    /// @param threadPool Source pool. @param listener Optional completion observer.
    /// @param collectResults Whether to retain QResults. @param maxInProgress Source slot bound.
    /// @param jobsReportProgress Whether workers own monitor progress.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    ConcurrentQ(QCallback<I,R> callback,std::shared_ptr<std::deque<I>> queue,std::shared_ptr<GThreadPool> threadPool,std::shared_ptr<QItemListener<I,R>> listener,bool collectResults,std::int32_t maxInProgress,bool jobsReportProgress):queue(std::move(queue)),threadPool(std::move(threadPool)),callback(std::move(callback)),itemListener(std::move(listener)),maxInProgress(maxInProgress>0?maxInProgress:this->threadPool->getMaxThreadCount()),collectResults(collectResults),jobsReportProgress(jobsReportProgress),tracker(lock){}
    /// Detach the native observer before releasing a queue, without cancelling completed work.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java (native GC/lifetime bridge)
    ~ConcurrentQ(){if(monitorAdapter)monitorAdapter->dispose(monitorAdapter);}
    /// Add the source progress observer, chaining it after any existing one.
    /// @param listener Original observer identity.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void addProgressListener(std::shared_ptr<QProgressListener<I>> listener){std::lock_guard guard(listenerMutex);if(!progressListener)progressListener=std::move(listener);else progressListener=std::make_shared<ChainedProgressListener>(progressListener,std::move(listener));}
    /// Remove the source exact observer identity through its chained tree.
    /// @param listener Original observer to unregister.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void removeProgressListener(const std::shared_ptr<QProgressListener<I>>& listener){std::lock_guard guard(listenerMutex);if(progressListener==listener)progressListener.reset();else if(auto chain=std::dynamic_pointer_cast<ChainedProgressListener>(progressListener))progressListener=chain->removeListener(listener,progressListener);}
    /// Replace source monitor attachment, preserving its null-detach behavior.
    /// @param monitor Nullable borrowed monitor. @param cancelClearsAllItems Original policy.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void setMonitor(TaskMonitor* monitor,bool cancelClearsAllItems){if(monitorAdapter)monitorAdapter->dispose(monitorAdapter);if(monitor){monitorAdapter=std::make_shared<QMonitorAdapter>(*this,*monitor,cancelClearsAllItems);monitorAdapter->attach(monitorAdapter);}}
    /// Reference bridge for the selected nonnull source monitor builder path.
    /// @param monitor Borrowed monitor. @param cancelClearsAllItems Original policy.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java (C++ reference bridge)
    void setMonitor(TaskMonitor& monitor,bool cancelClearsAllItems){setMonitor(&monitor,cancelClearsAllItems);}
    /// Enqueue one complete Java HashSet collection before filling slots.
    /// @param items Source collection retaining Java hash traversal order.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void add(const ghidra::util::datastruct::JavaHashSet<I>& items){std::lock_guard guard(lock);auto iterator=items.iterator();while(iterator.hasNext())queue->push_back(iterator.next());tracker.itemsAdded(items.size());fillOpenProcessingSlots();}
    /// Enqueue a source collection in its supplied list order before filling slots.
    /// @param items Source ordered collection.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void add(const std::vector<I>& items){std::lock_guard guard(lock);queue->insert(queue->end(),items.begin(),items.end());tracker.itemsAdded(static_cast<std::int32_t>(items.size()));fillOpenProcessingSlots();}
    /// Add source iterator items, filling slots after every item as the distinct overload does.
    /// @tparam Iterator Source hasNext/next iterator. @param iterator Original item iterator.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    template<class Iterator>void addIterator(Iterator iterator){std::lock_guard guard(lock);while(iterator.hasNext()){queue->push_back(iterator.next());tracker.itemsAdded(1);fillOpenProcessingSlots();}}
    /// Offer original iterator items to this unbounded selected FIFO.
    /// @tparam Iterator Source hasNext/next iterator. @param iterator Original item iterator.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    template<class Iterator>void offer(Iterator iterator){addIterator(std::move(iterator));}
    /// Add one item and immediately fill original open processing slots.
    /// @param item Source item identity/value.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void add(I item){std::lock_guard guard(lock);queue->push_back(std::move(item));tracker.itemsAdded(1);fillOpenProcessingSlots();}
    /// Test original tracker completion equality.
    /// @return True when no pending or scheduled item remains.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    bool isEmpty(){return tracker.isDone();}
    /// Wait for all work and transfer the collected completion-order result list.
    /// @return Results, empty when collectResults is false.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    std::deque<std::shared_ptr<QResult<I,R>>> waitForResults(){std::lock_guard guard(lock);tracker.waitUntilDone();auto result=std::move(resultList);resultList={};return result;}
    /// Wait for one source result when collection was enabled.
    /// @return Next result or null when all work has completed without more results.
    /// @throws std::logic_error When result collection was disabled or a spurious wake has noresult.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    std::shared_ptr<QResult<I,R>> waitForNextResult(){if(!collectResults)throw std::logic_error("Can't wait for next result when not collecting results");std::lock_guard guard(lock);if(resultList.empty()){if(isEmpty())return nullptr;tracker.waitForNext();}if(resultList.empty())throw std::out_of_range("NoSuchElementException");auto result=resultList.front();resultList.pop_front();return result;}
    /// Wait until completed or a source worker error is observed; errors cancel remaining tasks.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void waitUntilDone(){std::lock_guard guard(lock);checkException();while(!isEmpty()){tracker.waitForNext();checkException();}}
    /// Wait once for the original timeout then transfer results accumulated so far.
    /// @param timeout Native duration corresponding to original timeout/TimeUnit.
    /// @return Newly collected results without repeating earlier returned results.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    std::deque<std::shared_ptr<QResult<I,R>>> waitForResults(std::chrono::nanoseconds timeout){std::lock_guard guard(lock);tracker.waitUntilDone(timeout);auto result=std::move(resultList);resultList={};return result;}
    /// Cancel all original pending/scheduled items.
    /// @param interruptRunningTasks Java interrupt request, propagated to future monitors.
    /// @return Pending items removed before pool submission.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    std::vector<I> cancelAllTasks(bool interruptRunningTasks){return cancelAllTasks([](const I&){return true;},interruptRunningTasks);}
    /// Cancel source predicate-selected tasks after snapshotting scheduled task identities.
    /// @param predicate Source match predicate. @param interruptRunningTasks Interrupt request.
    /// @return Removed pending items in original queue order.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    std::vector<I>cancelAllTasks(std::function<bool(I)> predicate,bool interruptRunningTasks){std::vector<std::shared_ptr<FutureTaskMonitor<I,R>>> tasks;std::vector<I> pending;{std::lock_guard guard(lock);pending=removeUnscheduledJobs(predicate);for(const auto& task:taskSet)if(predicate(task->getItem()))tasks.push_back(task);}for(const auto& task:tasks)task->cancel(interruptRunningTasks);return pending;}
    /// Remove all original pending items without cancelling scheduled tasks.
    /// @return Removed FIFO items.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    std::vector<I>removeUnscheduledJobs(){return removeUnscheduledJobs([](const I&){return true;});}
    /// Remove predicate-selected pending jobs and account for them before queue mutation.
    /// @param predicate Original predicate. @return Removed items in FIFO order.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    std::vector<I>removeUnscheduledJobs(std::function<bool(I)> predicate){std::vector<I> result;std::lock_guard guard(lock);for(const auto& item:*queue)if(predicate(item))result.push_back(item);tracker.neverStartedItemsRemoved(static_cast<std::int32_t>(result.size()));std::erase_if(*queue,[&](const I& item){return std::ranges::any_of(result,[&](const I& removed){return ghidra::util::datastruct::JavaObjectEqual<I>{}(item,removed);});});return result;}
    /// Cancel exactly the current scheduled snapshot, leaving pending queue entries intact.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void cancelScheduledJobs(){std::vector<std::shared_ptr<FutureTaskMonitor<I,R>>> tasks;{std::lock_guard guard(lock);tasks=taskSet;}for(const auto& task:tasks)task->cancel(true);}
    /// Cancel source work, shut private pools down when isPrivate says so, and discard results.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void dispose(){cancelAllTasks(true);if(threadPool->isPrivate())threadPool->shutdownNow();std::lock_guard guard(lock);resultList.clear();}
    /// Preserve original timed completion wait which does not call checkException.
    /// @param timeout Duration corresponding to source timeout/TimeUnit.
    /// @return Tracker completion state after its single wait.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    bool waitUntilDone(std::chrono::nanoseconds timeout){std::lock_guard guard(lock);tracker.waitUntilDone(timeout);return tracker.isDone();}
    /// Process one source FutureTaskMonitor completion in the original observable order.
    /// @param task Completed task identity. @param result Source immutable completion data.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void itemProcessed(FutureTaskMonitor<I,R>* task,const QResult<I,R>& result){if(itemListener)itemListener->itemProcessed(result);{std::lock_guard guard(lock);std::erase_if(taskSet,[&](const auto& t){return t.get()==task;});if(collectResults)resultList.push_back(std::make_shared<QResult<I,R>>(result));tracker.inProgressItemCompletedOrCancelled();fillOpenProcessingSlots();if(result.hasError()&&!unhandledException)unhandledException=result.getError();}auto listener=listenerSnapshot();if(listener)listener->taskEnded(task->getID(),task->getItem(),tracker.getTotalItemCount(),tracker.getCompletedItemCount());}
    /// Forward source worker progress to the current observer.
    /// @param id Task ID. @param item Source input. @param progress Current work.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void progressChanged(std::int64_t id,I item,std::int64_t progress){auto listener=listenerSnapshot();if(listener)listener->progressChanged(id,item,progress);}
    /// Forward source worker maximum changes.
    /// @param id Task ID. @param item Source input. @param maximum New maximum.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void maxProgressChanged(std::int64_t id,I item,std::int64_t maximum){auto listener=listenerSnapshot();if(listener)listener->maxProgressChanged(id,item,maximum);}
    /// Forward source worker indeterminate mode.
    /// @param id Task ID. @param item Source input. @param mode New mode.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void progressModeChanged(std::int64_t id,I item,bool mode){auto listener=listenerSnapshot();if(listener)listener->progressModeChanged(id,item,mode);}
    /// Forward nullable source worker text.
    /// @param id Task ID. @param item Source input. @param message Nullable message.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ConcurrentQ.java
    void progressMessageChanged(std::int64_t id,I item,std::optional<std::string> message){auto listener=listenerSnapshot();if(listener)listener->progressMessageChanged(id,item,std::move(message));}
};
}
