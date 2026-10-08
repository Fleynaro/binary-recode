# Event History Description Requirements

When adding a new event kind or changing an existing event's payload or project-state effect, update the event-history presenter in [`sqlite_projection_store.cppm`](sqlite_projection_store.cppm) so the event has a clear, human-readable description of what it changed.

Descriptions should use specific facts supported by the event payload and, where needed, sequence-bounded historical context. Do not rely on the project's latest materialized state when describing an older event, expose opaque identifiers as user-facing meaning, or claim effects that the event does not establish. Keep cautious fallback wording for unsupported schemas and unknown event kinds.

Add or update focused tests that verify the description for the changed event, including replay or prior-state behavior when relevant. Keep event payload decoding and inspector fields aligned with the event schema.
