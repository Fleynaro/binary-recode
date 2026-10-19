// Module purpose: bind native manager cursors to Java's hasNext/next/remove shape.
// Callbacks allow each original iterator's own live/snapshot and exhaustion behavior;
// this adapter never selects iteration order or silently clones manager collections.
export module analyzers_new.model:JavaIterator;
import std;
export import :ModelTypes;

export namespace ghidra::util::datastruct {
/// Java iterator facade; the concrete manager owns ordering, invalidation and lifetime semantics.
/// @tparam T Original nullable Java object-reference mapping.
template<class T>
class JavaIterator {
    /// Source hasNext operation with its original side effects, if any.
    std::function<bool()> hasNext_;
    /// Source next operation, including its original null/exception exhaustion distinction.
    std::function<T()> next_;
    /// Optional source remove operation; absent means unsupported.
    std::function<void()> remove_;
public:
    /// Construct a genuinely empty cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolIterator.java
    JavaIterator() = default;
    /// Bind manager-owned source operations. @param hasNext Availability operation. @param next Source advance. @param remove Optional removal operation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolIterator.java
    JavaIterator(std::function<bool()> hasNext, std::function<T()> next, std::function<void()> remove = {}) : hasNext_(std::move(hasNext)), next_(std::move(next)), remove_(std::move(remove)) {}
    /// Read cursor availability. @return Source availability or false for an empty cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolIterator.java
    bool hasNext() const { return hasNext_ && hasNext_(); }
    /// Advance manager state. @return Source result; the manager preserves exhaustion behavior.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolIterator.java
    T next() { if (!next_) throw std::out_of_range("NoSuchElementException"); return next_(); }
    /// Remove when supported by the source cursor. @throws std::logic_error When removal is unsupported.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolIterator.java
    void remove() { if (!remove_) throw std::logic_error("UnsupportedOperationException"); remove_(); }
};
}
export namespace ghidra::program::model::listing {
/// Source instruction cursor; implementation preserves address order and mutation rules.
using InstructionIterator = ghidra::util::datastruct::JavaIterator<InstructionPtr>;
/// Source data cursor; implementation preserves defined/undefined filtering.
using DataIterator = ghidra::util::datastruct::JavaIterator<DataPtr>;
/// Source common listing cursor.
using CodeUnitIterator = ghidra::util::datastruct::JavaIterator<CodeUnitPtr>;
/// Source function-entry cursor.
using FunctionIterator = ghidra::util::datastruct::JavaIterator<FunctionPtr>;
}
export namespace ghidra::program::model::symbol {
/// Source reference cursor with manager-selected order.
using ReferenceIterator = ghidra::util::datastruct::JavaIterator<ReferencePtr>;
/// Source symbol cursor with manager-selected order.
using SymbolIterator = ghidra::util::datastruct::JavaIterator<SymbolPtr>;
}
