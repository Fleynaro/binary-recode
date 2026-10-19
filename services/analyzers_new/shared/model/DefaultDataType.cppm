/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: preserve the unique default undefined-byte singleton, its
// identity-only equivalence and source signed Scalar decoding. This type is
// deliberately distinct from the explicitly defined Undefined1DataType.
export module analyzers_new.model:DefaultDataType;
import std;
export import :DataType;
export import :MemBuffer;

export namespace ghidra::program::model::data {
/// Source default undefined byte; no caller can construct another singleton.
class DefaultDataType final : public DataType {
    /// Create only the original static default instance.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DefaultDataType.java
    DefaultDataType() = default;
public:
    /// Original globally shared default undefined-byte type.
    static const std::shared_ptr<DefaultDataType> dataType;
    /// Read original stored type name. @return Exactly undefined.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DefaultDataType.java (DataTypeImpl superclass)
    std::string getName() const override { return "undefined"; }
    /// Read source default display name. @return Original undefined text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/AbstractDataType.java
    std::string getDisplayName() const override { return getName(); }
    /// Read source undefined storage size. @return One byte.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DefaultDataType.java
    int getLength() const override { return 1; }
    /// Preserve singleton-only equivalence. @param dt Candidate source type. @return True only for this exact object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DefaultDataType.java
    bool isEquivalent(const DataTypePtr& dt) const override { return dt.get() == this; }
    /// Decode source signed eight-bit Scalar. @param buf Relative source memory. @param length Original unused requested length. @return Scalar or null category on MemoryAccessException.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DefaultDataType.java
    DataTypeValue getValue(mem::MemBuffer& buf, const ghidra::docking::settings::Settings& settings, int length) const override { (void)settings; (void)length; try { return scalar::Scalar(8, buf.getByte(0)); } catch (const mem::MemoryAccessException&) { return std::monostate{}; } }
    /// Read the original DataTypeImpl empty setting-definition array. @return Empty source metadata, not built-in mutability definitions.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataTypeImpl.java
    std::vector<ghidra::docking::settings::SettingsDefinitionPtr> getSettingsDefinitions() const override { return {}; }
};
inline const std::shared_ptr<DefaultDataType> DefaultDataType::dataType{new DefaultDataType()};
inline const DataTypePtr DataType::DEFAULT = DefaultDataType::dataType;
}
