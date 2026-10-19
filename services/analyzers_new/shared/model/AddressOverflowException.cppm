/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: retain the original AddressOverflowException type and constructor messages,
// allowing translated source catch branches to remain distinct at native boundaries.
export module analyzers_new.model:AddressOverflowException;
import std;
export import analyzers_new.task;

export namespace ghidra::program::model::address {
/// Source-specific failure with owning message and source checked/unchecked family.
class AddressOverflowException : public ghidra::util::exception::UsrException {
public:
    /// Construct source's default diagnostic.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressOverflowException.java
    AddressOverflowException() : ghidra::util::exception::UsrException("Displacement would result in an illegal address value.") {}
    /// Construct an explicit source diagnostic. @param message Original English error text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressOverflowException.java
    explicit AddressOverflowException(std::string message) : ghidra::util::exception::UsrException(std::move(message)) {}
};
}

