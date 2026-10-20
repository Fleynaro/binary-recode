/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Preserve required type identity and source data-size/equivalence contracts.
// These are original abstract model contracts; concrete storage and behavioral
// dependencies remain explicit and cannot produce successful placeholder results.
export module analyzers_new.model:DataType;
import std;
export import :ModelTypes;
export import :DataTypeValue;
export import :Settings;
export import :SettingsDefinition;


export namespace ghidra::program::model::data {

/// Preserve required type identity and source data-size/equivalence contracts.
class DataType {
public:
    /// Destroy a concrete DataType through its source interface.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataType.java
    virtual ~DataType() = default;
    /// Original undefined-byte singleton; defined once Undefined1DataType is transferred.
    static const DataTypePtr DEFAULT;
    /// Read source storage size. @return Fixed byte size or original dynamic/unsized sentinel.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataType.java
    virtual int getLength() const = 0;
    /// Read immutable source type name. @return Original base name.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataType.java
    virtual std::string getName() const = 0;
    /// Read the canonical source category-qualified type path used for Program data serialization.
    /// @return Full path beginning at the datatype root; built-in root types use `/` plus their source name.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataType.java
    virtual std::string getPathName() const { return "/" + getName(); }
    /// Return the type's root default-label prefix, or empty when labels must use the generic dynamic-name fallback.
    /// @return Source default label prefix when defined for this datatype.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataType.java
    virtual std::optional<std::string> getDefaultLabelPrefix() const { return std::nullopt; }
    /// Read source display type text. @return Original display name, including pointer/array syntax.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataType.java
    virtual std::string getDisplayName() const = 0;
    /// Compare source structural type equivalence. @param dataType Candidate or null. @return Source semantic equivalence, not shared-pointer identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataType.java
    virtual bool isEquivalent(const DataTypePtr& dataType) const = 0;
    /// Decode the source Java value from a memory buffer. @param buf Source relative bytes. @param length Listing-defined byte length. @return Source value category; unknown concrete type behavior fails explicitly.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataType.java
    virtual DataTypeValue getValue(mem::MemBuffer& buf, const ghidra::docking::settings::Settings& settings, int length) const { (void)buf; (void)settings; (void)length; throw std::logic_error("This data type's source value decoder has not been ported"); }
    /// Read source display/storage setting definitions. @return Original-order definition identities; pending concrete type contracts fail explicitly.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataType.java
    virtual std::vector<ghidra::docking::settings::SettingsDefinitionPtr> getSettingsDefinitions() const { throw std::logic_error("This data type's source settings definitions have not been ported"); }
};
}
