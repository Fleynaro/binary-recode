/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * See http://www.apache.org/licenses/LICENSE-2.0.
 */
// Module purpose: adapt one-, two-, and four-byte program memory streams to the
// existing Java-compatible character-sequence matcher. Independent byte offsets
// retain overlapping UTF-16/UTF-32 candidate discovery at alignment one.
export module analyzers_new.MultiByteCharMatcher;
import std;
import analyzers_new.ByteStreamCharMatcher;
import analyzers_new.CharSetRecognizer;
import analyzers_new.CharWidth;
import analyzers_new.MinLengthCharSequenceMatcher;
import analyzers_new.Sequence;
import analyzers_new.StringDataTypes;

export namespace ghidra::util::ascii {
using ghidra::program::model::data::AbstractStringDataType;
using ghidra::program::model::data::UnicodeDataType;
using ghidra::program::model::data::Unicode32DataType;

/// One source byte stream matcher for a specific encoding width and byte offset.
class MultiByteCharMatcher final : public ByteStreamCharMatcher {
    /// Stateful original minimum-length/alignment character matcher.
    MinLengthCharSequenceMatcher charMatcher_;
    /// Number of bytes consumed relative to this contiguous range.
    std::int64_t index_ = -1;
    /// First eligible byte offset within the width grouping.
    std::int32_t offset_;
    /// Bytes accumulated for the current multi-byte character.
    std::array<std::int8_t, 4> bytes_{};
    /// Source byte order used to decode each complete code unit.
    bool bigEndian_;
    /// Bytes per encoded character, equal to the source CharWidth value.
    std::int32_t bytesPerChar_;
    /// Width identity selects the output datatype and one-byte fast path.
    CharWidth charWidth_;

    /// Translate the configured byte alignment into a character-index alignment.
    /// @param alignment Required start-address byte alignment.
    /// @param bytesInChar Encoded character byte count.
    /// @return At least one character per aligned start.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/MultiByteCharMatcher.java
    static std::int32_t computeCharSequenceAlignment(std::int32_t alignment, std::int32_t bytesInChar) {
        return std::max(alignment / bytesInChar, 1);
    }

    /// Decode a complete source-endian Java char/int while preserving signed UTF-32 bits.
    /// @return Signed 16-bit extension for UTF-16 or signed 32-bit UTF-32 value.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/MultiByteCharMatcher.java
    std::int32_t decodeCharacter() const {
        std::uint32_t bits = 0;
        for (std::int32_t i = 0; i < bytesPerChar_; ++i) {
            const auto byte = static_cast<std::uint8_t>(bytes_[static_cast<std::size_t>(i)]);
            const auto shift = bigEndian_ ? (bytesPerChar_ - i - 1) * 8 : i * 8;
            bits |= static_cast<std::uint32_t>(byte) << shift;
        }
        if (bytesPerChar_ == 2) return static_cast<std::int16_t>(bits);
        return std::bit_cast<std::int32_t>(bits);
    }

public:
    /// Initialize original byte grouping, byte offset, endian conversion, and alignment.
    /// @param minLength Required accepted characters, not including a zero terminator.
    /// @param charSet Shared accepted-character recognizer.
    /// @param charWidth One-, two-, or four-byte source character width.
    /// @param bigEndian Program byte-order policy.
    /// @param alignment Required byte alignment for sequence starts.
    /// @param offset Independent stream-byte offset used for overlapping wide matches.
    /// @throws std::invalid_argument When offset is outside the character grouping.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/MultiByteCharMatcher.java
    MultiByteCharMatcher(std::int32_t minLength, std::shared_ptr<CharSetRecognizer> charSet,
        CharWidth charWidth, bool bigEndian, std::int32_t alignment, std::int32_t offset)
        : charMatcher_(minLength, std::move(charSet), computeCharSequenceAlignment(alignment, charWidth.size())),
          offset_(offset), bigEndian_(bigEndian), bytesPerChar_(charWidth.size()), charWidth_(charWidth) {
        if (offset_ < 0 || offset_ >= bytesPerChar_)
            throw std::invalid_argument("offset must be between 0 and bytesPerChar");
    }

    /// Feed a source signed Java byte and advance the sequence matcher on complete code units.
    /// @param byte Next contiguous memory byte; all eight bits are retained.
    /// @return True when a sequence was closed by this character.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/MultiByteCharMatcher.java
    bool add(std::int8_t byte) override {
        if (charWidth_ == CharWidth::UTF8)
            return charMatcher_.addChar(static_cast<std::uint8_t>(byte));
        // Java long counters wrap; perform the addition on unsigned bits to avoid C++ signed UB.
        index_ = std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(index_) + 1U);
        if (index_ < offset_) return false;
        const auto mod = static_cast<std::int32_t>((static_cast<std::uint64_t>(index_) -
            static_cast<std::uint64_t>(offset_)) % static_cast<std::uint64_t>(bytesPerChar_));
        bytes_[static_cast<std::size_t>(mod)] = byte;
        if (mod < bytesPerChar_ - 1) return false;
        return charMatcher_.addChar(decodeCharacter());
    }

    /// Complete an un-terminated source sequence at the end of a contiguous address range.
    /// @return True when the final sequence meets the configured minimum length.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/MultiByteCharMatcher.java
    bool endSequence() override { return charMatcher_.endSequence(); }

    /// Convert character indices to source byte indices and attach the exact width datatype.
    /// @return Last sequence with byte-inclusive bounds, or null when no candidate is active.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/MultiByteCharMatcher.java
    std::shared_ptr<Sequence> getSequence() override {
        auto sequence = charMatcher_.getSequence();
        if (!sequence || charWidth_ == CharWidth::UTF8) return sequence;
        const auto width = static_cast<std::uint64_t>(bytesPerChar_);
        const auto start = std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(sequence->getStart()) * width + static_cast<std::uint64_t>(offset_));
        const auto end = std::bit_cast<std::int64_t>(static_cast<std::uint64_t>(sequence->getEnd()) * width + width - 1U + static_cast<std::uint64_t>(offset_));
        std::shared_ptr<AbstractStringDataType> dataType = charWidth_ == CharWidth::UTF16
            ? std::static_pointer_cast<AbstractStringDataType>(UnicodeDataType::dataType)
            : std::static_pointer_cast<AbstractStringDataType>(Unicode32DataType::dataType);
        return std::make_shared<Sequence>(start, end, std::move(dataType), sequence->isNullTerminated());
    }

    /// Reset byte-relative state before scanning a new disjoint source interval.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/ascii/MultiByteCharMatcher.java
    void reset() override {
        index_ = -1;
        charMatcher_.reset();
    }
};
}
