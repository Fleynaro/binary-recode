/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: retain the original AddressOutOfBoundsException type and constructor messages,
// allowing translated source catch branches to remain distinct at native boundaries.
export module analyzers_new.model:AddressOutOfBoundsException;
import std;

export namespace ghidra::program::model::address {
/// Source-specific failure with owning message and source checked/unchecked family.
class AddressOutOfBoundsException : public std::runtime_error {
public:
    /// Construct source's default diagnostic.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressOutOfBoundsException.java
    AddressOutOfBoundsException() : std::runtime_error("Address not contained in memory.") {}
    /// Construct an explicit source diagnostic. @param message Original English error text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressOutOfBoundsException.java
    explicit AddressOutOfBoundsException(std::string message) : std::runtime_error(std::move(message)) {}
};
}

