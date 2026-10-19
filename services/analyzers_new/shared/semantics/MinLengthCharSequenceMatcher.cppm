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
// Module purpose: Translate the original character-sequence state machine,
// retaining minimum character length, alignment, null-inclusive byte extents,
// and the deliberate reset behavior that leaves sequenceStartIndex unchanged.
export module analyzers_new.MinLengthCharSequenceMatcher;
import std;
import analyzers_new.CharSetRecognizer;
import analyzers_new.Sequence;
import analyzers_new.StringDataTypes;

export namespace ghidra::util::ascii {
using ghidra::program::model::data::StringDataType;
/// Finds aligned runs in a character stream with the original mutable state.
class MinLengthCharSequenceMatcher {
    /// Minimum accepted characters, excluding a terminating zero.
    const std::int32_t minimumSequenceLength;
    /// Character index where the active sequence began; reset intentionally retains it.
    std::int64_t sequenceStartIndex = -1;
    /// Character index most recently fed through addChar.
    std::int64_t currentIndex = -1;
    /// Whether accepted characters currently form an active aligned sequence.
    bool inAsciiSequence = false;
    /// Shared original character-set predicate, independent of stream width.
    std::shared_ptr<CharSetRecognizer> charSet;
    /// Last recognized sequence, cleared before each input/end operation.
    std::shared_ptr<Sequence> lastSequence;
    /// Required alignment measured in characters rather than bytes.
    std::int32_t alignment;

    /// Test alignment without changing the sequence state.
    /// @return Whether currentIndex is divisible by the configured alignment.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/MinLengthCharSequenceMatcher.java
    bool meetsAlignmentRequirement() const {
        if (alignment == 0) throw std::domain_error("/ by zero");
        return currentIndex % alignment == 0;
    }

    /// Close one active sequence and create a source StringDataType interval if long enough.
    /// @param start Active sequence's inclusive first character index.
    /// @param end Inclusive last character, possibly the zero terminator.
    /// @param nullTerminated Whether the last zero is excluded from minimum-length counting.
    /// @return True when lastSequence was created.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/MinLengthCharSequenceMatcher.java
    bool checkSequence(std::int64_t start, std::int64_t end, bool nullTerminated) {
        if (!inAsciiSequence) return false;
        inAsciiSequence = false;
        auto length = std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(end) -
            static_cast<std::uint64_t>(start) + 1U);
        if (nullTerminated) {
            length = std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(length) - 1U);
        }
        if (length >= minimumSequenceLength) {
            lastSequence = std::make_shared<Sequence>(start, end, StringDataType::dataType, nullTerminated);
        }
        return lastSequence != nullptr;
    }

public:
    /// Retain minimum, recognizer, and alignment without adding validation absent from Java.
    /// @param minimumSequenceLength Required characters excluding null.
    /// @param charSet Shared predicate, retained for this state machine's lifetime.
    /// @param alignment Required character-index divisibility.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/MinLengthCharSequenceMatcher.java
    MinLengthCharSequenceMatcher(std::int32_t minimumSequenceLength,
        std::shared_ptr<CharSetRecognizer> charSet, std::int32_t alignment)
        : minimumSequenceLength(minimumSequenceLength), charSet(std::move(charSet)), alignment(alignment) {}

    /// Add one decoded source character and possibly terminate an existing run.
    /// @param c Signed Java int decoded from one/two/four input bytes.
    /// @return True when this input terminated a sufficiently long active run.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/MinLengthCharSequenceMatcher.java
    bool addChar(std::int32_t c) {
        lastSequence = nullptr;
        currentIndex = std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(currentIndex) + 1U);
        if (charSet->contains(c)) {
            if (!inAsciiSequence && meetsAlignmentRequirement()) {
                sequenceStartIndex = currentIndex;
                inAsciiSequence = true;
            }
        }
        else if (c == 0) {
            return checkSequence(sequenceStartIndex, currentIndex, true);
        }
        else {
            return checkSequence(sequenceStartIndex,
                std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(currentIndex) - 1U), false);
        }
        return false;
    }
    /// Close at end of stream without pretending the sequence was null terminated.
    /// @return True when the current run passes minimum-length constraints.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/MinLengthCharSequenceMatcher.java
    bool endSequence() {
        lastSequence = nullptr;
        return checkSequence(sequenceStartIndex, currentIndex, false);
    }
    /// Restore source counters/flags while deliberately retaining sequenceStartIndex.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/MinLengthCharSequenceMatcher.java
    void reset() { currentIndex = -1; inAsciiSequence = false; lastSequence = nullptr; }
    /// Expose the current recognized source sequence identity.
    /// @return Nullable sequence, retained until the next add/end/reset.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/MinLengthCharSequenceMatcher.java
    std::shared_ptr<Sequence> getSequence() const { return lastSequence; }
};
}
