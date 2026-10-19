/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// Module purpose: Transfer ConcurrentQ's original item counters, completion
// conditions, ID allocation, and wait semantics using one shared recursive lock.
export module analyzers_new.concurrent:ProgressTracker;
import std;
export import :ReentrantLock;
export namespace generic::concurrent {
/// Queue progress state sharing the exact lock used by its owning ConcurrentQ.
class ProgressTracker final {
    /// Total submitted item count, including never-started cancellations.
    std::int64_t totalCount = 0;
    /// Number of submitted-to-pool items not yet reported back by their run method.
    std::int64_t inProgressCount = 0;
    /// Number completed or removed before execution.
    std::int64_t completedOrCancelledCount = 0;
    /// Monotonic wrapping Java long item identity counter.
    std::int64_t nextID = 0;
    /// Borrowed owning queue lock; it outlives the tracker.
    ReentrantLock& lock;
    /// Signals equality of completed and total item counts.
    ReentrantLock::Condition done;
    /// Signals every completed/cancelled item or never-started removal batch.
    ReentrantLock::Condition itemCompleted;
    /// Apply Java long counter addition without native signed overflow.
    /// @param a Current signed counter. @param b Signed increment.
    /// @return Two's-complement wrapping Java long result.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java
    static std::int64_t add(std::int64_t a, std::int64_t b) { return std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(a)+static_cast<std::uint64_t>(b)); }
public:
    /// Retain the owning queue's recursive lock and create its two conditions.
    /// @param lock Shared queue lock, retained by reference.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java
    explicit ProgressTracker(ReentrantLock& lock) : lock(lock), done(lock), itemCompleted(lock) {}
    /// Count a source insertion batch before filling processing slots.
    /// @param n Number of newly submitted items.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java
    void itemsAdded(std::int32_t n) { std::lock_guard guard(lock); totalCount = add(totalCount,n); }
    /// Count one item immediately before its FutureTaskMonitor is submitted.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java
    void itemStarted() { std::lock_guard guard(lock); inProgressCount = add(inProgressCount,1); }
    /// Complete one scheduled item, signal done if appropriate, then signal per-item waiters.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java
    void inProgressItemCompletedOrCancelled() { std::lock_guard guard(lock); completedOrCancelledCount=add(completedOrCancelledCount,1); inProgressCount=add(inProgressCount,-1); if (isDone()) done.signalAll(); itemCompleted.signalAll(); }
    /// Count removed pending items without decrementing scheduled in-progress items.
    /// @param n Number removed before submission to the pool.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java
    void neverStartedItemsRemoved(std::int32_t n) { std::lock_guard guard(lock); completedOrCancelledCount=add(completedOrCancelledCount,n); if(isDone()) done.signalAll(); itemCompleted.signalAll(); }
    /// Read completed/cancelled item count under the common lock.
    /// @return Source completed count.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java
    std::int64_t getCompletedItemCount() { std::lock_guard guard(lock); return completedOrCancelledCount; }
    /// Read total item count under the common lock.
    /// @return Source total count.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java
    std::int64_t getTotalItemCount() { std::lock_guard guard(lock); return totalCount; }
    /// Read scheduled in-progress count under the common lock.
    /// @return Source in-progress count.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java
    std::int64_t getItemsInProgressCount() { std::lock_guard guard(lock); return inProgressCount; }
    /// Test exact count equality rather than greater-than-or-equal completion.
    /// @return True when all submitted items have been reported complete/cancelled.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java
    bool isDone() { std::lock_guard guard(lock); return completedOrCancelledCount==totalCount; }
    /// Wait in the source predicate loop, releasing every recursive lock hold per await.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java
    void waitUntilDone() { std::lock_guard guard(lock); while(!isDone()) done.await(); }
    /// Wait once when work remains; source callers own any required predicate loop.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java
    void waitForNext() { std::lock_guard guard(lock); if(!isDone()) itemCompleted.await(); }
    /// Preserve the source's single timed await rather than converting it to a deadline loop.
    /// @param timeout Duration corresponding to original timeout and TimeUnit arguments.
    /// @return Completion state after the wait or a spurious wakeup.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java
    bool waitUntilDone(std::chrono::nanoseconds timeout) { std::lock_guard guard(lock); if(!isDone()) done.await(timeout); return isDone(); }
    /// Allocate the next original signed long task identity under the queue lock.
    /// @return Counter after increment, first ID one.
    /// Original: Ghidra/Framework/Generic/src/main/java/generic/concurrent/ProgressTracker.java
    std::int64_t getNextID() { std::lock_guard guard(lock); nextID=add(nextID,1); return nextID; }
};
}
