/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve Ghidra XML token identity, nullable text/attributes,
// ordered attribute copies and source token metadata for pattern restoration.
// A copy of this C++ handle retains the Java token object; getAttributes returns
// a separate ordered map value, matching the original LinkedHashMap copy.
export module analyzers_new.XmlElementImpl;
import std;

export namespace ghidra::xml {
/// Ordered Java LinkedHashMap analogue for XML attributes.
using XmlAttributes = std::vector<std::pair<std::string, std::string>>;

/// XML token handle implementing the original XmlElement contract.
/// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
class XmlElementImpl {
    /// Shared token state; null state represents a Java null token at EOF.
    struct State {
        /// Original element name.
        std::string name;
        /// Zero-based original nesting level.
        std::int32_t level;
        /// Null on end/content tokens; insertion order is significant.
        std::optional<XmlAttributes> attributes;
        /// Null on start tokens, present (possibly empty) on ends/content.
        std::optional<std::string> text;
        /// Start-token marker.
        bool start;
        /// End-token marker; never simultaneously true with start.
        bool end;
        /// Locator column reported by the parser.
        std::int32_t columnNumber;
        /// Locator line reported by the parser.
        std::int32_t lineNumber;
    };
    /// Owns token lifetime across parser next/peek and caller copies.
    std::shared_ptr<State> state;

    /// Require a non-null token before invoking a Java instance operation.
    /// @return Existing token state; null receivers throw instead of manufacturing values.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java (Java receiver contract)
    State& value() const {
        if (!state) throw std::runtime_error("Null XML element receiver");
        return *state;
    }

    /// Render source diagnostic text with newline characters escaped literally.
    /// @param text Nullable token text.
    /// @return Original toString text component.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    static std::string diagnosticText(std::optional<std::string> const& text) {
        if (!text) return "(null)";
        std::string result;
        for (char character : *text) {
            if (character == '\n') result += "\\n";
            else result += character;
        }
        return result;
    }
public:
    /// Construct a null Java-reference analogue for an empty parser queue.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java (nullable XmlElement references)
    XmlElementImpl() = default;

    /// Preserve the source token constructor and its split-empty-element invariant.
    /// @param isStart Whether the token starts an element.
    /// @param isEnd Whether the token ends an element.
    /// @param name Original qualified element name.
    /// @param level Zero-based nesting level.
    /// @param attributes Nullable ordered attributes.
    /// @param text Nullable text accumulated before this token.
    /// @param columnNumber Original locator column.
    /// @param lineNumber Original locator line.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    XmlElementImpl(bool isStart, bool isEnd, std::string name, std::int32_t level,
        std::optional<XmlAttributes> attributes, std::optional<std::string> text,
        std::int32_t columnNumber, std::int32_t lineNumber) {
        if (isStart && isEnd) {
            throw std::runtime_error("empty elements must be split into separate start and end elements (see splitEmptyElement)");
        }
        state = std::make_shared<State>(State{std::move(name), level, std::move(attributes), std::move(text),
            isStart, isEnd, columnNumber, lineNumber});
    }

    /// Test nullable token presence; used solely where the Java API permits null.
    /// @return True when this handle refers to a token.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElement.java (nullable reference contract)
    explicit operator bool() const noexcept { return static_cast<bool>(state); }

    /// Preserve Java token reference identity used by discardSubTree.
    /// @param other Another token handle.
    /// @return True for copies of the exact same original token object.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/AbstractXmlPullParser.java (element == peek())
    bool sameObject(XmlElementImpl const& other) const noexcept { return state == other.state; }

    /// Read token locator column. @return Original parser column.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    std::int32_t getColumnNumber() const { return value().columnNumber; }
    /// Read token locator line. @return Original parser line.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    std::int32_t getLineNumber() const { return value().lineNumber; }

    /// Test exact attribute-name membership.
    /// @param key Case-sensitive attribute name.
    /// @return False for a null attribute map or an absent key.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    bool hasAttribute(std::string const& key) const {
        auto const& attributes = value().attributes;
        if (!attributes) return false;
        return std::ranges::any_of(*attributes, [&](auto const& entry) { return entry.first == key; });
    }

    /// Read one nullable attribute value.
    /// @param key Case-sensitive attribute name.
    /// @return Original String value or absent for a missing/null map.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    std::optional<std::string> getAttribute(std::string const& key) const {
        auto const& attributes = value().attributes;
        if (!attributes) return std::nullopt;
        for (auto const& entry : *attributes) if (entry.first == key) return entry.second;
        return std::nullopt;
    }

    /// Copy the ordered map rather than exposing token storage.
    /// @return Nullable independent attribute-map copy in XML insertion order.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    std::optional<XmlAttributes> getAttributes() const { return value().attributes; }

    /// Update a token attribute without moving an existing key's insertion position.
    /// @param key Exact attribute name.
    /// @param newValue Replacement attribute value.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    void setAttribute(std::string key, std::string newValue) {
        auto& attributes = value().attributes.value();
        for (auto& entry : attributes) {
            if (entry.first == key) { entry.second = std::move(newValue); return; }
        }
        attributes.emplace_back(std::move(key), std::move(newValue));
    }

    /// Read nesting level. @return Zero-based token nesting level.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    std::int32_t getLevel() const { return value().level; }
    /// Read qualified element name. @return Original name without case normalization.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    std::string getName() const { return value().name; }
    /// Read nullable accumulated content text. @return Source token text.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    std::optional<std::string> getText() const { return value().text; }
    /// Test a content-only token. @return True when neither start nor end is set.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    bool isContent() const { return !value().start && !value().end; }
    /// Test end marker. @return Original token end flag.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    bool isEnd() const { return value().end; }
    /// Test start marker. @return Original token start flag.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    bool isStart() const { return value().start; }

    /// Render the original diagnostic token representation.
    /// @return Name/level/attributes/text followed by line and column.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    std::string toString() const {
        std::string sb;
        if (isContent()) sb += diagnosticText(value().text);
        else if (isStart()) {
            sb += '<' + getName() + '(' + std::to_string(getLevel()) + ')';
            if (value().attributes) for (auto const& attribute : *value().attributes)
                sb += ' ' + attribute.first + "=\"" + attribute.second + '"';
            sb += '>';
        }
        else if (isEnd()) {
            sb += diagnosticText(value().text) + "</" + getName() + '(' + std::to_string(getLevel()) + ")>";
        }
        return sb + " @(" + std::to_string(getLineNumber()) + ':' + std::to_string(getColumnNumber()) + ')';
    }

    /// Preserve the source split helper, including its normally unreachable double-flag branch.
    /// @param element Token to split when both markers are present.
    /// @return Original token or separate start/end tokens.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    static std::vector<XmlElementImpl> splitEmptyElement(XmlElementImpl const& element) {
        if (element.isStart() && element.isEnd()) {
            return {XmlElementImpl(true, false, element.getName(), element.getLevel(), element.getAttributes(),
                        std::nullopt, element.getColumnNumber(), element.getLineNumber()),
                    XmlElementImpl(false, true, element.getName(), element.getLevel(), std::nullopt, "",
                        element.getColumnNumber(), element.getLineNumber())};
        }
        return {element};
    }

    /// Test start marker and exact qualified name together.
    /// @param name Expected name.
    /// @return True only for a matching start token.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/xml/XmlElementImpl.java
    bool isStart(std::string const& name) const { return isStart() && getName() == name; }
};
/// Value-handle mapping of the Java XmlElement interface; copies retain object identity.
using XmlElement = XmlElementImpl;
}
