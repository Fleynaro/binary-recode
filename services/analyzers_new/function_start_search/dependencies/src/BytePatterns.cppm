// Module purpose: expose the translated pattern primitives and action-bearing
// memory-search adapter through one primary import. Separate partitions preserve
// original class boundaries while this module closes their public API.
export module analyzers_new.byte_patterns;
export import :BytePattern;
export import :DittedBitSequence;
export import :Match;
export import :ByteSequence;
export import :ExtendedByteSequence;
export import :InputStreamBufferByteSequence;
export import :BulkPatternSearcher;
export import :PatternTypes;
export import :PostRule;
export import :MatchAction;
export import :PatternFactory;
export import :AlignRule;
export import :Pattern;
export import :PatternPairSet;
export import :AddressMatch;
export import :MemoryBytePatternSearcher;

import std;
import analyzers_new.XmlPullParser;
namespace ghidra::util::bytesearch {
/// Resolve the Pattern/PatternPairSet source cycle using exactly the original calls.
/// @param parser Original parser at patternpairs.
/// @param factory Nullable source factory.
/// @param output Original ordered accumulator.
/// @param postOnly Whether readPostPatterns requests uncombined posts.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java
void restorePatternPairs(ghidra::xml::XmlPullParser& parser, PatternFactory* factory,
    std::vector<std::shared_ptr<Pattern>>& output, bool postOnly) {
    PatternPairSet pairset;
    pairset.restoreXml(parser, factory);
    if (postOnly) pairset.extractPostPatterns(output);
    else pairset.createFinalPatterns(output);
}
}
