// Module purpose: provide exact UTF-16 Character primitives used by Ghidra's
// ditted-bit parser. Tables exhaustively freeze the reference JDK's char results;
// UTF-8 conversion is a native string representation boundary, not a pattern
// algorithm replacement. No locale-dependent C character APIs are used.
export module analyzers_new.JavaCharacter;
import std;
import analyzers_new.CharacterData;

export namespace java::lang {
/// Native representation bridge for the selected java.lang.Character primitives.
class Character {
public:
    /// Convert native UTF-8 text to Java's UTF-16 code-unit sequence without normalization.
    /// @param input Valid UTF-8 encoding of a Java String.
    /// @return Equivalent UTF-16 code units, including surrogate pairs for supplementary code points.
    /// @throws std::invalid_argument For malformed UTF-8 at the native boundary.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java (String.charAt)
    static std::u16string utf16(std::string_view input) {
        std::u16string result;
        for (std::size_t position = 0; position < input.size();) {
            auto lead = static_cast<std::uint8_t>(input[position++]);
            std::uint32_t code;
            std::int32_t continuation;
            std::uint32_t minimum;
            if (lead < 0x80) { code = lead; continuation = 0; minimum = 0; }
            else if ((lead & 0xe0) == 0xc0) { code = lead & 0x1f; continuation = 1; minimum = 0x80; }
            else if ((lead & 0xf0) == 0xe0) { code = lead & 0xf; continuation = 2; minimum = 0x800; }
            else if ((lead & 0xf8) == 0xf0) { code = lead & 7; continuation = 3; minimum = 0x10000; }
            else throw std::invalid_argument("Malformed UTF-8 in Java String bridge");
            for (std::int32_t i = 0; i < continuation; ++i) {
                if (position == input.size()) throw std::invalid_argument("Truncated UTF-8 in Java String bridge");
                auto byte = static_cast<std::uint8_t>(input[position++]);
                if ((byte & 0xc0) != 0x80) throw std::invalid_argument("Malformed UTF-8 continuation in Java String bridge");
                code = (code << 6) | (byte & 0x3f);
            }
            if (code < minimum || code > 0x10ffff || (code >= 0xd800 && code <= 0xdfff))
                throw std::invalid_argument("Noncanonical UTF-8 in Java String bridge");
            if (code <= 0xffff) result += static_cast<char16_t>(code);
            else {
                code -= 0x10000;
                result += static_cast<char16_t>(0xd800 | (code >> 10));
                result += static_cast<char16_t>(0xdc00 | (code & 0x3ff));
            }
        }
        return result;
    }

    /// Return the reference JDK's numeric classification for every UTF-16 char.
    /// @param character Java char code unit, including isolated surrogate code units.
    /// @return Numeric value, -2 for nonintegral numeric values, or -1 when nonnumeric.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java (Character.getNumericValue)
    static std::int32_t getNumericValue(char16_t character) {
        auto it = std::ranges::lower_bound(detail::numericRanges, static_cast<std::uint16_t>(character), {}, &detail::NumericRange::last);
        if (it == detail::numericRanges.end() || character < it->first) return -1;
        return it->base + (static_cast<std::int32_t>(character) - it->first) * it->step;
    }

    /// Return the reference JDK's whitespace classification for every UTF-16 char.
    /// @param character Java char code unit.
    /// @return Exact Character.isWhitespace(char) result.
    /// Original use: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java (Character.isWhitespace)
    static bool isWhitespace(char16_t character) {
        auto it = std::ranges::lower_bound(detail::whitespaceRanges, static_cast<std::uint16_t>(character), {}, &detail::SpaceRange::last);
        return it != detail::whitespaceRanges.end() && character >= it->first;
    }
};
}
