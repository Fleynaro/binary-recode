/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: retain the original pattern-action interface; actual analyzer
// actions own a reference to their FunctionStartAnalyzer rather than global state.
export module analyzers_new.byte_patterns:MatchAction;
import std;
export import :PatternTypes;
export import :Match;
import analyzers_new.model;
import analyzers_new.XmlPullParser;

export namespace ghidra::util::bytesearch {
/// Original program/address match action interface.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/MatchAction.java
class MatchAction {
public:
    /// Destroy a concrete action through the original interface.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/MatchAction.java (native lifetime mapping)
    virtual ~MatchAction() = default;
    /// Execute one original action in the pattern's stored action order.
    /// @param program Program receiving mutations. @param addr Official pattern mark. @param match Original match descriptor.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/MatchAction.java
    virtual void apply(ghidra::program::model::listing::Program& program,
        ghidra::program::model::address::AddressPtr const& addr, Match<Pattern> const& match) = 0;
    /// Restore original action attributes. @param parser Positioned at the action element.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/MatchAction.java
    virtual void restoreXml(ghidra::xml::XmlPullParser& parser) = 0;
};
}
