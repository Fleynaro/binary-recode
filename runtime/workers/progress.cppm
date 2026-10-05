// Module purpose: This module provides a bounded operation-scoped progress channel so background work can report useful
// updates without unbounded accumulation.
export module recode.runtime.workers.progress;

import std;

export namespace recode::runtime::workers {

/// Carries bounded progress information without borrowing a caller-owned sink.
struct ProgressUpdate {
    /// Number of work units completed by the associated operation.
    std::uint64_t completed{};
    /// Total work units expected for the associated operation.
    std::uint64_t total{};
    /// Current operation phase reported to progress subscribers.
    std::string phase;
};

/// Stores a bounded, thread-safe progress queue owned by one operation.
class ProgressChannel final {
public:
    /// Constructs a channel with a fixed maximum number of retained updates.
    /// @param capacity Maximum number of progress updates retained by this channel.
    explicit ProgressChannel(std::size_t capacity = 64) : capacity_(capacity) {}

    /// Adds an update, dropping the oldest update when the bounded queue is full.
    /// @param update Progress update to publish to subscribers.
    void publish(ProgressUpdate update) {
        std::scoped_lock lock(mutex_);
        if (updates_.size() == capacity_)
            updates_.pop_front();
        updates_.push_back(std::move(update));
    }

    /// Returns all currently retained updates in publication order.
    [[nodiscard]] std::vector<ProgressUpdate> drain() {
        std::scoped_lock lock(mutex_);
        std::vector<ProgressUpdate> result(updates_.begin(), updates_.end());
        updates_.clear();
        return result;
    }

private:
    /// Maximum number of progress updates retained before the oldest update is dropped.
    std::size_t capacity_;
    /// Mutex that protects the associated mutable state from concurrent access.
    std::mutex mutex_;
    /// The updates associated with this progress channel.
    std::deque<ProgressUpdate> updates_;
};

} // namespace recode::runtime::workers
