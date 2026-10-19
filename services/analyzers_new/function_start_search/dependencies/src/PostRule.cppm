/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: retain original post-match rule polymorphism independently
// from Pattern's concrete class, resolving Java's reference cycle with a module partition.
export module analyzers_new.byte_patterns:PostRule;
import std;
export import :PatternTypes;
import analyzers_new.XmlPullParser;

export namespace ghidra::util::bytesearch {
/// Original post-match validation rule interface.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PostRule.java
class PostRule {
public:
    /// Own rule lifetime through the original interface.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PostRule.java (native lifetime mapping)
    virtual ~PostRule() = default;
    /// Test a pattern at its raw match offset.
    /// @param pat Matched pattern object. @param matchoffset Raw pre-mark byte-stream offset.
    /// @return True when the rule permits actions.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PostRule.java
    virtual bool apply(Pattern const& pat, std::int64_t matchoffset) = 0;
    /// Restore original rule state from XML. @param parser Positioned at the rule element.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PostRule.java
    virtual void restoreXml(ghidra::xml::XmlPullParser& parser) = 0;
};
}
