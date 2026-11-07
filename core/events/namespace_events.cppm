// Module purpose: This module records user-authored namespace path changes as sparse project events. It keeps imported
// entity snapshots intact while allowing storage projections to apply namespace edits consistently on read.
export module recode.core.events.namespace_path;

import recode.core.diagnostics;
import recode.core.events.event;
import recode.core.identifiers;
import std;

export namespace recode::core::events {

inline constexpr std::uint32_t namespace_path_event_schema_version{1U};

/// Validates the exact payload fields for a user namespace-path rename.
[[nodiscard]] inline bool has_supported_namespace_path_event_fields_v1(
    const std::map<std::string, std::string>& fields) {
    return fields.size() == 3U && fields.contains("original_path") && fields.contains("current_path") &&
           fields.contains("new_path") && !fields.at("original_path").empty() &&
           !fields.at("current_path").empty() && !fields.at("new_path").empty() &&
           fields.at("original_path").size() <= 4096U && fields.at("current_path").size() <= 4096U &&
           fields.at("new_path").size() <= 4096U && fields.at("current_path") != fields.at("new_path");
}

/// Creates an event that renames a namespace and all of its descendants.
[[nodiscard]] inline EventDraft namespace_path_renamed(const ProjectId& project, std::string original_path,
                                                       std::string current_path, std::string new_path,
                                                       const CorrelationId& correlation) {
    const auto payload = encode_fields({{"current_path", current_path},
                                        {"new_path", new_path},
                                        {"original_path", original_path}});
    return EventDraft{project, "namespace_path", original_path, "NamespacePathRenamed",
                      namespace_path_event_schema_version, correlation, std::nullopt, "user",
                      "namespace-path-rename-" + correlation.value(), payload};
}

} // namespace recode::core::events
