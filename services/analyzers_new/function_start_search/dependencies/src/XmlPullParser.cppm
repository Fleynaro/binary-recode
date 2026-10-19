/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: expose the original pull-parser operations consumed by pattern
// and constraint restoration. XmlElement values are nullable shared token handles;
// the concrete native SAX-platform substitute is supplied in its own module.
export module analyzers_new.XmlPullParser;
import std;
export import analyzers_new.XmlElementImpl;

export namespace ghidra::xml {
/// Pull-parser interface with the original token, lookahead and subtree operations.
/// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
class XmlPullParser {
public:
    /// Destroy a parser through its interface; concrete parser owns buffered tokens.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java (native lifetime mapping)
    virtual ~XmlPullParser() = default;
    /// Release parser resources. Original concrete nonthreaded implementation has no work.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual void dispose() = 0;
    /// Read parser input name. @return Original input identity.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual std::string getName() const = 0;
    /// Test queue availability. @return True when a token remains.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual bool hasNext() const = 0;
    /// Remove next token. @return Nullable token at EOF.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual XmlElement next() = 0;
    /// Read next token without removal. @return Nullable token at EOF.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual XmlElement peek() const = 0;
    /// Consume any start token from the accepted names. @param names Accepted names; empty permits any.
    /// @return Consumed start token; mismatch/EOF throws.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual XmlElement start(std::span<std::string const> names) = 0;
    /// Consume one named start token. @param name Exact expected name. @return Consumed token.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java (String varargs mapping)
    XmlElement start(std::string const& name) { std::array<std::string, 1> names{name}; return start(names); }
    /// Consume an unrestricted start token. @return Next start token or original mismatch error.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java (empty varargs mapping)
    XmlElement start() { return start(std::span<std::string const>{}); }
    /// Consume a matching start only when present. @param names Accepted names.
    /// @return Nullable start token; EOF throws as in the source.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual XmlElement softStart(std::span<std::string const> names) = 0;
    /// Consume one end token. @return End token or original mismatch/EOF error.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual XmlElement end() = 0;
    /// Consume an end matching a prior start token. @param element Prior start token. @return Matching end.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual XmlElement end(XmlElement const& element) = 0;
    /// Read next-token column. @return Column or -1 at EOF.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual std::int32_t getColumnNumber() const = 0;
    /// Read next-token line. @return Line or -1 at EOF.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual std::int32_t getLineNumber() const = 0;
    /// Read next-token nesting level. @return Level or -1 at EOF.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual std::int32_t getCurrentLevel() const = 0;
    /// Skip the next subtree. @return Number of consumed tokens.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual std::int32_t discardSubTree() = 0;
    /// Skip through a prior/current token's matching end. @param element Prior/current token.
    /// @return Source count of tokens skipped.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual std::int32_t discardSubTree(XmlElement const& element) = 0;
    /// Consume a named start then discard its subtree. @param elementName Expected name. @return Count.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual std::int32_t discardSubTree(std::string const& elementName) = 0;
    /// Read content-pulling policy. @return False for NonThreadedXmlPullParserImpl.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual bool isPullingContent() const = 0;
    /// Set content-pulling policy. @param pullingContent Requested content-token mode.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual void setPullingContent(bool pullingContent) = 0;
    /// Look up source processing-instruction data. @param piName Instruction target. @param attribute Key.
    /// @return Nullable value after source uppercase normalization.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlPullParser.java
    virtual std::optional<std::string> getProcessingInstruction(std::string piName, std::string attribute) const = 0;
};
}
