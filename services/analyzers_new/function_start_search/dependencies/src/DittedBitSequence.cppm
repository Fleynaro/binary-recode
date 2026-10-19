/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: translate the original ditted-byte value/mask parser, shared
// array-copy semantics, fixed-bit statistics, CRC hash and exact bit matching.
// Parsing retains upstream permissive binary/hex branches and mark/comment
// behavior. Unicode Character primitives are an explicit dependency so they
// cannot silently collapse to the host C locale's classification.
export module analyzers_new.byte_patterns:DittedBitSequence;
import std;
export import :BytePattern;
import analyzers_new.XmlPullParser;
import analyzers_new.JavaCharacter;

export namespace ghidra::util::bytesearch {
/// Shared Java byte-array analogue; copying an array handle does not clone its storage.
using PatternByteArray = std::shared_ptr<std::vector<std::int8_t>>;

/// Masked byte pattern retaining original array identity and Java constructor behavior.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
class DittedBitSequence : public BytePattern {
public:
    /// Original mutable 256-entry population-count table.
    static inline std::array<std::int32_t, 256> popcount = [] {
        std::array<std::int32_t, 256> result{};
        for (std::uint32_t i = 0; i < result.size(); ++i) result[i] = std::popcount(i);
        return result;
    }();
private:
    /// Original identifying index; copy construction intentionally resets it to zero.
    std::int32_t index = 0;
    /// Nullable shared value-byte storage; bits in ditted positions still affect equals/hashCode.
    PatternByteArray bits;
    /// Nullable shared mask-byte storage; one bits mean values are significant.
    PatternByteArray dits;

    /// Require a non-null Java byte array before an instance array operation.
    /// @param array Nullable Java-array handle.
    /// @return Referenced vector; null throws instead of entering native undefined behavior.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java (Java array contract)
    static std::vector<std::int8_t>& array(PatternByteArray const& array) {
        if (!array) throw std::runtime_error("Null DittedBitSequence byte array");
        return *array;
    }

    /// Update the standard Java CRC32 polynomial over unsigned byte values.
    /// @param crc Running complemented CRC state.
    /// @param bytes Byte-array contents, not including a length prefix.
    /// @return Updated complemented CRC state.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java (java.util.zip.CRC32.update)
    static std::uint32_t crcUpdate(std::uint32_t crc, std::span<std::int8_t const> bytes) {
        for (auto byte : bytes) {
            crc ^= static_cast<std::uint8_t>(byte);
            for (std::int32_t bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ ((crc & 1U) ? 0xedb88320U : 0U);
        }
        return crc;
    }

    /// Parse the original UTF-16 ditted text algorithm, including its intentionally permissive branches.
    /// @param utf8Text Native UTF-8 representation of the Java String.
    /// @return Last mark offset or -1 when no mark occurred.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    std::int32_t initFromDittedStringData(std::string const& utf8Text) {
        auto text = java::lang::Character::utf16(utf8Text);
        std::int32_t markOffset = -1;
        std::int32_t mode = -1;
        std::vector<std::int8_t> ditarray;
        std::vector<std::int8_t> bitarray;
        std::size_t i = 0;
        while (i < text.size()) {
            char16_t c1 = text.at(i);
            char16_t c2;
            if (mode == -2 && c1 != u'\n') { ++i; continue; }
            if (java::lang::Character::isWhitespace(c1)) { mode = -1; ++i; continue; }
            if (c1 == u'#') { mode = -2; ++i; continue; }
            if (mode == -1) {
                if (c1 == u'0') {
                    c2 = text.at(i + 1);
                    if (c2 == u'x') { mode = 0; i += 2; continue; }
                }
                else if (c1 == u'*') { markOffset = static_cast<std::int32_t>(ditarray.size()); ++i; continue; }
                else if (c1 == u'0' || c1 == u'1' || c1 == u'.') mode = 1;
                else throw std::invalid_argument("Bad ditted bit sequence");
            }
            if (mode == 0) {
                c2 = text.at(i + 1);
                i += 2;
                std::uint32_t val = 0;
                std::uint32_t mask = 0xff;
                if (c1 == u'.') mask ^= 0xf0;
                else val = static_cast<std::uint32_t>(java::lang::Character::getNumericValue(c1)) << 4;
                if (c2 == u'.') mask ^= 0xf;
                else val |= static_cast<std::uint32_t>(java::lang::Character::getNumericValue(c2));
                bitarray.push_back(std::bit_cast<std::int8_t>(static_cast<std::uint8_t>(val)));
                ditarray.push_back(std::bit_cast<std::int8_t>(static_cast<std::uint8_t>(mask)));
            }
            else {
                std::uint32_t val = 0;
                std::uint32_t mask = 0;
                for (std::size_t j = 0; j < 8; ++j) {
                    c1 = text.at(i + j);
                    if (c1 == u'0') { val <<= 1; mask <<= 1; mask |= 1; }
                    else if (c1 == u'.') { val <<= 1; mask <<= 1; }
                    else { val <<= 1; val |= 1; mask <<= 1; mask |= 1; }
                }
                i += 8;
                bitarray.push_back(std::bit_cast<std::int8_t>(static_cast<std::uint8_t>(val)));
                ditarray.push_back(std::bit_cast<std::int8_t>(static_cast<std::uint8_t>(mask)));
            }
        }
        bits = std::make_shared<std::vector<std::int8_t>>(std::move(bitarray));
        dits = std::make_shared<std::vector<std::int8_t>>(std::move(ditarray));
        return markOffset;
    }
public:
    /// Preserve the original empty constructor's null arrays.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    DittedBitSequence() = default;

    /// Parse ditted hexadecimal/binary text using the original state machine.
    /// @param dittedBitData Java text represented as UTF-8 at the native boundary.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    explicit DittedBitSequence(std::string const& dittedBitData) { initFromDittedStringData(dittedBitData); }

    /// Apply the original force-hex rule only when no dit character occurs.
    /// @param dittedBitData Candidate textual sequence.
    /// @param hex Whether a missing 0x prefix is inserted for non-ditted text.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    DittedBitSequence(std::string dittedBitData, bool hex) {
        if (hex && dittedBitData.find('.') == std::string::npos) {
            if (!dittedBitData.starts_with("0x")) dittedBitData = "0x" + dittedBitData;
        }
        initFromDittedStringData(dittedBitData);
    }

    /// Copy array references without copying the identifying index.
    /// @param op2 Source whose value/mask arrays remain shared.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    DittedBitSequence(DittedBitSequence const& op2) : bits(op2.bits), dits(op2.dits) {}

    /// Clone the source value array on read.
    /// @return Independent byte vector; null-array receivers fail as in Java.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    std::vector<std::int8_t> getValueBytes() const { return array(bits); }
    /// Clone the source mask array on read.
    /// @return Independent significance-mask vector.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    std::vector<std::int8_t> getMaskBytes() const { return array(dits); }

    /// Retain an input array and create an all-significant mask.
    /// @param bytes Shared source Java byte array.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    explicit DittedBitSequence(PatternByteArray bytes) : bits(std::move(bytes)),
        dits(std::make_shared<std::vector<std::int8_t>>(array(bits).size(), std::int8_t{-1})) {}

    /// Retain both input arrays without cloning or normalizing masked value bits.
    /// @param bytes Source value-array handle.
    /// @param mask Source mask-array handle.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    DittedBitSequence(PatternByteArray bytes, PatternByteArray mask) : bits(std::move(bytes)), dits(std::move(mask)) {}

    /// Build the smallest common masked pattern using the exact original bit expressions.
    /// @param s1 First source sequence and result length authority.
    /// @param s2 Second source sequence; insufficient length produces a bounds error.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    DittedBitSequence(DittedBitSequence const& s1, DittedBitSequence const& s2)
        : bits(std::make_shared<std::vector<std::int8_t>>(array(s1.bits).size())),
          dits(std::make_shared<std::vector<std::int8_t>>(array(s1.bits).size())) {
        for (std::size_t i = 0; i < bits->size(); ++i) {
            auto tempInt = array(s1.dits).at(i) & array(s2.dits).at(i) & (0xff ^ array(s1.bits).at(i) ^ array(s2.bits).at(i));
            dits->at(i) = std::bit_cast<std::int8_t>(static_cast<std::uint8_t>(tempInt));
            bits->at(i) = static_cast<std::int8_t>(array(s1.bits).at(i) & array(s2.bits).at(i));
        }
    }

    /// Hash values followed by masks with the original CRC32 contract.
    /// @return Signed Java int containing CRC bits.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    std::int32_t hashCode() const { return std::bit_cast<std::int32_t>(~crcUpdate(crcUpdate(0xffffffffU, array(bits)), array(dits))); }

    /// Compare every value and mask byte, including ditted value positions.
    /// @param obj Nullable other byte-pattern object; a wrong concrete family throws as Java's cast does.
    /// @return Source equality result; mark offsets/actions do not participate.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    bool equals(BytePattern const* obj) const {
        if (!obj) return false;
        auto op2 = dynamic_cast<DittedBitSequence const*>(obj);
        if (!op2) throw std::bad_cast();
        if (array(bits).size() != array(op2->bits).size()) return false;
        for (std::size_t i = 0; i < array(bits).size(); ++i) {
            if (array(bits)[i] != array(op2->bits)[i]) return false;
            if (array(dits).at(i) != array(op2->dits).at(i)) return false;
        }
        return true;
    }

    /// Concatenate value/mask arrays while resetting the original identifying index.
    /// @param toConat Source suffix; original parameter spelling is retained.
    /// @return New sequence owning concatenated arrays.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    DittedBitSequence concatenate(DittedBitSequence const& toConat) const {
        DittedBitSequence res;
        res.bits = std::make_shared<std::vector<std::int8_t>>(array(bits).size() + array(toConat.bits).size());
        res.dits = std::make_shared<std::vector<std::int8_t>>(res.bits->size());
        for (std::size_t i = 0; i < array(bits).size(); ++i) { (*res.bits)[i] = array(bits)[i]; (*res.dits)[i] = array(dits).at(i); }
        for (std::size_t i = 0; i < array(toConat.bits).size(); ++i) {
            (*res.bits)[array(bits).size() + i] = array(toConat.bits)[i];
            (*res.dits)[array(bits).size() + i] = array(toConat.dits).at(i);
        }
        return res;
    }

    /// Test one candidate byte with the original signed-byte cast.
    /// @param pos Pattern byte index; negative indices fail array bounds as in Java.
    /// @param val Candidate byte represented as an int.
    /// @return False after the pattern end, otherwise exact mask/value equality.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    bool isMatch(std::int32_t pos, std::int32_t val) const override {
        if (pos >= static_cast<std::int32_t>(array(bits).size())) return false;
        auto matched = static_cast<std::uint8_t>(val & array(dits).at(static_cast<std::size_t>(pos)));
        return std::bit_cast<std::int8_t>(matched) == array(bits).at(static_cast<std::size_t>(pos));
    }

    /// Set the original mutable identifying index. @param index New identifier.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    void setIndex(std::int32_t index) { this->index = index; }
    /// Read identifying index. @return Index attached by callers.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    std::int32_t getIndex() const { return index; }
    /// Read value-array length. @return Pattern byte count.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    std::int32_t getSize() const override { return static_cast<std::int32_t>(array(bits).size()); }

    /// Count significant bits using the original public table.
    /// @return Number of fixed zero/one positions.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    std::int32_t getNumFixedBits() const { std::int32_t result = 0; for (auto dit : array(dits)) result += popcount[static_cast<std::uint8_t>(dit)]; return result; }

    /// Count don't-care bits using the original public table.
    /// @return Full mask bit count minus significant bits.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    std::int32_t getNumUncertainBits() const { std::int32_t result = 0; for (auto dit : array(dits)) result += popcount[static_cast<std::uint8_t>(dit)]; return static_cast<std::int32_t>(array(dits).size()) * 8 - result; }

    /// Append the original leading-space binary/dit representation.
    /// @param buf Mutable StringBuffer analogue receiving every byte's eight bit symbols.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    void writeBits(std::string& buf) const {
        for (std::size_t chunk = 0; chunk < array(bits).size(); ++chunk) {
            buf += ' ';
            auto dchomp = array(dits).at(chunk);
            auto bchomp = array(bits)[chunk];
            for (std::int32_t pos = 128; pos > 0; pos >>= 1) {
                if ((dchomp & pos) == 0) buf += '.';
                else buf += (bchomp & pos) != 0 ? '1' : '0';
            }
        }
    }

    /// Render the original binary pattern text. @return Leading-space byte groups.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    std::string toString() const { std::string buf; writeBits(buf); return buf; }

    /// Compress fully significant bytes to the original two-digit hexadecimal spelling.
    /// @return Space-separated hex or ditted-bit groups.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    std::string getHexString() const {
        auto uncompressed = toString();
        auto first = uncompressed.find_first_not_of(' ');
        if (first == std::string::npos) throw std::invalid_argument("For input string: \"\" under radix 2");
        std::string sb;
        std::size_t position = first;
        while (position < uncompressed.size()) {
            auto end = uncompressed.find(' ', position);
            if (end == std::string::npos) end = uncompressed.size();
            auto part = uncompressed.substr(position, end - position);
            if (part.find('.') != std::string::npos) sb += part;
            else {
                std::uint32_t value = 0;
                auto result = std::from_chars(part.data(), part.data() + part.size(), value, 2);
                if (result.ec != std::errc{}) throw std::invalid_argument("Invalid binary pattern byte");
                constexpr std::string_view digits = "0123456789abcdef";
                sb += "0x";
                sb += digits[(value >> 4) & 0xf];
                sb += digits[value & 0xf];
            }
            if (end != uncompressed.size()) sb += ' ';
            position = end + 1;
        }
        return sb;
    }

    /// Restore one data element and preserve original malformed-text exception wrapping.
    /// @param parser Positioned at the data start token.
    /// @return Parsed mark offset, not the byte length despite the original documentation wording.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    std::int32_t restoreXmlData(ghidra::xml::XmlPullParser& parser) {
        parser.start("data");
        auto text = parser.end().getText().value();
        try { return initFromDittedStringData(text); }
        catch (std::invalid_argument const&) {
            throw std::runtime_error("Bad <data> tag in at line " + std::to_string(parser.getLineNumber()) + " : " + text);
        }
    }

    /// Count significant bits in an initial marked prefix.
    /// @param marked Positive byte count no greater than mask length.
    /// @return Zero for a null mask or invalid count, otherwise source population-count sum.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    std::int32_t getNumInitialFixedBits(std::int32_t marked) const {
        if (!dits) return 0;
        if (marked <= 0 || marked > static_cast<std::int32_t>(dits->size())) return 0;
        std::int32_t result = 0;
        for (std::int32_t i = 0; i < marked; ++i) result += popcount[static_cast<std::uint8_t>(dits->at(i))];
        return result;
    }

    /// Base ditted sequences have no lookbehind mark. @return Zero.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java
    std::int32_t getPreSequenceLength() const override { return 0; }
};
}
