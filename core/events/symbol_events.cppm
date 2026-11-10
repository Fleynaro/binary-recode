// Module purpose: This module creates typed, replayable event payloads for symbol creation and update changes. Keeping
// the event schema in core allows durable history to rebuild projections without calling feature services.
export module recode.core.events.symbol;

import std;
import recode.core.events.event;
import recode.core.events.schema_registry;
import recode.core.identifiers;
import recode.core.namespace_identity;
import recode.core.symbol;

export namespace recode::core::events {

/// Current durable schema for SymbolStateChanged payloads.
inline constexpr std::uint32_t symbol_event_schema_version{event_schema_versions::symbol_state_changed};
/// Current durable schema for SymbolRemoved payloads.
inline constexpr std::uint32_t symbol_removed_event_schema_version{event_schema_versions::symbol_removed};

/// Validates the one-field tombstone format used to remove a current symbol.
/// @param fields Decoded key-value payload from a SymbolRemoved event.
/// @return True only for the required non-empty identity and no additional fields.
[[nodiscard]] inline bool has_supported_symbol_removed_fields_v1(const std::map<std::string, std::string>& fields) {
    return fields.size() == 1U && fields.contains("id") && !fields.at("id").empty();
}

/// Validates the original complete symbol snapshot format, including histories written before collision metadata.
/// @param fields Decoded key-value payload fields from one symbol event.
/// @return True only when every active field is present and no unsupported field was added.
[[nodiscard]] inline bool has_supported_symbol_event_fields_v3(const std::map<std::string, std::string>& fields) {
    static constexpr std::array<std::string_view, 12> required_fields{
        "id", "address", "address_space", "external_identity", "name", "namespace",
        "kind", "primary", "source", "priority", "data_type", "supersedes"};
    return (fields.size() == required_fields.size() ||
            (fields.size() == required_fields.size() + 1U && fields.contains("comment"))) &&
           std::ranges::all_of(required_fields,
                               [&](std::string_view field) { return fields.contains(std::string{field}); });
}

/// Validates the current symbol snapshot format, which carries a stable source-name base and assigned suffix.
[[nodiscard]] inline bool has_supported_symbol_event_fields_v4(const std::map<std::string, std::string>& fields) {
    static constexpr std::array<std::string_view, 15> required_fields{
        "id", "address", "address_space", "external_identity", "name", "namespace", "kind", "primary", "source",
        "priority", "data_type", "supersedes", "source_name", "source_name_base", "source_name_suffix"};
    if (!(fields.size() == required_fields.size() ||
          (fields.size() == required_fields.size() + 1U && fields.contains("comment"))) ||
        !std::ranges::all_of(required_fields,
                             [&](std::string_view field) { return fields.contains(std::string{field}); }) ||
        fields.at("source_name").empty() || fields.at("source_name_base").empty() ||
        fields.at("source_name_suffix").empty())
        return false;
    std::uint32_t suffix{};
    const auto& serialized_suffix = fields.at("source_name_suffix");
    const auto [end, error] =
        std::from_chars(serialized_suffix.data(), serialized_suffix.data() + serialized_suffix.size(), suffix);
    return error == std::errc{} && end == serialized_suffix.data() + serialized_suffix.size();
}

/// Validates the active symbol snapshot with stable namespace identity alongside its legacy spelling.
[[nodiscard]] inline bool has_supported_symbol_event_fields_v5(const std::map<std::string, std::string>& fields) {
    static constexpr std::array<std::string_view, 16> required_fields{
        "id", "address", "address_space", "external_identity", "name", "namespace", "kind", "primary", "source",
        "priority", "data_type", "supersedes", "source_name", "source_name_base", "source_name_suffix",
        "namespace_id"};
    if (!(fields.size() == required_fields.size() ||
          (fields.size() == required_fields.size() + 1U && fields.contains("comment"))) ||
        !std::ranges::all_of(required_fields,
                             [&](std::string_view field) { return fields.contains(std::string{field}); }) ||
        fields.at("source_name").empty() || fields.at("source_name_base").empty() ||
        fields.at("source_name_suffix").empty())
        return false;
    std::uint32_t suffix{};
    const auto& serialized_suffix = fields.at("source_name_suffix");
    const auto [end, error] =
        std::from_chars(serialized_suffix.data(), serialized_suffix.data() + serialized_suffix.size(), suffix);
    return error == std::errc{} && end == serialized_suffix.data() + serialized_suffix.size();
}

/// Validates supported active and legacy symbol snapshots without accepting fields from unknown versions.
[[nodiscard]] inline bool has_supported_symbol_event_schema(std::uint32_t version,
                                                             const std::map<std::string, std::string>& fields) {
    return (version == 3U && has_supported_symbol_event_fields_v3(fields)) ||
           (version == 4U && has_supported_symbol_event_fields_v4(fields)) ||
           (version == symbol_event_schema_version && has_supported_symbol_event_fields_v5(fields));
}

/// Converts a symbol kind to its stable descriptive event token.
/// @param kind Semantic category assigned to the symbol by its producer.
/// @return Stable token stored in event history, independent of enum ordinals.
[[nodiscard]] inline constexpr std::string_view symbol_kind_key(SymbolKind kind) noexcept {
    switch (kind) {
        case SymbolKind::function:
            return "function";
        case SymbolKind::data:
            return "data";
        case SymbolKind::label:
            return "label";
        case SymbolKind::external:
            return "external";
        case SymbolKind::namespace_scope:
            return "namespace_scope";
        case SymbolKind::unknown:
            return "unknown";
    }
    return "unknown";
}

/// Parses one stable symbol-kind token from a durable event payload.
/// @param key Token written by symbol_kind_key in the same schema version.
/// @return Parsed kind, or no value when the payload requests an unsupported symbol category.
[[nodiscard]] inline constexpr std::optional<SymbolKind> parse_symbol_kind_key(std::string_view key) noexcept {
    if (key == "function")
        return SymbolKind::function;
    if (key == "data")
        return SymbolKind::data;
    if (key == "label")
        return SymbolKind::label;
    if (key == "external")
        return SymbolKind::external;
    if (key == "namespace_scope")
        return SymbolKind::namespace_scope;
    if (key == "unknown")
        return SymbolKind::unknown;
    return std::nullopt;
}

/// Converts symbol provenance to its stable descriptive event token.
/// @param source Producer category that defines the symbol's trust and override behavior.
/// @return Stable token stored in event history, independent of enum ordinals.
[[nodiscard]] inline constexpr std::string_view symbol_source_key(SymbolSource source) noexcept {
    switch (source) {
        case SymbolSource::default_name:
            return "default_name";
        case SymbolSource::import:
            return "import";
        case SymbolSource::pdb:
            return "pdb";
        case SymbolSource::analysis:
            return "analysis";
        case SymbolSource::user:
            return "user";
        case SymbolSource::fid:
            return "fid";
    }
    return "analysis";
}

/// Parses one stable symbol-source token from a durable event payload.
/// @param key Token written by symbol_source_key in the same schema version.
/// @return Parsed source, or no value when the payload requests an unsupported provenance.
[[nodiscard]] inline constexpr std::optional<SymbolSource> parse_symbol_source_key(std::string_view key) noexcept {
    if (key == "default_name")
        return SymbolSource::default_name;
    if (key == "import")
        return SymbolSource::import;
    if (key == "pdb")
        return SymbolSource::pdb;
    if (key == "analysis")
        return SymbolSource::analysis;
    if (key == "user")
        return SymbolSource::user;
    if (key == "fid")
        return SymbolSource::fid;
    return std::nullopt;
}

/// Creates a complete symbol upsert event with address, namespace, classification, and provenance metadata.
/// @param project Project identity that scopes this operation.
/// @param symbol Symbol state to persist in the project event stream.
/// @param correlation Correlation identity used to associate this request with its result.
/// @return Versioned event draft whose replay reconstructs the complete canonical symbol.
[[nodiscard]] inline EventDraft symbol_state_changed(const ProjectId& project, const Symbol& symbol,
                                                     const CorrelationId& correlation,
                                                     std::string idempotency_key = {}) {
    if (idempotency_key.empty())
        idempotency_key = "symbol-" + symbol.id.value();
    const auto source_name = symbol.source_name.empty() ? symbol.name : symbol.source_name;
    const auto source_name_base = symbol.source_name_base.empty() ? source_symbol_identifier(source_name)
                                                                  : symbol.source_name_base;
    const auto safe_name = symbol.kind == SymbolKind::data && symbol.address
                               ? (symbol.source_name_suffix == 0U
                                      ? source_name_base
                                      : source_symbol_collision_identifier(source_name_base,
                                                                           symbol.source_name_suffix))
                               : source_symbol_identifier(source_name);
    return EventDraft{project,
                      "symbol",
                      symbol.id.value(),
                      "SymbolStateChanged",
                      symbol_event_schema_version,
                      correlation,
                      std::nullopt,
                      "symbol",
                      std::move(idempotency_key),
                      encode_fields({{"id", symbol.id.value()},
                                     {"address", symbol.address ? std::to_string(symbol.address->offset) : ""},
                                     {"address_space", symbol.address ? std::string{symbol.address->space.name()} : ""},
                                     {"external_identity", symbol.external_identity},
                                     {"name", safe_name},
                                     {"namespace", symbol.namespace_name},
                                     {"kind", std::string{symbol_kind_key(symbol.kind)}},
                                     {"primary", symbol.primary ? "1" : "0"},
                                     {"source", std::string{symbol_source_key(symbol.source)}},
                                     {"priority", std::to_string(symbol.source_priority)},
                                     {"data_type", symbol.data_type ? symbol.data_type->value() : ""},
                                     {"comment", symbol.comment},
                                     {"supersedes", symbol.supersedes_symbol_id ? symbol.supersedes_symbol_id->value() : ""},
                                     {"source_name", source_name},
                                     {"source_name_base", source_name_base},
                                     {"source_name_suffix", std::to_string(symbol.source_name_suffix)},
                                     {"namespace_id", symbol.namespace_id.value()}})};
}

/// Creates a tombstone that removes one current symbol without erasing its history.
/// @param project Project whose symbol is being removed.
/// @param id Stable identity of the symbol.
/// @param correlation Correlation identity shared with the removal operation.
/// @param idempotency_key Stable operation identity used to distinguish later recreation/removal cycles.
/// @param source Producer responsible for the removal.
/// @return Version-one SymbolRemoved event for the requested identity.
[[nodiscard]] inline EventDraft symbol_removed(const ProjectId& project, const EntityId& id,
                                               const CorrelationId& correlation, std::string idempotency_key,
                                               std::string source = "user") {
    return EventDraft{project, "symbol", id.value(), "SymbolRemoved", symbol_removed_event_schema_version,
                      correlation, std::nullopt, std::move(source), std::move(idempotency_key),
                      encode_fields({{"id", id.value()}})};
}

} // namespace recode::core::events
