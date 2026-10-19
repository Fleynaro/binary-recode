// Module purpose: represent one p-code fact with explicit width and knowledge state.
// Symbolic propagation must distinguish an unknown register from numeric zero and
// must truncate arithmetic at the destination width rather than host integer width.
export module analyzers_new.VarnodeValue;
import std;
import analyzers_new.BigInteger;

export namespace ghidra::program::util {
using java::math::BigInteger;

/// Width-bounded numeric fact used by the direct constant-propagation context.
class VarnodeValue final {
    /// Original destination byte width, constrained to raw Varnode's supported range.
    std::int32_t size_;
    /// Whether the payload represents a proven constant rather than absence of knowledge.
    bool known_;
    /// Raw low bits stored in a Java arbitrary-width value for lossless signed conversion.
    BigInteger bits_;

    /// Construct a value only after its width has been checked and masked.
    /// @param size Destination byte width in the range [1, 8].
    /// @param known Whether the input bits are established on this path.
    /// @param bits Exact low bits represented through a signed 64-bit bit pattern.
    VarnodeValue(std::int32_t size, bool known, std::uint64_t bits)
        : size_(size), known_(known), bits_(BigInteger::valueOf(std::bit_cast<std::int64_t>(bits))) {}

public:
    /// Create an explicit unknown fact at a destination width.
    /// @param size Destination byte width; invalid sizes are represented as zero-width unknown.
    /// @return Unknown value that cannot be mistaken for a known zero.
    /// Original dependency: Ghidra/Features/Base/src/main/java/ghidra/program/util/VarnodeContext.java
    static VarnodeValue unknown(std::int32_t size) { return VarnodeValue(validSize(size) ? size : 0, false, 0); }

    /// Create a constant fact from raw p-code bits and normalize its width.
    /// @param bits Unsigned low-bit pattern from a p-code constant or arithmetic result.
    /// @param size Destination byte width in the range [1, 8].
    /// @return Known constant with bits above the output width cleared.
    /// @throws std::invalid_argument When size is outside the raw Varnode width range.
    /// Original dependency: Ghidra/Features/Base/src/main/java/ghidra/program/util/VarnodeContext.java
    static VarnodeValue constant(std::uint64_t bits, std::int32_t size) {
        if (!validSize(size)) throw std::invalid_argument("Varnode constant size must be between 1 and 8 bytes");
        return VarnodeValue(size, true, bits & maskForSize(size));
    }

    /// Read the immutable arbitrary-width integer backend.
    /// @return Signed Java representation containing the exact low-bit pattern.
    /// Original dependency: Ghidra/Features/Base/src/main/java/ghidra/program/util/VarnodeContext.java
    const BigInteger& getBigInteger() const { return bits_; }

    /// Read byte width. @return Original p-code destination width, or zero for an unrepresentable unknown.
    /// Original dependency: Ghidra/Features/Base/src/main/java/ghidra/program/util/VarnodeContext.java
    std::int32_t getSize() const { return size_; }

    /// Test whether this path has a proven constant. @return False for unknown state, even when bits are zero.
    /// Original dependency: Ghidra/Features/Base/src/main/java/ghidra/program/util/VarnodeContext.java
    bool isKnown() const { return known_; }

    /// Read exact low bits without signed interpretation.
    /// @return Zero-extended output bit pattern.
    /// Original dependency: Ghidra/Features/Base/src/main/java/ghidra/program/util/VarnodeContext.java
    std::uint64_t getUnsignedBits() const { return static_cast<std::uint64_t>(bits_.longValue()); }

    /// Read the value interpreted as a width-sized signed two's-complement integer.
    /// @return Sign-extended signed bit pattern; unknown facts yield zero only as a payload convention.
    /// Original dependency: Ghidra/Features/Base/src/main/java/ghidra/program/util/VarnodeContext.java
    std::int64_t getSignedBits() const {
        auto bits = getUnsignedBits();
        auto bitCount = static_cast<std::uint32_t>(size_ * 8);
        if (size_ > 0 && size_ < 8 && ((bits >> (bitCount - 1U)) & 1U) != 0U)
            bits |= ~maskForSize(size_);
        return std::bit_cast<std::int64_t>(bits);
    }

    /// Check representable raw Varnode sizes.
    /// @param size Candidate width in bytes.
    /// @return True exactly for [1, 8].
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java
    static bool validSize(std::int32_t size) { return size >= 1 && size <= 8; }

    /// Return the source output-width mask without shifting by the full uint64 width.
    /// @param size Valid byte width.
    /// @return Ones in each destination bit and zeros above it.
    /// Original dependency: Ghidra/Features/Base/src/main/java/ghidra/program/util/SymbolicPropogator.java
    static std::uint64_t maskForSize(std::int32_t size) {
        return size >= 8 ? std::numeric_limits<std::uint64_t>::max() : (std::uint64_t{1} << (size * 8)) - 1U;
    }
};
}
