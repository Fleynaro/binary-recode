/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: translate original pre/post ditted-pattern expansion, fixed-bit
// thresholds, rule/action array sharing and XML ordering. Final matches preserve
// source post-major/pre-minor construction order without sorting or deduplication.
export module analyzers_new.byte_patterns:PatternPairSet;
import std;
export import :Pattern;
import analyzers_new.SpecXmlUtils;
import analyzers_new.XmlPullParser;

export namespace ghidra::util::bytesearch {
/// Original paired pattern specification with shared post actions.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PatternPairSet.java
class PatternPairSet {
    /// Required fixed bits in the combined pre/post pattern.
    std::int32_t totalBitsOfCheck = 0;
    /// Required fixed bits in each post pattern.
    std::int32_t postBitsOfCheck = 0;
    /// Original ordered pre-sequence list.
    std::vector<std::shared_ptr<DittedBitSequence>> preSequences;
    /// Original ordered post-pattern list.
    std::vector<std::shared_ptr<Pattern>> postPatterns;
public:
    /// Preserve original empty list construction and zero numeric defaults.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PatternPairSet.java
    PatternPairSet() = default;

    /// Expand every sufficiently strong post/pre pair in original nested-loop order.
    /// @param finalpats Ordered destination list; existing entries are retained.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PatternPairSet.java
    void createFinalPatterns(std::vector<std::shared_ptr<Pattern>>& finalpats) {
        for (std::size_t i = 0; i < postPatterns.size(); ++i) {
            auto postpattern = postPatterns[i];
            auto postcheck = postpattern->getNumFixedBits();
            if (postcheck < postBitsOfCheck) continue;
            for (auto const& prepattern : preSequences) {
                auto precheck = prepattern->getNumFixedBits();
                if (precheck + postcheck < totalBitsOfCheck) continue;
                auto concat = prepattern->concatenate(*postpattern);
                auto finalpattern = std::make_shared<Pattern>(concat, prepattern->getSize(),
                    postpattern->getPostRules(), postpattern->getMatchActions());
                finalpats.push_back(finalpattern);
            }
        }
    }
    /// Append uncombined post patterns exactly as the source diagnostic API does.
    /// @param postpats Ordered output accumulator.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PatternPairSet.java
    void extractPostPatterns(std::vector<std::shared_ptr<Pattern>>& postpats) {
        for (std::size_t i = 0; i < postPatterns.size(); ++i) postpats.push_back(postPatterns[i]);
    }
    /// Restore paired pre/post sequences and one shared action/rule array per post block.
    /// @param parser Positioned at patternpairs start.
    /// @param pfactory Nullable rule/action factory.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PatternPairSet.java
    void restoreXml(ghidra::xml::XmlPullParser& parser, PatternFactory* pfactory) {
        auto el = parser.start("patternpairs");
        totalBitsOfCheck = ghidra::util::xml::SpecXmlUtils::decodeInt(el.getAttribute("totalbits"));
        postBitsOfCheck = ghidra::util::xml::SpecXmlUtils::decodeInt(el.getAttribute("postbits"));
        parser.start("prepatterns");
        el = parser.peek();
        while (el.isStart()) {
            auto preseq = std::make_shared<DittedBitSequence>();
            preseq->restoreXmlData(parser);
            preSequences.push_back(preseq);
            el = parser.peek();
        }
        parser.end();
        while (parser.peek().isStart()) {
            parser.start("postpatterns");
            el = parser.peek();
            std::vector<std::shared_ptr<DittedBitSequence>> postdit;
            while (el.isStart() && el.getName() == "data") {
                auto postseq = std::make_shared<DittedBitSequence>();
                postseq->restoreXmlData(parser);
                if (postseq->getNumFixedBits() >= postBitsOfCheck) postdit.push_back(postseq);
                el = parser.peek();
            }
            auto postRules = std::make_shared<std::vector<std::shared_ptr<PostRule>>>();
            auto matchActions = std::make_shared<std::vector<std::shared_ptr<MatchAction>>>();
            if (pfactory) Pattern::restoreXmlAttributes(*postRules, *matchActions, parser, *pfactory);
            for (auto const& element : postdit) {
                auto postpat = std::make_shared<Pattern>(*element, 0, postRules, matchActions);
                postPatterns.push_back(postpat);
            }
            parser.end();
        }
        parser.end();
    }
    /// Expose original mutable pre-sequence list. @return List retaining source objects/order.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PatternPairSet.java
    std::vector<std::shared_ptr<DittedBitSequence>>& getPreSequences() { return preSequences; }
    /// Expose original mutable post-pattern list. @return List retaining source objects/order.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PatternPairSet.java
    std::vector<std::shared_ptr<Pattern>>& getPostPatterns() { return postPatterns; }
    /// Read post fixed-bit minimum. @return Original threshold.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PatternPairSet.java
    std::int32_t getPostBitsOfCheck() const { return postBitsOfCheck; }
    /// Read combined fixed-bit minimum. @return Original threshold.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PatternPairSet.java
    std::int32_t getTotalBitsOfCheck() const { return totalBitsOfCheck; }
};
}
