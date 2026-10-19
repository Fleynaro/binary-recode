/* ###
 * IP: GHIDRA
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 * 
 *      http://www.apache.org/licenses/LICENSE-2.0
 * 
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// C++23 translation of Ghidra/Framework/Generic/src/main/java/ghidra/util/datastruct/PriorityQueue.java
// Module purpose: Preserve the command queue's integer ordering and insertion
// order within a priority. Ghidra's task-list name sort is a separate operation;
// applying that sort to this queue would change equal-priority deferred commands.
export module analyzers_new.PriorityQueue;
import std;

export namespace ghidra::util::datastruct {

/// A Java TreeMap of LinkedList buckets translated to owning C++ ordered containers.
/// @tparam T Copyable command handle; use shared_ptr when Java object identity is required.
template <typename T>
class PriorityQueue final {
    /// Java-compatible size counter; updates retain defined two's-complement overflow semantics.
    std::int32_t size_{};
    /// Ascending priorities with FIFO insertion within each bucket.
    std::map<std::int32_t, std::deque<T>> tree_;

    /// Update the Java int size using unsigned arithmetic rather than undefined signed overflow.
    /// @param delta Signed adjustment, normally one or minus one.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/datastruct/PriorityQueue.java
    void incrementSize(std::int32_t delta) noexcept {
        size_ = std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(size_) + static_cast<std::uint32_t>(delta));
    }

public:
    /// Append an object to the end of its exact priority bucket.
    /// @param obj Handle whose ownership is retained by the queue until removal or clear.
    /// @param priority Signed ordering key; lower numbers are dequeued first.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/datastruct/PriorityQueue.java
    void add(T obj, std::int32_t priority) {
        tree_[priority].push_back(std::move(obj));
        incrementSize(1);
    }

    /// Read the original Java queue size counter without traversing buckets.
    /// @return Number of stored objects as a Java int.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/datastruct/PriorityQueue.java
    [[nodiscard]] std::int32_t size() const noexcept { return size_; }

    /// Use the original size-based emptiness predicate.
    /// @return True exactly when the Java-compatible size counter equals zero.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/datastruct/PriorityQueue.java
    [[nodiscard]] bool isEmpty() const noexcept { return size_ == 0; }

    /// Inspect the earliest inserted object in the smallest priority bucket.
    /// @return A copied handle, or nullopt for Java null when the queue is empty.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/datastruct/PriorityQueue.java
    [[nodiscard]] std::optional<T> getFirst() const {
        if (tree_.empty()) { return std::nullopt; }
        return tree_.begin()->second.front();
    }

    /// Inspect the smallest priority without removing its command.
    /// @return The signed priority, or nullopt for an empty queue.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/datastruct/PriorityQueue.java
    [[nodiscard]] std::optional<std::int32_t> getFirstPriority() const noexcept {
        if (tree_.empty()) { return std::nullopt; }
        return tree_.begin()->first;
    }

    /// Inspect the latest inserted object in the largest priority bucket.
    /// @return A copied handle, or nullopt for an empty queue.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/datastruct/PriorityQueue.java
    [[nodiscard]] std::optional<T> getLast() const {
        if (tree_.empty()) { return std::nullopt; }
        return tree_.rbegin()->second.back();
    }

    /// Inspect the largest priority without removing its command.
    /// @return The signed priority, or nullopt for an empty queue.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/datastruct/PriorityQueue.java
    [[nodiscard]] std::optional<std::int32_t> getLastPriority() const noexcept {
        if (tree_.empty()) { return std::nullopt; }
        return tree_.rbegin()->first;
    }

    /// Remove the first object at the smallest priority, deleting an emptied bucket.
    /// @return The retained command handle, or nullopt when there was no command.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/datastruct/PriorityQueue.java
    std::optional<T> removeFirst() {
        if (tree_.empty()) { return std::nullopt; }
        incrementSize(-1);
        auto bucket = tree_.begin();
        T result = std::move(bucket->second.front());
        bucket->second.pop_front();
        if (bucket->second.empty()) {
            // Empty buckets must disappear so getFirstPriority never exposes stale work.
            tree_.erase(bucket);
        }
        return result;
    }

    /// Remove the last object at the largest priority, deleting an emptied bucket.
    /// @return The retained command handle, or nullopt when there was no command.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/datastruct/PriorityQueue.java
    std::optional<T> removeLast() {
        if (tree_.empty()) { return std::nullopt; }
        incrementSize(-1);
        auto bucket = std::prev(tree_.end());
        T result = std::move(bucket->second.back());
        bucket->second.pop_back();
        if (bucket->second.empty()) { tree_.erase(bucket); }
        return result;
    }

    /// Release every queued handle and reset the original size counter.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/datastruct/PriorityQueue.java
    void clear() noexcept { size_ = 0; tree_.clear(); }
};

} // namespace ghidra::util::datastruct
