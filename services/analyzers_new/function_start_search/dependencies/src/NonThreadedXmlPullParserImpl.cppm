/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve the nonthreaded XML queue and content-handler state
// used by Ghidra pattern files. vcpkg pugixml supplies the native XML tokenizer;
// queue levels, ordered attributes, text-buffer reset and pull operations follow
// the original. SAX validation/DTD/deprecated case folding are explicit platform
// limitations and are rejected rather than silently accepted with other semantics.
module;
#include <pugixml.hpp>
export module analyzers_new.NonThreadedXmlPullParserImpl;
import std;
export import analyzers_new.AbstractXmlPullParser;
import analyzers_new.InputStream;
import analyzers_new.ResourceFile;
import analyzers_new.JavaCharacter;

export namespace ghidra::xml {
/// Source nonthreaded pull parser with buffered native XML transport.
/// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
class NonThreadedXmlPullParserImpl : public AbstractXmlPullParser {
    /// Original queue retains token objects in source event order.
    std::deque<XmlElement> queue;
    /// Original processing-instruction target/attribute map; lookup order is unobservable.
    std::map<std::string, std::map<std::string, std::string>> processingInstructions;
    /// Original input name used in parse and constraint diagnostics.
    std::string name;

    /// Uppercase source metadata without an unverified locale approximation.
    /// @param text Original processing-instruction string.
    /// @return ASCII uppercased value; non-ASCII requires the original Java locale dependency.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java (String.toUpperCase)
    static std::string upper(std::string text) {
        for (auto& c : text) {
            if (static_cast<unsigned char>(c) >= 0x80) throw std::runtime_error("XML Java locale uppercase dependency is pending");
            if (c >= 'a' && c <= 'z') c = static_cast<char>(c - ('a' - 'A'));
        }
        return text;
    }

    /// Source content-handler state translated independently from the XML tokenizer.
    class DefaultContentHandlerWrapper {
        /// Owned parser receiving event tokens.
        NonThreadedXmlPullParserImpl& owner;
        /// Original text accumulator, cleared at every start/end event.
        std::string textBuf;
        /// Original level starts at -1 before the root starts.
        std::int32_t level = -1;
    public:
        /// Bind the source outer parser reference explicitly.
        /// @param owner Parser receiving queued tokens.
        /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
        explicit DefaultContentHandlerWrapper(NonThreadedXmlPullParserImpl& owner) : owner(owner) {}
        /// Append one XML character event without trimming whitespace.
        /// @param text Decoded text/CDATA characters.
        /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
        void characters(std::string_view text) { textBuf.append(text); }
        /// Preserve the original processing-instruction whitespace tokenization.
        /// @param target Processing-instruction target.
        /// @param data Raw instruction data.
        /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
        void processingInstruction(std::string target, std::string const& data) {
            target = upper(std::move(target));
            auto& map = owner.processingInstructions[target];
            std::size_t start = 0;
            while (start < data.size()) {
                start = data.find_first_not_of(" \t\n\r\f", start);
                if (start == std::string::npos) break;
                auto end = data.find_first_of(" \t\n\r\f", start);
                if (end == std::string::npos) end = data.size();
                parseAttributeValue(map, data.substr(start, end - start));
                start = end;
            }
        }
        /// Parse one source processing-instruction attribute/value token.
        /// @param map Original target's attribute map.
        /// @param attrValuePair Whitespace-delimited token.
        /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
        void parseAttributeValue(std::map<std::string, std::string>& map, std::string const& attrValuePair) {
            auto ix = attrValuePair.find('=');
            if (ix == std::string::npos || ix < 1 || ix == attrValuePair.size() - 1) return;
            auto attr = attrValuePair.substr(0, ix);
            auto value = attrValuePair.substr(ix + 1);
            if (value.starts_with('"') && value.ends_with('"')) value = value.substr(1, value.size() - 2);
            map[upper(attr)] = upper(value);
        }
        /// Queue a source start event and clear inter-element text accumulated before it.
        /// @param qName Original element name.
        /// @param attributes Original XML attribute insertion order.
        /// @param column Locator column.
        /// @param line Locator line.
        /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
        void startElement(std::string const& qName, XmlAttributes attributes, std::int32_t column, std::int32_t line) {
            ++level;
            textBuf.clear();
            owner.queue.emplace_back(true, false, qName, level, std::move(attributes), std::nullopt, column, line);
        }
        /// Queue the source end event, then reset text and decrement depth.
        /// @param qName Original element name.
        /// @param column Locator column.
        /// @param line Locator line.
        /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
        void endElement(std::string const& qName, std::int32_t column, std::int32_t line) {
            owner.queue.emplace_back(false, true, qName, level, std::nullopt, textBuf, column, line);
            textBuf.clear();
            --level;
        }
    };

    /// Native XML tokenization seam feeding the original content-handler state.
    /// @param input Complete UTF-8 document bytes.
    /// @param validate Original validation flag, rejected until SAX validation is ported.
    /// @param deprecatedCase Original deprecated noncompliant uppercase mode, rejected pending locale parity.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java (fillQueue SAX transport)
    void fillQueue(std::string const& input, bool validate, bool deprecatedCase);

    /// Read all source stream bytes before SAX-style queue construction.
    /// @param input Borrowed stream; caller retains close/lifetime ownership.
    /// @return Complete byte sequence as native UTF-8 String.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java (InputStream constructor)
    static std::string readAll(java::io::InputStream& input) {
        std::string result;
        std::array<std::int8_t, 4096> buffer{};
        while (true) {
            auto count = input.read(buffer);
            if (count < 0) break;
            if (count == 0) continue;
            result.append(reinterpret_cast<char const*>(buffer.data()), static_cast<std::size_t>(count));
        }
        return result;
    }
public:
    // No derived start overload hides the base overloads; avoid a redundant
    // imported-base using declaration that triggers MSVC 14.51 IFC serialization.
    /// Parse an original String input without validation.
    /// @param input XML document text.
    /// @param inputName Source identity.
    /// @param validate Original validation switch.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
    NonThreadedXmlPullParserImpl(std::string const& input, std::string inputName, bool validate = false)
        : name(std::move(inputName)) { fillQueue(input, validate, false); }
    /// Parse an original resource stream synchronously, preserving caller ownership.
    /// @param input XML input stream. @param inputName Source identity. @param validate Original validation flag.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
    NonThreadedXmlPullParserImpl(java::io::InputStream& input, std::string inputName, bool validate = false)
        : name(std::move(inputName)) { fillQueue(readAll(input), validate, false); }
    /// Parse an unpacked resource with automatic input-stream lifetime.
    /// @param file Resource to open. @param validate Original validation flag.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
    explicit NonThreadedXmlPullParserImpl(generic::jar::ResourceFile const& file, bool validate = false) : name(file.getName()) {
        auto input = file.getInputStream();
        fillQueue(readAll(*input), validate, false);
    }
    /// Preserve the original nonthreaded disposal policy.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
    void dispose() override {}
    /// Read original input name. @return Source identity string.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
    std::string getName() const override { return name; }
    /// Look up original uppercase PI map keys.
    /// @param piName Processing-instruction target. @param attribute Attribute name.
    /// @return Nullable value with original uppercase normalization.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
    std::optional<std::string> getProcessingInstruction(std::string piName, std::string attribute) const override {
        auto map = processingInstructions.find(upper(std::move(piName)));
        if (map == processingInstructions.end()) return std::nullopt;
        auto value = map->second.find(upper(std::move(attribute)));
        return value == map->second.end() ? std::nullopt : std::optional<std::string>(value->second);
    }
    /// Test original buffered queue availability. @return True when a token remains.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
    bool hasNext() const override { return !queue.empty(); }
    /// Read source content-token policy. @return False.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
    bool isPullingContent() const override { return false; }
    /// Remove original next token. @return Null at EOF.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
    XmlElement next() override { if (!hasNext()) return {}; auto element = queue.front(); queue.pop_front(); return element; }
    /// Peek original queue head. @return Null at EOF.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
    XmlElement peek() const override { return hasNext() ? queue.front() : XmlElement{}; }
    /// Preserve the source rejection of injected content mode.
    /// @param pullingContent Requested mode; false is an original no-op.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java
    void setPullingContent(bool pullingContent) override { if (pullingContent) throw std::runtime_error("this impl can't inject content"); }
};
}

module :private;

namespace ghidra::xml {
/// Preserve the original SAX event order while keeping native parser details out
/// of the exported module interface that imports this implementation class.
/// @param input Complete UTF-8 document bytes.
/// @param validate Original validation flag, rejected until SAX validation is ported.
/// @param deprecatedCase Original deprecated noncompliant uppercase mode, rejected pending locale parity.
/// Original: Ghidra/Framework/Generic/src/main/java/ghidra/xml/NonThreadedXmlPullParserImpl.java (fillQueue SAX transport)
void NonThreadedXmlPullParserImpl::fillQueue(std::string const& input, bool validate, bool deprecatedCase) {
    if (validate) throw std::runtime_error("XML SAX validation dependency is pending");
    if (deprecatedCase) throw std::runtime_error("Deprecated noncompliant XML uppercase mode is pending");
    if (input.find("<!DOCTYPE") != std::string::npos) throw std::runtime_error("XML DTD/SAX resource dependency is pending");
    pugi::xml_document document;
    auto result = document.load_buffer(input.data(), input.size(), pugi::parse_default | pugi::parse_ws_pcdata |
        pugi::parse_pi | pugi::parse_comments, pugi::encoding_utf8);
    if (!result) throw std::runtime_error("XML parse error in " + name + ": " + result.description());
    DefaultContentHandlerWrapper handler(*this);
    // SAX reports the position after the closing tag delimiter. A separate
    // lexical walk records those offsets because pugixml exposes start-name
    // offsets only; quoted '>' characters must not terminate a tag.
    struct TagLocation {
        /// Whether this is an element start rather than end.
        bool start;
        /// Qualified element name, checked against the platform parser's event.
        std::string name;
        /// Byte offset immediately after the source tag delimiter.
        std::size_t endOffset;
    };
    std::vector<TagLocation> locations;
    for (std::size_t position = 0; (position = input.find('<', position)) != std::string::npos;) {
        if (input.compare(position, 4, "<!--") == 0) {
            auto end = input.find("-->", position + 4);
            if (end == std::string::npos) throw std::runtime_error("Unterminated XML comment");
            position = end + 3;
            continue;
        }
        if (input.compare(position, 9, "<![CDATA[") == 0) {
            auto end = input.find("]]>", position + 9);
            if (end == std::string::npos) throw std::runtime_error("Unterminated XML CDATA");
            position = end + 3;
            continue;
        }
        if (input.compare(position, 2, "<?") == 0) {
            auto end = input.find("?>", position + 2);
            if (end == std::string::npos) throw std::runtime_error("Unterminated XML processing instruction");
            position = end + 2;
            continue;
        }
        auto cursor = position + 1;
        auto startTag = input.at(cursor) != '/';
        if (!startTag) ++cursor;
        auto nameStart = cursor;
        while (cursor < input.size() && input[cursor] != '>' && input[cursor] != '/' &&
            input[cursor] != ' ' && input[cursor] != '\t' && input[cursor] != '\r' && input[cursor] != '\n') ++cursor;
        auto tagName = input.substr(nameStart, cursor - nameStart);
        char quote = 0;
        for (; cursor < input.size(); ++cursor) {
            auto c = input[cursor];
            if (quote) { if (c == quote) quote = 0; }
            else if (c == '\'' || c == '"') quote = c;
            else if (c == '>') break;
        }
        if (cursor == input.size()) throw std::runtime_error("Unterminated XML tag");
        locations.push_back({startTag, tagName, cursor + 1});
        auto prior = cursor;
        while (prior > position && (input[prior - 1] == ' ' || input[prior - 1] == '\t' || input[prior - 1] == '\r' || input[prior - 1] == '\n')) --prior;
        if (startTag && prior > position && input[prior - 1] == '/') locations.push_back({false, tagName, cursor + 1});
        position = cursor + 1;
    }
    auto locator = [&](std::size_t offset) {
        offset = std::min(offset, input.size());
        auto prefix = java::lang::Character::utf16(std::string_view(input).substr(0, offset));
        std::int32_t line = 1;
        std::int32_t column = 1;
        for (std::size_t i = 0; i < prefix.size(); ++i) {
            auto c = prefix[i];
            if (c == u'\r') {
                ++line;
                column = 1;
                if (i + 1 < prefix.size() && prefix[i + 1] == u'\n') ++i;
            }
            else if (c == u'\n') { ++line; column = 1; }
            else ++column;
        }
        return std::pair{column, line};
    };
    std::size_t locationIndex = 0;
    auto eventLocation = [&](bool start, std::string_view expectedName) {
        if (locationIndex == locations.size()) throw std::runtime_error("Missing XML source event location");
        auto const& location = locations[locationIndex++];
        if (location.start != start || location.name != expectedName) throw std::runtime_error("XML platform/source event sequence mismatch");
        return locator(location.endOffset);
    };
    // Generic self-recursion preserves depth-first SAX callback order without
    // materializing a std::function wrapper for the parser's local traversal.
    auto visit = [&](auto&& self, pugi::xml_node node) -> void {
        switch (node.type()) {
        case pugi::node_element: {
            XmlAttributes attributes;
            for (auto attribute : node.attributes()) attributes.emplace_back(attribute.name(), attribute.value());
            auto [column, line] = eventLocation(true, node.name());
            handler.startElement(node.name(), std::move(attributes), column, line);
            for (auto child : node.children()) self(self, child);
            auto [endColumn, endLine] = eventLocation(false, node.name());
            handler.endElement(node.name(), endColumn, endLine);
            break;
        }
        case pugi::node_pcdata:
        case pugi::node_cdata: handler.characters(node.value()); break;
        case pugi::node_pi: handler.processingInstruction(node.name(), node.value()); break;
        default: break; // SAX ignores comments/declarations for this content handler.
        }
    };
    for (auto node : document.children()) visit(visit, node);
}
}
