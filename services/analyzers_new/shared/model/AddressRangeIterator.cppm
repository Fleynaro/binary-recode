/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: expose Java's range iterator boundary with live storage callbacks.
// The owning set supplies mod-count checking and iterator removal, avoiding a silent
// snapshot substitution when callers mutate a live AddressSet during traversal.
export module analyzers_new.model:AddressRangeIterator;
import std;
export import :AddressRange;

export namespace ghidra::program::model::address {
/// Java-style range cursor; captured storage remains alive for the cursor's lifetime.
class AddressRangeIterator {
    /// Cursor availability callback, matching source hasNext without structural validation.
    std::function<bool()> hasNext_;
    /// Advance callback that performs the source structural modification check.
    std::function<AddressRangePtr()> next_;
    /// Optional iterator removal callback that updates the expected mod count.
    std::function<void()> remove_;
public:
    /// Create an empty cursor. No successful fabricated range is returned when exhausted.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/EmptyAddressRangeIterator.java
    AddressRangeIterator() = default;
    /// Bind a storage-owned live cursor. @param hasNext Availability operation. @param next Advance operation. @param remove Optional source-supported removal operation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressRangeIterator(std::function<bool()> hasNext, std::function<AddressRangePtr()> next, std::function<void()> remove = {}) : hasNext_(std::move(hasNext)), next_(std::move(next)), remove_(std::move(remove)) {}
    /// Test availability without advancing. @return Whether source cursor has a next interval.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    bool hasNext() const { return hasNext_ && hasNext_(); }
    /// Advance and preserve exhaustion failure. @return Next interval. @throws std::out_of_range If exhausted; storage may throw on concurrent mutation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressRangePtr next() { if (!next_) throw std::out_of_range("NoSuchElementException"); return next_(); }
    /// Remove the previous interval when supported. Storage protects Java illegal-state/mod-count rules.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void remove() { if (!remove_) throw std::logic_error("UnsupportedOperationException"); remove_(); }
};
}
