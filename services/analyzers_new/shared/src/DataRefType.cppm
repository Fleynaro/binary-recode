/* ###
 * IP: GHIDRA
 * REVIEWED: YES
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 * 
 *      http://www.apache.org/licenses/LICENSE-2.0
 * 
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// C++23 translation of Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/DataRefType.java
// Module purpose: Preserve the independent read/write/indirection bits of Java
// data references. Generic DATA, PARAM, THUNK and EXTERNAL remain data types even
// when none of these access bits is set, protecting reference-manager predicates.
export module analyzers_new.reference_types:DataRefType;
import :RefType;
import std;

export namespace ghidra::program::model::symbol {
/// Immutable final data-reference type; all access-bit combinations remain distinguishable.
class DataRefType final : public RefType {
    /// Original combined bit mask; bit tests must not collapse READ_WRITE into one direction.
    std::int32_t access_{};
public:
    /// Original read bit; public here to model Java package access across module partitions.
    static constexpr std::int32_t READX = 1;
    /// Original write bit, independent of the read bit.
    static constexpr std::int32_t WRITEX = 2;
    /// Original indirect-access bit, independent of read/write direction.
    static constexpr std::int32_t INDX = 4;

    /// Construct the original type without normalizing or validating its access mask.
    /// @param type Signed-byte Ghidra storage ID.
    /// @param name Original internal name owned by the immutable base object.
    /// @param access Java bit mask; extra bits are retained rather than rejected.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/DataRefType.java
    DataRefType(std::int8_t type, std::string name, std::int32_t access)
        : RefType(type, std::move(name)), access_(access) {}

    /// Mark every instance as data even when all access bits are zero.
    /// @return True for DATA, PARAM, THUNK, EXTERNAL and all directional data references.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/DataRefType.java
    [[nodiscard]] bool isData() const noexcept override { return true; }
    /// Test the original read bit independently of every other access bit.
    /// @return True if and only if READX is present.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/DataRefType.java
    [[nodiscard]] bool isRead() const noexcept override { return (access_ & READX) == READX; }
    /// Test the original write bit independently of every other access bit.
    /// @return True if and only if WRITEX is present.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/DataRefType.java
    [[nodiscard]] bool isWrite() const noexcept override { return (access_ & WRITEX) == WRITEX; }
    /// Use the data access bit rather than the base INDIRECTION singleton check.
    /// @return True if and only if INDX is present.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/DataRefType.java
    [[nodiscard]] bool isIndirect() const noexcept override { return (access_ & INDX) == INDX; }
};
} // namespace ghidra::program::model::symbol
