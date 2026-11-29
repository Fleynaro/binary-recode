// Module purpose: This module creates typed, replayable event payloads for mapped memory-region changes. Keeping the
// event schema in core allows durable history to rebuild projections without calling feature services.
export module recode.core.events.memory;

import std;
import recode.core.events.event;
import recode.core.events.schema_registry;
import recode.core.digest;
import recode.core.fact_state;
import recode.core.identifiers;
import recode.core.memory_region;

export namespace recode::core::events {

/// Active payload schema for complete mapped-memory region snapshots.
inline constexpr std::uint32_t memory_event_schema_version{event_schema_versions::memory_state_changed};

/// Validates the exact mapped-memory event schema and explicit optional artifact-range state.
/// @param fields Decoded key-value payload from one MemoryStateChanged event.
/// @return True only for a complete field set with supported boolean and artifact-range values.
[[nodiscard]] inline bool has_supported_memory_event_fields_v2(const std::map<std::string, std::string>& fields) {
    static constexpr std::array<std::string_view, 15> required{
        "id", "space", "start", "end", "name", "r", "w", "x", "initialized", "headers", "file_backed",
        "artifact_range_state", "artifact_range_start", "artifact_range_length", "provenance"};
    if (fields.size() != required.size() ||
        !std::ranges::all_of(required, [&](std::string_view key) { return fields.contains(std::string{key}); }))
        return false;
    const auto state_text = fields.at("artifact_range_state");
    std::uint64_t state{};
    const auto [end, error] = std::from_chars(state_text.data(), state_text.data() + state_text.size(), state);
    if (error != std::errc{} || end != state_text.data() + state_text.size() ||
        state > std::to_underlying(FactState::present))
        return false;
    for (const auto key : {"r", "w", "x", "initialized", "headers", "file_backed"})
        if (fields.at(key) != "0" && fields.at(key) != "1")
            return false;
    const bool has_artifact_range = !fields.at("artifact_range_start").empty() &&
                                    !fields.at("artifact_range_length").empty();
    return !fields.at("id").empty() && !fields.at("space").empty() &&
           ((state == std::to_underlying(FactState::present)) == has_artifact_range) &&
           (state == std::to_underlying(FactState::present) ||
            (fields.at("artifact_range_start").empty() && fields.at("artifact_range_length").empty()));
}

/// Validates the active mapped-memory schema, including an optional content-addressed byte object.
[[nodiscard]] inline bool has_supported_memory_event_fields_v3(const std::map<std::string, std::string>& fields) {
    static constexpr std::array<std::string_view, 19> required{
        "id", "space", "start", "end", "name", "r", "w", "x", "initialized", "headers", "file_backed",
        "artifact_range_state", "artifact_range_start", "artifact_range_length", "provenance",
        "content_object_id", "content_object_namespace", "content_object_schema_version",
        "content_object_byte_length"};
    if (fields.size() != required.size() ||
        !std::ranges::all_of(required, [&](std::string_view key) { return fields.contains(std::string{key}); }))
        return false;
    auto parsed = [](std::string_view text) -> std::optional<std::uint64_t> {
        std::uint64_t value{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (error != std::errc{} || end != text.data() + text.size())
            return std::nullopt;
        return value;
    };
    const auto content_schema = parsed(fields.at("content_object_schema_version"));
    const auto content_length = parsed(fields.at("content_object_byte_length"));
    const bool has_content = !fields.at("content_object_id").empty() &&
                             !fields.at("content_object_namespace").empty() && content_schema &&
                             *content_schema > 0U && content_length && *content_length > 0U;
    const bool no_content = fields.at("content_object_id").empty() &&
                            fields.at("content_object_namespace").empty() && content_schema &&
                            *content_schema == 0U && content_length && *content_length == 0U;
    return (has_content || no_content) && has_supported_memory_event_fields_v2([&] {
        std::map<std::string, std::string> legacy;
        for (const auto key : {"id", "space", "start", "end", "name", "r", "w", "x", "initialized",
                               "headers", "file_backed", "artifact_range_state", "artifact_range_start",
                               "artifact_range_length", "provenance"})
            legacy.emplace(key, fields.at(key));
        return legacy;
    }());
}

/// Creates a mapped-memory state event for the generic project memory model.
/// @param project Project identity that scopes this operation.
/// @param region Memory region whose state is being recorded.
/// @param correlation Correlation identity used to associate this request with its result.
[[nodiscard]] inline EventDraft memory_state_changed(const ProjectId& project, const MemoryRegion& region,
                                                     const CorrelationId& correlation,
                                                     std::string source = "project_memory") {
    const auto artifact_range_state = region.artifact_range ? FactState::present : region.artifact_range_state;
    return EventDraft{project,
                      "memory",
                      region.id.value(),
                      "MemoryStateChanged",
                      memory_event_schema_version,
                      correlation,
                      std::nullopt,
                      std::move(source),
                      "memory-" + region.id.value(),
                      encode_fields({{"id", region.id.value()},
                                     {"space", region.range.start.space.name()},
                                     {"start", std::to_string(region.range.start.offset)},
                                     {"end", std::to_string(region.range.end.offset)},
                                     {"name", region.name},
                                     {"r", region.permissions.readable ? "1" : "0"},
                                     {"w", region.permissions.writable ? "1" : "0"},
                                     {"x", region.permissions.executable ? "1" : "0"},
                                     {"initialized", region.initialized ? "1" : "0"},
                                     {"headers", region.headers ? "1" : "0"},
                                     {"file_backed", region.file_backed ? "1" : "0"},
                                     {"artifact_range_state", std::to_string(std::to_underlying(artifact_range_state))},
                                     {"artifact_range_start", region.artifact_range
                                                                      ? std::to_string(region.artifact_range->first)
                                                                      : std::string{}},
                                     {"artifact_range_length", region.artifact_range
                                                                       ? std::to_string(region.artifact_range->second)
                                                                       : std::string{}},
                                     {"provenance", region.provenance},
                                     {"content_object_id", region.content_object_id},
                                     {"content_object_namespace", region.content_object_namespace},
                                     {"content_object_schema_version",
                                      std::to_string(region.content_object_schema_version)},
                                     {"content_object_byte_length",
                                      std::to_string(region.content_object_byte_length)}})};
}

/// Creates a content-versioned mapped-memory snapshot for refining an existing region in place.
/// The stable entity ID remains unchanged while the payload hash gives each distinct snapshot its own retry key.
/// @param project Project identity that scopes this operation.
/// @param region Complete, refined memory-region snapshot.
/// @param correlation Correlation identity used to associate this request with its result.
/// @param source Producer responsible for the refinement.
[[nodiscard]] inline EventDraft memory_state_refined(const ProjectId& project, const MemoryRegion& region,
                                                     const CorrelationId& correlation,
                                                     std::string source = "project_memory") {
    auto draft = memory_state_changed(project, region, correlation, std::move(source));
    draft.idempotency_key = "memory-" + region.id.value() + "-snapshot-sha256-v1-" +
                            sha256_digest_hex(draft.payload);
    return draft;
}

} // namespace recode::core::events
