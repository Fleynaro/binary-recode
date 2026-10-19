/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: allocate unique compact event identifiers shared by domain and
// Program event enums. IDs are deliberately not persisted as portable identities.
export module analyzers_new.model:DomainObjectEventIdGenerator;
import std;

export namespace ghidra::framework::model {
/// Process-wide event identity allocator; source registration is serialized here.
class DomainObjectEventIdGenerator {
    /// Last assigned source integer; unsigned storage makes the Java int wrap defined in C++.
    inline static std::atomic<std::uint32_t> nextID = 0;
public:
    /// Allocate one event identity. @return Next unique compact integer for this process.
    /// Original: Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectEventIdGenerator.java
    static std::int32_t next() { return std::bit_cast<std::int32_t>(nextID.fetch_add(1) + 1); }
};
}
