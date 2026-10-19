/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: supply the unsigned one-byte built-in used by address-table index
// arrays. It preserves ByteDataType's stable name, width, equivalence class, and
// unsigned Scalar value so Listing receives a real byte datatype rather than an
// undefined or generic placeholder.
export module analyzers_new.model:ByteDataType;
import std;
export import :DataType;
export import :MemBuffer;
export import :Scalar;

export namespace ghidra::program::model::data {

/// Source unsigned-byte built-in used for address-table index storage.
class ByteDataType final : public DataType {
public:
    /// Canonical source singleton identity.
    static const std::shared_ptr<ByteDataType> dataType;

    /// Construct an unsigned byte datatype identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ByteDataType.java
    ByteDataType() = default;

    /// Report the fixed source byte width.
    /// @return One byte.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ByteDataType.java
    int getLength() const override { return 1; }

    /// Report the source datatype name.
    /// @return `byte`.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ByteDataType.java
    std::string getName() const override { return "byte"; }

    /// Report the built-in display name.
    /// @return The same stable name as `getName()`.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/BuiltIn.java
    std::string getDisplayName() const override { return getName(); }

    /// Compare source built-in identity classes.
    /// @param dataType Candidate type, possibly null.
    /// @return True only for another ByteDataType instance.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/AbstractIntegerDataType.java
    bool isEquivalent(const DataTypePtr& dataType) const override {
        return std::dynamic_pointer_cast<ByteDataType>(dataType) != nullptr;
    }

    /// Decode the source byte as an unsigned eight-bit Scalar.
    /// @param buf Buffer positioned at the value's first byte.
    /// @param settings Source value settings, unused by the raw byte decoder.
    /// @param length Listing length, unused for this fixed-size datatype.
    /// @return Unsigned eight-bit Scalar or monostate on memory-access failure.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ByteDataType.java
    DataTypeValue getValue(mem::MemBuffer& buf, const ghidra::docking::settings::Settings& settings,
        int length) const override {
        (void)settings;
        (void)length;
        try {
            return scalar::Scalar(8, buf.getUnsignedByte(0), false);
        }
        catch (const mem::MemoryAccessException&) {
            return std::monostate{};
        }
    }
};

/// Share the original static built-in object across program type managers.
inline const std::shared_ptr<ByteDataType> ByteDataType::dataType = std::make_shared<ByteDataType>();

}
