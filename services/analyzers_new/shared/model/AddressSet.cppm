/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: transfer ordered inclusive address-set operations over an in-memory
// balanced range tree. Endpoint objects remain shared rather than reconstructed;
// range and byte cursors preserve Java exhaustion, direction and structural invalidation.
export module analyzers_new.model:AddressSet;
import std;
export import :AddressSetView;
export import :AddressSetStorage;
export import :AddressRangeImpl;

export namespace ghidra::program::model::address {
/// Mutable normalized address set; live cursors retain its current tree storage.
class AddressSet : public AddressSetView {
    /// Shared current tree; replacing this storage preserves old iterators' original tree.
    std::shared_ptr<AddressSetStorage> storage_ = std::make_shared<AddressSetStorage>();
    /// Ordered storage cursor type corresponding to RedBlackEntry navigation.
    using TreeIterator = std::map<AddressPtr, AddressPtr, AddressLess>::iterator;

    /// Locate a source floor entry. @param addr Nonnull search value. @return Greatest range key <= addr, or end.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    TreeIterator floor(const AddressPtr& addr) const {
        auto it = storage_->ranges.upper_bound(addr);
        return it == storage_->ranges.begin() ? storage_->ranges.end() : std::prev(it);
    }
    /// Insert a range and count Java long bytes. @param start Existing lower endpoint. @param end Existing upper endpoint. @return New range entry.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    TreeIterator createRangeNode(const AddressPtr& start, const AddressPtr& end) {
        auto [it, inserted] = storage_->ranges.emplace(start, end);
        if (!inserted) it->second = end;
        else ++storage_->modCount;
        storage_->addressCount += std::uint64_t(end->subtract(start)) + 1;
        return it;
    }
    /// Change a retained entry's inclusive end without structural invalidation. @param entry Existing range. @param newEnd Replacement existing endpoint.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void updateRangeEndAddress(TreeIterator entry, const AddressPtr& newEnd) {
        storage_->addressCount += std::uint64_t(newEnd->subtract(entry->second));
        entry->second = newEnd;
    }
    /// Remove an existing tree entry and its count. @param entry Live range entry. @return Its successor before removal.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    TreeIterator deleteRangeNode(TreeIterator entry) {
        storage_->addressCount -= std::uint64_t(entry->second->subtract(entry->first)) + 1;
        ++storage_->modCount;
        return storage_->ranges.erase(entry);
    }
    /// Consume subsequent touching ranges after an insertion/extension. @param node Surviving original range entry.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void consumeFollowOnNodes(TreeIterator node) {
        auto rangeEnd = node->second;
        auto nextNode = std::next(node);
        while (nextNode != storage_->ranges.end()) {
            auto nextStart = nextNode->first;
            if (rangeEnd->compareTo(nextStart) < 0 && !rangeEnd->isSuccessor(nextStart)) return;
            auto nextEnd = nextNode->second;
            if (nextEnd->compareTo(rangeEnd) > 0) updateRangeEndAddress(node, nextEnd);
            nextNode = deleteRangeNode(nextNode);
        }
    }
    /// Preserve the original binary-versus-linear cost decision. @param set Other range set. @return True when linear merge is selected.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    bool useLinearAlgorithm(const AddressSetView& set) const {
        int thisSize = getNumAddressRanges();
        int thatSize = set.getNumAddressRanges();
        return double(thisSize + thatSize) <= double(thatSize) * std::log(double(thisSize)) / std::log(2.0);
    }
    /// Merge sorted source interval streams. @param set Other set. @return New union preserving earlier-stream endpoint selection.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressSet mergeSets(const AddressSetView& set) const {
        auto thisIter = getAddressRanges();
        auto thatIter = set.getAddressRanges();
        AddressSet newSet;
        auto thisRange = thisIter.hasNext() ? thisIter.next() : nullptr;
        auto thatRange = thatIter.hasNext() ? thatIter.next() : nullptr;
        while (thisRange && thatRange) {
            if (thisRange->getMinAddress()->compareTo(thatRange->getMinAddress()) <= 0) {
                newSet.add(*thisRange);
                thisRange = thisIter.hasNext() ? thisIter.next() : nullptr;
            }
            else {
                newSet.add(*thatRange);
                thatRange = thatIter.hasNext() ? thatIter.next() : nullptr;
            }
        }
        while (thisRange) { newSet.add(*thisRange); thisRange = thisIter.hasNext() ? thisIter.next() : nullptr; }
        while (thatRange) { newSet.add(*thatRange); thatRange = thatIter.hasNext() ? thatIter.next() : nullptr; }
        return newSet;
    }
    /// Produce the source difference by applying ordered cuts to an independent tree. @param set Addresses removed. @return New independently mutable difference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressSet deleteSets(const AddressSetView& set) const {
        AddressSet result(*this);
        auto it = set.getAddressRanges();
        while (it.hasNext()) { auto range = it.next(); result.deleteRange(range->getMinAddress(), range->getMaxAddress()); }
        return result;
    }

public:
    /// Construct an empty normalized set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressSet() = default;
    /// Copy endpoint references into an independent tree. @param set Source view; future source mutations do not affect this set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    explicit AddressSet(const AddressSetView& set) { add(set); }
    /// Apply Java copy-constructor semantics rather than shared mutable tree storage. @param set Existing mutable set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressSet(const AddressSet& set) { add(set); }
    /// Transfer native ownership without modifying endpoint identities. @param set Temporary set whose storage is transferred.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressSet(AddressSet&& set) noexcept = default;
    /// Replace this native value with an independent Java-style copy. @param set Source set. @return This set after replacement.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressSet& operator=(const AddressSet& set) { if (this != &set) { AddressSet copy(set); storage_ = std::move(copy.storage_); } return *this; }
    /// Transfer native temporary ownership. @param set Temporary source. @return This set after transfer.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressSet& operator=(AddressSet&& set) noexcept = default;
    /// Construct one inclusive interval. @param start Lower endpoint. @param end Upper endpoint; must share a namespace.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressSet(AddressPtr start, AddressPtr end) { addRange(start, end); }
    /// Construct a singleton set retaining the supplied object. @param addr Included nonnull address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    explicit AddressSet(AddressPtr addr) : AddressSet(addr, addr) {}
    /// Construct from a contiguous interval. @param range Immutable source range.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    explicit AddressSet(const AddressRange& range) { add(range); }
    /// Add one existing address. @param addr Nonnull address; repeated values do not intern or replace retained keys.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void add(const AddressPtr& addr) { addRange(addr, addr); }
    /// Add a contiguous interval. @param range Existing immutable range.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void add(const AddressRange& range) { add(range.getMinAddress(), range.getMaxAddress()); }
    /// Add a nullable interval. @param range Existing range or null; null is ignored as in Java.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void add(const AddressRangePtr& range) { if (range) add(*range); }
    /// Add a same-space interval with the original last-node and tree branches. @param start Lower nonnull endpoint. @param end Upper endpoint.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void add(const AddressPtr& start, const AddressPtr& end) {
        AddressRange::checkValidRange(start, end);
        if (storage_->lastNode) {
            auto lastNode = storage_->ranges.find(storage_->lastNode);
            if (lastNode != storage_->ranges.end()) {
                auto value = lastNode->second;
                if ((lastNode->first->compareTo(start) <= 0 && value->compareTo(start) >= 0) || value->isSuccessor(start)) {
                    if (end->compareTo(value) > 0) { updateRangeEndAddress(lastNode, end); consumeFollowOnNodes(lastNode); }
                    return;
                }
            }
        }
        if (storage_->ranges.empty()) { storage_->lastNode = createRangeNode(start, end)->first; return; }
        auto last = std::prev(storage_->ranges.end());
        if (start->compareTo(last->first) > 0) {
            auto value = last->second;
            if (value->compareTo(start) >= 0 || value->isSuccessor(start)) { if (end->compareTo(value) > 0) updateRangeEndAddress(last, end); }
            else storage_->lastNode = createRangeNode(start, end)->first;
            return;
        }
        auto lastNode = floor(start);
        if (lastNode == storage_->ranges.end()) {
            lastNode = createRangeNode(start, end);
            storage_->lastNode = lastNode->first;
            consumeFollowOnNodes(lastNode);
            return;
        }
        storage_->lastNode = lastNode->first;
        auto nodeEnd = lastNode->second;
        if (nodeEnd->compareTo(start) >= 0 || nodeEnd->isSuccessor(start)) {
            if (end->compareTo(nodeEnd) > 0) { updateRangeEndAddress(lastNode, end); consumeFollowOnNodes(lastNode); }
            return;
        }
        lastNode = createRangeNode(start, end);
        storage_->lastNode = lastNode->first;
        consumeFollowOnNodes(lastNode);
    }
    /// Add an inclusive interval. @param start Lower endpoint. @param end Upper endpoint in the same namespace.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void addRange(const AddressPtr& start, const AddressPtr& end) { add(start, end); }
    /// Merge another set with original branch-dependent tree replacement. @param set Read-only source set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void add(const AddressSetView& set) {
        if (useLinearAlgorithm(set)) { auto merged = mergeSets(set); storage_ = std::move(merged.storage_); storage_->lastNode.reset(); }
        else { auto it = set.getAddressRanges(); while (it.hasNext()) { auto range = it.next(); addRange(range->getMinAddress(), range->getMaxAddress()); } }
    }
    /// Merge a nullable view. @param set Source set or null; null causes no mutation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void add(const AddressSetView* set) { if (set) add(*set); }
    /// Remove an inclusive ordered region; it may cross namespaces. @param start First removed address. @param end Last removed address.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void deleteRange(const AddressPtr& start, const AddressPtr& end) {
        if (start->compareTo(end) > 0) throw std::invalid_argument("Start address (" + start->toString() + ") is greater than end address (" + end->toString() + ")");
        auto entry = floor(start);
        if (entry == storage_->ranges.end()) entry = storage_->ranges.begin();
        else if (entry->second->compareTo(start) < 0) ++entry;
        while (entry != storage_->ranges.end()) {
            auto minRange = entry->first;
            auto maxRange = entry->second;
            if (start->compareTo(maxRange) > 0) { ++entry; continue; }
            if (end->compareTo(minRange) < 0) return;
            if (start->compareTo(minRange) <= 0) {
                if (end->compareTo(maxRange) >= 0) { bool exact = start->equals(minRange) && end->equals(maxRange); entry = deleteRangeNode(entry); if (exact) return; continue; }
                deleteRangeNode(entry);
                createRangeNode(end->next(), maxRange);
                return;
            }
            if (end->compareTo(maxRange) >= 0) { updateRangeEndAddress(entry, start->previous()); ++entry; continue; }
            updateRangeEndAddress(entry, start->previous());
            createRangeNode(end->next(), maxRange);
            return;
        }
    }
    /// Remove one interval. @param range Existing immutable range.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void deleteRange(const AddressRange& range) { deleteRange(range.getMinAddress(), range.getMaxAddress()); }
    /// Remove another set with source branch-dependent tree replacement. @param set Removed addresses; source remains unchanged.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void deleteSet(const AddressSetView& set) {
        if (set.isEmpty() || isEmpty()) return;
        if (useLinearAlgorithm(set)) { auto difference = deleteSets(set); storage_ = std::move(difference.storage_); storage_->lastNode.reset(); }
        else { auto it = set.getAddressRanges(); while (it.hasNext()) { auto range = it.next(); deleteRange(*range); } }
    }
    /// Remove a nullable set. @param set View or null, ignored when null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void deleteSet(const AddressSetView* set) { if (set) deleteSet(*set); }
    /// Clear all intervals and invalidate structural cursors.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void clear() { storage_->ranges.clear(); ++storage_->modCount; storage_->lastNode.reset(); storage_->addressCount = 0; }
    /// Test single-address containment. @param addr Candidate nonnull value. @return True when its floor range includes it.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    bool contains(const AddressPtr& addr) const override { auto entry = floor(addr); return entry != storage_->ranges.end() && addr->compareTo(entry->second) <= 0; }
    /// Test a same-space interval. @param start Lower endpoint. @param end Upper endpoint. @return Whether its floor range covers the whole interval.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    bool contains(const AddressPtr& start, const AddressPtr& end) const override { AddressRange::checkValidRange(start, end); auto entry = floor(start); return entry != storage_->ranges.end() && end->compareTo(entry->second) <= 0; }
    /// Test complete subset containment. @param set Other set. @return True when every interval is included.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    bool contains(const AddressSetView& set) const override {
        if (set.getNumAddressRanges() == 0) return true;
        if (getNumAddressRanges() == 0 || getMinAddress()->compareTo(set.getMinAddress()) > 0 || getMaxAddress()->compareTo(set.getMaxAddress()) < 0) return false;
        auto it = set.getAddressRanges();
        while (it.hasNext()) { auto range = it.next(); if (!contains(range->getMinAddress(), range->getMaxAddress())) return false; }
        return true;
    }
    /// Compare complete canonical ranges. @param set Candidate view. @return True for equal counts and all endpoint values.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    bool equals(const AddressSetView& set) const {
        if (&set == this) return true;
        if (getNumAddresses() != set.getNumAddresses() || getNumAddressRanges() != set.getNumAddressRanges()) return false;
        auto mine = getAddressRanges(); auto other = set.getAddressRanges();
        while (mine.hasNext()) if (!mine.next()->equals(*other.next())) return false;
        return true;
    }
    /// Compare set values. @param set Other view. @return Source complete address equality.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    bool hasSameAddresses(const AddressSetView& set) const override { return equals(set); }
    /// Compute original outer-endpoint hash. @return Zero when empty, otherwise wrapping endpoint hash sum.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    std::int32_t hashCode() const { return isEmpty() ? 0 : std::bit_cast<std::int32_t>(std::uint32_t(getMinAddress()->hashCode()) + std::uint32_t(getMaxAddress()->hashCode())); }
    /// Test ordered region overlap. @param start Lower candidate endpoint. @param end Upper candidate endpoint. @return True when end's floor range reaches start.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    bool intersects(const AddressPtr& start, const AddressPtr& end) const override { auto entry = floor(end); return entry != storage_->ranges.end() && start->compareTo(entry->second) <= 0; }
    /// Test set overlap. @param set Other set. @return True upon the first overlapping interval.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    bool intersects(const AddressSetView& set) const override {
        if (isEmpty() || set.isEmpty()) return false;
        auto it = set.getAddressRanges();
        while (it.hasNext()) { auto range = it.next(); if (intersects(range->getMinAddress(), range->getMaxAddress())) return true; }
        return false;
    }
    /// Intersect with a region retaining original endpoint choices. @param start Lower endpoint. @param end Upper endpoint; reversed cross-space regions are normalized. @return New common-address set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressSet intersectRange(AddressPtr start, AddressPtr end) const override {
        if (!start->getAddressSpace().equals(end->getAddressSpace()) && start->compareTo(end) > 0) std::swap(start, end);
        if (start->compareTo(end) > 0) throw std::invalid_argument("Start address must be less than or equal to end address:  Start " + start->toString() + "   end = " + end->toString());
        AddressSet set;
        auto entry = floor(start);
        if (entry != storage_->ranges.end()) {
            if (entry->second->compareTo(start) >= 0) set.addRange(start, end->compareTo(entry->second) <= 0 ? end : entry->second);
            ++entry;
        }
        else entry = storage_->ranges.begin();
        while (entry != storage_->ranges.end()) {
            if (entry->first->compareTo(end) > 0) break;
            set.addRange(entry->first, end->compareTo(entry->second) <= 0 ? end : entry->second);
            ++entry;
        }
        return set;
    }
    /// Intersect two sets. @param set Other view. @return New common-address set.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressSet intersect(const AddressSetView& set) const override {
        AddressSet result;
        if (isEmpty() || set.isEmpty()) return result;
        auto it = set.getAddressRanges();
        while (it.hasNext()) { auto range = it.next(); result.add(intersectRange(range->getMinAddress(), range->getMaxAddress())); }
        return result;
    }
    /// Merge sorted sets (Java union; union is reserved by C++). @param set Other view. @return New normalized union.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressSet unionSet(const AddressSetView& set) const override { return mergeSets(set); }
    /// Subtract another view. @param set Removed addresses. @return Independently mutable difference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressSet subtract(const AddressSetView& set) const override { return deleteSets(set); }
    /// Compute symmetric difference (Java xor; xor is reserved by C++). @param set Other view. @return Addresses contained in exactly one input.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressSet xorSet(const AddressSetView& set) const override { auto result = subtract(set); result.add(AddressSet(set).subtract(*this)); return result; }
    /// Test range-tree emptiness. @return True when no intervals exist.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    bool isEmpty() const override { return storage_->ranges.empty(); }
    /// Read minimum existing endpoint. @return Retained key or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressPtr getMinAddress() const override { return isEmpty() ? nullptr : storage_->ranges.begin()->first; }
    /// Read maximum existing endpoint. @return Retained final value or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressPtr getMaxAddress() const override { return isEmpty() ? nullptr : storage_->ranges.rbegin()->second; }
    /// Count ranges. @return Current Java int interval count.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    int getNumAddressRanges() const override { return int(storage_->ranges.size()); }
    /// Read source long count bits. @return Wrapping count of all included bytes.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    std::int64_t getNumAddresses() const override { return std::bit_cast<std::int64_t>(storage_->addressCount); }
    /// Create a live range cursor. @param forward Ascending when true. @return Source cursor with structural invalidation and supported remove.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressRangeIterator getAddressRanges(bool forward = true) const override { return getAddressRanges(nullptr, forward); }
    /// Create a live cursor from the containing/nearest range. @param start Start value or null for global endpoint. @param forward Direction. @return Full-range cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressRangeIterator getAddressRanges(const AddressPtr& start, bool forward) const override {
        auto tree = storage_;
        auto first = tree->ranges.end();
        if (!start) { if (!tree->ranges.empty()) first = forward ? tree->ranges.begin() : std::prev(tree->ranges.end()); }
        else {
            first = floor(start);
            if (first == tree->ranges.end()) { if (forward) first = tree->ranges.begin(); }
            else if (forward && first->second->compareTo(start) < 0) ++first;
        }
        auto key = std::make_shared<AddressPtr>(first == tree->ranges.end() ? nullptr : first->first);
        auto lastReturnedRange = std::make_shared<AddressRangePtr>();
        auto expected = std::make_shared<std::uint64_t>(tree->modCount);
        return AddressRangeIterator(
            [key] { return bool(*key); },
            [tree, key, expected, lastReturnedRange, forward]() -> AddressRangePtr {
                if (tree->modCount != *expected) throw std::runtime_error("ConcurrentModificationException");
                if (!*key) throw std::out_of_range("NoSuchElementException");
                auto node = tree->ranges.find(*key);
                *lastReturnedRange = std::make_shared<AddressRangeImpl>(node->first, node->second);
                if (forward) { ++node; *key = node == tree->ranges.end() ? nullptr : node->first; }
                else *key = node == tree->ranges.begin() ? nullptr : std::prev(node)->first;
                return *lastReturnedRange;
            },
            [tree, expected, lastReturnedRange] {
                if (!*lastReturnedRange) throw std::logic_error("next has not been called or remove has already been called");
                tree->ranges.erase((*lastReturnedRange)->getMinAddress());
                ++tree->modCount;
                tree->addressCount -= std::uint64_t((*lastReturnedRange)->getLength());
                *expected = tree->modCount;
                lastReturnedRange->reset();
            });
    }
    /// Iterate individual bytes. @param forward Direction. @return Live cursor preserving first endpoint object identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressIterator getAddresses(bool forward) const override { return getAddresses(nullptr, forward); }
    /// Iterate from a source address. @param start Existing first address if contained, otherwise nearest interval; null uses endpoint. @param forward Direction. @return Java-style nullable-exhaustion cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressIterator getAddresses(const AddressPtr& start, bool forward) const override {
        auto ranges = std::make_shared<AddressRangeIterator>(getAddressRanges(start, forward));
        auto nextAddr = std::make_shared<AddressPtr>();
        auto endAddr = std::make_shared<AddressPtr>();
        if (ranges->hasNext()) {
            auto range = ranges->next();
            *nextAddr = start && range->contains(start) ? start : (forward ? range->getMinAddress() : range->getMaxAddress());
            *endAddr = forward ? range->getMaxAddress() : range->getMinAddress();
        }
        return AddressIterator([nextAddr] { return bool(*nextAddr); }, [ranges, nextAddr, endAddr, forward]() -> AddressPtr {
            if (!*nextAddr) return nullptr;
            auto addr = *nextAddr;
            if ((*nextAddr)->equals(*endAddr)) {
                if (ranges->hasNext()) { auto range = ranges->next(); *nextAddr = forward ? range->getMinAddress() : range->getMaxAddress(); *endAddr = forward ? range->getMaxAddress() : range->getMinAddress(); }
                else nextAddr->reset();
            }
            else *nextAddr = forward ? (*nextAddr)->next() : (*nextAddr)->previous();
            return addr;
        });
    }
    /// Read the containing interval. @param addr Nonnull candidate. @return New wrapper retaining endpoints or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressRangePtr getRangeContaining(const AddressPtr& addr) const override { auto entry = floor(addr); return entry != storage_->ranges.end() && addr->compareTo(entry->second) <= 0 ? std::make_shared<AddressRangeImpl>(entry->first, entry->second) : nullptr; }
    /// Read first range. @return New wrapper or null when empty.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressRangePtr getFirstRange() const override { return isEmpty() ? nullptr : std::make_shared<AddressRangeImpl>(storage_->ranges.begin()->first, storage_->ranges.begin()->second); }
    /// Read last range. @return New wrapper or null when empty.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressRangePtr getLastRange() const override { return isEmpty() ? nullptr : std::make_shared<AddressRangeImpl>(storage_->ranges.rbegin()->first, storage_->ranges.rbegin()->second); }
    /// Find the earliest common value. @param set Other view. @return Existing/iterated common address or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressPtr findFirstAddressInCommon(const AddressSetView& set) const override {
        if (set.getNumAddressRanges() > getNumAddressRanges()) return set.findFirstAddressInCommon(*this);
        auto ranges = set.getAddressRanges();
        while (ranges.hasNext()) {
            auto range = ranges.next(); auto it = getAddresses(range->getMinAddress(), true);
            if (!it.hasNext()) break;
            auto addr = it.next();
            if (addr->compareTo(range->getMaxAddress()) <= 0) return addr;
        }
        return nullptr;
    }
    /// Remove the global prefix. @param toAddr Last address removed, inclusive.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void deleteFromMin(const AddressPtr& toAddr) { if (!isEmpty() && toAddr->compareTo(getMinAddress()) >= 0) deleteRange(getMinAddress(), toAddr); }
    /// Remove the global suffix. @param fromAddr First address removed, inclusive.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void deleteToMax(const AddressPtr& fromAddr) { if (!isEmpty() && fromAddr->compareTo(getMaxAddress()) <= 0) deleteRange(fromAddr, getMaxAddress()); }
    /// Snapshot immutable range wrappers. @return Ranges in Java ascending order.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    std::vector<AddressRangePtr> toList() const { std::vector<AddressRangePtr> result; auto it = getAddressRanges(); while (it.hasNext()) result.push_back(it.next()); return result; }
    /// Format every interval. @return Original enclosing bracket and space-separated interval display.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    std::string printRanges() const { std::string result = "["; auto it = getAddressRanges(); while (it.hasNext()) { result += it.next()->toString(); result += ' '; } if (result.back() == ' ') result.pop_back(); return result + ']'; }
    /// Format source set display. @return Original empty marker or interval display.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    std::string toString() const override { return isEmpty() ? "[empty]\n" : printRanges(); }
};
}
