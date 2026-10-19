// Module purpose: bridge native UTF-8 text to Java UTF-16 code units for exact
// String hash and lexical comparison in translated model identifiers. Invalid
// native UTF-8 fails explicitly rather than manufacturing Java string contents.
export module analyzers_new.model:JavaStringSupport;
import std;

export namespace ghidra::program::model::internal {
/// Decode canonical UTF-8 into Java String code units. @param text Native UTF-8.
/// @return UTF-16 units, including surrogate pairs for supplementary code points.
/// Original contract: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/LanguageID.java
inline std::u16string javaStringUnits(std::string_view text) {
    std::u16string units;
    for (std::size_t i = 0; i < text.size();) {
        auto first = std::uint8_t(text[i++]);
        std::uint32_t cp;
        int continuation;
        std::uint32_t minimum;
        if (first < 0x80) { cp = first; continuation = 0; minimum = 0; }
        else if ((first & 0xe0) == 0xc0) { cp = first & 0x1f; continuation = 1; minimum = 0x80; }
        else if ((first & 0xf0) == 0xe0) { cp = first & 0x0f; continuation = 2; minimum = 0x800; }
        else if ((first & 0xf8) == 0xf0) { cp = first & 7; continuation = 3; minimum = 0x10000; }
        else throw std::invalid_argument("Invalid UTF-8 in Java model string");
        for (int j = 0; j < continuation; ++j) {
            if (i == text.size() || (std::uint8_t(text[i]) & 0xc0) != 0x80) throw std::invalid_argument("Invalid UTF-8 in Java model string");
            cp = (cp << 6) | (std::uint8_t(text[i++]) & 0x3f);
        }
        if (cp < minimum || cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff)) throw std::invalid_argument("Invalid UTF-8 in Java model string");
        if (cp < 0x10000) units.push_back(char16_t(cp));
        else { cp -= 0x10000; units.push_back(char16_t(0xd800 + (cp >> 10))); units.push_back(char16_t(0xdc00 + (cp & 0x3ff))); }
    }
    return units;
}
/// Compute Java String.hashCode using UTF-16, never UTF-8 bytes. @param text UTF-8 text.
/// @return Java signed int polynomial hash.
/// Original contract: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/LanguageID.java
inline std::int32_t javaStringHash(std::string_view text) {
    std::uint32_t hash = 0;
    for (auto unit : javaStringUnits(text)) hash = 31U * hash + std::uint32_t(unit);
    return std::bit_cast<std::int32_t>(hash);
}
/// Compute Java String.compareTo, preserving the exact first-unit difference.
/// @param left First UTF-8 string. @param right Other UTF-8 string.
/// @return UTF-16 unit difference or complete UTF-16 length difference.
/// Original contract: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/LanguageID.java
inline int javaStringCompare(std::string_view left, std::string_view right) {
    auto a = javaStringUnits(left); auto b = javaStringUnits(right);
    for (std::size_t i = 0; i < std::min(a.size(), b.size()); ++i) if (a[i] != b[i]) return int(a[i]) - int(b[i]);
    return int(a.size()) - int(b.size());
}
}

