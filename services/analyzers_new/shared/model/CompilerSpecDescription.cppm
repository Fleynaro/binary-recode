/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve compiler identity metadata used by source language-specific guards.
// Abstract source contracts remain explicit until concrete native state semantics
// are transferred; unavailable behavior cannot return successful empty substitutes.
export module analyzers_new.model:CompilerSpecDescription;
import std;
export import :ModelTypes;
export import :CompilerSpecID;

export namespace ghidra::program::model::lang {

/// Preserve compiler identity metadata used by source language-specific guards.
class CompilerSpecDescription {
public:
    /// Destroy a concrete CompilerSpecDescription through its source boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/CompilerSpecDescription.java
    virtual ~CompilerSpecDescription() = default;
    /// Read compiler value identity. @return Original compiler ID.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/CompilerSpecDescription.java
    virtual CompilerSpecID getCompilerSpecID() const = 0;
    /// Read exact original compiler display name. @return Source text used by Go guards.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/CompilerSpecDescription.java
    virtual std::string getCompilerSpecName() const = 0;
    /// Read specification source description. @return Source metadata text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/CompilerSpecDescription.java
    virtual std::string getSource() const = 0;
};
}

