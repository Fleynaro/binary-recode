// Module purpose: This module records typed data interpretations and their explicit removal as replayable project
// events. Candidate identities remain independent across overlapping ranges so selection never destroys alternatives.
export module recode.core.events.data_object;

import std;
import recode.core.digest;
import recode.core.events.event;
import recode.core.events.schema_registry;
import recode.core.data_object;
import recode.core.fact_state;
import recode.core.identifiers;

export namespace recode::core::events {

/// Active wire schema for typed data-object snapshots and tombstones.
inline constexpr std::uint32_t data_object_event_schema_version{event_schema_versions::data_object_state_changed};
/// Active event schema for typed data candidate removal tombstones.
inline constexpr std::uint32_t data_object_removed_event_schema_version{event_schema_versions::data_object_removed};

/// Validates the exact typed-data snapshot field set and its explicit state values.
/// @param fields Decoded key-value payload from a DataObjectStateChanged event.
/// @return True when every declared field is present, state/value combinations are consistent, and no extras exist.
[[nodiscard]] inline bool has_supported_data_object_event_fields_v1(
    const std::map<std::string, std::string>& fields) {
    static constexpr std::array<std::string_view, 15> required{
        "id", "start_space", "start", "end_space", "end", "type_state", "type", "display", "value_state",
        "value", "read_only", "aligned", "string_value", "selection", "provenance"};
    if (fields.size() != required.size() ||
        !std::ranges::all_of(required, [&](std::string_view key) { return fields.contains(std::string{key}); }))
        return false;
    const auto enum_value = [&](std::string_view key, std::uint64_t maximum) -> std::optional<std::uint64_t> {
        const auto& value = fields.at(std::string{key});
        std::uint64_t parsed{};
        const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed);
        if (error != std::errc{} || end != value.data() + value.size() || parsed > maximum)
            return std::nullopt;
        return parsed;
    };
    const auto type_state = enum_value("type_state", std::to_underlying(FactState::present));
    const auto value_state = enum_value("value_state", std::to_underlying(FactState::present));
    const auto selection = enum_value("selection", std::to_underlying(CandidateSelectionState::selected));
    if (!type_state || !value_state || !selection)
        return false;
    for (const auto key : {"read_only", "aligned", "string_value"})
        if (fields.at(key) != "0" && fields.at(key) != "1")
            return false;
    return ((*type_state == std::to_underlying(FactState::present)) == !fields.at("type").empty()) &&
           ((*value_state == std::to_underlying(FactState::present)) == !fields.at("value").empty()) &&
           !fields.at("id").empty() && !fields.at("start_space").empty() && !fields.at("end_space").empty();
}

/// Validates the one-field tombstone format used to remove a current typed-data candidate.
/// @param fields Decoded key-value payload from a DataObjectRemoved event.
/// @return True only for the required non-empty identity and no additional fields.
[[nodiscard]] inline bool has_supported_data_object_removed_fields_v1(
    const std::map<std::string, std::string>& fields) {
    return fields.size() == 1U && fields.contains("id") && !fields.at("id").empty();
}

/// Creates a complete typed-data candidate snapshot for append-only replay.
/// @param project Project whose typed-data candidate is being recorded.
/// @param data Candidate value, inclusive range, type/value states, and selection state to persist.
/// @param correlation Correlation identity shared with the command that accepted the candidate.
/// @param source Producer responsible for this state transition, normally `user` for explicit selections.
/// @param idempotency_key Stable command identity; an empty value derives a content-specific retry key.
/// @return Version-one DataObjectStateChanged event carrying the complete candidate snapshot.
[[nodiscard]] inline EventDraft data_object_state_changed(const ProjectId& project, const DataObject& data,
                                                          const CorrelationId& correlation,
                                                          std::string source = "user",
                                                          std::string idempotency_key = {}) {
    const auto type_state = !data.type.value().empty() ? FactState::present
                           : data.type_state == FactState::present ? FactState::empty
                                                                  : data.type_state;
    const auto value_state = !data.value.empty() ? FactState::present
                            : data.value_state == FactState::present ? FactState::empty
                                                                    : data.value_state;
    const auto payload = encode_fields({
        {"id", data.id.value()},
        {"start_space", data.range.start.space.name()},
        {"start", std::to_string(data.range.start.offset)},
        {"end_space", data.range.end.space.name()},
        {"end", std::to_string(data.range.end.offset)},
        {"type_state", std::to_string(std::to_underlying(type_state))},
        {"type", data.type.value()},
        {"display", data.display},
        {"value_state", std::to_string(std::to_underlying(value_state))},
        {"value", data.value},
        {"read_only", data.read_only ? "1" : "0"},
        {"aligned", data.aligned ? "1" : "0"},
        {"string_value", data.string_value ? "1" : "0"},
        {"selection", std::to_string(std::to_underlying(data.selection))},
        {"provenance", data.provenance}});
    if (idempotency_key.empty())
        idempotency_key = "data-object-" + data.id.value() + "-snapshot-sha256-v1-" + sha256_digest_hex(payload);
    return EventDraft{project, "data_object", data.id.value(), "DataObjectStateChanged",
                      data_object_event_schema_version, correlation, std::nullopt, std::move(source),
                      std::move(idempotency_key), payload};
}

/// Creates an explicit tombstone that removes one typed-data candidate without erasing its history.
/// @param project Project whose typed-data candidate is being removed.
/// @param id Stable identity of the candidate; overlapping candidates have separate IDs and remain untouched.
/// @param correlation Correlation identity shared with the removal command.
/// @param idempotency_key Stable command identity used to distinguish later remove/recreate/remove cycles.
/// @return Version-one DataObjectRemoved event for the requested candidate.
[[nodiscard]] inline EventDraft data_object_removed(const ProjectId& project, const EntityId& id,
                                                    const CorrelationId& correlation,
                                                    std::string idempotency_key,
                                                    std::string source = "user") {
    return EventDraft{project, "data_object", id.value(), "DataObjectRemoved", data_object_removed_event_schema_version,
                      correlation, std::nullopt, std::move(source), std::move(idempotency_key),
                      encode_fields({{"id", id.value()}})};
}

} // namespace recode::core::events
