// Module purpose: Preserve the arbitrary-width Java integer operations consumed
// by RegisterValue, VarnodeContext, and function-start context actions. OpenSSL's
// existing vcpkg BIGNUM stores magnitudes; the compatibility methods explicitly
// implement Java's signed two's-complement bit operations, arithmetic shifts,
// narrowing, and minimal signed byte encoding. This is a language dependency,
// not a translation of unrelated Java BigInteger serialization/number theory.
module;
#include <openssl/bn.h>
export module analyzers_new.BigInteger;
import std;

export namespace java::math {
/// Immutable arbitrary-width signed integer value with shared internal magnitude.
/// Copies share immutable storage; every arithmetic result owns new BIGNUM data.
class BigInteger final {
    /// Immutable sign/magnitude storage; BN_free is installed in every owner.
    std::shared_ptr<BIGNUM> value;

    /// Allocate one owned BIGNUM or propagate an allocation failure.
    /// @return Zero-initialized magnitude owner.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger)
    static std::shared_ptr<BIGNUM> allocate() {
        auto raw = BN_new();
        if (raw == nullptr) throw std::bad_alloc();
        return {raw, BN_free};
    }
    /// Take sole ownership of a completed operation's magnitude.
    /// @param owned Nonnull new BIGNUM, subsequently treated as immutable.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger)
    explicit BigInteger(std::shared_ptr<BIGNUM> owned) : value(std::move(owned)) {}
    /// Duplicate a magnitude before mutation by an OpenSSL operation.
    /// @return New sign-preserving mutable magnitude owner.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger)
    std::shared_ptr<BIGNUM> duplicate() const {
        auto copy = BN_dup(value.get());
        if (copy == nullptr) throw std::bad_alloc();
        return {copy, BN_free};
    }
    /// Allocate a scoped OpenSSL arithmetic scratch context.
    /// @return Owned context, freed after one compound operation.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger)
    static std::unique_ptr<BN_CTX, decltype(&BN_CTX_free)> context() {
        auto result = BN_CTX_new();
        if (result == nullptr) throw std::bad_alloc();
        return {result, BN_CTX_free};
    }
    /// Convert OpenSSL arithmetic allocation failures into a C++ allocation error.
    /// @param success Nonzero OpenSSL success status.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger)
    static void require(int success) { if (success == 0) throw std::bad_alloc(); }
    /// Read the unsigned magnitude as a minimal big-endian byte vector.
    /// @return Empty vector for zero; no sign byte is included.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger)
    std::vector<std::uint8_t> magnitude() const {
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(BN_num_bytes(value.get())));
        if (!bytes.empty()) BN_bn2bin(value.get(), bytes.data());
        return bytes;
    }
    /// Decode unsigned big-endian bytes and attach an explicit sign.
    /// @param bytes Magnitude bytes, empty for zero.
    /// @param negative Whether a nonzero magnitude is negative.
    /// @return Newly owned immutable integer value.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger)
    static BigInteger fromMagnitude(std::span<const std::uint8_t> bytes, bool negative) {
        if (bytes.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            throw std::overflow_error("BigInteger would overflow supported range");
        auto result = allocate();
        if (!bytes.empty()) require(BN_bin2bn(bytes.data(), static_cast<int>(bytes.size()), result.get()) != nullptr);
        BN_set_negative(result.get(), negative && !BN_is_zero(result.get()));
        return BigInteger(std::move(result));
    }
    /// Bit operation kind; Java semantics use unbounded sign extension.
    enum class BitOperation {
        /// Intersection of two infinite two's-complement bit strings.
        conjunction,
        /// Union of two infinite two's-complement bit strings.
        disjunction,
        /// Exclusive difference of two infinite two's-complement bit strings.
        exclusiveOr
    };
    /// Apply one Java bit operation after extending both signed operands.
    /// @param other Right-hand immutable operand.
    /// @param operation Requested bit operation.
    /// @return New normalized signed integer value.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger)
    BigInteger bitOperation(const BigInteger& other, BitOperation operation) const {
        auto left = toByteArray();
        auto right = other.toByteArray();
        auto length = std::max(left.size(), right.size());
        std::vector<std::int8_t> result(length);
        for (std::size_t i = 0; i < length; ++i) {
            auto a = i < length - left.size() ? (signum() < 0 ? std::uint8_t{255} : std::uint8_t{0}) :
                static_cast<std::uint8_t>(left[i - (length - left.size())]);
            auto b = i < length - right.size() ? (other.signum() < 0 ? std::uint8_t{255} : std::uint8_t{0}) :
                static_cast<std::uint8_t>(right[i - (length - right.size())]);
            std::uint8_t output = operation == BitOperation::conjunction ? a & b :
                operation == BitOperation::disjunction ? a | b : a ^ b;
            result[i] = std::bit_cast<std::int8_t>(output);
        }
        return BigInteger(result);
    }
    /// Shift left by a nonnegative count after checking Java's supported bit range.
    /// @param distance Nonnegative count expressed wider than Java int for INT_MIN inversion.
    /// @return New signed value, with zero preserved for arbitrarily large zero shifts.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger)
    BigInteger shiftLeftPositive(std::uint64_t distance) const {
        if (signum() == 0) return *this;
        if (distance > static_cast<std::uint64_t>(std::numeric_limits<int>::max()) ||
            distance + static_cast<std::uint64_t>(BN_num_bits(value.get())) >
                static_cast<std::uint64_t>(std::numeric_limits<int>::max()))
            throw std::overflow_error("BigInteger would overflow supported range");
        auto result = allocate();
        require(BN_lshift(result.get(), value.get(), static_cast<int>(distance)));
        return BigInteger(std::move(result));
    }
    /// Perform Java's sign-extending right shift, rounding negative values downward.
    /// @param distance Nonnegative bit count.
    /// @return Floor division by 2^distance, including negative infinity sign extension.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger)
    BigInteger shiftRightPositive(std::uint64_t distance) const {
        if (distance == 0) return *this;
        if (distance >= static_cast<std::uint64_t>(BN_num_bits(value.get())))
            return valueOf(signum() < 0 ? -1 : 0);
        auto absolute = duplicate();
        BN_set_negative(absolute.get(), 0);
        auto result = allocate();
        require(BN_rshift(result.get(), absolute.get(), static_cast<int>(distance)));
        if (signum() < 0) {
            auto restored = allocate();
            require(BN_lshift(restored.get(), result.get(), static_cast<int>(distance)));
            if (BN_cmp(restored.get(), absolute.get()) != 0) require(BN_add_word(result.get(), 1));
            BN_set_negative(result.get(), !BN_is_zero(result.get()));
        }
        return BigInteger(std::move(result));
    }

public:
    /// Source immutable zero singleton value.
    static const BigInteger ZERO;
    /// Source immutable one singleton value.
    static const BigInteger ONE;
    /// Source immutable two singleton value.
    static const BigInteger TWO;
    /// Source immutable ten singleton value.
    static const BigInteger TEN;

    /// Construct exact signed zero.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger zero storage)
    BigInteger() : value(allocate()) {}
    /// Decode Java's signed, big-endian, two's-complement constructor input.
    /// @param bytes Nonempty source byte sequence; redundant sign bytes are accepted.
    /// @throws std::invalid_argument For zero-length input, as Java NumberFormatException.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger(byte[]))
    explicit BigInteger(std::span<const std::int8_t> bytes) {
        if (bytes.empty()) throw std::invalid_argument("Zero length BigInteger");
        bool negative = bytes.front() < 0;
        std::vector<std::uint8_t> mag(bytes.size());
        std::uint32_t carry = negative ? 1U : 0U;
        for (std::size_t i = bytes.size(); i-- > 0;) {
            auto byte = static_cast<std::uint8_t>(bytes[i]);
            auto sum = static_cast<std::uint32_t>(negative ? static_cast<std::uint8_t>(~byte) : byte) + carry;
            mag[i] = static_cast<std::uint8_t>(sum);
            carry = sum >> 8;
        }
        value = fromMagnitude(mag, negative).value;
    }
    /// Construct from explicit sign and unsigned magnitude as Java does.
    /// @param signum Negative one, zero, or positive one.
    /// @param magnitude Unsigned big-endian magnitude bytes.
    /// @throws std::invalid_argument For an invalid sign or zero-sign/nonzero-magnitude pair.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger(int,byte[]))
    BigInteger(std::int32_t signum, std::span<const std::int8_t> magnitude) {
        if (signum < -1 || signum > 1) throw std::invalid_argument("Invalid signum value");
        std::vector<std::uint8_t> bytes(magnitude.size());
        std::ranges::transform(magnitude, bytes.begin(), [](std::int8_t b) { return static_cast<std::uint8_t>(b); });
        auto converted = fromMagnitude(bytes, signum < 0);
        if (signum == 0 && converted.signum() != 0) throw std::invalid_argument("signum-magnitude mismatch");
        value = std::move(converted.value);
    }
    /// Parse signed ASCII numeric configuration text in a Java-supported radix.
    /// @param text Nonempty optional-sign digits, with no whitespace or radix prefix.
    /// @param radix Numeric base in [2,36], defaulting to decimal.
    /// @throws std::invalid_argument For invalid radix/sign/digits.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger(String,int))
    explicit BigInteger(std::string_view text, std::int32_t radix = 10) : value(allocate()) {
        if (radix < 2 || radix > 36) throw std::invalid_argument("Radix out of range");
        if (text.empty()) throw std::invalid_argument("Zero length BigInteger");
        bool negative = text.front() == '-';
        std::size_t offset = (negative || text.front() == '+') ? 1U : 0U;
        if (offset == text.size()) throw std::invalid_argument("Zero length BigInteger");
        for (; offset < text.size(); ++offset) {
            auto c = text[offset];
            int digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'z' ? c - 'a' + 10 :
                c >= 'A' && c <= 'Z' ? c - 'A' + 10 : -1;
            if (digit < 0 || digit >= radix) throw std::invalid_argument("Illegal digit in BigInteger");
            require(BN_mul_word(value.get(), static_cast<BN_ULONG>(radix)));
            require(BN_add_word(value.get(), static_cast<BN_ULONG>(digit)));
        }
        BN_set_negative(value.get(), negative && !BN_is_zero(value.get()));
    }
    /// Construct the exact signed Java long value, including Long.MIN_VALUE.
    /// @param number Signed 64-bit source value.
    /// @return New immutable arbitrary-width value.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.valueOf)
    static BigInteger valueOf(std::int64_t number) {
        auto bits = static_cast<std::uint64_t>(number);
        auto absolute = number < 0 ? std::uint64_t{0} - bits : bits;
        std::array<std::uint8_t, 8> bytes{};
        for (std::size_t i = 0; i < bytes.size(); ++i) bytes[7 - i] = static_cast<std::uint8_t>(absolute >> (i * 8));
        return fromMagnitude(bytes, number < 0);
    }
    /// Read the integer's mathematical sign.
    /// @return Negative one, zero, or positive one.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.signum)
    std::int32_t signum() const { return BN_is_zero(value.get()) ? 0 : BN_is_negative(value.get()) ? -1 : 1; }
    /// Compare exact signed mathematical values.
    /// @param other Right-hand value.
    /// @return Negative/zero/positive according to Java compareTo ordering.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.compareTo)
    std::int32_t compareTo(const BigInteger& other) const { return BN_cmp(value.get(), other.value.get()); }
    /// Test exact mathematical value equality.
    /// @param other Other arbitrary-width value.
    /// @return True for equal sign and magnitude.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.equals)
    bool equals(const BigInteger& other) const { return compareTo(other) == 0; }
    /// Compare value-type language bridge without introducing identity semantics.
    /// @param other Other immutable value.
    /// @return Mathematical equality.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (C++ equality bridge)
    bool operator==(const BigInteger& other) const { return equals(other); }
    /// Add exact signed integer values.
    /// @param other Right-hand addend.
    /// @return New arbitrary-width sum.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.add)
    BigInteger add(const BigInteger& other) const { auto result = allocate(); require(BN_add(result.get(), value.get(), other.value.get())); return BigInteger(std::move(result)); }
    /// Subtract exact signed integer values.
    /// @param other Right-hand subtrahend.
    /// @return New arbitrary-width difference.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.subtract)
    BigInteger subtract(const BigInteger& other) const { auto result = allocate(); require(BN_sub(result.get(), value.get(), other.value.get())); return BigInteger(std::move(result)); }
    /// Multiply exact signed integer values.
    /// @param other Right-hand factor.
    /// @return New arbitrary-width product.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.multiply)
    BigInteger multiply(const BigInteger& other) const { auto result = allocate(); auto scratch = context(); require(BN_mul(result.get(), value.get(), other.value.get(), scratch.get())); return BigInteger(std::move(result)); }
    /// Divide with Java truncation toward zero.
    /// @param other Nonzero divisor.
    /// @return Signed integer quotient.
    /// @throws std::domain_error For division by zero.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.divide)
    BigInteger divide(const BigInteger& other) const { if (other.signum() == 0) throw std::domain_error("BigInteger divide by zero"); auto result = allocate(); auto scratch = context(); require(BN_div(result.get(), nullptr, value.get(), other.value.get(), scratch.get())); return BigInteger(std::move(result)); }
    /// Compute Java's signed remainder using truncating division.
    /// @param other Nonzero divisor.
    /// @return Remainder with dividend sign or zero.
    /// @throws std::domain_error For division by zero.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.remainder)
    BigInteger remainder(const BigInteger& other) const { if (other.signum() == 0) throw std::domain_error("BigInteger divide by zero"); auto result = allocate(); auto scratch = context(); require(BN_div(nullptr, result.get(), value.get(), other.value.get(), scratch.get())); return BigInteger(std::move(result)); }
    /// Negate without modifying shared magnitude storage.
    /// @return New integer with opposite sign, preserving zero normalization.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.negate)
    BigInteger negate() const { auto result = duplicate(); BN_set_negative(result.get(), signum() > 0); return BigInteger(std::move(result)); }
    /// Read the nonnegative magnitude as an immutable integer value.
    /// @return This value when nonnegative, otherwise its negation.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.abs)
    BigInteger abs() const { return signum() < 0 ? negate() : *this; }
    /// Apply Java's infinite signed bitwise AND.
    /// @param other Right-hand bit string.
    /// @return Signed conjunction, preserving negative sign extension.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.and)
    BigInteger andValue(const BigInteger& other) const { return bitOperation(other, BitOperation::conjunction); }
    /// Apply Java's infinite signed bitwise OR.
    /// @param other Right-hand bit string.
    /// @return Signed disjunction.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.or)
    BigInteger orValue(const BigInteger& other) const { return bitOperation(other, BitOperation::disjunction); }
    /// Apply Java's infinite signed bitwise XOR.
    /// @param other Right-hand bit string.
    /// @return Signed exclusive difference.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.xor)
    BigInteger xorValue(const BigInteger& other) const { return bitOperation(other, BitOperation::exclusiveOr); }
    /// Complement Java's infinite signed bit string.
    /// @return Exact value -this-1.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.not)
    BigInteger notValue() const { return negate().subtract(valueOf(1)); }
    /// Apply Java andNot without finite-width truncation.
    /// @param other Bit string to complement before the conjunction.
    /// @return This AND NOT other.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.andNot)
    BigInteger andNot(const BigInteger& other) const { return andValue(other.notValue()); }
    /// Shift left; negative distances are arithmetic right shifts.
    /// @param distance Signed Java int shift distance.
    /// @return Exact shifted value, with original sign semantics.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.shiftLeft)
    BigInteger shiftLeft(std::int32_t distance) const { return distance < 0 ? shiftRightPositive(static_cast<std::uint64_t>(-static_cast<std::int64_t>(distance))) : shiftLeftPositive(static_cast<std::uint64_t>(distance)); }
    /// Shift right arithmetically; negative distances become left shifts.
    /// @param distance Signed Java int shift distance.
    /// @return Exact shifted value with unbounded sign extension.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.shiftRight)
    BigInteger shiftRight(std::int32_t distance) const { return distance < 0 ? shiftLeftPositive(static_cast<std::uint64_t>(-static_cast<std::int64_t>(distance))) : shiftRightPositive(static_cast<std::uint64_t>(distance)); }
    /// Count value bits excluding a redundant signed leading bit.
    /// @return Java bitLength, including the negative power-of-two adjustment.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.bitLength)
    std::int32_t bitLength() const { if (signum() >= 0) return BN_num_bits(value.get()); auto adjusted = abs().subtract(valueOf(1)); return BN_num_bits(adjusted.value.get()); }
    /// Test a nonnegative bit index under infinite signed extension.
    /// @param n Bit index, zero selecting the least significant bit.
    /// @return Whether the requested two's-complement bit is set.
    /// @throws std::domain_error For a negative bit index.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.testBit)
    bool testBit(std::int32_t n) const { if (n < 0) throw std::domain_error("Negative bit address"); if (signum() >= 0) return BN_is_bit_set(value.get(), n) != 0; auto adjusted = abs().subtract(valueOf(1)); return BN_is_bit_set(adjusted.value.get(), n) == 0; }
    /// Locate the lowest set bit; sign does not alter this index.
    /// @return Negative one for zero, otherwise the first set bit index.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.getLowestSetBit)
    std::int32_t getLowestSetBit() const { if (signum() == 0) return -1; auto bits = BN_num_bits(value.get()); for (std::int32_t i = 0; i < bits; ++i) if (BN_is_bit_set(value.get(), i)) return i; return -1; }
    /// Set one bit in Java's infinite two's-complement representation.
    /// @param n Nonnegative bit index.
    /// @return This OR 2^n.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.setBit)
    BigInteger setBit(std::int32_t n) const { if (n < 0) throw std::domain_error("Negative bit address"); return orValue(valueOf(1).shiftLeft(n)); }
    /// Clear one bit in Java's infinite two's-complement representation.
    /// @param n Nonnegative bit index.
    /// @return This AND NOT 2^n.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.clearBit)
    BigInteger clearBit(std::int32_t n) const { if (n < 0) throw std::domain_error("Negative bit address"); return andNot(valueOf(1).shiftLeft(n)); }
    /// Narrow exactly to the low signed 64 bits without range validation.
    /// @return Java longValue, including sign changes on overflow.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.longValue)
    std::int64_t longValue() const { auto bytes = magnitude(); std::uint64_t result = 0; auto first = bytes.size() > 8 ? bytes.size() - 8 : 0; for (std::size_t i = first; i < bytes.size(); ++i) result = (result << 8) | bytes[i]; if (signum() < 0) result = std::uint64_t{0} - result; return std::bit_cast<std::int64_t>(result); }
    /// Narrow exactly to the low signed 32 bits.
    /// @return Java intValue, without overflow diagnostics.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.intValue)
    std::int32_t intValue() const { return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(longValue())); }
    /// Narrow only when the value is exactly representable as a signed Java int.
    /// @return Exact signed value without wrapping.
    /// @throws std::overflow_error For a mathematical value outside the signed32range.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.intValueExact)
    std::int32_t intValueExact() const { if(bitLength()>31)throw std::overflow_error("BigInteger out of int range");return intValue(); }
    /// Narrow only when the value is exactly representable as a signed Java long.
    /// @return Exact signed value without wrapping.
    /// @throws std::overflow_error For a mathematical value outside the signed64range.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.longValueExact)
    std::int64_t longValueExact() const { if(bitLength()>63)throw std::overflow_error("BigInteger out of long range");return longValue(); }
    /// Encode the minimal signed big-endian byte array used by RegisterValue.
    /// @return At least one byte; redundant leading sign bytes are removed.
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.toByteArray)
    std::vector<std::int8_t> toByteArray() const {
        auto mag = magnitude();
        if (mag.empty()) return {0};
        std::vector<std::int8_t> bytes(mag.size() + 1U, 0);
        for (std::size_t i = 0; i < mag.size(); ++i) bytes[i + 1] = std::bit_cast<std::int8_t>(mag[i]);
        if (signum() < 0) {
            std::uint32_t carry = 1;
            for (std::size_t i = bytes.size(); i-- > 0;) {
                auto sum = static_cast<std::uint32_t>(static_cast<std::uint8_t>(~static_cast<std::uint8_t>(bytes[i]))) + carry;
                bytes[i] = std::bit_cast<std::int8_t>(static_cast<std::uint8_t>(sum));
                carry = sum >> 8;
            }
        }
        while (bytes.size() > 1U && ((bytes[0] == 0 && bytes[1] >= 0) || (bytes[0] == -1 && bytes[1] < 0)))
            bytes.erase(bytes.begin());
        return bytes;
    }
    /// Format signed numeric text using Java's radix and lowercase digits.
    /// @param radix Numeric base in [2,36]; out-of-range values select decimal.
    /// @return Signed numeral, with zero rendered as "0".
    /// Original dependency: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/RegisterValue.java (java.math.BigInteger.toString)
    std::string toString(std::int32_t radix = 10) const {
        if (radix < 2 || radix > 36) radix = 10;
        if (signum() == 0) return "0";
        auto remainder = duplicate();
        BN_set_negative(remainder.get(), 0);
        std::string result;
        while (!BN_is_zero(remainder.get())) {
            auto digit = BN_div_word(remainder.get(), static_cast<BN_ULONG>(radix));
            if (digit == static_cast<BN_ULONG>(-1)) throw std::bad_alloc();
            result.push_back("0123456789abcdefghijklmnopqrstuvwxyz"[digit]);
        }
        if (signum() < 0) result.push_back('-');
        std::ranges::reverse(result);
        return result;
    }
};
inline const BigInteger BigInteger::ZERO = BigInteger::valueOf(0);
inline const BigInteger BigInteger::ONE = BigInteger::valueOf(1);
inline const BigInteger BigInteger::TWO = BigInteger::valueOf(2);
inline const BigInteger BigInteger::TEN = BigInteger::valueOf(10);
}
