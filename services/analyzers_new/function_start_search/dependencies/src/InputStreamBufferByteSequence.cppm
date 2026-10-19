/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: translate the exact reusable InputStream byte buffer, including
// partial loads, stale bytes beyond validDataLength and array-bound read rules.
export module analyzers_new.byte_patterns:InputStreamBufferByteSequence;
import std;
export import :ByteSequence;
import analyzers_new.InputStream;

export namespace ghidra::util::bytesearch {
/// Source InputStream-backed buffer consumed by the stream matcher.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/InputStreamBufferByteSequence.java
class InputStreamBufferByteSequence : public ByteSequence {
    /// Reused zero-initialized array; unwritten tail remains unchanged after each load.
    std::vector<std::int8_t> bytes;
    /// Actual readable prefix returned by the latest load.
    std::int32_t validDataLength = 0;
public:
    /// Allocate the original Java byte-array capacity.
    /// @param bufferSize Nonnegative buffer capacity.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/InputStreamBufferByteSequence.java
    explicit InputStreamBufferByteSequence(std::int32_t bufferSize) {
        if (bufferSize < 0) throw std::invalid_argument("Negative byte-array length");
        bytes.resize(static_cast<std::size_t>(bufferSize));
    }
    /// Perform exactly one original stream read, allowing a short result.
    /// @param inputStream Source stream; reference remains owned by its caller.
    /// @param amount Requested byte count, no greater than allocated capacity.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/InputStreamBufferByteSequence.java
    void load(java::io::InputStream& inputStream, std::int32_t amount) {
        if (amount > static_cast<std::int32_t>(bytes.size())) throw std::invalid_argument("Attempted to read greater that buffer size!");
        auto numRead = inputStream.read(bytes, 0, amount);
        validDataLength = numRead >= 0 ? numRead : 0;
    }
    /// Read actual loaded length. @return Valid prefix count.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/InputStreamBufferByteSequence.java
    std::int32_t getLength() const override { return validDataLength; }
    /// Read original array storage, which is not restricted to the valid prefix in this source getter.
    /// @param index Allocated-array index. @return Byte or array-bounds exception.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/InputStreamBufferByteSequence.java
    std::int8_t getByte(std::int32_t index) const override { return bytes.at(static_cast<std::size_t>(index)); }
    /// Test available prefix bytes. @param index First byte. @param length Requested count. @return Source predicate.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/InputStreamBufferByteSequence.java
    bool hasAvailableBytes(std::int32_t index, std::int32_t length) const override { return index >= 0 && index + length <= validDataLength; }
    /// Copy bytes with the original valid-prefix bounds restriction.
    /// @param index First requested byte.
    /// @param length Requested byte count.
    /// @return Independent copy of the requested prefix portion.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/InputStreamBufferByteSequence.java
    std::vector<std::int8_t> getBytes(std::int32_t index, std::int32_t length) const override {
        if (index < 0 || index + length > validDataLength) throw std::out_of_range("Stream byte sequence range");
        if (length < 0) throw std::invalid_argument("Negative byte-array length");
        return {bytes.begin() + index, bytes.begin() + index + length};
    }
};
}
