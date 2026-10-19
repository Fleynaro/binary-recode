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
// Module purpose: Retain the original byte-at-a-time matcher callback contract,
// including nullable last sequences and explicit end-of-contiguous-input/reset.
export module analyzers_new.ByteStreamCharMatcher;
import std;
export import analyzers_new.Sequence;
export namespace ghidra::util::ascii {
/// Stateful matcher interface whose lifetime is owned by AbstractStringSearcher.
class ByteStreamCharMatcher {
public:
    /// Permit destruction through the owned interface handle.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/ByteStreamCharMatcher.java (C++ ownership bridge)
    virtual ~ByteStreamCharMatcher() = default;
    /// Add one contiguous signed Java byte.
    /// @param b Next stream byte, preserving all eight bits.
    /// @return True only when this byte triggered an available sequence.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/ByteStreamCharMatcher.java
    virtual bool add(std::int8_t b) = 0;
    /// Complete the stream without synthesizing a null terminator.
    /// @return True when the final current sequence passes minimum-length rules.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/ByteStreamCharMatcher.java
    virtual bool endSequence() = 0;
    /// Expose the last sequence immediately after a successful add/end call.
    /// @return Nullable shared source sequence identity.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/ByteStreamCharMatcher.java
    virtual std::shared_ptr<Sequence> getSequence() = 0;
    /// Reset input-relative indices before a new contiguous memory range.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/ByteStreamCharMatcher.java
    virtual void reset() = 0;
};
}
