// Module purpose: This module records user-authored namespace path changes as sparse project events. It keeps imported
// entity snapshots intact while allowing storage projections to apply namespace edits consistently on read.
export module recode.core.events.namespace_path;

import recode.core.diagnostics;
import recode.core.events.event;
import recode.core.identifiers;
import std;

export namespace recode::core::events {

inline constexpr std::uint32_t namespace_created_event_schema_version{1U};
inline constexpr std::uint32_t namespace_renamed_event_schema_version{1U};

/// Validates a complete stable-ID namespace creation event.
[[nodiscard]] inline bool has_supported_namespace_created_fields_v1(
    const std::map<std::string, std::string>& fields) {
    return fields.size() == 2U && fields.contains("namespace_id") && fields.contains("path") &&
           !fields.at("namespace_id").empty() && !fields.at("path").empty() &&
           fields.at("namespace_id").size() <= 256U && fields.at("path").size() <= 4096U;
}

/// Creates a durable namespace node. The stable identity is allocated once and never derived from later names.
[[nodiscard]] inline EventDraft namespace_created(const ProjectId& project, NamespaceId namespace_id,
                                                  std::string path, const CorrelationId& correlation) {
    const auto id = namespace_id.value();
    const auto payload = encode_fields({{"namespace_id", id}, {"path", path}});
    return EventDraft{project, "namespace", id, "NamespaceCreated", namespace_created_event_schema_version,
                      correlation, std::nullopt, "user", "namespace-create-" + correlation.value(), payload};
}

/// Validates a stable-ID namespace rename whose full current path is checked by the projection.
[[nodiscard]] inline bool has_supported_namespace_renamed_fields_v1(
    const std::map<std::string, std::string>& fields) {
    return fields.size() == 3U && fields.contains("namespace_id") && fields.contains("current_path") &&
           fields.contains("new_path") && !fields.at("namespace_id").empty() &&
           !fields.at("current_path").empty() && !fields.at("new_path").empty() &&
           fields.at("namespace_id").size() <= 256U && fields.at("current_path").size() <= 4096U &&
           fields.at("new_path").size() <= 4096U && fields.at("current_path") != fields.at("new_path");
}

/// Creates an event that renames one stable namespace identity and any of its nested namespace paths.
[[nodiscard]] inline EventDraft namespace_renamed(const ProjectId& project, NamespaceId namespace_id,
                                                  std::string current_path, std::string new_path,
                                                  const CorrelationId& correlation) {
    const auto id = namespace_id.value();
    const auto payload = encode_fields({{"current_path", current_path}, {"namespace_id", id},
                                        {"new_path", new_path}});
    return EventDraft{project, "namespace", id, "NamespaceRenamed", namespace_renamed_event_schema_version,
                      correlation, std::nullopt, "user", "namespace-rename-" + correlation.value(), payload};
}

} // namespace recode::core::events
