// Module purpose: This module creates typed, replayable event payloads for mapped memory-region changes. Keeping the
// event schema in core allows durable history to rebuild projections without calling feature services.
export module recode.core.events.memory;

import std;
import recode.core.events.event;
import recode.core.events.schema_registry;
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

/// Creates a loader-owned mapped-memory state event.
/// @param project Project identity that scopes this operation.
/// @param region Memory region whose state is being recorded.
/// @param correlation Correlation identity used to associate this request with its result.
[[nodiscard]] inline EventDraft memory_state_changed(const ProjectId& project, const MemoryRegion& region,
                                                     const CorrelationId& correlation) {
    const auto artifact_range_state = region.artifact_range ? FactState::present : region.artifact_range_state;
    return EventDraft{project,
                      "memory",
                      region.id.value(),
                      "MemoryStateChanged",
                      memory_event_schema_version,
                      correlation,
                      std::nullopt,
                      "pe_loader",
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
                                     {"provenance", region.provenance}})};
}

} // namespace recode::core::events
