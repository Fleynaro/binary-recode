// Module purpose: This module defines event drafts, committed envelopes, batches, deterministic fields, and checksums
// that make project changes durable and replayable.
export module recode.core.events.event;

import std;
import recode.core.identifiers;

export namespace recode::core::events {

/// Describes how one state-event partition is updated.
enum class StateOperation : std::uint8_t { upsert, replace_scope, remove, invalidate };

/// Identifies immutable event payload bytes retained outside the event frame by content digest.
struct RetainedPayloadRef final {
    /// Lowercase hexadecimal SHA-256 digest that names the immutable payload file.
    std::string sha256;
    /// Exact number of bytes that the digest covers.
    std::uint64_t byte_length{};

    /// Compares two retained-payload references including their integrity length guard.
    /// @param left First digest and byte-length identity.
    /// @param right Second digest and byte-length identity.
    /// @return True when both references identify the same immutable bytes.
    friend bool operator==(const RetainedPayloadRef&, const RetainedPayloadRef&) = default;
};

/// Carries common provenance and idempotency metadata for state changes.
struct StateChangeHeader {
    /// Analysis or project scope covered by this value.
    std::string scope;
    /// Service identity that generated the event or resource.
    std::string producer;
    /// Precedence assigned to the source of this state change.
    std::int32_t source_priority{};
    /// Stable identity of the analysis run.
    std::optional<AnalysisRunId> analysis_run_id;
    /// Generation recorded for this state change header.
    std::uint64_t generation{};
    /// Stable key used to recognize an already-applied event.
    std::string idempotency_key;
    /// Shared state used to report and cancel the operation.
    StateOperation operation{StateOperation::upsert};
};

/// Represents a pre-append event created by a command or service.
struct EventDraft {
    /// Project identity that scopes this value or operation.
    ProjectId project;
    /// Kind of aggregate whose state the event changes.
    std::string aggregate_kind;
    /// Identity of the aggregate whose state the event changes.
    std::string aggregate_id;
    /// Stable event kind associated with the mutation.
    std::string event_type;
    /// Schema version recorded for this event draft.
    std::uint32_t schema_version{1};
    /// Correlation identity used to connect the request and its outcome.
    CorrelationId correlation;
    /// Identity of the command or event that caused this request.
    std::optional<CausationId> causation;
    /// Service identity recorded as the producer of the mutation.
    std::string source_service;
    /// Stable key used to recognize an already-applied event.
    std::string idempotency_key;
    /// Serialized event data needed to rebuild projected state.
    std::string payload;
};

/// Represents a committed event with store-assigned identity and ordering.
struct EventEnvelope {
    /// Stable identity of the committed event.
    EventId event_id;
    /// Monotonic sequence number assigned when the event was committed.
    std::uint64_t global_sequence{};
    /// Project identity that scopes this value or operation.
    ProjectId project;
    /// Kind of aggregate whose state the event changes.
    std::string aggregate_kind;
    /// Identity of the aggregate whose state the event changes.
    std::string aggregate_id;
    /// Stable event kind associated with the mutation.
    std::string event_type;
    /// Schema version recorded for this event envelope.
    std::uint32_t schema_version{1};
    /// Time at which the value was created.
    std::uint64_t created_at{};
    /// Correlation identity used to connect the request and its outcome.
    CorrelationId correlation;
    /// Identity of the command or event that caused this request.
    std::optional<CausationId> causation;
    /// Service identity recorded as the producer of the mutation.
    std::string source_service;
    /// Stable key used to recognize an already-applied event.
    std::string idempotency_key;
    /// Length of the serialized event payload, in bytes.
    std::uint64_t payload_length{};
    /// Checksum used to validate the encoded payload.
    std::uint32_t checksum{};
    /// Serialized bytes needed to rebuild projected state; empty only while a codec holds an unresolved external ref.
    std::string payload;
    /// Optional content-addressed location for payload bytes stored outside the event frame.
    std::optional<RetainedPayloadRef> payload_reference;
};

/// Carries bounded event-envelope metadata for chronological project-history queries without hydrating payloads.
struct EventHistorySummary final {
    /// Stable identity of the committed event used only for selection and exact inspector lookup.
    std::string event_id;
    /// Monotonic, losslessly serialized sequence assigned by the append-only event log.
    std::uint64_t global_sequence{};
    /// Project-local commit time in Unix milliseconds.
    std::uint64_t created_at{};
    /// Kind of the aggregate whose state the event records.
    std::string aggregate_kind;
    /// Exact aggregate identity retained for target filtering and the technical inspector.
    std::string aggregate_id;
    /// Versioned event kind retained by the event writer.
    std::string event_type;
    /// Event-specific schema version used to select a presentation decoder.
    std::uint32_t schema_version{1};
    /// Correlation identity kept separate from a confirmed logical operation.
    std::string correlation_id;
    /// Optional cause that points to an earlier event or command.
    std::optional<std::string> causation_id;
    /// Producer service that committed the event.
    std::string source_service;
    /// Stable idempotency key kept out of prominent event summaries.
    std::string idempotency_key;
    /// Exact number of canonical payload bytes retained by the event.
    std::uint64_t payload_length{};
    /// Integrity checksum for the canonical event payload.
    std::uint32_t checksum{};
    /// Readable terms extracted by the history presenter for full-history search.
    std::string search_text;
    /// Human-readable headline that names the recorded change without exposing storage identifiers.
    std::string title;
    /// Short, human-readable event parameters suitable for a compact chronological row.
    std::string summary;
    /// Detailed explanation of the project state recorded by this event, derived by the history presenter.
    std::string description;
    /// Explicit logical operation identity, absent when the writer did not record one.
    std::optional<std::string> operation_id;
};

/// Holds one schema-decoded event parameter for the selected-event inspector.
struct EventHistoryField final {
    /// Human-readable or technical field label supplied by the owning event decoder.
    std::string key;
    /// Exact decoded value kept in the selected-event inspector rather than the timeline row.
    std::string value;
};

/// Carries exact payload bytes for one selected event without adding them to paginated list responses.
struct EventHistoryDetail final {
    /// Bounded event metadata used by the inspector header and technical provenance section.
    EventHistorySummary summary;
    /// Complete canonical payload loaded on demand from authoritative storage; the UI labels its encoding and never treats it as source text.
    std::string payload;
    /// Owning event schema used to interpret payload bytes, or `opaque` when no decoder is registered.
    std::string payload_encoding;
    /// Schema-decoded event parameters, kept out of the paginated history summaries.
    std::vector<EventHistoryField> fields;
    /// Availability state distinguishes full decoding, a decoded prefix, and an unknown schema.
    std::string details_availability;
};

/// Returns bounded filter choices computed from the complete indexed event history.
struct EventHistoryFacets final {
    /// Exact versioned event kinds available for server-side filtering.
    std::vector<std::string> kinds;
    /// Producer services that have committed events in this project.
    std::vector<std::string> sources;
    /// Aggregate kinds that have appeared as event targets.
    std::vector<std::string> target_kinds;
};

/// Binds a bounded project-history page to the search and filter choices made at one immutable sequence.
struct EventHistoryFilter final {
    /// Literal Unicode words translated by the backend into a safe prefix-search expression.
    std::string query;
    /// Exact versioned event kind, empty when the user selected every kind.
    std::string kind;
    /// Exact source service, empty when the user selected every producer.
    std::string source_service;
    /// Exact aggregate kind, empty when no affected-object filter is selected.
    std::string target_kind;
    /// Exact aggregate identity, empty when no affected-object filter is selected.
    std::string target_id;
    /// Earliest inclusive Unix-millisecond timestamp, when time filtering is active.
    std::optional<std::uint64_t> from_milliseconds;
    /// Latest exclusive Unix-millisecond timestamp, when time filtering is active.
    std::optional<std::uint64_t> to_milliseconds;
    /// Existing logical operation identity; legacy records have none unless explicitly captured.
    std::string operation_id;
    /// Immutable maximum sequence for the current event-history view.
    std::optional<std::uint64_t> snapshot_sequence;
    /// Exclusive keyset boundary for the oldest item on the preceding page.
    std::optional<std::uint64_t> before_sequence;
    /// Number of rows requested, validated by the RPC boundary to remain in the supported small range.
    std::uint32_t page_size{50};
};

/// Carries one newest-first page and an immutable sequence watermark from the project's SQLite history index.
struct EventHistoryPage final {
    /// Highest indexed event sequence included in the stable view.
    std::uint64_t snapshot_sequence{};
    /// Bounded matching event metadata ordered by descending global sequence.
    std::vector<EventHistorySummary> items;
    /// Next exclusive sequence cursor, absent when there are no older matches.
    std::optional<std::uint64_t> next_sequence;
};

/// Groups committed events in one atomic project commit.
struct EventBatch {
    /// Committed event envelopes carried by this batch.
    std::vector<EventEnvelope> events;

    /// Returns the final revision represented by this batch.
    [[nodiscard]] std::uint64_t last_sequence() const noexcept {
        return events.empty() ? 0 : events.back().global_sequence;
    }
};

/// Encodes a small deterministic key/value payload without pointer serialization.
/// @param fields Structured fields to serialize or attach to the record.
[[nodiscard]] inline std::string encode_fields(std::initializer_list<std::pair<std::string, std::string>> fields) {
    std::string result;
    for (const auto& [key, value] : fields) {
        result += std::string(key);
        result.push_back('=');
        for (const char character : value) {
            if (character == '\\' || character == ';' || character == '=')
                result.push_back('\\');
            result.push_back(character);
        }
        result.push_back(';');
    }
    return result;
}

/// Encodes an ordered map using the same escaping rules as the compact event payload format.
/// @param fields Structured fields to serialize or attach to the record.
[[nodiscard]] inline std::string encode_fields(const std::map<std::string, std::string>& fields) {
    std::string result;
    for (const auto& [key, value] : fields) {
        result += key;
        result.push_back('=');
        for (const auto character : value) {
            if (character == '\\' || character == ';' || character == '=')
                result.push_back('\\');
            result.push_back(character);
        }
        result.push_back(';');
    }
    return result;
}

/// Decodes a deterministic event payload into escaped key/value fields.
/// @param payload The payload input used to identify or retrieve the requested value.
[[nodiscard]] inline std::map<std::string, std::string> decode_fields(std::string_view payload) {
    std::map<std::string, std::string> fields;
    std::string key;
    std::string value;
    bool reading_value = false;
    bool escaped = false;
    for (const char character : payload) {
        if (escaped) {
            (reading_value ? value : key).push_back(character);
            escaped = false;
        } else if (character == '\\') {
            escaped = true;
        } else if (character == '=' && !reading_value) {
            reading_value = true;
        } else if (character == ';') {
            if (!key.empty())
                // Most producers emit canonical map order. Supplying an end hint keeps those payloads near O(1) per
                // field while preserving std::map's original duplicate-key and out-of-order behavior.
                fields.emplace_hint(fields.end(), std::move(key), std::move(value));
            key.clear();
            value.clear();
            reading_value = false;
        } else {
            (reading_value ? value : key).push_back(character);
        }
    }
    return fields;
}

/// Computes the stable checksum used for event payload integrity checks.
/// @param value Serialized event text whose bytes contribute to the checksum.
[[nodiscard]] inline std::uint32_t checksum(std::string_view value) noexcept {
    std::uint32_t result = 2166136261U;
    for (const auto byte : value) {
        result ^= static_cast<std::uint8_t>(byte);
        result *= 16777619U;
    }
    return result;
}

} // namespace recode::core::events
