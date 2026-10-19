/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: retain the analyzer message accumulator independently of the
// event store. Message count, clipping, blank filtering and status are separate
// state, as in the original importer log. Native exception stack formatting is
// a documented language boundary rather than fabricated Java stack frames.
export module analyzers_new.MessageLog;
import std;
import recode.observability.telemetry;

export namespace ghidra::app::util::importer {
/// Owns up to 500 nonblank messages while counting every accepted append, plus independent nullable status.
class MessageLog {
    /// Original maximum number of retained message strings.
    static constexpr std::int32_t MAX_COUNT = 500;
    /// Retained messages in append order; clipping never discards earlier entries.
    std::vector<std::string> messages;
    /// Original instance limit; there is no public setter in this source revision.
    std::int32_t maxSize = MAX_COUNT;
    /// Running Java int count, including clipped messages.
    std::int32_t count = 0;
    /// Null remains distinct from the initially empty status.
    std::optional<std::string> statusMsg = std::string{};

    /// Match Character.isWhitespace for every code point that can satisfy StringUtils.isBlank.
    /// @param value UTF-8 nullable Java text; supplementary code points are never Java whitespace.
    /// @return True for null, empty, or exclusively Java whitespace; malformed UTF-8 is nonblank.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java (StringUtils.isBlank)
    static bool isBlank(const std::optional<std::string>& value) {
        if (!value) return true;
        for (std::size_t index = 0; index < value->size();) {
            const auto first = static_cast<unsigned char>((*value)[index++]);
            std::uint32_t point = first;
            unsigned continuation = 0;
            if ((first & 0xe0) == 0xc0) { point &= 0x1f; continuation = 1; }
            else if ((first & 0xf0) == 0xe0) { point &= 0x0f; continuation = 2; }
            else if ((first & 0xf8) == 0xf0) { point &= 7; continuation = 3; }
            else if (first >= 0x80) return false;
            while (continuation-- > 0) {
                if (index >= value->size()) return false;
                const auto next = static_cast<unsigned char>((*value)[index++]);
                if ((next & 0xc0) != 0x80) return false;
                point = (point << 6) | (next & 0x3f);
            }
            // Java excludes nonbreaking spaces U+00A0, U+2007, and U+202F.
            const bool whitespace = (point >= 9 && point <= 13) || (point >= 0x1c && point <= 0x20) ||
                point == 0x1680 || (point >= 0x2000 && point <= 0x2006) || (point >= 0x2008 && point <= 0x200a) ||
                point == 0x2028 || point == 0x2029 || point == 0x205f || point == 0x3000;
            if (!whitespace) return false;
        }
        return true;
    }

    /// Build the exact original clipping preamble and message/newline order.
    /// @return Complete retained log, including a trailing newline per retained message.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java
    std::string toStringWithWarning() const {
        std::string output;
        if (count > maxSize) {
            output += "There were too many messages to display.\n";
            output += std::to_string(count - maxSize) + " messages have been truncated.\n\n";
        }
        for (const auto& message : messages) output += message + '\n';
        return output;
    }

    /// Filter blanks, increment with Java wrapping, then retain only the first maxSize entries.
    /// @param msg Nullable message; null/blank does not increment the count.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java
    void add(std::optional<std::string> msg) {
        if (isBlank(msg)) return;
        const auto previous = count;
        count = std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(count) + 1);
        if (previous < maxSize) messages.push_back(std::move(*msg));
    }

public:
    /// Copy retained messages without copying the source count or status. @param log Source log.
    /// @throws logic_error When copying a nonclipped log into itself structurally changes its iterator.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java
    void copyFrom(const MessageLog& log) {
        if (&log == this) {
            const auto originalSize = messages.size();
            for (std::size_t index = 0; index < originalSize; ++index) {
                add(messages[index]);
                if (messages.size() != originalSize) throw std::logic_error("ConcurrentModificationException");
            }
            return;
        }
        for (const auto& message : log.messages) add(message);
    }
    /// Append a raw nullable message. @param message Original text, not reformatted.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java
    void appendMsg(std::optional<std::string> message) { add(std::move(message)); }
    /// Prefix only a nonnull originator. @param originator Optional source label. @param message Nullable text.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java
    void appendMsg(std::optional<std::string> originator, std::optional<std::string> message) {
        if (!originator) add(std::move(message));
        else add(*originator + "> " + message.value_or("null"));
    }
    /// Add original line formatting. @param lineNum Source line number. @param message Nullable message.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java
    void appendMsg(std::int32_t lineNum, std::optional<std::string> message) {
        add("Line #" + std::to_string(lineNum) + " - " + message.value_or("null"));
    }
    /// Append an already rendered native Throwable representation. @param renderedStackTrace Full text with native frames.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java
    void appendException(std::string renderedStackTrace) { add(std::move(renderedStackTrace)); }
    /// Render a native exception without inventing Java stack metadata. @param error Native diagnostic object.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java
    void appendException(const std::exception& error) { add(std::string(error.what()) + '\n'); }
    /// Preserve the deprecated alias. @param originator Optional source label. @param message Nullable message.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java
    void error(std::optional<std::string> originator, std::optional<std::string> message) {
        appendMsg(std::move(originator), std::move(message));
    }
    /// @return Whether the running Java count is positive, including clipped messages.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java
    bool hasMessages() const { return count > 0; }
    /// Clear only messages and count; preserve the independent status exactly as in Java.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java
    void clear() { messages = {}; count = 0; }
    /// Store independent status. @param status Nullable Java status message.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java
    void setStatus(std::optional<std::string> status) { statusMsg = std::move(status); }
    /// Reset status to the empty string, not Java null.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java
    void clearStatus() { statusMsg = std::string{}; }
    /// @return Nullable status without a fallback or transformation.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java
    std::optional<std::string> getStatus() const { return statusMsg; }
    /// @return Clipping warning followed by retained message text.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java
    std::string toString() const { return toStringWithWarning(); }
    /// Emit the original header/newline/body through the shared native logger.
    /// @param owner Original owning-class label retained as structured metadata.
    /// @param messageHeader Nullable header; blank uses the original "Log Messages" fallback.
    /// Original: Ghidra/Framework/Generic/src/main/java/ghidra/app/util/importer/MessageLog.java
    void write(std::string_view owner, std::optional<std::string> messageHeader) const {
        using namespace recode::observability::telemetry;
        const auto header = isBlank(messageHeader) ? std::string("Log Messages") : *messageHeader;
        const std::array<Field, 1> fields{{{"recode.log.owner", std::string(owner)}}};
        recode::observability::telemetry::log(Severity::info, "analyzer", header + '\n' + toStringWithWarning(), fields);
    }
};
}
