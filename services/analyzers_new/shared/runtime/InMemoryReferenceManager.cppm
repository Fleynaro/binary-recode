// Module purpose: provide ordered in-memory reference graph behavior to the NEW analyzers.
// The manager owns both source and destination indexes so mutations, primary selection, operand filtering and address
// iteration observe one consistent entity store instead of reconstructing references from one-sided query results.
export module analyzers_new.runtime:InMemoryReferenceManager;
import std;
import analyzers_new.model;
import :InMemoryReference;

export namespace ghidra::program::model::symbol {

/// In-memory reference graph with source-compatible key, merge, primary and iterator behavior.
class InMemoryReferenceManager final : public ReferenceManager {
    /// Program supplies memory classification needed for offset-reference external-block rules.
    listing::Program* program_;
    /// Program event sink is injected so reference storage never imports analysis/task services.
    std::function<void(const ReferencePtr&, const ghidra::program::util::ProgramEvent&)> changed_;
    /// References grouped by origin in original ascending address order.
    std::map<address::AddressPtr, std::vector<ReferencePtr>, address::AddressLess> from_;
    /// Memory/external references grouped by destination in original ascending address order.
    std::map<address::AddressPtr, std::vector<ReferencePtr>, address::AddressLess> to_;

    /// Snapshot one ordered vector into a Java-shaped manager iterator.
    /// @param values Retained references in the order chosen by the source index.
    /// @return Cursor whose lifetime is independent from later map rebalancing.
    static ReferenceIterator referenceIterator(std::vector<ReferencePtr> values) {
        auto cursor = std::make_shared<std::size_t>(0);
        auto retained = std::make_shared<std::vector<ReferencePtr>>(std::move(values));
        return ReferenceIterator(
            [cursor, retained] { return *cursor < retained->size(); },
            [cursor, retained] {
                if (*cursor >= retained->size()) throw std::out_of_range("NoSuchElementException");
                return (*retained)[(*cursor)++];
            });
    }

    /// Snapshot an ordered address list into the source address-cursor shape.
    /// @param values Unique address values in manager order.
    /// @return Cursor using source non-null exhaustion convention.
    static address::AddressIterator addressIterator(std::vector<address::AddressPtr> values) {
        auto cursor = std::make_shared<std::size_t>(0);
        auto retained = std::make_shared<std::vector<address::AddressPtr>>(std::move(values));
        return address::AddressIterator(
            [cursor, retained] { return *cursor < retained->size(); },
            [cursor, retained]() -> address::AddressPtr {
                if (*cursor >= retained->size()) return nullptr;
                return (*retained)[(*cursor)++];
            });
    }

    /// Find one stored edge by value-key and operand, not by address pointer identity.
    /// @param from Source address key.
    /// @param to Destination address key.
    /// @param operand Source operand attachment.
    /// @return Stable stored edge or null when no matching key exists.
    ReferencePtr find(const address::AddressPtr& from, const address::AddressPtr& to, int operand) const {
        const auto source = from_.find(from);
        if (source == from_.end()) return nullptr;
        const auto edge = std::ranges::find_if(source->second, [&](const ReferencePtr& reference) {
            return reference->getOperandIndex() == operand && reference->getToAddress()->equals(to);
        });
        return edge == source->second.end() ? nullptr : *edge;
    }

    /// Remove a stored edge from both indexes and erase empty address buckets.
    /// @param reference Existing edge; removal uses its graph key and stable object identity.
    /// @return True when this exact stored reference was removed.
    bool erase(const ReferencePtr& reference) {
        if (!reference) return false;
        const auto from = reference->getFromAddress();
        const auto to = reference->getToAddress();
        const auto operand = reference->getOperandIndex();
        const auto removeFrom = [&](auto& index, const address::AddressPtr& key, const auto& matches) {
            const auto bucket = index.find(key);
            if (bucket == index.end()) return false;
            auto& values = bucket->second;
            const auto found = std::ranges::find_if(values, matches);
            if (found == values.end()) return false;
            values.erase(found);
            if (values.empty()) index.erase(bucket);
            return true;
        };
        const auto removed = removeFrom(from_, from, [&](const ReferencePtr& candidate) {
            return candidate.get() == reference.get() ||
                   (candidate->getOperandIndex() == operand && candidate->getToAddress()->equals(to));
        });
        if (!removed) return false;
        if (!to->isStackAddress() && !to->isRegisterAddress()) {
            removeFrom(to_, to, [&](const ReferencePtr& candidate) {
                return candidate->getFromAddress()->equals(from) && candidate->getOperandIndex() == operand;
            });
        }
        if (changed_) changed_(reference, reference->isExternalReference()
            ? ghidra::program::util::ProgramEvent::EXTERNAL_REFERENCE_REMOVED
            : ghidra::program::util::ProgramEvent::REFERENCE_REMOVED);
        return true;
    }

    /// Remove only non-memory references attached to one operand, matching memory-reference replacement rules.
    /// @param from Source instruction address.
    /// @param operand Source operand index.
    void removeNonMemoryOperandReferences(const address::AddressPtr& from, int operand) {
        const auto source = from_.find(from);
        if (source == from_.end()) return;
        const auto values = source->second;
        for (const auto& reference : values) {
            if (reference->getOperandIndex() == operand && !reference->isMemoryReference()) erase(reference);
        }
    }

    /// Merge a new type with the existing type using ReferenceDBManager's specificity rules.
    /// @param incoming Proposed source type.
    /// @param existing Stored source type.
    /// @return Existing or incoming singleton according to original flow/data precedence.
    static const RefType& combineType(const RefType& incoming, const RefType& existing) {
        if (&incoming == &existing) return existing;
        if (incoming.isFlow()) return incoming;
        if (existing.isFlow()) return existing;
        if (&incoming == &RefType::DATA && existing.isData()) return existing;
        if (&incoming == &RefType::DATA_IND && existing.isIndirect()) return existing;
        if ((&incoming == &RefType::READ && (&existing == &RefType::WRITE || &existing == &RefType::READ_WRITE)) ||
            (&incoming == &RefType::WRITE && (&existing == &RefType::READ || &existing == &RefType::READ_WRITE)))
            return RefType::READ_WRITE;
        if ((&incoming == &RefType::READ_IND && (&existing == &RefType::WRITE_IND || &existing == &RefType::READ_WRITE_IND)) ||
            (&incoming == &RefType::WRITE_IND && (&existing == &RefType::READ_IND || &existing == &RefType::READ_WRITE_IND)))
            return RefType::READ_WRITE_IND;
        return incoming;
    }

    /// Add one edge while preserving old type/primary state where Ghidra reuses a compatible key.
    /// @param from Source address.
    /// @param to Destination address.
    /// @param type Exact source reference type.
    /// @param source Exact provenance singleton.
    /// @param operand Operand index or MNEMONIC.
    /// @param isOffset Offset-reference discriminator.
    /// @param isShifted Shifted-reference discriminator.
    /// @param offsetOrShift Subtype payload.
    /// @return Stored edge; null is never used to hide an insertion failure.
    ReferencePtr add(const address::AddressPtr& from, const address::AddressPtr& to, const RefType& type,
                     const SourceType& source, int operand, bool isOffset, bool isShifted,
                     std::int64_t offsetOrShift) {
        if (!from || !to) throw std::invalid_argument("Reference addresses must be non-null");
        if (operand < REFERENCE_MNEMONIC) throw std::invalid_argument("Invalid reference operand index");
        if (isOffset && isShifted) throw std::invalid_argument("Reference cannot be offset and shifted");
        auto old = find(from, to, operand);
        bool primary = false;
        if (old) {
            const auto oldConcrete = std::dynamic_pointer_cast<InMemoryReference>(old);
            if (!oldConcrete) throw std::logic_error("Stored reference was not created by this in-memory manager");
            const bool compatible = old->isOffsetReference() == isOffset && old->isShiftedReference() == isShifted &&
                                    (!isOffset && !isShifted || oldConcrete->getOffsetOrShift() == offsetOrShift);
            if (compatible) {
                const auto& merged = combineType(type, old->getReferenceType());
                if (&merged == &old->getReferenceType()) return old;
                oldConcrete->setReferenceType(merged);
                if (changed_) changed_(old, ghidra::program::util::ProgramEvent::REFERENCE_TYPE_CHANGED);
                return old;
            }
            primary = old->isPrimary();
            erase(old);
        }
        auto& sourceReferences = from_[from];
        const bool hasOperand = std::ranges::any_of(sourceReferences, [operand](const ReferencePtr& candidate) {
            return candidate->getOperandIndex() == operand;
        });
        if (sourceReferences.empty() || (from->isMemoryAddress() && !hasOperand)) primary = true;
        auto reference = std::make_shared<InMemoryReference>(from, to, type, source, operand, primary,
                                                             -1, isOffset, isShifted, offsetOrShift);
        from_[from].push_back(reference);
        if (!to->isStackAddress() && !to->isRegisterAddress()) to_[to].push_back(reference);
        if (changed_) changed_(reference, to->isExternalAddress()
            ? ghidra::program::util::ProgramEvent::EXTERNAL_REFERENCE_ADDED
            : ghidra::program::util::ProgramEvent::REFERENCE_ADDED);
        return reference;
    }

public:
    /// Bind the in-memory graph to its Program for external-block offset normalization.
    /// @param program Owning Program that outlives this manager and its references.
    explicit InMemoryReferenceManager(listing::Program& program,
        std::function<void(const ReferencePtr&, const ghidra::program::util::ProgramEvent&)> changed = {})
        : program_(&program), changed_(std::move(changed)) {}

    /// Insert or source-merge an existing memory-reference value.
    /// @param reference Existing reference value; unsupported custom subtypes fail explicitly.
    /// @return Stored reference after source merge and primary-selection rules.
    ReferencePtr addReference(const ReferencePtr& reference) override {
        const auto concrete = std::dynamic_pointer_cast<InMemoryReference>(reference);
        if (!concrete) throw std::invalid_argument("In-memory manager requires an InMemoryReference value");
        auto result = add(reference->getFromAddress(), reference->getToAddress(), reference->getReferenceType(),
                          reference->getSource(), reference->getOperandIndex(), reference->isOffsetReference(),
                          reference->isShiftedReference(), concrete->getOffsetOrShift());
        if (reference->isPrimary() != result->isPrimary()) setPrimary(result, reference->isPrimary());
        if (reference->getSymbolID() != result->getSymbolID()) {
            const auto stored = std::dynamic_pointer_cast<InMemoryReference>(result);
            if (stored) stored->setSymbolID(reference->getSymbolID());
        }
        return result;
    }

    /// Add/merge an ordinary memory edge after removing incompatible non-memory references on its operand.
    /// @param fromAddr Source instruction address; must be a memory address.
    /// @param toAddr Destination address in memory, external, register, or stack space.
    /// @param type Exact immutable flow/data type.
    /// @param source Exact source provenance.
    /// @param opIndex Operand index or `MNEMONIC`.
    /// @return Stored reference with source type-combination and primary rules applied.
    ReferencePtr addMemoryReference(const address::AddressPtr& fromAddr, const address::AddressPtr& toAddr,
                                    const RefType& type, const SourceType& source, int opIndex) override {
        if (!fromAddr || !fromAddr->isMemoryAddress()) throw std::invalid_argument("From address must be memory");
        if (!toAddr) throw std::invalid_argument("To address must not be null");
        if (toAddr->isMemoryAddress()) removeNonMemoryOperandReferences(fromAddr, opIndex);
        else {
            const auto sourceBucket = from_.find(fromAddr);
            if (sourceBucket != from_.end()) {
                const auto values = sourceBucket->second;
                for (const auto& reference : values) if (reference->getOperandIndex() == opIndex) erase(reference);
            }
        }
        return add(fromAddr, toAddr, type, source, opIndex, false, false, 0);
    }

    /// Add/merge an offset edge and normalize offsets that cross the configured EXTERNAL placeholder block.
    /// @param fromAddr Memory instruction address.
    /// @param toAddr Base or resolved target address.
    /// @param toAddrIsBase Whether `toAddr` is the unadjusted base.
    /// @param offset Signed offset retained on the reference.
    /// @param type Exact reference type.
    /// @param source Exact provenance singleton.
    /// @param opIndex Operand index.
    /// @return Stored offset reference with source external-block transformation.
    ReferencePtr addOffsetMemReference(const address::AddressPtr& fromAddr, const address::AddressPtr& toAddr,
                                       bool toAddrIsBase, std::int64_t offset, const RefType& type,
                                       const SourceType& source, int opIndex) override {
        if (!fromAddr || !toAddr || !fromAddr->isMemoryAddress() || !toAddr->isMemoryAddress())
            throw std::invalid_argument("Offset reference addresses must be memory addresses");
        auto target = toAddr;
        bool isBase = toAddrIsBase;
        if (program_->getMemory().isExternalBlockAddress(target)) {
            if (!isBase) {
                const auto base = target->subtractWrap(offset);
                if (program_->getMemory().isExternalBlockAddress(base)) { target = base; isBase = true; }
            }
        } else if (isBase) {
            target = target->addWrap(offset);
        }
        removeNonMemoryOperandReferences(fromAddr, opIndex);
        return add(fromAddr, target, type, source, opIndex, true, false, offset);
    }

    /// Add a source shifted-reference subtype.
    /// @param fromAddr Memory instruction address.
    /// @param toAddr Memory target.
    /// @param shift Source shift amount.
    /// @param type Exact reference type.
    /// @param source Exact provenance singleton.
    /// @param opIndex Operand index.
    /// @return Stored shifted reference.
    ReferencePtr addShiftedMemReference(const address::AddressPtr& fromAddr, const address::AddressPtr& toAddr,
                                        int shift, const RefType& type, const SourceType& source,
                                        int opIndex) override {
        if (!fromAddr || !toAddr || !fromAddr->isMemoryAddress() || !toAddr->isMemoryAddress())
            throw std::invalid_argument("Shifted reference addresses must be memory addresses");
        removeNonMemoryOperandReferences(fromAddr, opIndex);
        return add(fromAddr, toAddr, type, source, opIndex, false, true, shift);
    }

    /// Read all outgoing references in insertion order for their origin.
    /// @param fromAddr Exact origin address value.
    /// @return Independent vector preserving source list order.
    std::vector<ReferencePtr> getReferencesFrom(const address::AddressPtr& fromAddr) const override {
        const auto found = from_.find(fromAddr);
        return found == from_.end() ? std::vector<ReferencePtr>{} : found->second;
    }
    /// Read one operand's outgoing edges without changing source ordering.
    /// @param fromAddr Origin address.
    /// @param opIndex Source operand attachment.
    /// @return Matching references in source insertion order.
    std::vector<ReferencePtr> getReferencesFrom(const address::AddressPtr& fromAddr, int opIndex) const override {
        std::vector<ReferencePtr> result;
        for (const auto& reference : getReferencesFrom(fromAddr))
            if (reference->getOperandIndex() == opIndex) result.push_back(reference);
        return result;
    }
    /// Filter outgoing edges by source flow classification.
    /// @param fromAddr Source address.
    /// @return Flow references in their source insertion order.
    std::vector<ReferencePtr> getFlowReferencesFrom(const address::AddressPtr& fromAddr) const override {
        std::vector<ReferencePtr> result;
        for (const auto& reference : getReferencesFrom(fromAddr))
            if (reference->getReferenceType().isFlow()) result.push_back(reference);
        return result;
    }
    /// Iterate references to a destination in source insertion order.
    /// @param toAddr Destination address; stack/register destinations are not indexed by Ghidra's memory manager.
    /// @return Snapshot cursor over incoming references.
    ReferenceIterator getReferencesTo(const address::AddressPtr& toAddr) const override {
        if (toAddr && (toAddr->isStackAddress() || toAddr->isRegisterAddress()))
            throw std::logic_error("References to stack/register addresses are not supported by the source manager");
        const auto found = to_.find(toAddr);
        return referenceIterator(found == to_.end() ? std::vector<ReferencePtr>{} : found->second);
    }
    /// Resolve one edge by source key.
    /// @param fromAddr Source address.
    /// @param toAddr Destination address.
    /// @param opIndex Operand index.
    /// @return Stored edge or null.
    ReferencePtr getReference(const address::AddressPtr& fromAddr, const address::AddressPtr& toAddr,
                              int opIndex) const override { return find(fromAddr, toAddr, opIndex); }
    /// Read primary edge for one source operand.
    /// @param fromAddr Source address.
    /// @param opIndex Operand index.
    /// @return At most one primary edge.
    ReferencePtr getPrimaryReferenceFrom(const address::AddressPtr& fromAddr, int opIndex) const override {
        for (const auto& reference : getReferencesFrom(fromAddr, opIndex))
            if (reference->isPrimary()) return reference;
        return nullptr;
    }
    /// Iterate source addresses that own references and intersect the supplied set.
    /// @param set Inclusive source filter.
    /// @param forward Ascending when true, descending otherwise.
    /// @return Snapshot iterator over unique origin addresses.
    address::AddressIterator getReferenceSourceIterator(const address::AddressSetView& set, bool forward) const override {
        std::vector<address::AddressPtr> result;
        for (const auto& [source, references] : from_) if (!references.empty() && set.contains(source)) result.push_back(source);
        if (!forward) std::ranges::reverse(result);
        return addressIterator(std::move(result));
    }
    /// Iterate source addresses inclusively from a start value.
    /// @param startAddr Inclusive lower/upper search bound.
    /// @param forward Direction.
    /// @return Snapshot iterator over unique origin addresses.
    address::AddressIterator getReferenceSourceIterator(const address::AddressPtr& startAddr, bool forward) const override {
        if (!startAddr) throw std::invalid_argument("Reference source iterator requires a start address");
        std::vector<address::AddressPtr> result;
        for (auto it = forward ? from_.lower_bound(startAddr) : from_.upper_bound(startAddr);
             forward ? it != from_.end() : it != from_.begin();) {
            if (forward) { if (!it->second.empty()) result.push_back(it->first); ++it; }
            else { --it; if (!it->second.empty()) result.push_back(it->first); }
        }
        return addressIterator(std::move(result));
    }
    /// Iterate unique destination addresses inclusively from a start value.
    /// @param startAddr Inclusive search bound.
    /// @param forward Direction.
    /// @return Snapshot iterator over indexed destinations.
    address::AddressIterator getReferenceDestinationIterator(const address::AddressPtr& startAddr, bool forward) const override {
        if (!startAddr) throw std::invalid_argument("Reference destination iterator requires a start address");
        std::vector<address::AddressPtr> result;
        for (auto it = forward ? to_.lower_bound(startAddr) : to_.upper_bound(startAddr);
             forward ? it != to_.end() : it != to_.begin();) {
            if (forward) { if (!it->second.empty()) result.push_back(it->first); ++it; }
            else { --it; if (!it->second.empty()) result.push_back(it->first); }
        }
        return addressIterator(std::move(result));
    }
    /// Test destination-index membership, retaining the source manager's unsupported stack/register behavior.
    /// @param addr Destination address.
    /// @return True when an incoming memory-indexed edge exists.
    bool hasReferencesTo(const address::AddressPtr& addr) const override {
        if (addr->isStackAddress() || addr->isRegisterAddress())
            throw std::logic_error("hasReferencesTo does not support stack/register addresses");
        const auto found = to_.find(addr);
        return found != to_.end() && !found->second.empty();
    }
    /// Test source-index membership.
    /// @param addr Origin address.
    /// @return True when outgoing edges exist.
    bool hasReferencesFrom(const address::AddressPtr& addr) const override {
        const auto found = from_.find(addr);
        return found != from_.end() && !found->second.empty();
    }
    /// Count indexed incoming edges.
    /// @param addr Destination address.
    /// @return Incoming edge count, or source-unsupported error for stack/register destinations.
    int getReferenceCountTo(const address::AddressPtr& addr) const override {
        if (addr->isStackAddress() || addr->isRegisterAddress())
            throw std::logic_error("getReferenceCountTo does not support stack/register addresses");
        const auto found = to_.find(addr);
        return found == to_.end() ? 0 : static_cast<int>(found->second.size());
    }
    /// Count outgoing edges.
    /// @param addr Origin address.
    /// @return Source list length.
    int getReferenceCountFrom(const address::AddressPtr& addr) const override {
        const auto found = from_.find(addr);
        return found == from_.end() ? 0 : static_cast<int>(found->second.size());
    }
    /// Delete one edge and both of its index entries.
    /// @param reference Stored edge or equal-key reference.
    void deleteReference(const ReferencePtr& reference) override { erase(reference); }
    /// Remove every outgoing edge from one source address.
    /// @param fromAddr Origin address.
    void removeAllReferencesFrom(const address::AddressPtr& fromAddr) override {
        const auto found = from_.find(fromAddr);
        if (found == from_.end()) return;
        const auto values = found->second;
        for (const auto& reference : values) erase(reference);
    }
    /// Remove one operand's outgoing edges.
    /// @param fromAddr Origin address.
    /// @param opIndex Operand index.
    void removeAllReferencesFrom(const address::AddressPtr& fromAddr, int opIndex) override {
        for (const auto& reference : getReferencesFrom(fromAddr, opIndex)) erase(reference);
    }
    /// Change type on the retained graph entity.
    /// @param reference Existing edge.
    /// @param refType New source singleton.
    /// @return Same retained edge, or null when the graph key is absent.
    ReferencePtr updateRefType(const ReferencePtr& reference, const RefType& refType) override {
        auto stored = find(reference->getFromAddress(), reference->getToAddress(), reference->getOperandIndex());
        if (!stored) return nullptr;
        auto concrete = std::dynamic_pointer_cast<InMemoryReference>(stored);
        if (!concrete) throw std::logic_error("Stored reference was not created by this in-memory manager");
        concrete->setReferenceType(refType);
        if (changed_ && &stored->getReferenceType() != &refType)
            changed_(stored, ghidra::program::util::ProgramEvent::REFERENCE_TYPE_CHANGED);
        return stored;
    }
    /// Select an edge as the sole primary for its origin operand, or clear its primary state.
    /// @param reference Stored graph edge.
    /// @param isPrimary Requested state.
    void setPrimary(const ReferencePtr& reference, bool isPrimary) override {
        if (!reference) throw std::invalid_argument("Cannot set primary state on a null reference");
        const auto refs = getReferencesFrom(reference->getFromAddress(), reference->getOperandIndex());
        const auto target = find(reference->getFromAddress(), reference->getToAddress(), reference->getOperandIndex());
        if (!target) return;
        for (const auto& candidate : refs) {
            const auto concrete = std::dynamic_pointer_cast<InMemoryReference>(candidate);
            if (!concrete) throw std::logic_error("Stored reference was not created by this in-memory manager");
            const bool selected = isPrimary && candidate.get() == target.get();
            if (concrete->isPrimary() == selected) continue;
            concrete->setPrimaryState(selected);
            if (changed_) changed_(candidate, selected ? ghidra::program::util::ProgramEvent::REFERNCE_PRIMARY_SET
                                                       : ghidra::program::util::ProgramEvent::REFERENCE_PRIMARY_REMOVED);
        }
    }
    /// Associate a non-dynamic local label whose address equals the edge destination.
    /// @param symbol Candidate target symbol; source-invalid symbol categories are ignored.
    /// @param reference Stored edge.
    void setAssociation(const SymbolPtr& symbol, const ReferencePtr& reference) override {
        if (!symbol || !reference) throw std::invalid_argument("Symbol association requires non-null values");
        if (&symbol->getSymbolType() != &SymbolType::LABEL || symbol->isDynamic() || symbol->isExternal()) return;
        if (!symbol->getAddress()->equals(reference->getToAddress()))
            throw std::invalid_argument("Symbol address does not match reference destination");
        const auto stored = find(reference->getFromAddress(), reference->getToAddress(), reference->getOperandIndex());
        const auto concrete = std::dynamic_pointer_cast<InMemoryReference>(stored);
        if (!concrete) return;
        concrete->setSymbolID(symbol->getID());
    }
};

} // namespace ghidra::program::model::symbol
