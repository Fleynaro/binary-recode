/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: carry analyzer option help metadata without importing Ghidra's
// GUI framework. Topic/anchor construction and ID selection follow the original.
// GUI resource resolution and non-ASCII Character classification remain explicit
// pending dependencies; neither is silently approximated as a successful result.
export module analyzers_new.HelpLocation;
import std;

export namespace ghidra::util {
/// Analyzer option help descriptor; owns metadata, with GUI URL behavior explicitly pending.
class HelpLocation {
    /// Original generated help identifier, nullable for an explicit topic filename.
    std::optional<std::string> id;
    /// Original topic, retaining punctuation until ID/resource processing.
    std::string topic;
    /// Sanitized anchor, including a distinct null value.
    std::optional<std::string> anchor;
    /// Optional origin supplied by the caller; the distribution profile has no inception capture.
    std::optional<std::string> inceptionInformation;

    /// Sanitize the source's ASCII metadata without locale-dependent classification.
    /// @param str Nullable text. @param allowFilePath Whether dots and slashes are preserved.
    /// @return Sanitized text; non-ASCII input fails until the Java Character table is transferred.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/util/HelpLocation.java
    static std::optional<std::string> fixString(std::optional<std::string> str, bool allowFilePath) {
        if (!str) return str;
        for (auto& value : *str) {
            const auto character = static_cast<unsigned char>(value);
            if (character >= 0x80) throw std::runtime_error("HelpLocation Unicode Character dependency is pending");
            if (allowFilePath && (character == '.' || character == '/')) continue;
            if (!((character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                    (character >= '0' && character <= '9'))) value = '_';
        }
        return str;
    }
    /// Preserve original topic-versus-file and anchor ID rules. @param localTopic Original topic.
    /// @param localAnchor Sanitized nullable anchor. @return Nullable original help ID.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/util/HelpLocation.java
    static std::optional<std::string> buildId(const std::string& localTopic, std::optional<std::string> localAnchor) {
        if (localTopic.find(".htm") != std::string::npos) return std::nullopt;
        if (!localAnchor) return localTopic;
        const auto index = localAnchor->find(".htm");
        if (index != std::string::npos) localAnchor->resize(index);
        return *fixString(localTopic, false) + '_' + *localAnchor;
    }
public:
    /// Original cross-module topic prefix; never a hard-coded local installation path.
    static constexpr std::string_view HELP_TOPICS = "help/topics/";
    /// Original shared help resource prefix.
    static constexpr std::string_view HELP_SHARED = "help/shared/";
    /// Construct distribution-profile metadata. @param topic Nullable topic; null selects UnknownTopic.
    /// @param anchor Nullable anchor sanitized by the original character rule for supported ASCII inputs.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/util/HelpLocation.java
    HelpLocation(std::optional<std::string> topic, std::optional<std::string> anchor)
        : HelpLocation(std::move(topic), std::move(anchor), std::nullopt) {}
    /// Preserve caller-provided origin metadata. @param topic Nullable original topic.
    /// @param anchor Nullable original anchor. @param inceptionInformation Nullable caller-origin diagnostic.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/util/HelpLocation.java
    HelpLocation(std::optional<std::string> topic, std::optional<std::string> anchor,
            std::optional<std::string> inceptionInformation)
        : topic(topic.value_or("UnknownTopic")), anchor(fixString(std::move(anchor), false)),
          inceptionInformation(std::move(inceptionInformation)) { id = buildId(this->topic, this->anchor); }
    /// @return Null for an explicit filename topic; otherwise the original generated help ID.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/util/HelpLocation.java
    std::optional<std::string> getHelpId() const { return id; }
    /// @return Original topic, with null normalized to UnknownTopic by construction.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/util/HelpLocation.java
    std::string getTopic() const { return topic; }
    /// @return Sanitized nullable anchor.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/util/HelpLocation.java
    std::optional<std::string> getAnchor() const { return anchor; }
    /// @return Caller-provided origin or null in the supported distribution profile.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/util/HelpLocation.java
    std::optional<std::string> getInceptionInformation() const { return inceptionInformation; }
    /// Refuse to fabricate a missing GUI resource result. @return No value until resource resolution is ported.
    /// @throws runtime_error Always: GUI URL resolution is not part of the transferred metadata subset.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/util/HelpLocation.java
    std::optional<std::string> getHelpURL() const { throw std::runtime_error("HelpLocation GUI resource resolution is pending"); }
};
}
