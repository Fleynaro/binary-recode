/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: preserve Ghidra's byte-address cursor and nullable exhaustion.
// Cursor callbacks retain original first-object identities and source traversal state.
export module analyzers_new.model:AddressIterator;
import std;
export import :Address;

export namespace ghidra::program::model::address {
/// Java-style address cursor; unlike a range cursor its exhausted next returns null.
class AddressIterator {
    /// Availability query bound to source iteration state.
    std::function<bool()> hasNext_;
    /// Advance operation bound to source iteration state.
    std::function<AddressPtr()> next_;
public:
    /// Construct an empty address cursor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressIterator.java
    AddressIterator() = default;
    /// Bind a source iterator implementation. @param hasNext Availability query. @param next Nullable advance operation.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressIterator(std::function<bool()> hasNext, std::function<AddressPtr()> next) : hasNext_(std::move(hasNext)), next_(std::move(next)) {}
    /// Test availability. @return Whether an address remains.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    bool hasNext() const { return hasNext_ && hasNext_(); }
    /// Advance source state. @return Next immutable address or null at exhaustion.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    AddressPtr next() { return next_ ? next_() : nullptr; }
    /// Reject unsupported individual-address removal, as MyAddressIterator does.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java
    void remove() { throw std::logic_error("UnsupportedOperationException"); }
};
}
