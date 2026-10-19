/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: retain the original inclusive affected address endpoints and
// mutable entity identity on top of domain old/new values. Records remain valid
// after the transient notification that delivered them, as required by Ghidra.
export module analyzers_new.model:ProgramChangeRecord;
import std;
export import :DomainObjectChangeRecord;
export import :ProgramEvent;
export import :Address;

export namespace ghidra::program::util {
/// Immutable event envelope; shared payload objects preserve Java reference semantics.
class ProgramChangeRecord : public ghidra::framework::model::DomainObjectChangeRecord {
    /// First affected address, nullable when this event is not address-scoped.
    model::address::AddressPtr start;
    /// Last affected address, independently nullable as in the original constructor.
    model::address::AddressPtr end;
    /// Entity whose identity changed; no serialization is performed here.
    std::any affectedObj;
protected:
    /// @return Runtime source class name for the inherited diagnostic renderer.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/ProgramChangeRecord.java
    std::string_view className() const override { return "ProgramChangeRecord"; }
public:
    /// Retain complete Program event metadata. @param eventType Original Program event identity.
    /// @param start Nullable first address. @param end Nullable last address. @param affected Nullable entity handle.
    /// @param oldValue Nullable old object. @param newValue Nullable new object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/ProgramChangeRecord.java
    ProgramChangeRecord(const ProgramEvent& eventType, model::address::AddressPtr start,
            model::address::AddressPtr end, std::any affected, std::any oldValue, std::any newValue)
        : DomainObjectChangeRecord(eventType, std::move(oldValue), std::move(newValue)),
          start(std::move(start)), end(std::move(end)), affectedObj(std::move(affected)) {}
    /// Construct a non-address-scoped record. @param eventType Event identity.
    /// @param oldValue Nullable old object. @param newValue Nullable new object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/ProgramChangeRecord.java
    ProgramChangeRecord(const ProgramEvent& eventType, std::any oldValue, std::any newValue)
        : ProgramChangeRecord(eventType, nullptr, nullptr, {}, std::move(oldValue), std::move(newValue)) {}
    /// @return Original first endpoint, retaining reference identity or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/ProgramChangeRecord.java
    model::address::AddressPtr getStart() const { return start; }
    /// @return Original last endpoint, retaining reference identity or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/ProgramChangeRecord.java
    model::address::AddressPtr getEnd() const { return end; }
    /// @return Nullable affected entity handle, not an exported entity snapshot.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/ProgramChangeRecord.java
    std::any getObject() const { return affectedObj; }
    /// @return Original ordered diagnostic fields, with explicit failure for pending Object renderers.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/ProgramChangeRecord.java
    std::string toString() const override {
        auto result = DomainObjectChangeRecord::toString();
        if (affectedObj.has_value()) result += ", affected = " + objectText(affectedObj);
        if (start) result += ", start = " + start->toString();
        if (end) result += ", end = " + end->toString();
        return result;
    }
};
}
