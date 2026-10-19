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
// Module purpose: Preserve the exact printable-ASCII-plus-CR/LF/TAB membership
// predicate. Locale-dependent isprint/isspace functions would change candidates.
export module analyzers_new.AsciiCharSetRecognizer;
import std;
import analyzers_new.CharSetRecognizer;
export namespace ghidra::util::ascii {
/// Exact source predicate used for every string matcher byte width.
class AsciiCharSetRecognizer final : public CharSetRecognizer {
public:
    /// Accept printable ASCII, carriage return, line feed, and tab only.
    /// @param c Signed Java int character, not narrowed before the comparisons.
    /// @return True for [' ','~'], 0x0d, 0x0a, or 0x09.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/AsciiCharSetRecognizer.java
    bool contains(std::int32_t c) override {
        return ((c >= ' ') && (c <= '~')) || c == 0x0d || c == 0x0a || c == 0x09;
    }
};
}
