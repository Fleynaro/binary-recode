// Module purpose: Preserve Java ReentrantLock/Condition's complete recursive
// hold release during await. A raw std::recursive_mutex with condition_variable
// releases only one hold and would deadlock ConcurrentQ's nested tracker waits.
export module analyzers_new.concurrent:ReentrantLock;
import std;
export namespace generic::concurrent {
/// Native lock analogue used only by the translated queue and its tracker.
class ReentrantLock {
    /// Recursive mutual exclusion for all queue/tracker state.
    std::recursive_mutex mutex_;
    /// Per-thread hold counts, needed because Java Condition releases every hold.
    inline static thread_local std::unordered_map<const ReentrantLock*, std::uint32_t> depths;
public:
    /// Acquire one recursive hold; Java nonfair lock ordering is intentionally unspecified.
    /// Original dependency: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java (java.util.concurrent.locks.ReentrantLock)
    void lock() { mutex_.lock(); ++depths[this]; }
    /// Acquire using the source API name; native interrupt integration is separate.
    /// Original dependency: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java (ReentrantLock.lockInterruptibly)
    void lockInterruptibly() { lock(); }
    /// Release one owned recursive hold.
    /// @throws std::logic_error When the current thread does not own this lock.
    /// Original dependency: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java (ReentrantLock.unlock)
    void unlock() {
        auto found = depths.find(this);
        if (found == depths.end() || found->second == 0) throw std::logic_error("IllegalMonitorStateException");
        if (--found->second == 0) depths.erase(found);
        mutex_.unlock();
    }
    /// Read this thread's recursive hold count without reading another thread's state.
    /// @return Number of holds owned by the current thread.
    /// Original dependency: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java (Condition await contract)
    std::uint32_t getHoldCount() const { auto found = depths.find(this); return found == depths.end() ? 0 : found->second; }

    /// Condition analogue retaining one owning ReentrantLock identity.
    class Condition final {
        /// Lock whose complete recursive hold count await releases and restores.
        ReentrantLock& owner;
        /// Native condition primitive; wakeups are allowed to be spurious as in Java.
        std::condition_variable_any condition;
        /// Lockable adapter used by condition_variable_any to release every source hold.
        class FullReleaseLock final {
            /// Original lock retained through the synchronous wait.
            ReentrantLock& owner;
            /// Recursive hold count captured immediately before waiting.
            std::uint32_t count;
        public:
            /// Retain the caller's current complete ownership depth.
            /// @param owner Already-owned source lock.
            /// Original dependency: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java (Condition.await)
            explicit FullReleaseLock(ReentrantLock& owner) : owner(owner), count(owner.getHoldCount()) {
                if (count == 0) throw std::logic_error("IllegalMonitorStateException");
            }
            /// Restore exactly the holds relinquished before the wait.
            /// Original dependency: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java (Condition.await reacquisition)
            void lock() { for (std::uint32_t i = 0; i < count; ++i) owner.lock(); }
            /// Release all owned recursive holds atomically with native wait registration.
            /// Original dependency: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java (Condition.await release)
            void unlock() { for (std::uint32_t i = 0; i < count; ++i) owner.unlock(); }
        };
    public:
        /// Associate a condition with its source recursive lock.
        /// @param owner Lock that must be held when awaiting or signalling.
        /// Original dependency: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java (ReentrantLock.newCondition)
        explicit Condition(ReentrantLock& owner) : owner(owner) {}
        /// Wait once, restoring the complete recursive ownership depth.
        /// Original dependency: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java (Condition.await)
        void await() {
            FullReleaseLock adapter(owner);
            std::unique_lock lock(adapter, std::adopt_lock);
            condition.wait(lock);
            lock.release(); // Outer source lock guards still own every restored hold.
        }
        /// Wait once for the supplied duration, without adding a source-absent predicate loop.
        /// @param timeout Native duration corresponding to Java timeout/TimeUnit.
        /// Original dependency: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java (Condition.await(timeout,unit))
        void await(std::chrono::nanoseconds timeout) {
            FullReleaseLock adapter(owner);
            std::unique_lock lock(adapter, std::adopt_lock);
            condition.wait_for(lock, timeout);
            lock.release();
        }
        /// Wake all waiters while preserving the source monitor-ownership precondition.
        /// Original dependency: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java (Condition.signalAll)
        void signalAll() { if (owner.getHoldCount() == 0) throw std::logic_error("IllegalMonitorStateException"); condition.notify_all(); }
    };
};
}
