// Module purpose: name the original mutually referential pattern/action types
// without splitting individual class implementations across C++ module files.
// The free pair-expansion bridge resolves the Java Pattern/PatternPairSet cycle.
export module analyzers_new.byte_patterns:PatternTypes;
import std;
import analyzers_new.XmlPullParser;

export namespace ghidra::util::bytesearch {
/// Full definition belongs to the Pattern class partition.
class Pattern;
/// Full definition belongs to the factory class partition.
class PatternFactory;
/// Pattern match value; defined in its own template partition.
template<class T> class Match;
/// Parse/expand a PatternPairSet at the original call site without a cyclic import.
/// @param parser Parser positioned at patternpairs.
/// @param factory Nullable original pattern action factory.
/// @param output Original ordered pattern accumulator.
/// @param postOnly Select readPostPatterns' extraction instead of full pair expansion.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java
void restorePatternPairs(ghidra::xml::XmlPullParser& parser, PatternFactory* factory,
    std::vector<std::shared_ptr<Pattern>>& output, bool postOnly);
}
