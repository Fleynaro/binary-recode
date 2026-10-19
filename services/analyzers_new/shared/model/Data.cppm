/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve defined/undefined data identity, data types and Java value categories.
// This source interface is abstract. Concrete in-memory storage behavior is a
// separate dependency; no pending operation reports fabricated success.
export module analyzers_new.model:Data;
import std;
export import :ModelTypes;
export import :JavaIterator;
export import :CodeUnit;
export import :DataTypeValue;
export import :Settings;

export namespace ghidra::program::model::listing {
/// Java Object values used by the selected analyzers; additional source categories remain pending.
using DataValue = data::DataTypeValue;
/// Preserve defined/undefined data identity, data types and Java value categories.
class Data : public virtual CodeUnit, public ghidra::docking::settings::Settings {
public:
    /// Destroy a concrete Data through its original polymorphic boundary.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Data.java
    virtual ~Data() = default;
    /// Read stored type identity. @return Source DataType reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Data.java
    virtual data::DataTypePtr getDataType() const = 0;
    /// Read typedef-unwrapped source type. @return Original base type identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Data.java
    virtual data::DataTypePtr getBaseDataType() const = 0;
    /// Test explicit data definition. @return False for source synthetic undefined units.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Data.java
    virtual bool isDefined() const = 0;
    /// Test source base data type pointer predicate. @return True when original data is pointer-typed.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Data.java
    virtual bool isPointer() const = 0;
    /// Test source array predicate. @return True for array data types.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Data.java
    virtual bool isArray() const = 0;
    /// Decode source Java value category. @return Null, address, integer or text value without category collapse.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Data.java
    virtual DataValue getValue() const = 0;
    /// Add a user-defined memory reference for this data value at the source data operand index.
    /// @param refAddr Non-null memory target. @param type Source reference semantic type.
    /// @sideeffects Mutates the owning Program reference manager and posts its source events.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Data.java (addValueReference)
    virtual void addValueReference(const address::AddressPtr& refAddr, const symbol::RefType& type) = 0;
    /// Remove this data value's memory reference to one target, retaining unrelated destinations.
    /// @param refAddr Non-null target selected at the source data operand index.
    /// @sideeffects Removes the matching Program reference if present.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Data.java (removeValueReference)
    virtual void removeValueReference(const address::AddressPtr& refAddr) = 0;
    /// Read composite/array components. @return Source component count.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Data.java
    virtual int getNumComponents() const = 0;
    /// Read one source child component. @param index Nonnegative component index. @return Component or null as in source.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Data.java
    virtual DataPtr getComponent(int index) const = 0;
    /// Read containing composite data. @return Parent component or null at listing root.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Data.java
    virtual DataPtr getParent() const = 0;
    /// Read the leaf primitive containing a source byte offset. @param offset Zero-based byte within this data. @return Leaf component, this object for primitive data, or null out of range.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Data.java
    virtual DataPtr getPrimitiveAt(int offset) const = 0;
};
}
