/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: translate the original ditted-pattern/mark/rule/action binding,
// including original nullable arrays, XML action dispatch, pair-set expansion and
// post-rule evaluation order. A same-module free bridge resolves PatternPairSet's
// Java type cycle while each complete class remains in one source file.
export module analyzers_new.byte_patterns:Pattern;
import std;
export import :DittedBitSequence;
export import :PatternFactory;
import analyzers_new.NonThreadedXmlPullParserImpl;
import analyzers_new.ResourceFile;
import analyzers_new.SpecXmlUtils;
import analyzers_new.XmlPullParser;

export namespace ghidra::util::bytesearch {
/// Original masked pattern with shared action/rule arrays and an official mark offset.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java
class Pattern : public DittedBitSequence {
    /// Original mark index within the full ditted sequence.
    std::int32_t markOffset = 0;
    /// Nullable original post-rule array, shared by expanded pair patterns.
    std::shared_ptr<std::vector<std::shared_ptr<PostRule>>> postrule;
    /// Nullable original action array, shared by expanded pair patterns.
    std::shared_ptr<std::vector<std::shared_ptr<MatchAction>>> actions;
public:
    /// Preserve the original empty pattern constructor's null arrays and zero mark.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java
    Pattern() = default;
    /// Bind a copied sequence to original shared rules/actions.
    /// @param seq Source sequence whose value/mask arrays remain shared.
    /// @param offset Official match-mark byte offset.
    /// @param postArray Nullable shared post-rule array.
    /// @param matchArray Nullable shared action array.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java
    Pattern(DittedBitSequence const& seq, std::int32_t offset,
        std::shared_ptr<std::vector<std::shared_ptr<PostRule>>> postArray,
        std::shared_ptr<std::vector<std::shared_ptr<MatchAction>>> matchArray)
        : DittedBitSequence(seq), markOffset(offset), postrule(std::move(postArray)), actions(std::move(matchArray)) {}
    /// Read original nullable shared rule array. @return Rule-array identity.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java
    std::shared_ptr<std::vector<std::shared_ptr<PostRule>>> getPostRules() const { return postrule; }
    /// Read original nullable shared action array. @return Action-array identity.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java
    std::shared_ptr<std::vector<std::shared_ptr<MatchAction>>> getMatchActions() const { return actions; }
    /// Replace original action-array reference without cloning.
    /// @param actions New nullable shared action array.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java
    void setMatchActions(std::shared_ptr<std::vector<std::shared_ptr<MatchAction>>> actions) { this->actions = std::move(actions); }
    /// Read original mark offset. @return Pattern-relative official match byte index.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java
    std::int32_t getMarkOffset() const { return markOffset; }

    /// Restore every post-rule/action in original XML order, rejecting unknown subtags.
    /// @param postrulelist Mutable ordered rule accumulator.
    /// @param actionlist Mutable ordered action accumulator.
    /// @param parser Positioned at the first optional rule/action start.
    /// @param pfactory Required original factory for this call.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java
    static void restoreXmlAttributes(std::vector<std::shared_ptr<PostRule>>& postrulelist,
        std::vector<std::shared_ptr<MatchAction>>& actionlist, ghidra::xml::XmlPullParser& parser, PatternFactory& pfactory) {
        auto el = parser.peek();
        while (el.isStart()) {
            auto newrule = pfactory.getPostRuleByName(el.getName());
            if (newrule) {
                newrule->restoreXml(parser);
                postrulelist.push_back(newrule);
            }
            else {
                auto matchaction = pfactory.getMatchActionByName(el.getName());
                if (matchaction) {
                    matchaction->restoreXml(parser);
                    actionlist.push_back(matchaction);
                }
                else throw std::runtime_error("Bad <pattern> subtag");
            }
            el = parser.peek();
        }
    }

    /// Restore original data, optional mark override and ordered actions/rules.
    /// @param parser Positioned at pattern start.
    /// @param pfactory Nullable action/rule factory; null permits no such subtags.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java
    void restoreXml(ghidra::xml::XmlPullParser& parser, PatternFactory* pfactory) {
        markOffset = 0;
        std::vector<std::shared_ptr<PostRule>> postrulelist;
        std::vector<std::shared_ptr<MatchAction>> actionlist;
        auto el = parser.start("pattern");
        auto markstring = el.getAttribute("mark");
        if (markstring) markOffset = ghidra::util::xml::SpecXmlUtils::decodeInt(markstring);
        auto moff = restoreXmlData(parser);
        if (moff >= 0) markOffset = moff;
        if (pfactory) restoreXmlAttributes(postrulelist, actionlist, parser, *pfactory);
        parser.end();
        actions = std::make_shared<std::vector<std::shared_ptr<MatchAction>>>(std::move(actionlist));
        postrule = std::make_shared<std::vector<std::shared_ptr<PostRule>>>(std::move(postrulelist));
    }

    /// Read and expand every original pattern/patternpairs element from a resource.
    /// @param file Ordered source pattern resource.
    /// @param patlist Original ordered destination list.
    /// @param pfactory Nullable action/rule factory.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java
    static void readPatterns(generic::jar::ResourceFile const& file, std::vector<std::shared_ptr<Pattern>>& patlist,
        PatternFactory* pfactory) {
        ghidra::xml::NonThreadedXmlPullParserImpl parser(file, false);
        parser.start("patternlist");
        auto el = parser.peek();
        while (el.isStart()) {
            if (el.getName() == "patternpairs") restorePatternPairs(parser, pfactory, patlist, false);
            else {
                auto pat = std::make_shared<Pattern>();
                pat->restoreXml(parser, pfactory);
                patlist.push_back(pat);
            }
            el = parser.peek();
        }
        parser.end();
    }
    /// Native non-null-factory bridge preserving the original Java call sites.
    /// @param file Pattern resource. @param patlist Destination list. @param pfactory Existing analyzer factory.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java (Java reference mapping)
    static void readPatterns(generic::jar::ResourceFile const& file, std::vector<std::shared_ptr<Pattern>>& patlist,
        PatternFactory& pfactory) { readPatterns(file, patlist, &pfactory); }

    /// Read only pair-set post patterns, retaining source skipping of other tokens.
    /// @param file Source file resource. @param patternList Destination list. @param pfactory Nullable factory.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java
    static void readPostPatterns(generic::jar::ResourceFile const& file, std::vector<std::shared_ptr<Pattern>>& patternList,
        PatternFactory* pfactory) {
        ghidra::xml::NonThreadedXmlPullParserImpl parser(file, false);
        parser.start("patternlist");
        auto el = parser.peek();
        while (el.isStart()) {
            if (el.getName() == "patternpairs") restorePatternPairs(parser, pfactory, patternList, true);
            else parser.next();
            el = parser.peek();
        }
        parser.end();
    }

    /// Evaluate original post-rules sequentially with immediate rejection.
    /// @param offset Raw pattern-start offset before applying the official mark.
    /// @return True only when every rule accepts the original Pattern object.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java
    bool checkPostRules(std::int64_t offset) const {
        if (!postrule) throw std::runtime_error("Null Pattern post-rule array");
        for (auto const& postRule : *postrule) if (!postRule->apply(*this, offset)) return false;
        return true;
    }
    /// Expose original mark offset to effective-start filtering. @return Pre-sequence byte count.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java
    std::int32_t getPreSequenceLength() const override { return markOffset; }
};
}
