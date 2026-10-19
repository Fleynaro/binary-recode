/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve source injection flow metadata before payload execution is transferred.
// Abstract source contracts remain explicit until concrete native state semantics
// are transferred; unavailable behavior cannot return successful empty substitutes.
export module analyzers_new.model:InjectPayload;
import std;
export import :ModelTypes;


export namespace ghidra::program::model::lang {

/// Preserve source injection flow metadata before payload execution is transferred.
class InjectPayload {
public:
    /// Destroy a concrete InjectPayload through its source boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/InjectPayload.java
    virtual ~InjectPayload() = default;
    /// Original call-fixup injection category.
    static constexpr int CALLFIXUP_TYPE = 1;
    /// Original callother-fixup injection category.
    static constexpr int CALLOTHERFIXUP_TYPE = 2;
    /// Original call-mechanism injection category.
    static constexpr int CALLMECHANISM_TYPE = 3;
    /// Original executable p-code injection category.
    static constexpr int EXECUTABLEPCODE_TYPE = 4;
    /// Read injection registry name. @return Exact source text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/InjectPayload.java
    virtual std::string getName() const = 0;
    /// Read injection category. @return Original category code.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/InjectPayload.java
    virtual int getType() const = 0;
    /// Read source p-code payload fallthrough. @return True when injected control flow continues.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/InjectPayload.java
    virtual bool isFallThru() const = 0;
};
}

