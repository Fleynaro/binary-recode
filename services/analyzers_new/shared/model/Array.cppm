/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: preserve the source array-kind boundary independently of concrete
// storage, so Undefined and listing component queries retain original dynamic type tests.
export module analyzers_new.model:Array;
export import :DataType;

export namespace ghidra::program::model::data {
/// Source repeated-data contract; zero elements and instance byte size remain distinct.
class Array : public DataType {
public:
    /// Read array element type. @return Source manager-resolved type identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Array.java
    virtual DataTypePtr getDataType() const = 0;
    /// Read original element count. @return Nonnegative Java int count, including zero.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Array.java
    virtual int getNumElements() const = 0;
    /// Read source storage stride. @return Element-aligned byte length.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Array.java
    virtual int getElementLength() const = 0;
};
}
