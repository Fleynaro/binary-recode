/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: preserve Ghidra's user-visible duplicate-name exception subtype
// so analyzer catch branches distinguish a naming collision from invalid input or
// other failures without flattening such errors to std::exception.
export module analyzers_new.task:DuplicateNameException;
import std;
export import :UsrException;

export namespace ghidra::util::exception {

/// User-facing exception for a requested symbol or property name already in use.
class DuplicateNameException : public UsrException {
public:
    /// Construct the original default diagnostic.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/exception/DuplicateNameException.java
    DuplicateNameException() : UsrException(std::optional<std::string>{"That name is already in use."}) {}

    /// Construct with the caller's source diagnostic.
    /// @param userMessage Nullable text replacing the source default.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/exception/DuplicateNameException.java
    explicit DuplicateNameException(std::string userMessage)
        : UsrException(std::optional<std::string>{std::move(userMessage)}) {}

    /// Preserve the Java constructor's nullable message form.
    /// @param userMessage Nullable source message, distinct from an empty message.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/exception/DuplicateNameException.java
    explicit DuplicateNameException(std::optional<std::string> userMessage)
        : UsrException(std::move(userMessage)) {}
};

}
