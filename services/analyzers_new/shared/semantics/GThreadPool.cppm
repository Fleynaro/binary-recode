/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: Transfer named pool registry and task-count-driven core sizing
// onto a native FIFO executor. Logical core size may shrink while workers remain
// alive for the original fifteen-second surplus timeout. Captured OTel context
// crosses every worker submission boundary without adding artificial item spans.
export module analyzers_new.concurrent:GThreadPool;
import std;
export import :SystemUtilities;
import recode.observability.telemetry;
export namespace generic::concurrent {
/// Original named pool facade; source factories retain registry identity.
class GThreadPool final {
    /// Original surplus-worker timeout in seconds.
    static constexpr std::int64_t DEFAULT_KEEP_ALIVE=15;
    /// Source map; even getPrivateThreadPool construction inserts its name.
    inline static std::unordered_map<std::string,std::shared_ptr<GThreadPool>> sharedPoolMap;
    /// Native-safe serialization around registry access.
    inline static std::recursive_mutex registryMutex;
    /// Source name supplies registry key and logical worker-name prefix.
    const std::string name;
    /// Original specialized executor semantics with native lifetime management.
    class GThreadPoolExecutor final {
        /// Source logical maximum; does not forcibly terminate existing workers.
        std::int32_t maxThreadCount=ghidra::util::SystemUtilities::getDefaultThreadPoolSize();
        /// Source minimum retained without prestarting workers.
        std::int32_t minThreadCount=0;
        /// Original atomic submitted-minus-afterExecute count.
        std::atomic<std::int32_t> taskCount{0};
        /// Protects executor FIFO, logical core size and worker count.
        std::mutex mutex;
        /// Wake workers for newly queued work, changed core size, or shutdown.
        std::condition_variable condition;
        /// Native LinkedBlockingQueue analogue retaining source FIFO order.
        std::deque<std::function<void()>> pending;
        /// Retains joinable workers until source pool native destruction.
        std::vector<std::thread> workers;
        /// ThreadPoolExecutor logical core size updated by grow/shrink methods.
        std::int32_t corePoolSize=0;
        /// Actual live worker count; surplus workers may still consume queued jobs.
        std::int32_t liveWorkers=0;
        /// Reject submissions and discard pending work after shutdownNow.
        bool stopping=false;
        /// Borrowed parent name, retained for every executor worker lifetime.
        const std::string& name;
        /// Source name-prefix test analogue for work submitted from a pool worker.
        inline static thread_local std::string currentWorkerName;
        /// Start one worker while executor state is already locked.
        /// @param first Optional directly assigned initial runnable.
        /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java (ThreadPoolExecutor worker bridge)
        void addWorker(std::function<void()> first={}){++liveWorkers;try{workers.emplace_back([this,first=std::move(first)]()mutable{runWorker(std::move(first));});}catch(...){--liveWorkers;throw;}}
        /// Execute assigned/FIFO work, timing out only workers above logical core size.
        /// @param task Optional direct first runnable.
        /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java (ThreadPoolExecutor worker bridge)
        void runWorker(std::function<void()> task){
            currentWorkerName=name+"-worker";
            for(;;){
                if(!task){std::unique_lock guard(mutex);while(pending.empty()&&!stopping){if(liveWorkers>corePoolSize){if(condition.wait_for(guard,std::chrono::seconds(DEFAULT_KEEP_ALIVE))==std::cv_status::timeout&&pending.empty()&&liveWorkers>corePoolSize){--liveWorkers;return;}}else condition.wait(guard);}if(stopping){--liveWorkers;return;}task=std::move(pending.front());pending.pop_front();}
                std::exception_ptr error;try{task();}catch(...){error=std::current_exception();}task={};afterExecute();
                if(error){std::lock_guard guard(mutex);--liveWorkers;if(!stopping&&(!pending.empty()||liveWorkers<corePoolSize))addWorker();return;}
            }
        }
        /// Increment source task count before deciding whether to increase core size.
        /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
        void growPoolIfNeeded(){auto old=taskCount.fetch_add(1);auto count=std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(old)+1U);std::lock_guard guard(mutex);if(corePoolSize>=maxThreadCount)return;if(isCurrentThreadInThisThreadPool())count=std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(count)-1U);if(count>corePoolSize){++corePoolSize;while(liveWorkers<corePoolSize&&!pending.empty())addWorker();}}
        /// Apply source Thread.currentThread().getName().startsWith(name).
        /// @return Whether the logical native worker name has this source prefix.
        /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
        bool isCurrentThreadInThisThreadPool(){return currentWorkerName.starts_with(name);}
        /// Decrement source task count and lower logical core size when less busy.
        /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
        void shrinkPoolIfNotBusy(){auto old=taskCount.fetch_sub(1);auto count=std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(old)-1U);std::lock_guard guard(mutex);if(corePoolSize<=minThreadCount)return;if(count<corePoolSize){--corePoolSize;condition.notify_all();}}
    public:
        /// Construct zero-core executor with original sizing defaults.
        /// @param name Parent source name retained by reference.
        /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
        explicit GThreadPoolExecutor(const std::string& name):name(name){}
        /// Stop workers before releasing storage they access.
        /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java (native lifetime bridge)
        ~GThreadPoolExecutor(){shutdownNow();for(auto& t:workers)if(t.joinable())t.join();}
        /// Read source minimum setting. @return Original logical minimum.
        /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
        std::int32_t getMinThreadCount(){std::lock_guard guard(mutex);return minThreadCount;}
        /// Set original minimum. @param n Requested count, clamped to zero.
        /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
        void setMinThreadCount(std::int32_t n){std::lock_guard guard(mutex);minThreadCount=std::max(n,0);}
        /// Read source maximum setting. @return Original logical maximum.
        /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
        std::int32_t getMaxThreadCount(){std::lock_guard guard(mutex);return maxThreadCount;}
        /// Set original maximum. @param n Requested count, clamped to one.
        /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
        void setMaxThreadCount(std::int32_t n){std::lock_guard guard(mutex);maxThreadCount=std::max(n,1);}
        /// Run source growth before native direct assignment/FIFO enqueue.
        /// @param command Runnable retained until execution or shutdown removal.
        /// @throws std::runtime_error For source rejected execution after shutdown.
        /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
        void execute(std::function<void()> command){growPoolIfNeeded();std::lock_guard guard(mutex);if(stopping)throw std::runtime_error("RejectedExecutionException: executor is shut down");if(liveWorkers<corePoolSize)addWorker(std::move(command));else{pending.push_back(std::move(command));if(liveWorkers==0)addWorker();condition.notify_one();}}
        /// Retain source post-execution shrink ordering.
        /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
        void afterExecute(){shrinkPoolIfNotBusy();}
        /// Reject future submissions/drop queued work; running callbacks remain cooperative.
        /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java (ThreadPoolExecutor.shutdownNow bridge)
        void shutdownNow(){std::lock_guard guard(mutex);stopping=true;pending.clear();condition.notify_all();}
    };
    /// Same executor identity returned by both source view getters.
    std::shared_ptr<GThreadPoolExecutor> executor;
    /// Construct source pool; factories publish the required constructor map side effect.
    /// @param name Original pool name.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
    explicit GThreadPool(std::string name):name(std::move(name)),executor(std::make_shared<GThreadPoolExecutor>(this->name)){}
public:
    /// Construct a distinct pool and register it even through the source private factory.
    /// @param name Original registry key. @return New pool identity.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
    static std::shared_ptr<GThreadPool> getPrivateThreadPool(std::string name){std::lock_guard guard(registryMutex);auto p=std::shared_ptr<GThreadPool>(new GThreadPool(name));sharedPoolMap[std::move(name)]=p;return p;}
    /// Reuse or construct the named registry entry.
    /// @param name Case-sensitive original name. @return Retained shared identity.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
    static std::shared_ptr<GThreadPool> getSharedThreadPool(const std::string& name){std::lock_guard guard(registryMutex);auto i=sharedPoolMap.find(name);return i==sharedPoolMap.end()?getPrivateThreadPool(name):i->second;}
    /// Execute a runnable through its named shared pool.
    /// @param poolName Registry key. @param r Runnable work. @return Completion future.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
    static std::shared_future<void> runAsync(const std::string& poolName,std::function<void()> r){return getSharedThreadPool(poolName)->submit(std::move(r));}
    /// Set source maximum. @param n Requested maximum passed to its original clamp.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
    void setMaxThreadCount(std::int32_t n){executor->setMaxThreadCount(n);}
    /// Read source minimum. @return Original logical count.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
    std::int32_t getMinThreadCount(){return executor->getMinThreadCount();}
    /// Set source minimum. @param n Requested logical minimum.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
    void setMinThreadCount(std::int32_t n){executor->setMinThreadCount(n);}
    /// Read source maximum used by queue slot bounds. @return Original logical count.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
    std::int32_t getMaxThreadCount(){return executor->getMaxThreadCount();}
    /// Submit a real FutureTaskMonitor preserving its run callback semantics.
    /// @tparam Task Source task type. @param task Shared task owner.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
    template<class Task>void submit(std::shared_ptr<Task> task){auto context=recode::observability::telemetry::capture_context();executor->execute([task=std::move(task),context=std::move(context)](){recode::observability::telemetry::ContextScope scope(context);task->run();});}
    /// Submit source runnable and capture its exception in a future.
    /// @param task Runnable to execute. @return Shared completion future.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
    std::shared_future<void> submit(std::function<void()> task){auto promise=std::make_shared<std::promise<void>>();auto result=promise->get_future().share();auto context=recode::observability::telemetry::capture_context();executor->execute([task=std::move(task),promise,context=std::move(context)](){recode::observability::telemetry::ContextScope scope(context);try{task();promise->set_value();}catch(...){promise->set_exception(std::current_exception());}});return result;}
    /// Submit source callable with a result type.
    /// @tparam T Result type. @param task Callable. @return Shared result/exception future.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
    template<class T>std::shared_future<T> submitCallable(std::function<T()> task){auto promise=std::make_shared<std::promise<T>>();auto result=promise->get_future().share();auto context=recode::observability::telemetry::capture_context();executor->execute([task=std::move(task),promise,context=std::move(context)](){recode::observability::telemetry::ContextScope scope(context);try{promise->set_value(task());}catch(...){promise->set_exception(std::current_exception());}});return result;}
    /// Submit runnable with the explicit original return object.
    /// @tparam T Return type. @param task Runnable. @param result Returned after success.
    /// @return Shared source result/exception future.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
    template<class T>std::shared_future<T>submit(std::function<void()> task,T result){return submitCallable<T>([task=std::move(task),result=std::move(result)](){task();return result;});}
    /// Shut the underlying executor down immediately as requested by source callers.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
    void shutdownNow(){executor->shutdownNow();}
    /// Preserve the original map-name private check and its factory quirk.
    /// @return Whether registry no longer contains this pool name.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
    bool isPrivate(){std::lock_guard guard(registryMutex);return !sharedPoolMap.contains(name);}
    /// Expose source executor identity. @return Shared original executor.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
    auto getExecutor(){return executor;}
    /// Expose the same executor service identity. @return Shared original executor.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/concurrent/GThreadPool.java
    auto getExecutorService(){return executor;}
};
}
