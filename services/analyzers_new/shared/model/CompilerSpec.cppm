/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve compiler identity, data organization and injection-library access.
// Abstract source contracts remain explicit until concrete native state semantics
// are transferred; unavailable behavior cannot return successful empty substitutes.
export module analyzers_new.model:CompilerSpec;
import std;
export import :ModelTypes;
export import :CompilerSpecID;
export import :CompilerSpecDescription;
export import :DataOrganization;

export namespace ghidra::program::model::lang {

/// Preserve compiler identity, data organization and injection-library access.
class CompilerSpec {
public:
    /// Destroy a concrete CompilerSpec through its source boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/CompilerSpec.java
    virtual ~CompilerSpec() = default;
    /// Read exact compiler specification ID. @return Source immutable value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/CompilerSpec.java
    virtual CompilerSpecID getCompilerSpecID() const = 0;
    /// Read compiler description. @return Specification-owned metadata.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/CompilerSpec.java
    virtual CompilerSpecDescription& getCompilerSpecDescription() const = 0;
    /// Read compiler data sizes. @return Specification-owned data organization.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/CompilerSpec.java
    virtual data::DataOrganization& getDataOrganization() const = 0;
    /// Read call-fixup/other injection registry. @return Compiler-owned original library.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/CompilerSpec.java
    virtual PcodeInjectLibrary& getPcodeInjectLibrary() const = 0;
    /// Read compiler stack pointer register. @return Register identity or null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/CompilerSpec.java
    virtual RegisterPtr getStackPointer() const = 0;
};
}

