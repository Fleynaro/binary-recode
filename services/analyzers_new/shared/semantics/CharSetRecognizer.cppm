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
// Module purpose: Retain the pluggable character-set predicate used by original
// byte-stream string matchers; membership is independent of encoding width.
export module analyzers_new.CharSetRecognizer;
import std;
export namespace ghidra::util::ascii {
/// Character-set contract retained by matcher instances through shared ownership.
class CharSetRecognizer {
public:
    /// Destroy implementations through their owned interface handle.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/CharSetRecognizer.java (C++ interface lifetime bridge)
    virtual ~CharSetRecognizer() = default;
    /// Decide whether an input integer character belongs to the accepted set.
    /// @param c Signed Java int value after the byte-width converter.
    /// @return True when the character extends a recognized sequence.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/CharSetRecognizer.java
    virtual bool contains(std::int32_t c) = 0;
};
}
