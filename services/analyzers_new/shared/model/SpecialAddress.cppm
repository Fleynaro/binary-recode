/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: preserve the special nonphysical NO_ADDRESS singleton and its
// display overrides without treating null, numeric zero and NO_ADDRESS as interchangeable.
export module analyzers_new.model:SpecialAddress;
import std;
export import :GenericAddressSpace;

export namespace ghidra::program::model::address {
/// Special sentinel address; retains its otherwise private singleton namespace.
class SpecialAddress : public GenericAddress {
    /// Owning namespace reference; generic addresses normally borrow factory storage.
    std::shared_ptr<GenericAddressSpace> spaceOwner_;
    /// Construct after creating the private namespace. @param space Namespace retained by this sentinel.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/SpecialAddress.java
    explicit SpecialAddress(std::shared_ptr<GenericAddressSpace> space) : GenericAddress(*space, 0), spaceOwner_(std::move(space)) {}
public:
    /// Construct a named source sentinel. @param name Text and private zero-width namespace name.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/SpecialAddress.java
    explicit SpecialAddress(std::string name) : SpecialAddress(std::make_shared<GenericAddressSpace>(std::move(name), 0, 1, AddressSpace::TYPE_NONE, -1)) {}
    using GenericAddress::toString;
    /// Format the exact sentinel name. @return Namespace name without numeric suffix.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/SpecialAddress.java
    std::string toString() const override { return spaceOwner_->getName(); }
    /// Ignore space-display preference for a sentinel. @param showAddressSpace Source parameter intentionally unused. @return Exact sentinel name.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/SpecialAddress.java
    std::string toString(bool showAddressSpace) const override { (void)showAddressSpace; return spaceOwner_->getName(); }
    /// Ignore caller prefix for sentinel display. @param prefix Source parameter intentionally ignored. @return Exact sentinel name.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/SpecialAddress.java
    std::string toString(std::string_view prefix) const override { (void)prefix; return spaceOwner_->getName(); }
};
inline const AddressPtr Address::NO_ADDRESS = std::make_shared<SpecialAddress>("NO ADDRESS");
}
