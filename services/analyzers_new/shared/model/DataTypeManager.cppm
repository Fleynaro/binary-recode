/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve program type resolution and compiler data organization.
// These are original abstract model contracts; concrete storage and behavioral
// dependencies remain explicit and cannot produce successful placeholder results.
export module analyzers_new.model:DataTypeManager;
import std;
export import :ModelTypes;
export import :DataOrganization;
export import :DataType;

export namespace ghidra::program::model::data {

/// Preserve program type resolution and compiler data organization.
class DataTypeManager {
public:
    /// Destroy a concrete DataTypeManager through its source interface.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataTypeManager.java
    virtual ~DataTypeManager() = default;
    /// Read source compiler-selected organization. @return Manager-owned organization reference.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataTypeManager.java
    virtual DataOrganization& getDataOrganization() const = 0;
    /// Resolve a type through original conflict/default policy. @param dataType Type graph. @param handler Source null default conflict handler. @return Canonical manager type identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataTypeManager.java
    virtual DataTypePtr resolve(const DataTypePtr& dataType, std::nullptr_t handler) = 0;
    /// Add a source type graph. @param dataType Requested type. @param handler Source null conflict handler. @return Stored type under original conflict rules.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataTypeManager.java
    virtual DataTypePtr addDataType(const DataTypePtr& dataType, std::nullptr_t handler) = 0;
};
}

