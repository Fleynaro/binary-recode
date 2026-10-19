/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: translate specification-XML scalar and escaping behavior used
// by byte-pattern restoration. Arbitrary-precision decoding retains Java's low
// bits rather than host integer overflow. Java String/number platform helpers
// are explicit boundaries, with unsupported Unicode/float contracts rejected.
export module analyzers_new.SpecXmlUtils;
import std;
import analyzers_new.BigInteger;
import analyzers_new.JavaCharacter;

export namespace ghidra::util::xml {
/// Original XML scalar utility methods and named Java-language representation bridges.
/// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/xml/SpecXmlUtils.java
class SpecXmlUtils {
public:
    /// Decode the original permissive first-character boolean convention.
    /// @param val Nullable source XML attribute string.
    /// @return True/false for original accepted initials, otherwise Java null.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/xml/SpecXmlUtils.java
    static std::optional<bool> decodeNullableBoolean(std::optional<std::string> const& val) {
        if (val && !val->empty()) {
            switch ((*val)[0]) {
            case 'y': case 't': case '1': return true;
            case 'n': case 'f': case '0': return false;
            default: break;
            }
        }
        return std::nullopt;
    }
    /// Decode the original false-default boolean.
    /// @param val Nullable XML text. @return Decoded value, or false when unrecognized.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/xml/SpecXmlUtils.java
    static bool decodeBoolean(std::optional<std::string> const& val) { return decodeNullableBoolean(val).value_or(false); }
    /// Decode using the original caller-supplied default.
    /// @param val Nullable XML text. @param defaultValue Fallback. @return Decoded/fallback value.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/xml/SpecXmlUtils.java
    static bool decodeBoolean(std::optional<std::string> const& val, bool defaultValue) { return decodeNullableBoolean(val).value_or(defaultValue); }
    /// Encode the canonical source boolean string. @param val Value. @return true or false.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/xml/SpecXmlUtils.java
    static std::string encodeBoolean(bool val) { return val ? "true" : "false"; }
    /// Append the original boolean XML attribute representation.
    /// @param buf Mutable builder. @param nm Attribute name. @param val Boolean value.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/xml/SpecXmlUtils.java
    static void encodeBooleanAttribute(std::string& buf, std::string const& nm, bool val) { buf += ' ' + nm + "=\"" + encodeBoolean(val) + '"'; }
    /// Append an unescaped original string attribute.
    /// @param buf Mutable builder. @param nm Attribute name. @param val Nullable Java String value.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/xml/SpecXmlUtils.java
    static void encodeStringAttribute(std::string& buf, std::string const& nm, std::optional<std::string> const& val) { buf += ' ' + nm + "=\"" + val.value_or("null") + '"'; }
    /// Render signed long decimal. @param val Original signed value. @return Java decimal spelling.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/xml/SpecXmlUtils.java
    static std::string encodeSignedInteger(std::int64_t val) { return std::to_string(val); }
    /// Render unsigned long bits with the original 0x prefix.
    /// @param val Original signed Java-long bits. @return Lowercase unsigned hexadecimal text.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/xml/SpecXmlUtils.java
    static std::string encodeUnsignedInteger(std::int64_t val) {
        std::array<char, 16> chars{};
        auto result = std::to_chars(chars.data(), chars.data() + chars.size(), static_cast<std::uint64_t>(val), 16);
        return "0x" + std::string(chars.data(), result.ptr);
    }
    /// Append original signed-integer attribute syntax.
    /// @param buf Builder. @param nm Name. @param val Signed Java long.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/xml/SpecXmlUtils.java
    static void encodeSignedIntegerAttribute(std::string& buf, std::string const& nm, std::int64_t val) { buf += ' ' + nm + "=\"" + encodeSignedInteger(val) + '"'; }
    /// Append original unsigned-integer attribute syntax.
    /// @param buf Builder. @param nm Name. @param val Unsigned long bits.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/xml/SpecXmlUtils.java
    static void encodeUnsignedIntegerAttribute(std::string& buf, std::string const& nm, std::int64_t val) { buf += ' ' + nm + "=\"" + encodeUnsignedInteger(val) + '"'; }

    /// Decode XML integer text through the original arbitrary-precision branch selection.
    /// @param intString Nullable input; zero/default rules and lowercase prefix checks are source-exact.
    /// @return Low 32 bits as a signed Java int, including values larger than machine integers.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/xml/SpecXmlUtils.java
    static std::int32_t decodeInt(std::optional<std::string> const& intString) {
        if (!intString) return 0;
        if (*intString == "0") return 0;
        if (intString->starts_with("0x")) return java::math::BigInteger(intString->substr(2), 16).intValue();
        if (intString->starts_with("0")) return java::math::BigInteger(intString->substr(1), 8).intValue();
        return java::math::BigInteger(*intString, 10).intValue();
    }
    /// Decode XML long text using the same original radix and truncation rules.
    /// @param longString Nullable input.
    /// @return Low 64 bits of the source arbitrary-precision integer.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/xml/SpecXmlUtils.java
    static std::int64_t decodeLong(std::optional<std::string> const& longString) {
        if (!longString) return 0;
        if (*longString == "0") return 0;
        if (longString->starts_with("0x")) return java::math::BigInteger(longString->substr(2), 16).longValue();
        if (longString->starts_with("0")) return java::math::BigInteger(longString->substr(1), 8).longValue();
        return java::math::BigInteger(*longString, 10).longValue();
    }
    /// Append the exact original XML entity escapes without normalizing other characters.
    /// @param buf Destination builder. @param val Required Java String in native UTF-8 form.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/xml/SpecXmlUtils.java
    static void xmlEscape(std::string& buf, std::string const& val) {
        for (char c : val) {
            if (static_cast<unsigned char>(c) <= '>') {
                switch (c) {
                case '&': buf += "&amp;"; break;
                case '<': buf += "&lt;"; break;
                case '>': buf += "&gt;"; break;
                case '"': buf += "&quot;"; break;
                case '\'': buf += "&apos;"; break;
                default: buf += c; break;
                }
            }
            else buf += c;
        }
    }
    /// Append a quoted escaped original XML attribute.
    /// @param buf Builder. @param nm Name. @param val Value whose five special characters are escaped.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/xml/SpecXmlUtils.java
    static void xmlEscapeAttribute(std::string& buf, std::string const& nm, std::string const& val) {
        buf += ' ' + nm + "=\"";
        xmlEscape(buf, val);
        buf += '"';
    }
    /// Escape text into a writer with the original branch order and I/O failure propagation.
    /// @param writer Output writer with exceptions enabled by its owner as required.
    /// @param val Required text.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/util/xml/SpecXmlUtils.java
    static void xmlEscapeWriter(std::ostream& writer, std::string const& val) {
        for (char c : val) {
            if (c == '&') writer << "&amp;";
            else if (c == '<') writer << "&lt;";
            else if (c == '>') writer << "&gt;";
            else if (c == '"') writer << "&quot;";
            else if (c == '\'') writer << "&apos;";
            else writer.put(c);
            if (!writer) throw std::runtime_error("XML writer I/O error");
        }
    }

    /// Java Integer.parseInt bridge for signed decimal ASCII pattern settings.
    /// @param text Decimal text without whitespace; original leading plus/minus are accepted.
    /// @return Signed 32-bit value; malformed/overflow input throws.
    /// Original use: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java (Integer.parseInt)
    static std::int32_t parseInt(std::string const& text) {
        if (text.empty()) throw std::invalid_argument("For input string: \"\"");
        std::size_t position = 0;
        bool negative = false;
        if (text[position] == '-' || text[position] == '+') { negative = text[position] == '-'; ++position; }
        if (position == text.size()) throw std::invalid_argument("For input string: \"" + text + "\"");
        std::uint64_t result = 0;
        auto limit = negative ? std::uint64_t{2147483648} : std::uint64_t{2147483647};
        for (; position < text.size(); ++position) {
            auto ch = static_cast<unsigned char>(text[position]);
            if (ch >= 0x80) throw std::runtime_error("Java Integer.parseInt Unicode digit dependency is pending");
            if (ch < '0' || ch > '9') throw std::invalid_argument("For input string: \"" + text + "\"");
            auto digit = ch - '0';
            if (result > (limit - digit) / 10) throw std::out_of_range("For input string: \"" + text + "\"");
            result = result * 10 + digit;
        }
        auto bits = negative ? 0U - static_cast<std::uint32_t>(result) : static_cast<std::uint32_t>(result);
        return std::bit_cast<std::int32_t>(bits);
    }
    /// Original String.toLowerCase platform seam for ASCII specification metadata.
    /// @param text Original text. @return ASCII-lowercased string; non-ASCII requires Java locale tables.
    /// Original use: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java (String.toLowerCase)
    static std::string javaLowerCase(std::string text) {
        for (auto& character : text) {
            auto value = static_cast<unsigned char>(character);
            if (value >= 0x80) throw std::runtime_error("Java String Unicode/locale lowercasing dependency is pending");
            if (character >= 'A' && character <= 'Z') character = static_cast<char>(character + ('a' - 'A'));
        }
        return text;
    }
    /// Original equalsIgnoreCase platform seam for ASCII option values.
    /// @param first First String. @param second Second String. @return Java-equivalent ASCII comparison.
    /// Original use: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java (String.equalsIgnoreCase)
    static bool equalsIgnoreCase(std::string const& first, std::string const& second) {
        return javaLowerCase(first) == javaLowerCase(second);
    }
};
}
