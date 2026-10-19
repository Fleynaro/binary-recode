/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: Preserve the source FutureTask-backed per-item TaskMonitor.
// Cancellation makes Future.get unavailable immediately, but actual ConcurrentQ
// completion is reported after run() returns, as the real source body specifies.
// The worker owns its queue through a shared reference so failure/cancellation
// cannot let native Program-capturing callbacks outlive their task storage.
export module analyzers_new.concurrent:FutureTaskMonitor;
import std;
export import :QResult;
export namespace generic::concurrent {
using ghidra::util::task::TaskMonitor;
using ghidra::util::task::CancelledListener;
using ghidra::util::exception::CancelledException;

/// Source Future.get wrapper retaining the original callback cause.
class ExecutionException:public std::runtime_error {
    /// Original worker exception identity.
    std::exception_ptr cause;
public:
    /// Preserve the source future execution-error category.
    /// @param cause Original callback exception retained for diagnostic inspection.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java (FutureTask.get dependency)
    explicit ExecutionException(std::exception_ptr cause):std::runtime_error("ExecutionException"),cause(std::move(cause)){}
    /// Expose the original callback error.
    /// @return Retained source cause.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java (ExecutionException.getCause dependency)
    std::exception_ptr getCause()const{return cause;}
};

/// Source task/future/monitor identity used by one ConcurrentQ item.
/// @tparam I Item type. @tparam R Callback result type.
template<class I,class R>class FutureTaskMonitor final:public TaskMonitor {
    /// Retained parent queue while the submitted worker runs or is pending in its pool.
    std::shared_ptr<ConcurrentQ<I,R>> queue;
    /// Source callable already bound to its item/monitor by the queue.
    std::function<R()> callable;
    /// Original submitted item identity/value.
    const I item;
    /// Source tracker ID, first task one.
    const std::int64_t id;
    /// Lock protects native counterparts of source volatile fields/future state.
    mutable std::recursive_mutex mutex;
    /// Signals source future completion/cancellation for get().
    std::condition_variable_any completed;
    /// Source nullable last worker message.
    std::optional<std::string> lastMessage;
    /// Source current worker progress, initially zero.
    std::int64_t currentProgress=0;
    /// Source current worker maximum, initially zero.
    std::int64_t maxProgress=0;
    /// Source single listener or chained listener tree, retained strongly.
    std::shared_ptr<CancelledListener> cancelledListener;
    /// Source worker indeterminate display state.
    bool indeterminate=false;
    /// Whether one native worker has entered FutureTask.run already.
    bool started=false;
    /// Whether source future completion/cancellation has become observable.
    bool done=false;
    /// Permanent source future cancellation state, independent of monitor enablement.
    bool cancelledState=false;
    /// Successful callback result; ignored when cancelled before publication.
    R result{};
    /// Original callback exception before Future.get wraps it.
    std::exception_ptr error;

    /// Source ordered cancellation listener chain, including its exact removal branches.
    class ChainedCancelledListener final:public CancelledListener {
        /// First source listener/subchain, invoked before the second.
        std::shared_ptr<CancelledListener> listener1;
        /// Second source listener/subchain.
        std::shared_ptr<CancelledListener> listener2;
        /// Native publication lock corresponding to source volatile listener references.
        std::recursive_mutex mutex;
    public:
        /// Retain both source listener identities in order.
        /// @param listener1 Prior listener/subchain. @param listener2 Newly added listener.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
        ChainedCancelledListener(std::shared_ptr<CancelledListener> listener1,std::shared_ptr<CancelledListener> listener2):listener1(std::move(listener1)),listener2(std::move(listener2)){}
        /// Remove according to the original tree-identity branches.
        /// @param listener Exact listener identity to remove.
        /// @return Replacement child or this chain identity, supplied by owner.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
        std::shared_ptr<CancelledListener> removeListener(const std::shared_ptr<CancelledListener>& listener,const std::shared_ptr<CancelledListener>& self){std::lock_guard guard(mutex);if(listener1==listener)return listener2;else if(listener2==listener)return listener1;if(auto chain=std::dynamic_pointer_cast<ChainedCancelledListener>(listener1))listener1=chain->removeListener(listener,listener1);if(auto chain=std::dynamic_pointer_cast<ChainedCancelledListener>(listener2))listener2=chain->removeListener(listener,listener2);return self;}
        /// Notify source listeners in the original ordered tree traversal.
        /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
        void cancelled()override{std::shared_ptr<CancelledListener> a,b;{std::lock_guard guard(mutex);a=listener1;b=listener2;}a->cancelled();b->cancelled();}
    };
public:
    /// Bind the queue/callable/item/ID without starting the task.
    /// @param queue Parent queue retained until execution completes.
    /// @param callable Result-producing source callback wrapper.
    /// @param item Source input identity. @param id Original tracker task ID.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    FutureTaskMonitor(std::shared_ptr<ConcurrentQ<I,R>> queue,std::function<R()> callable,I item,std::int64_t id):queue(std::move(queue)),callable(std::move(callable)),item(std::move(item)),id(id){}
    /// Expose original input identity/value.
    /// @return Source submitted item.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    I getItem()const{return item;}
    /// Expose source task identity.
    /// @return Signed long tracker ID.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    std::int64_t getID()const{return id;}
    /// Run the original future, then report one QResult through the queue callback.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    void run(){
        bool execute=false;{std::lock_guard guard(mutex);if(!started&&!done){started=true;execute=true;}}
        if(execute){R answer{};std::exception_ptr failure;try{answer=callable();}catch(...){failure=std::current_exception();}{std::lock_guard guard(mutex);if(!done){result=std::move(answer);error=std::move(failure);done=true;completed.notify_all();}}}
        QResult<I,R> answer(item,*this);
        queue->itemProcessed(this,answer);
        // Removing this task from taskSet breaks the queue/task ownership cycle;
        // a client retaining this monitor still retains its original parent queue.
    }
    /// Read one source future result, preserving cancellation/execution error categories.
    /// @return Successful callback result.
    /// @throws CancellationException For future cancellation.
    /// @throws ExecutionException For a callback failure.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java (FutureTask.get dependency)
    R get(){std::unique_lock guard(mutex);completed.wait(guard,[&](){return done;});if(cancelledState)throw CancellationException();if(error)throw ExecutionException(error);return result;}
    /// Update source worker maximum then notify the queue.
    /// @param max Original signed maximum, without new clamping.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    void setMaximum(std::int64_t max)override{{std::lock_guard guard(mutex);maxProgress=max;}queue->maxProgressChanged(id,item,max);}
    /// Increment worker progress with Java wrapping and notify the queue.
    /// @param incrementAmount Original signed increment.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    void incrementProgress(std::int64_t incrementAmount)override{std::int64_t current;{std::lock_guard guard(mutex);currentProgress=std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(currentProgress)+static_cast<std::uint64_t>(incrementAmount));current=currentProgress;}queue->progressChanged(id,item,current);}
    /// Set current worker progress without implicit cancellation checking.
    /// @param value Original signed progress.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    void setProgress(std::int64_t value)override{{std::lock_guard guard(mutex);currentProgress=value;}queue->progressChanged(id,item,value);}
    /// Throw only when this task's permanent future cancellation flag is set.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    void checkCancelled()override{if(isCancelled())throw CancelledException();}
    /// Store and forward nullable source worker text.
    /// @param message Nullable source message.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    void setMessage(std::optional<std::string> message)override{{std::lock_guard guard(mutex);lastMessage=message;}queue->progressMessageChanged(id,item,std::move(message));}
    /// Read last nullable worker text.
    /// @return Original stored message, initially null.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    std::optional<std::string> getMessage()const override{std::lock_guard guard(mutex);return lastMessage;}
    /// Reset progress/max and notify maximum before progress as the source specifies.
    /// @param max Original signed maximum.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    void initialize(std::int64_t max)override{{std::lock_guard guard(mutex);currentProgress=0;maxProgress=max;}queue->maxProgressChanged(id,item,max);queue->progressChanged(id,item,0);}
    /// Read worker maximum. @return Last original maximum.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    std::int64_t getMaximum()const override{std::lock_guard guard(mutex);return maxProgress;}
    /// Preserve the source intentional display no-op.
    /// @param showProgressValue Source request, ignored exactly as in Java.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    void setShowProgressValue(bool showProgressValue)override{}
    /// Store and notify source indeterminate display mode.
    /// @param value Source new mode.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    void setIndeterminate(bool value)override{{std::lock_guard guard(mutex);indeterminate=value;}queue->progressModeChanged(id,item,value);}
    /// Read worker indeterminate mode. @return Original stored mode.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    bool isIndeterminate()const override{std::lock_guard guard(mutex);return indeterminate;}
    /// Read worker progress. @return Original signed counter.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    std::int64_t getProgress()const override{std::lock_guard guard(mutex);return currentProgress;}
    /// Cancel the future and always notify the current cancellation listener, even on false.
    /// @param mayInterruptIfRunning Source interrupt request; native callbacks stop cooperatively.
    /// @return Whether cancellation changed the future state.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    bool cancel(bool mayInterruptIfRunning){bool changed;std::shared_ptr<CancelledListener> listener;{std::lock_guard guard(mutex);changed=!done;if(changed){cancelledState=true;done=true;completed.notify_all();}listener=cancelledListener;}if(listener)listener->cancelled();return changed;}
    /// Preserve source monitor cancel as cancel(true).
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    void cancel()override{cancel(true);}
    /// Read the source future cancellation flag.
    /// @return True permanently after accepted future cancellation.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java (FutureTask.isCancelled dependency)
    bool isCancelled()const override{std::lock_guard guard(mutex);return cancelledState;}
    /// Preserve source always-cancellable monitor behavior despite client requests.
    /// @param enable Source request intentionally ignored by this monitor.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    void setCancelEnabled(bool enable)override{}
    /// Preserve source constant cancellation enablement.
    /// @return True for every future-task monitor.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    bool isCancelEnabled()const override{return true;}
    /// Reject resetting permanent future cancellation, exactly as the source.
    /// @throws std::logic_error Mapping of UnsupportedOperationException.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    void clearCancelled()override{throw std::logic_error("UnsupportedOperationException");}
    /// Chain strong source listeners in registration order.
    /// @param listener Original listener identity, retained by the future.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    void addCancelledListener(const std::shared_ptr<CancelledListener>& listener)override{std::lock_guard guard(mutex);if(!cancelledListener)cancelledListener=listener;else cancelledListener=std::make_shared<ChainedCancelledListener>(cancelledListener,listener);}
    /// Remove the exact listener identity through original chained-tree branches.
    /// @param listener Previously registered identity.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/FutureTaskMonitor.java
    void removeCancelledListener(const std::shared_ptr<CancelledListener>& listener)override{std::lock_guard guard(mutex);if(cancelledListener==listener)cancelledListener.reset();else if(auto chain=std::dynamic_pointer_cast<ChainedCancelledListener>(cancelledListener))cancelledListener=chain->removeListener(listener,cancelledListener);}
};
}
