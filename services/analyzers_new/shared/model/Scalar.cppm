/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: translate every Scalar method with Java long shifts, immutable
// width/signedness, equality/hash quirks, byte encoding and textual representation.
// A Scalar is an immutable value; native copies preserve every source-visible field.
export module analyzers_new.model:Scalar;
import std;
export import analyzers_new.BigInteger;

export namespace ghidra::program::model::scalar {
/// Original zero-to-sixty-four-bit immutable integer with preferred signedness.
class Scalar {
    /// Stored low-width value as Java long bits, even when unsigned 64-bit values appear negative.
    std::int64_t value_;
    /// Original declared bit width; zero is legal only with a zero value.
    std::int8_t bitLength_;
    /// Source complement of bit width; Java masks this shift count to six bits.
    std::int8_t unusedBits_;
    /// Preferred signedness; equality deliberately does not always require it to match.
    bool signed_;
    /// Calculate original radix padding width. @param radix Requested base. @return Source width for2/8/16, zero otherwise.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/scalar/Scalar.java
    int getDigits(int radix) const { switch (radix) { case 2: return bitLength_; case 8: return (bitLength_ - 1) / 3 + 1; case 16: return (bitLength_ - 1) / 4 + 1; default: return 0; } }
public:
    /// Construct source signed scalar. @param bitLength Width1..64, or zero only with value zero. @param value Original long bits; excess high bits are discarded.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/scalar/Scalar.java
    Scalar(int bitLength, std::int64_t value) : Scalar(bitLength, value, true) {}
    /// Construct source scalar with explicit signedness. @param bitLength Source width. @param value Source long bits. @param signedValue Preferred signedness.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/scalar/Scalar.java
    Scalar(int bitLength, std::int64_t value, bool signedValue) : value_(0), bitLength_(0), unusedBits_(0), signed_(signedValue) {
        if (!(bitLength == 0 && value == 0) && (bitLength < 1 || bitLength > 64)) throw std::invalid_argument("Bit length must be >= 1 and <= 64");
        bitLength_ = std::int8_t(bitLength);
        unusedBits_ = std::int8_t(64 - bitLength);
        auto shift = std::uint8_t(unusedBits_) & 63;
        value_ = std::bit_cast<std::int64_t>((std::uint64_t(value) << shift) >> shift);
    }
    /// Read preferred signedness. @return Original construction flag.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/scalar/Scalar.java
    bool isSigned() const { return signed_; }
    /// Sign-extend the declared source width. @return Original Java long signed value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/scalar/Scalar.java
    std::int64_t getSignedValue() const { auto shift = std::uint8_t(unusedBits_) & 63; return std::bit_cast<std::int64_t>(std::uint64_t(value_) << shift) >> shift; }
    /// Read low-width unsigned bits in Java long representation. @return Stored long bits, potentially negative for64-bit unsigned values.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/scalar/Scalar.java
    std::int64_t getUnsignedValue() const { return value_; }
    /// Read preferred source value. @return Signed extension or original low-width bits according to construction.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/scalar/Scalar.java
    std::int64_t getValue() const { return signed_ ? getSignedValue() : value_; }
    /// Read with source signedness override. @param signednessOverride Sign-extend when true. @return Source Java long value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/scalar/Scalar.java
    std::int64_t getValue(bool signednessOverride) const { return signednessOverride ? getSignedValue() : value_; }
    /// Construct original sign/magnitude BigInteger. @return Exact source mathematical value; the signed zero-width testBit error is retained.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/scalar/Scalar.java
    java::math::BigInteger getBigInteger() const {
        int signum = signed_ && testBit(bitLength_ - 1) ? -1 : 1;
        int numBytes = (bitLength_ - 1) / 8 + 1;
        auto tmpVal = getValue();
        if (signed_ && tmpVal < 0) tmpVal = std::bit_cast<std::int64_t>(std::uint64_t{0} - std::uint64_t(tmpVal));
        std::vector<std::int8_t> data(std::size_t(numBytes), 0);
        for (int i = numBytes - 1; i >= 0; --i) { data[std::size_t(i)] = std::bit_cast<std::int8_t>(std::uint8_t(tmpVal)); tmpVal >>= 8; }
        return java::math::BigInteger(signum, data);
    }
    /// Serialize source preferred value into the declared width. @return Original big-endian byte array, including high sign-extension bits of a partial byte.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/scalar/Scalar.java
    std::vector<std::int8_t> byteArrayValue() const {
        int numBytes = (bitLength_ - 1) / 8 + 1;
        auto tmpVal = getValue();
        std::vector<std::int8_t> data(std::size_t(numBytes), 0);
        for (int i = numBytes - 1; i >= 0; --i) { data[std::size_t(i)] = std::bit_cast<std::int8_t>(std::uint8_t(tmpVal)); tmpVal >>= 8; }
        return data;
    }
    /// Compare original mathematical values with the source64-bit negative signedness guard. @param other Candidate scalar. @return Source equality, which need not require equal widths.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/scalar/Scalar.java
    bool equals(const Scalar& other) const { if (this == &other) return true; if (typeid(*this) != typeid(other)) return false; auto v = getValue(); if (v != other.getValue()) return false; if (v < 0 && (bitLength_ == 64 || other.bitLength_ == 64)) return signed_ == other.signed_; return true; }
    /// Compute original Long.hashCode of stored bits. @return Java signed int hash, preserving the source width/equality quirk.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/scalar/Scalar.java
    std::int32_t hashCode() const { return std::bit_cast<std::int32_t>(std::uint32_t(value_) ^ std::uint32_t(std::uint64_t(value_) >> 32)); }
    /// Read original declared width. @return Constant0..64 bit count.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/scalar/Scalar.java
    int bitLength() const { return bitLength_; }
    /// Test one source-width bit. @param n Zero-based bit index. @return Whether the bit is set; invalid indices throw the source argument error.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/scalar/Scalar.java
    bool testBit(int n) const { if (n < 0 || n > bitLength_ - 1) throw std::invalid_argument("Invalid scalar bit index"); return (std::uint64_t(value_) & (std::uint64_t{1} << (n & 63))) != 0; }
    /// Preserve original scalar formatting branches, including64-bit unsigned BigInteger formatting.
    /// @param radix Source requested base. @param zeroPadded Pad to source width when true.
    /// @param showSign Show negative sign only for signed scalars. @param pre Prefix after sign. @param post Suffix after digits.
    /// @return Original source-formatted string; unsupported source radix branch throws.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/scalar/Scalar.java
    std::string toString(int radix, bool zeroPadded, bool showSign, std::string_view pre, std::string_view post) const {
        if (!signed_) showSign = false;
        auto val = showSign ? getSignedValue() : getUnsignedValue();
        if (showSign) { int shift = (64 - bitLength_) & 63; val = std::bit_cast<std::int64_t>(std::uint64_t(val) << shift) >> shift; }
        std::string b; std::string buf;
        if (bitLength_ == 64 && !signed_) b = getBigInteger().toString(radix);
        else if (radix == 10) b = std::to_string(val);
        else {
            if (showSign && val < 0) { val = std::bit_cast<std::int64_t>(std::uint64_t{0} - std::uint64_t(val)); buf += '-'; }
            if (radix != 2 && radix != 8 && radix != 16) throw std::invalid_argument("Invalid radix");
            std::array<char, 65> chars{};
            auto result = std::to_chars(chars.data(), chars.data() + chars.size(), std::uint64_t(val), radix);
            if (result.ec != std::errc{}) throw std::runtime_error("Scalar radix conversion failed");
            b.assign(chars.data(), result.ptr);
        }
        buf += pre;
        if (zeroPadded) { int numDigits = getDigits(radix); for (int i = 0; i < numDigits - int(b.size()); ++i) buf += '0'; }
        buf += b; buf += post;
        return buf;
    }
    /// Format default source hexadecimal scalar. @return Signed source representation with0x prefix.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/scalar/Scalar.java
    std::string toString() const { return toString(16, false, true, "0x", ""); }
};
}
