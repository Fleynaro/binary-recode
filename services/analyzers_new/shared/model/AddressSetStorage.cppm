/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: substitute only the range-tree storage of AddressSet. The ordered
// map retains Java endpoint values and references; explicit count/modification fields
// preserve Java long counting and live-iterator structural mutation checks.
export module analyzers_new.model:AddressSetStorage;
import std;
export import :Address;

export namespace ghidra::program::model::address {
/// Shared address-set storage kept alive by live Java-style iterators; not a public analyzer API.
struct AddressSetStorage {
    /// Nonoverlapping inclusive ranges keyed by existing minimum address objects.
    std::map<AddressPtr, AddressPtr, AddressLess> ranges;
    /// Java long address count maintained as unsigned bits to permit wrapping arithmetic.
    std::uint64_t addressCount = 0;
    /// Structural insert/remove version, distinct from an existing range's end update.
    std::uint64_t modCount = 0;
    /// Cached insertion-range key corresponding to Java's lastNode optimization.
    AddressPtr lastNode;
};
}
