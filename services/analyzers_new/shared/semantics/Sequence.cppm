/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// Module purpose: Retain the byte-stream matcher's inclusive candidate interval,
// encoding datatype identity, and termination state without converting its
// indices into program addresses before the StringSearcher callback does so.
export module analyzers_new.Sequence;
import std;
import analyzers_new.StringDataTypes;
export namespace ghidra::util::ascii {
using ghidra::program::model::data::AbstractStringDataType;
/// Immutable matcher interval with source Java value equality and wrapping hash.
class Sequence {
    /// Inclusive index where the recognized byte/character sequence begins.
    std::int64_t start;
    /// Inclusive sequence end; a null terminator is included when present.
    std::int64_t end;
    /// Whether the terminating input character was zero.
    bool nullTerminated;
    /// Shared encoding datatype object; equality checks its runtime class.
    std::shared_ptr<AbstractStringDataType> stringDataType;
public:
    /// Store source indices and datatype without normalization.
    /// @param start Inclusive first index in the current stream.
    /// @param end Inclusive last index in the current stream.
    /// @param stringDataType Encoding datatype retained by shared ownership.
    /// @param nullTerminated Whether the zero terminator belongs to this interval.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/Sequence.java
    Sequence(std::int64_t start, std::int64_t end,
        std::shared_ptr<AbstractStringDataType> stringDataType, bool nullTerminated)
        : start(start), end(end), nullTerminated(nullTerminated), stringDataType(std::move(stringDataType)) {}
    /// Preserve runtime class comparison for possible subclasses.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/Sequence.java (C++ runtime type bridge)
    virtual ~Sequence() = default;
    /// Read the inclusive sequence start.
    /// @return Original signed Java long start index.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/Sequence.java
    std::int64_t getStart() const { return start; }
    /// Read the inclusive sequence end.
    /// @return Original signed Java long end index.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/Sequence.java
    std::int64_t getEnd() const { return end; }
    /// Query the original sequence terminator flag.
    /// @return True when the zero character was included at the end.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/Sequence.java
    bool isNullTerminated() const { return nullTerminated; }
    /// Expose the retained datatype object.
    /// @return Shared encoding datatype without cloning its identity.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/Sequence.java
    std::shared_ptr<AbstractStringDataType> getStringDataType() const { return stringDataType; }
    /// Compare source object class, bounds, termination, and datatype runtime class.
    /// @param obj Nullable other sequence object.
    /// @return Exact source equality rather than datatype display-name equality.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/Sequence.java
    bool equals(const std::shared_ptr<Sequence>& obj) const {
        if (obj == nullptr) return false;
        if (obj.get() == this) return true;
        if (typeid(*obj) != typeid(*this)) return false;
        return start == obj->start && end == obj->end && nullTerminated == obj->nullTerminated &&
            typeid(*stringDataType) == typeid(*obj->stringDataType);
    }
    /// Preserve Java's long addition followed by signed int truncation.
    /// @return Low signed 32 bits of the endpoint sum.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/Sequence.java
    std::int32_t hashCode() const {
        return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(
            static_cast<std::uint64_t>(start) + static_cast<std::uint64_t>(end)));
    }
    /// Read the source debug representation.
    /// @return Parenthesized bounds, display datatype, and lower-case boolean.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/Sequence.java
    std::string toString() const {
        return "(" + std::to_string(start) + "," + std::to_string(end) + "," +
            stringDataType->getDisplayName() + "," + (nullTerminated ? "true" : "false") + ")";
    }
    /// Preserve the original long interval arithmetic and narrowing to Java int.
    /// @return Low signed 32 bits of end-start+1.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/Sequence.java
    std::int32_t getLength() const {
        return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(
            static_cast<std::uint64_t>(end) - static_cast<std::uint64_t>(start) + 1U));
    }
};
}
