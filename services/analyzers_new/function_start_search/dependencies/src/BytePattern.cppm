/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: retain the original fixed-length bit-pattern interface used by
// the bulk state machine, including a mark-relative pre-sequence length.
export module analyzers_new.byte_patterns:BytePattern;
import std;

export namespace ghidra::util::bytesearch {
/// Fixed-length pattern contract; source matchers retain shared pattern objects.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BytePattern.java
class BytePattern {
public:
    /// Destroy a pattern through its interface.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BytePattern.java (native lifetime mapping)
    virtual ~BytePattern() = default;
    /// Read full pattern byte size. @return Required matched byte count.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BytePattern.java
    virtual std::int32_t getSize() const = 0;
    /// Test one byte at one pattern level.
    /// @param patternOffset Zero-based byte position.
    /// @param byteValue Unsigned candidate byte represented by Java int.
    /// @return True when that byte matches the original mask/value pair.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BytePattern.java
    virtual bool isMatch(std::int32_t patternOffset, std::int32_t byteValue) const = 0;
    /// Read bytes preceding the official match mark. @return Pre-sequence byte count.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BytePattern.java
    virtual std::int32_t getPreSequenceLength() const = 0;
};
}
