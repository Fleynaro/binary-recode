/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve original alignment post-rule arithmetic, including
// Java int truncation, wrapping addition and five-bit-masked shift distances.
export module analyzers_new.byte_patterns:AlignRule;
import std;
export import :PostRule;
import analyzers_new.SpecXmlUtils;
import analyzers_new.XmlPullParser;

export namespace ghidra::util::bytesearch {
/// Original mark-relative zero-bit alignment test.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/AlignRule.java
class AlignRule : public PostRule {
    /// Offset relative to raw pattern start at which alignment is checked.
    std::int32_t alignOffset = 0;
    /// Bits required to be zero in the effective address.
    std::int32_t alignmask = 0;
public:
    /// Preserve original zero-initialized empty rule construction.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/AlignRule.java
    AlignRule() = default;
    /// Construct an explicit alignment rule.
    /// @param alignOffset Pattern-relative alignment-test offset.
    /// @param alignmask Required zero-bit mask.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/AlignRule.java
    AlignRule(std::int32_t alignOffset, std::int32_t alignmask) : alignOffset(alignOffset), alignmask(alignmask) {}
    /// Apply exact original signed-int truncation then wrapped addition/mask.
    /// @param pat Original unused pattern argument. @param matchoffset Raw Java-long stream offset.
    /// @return True when all masked offset bits are zero.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/AlignRule.java
    bool apply(Pattern const& pat, std::int64_t matchoffset) override {
        auto off = static_cast<std::uint32_t>(matchoffset);
        return ((off + static_cast<std::uint32_t>(alignOffset)) & static_cast<std::uint32_t>(alignmask)) == 0;
    }
    /// Restore original mark/bits attributes.
    /// @param parser Positioned at the align start element.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/AlignRule.java
    void restoreXml(ghidra::xml::XmlPullParser& parser) override {
        auto el = parser.start("align");
        alignOffset = ghidra::util::xml::SpecXmlUtils::decodeInt(el.getAttribute("mark"));
        auto bits = ghidra::util::xml::SpecXmlUtils::decodeInt(el.getAttribute("bits"));
        alignmask = std::bit_cast<std::int32_t>((1U << (static_cast<std::uint32_t>(bits) & 31U)) - 1U);
        parser.end();
    }
    /// Read original restored bit mask. @return Signed Java-int mask bits.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/AlignRule.java
    std::int32_t getAlignMask() const { return alignmask; }
};
}
