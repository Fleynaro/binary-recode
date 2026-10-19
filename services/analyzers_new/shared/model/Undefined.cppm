/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: preserve Undefined's type family and the classification contract
// used by listing and reference analysis. Fixed-width identities remain distinct,
// and large undefined storage is represented by an Array whose element type is
// Undefined1, matching the original helper rather than treating every byte range
// as the DefaultDataType singleton.
export module analyzers_new.model:Undefined;
import std;
export import :ArrayDataType;
export import :Array;
export import :DefaultDataType;
export import :DataType;
export import :MemBuffer;
export import :Scalar;

export namespace ghidra::program::model::data {

/// Common identity and value semantics for Ghidra's fixed-width undefined types.
/// The protected constructor prevents callers from manufacturing unrelated members
/// of the built-in family; instances are selected through Undefined's factory.
class Undefined : public DataType {
    /// Original byte width, selecting one of the eight built-in source identities.
    int size_;

protected:
    /// Retain the source width for a concrete undefined built-in.
    /// @param size Fixed byte size in the inclusive range 1 through 8.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Undefined.java
    explicit Undefined(int size) : size_(size) {
        if (size < 1 || size > 8) throw std::invalid_argument("Undefined built-in size must be between 1 and 8");
    }

public:
    /// Return the fixed size of this undefined built-in.
    /// @return Number of bytes represented by this type.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Undefined1DataType.java and Undefined8DataType.java
    int getLength() const override { return size_; }

    /// Return the source built-in name for this width.
    /// @return `undefined1` through `undefined8`.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Undefined1DataType.java
    std::string getName() const override { return "undefined" + std::to_string(size_); }

    /// Preserve the built-in display spelling used by listings.
    /// @return Same source name as `getName()`.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/BuiltIn.java
    std::string getDisplayName() const override { return getName(); }

    /// Compare fixed built-in identities by their source width.
    /// @param dataType Candidate datatype, possibly null.
    /// @return True only for another Undefined instance of the same width.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Undefined1DataType.java
    bool isEquivalent(const DataTypePtr& dataType) const override {
        auto other = std::dynamic_pointer_cast<Undefined>(dataType);
        return other && other->size_ == size_;
    }

    /// Decode the original unsigned bit pattern for a fixed-width undefined value.
    /// @param buf Memory buffer whose origin is the value's first byte.
    /// @param settings Display settings, unused by the source's raw-value decoding.
    /// @param length Requested listing length, unused for fixed built-in storage.
    /// @return Unsigned Scalar with exactly the source datatype's bit width.
    /// @throws ghidra::program::model::mem::MemoryAccessException when any byte is unreadable.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Undefined1DataType.java and Undefined8DataType.java
    DataTypeValue getValue(mem::MemBuffer& buf, const ghidra::docking::settings::Settings& settings,
        int length) const override {
        (void)settings;
        (void)length;
        std::uint64_t value = 0;
        for (int index = 0; index < size_; ++index) {
            const auto byte = std::uint8_t(buf.getByte(index));
            const auto shift = buf.isBigEndian() ? (size_ - index - 1) * 8 : index * 8;
            value |= std::uint64_t(byte) << shift;
        }
        return scalar::Scalar(size_ * 8, std::bit_cast<std::int64_t>(value), false);
    }

    /// Return the eight source singleton identities, ordered by byte width.
    /// @return A copied array of stable shared builtin objects.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Undefined.java
    static std::array<std::shared_ptr<Undefined>, 8> getUndefinedDataTypes();

    /// Select the source datatype for an arbitrary requested storage width.
    /// @param size Requested byte size; nonpositive sizes map to DefaultDataType.
    /// @return DefaultDataType, one fixed-width builtin, or an array of undefined bytes.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Undefined.java
    static DataTypePtr getUndefinedDataType(int size);

    /// Classify all source representations of undefined storage.
    /// @param dataType Candidate datatype, possibly null.
    /// @return True for DefaultDataType, a fixed Undefined type, or an array of either.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Undefined.java
    static bool isUndefined(const DataTypePtr& dataType);

    /// Classify the source ArrayDataType form used for more than eight undefined bytes.
    /// @param dataType Candidate datatype, possibly null.
    /// @return True when it is an Array whose element type is DefaultDataType or Undefined.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Undefined.java
    static bool isUndefinedArray(const DataTypePtr& dataType);
};

/// Concrete fixed-width member; construction is kept private to the family factory.
class UndefinedSizedDataType final : public Undefined {
    /// Keep instances canonical, as the original static `dataType` fields do.
    /// Construct the built-in datatype selected by the family factory.
    /// @param size Fixed byte width from one through eight.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Undefined1DataType.java
    explicit UndefinedSizedDataType(int size) : Undefined(size) {}
    friend class Undefined;
};

/// Return canonical source-sized undefined builtins.
/// @return Eight stable instances in ascending byte-size order.
/// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Undefined.java
inline std::array<std::shared_ptr<Undefined>, 8> Undefined::getUndefinedDataTypes() {
    static const std::array<std::shared_ptr<Undefined>, 8> types = [] {
        std::array<std::shared_ptr<Undefined>, 8> result{};
        for (int size = 1; size <= 8; ++size) {
            result[std::size_t(size - 1)] = std::shared_ptr<Undefined>(new UndefinedSizedDataType(size));
        }
        return result;
    }();
    return types;
}

/// Select the canonical or array-backed undefined datatype.
/// @param size Requested byte count.
/// @return The source-mapped type for the requested width.
/// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Undefined.java
inline DataTypePtr Undefined::getUndefinedDataType(int size) {
    if (size < 1) return DefaultDataType::dataType;
    if (size > 8) return std::make_shared<ArrayDataType>(getUndefinedDataTypes()[0], size, 1);
    return getUndefinedDataTypes()[std::size_t(size - 1)];
}

/// Detect the source's direct built-in undefined representations.
/// @param dataType Candidate datatype, possibly null.
/// @return True for DefaultDataType or the Undefined family.
/// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Undefined.java
inline bool Undefined::isUndefined(const DataTypePtr& dataType) {
    return std::dynamic_pointer_cast<DefaultDataType>(dataType) != nullptr ||
        std::dynamic_pointer_cast<Undefined>(dataType) != nullptr || isUndefinedArray(dataType);
}

/// Detect arrays whose source base type is undefined.
/// @param dataType Candidate datatype, possibly null.
/// @return True for an Array with DefaultDataType or Undefined elements.
/// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Undefined.java
inline bool Undefined::isUndefinedArray(const DataTypePtr& dataType) {
    auto array = std::dynamic_pointer_cast<Array>(dataType);
    if (!array) return false;
    auto element = array->getDataType();
    return std::dynamic_pointer_cast<Undefined>(element) != nullptr ||
        std::dynamic_pointer_cast<DefaultDataType>(element) != nullptr;
}

}
