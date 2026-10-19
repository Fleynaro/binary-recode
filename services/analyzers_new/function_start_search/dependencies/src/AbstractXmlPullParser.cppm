/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: translate the original parser's start/end validation and
// identity-sensitive subtree discarding. It delegates token transport to the
// concrete parser and preserves all original branch/error text and token counts.
export module analyzers_new.AbstractXmlPullParser;
import std;
export import analyzers_new.XmlPullParser;

export namespace ghidra::xml {
/// Shared original pull-parser control flow, independent of the XML platform parser.
/// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/AbstractXmlPullParser.java
class AbstractXmlPullParser : public XmlPullParser {
    /// Render the original accepted-name list in parser diagnostics.
    /// @param names Accepted element names, preserving caller order.
    /// @return Original bracketed list text.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/AbstractXmlPullParser.java
    static std::string collapse(std::span<std::string const> names) {
        std::string sb = "[ ";
        std::string sep;
        for (auto const& name : names) { sb += sep + name; sep = ", "; }
        return sb + " ]";
    }
public:
    using XmlPullParser::start;

    /// Consume one end token with the source's exact EOF/type errors.
    /// @return Consumed end token.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/AbstractXmlPullParser.java
    XmlElement end() override {
        if (!hasNext()) throw std::runtime_error("at EOF but expected end element");
        auto nextElement = next();
        if (!nextElement.isEnd()) throw std::runtime_error(std::string("got ") +
            (nextElement.isStart() ? "start" : "content") + "element but expected end element");
        return nextElement;
    }

    /// Consume an end token matching a prior element's name.
    /// @param element Prior start token.
    /// @return Matching end token, otherwise original mismatch error.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/AbstractXmlPullParser.java
    XmlElement end(XmlElement const& element) override {
        auto name = element.getName();
        if (!hasNext()) throw std::runtime_error("at EOF but expected end element " + name);
        auto nextElement = next();
        if (name != nextElement.getName()) throw std::runtime_error("got element " + nextElement.getName() + " but expected end element " + name);
        if (!nextElement.isEnd()) throw std::runtime_error(std::string("got ") +
            (nextElement.isStart() ? "start" : "content") + "element but expected end element " + name);
        return nextElement;
    }

    /// Read the next token's locator column. @return Column or -1 at EOF.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/AbstractXmlPullParser.java
    std::int32_t getColumnNumber() const override { return hasNext() ? peek().getColumnNumber() : -1; }
    /// Read the next token's depth. @return Level or -1 at EOF.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/AbstractXmlPullParser.java
    std::int32_t getCurrentLevel() const override { return hasNext() ? peek().getLevel() : -1; }
    /// Read the next token's locator line. @return Line or -1 at EOF.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/AbstractXmlPullParser.java
    std::int32_t getLineNumber() const override { return hasNext() ? peek().getLineNumber() : -1; }

    /// Require a start token having one of the original accepted names.
    /// @param names Accepted names; empty accepts any start token.
    /// @return Consumed start token or original exception on type/name/EOF mismatch.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/AbstractXmlPullParser.java
    XmlElement start(std::span<std::string const> names) override {
        if (!hasNext()) throw std::runtime_error("at EOF but expected start element " + collapse(names));
        auto nextElement = next();
        if (!nextElement.isStart()) throw std::runtime_error(std::string("got ") +
            (nextElement.isEnd() ? "end" : "content") + "element but expected start element " + collapse(names));
        bool found = names.empty();
        for (auto const& name : names) {
            if (name == nextElement.getName()) { found = true; break; }
        }
        if (!found) throw std::runtime_error("got element " + nextElement.getName() + " but expected start element " + collapse(names));
        return nextElement;
    }

    /// Consume an optional matching start while preserving EOF as an error.
    /// @param names Accepted names; empty accepts any start.
    /// @return Matching token or Java-null handle on nonmatching token/type.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/AbstractXmlPullParser.java
    XmlElement softStart(std::span<std::string const> names) override {
        if (!hasNext()) throw std::runtime_error("at EOF but expected soft start element " + collapse(names));
        auto peekElement = peek();
        if (!peekElement.isStart()) return {};
        bool found = names.empty();
        for (auto const& name : names) {
            if (name == peekElement.getName()) { found = true; break; }
        }
        if (!found) return {};
        return next();
    }

    /// Discard the subtree beginning at the current queue head.
    /// @return Number of source tokens consumed.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/AbstractXmlPullParser.java
    std::int32_t discardSubTree() override { return discardSubTree(peek()); }

    /// Apply original token-identity/depth logic when discarding a current or earlier subtree.
    /// @param element Current or prior token used as the subtree anchor.
    /// @return Number of tokens skipped, including original same-level/ancestor edge cases.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/AbstractXmlPullParser.java
    std::int32_t discardSubTree(XmlElement const& element) override {
        if (element.sameObject(peek())) {
            if (element.isStart()) {
                auto elementName = element.getName();
                auto elementLevel = element.getLevel();
                auto nextElement = next();
                std::int32_t count = 1;
                while (!(nextElement.isEnd() && nextElement.getLevel() == elementLevel && nextElement.getName() == elementName)) {
                    nextElement = next();
                    ++count;
                }
                return count;
            }
            next();
            return 1;
        }
        auto elementName = element.getName();
        auto elementLevel = element.getLevel();
        auto peekElement = peek();
        auto peekLevel = peekElement.getLevel();
        if (peekLevel < elementLevel) return 0;
        else if (peekLevel == elementLevel) {
            if (element.isStart() && peekElement.isEnd() && element.getName() == peekElement.getName()) {
                next();
                return 1;
            }
            return 0;
        }
        else {
            auto nextElement = next();
            std::int32_t count = 1;
            while (!(nextElement.isEnd() && nextElement.getLevel() == elementLevel && nextElement.getName() == elementName)) {
                nextElement = next();
                ++count;
            }
            return count;
        }
    }

    /// Consume the named start before invoking original subtree-discard logic.
    /// @param elementName Required element name.
    /// @return Original discard count plus the consumed start token.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/AbstractXmlPullParser.java
    std::int32_t discardSubTree(std::string const& elementName) override {
        auto startElement = start(elementName);
        return discardSubTree(startElement) + 1;
    }
};
}
