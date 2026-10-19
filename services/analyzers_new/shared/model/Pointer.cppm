/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: retain the original pointer type interface used by dynamic
// analyzer type checks, keeping null target type and dynamic storage width explicit.
export module analyzers_new.model:Pointer;
export import :DataType;

export namespace ghidra::program::model::data {
/// Source pointer-kind contract; concrete pointer types own target-type references.
class Pointer : public DataType {
public:
    /// Read nullable pointed-to type. @return Source target type or null for untyped pointers.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Pointer.java
    virtual DataTypePtr getDataType() const = 0;
    /// Test dynamic compiler-selected pointer width. @return Source language-dependent-width state.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Pointer.java
    virtual bool hasLanguageDependantLength() const = 0;
};
}
