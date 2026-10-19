/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: retain the original byte-source view boundary for bulk-pattern
// matching. Negative indexes are supported only by the extended view, exactly
// where lookbehind patterns require them.
export module analyzers_new.byte_patterns:ByteSequence;
import std;

export namespace ghidra::util::bytesearch {
/// Original indexable byte-sequence contract.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ByteSequence.java
class ByteSequence {
public:
    /// Destroy a concrete sequence through its source interface.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ByteSequence.java (native lifetime mapping)
    virtual ~ByteSequence() = default;
    /// Read primary sequence length. @return Number of main bytes available.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ByteSequence.java
    virtual std::int32_t getLength() const = 0;
    /// Read one signed Java byte. @param index Source index. @return Byte or source bounds failure.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ByteSequence.java
    virtual std::int8_t getByte(std::int32_t index) const = 0;
    /// Test a contiguous available range. @param index First index. @param length Requested byte count.
    /// @return Original range-availability predicate.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ByteSequence.java
    virtual bool hasAvailableBytes(std::int32_t index, std::int32_t length) const = 0;
    /// Copy bytes out of the sequence. @param start First index. @param length Requested count.
    /// @return Independent copied Java-array analogue.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ByteSequence.java
    virtual std::vector<std::int8_t> getBytes(std::int32_t start, std::int32_t length) const = 0;
};
}
