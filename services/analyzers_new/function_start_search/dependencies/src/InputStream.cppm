// Module purpose: retain Java InputStream's read-array/read-byte contracts for
// the translated bulk-pattern stream algorithms. This is a transport interface;
// finite-state matching and restricted-stream source quirks remain in the matcher.
export module analyzers_new.InputStream;
import std;

export namespace java::io {
/// Java byte-stream boundary with explicit EOF and partial-read behavior.
class InputStream {
public:
    /// Destroy the concrete stream owner without changing read semantics.
    virtual ~InputStream() = default;
    /// Read a byte range with Java count/EOF conventions.
    /// @param bytes Destination Java-array analogue.
    /// @param offset First destination index.
    /// @param amount Maximum bytes requested; zero returns zero.
    /// @return Positive count, zero for a zero-length request, or -1 at EOF.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    virtual std::int32_t read(std::span<std::int8_t> bytes, std::int32_t offset, std::int32_t amount) = 0;
    /// Read an entire destination buffer. @param bytes Destination. @return Original array-read result.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    virtual std::int32_t read(std::span<std::int8_t> bytes) { return read(bytes, 0, static_cast<std::int32_t>(bytes.size())); }
    /// Read one unsigned byte or EOF. @return 0–255 byte or -1 at EOF.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/BulkPatternSearcher.java
    virtual std::int32_t read() = 0;
};
}
