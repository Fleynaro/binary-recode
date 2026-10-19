/* ###
 * IP: GHIDRA
 * REVIEWED: YES
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// Module purpose: Preserve the original byte widths selected by string matchers
// without conflating the UTF8-labelled single-byte matcher with Unicode decoding.
export module analyzers_new.CharWidth;
import std;
export namespace ghidra::util::ascii {
/// Java enum analogue whose declared values determine matcher byte grouping.
class CharWidth final {
    /// Number of bytes grouped before passing one character to the recognizer.
    std::int32_t size_;
    /// Construct one source enum value.
    /// @param size Byte grouping for the declared width.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/CharWidth.java
    constexpr explicit CharWidth(std::int32_t size) : size_(size) {}
public:
    /// Single-byte input grouping, with ASCII membership enforced separately.
    static const CharWidth UTF8;
    /// Two-byte input grouping, interpreted with program endianness.
    static const CharWidth UTF16;
    /// Four-byte input grouping, interpreted with program endianness.
    static const CharWidth UTF32;
    /// Read the declared source byte grouping.
    /// @return One, two, or four bytes per input character.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/CharWidth.java
    constexpr std::int32_t size() const { return size_; }
    /// Compare source enum identities represented by their unique widths.
    /// @param other Another declared width.
    /// @return Whether both handles denote the same source enum value.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/CharWidth.java (implicit Java Enum equality)
    constexpr bool operator==(const CharWidth& other) const = default;
};
inline constexpr CharWidth CharWidth::UTF8(1);
inline constexpr CharWidth CharWidth::UTF16(2);
inline constexpr CharWidth CharWidth::UTF32(4);
}
