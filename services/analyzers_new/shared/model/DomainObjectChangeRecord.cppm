/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: retain domain event type and old/new object references across
// deferred delivery. std::any carries primitive values or shared entity handles;
// it does not serialize or project away information consumed by analyzers.
export module analyzers_new.model:DomainObjectChangeRecord;
import std;
export import :EventType;
import :Address;

export namespace ghidra::framework::model {
/// Immutable change metadata whose entity handles can refer to subsequently mutated objects.
class DomainObjectChangeRecord {
    /// Owning copy of the immutable event identity; no stack enum handle can dangle.
    std::shared_ptr<const EventType> eventType;
    /// Nullable original old object; empty any represents Java null.
    std::any oldValue;
    /// Nullable original new object; shared pointers preserve entity reference identity.
    std::any newValue;
protected:
    /// Expose the runtime record class for the original getClass().getSimpleName() diagnostic.
    /// @return Native equivalent of the Java simple class name.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangeRecord.java
    virtual std::string_view className() const { return "DomainObjectChangeRecord"; }
    /// Render supported Java object values without fabricating unknown object diagnostics.
    /// @param object Nullable primitive or identity handle. @return Java-compatible supported text.
    /// @throws runtime_error If an object's toString implementation has not been translated.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangeRecord.java
    static std::string objectText(const std::any& object) {
        if (!object.has_value()) return "null";
        if (const auto value = std::any_cast<std::string>(&object)) return *value;
        if (const auto value = std::any_cast<std::int32_t>(&object)) return std::to_string(*value);
        if (const auto value = std::any_cast<std::int64_t>(&object)) return std::to_string(*value);
        if (const auto value = std::any_cast<bool>(&object)) return *value ? "true" : "false";
        if (const auto value = std::any_cast<ghidra::program::model::address::AddressPtr>(&object))
            return *value ? (*value)->toString() : "null";
        throw std::runtime_error("Domain event Object.toString dependency is not translated for this value type");
    }
public:
    /// Retain event-only metadata. @param eventType Nonnull event identity.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangeRecord.java
    explicit DomainObjectChangeRecord(const EventType& eventType) : DomainObjectChangeRecord(eventType, {}, {}) {}
    /// Preserve old/new references. @param eventType Nonnull original event identity.
    /// @param oldValue Nullable old object. @param newValue Nullable new object.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangeRecord.java
    DomainObjectChangeRecord(const EventType& eventType, std::any oldValue, std::any newValue)
        : eventType(eventType.retain()), oldValue(std::move(oldValue)), newValue(std::move(newValue)) {}
    /// Release typed record payloads through retained domain record handles.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangeRecord.java
    virtual ~DomainObjectChangeRecord() = default;
    /// @return Original event identity, whose lifetime is retained by this record.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangeRecord.java
    const EventType& getEventType() const { return *eventType; }
    /// @return Nullable old value, retaining any entity's shared identity handle.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangeRecord.java
    std::any getOldValue() const { return oldValue; }
    /// @return Nullable new value, retaining any entity's shared identity handle.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangeRecord.java
    std::any getNewValue() const { return newValue; }
    /// @return Original record diagnostic for supported value renderers; unsupported renderers fail explicitly.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectChangeRecord.java
    virtual std::string toString() const {
        auto result = std::string(className()) + ": event = " + std::string(eventType->toString());
        if (oldValue.has_value()) result += ", old = " + objectText(oldValue);
        if (newValue.has_value()) result += ", new = " + objectText(newValue);
        return result;
    }
};
}
