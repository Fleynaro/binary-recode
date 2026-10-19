/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: retain the invalid-input exception category used by name and
// namespace validation. AddressTable catches this exception separately to preserve
// Ghidra's best-effort label behavior while allowing unrelated failures to propagate.
export module analyzers_new.task:InvalidInputException;
import std;
export import :UsrException;

export namespace ghidra::util::exception {

/// User-facing exception for input rejected by a source API contract.
class InvalidInputException : public UsrException {
public:
    /// Construct the original default diagnostic.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/exception/InvalidInputException.java
    InvalidInputException() : UsrException(std::optional<std::string>{"Invalid Input"}) {}

    /// Construct with the source-provided diagnostic.
    /// @param message Detailed validation failure message.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/exception/InvalidInputException.java
    explicit InvalidInputException(std::string message)
        : UsrException(std::optional<std::string>{std::move(message)}) {}

    /// Preserve the Java constructor's nullable message form.
    /// @param message Nullable source diagnostic, distinct from an empty message.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/exception/InvalidInputException.java
    explicit InvalidInputException(std::optional<std::string> message)
        : UsrException(std::move(message)) {}
};

}
