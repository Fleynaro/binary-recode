// Module purpose: This module creates typed, replayable event payloads for project lifecycle and binary identity
// changes. Keeping the event schema in core allows durable history to rebuild projections without calling feature
// services.
export module recode.core.events.project;

import std;
import recode.core.binary;
import recode.core.events.event;
import recode.core.events.schema_registry;
import recode.core.digest;
import recode.core.identifiers;

export namespace recode::core::events {

/// Active event schema for ProjectCreated payloads.
inline constexpr std::uint32_t project_created_event_schema_version{event_schema_versions::project_created};
/// Active event schema for ProjectInputsChanged payloads.
inline constexpr std::uint32_t project_inputs_event_schema_version{event_schema_versions::project_inputs_changed};

/// Creates the immutable project creation event.
/// @param project Project identity that scopes this operation.
/// @param correlation Correlation identity used to associate this request with its result.
[[nodiscard]] inline EventDraft project_created(const ProjectId& project, const CorrelationId& correlation) {
    return EventDraft{
        project,     "project",    project.value(), "ProjectCreated",  project_created_event_schema_version,
        correlation, std::nullopt, "runtime",       "project-created", encode_fields({{"project", project.value()}})};
}

/// Creates an input-manifest update event with reproducibility metadata.
/// @param project Project identity that scopes this operation.
/// @param artifact Binary artifact to load into the project.
/// @param correlation Correlation identity used to associate this request with its result.
[[nodiscard]] inline EventDraft project_inputs_changed(const ProjectId& project, const BinaryArtifact& artifact,
                                                       const CorrelationId& correlation) {
    auto payload = encode_fields({{"artifact", artifact.id.value()},
                                  {"name", artifact.display_name},
                                  {"format", artifact.format},
                                  {"locator", artifact.locator},
                                  {"sha256", artifact.sha256},
                                  {"size", std::to_string(artifact.byte_size)}});
    // The event contains reproducibility metadata as well as the binary digest. A path/name change is a distinct
    // input-manifest update even when the PE bytes are identical, so idempotency must cover the complete payload.
    const auto idempotency_key = "inputs-v2-" + sha256_digest_hex(payload);
    return EventDraft{project,
                      "project",
                      project.value(),
                      "ProjectInputsChanged",
                      project_inputs_event_schema_version,
                      correlation,
                      std::nullopt,
                      "pe_loader",
                      idempotency_key,
                      std::move(payload)};
}

} // namespace recode::core::events
