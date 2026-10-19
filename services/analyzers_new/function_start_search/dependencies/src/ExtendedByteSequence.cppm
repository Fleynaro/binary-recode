/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: translate the original three-buffer byte view, retaining
// mark-start filtering, bounded pre/post overlap and source boundary predicates.
// Shared sequence ownership mirrors Java references across buffer rotation.
export module analyzers_new.byte_patterns:ExtendedByteSequence;
import std;
export import :ByteSequence;

export namespace ghidra::util::bytesearch {
/// Source three-buffer byte sequence with negative lookbehind indexes.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ExtendedByteSequence.java
class ExtendedByteSequence : public ByteSequence {
    /// Original null-pre/post replacement, whose methods deliberately return empty values.
    class EmptyByteSequence final : public ByteSequence {
    public:
        /// Empty source sequence length. @return Zero.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ExtendedByteSequence.java
        std::int32_t getLength() const override { return 0; }
        /// Preserve the upstream empty-sequence byte sentinel. @param index Ignored source index. @return Zero.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ExtendedByteSequence.java
        std::int8_t getByte(std::int32_t index) const override { return 0; }
        /// Empty view never supplies a range. @param index Ignored. @param length Ignored. @return False.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ExtendedByteSequence.java
        bool hasAvailableBytes(std::int32_t index, std::int32_t length) const override { return false; }
        /// Preserve the upstream empty array result. @param start Ignored. @param length Ignored. @return Empty vector.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ExtendedByteSequence.java
        std::vector<std::int8_t> getBytes(std::int32_t start, std::int32_t length) const override { return {}; }
    };
    /// Shared source singleton used when optional neighbor buffers are null.
    static inline std::shared_ptr<ByteSequence> EMPTY = std::make_shared<EmptyByteSequence>();
    /// Main searched chunk.
    std::shared_ptr<ByteSequence> mainSequence;
    /// Chunk immediately following main.
    std::shared_ptr<ByteSequence> postSequence;
    /// Chunk immediately preceding main.
    std::shared_ptr<ByteSequence> preSequence;
    /// Main length frozen at construction as in the source.
    std::int32_t mainLength;
    /// Main plus accepted post overlap.
    std::int32_t extendedLength;
    /// Accepted pre overlap.
    std::int32_t preLength;
public:
    /// Bind a main buffer and optional neighbors with the original overlap limits.
    /// @param main Required main sequence.
    /// @param pre Optional prior sequence, replaced by EMPTY when null.
    /// @param post Optional following sequence, replaced by EMPTY when null.
    /// @param overlap Maximum bytes usable from either neighbor.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ExtendedByteSequence.java
    ExtendedByteSequence(std::shared_ptr<ByteSequence> main, std::shared_ptr<ByteSequence> pre,
        std::shared_ptr<ByteSequence> post, std::int32_t overlap)
        : mainSequence(std::move(main)), postSequence(post ? std::move(post) : EMPTY), preSequence(pre ? std::move(pre) : EMPTY) {
        if (!mainSequence) throw std::invalid_argument("Null main byte sequence");
        mainLength = mainSequence->getLength();
        extendedLength = mainSequence->getLength() + std::min(overlap, postSequence->getLength());
        preLength = std::min(overlap, preSequence->getLength());
    }
    /// Read current main-sequence length. @return Original dynamic getter result.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ExtendedByteSequence.java
    std::int32_t getLength() const override { return mainSequence->getLength(); }
    /// Read total main/post extent. @return Frozen extended length.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ExtendedByteSequence.java
    std::int32_t getExtendedLength() const { return extendedLength; }
    /// Read usable lookbehind size. @return Frozen pre length.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ExtendedByteSequence.java
    std::int32_t getPreLength() const { return preLength; }

    /// Dispatch one indexed read to its original pre/main/post owner.
    /// @param i Source index; negative indexes address the prior buffer's tail.
    /// @return Signed Java byte or underlying bounds failure.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ExtendedByteSequence.java
    std::int8_t getByte(std::int32_t i) const override {
        if (i < 0) return preSequence->getByte(i + preSequence->getLength());
        if (i >= mainLength) return postSequence->getByte(i - mainLength);
        return mainSequence->getByte(i);
    }

    /// Copy one range, preserving source strict-versus-inclusive main-boundary branches.
    /// @param index First virtual index.
    /// @param size Requested byte count.
    /// @return Copied bytes or original bounds failure.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ExtendedByteSequence.java
    std::vector<std::int8_t> getBytes(std::int32_t index, std::int32_t size) const override {
        if (index < -preLength || index + size > extendedLength) throw std::out_of_range("Extended byte sequence range");
        if (index < 0 && index + size <= 0) return preSequence->getBytes(index + preSequence->getLength(), size);
        if (index >= 0 && index + size < mainLength) return mainSequence->getBytes(index, size);
        if (index >= mainLength) return postSequence->getBytes(index - mainLength, size);
        if (size < 0) throw std::invalid_argument("Negative byte-array length");
        std::vector<std::int8_t> results(static_cast<std::size_t>(size));
        for (std::int32_t i = 0; i < size; ++i) results[i] = getByte(index + i);
        return results;
    }
    /// Test original virtual-range availability. @param index First virtual index. @param length Requested count.
    /// @return Source predicate over pre and extended extents.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ExtendedByteSequence.java
    bool hasAvailableBytes(std::int32_t index, std::int32_t length) const override { return index >= -preLength && index + length <= extendedLength; }
};
}
