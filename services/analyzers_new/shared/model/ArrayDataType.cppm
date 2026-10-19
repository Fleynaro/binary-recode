/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: represent fixed-element arrays as real Array model values. Address
// table analysis uses this type for the byte-index tail, while Undefined uses the
// same Array contract for larger undefined storage. Count, element type and stride
// remain separately observable as they are in Ghidra's ArrayDataType.
export module analyzers_new.model:ArrayDataType;
import std;
export import :Array;

export namespace ghidra::program::model::data {

/// Fixed-stride array datatype with source name, count, and element identity.
class ArrayDataType final : public Array {
    /// Retained source element datatype.
    DataTypePtr dataType_;
    /// Number of logical elements; zero arrays occupy one byte when placed.
    int numElements_;
    /// Byte distance between consecutive elements.
    int elementLength_;

public:
    /// Construct an array from its element type, count and stride.
    /// @param dataType Element datatype retained by the array; must be non-null.
    /// @param numElements Nonnegative source element count.
    /// @param elementLength Positive byte stride; -1 selects the element's natural fixed size.
    /// @throws std::invalid_argument when the source array dimensions are invalid.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ArrayDataType.java
    ArrayDataType(DataTypePtr dataType, int numElements, int elementLength = -1)
        : dataType_(std::move(dataType)), numElements_(numElements),
          elementLength_(elementLength < 0 && dataType_ ? dataType_->getLength() : elementLength) {
        if (!dataType_ || numElements_ < 0 || elementLength_ < 1) {
            throw std::invalid_argument("Array datatype requires an element type, nonnegative count, and positive stride");
        }
    }

    /// Report source instance byte size, retaining Java's one-byte zero-array convention.
    /// @return Count times element stride, or one for a zero-count array.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ArrayDataType.java
    int getLength() const override {
        if (numElements_ == 0) return 1;
        return std::bit_cast<std::int32_t>(std::uint32_t(numElements_) * std::uint32_t(elementLength_));
    }

    /// Report the normal source element-array name.
    /// @return Element name followed by its count in brackets.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ArrayDataType.java
    std::string getName() const override {
        return dataType_->getName() + "[" + std::to_string(numElements_) + "]";
    }

    /// Report the display form for this fixed array.
    /// @return Element display name followed by its count in brackets.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ArrayDataType.java
    std::string getDisplayName() const override {
        return dataType_->getDisplayName() + "[" + std::to_string(numElements_) + "]";
    }

    /// Compare array shape and the source element datatype contract.
    /// @param candidate Candidate type, possibly null.
    /// @return True when candidate is an equivalent Array with the same count and element type.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/ArrayDataType.java
    bool isEquivalent(const DataTypePtr& candidate) const override {
        auto array = std::dynamic_pointer_cast<Array>(candidate);
        return array && numElements_ == array->getNumElements() &&
            dataType_->isEquivalent(array->getDataType()) &&
            (dataType_->getLength() > 0 || elementLength_ == array->getElementLength());
    }

    /// Return the retained element datatype.
    /// @return Source element identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Array.java
    DataTypePtr getDataType() const override { return dataType_; }

    /// Return the source logical element count.
    /// @return Nonnegative number of repeated elements.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Array.java
    int getNumElements() const override { return numElements_; }

    /// Return the element stride used in source size calculations.
    /// @return Positive bytes per element.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Array.java
    int getElementLength() const override { return elementLength_; }
};

}
