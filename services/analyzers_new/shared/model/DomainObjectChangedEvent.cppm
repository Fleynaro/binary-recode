/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: retain a transient ordered batch of persistent change-record
// handles and the source's event-ID presence index. Native Program owns the source
// domain object's lifetime; listeners retain individual record handles if needed.
export module analyzers_new.model:DomainObjectChangedEvent;
import std;
export import :DomainObjectChangeRecord;

export namespace ghidra::framework::model {
/// One transient immutable delivery batch; records may outlive this envelope.
class DomainObjectChangedEvent {
    /// Borrowed source domain identity, valid through listener delivery.
    void* source;
    /// Ordered shallow record snapshot; shared records retain affected entity identities.
    std::vector<std::shared_ptr<DomainObjectChangeRecord>> subEvents;
    /// Compact presence index, grown on demand as in BitSet.
    std::vector<bool> eventBits = std::vector<bool>(255, false);
public:
    /// Capture a delivery batch. @param src Nonnull source retained by the dispatching Program.
    /// @param subEvents Ordered records; native batches are immutable after construction.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangedEvent.java
    DomainObjectChangedEvent(void* src, std::vector<std::shared_ptr<DomainObjectChangeRecord>> subEvents)
        : source(src), subEvents(std::move(subEvents)) {
        if (src == nullptr) throw std::invalid_argument("null source");
        for (const auto& record : this->subEvents) {
            const auto id = record->getEventType().getId();
            if (id < 0) throw std::out_of_range("Negative event bit index");
            if (static_cast<std::size_t>(id) >= eventBits.size()) eventBits.resize(static_cast<std::size_t>(id) + 1);
            eventBits[static_cast<std::size_t>(id)] = true;
        }
    }
    /// @return Borrowed domain identity; native language bridge for EventObject.getSource.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangedEvent.java
    void* getSource() const { return source; }
    /// @return Number of records in the original delivery order.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangedEvent.java
    int numRecords() const { return static_cast<int>(subEvents.size()); }
    /// Query the original presence index. @param eventType Nonnull source identity. @return Whether it occurs.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangedEvent.java
    bool contains(const EventType& eventType) const {
        const auto id = eventType.getId();
        if (id < 0) throw std::out_of_range("Negative event bit index");
        return static_cast<std::size_t>(id) < eventBits.size() && eventBits[static_cast<std::size_t>(id)];
    }
    /// Query multiple identities in order. @param types Borrowed source identities. @return True on the first match.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangedEvent.java
    bool contains(std::initializer_list<std::reference_wrapper<const EventType>> types) const {
        for (const auto& type : types) if (contains(type.get())) return true;
        return false;
    }
    /// Preserve the deprecated alias. @param eventType Original identity. @return Presence bit.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangedEvent.java
    bool containsEvent(const EventType& eventType) const { return contains(eventType); }
    /// Index an ordered record. @param i Zero-based original record number. @return Retained record handle.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangedEvent.java
    std::shared_ptr<DomainObjectChangeRecord> getChangeRecord(int i) const { return subEvents.at(static_cast<std::size_t>(i)); }
    /// @return Immutable native range for the source's ordered iterator traversal.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangedEvent.java
    const std::vector<std::shared_ptr<DomainObjectChangeRecord>>& iterator() const { return subEvents; }
    /// Visit matches in original order. @param type Identity filter. @param consumer Synchronous callback.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangedEvent.java
    void forEach(const EventType& type, const std::function<void(std::shared_ptr<DomainObjectChangeRecord>)>& consumer) const {
        if (!contains(type)) return;
        for (const auto& record : subEvents) if (record->getEventType() == type) consumer(record);
    }
    /// Find the first matching record. @param eventType Source identity. @return Owning record handle or null.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangedEvent.java
    std::shared_ptr<DomainObjectChangeRecord> findFirst(const EventType& eventType) const {
        for (const auto& record : subEvents) if (record->getEventType() == eventType) return record;
        return nullptr;
    }
};
}
