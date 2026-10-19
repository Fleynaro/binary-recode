/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve source injection names and nullable payload lookup.
// Abstract source contracts remain explicit until concrete native state semantics
// are transferred; unavailable behavior cannot return successful empty substitutes.
export module analyzers_new.model:PcodeInjectLibrary;
import std;
export import :ModelTypes;


export namespace ghidra::program::model::lang {

/// Preserve source injection names and nullable payload lookup.
class PcodeInjectLibrary {
public:
    /// Destroy a concrete PcodeInjectLibrary through its source boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/PcodeInjectLibrary.java
    virtual ~PcodeInjectLibrary() = default;
    /// Read source call-fixup iteration order. @return Original name array, preserving order.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/PcodeInjectLibrary.java
    virtual std::vector<std::string> getCallFixupNames() const = 0;
    /// Read source typed payload. @param type Original injection category. @param name Nullable original injection name. @return Payload identity or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/PcodeInjectLibrary.java
    virtual InjectPayloadPtr getPayload(int type, const std::optional<std::string>& name) const = 0;
};
}

