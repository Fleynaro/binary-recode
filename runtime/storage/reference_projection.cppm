// Module purpose: This module owns SQLite schema migration and atomic replacement for every reference producer.
// Analyzer reference-set events and instruction-derived direct flow rows share one rebuildable materialized table;
// the append-only event stream remains authoritative for both.
export module recode.runtime.storage.reference_projection;

import std;
import recode.core;
import recode.core.events.reference;
import recode.runtime.storage.sqlite_connection;

export namespace recode::runtime::storage {

namespace core = recode::core;

/// Creates the richer reference projection schema and upgrades the original placeholder table in place.
/// @param connection Open SQLite connection for the project's replaceable projection database.
/// @return Success after all columns and the scoped-owner index exist, or the first SQLite diagnostic.
[[nodiscard]] core::Result<void> ensure_analyzer_reference_projection_schema(SqliteConnection& connection) {
    const auto created = connection.execute(
        "CREATE TABLE IF NOT EXISTS references_projection(entity_id TEXT PRIMARY KEY, producer_id TEXT NOT NULL "
        "DEFAULT '', resource_scope TEXT NOT NULL DEFAULT '', producer_version TEXT NOT NULL DEFAULT '', "
        "read_set_fingerprint TEXT NOT NULL DEFAULT '', source_space TEXT NOT NULL DEFAULT 'ram', source_address "
        "INTEGER NOT NULL, source_address_key TEXT NOT NULL DEFAULT '', target_space TEXT NOT NULL DEFAULT '', target_address "
        "INTEGER NOT NULL, target_address_key TEXT NOT NULL DEFAULT '', target_entity "
        "TEXT NOT NULL DEFAULT '', operand_index TEXT NOT NULL DEFAULT '', kind TEXT NOT NULL, primary_reference "
        "INTEGER NOT NULL DEFAULT 0, source_reference INTEGER NOT NULL DEFAULT 0, flow_override_present INTEGER "
        "NOT NULL DEFAULT 0, flow_override_space TEXT NOT NULL DEFAULT '', flow_override_address TEXT NOT NULL "
        "DEFAULT '', flow_override_kind TEXT NOT NULL DEFAULT '', flow_override_target_present INTEGER NOT NULL "
        "DEFAULT 0, flow_override_target_space TEXT NOT NULL DEFAULT '', flow_override_target_address TEXT NOT "
        "NULL DEFAULT '', stack_offset TEXT NOT NULL DEFAULT '', external INTEGER NOT NULL DEFAULT 0, entry_point "
        "INTEGER NOT NULL DEFAULT 0, access TEXT NOT NULL DEFAULT 'unspecified', provenance TEXT NOT NULL DEFAULT "
        "'', origin TEXT NOT NULL DEFAULT 'analysis', location_kind TEXT NOT NULL DEFAULT 'memory', offset_present "
        "INTEGER NOT NULL DEFAULT 0, reference_offset TEXT NOT NULL DEFAULT '', shift_present INTEGER NOT NULL DEFAULT "
        "0, reference_shift TEXT NOT NULL DEFAULT '', location_name TEXT NOT NULL DEFAULT '', order_sequence INTEGER "
        "NOT NULL DEFAULT 0, order_index INTEGER NOT NULL DEFAULT 0);");
    if (!created)
        return std::unexpected(created.error());

    const auto columns = connection.query_text_rows("PRAGMA table_info(references_projection);");
    if (!columns)
        return std::unexpected(columns.error());
    static constexpr std::array<std::pair<std::string_view, std::string_view>, 33> migrations{{
        {"producer_id", "TEXT NOT NULL DEFAULT ''"},
        {"resource_scope", "TEXT NOT NULL DEFAULT ''"},
        {"producer_version", "TEXT NOT NULL DEFAULT ''"},
        {"read_set_fingerprint", "TEXT NOT NULL DEFAULT ''"},
        {"source_space", "TEXT NOT NULL DEFAULT 'ram'"},
        {"source_address_key", "TEXT NOT NULL DEFAULT ''"},
        {"target_space", "TEXT NOT NULL DEFAULT ''"},
        {"target_address_key", "TEXT NOT NULL DEFAULT ''"},
        {"target_entity", "TEXT NOT NULL DEFAULT ''"},
        {"operand_index", "TEXT NOT NULL DEFAULT ''"},
        {"primary_reference", "INTEGER NOT NULL DEFAULT 0"},
        {"source_reference", "INTEGER NOT NULL DEFAULT 0"},
        {"flow_override_present", "INTEGER NOT NULL DEFAULT 0"},
        {"flow_override_space", "TEXT NOT NULL DEFAULT ''"},
        {"flow_override_address", "TEXT NOT NULL DEFAULT ''"},
        {"flow_override_kind", "TEXT NOT NULL DEFAULT ''"},
        {"flow_override_target_present", "INTEGER NOT NULL DEFAULT 0"},
        {"flow_override_target_space", "TEXT NOT NULL DEFAULT ''"},
        {"flow_override_target_address", "TEXT NOT NULL DEFAULT ''"},
        {"stack_offset", "TEXT NOT NULL DEFAULT ''"},
        {"external", "INTEGER NOT NULL DEFAULT 0"},
        {"entry_point", "INTEGER NOT NULL DEFAULT 0"},
        {"access", "TEXT NOT NULL DEFAULT 'unspecified'"},
        {"provenance", "TEXT NOT NULL DEFAULT ''"},
        {"origin", "TEXT NOT NULL DEFAULT 'analysis'"},
        {"location_kind", "TEXT NOT NULL DEFAULT 'memory'"},
        {"offset_present", "INTEGER NOT NULL DEFAULT 0"},
        {"reference_offset", "TEXT NOT NULL DEFAULT ''"},
        {"shift_present", "INTEGER NOT NULL DEFAULT 0"},
        {"reference_shift", "TEXT NOT NULL DEFAULT ''"},
        {"location_name", "TEXT NOT NULL DEFAULT ''"},
        {"order_sequence", "INTEGER NOT NULL DEFAULT 0"},
        {"order_index", "INTEGER NOT NULL DEFAULT 0"},
    }};
    for (const auto& [name, definition] : migrations) {
        const bool exists = std::ranges::any_of(*columns, [&](const auto& row) {
            return row.size() > 1U && row[1] == name;
        });
        if (exists)
            continue;
        const auto migrated = connection.execute("ALTER TABLE references_projection ADD COLUMN " + std::string{name} +
                                                 " " + std::string{definition} + ";");
        if (!migrated)
            return std::unexpected(migrated.error());
    }
    if (const auto address_keys = connection.execute(
            "UPDATE references_projection SET source_address_key=CAST(source_address AS TEXT) "
            "WHERE source_address_key='';"
            "UPDATE references_projection SET target_address_key=CAST(target_address AS TEXT) "
            "WHERE target_space<>'' AND target_address_key='';");
        !address_keys)
        return std::unexpected(address_keys.error());
    // Older materializations could contain inferred fallthrough rows. They are redundant with adjacent listing order;
    // retain only explicit user-authored overrides when upgrading an existing project database.
    if (const auto removed_fallthrough = connection.execute(
            "DELETE FROM references_projection WHERE kind IN ('0','fallthrough') AND origin<>'user_defined';");
        !removed_fallthrough)
        return std::unexpected(removed_fallthrough.error());
    return connection.execute(
        "DROP INDEX IF EXISTS references_projection_source;"
        "DROP INDEX IF EXISTS references_projection_target;"
        "CREATE INDEX IF NOT EXISTS references_projection_owner ON references_projection(producer_id,resource_scope);"
        "CREATE INDEX IF NOT EXISTS references_projection_source_key ON "
        "references_projection(source_space,source_address_key,order_sequence,order_index,entity_id);"
        "CREATE INDEX IF NOT EXISTS references_projection_target_key ON "
        "references_projection(target_space,target_address_key,order_sequence,order_index,entity_id);");
}

/// Atomically replaces one producer/resource reference materialization from its complete durable event.
/// @param connection Open SQLite connection inside the caller's event transaction.
/// @param event Committed analyzer reference-set event whose decoded rows replace the exact scoped owner.
/// @return Success after deletion and all inserts, or a diagnostic that makes the caller roll back its transaction.
[[nodiscard]] core::Result<void> persist_analyzer_reference_set(SqliteConnection& connection,
                                                                 const core::events::EventEnvelope& event) {
    const auto replacement = core::events::decode_analyzer_reference_set(
        event.event_type, event.schema_version, event.payload);
    if (!replacement)
        return std::unexpected(replacement.error());
    if (event.source_service != "legacy_analysis" || event.aggregate_kind != "analyzer_reference_set")
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt,
            "SQLite received an analyzer reference set from an unexpected source or aggregate family"));

    const std::vector<std::string> owner_values{replacement->producer_id, replacement->scope};
    if (const auto removed = connection.execute_cached(
            "DELETE FROM references_projection WHERE producer_id=? AND resource_scope=?;", owner_values);
        !removed)
        return std::unexpected(removed.error());
    for (std::size_t row_index = 0; row_index < replacement->references.size(); ++row_index) {
        const auto& reference = replacement->references[row_index];
        // Ordinary fallthrough is implied by adjacent instruction addresses; only an explicit user override is a
        // meaningful materialized reference and therefore survives this projection.
        if (reference.kind == core::ReferenceKind::fallthrough &&
            reference.origin != core::ReferenceOrigin::user_defined)
            continue;
        const bool flow_present = reference.flow_override.has_value();
        const bool flow_target_present = flow_present && reference.flow_override->target.has_value();
        std::vector<SqliteParameter> values{
            reference.id.value(),
            replacement->producer_id,
            replacement->scope,
            replacement->producer_version,
            replacement->read_set_fingerprint,
            reference.source.space.name(),
            sqlite_integer_or_text(std::to_string(reference.source.offset)),
            std::to_string(reference.source.offset),
            reference.target ? reference.target->space.name() : std::string{},
            sqlite_integer_or_text(reference.target ? std::to_string(reference.target->offset) : std::string{}),
            reference.target ? std::to_string(reference.target->offset) : std::string{},
            reference.target_entity ? reference.target_entity->value() : std::string{},
            reference.operand_index ? std::to_string(*reference.operand_index) : std::string{},
            std::to_string(std::to_underlying(reference.kind)),
            std::string{core::reference_origin_name(reference.origin)},
            std::string{core::reference_location_kind_name(reference.location_kind)},
            static_cast<std::int64_t>(reference.offset.has_value()),
            reference.offset ? std::to_string(*reference.offset) : std::string{},
            static_cast<std::int64_t>(reference.shift.has_value()),
            reference.shift ? std::to_string(*reference.shift) : std::string{},
            reference.location_name,
            static_cast<std::int64_t>(reference.primary),
            static_cast<std::int64_t>(reference.source_reference),
            static_cast<std::int64_t>(flow_present),
            flow_present ? reference.flow_override->address.space.name() : std::string{},
            flow_present ? std::to_string(reference.flow_override->address.offset) : std::string{},
            flow_present ? reference.flow_override->kind : std::string{},
            static_cast<std::int64_t>(flow_target_present),
            flow_target_present ? reference.flow_override->target->space.name() : std::string{},
            flow_target_present ? std::to_string(reference.flow_override->target->offset) : std::string{},
            reference.stack_offset ? std::to_string(*reference.stack_offset) : std::string{},
            static_cast<std::int64_t>(reference.external),
            static_cast<std::int64_t>(reference.entry_point),
            std::to_string(std::to_underlying(reference.access)),
            reference.provenance};
        values.push_back(sqlite_integer_or_text(std::to_string(event.global_sequence)));
        values.push_back(sqlite_integer_or_text(std::to_string(row_index)));
        if (const auto inserted = connection.execute_cached(
                "INSERT INTO references_projection(entity_id,producer_id,resource_scope,producer_version,"
                "read_set_fingerprint,source_space,source_address,source_address_key,target_space,target_address,"
                "target_address_key,target_entity,"
                "operand_index,kind,origin,location_kind,offset_present,reference_offset,shift_present,reference_shift,"
                "location_name,primary_reference,source_reference,flow_override_present,flow_override_space,"
                "flow_override_address,flow_override_kind,flow_override_target_present,flow_override_target_space,"
                "flow_override_target_address,stack_offset,external,entry_point,access,provenance,order_sequence,"
                "order_index) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?);",
                values);
            !inserted)
            return std::unexpected(inserted.error());
    }
    return {};
}

/// Persists the direct call or jump fact derived from one listing event in the shared reference projection.
/// @param connection Open SQLite connection inside the caller's event transaction.
/// @param source_space Named address space containing the decoded instruction.
/// @param source_address Exact instruction address in unsigned decimal form.
/// @param flow_kind Serialized `FlowKind` discriminator from the durable listing event.
/// @param flow_target_space Optional named address space containing the direct flow destination.
/// @param flow_target Optional direct target offset in unsigned decimal form; an empty value removes any old flow row.
/// @param provenance Source service that produced the durable listing event.
/// @param sequence Global event sequence used to preserve deterministic projection ordering.
/// @return Success after replacing the instruction-owned flow row, or a diagnostic that rolls back the event batch.
[[nodiscard]] core::Result<void> persist_listing_flow_reference(SqliteConnection& connection,
                                                                  std::string_view source_space,
                                                                  std::string_view source_address,
                                                                  std::string_view flow_kind,
                                                                  std::string_view flow_target_space,
                                                                  std::string_view flow_target,
                                                                  std::string_view provenance,
                                                                  std::uint64_t sequence) {
    std::uint64_t parsed_address{};
    const auto [address_end, address_error] =
        std::from_chars(source_address.data(), source_address.data() + source_address.size(), parsed_address);
    std::uint64_t parsed_kind{};
    const auto [kind_end, kind_error] = std::from_chars(flow_kind.data(), flow_kind.data() + flow_kind.size(), parsed_kind);
    if (source_space.empty() || source_address.empty() || address_error != std::errc{} ||
        address_end != source_address.data() + source_address.size() || flow_kind.empty() ||
        kind_error != std::errc{} || kind_end != flow_kind.data() + flow_kind.size() ||
        parsed_kind > std::to_underlying(core::FlowKind::return_op))
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::event_corrupt, "Listing reference has invalid flow identity"));

    const auto address_key = std::to_string(parsed_address);
    const std::vector<std::string> delete_values{"listing_flow_projection", std::string{source_space}, address_key};
    if (const auto removed = connection.execute_cached(
            "DELETE FROM references_projection WHERE producer_id=? AND source_space=? AND source_address_key=?;",
            delete_values);
        !removed)
        return std::unexpected(removed.error());

    if (flow_target.empty()) {
        if (!flow_target_space.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Listing reference has a target space without a target"));
        return {};
    }
    if (flow_target_space.empty())
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::event_corrupt, "Listing reference target has no address space"));
    std::uint64_t parsed_target{};
    const auto [target_end, target_error] =
        std::from_chars(flow_target.data(), flow_target.data() + flow_target.size(), parsed_target);
    if (target_error != std::errc{} || target_end != flow_target.data() + flow_target.size())
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::event_corrupt, "Listing reference has an invalid direct target"));

    std::optional<core::ReferenceKind> kind;
    switch (static_cast<core::FlowKind>(parsed_kind)) {
        case core::FlowKind::branch:
            kind = core::ReferenceKind::unconditional_jump;
            break;
        case core::FlowKind::conditional_branch:
            kind = core::ReferenceKind::conditional_jump;
            break;
        case core::FlowKind::conditional_call:
            kind = core::ReferenceKind::conditional_call;
            break;
        case core::FlowKind::call:
            kind = core::ReferenceKind::unconditional_call;
            break;
        case core::FlowKind::none:
        case core::FlowKind::indirect_branch:
        case core::FlowKind::indirect_call:
        case core::FlowKind::return_op:
            break;
    }
    if (!kind)
        return {};

    const auto target_key = std::to_string(parsed_target);
    const auto reference_kind = core::reference_kind_name(*kind);
    std::string normalized_kind{reference_kind};
    std::ranges::replace(normalized_kind, '_', '-');
    const auto append_component = [](std::string& identity, std::string_view component) {
        identity += std::to_string(component.size());
        identity.push_back(':');
        identity.append(component);
    };
    std::string identity{"listing-flow-reference.v1:"};
    append_component(identity, source_space);
    append_component(identity, address_key);
    append_component(identity, normalized_kind);
    append_component(identity, flow_target_space);
    append_component(identity, target_key);
    const std::vector<SqliteParameter> values{
        identity, "listing_flow_projection", std::string{source_space} + ":" + address_key, "1", "",
        std::string{source_space}, sqlite_integer_or_text(address_key), address_key, std::string{flow_target_space},
        sqlite_integer_or_text(target_key), target_key, "", "", std::to_string(std::to_underlying(*kind)), "default",
        "memory", std::int64_t{0}, "", std::int64_t{0}, "", "", std::int64_t{1}, std::int64_t{0},
        std::int64_t{0}, "", "", "", std::int64_t{0}, "", "", "", std::int64_t{0}, std::int64_t{0},
        std::string{std::to_string(std::to_underlying(core::ReferenceAccess::unspecified))}, std::string{provenance},
        sqlite_integer_or_text(std::to_string(sequence)), std::int64_t{0}};
    const auto written = connection.execute_cached(
        "INSERT INTO references_projection(entity_id,producer_id,resource_scope,producer_version,read_set_fingerprint,"
        "source_space,source_address,source_address_key,target_space,target_address,target_address_key,target_entity,"
        "operand_index,kind,origin,location_kind,offset_present,reference_offset,shift_present,reference_shift,"
        "location_name,primary_reference,source_reference,flow_override_present,flow_override_space,"
        "flow_override_address,flow_override_kind,flow_override_target_present,flow_override_target_space,"
        "flow_override_target_address,stack_offset,external,entry_point,access,provenance,order_sequence,order_index) "
        "VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?);",
        values);
    if (!written)
        return std::unexpected(written.error());
    return {};
}

} // namespace recode::runtime::storage
