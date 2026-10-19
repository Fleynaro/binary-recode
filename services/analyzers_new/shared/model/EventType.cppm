/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: retain the domain-event identity contract independently of its
// enum family. IDs are compact and unique within a run; the original explicitly
// allows IDs to vary between runs, so portable traces must use event names.
export module analyzers_new.model:EventType;
import std;

export namespace ghidra::framework::model {
/// Immutable event category; enum instances have process lifetime.
class EventType {
public:
    /// Release custom event implementations through their interface.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/EventType.java
    virtual ~EventType() = default;
    /// @return Compact per-run identity allocated by the shared event ID generator.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/EventType.java
    virtual std::int32_t getId() const = 0;
    /// Expose Java enum text for portable diagnostics. @return Original enum identifier.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/EventType.java (Object/Enum.toString)
    virtual std::string_view toString() const = 0;
    /// Retain enum identity across record lifetimes. @return Owning native handle with the same event ID.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/EventType.java (Java object-reference lifetime bridge)
    virtual std::shared_ptr<const EventType> retain() const = 0;
    /// Compare original per-run identities. @param other Other event handle. @return Same source event identity.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/EventType.java (Java reference equality bridge)
    bool operator==(const EventType& other) const { return getId() == other.getId(); }
};
}
