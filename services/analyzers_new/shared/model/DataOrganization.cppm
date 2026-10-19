/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve compiler-selected primitive sizes and pointer interpretation.
// These are original abstract model contracts; concrete storage and behavioral
// dependencies remain explicit and cannot produce successful placeholder results.
export module analyzers_new.model:DataOrganization;
import std;
export import :ModelTypes;


export namespace ghidra::program::model::data {

/// Preserve compiler-selected primitive sizes and pointer interpretation.
class DataOrganization {
public:
    /// Destroy a concrete DataOrganization through its source interface.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataOrganization.java
    virtual ~DataOrganization() = default;
    /// Read compiler byte order. @return Source byte-order policy.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataOrganization.java
    virtual bool isBigEndian() const = 0;
    /// Read default storage pointer bytes. @return Compiler-selected size, independent of address-space absolute width.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataOrganization.java
    virtual int getPointerSize() const = 0;
    /// Read in-memory pointer left shift. @return Source shift amount; zero disables shifted pointers.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataOrganization.java
    virtual int getPointerShift() const = 0;
    /// Read wchar_t storage width. @return Compiler-selected wide-character bytes.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataOrganization.java
    virtual int getWideCharSize() const = 0;
    /// Read char storage width. @return Compiler-selected character bytes.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataOrganization.java
    virtual int getCharSize() const = 0;
};
}

