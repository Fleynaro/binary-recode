// Module purpose: This module creates typed, replayable event payloads for project lifecycle and binary identity
// changes. Keeping the event schema in core allows durable history to rebuild projections without calling feature
// services.
export module recode.core.events.project;

import std;
import recode.core.binary;
import recode.core.events.event;
import recode.core.identifiers;

export namespace recode::core::events {

/// Creates the immutable project creation event.
/// @param project Project identity that scopes this operation.
/// @param correlation Correlation identity used to associate this request with its result.
[[nodiscard]] inline EventDraft project_created(const ProjectId& project, const CorrelationId& correlation) {
    return EventDraft{
        project,     "project",    project.value(), "ProjectCreated",  1,
        correlation, std::nullopt, "runtime",       "project-created", encode_fields({{"project", project.value()}})};
}

/// Creates an input-manifest update event with reproducibility metadata.
/// @param project Project identity that scopes this operation.
/// @param artifact Binary artifact to load into the project.
/// @param correlation Correlation identity used to associate this request with its result.
[[nodiscard]] inline EventDraft project_inputs_changed(const ProjectId& project, const BinaryArtifact& artifact,
                                                       const CorrelationId& correlation) {
    return EventDraft{project,
                      "project",
                      project.value(),
                      "ProjectInputsChanged",
                      1,
                      correlation,
                      std::nullopt,
                      "pe_loader",
                      "inputs-" + artifact.sha256,
                      encode_fields({{"artifact", artifact.id.value()},
                                     {"name", artifact.display_name},
                                     {"format", artifact.format},
                                     {"locator", artifact.locator},
                                     {"sha256", artifact.sha256},
                                     {"size", std::to_string(artifact.byte_size)}})};
}

} // namespace recode::core::events
