// Module purpose: This module owns SQLite schema migration and atomic row replacement for analyzer reference sets.
// The append-only event remains authoritative; these routines maintain only its rebuildable materialized reference view.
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
        "INTEGER NOT NULL, target_space TEXT NOT NULL DEFAULT '', target_address INTEGER NOT NULL, target_entity "
        "TEXT NOT NULL DEFAULT '', operand_index TEXT NOT NULL DEFAULT '', kind TEXT NOT NULL, primary_reference "
        "INTEGER NOT NULL DEFAULT 0, source_reference INTEGER NOT NULL DEFAULT 0, flow_override_present INTEGER "
        "NOT NULL DEFAULT 0, flow_override_space TEXT NOT NULL DEFAULT '', flow_override_address TEXT NOT NULL "
        "DEFAULT '', flow_override_kind TEXT NOT NULL DEFAULT '', flow_override_target_present INTEGER NOT NULL "
        "DEFAULT 0, flow_override_target_space TEXT NOT NULL DEFAULT '', flow_override_target_address TEXT NOT "
        "NULL DEFAULT '', stack_offset TEXT NOT NULL DEFAULT '', external INTEGER NOT NULL DEFAULT 0, entry_point "
        "INTEGER NOT NULL DEFAULT 0, access TEXT NOT NULL DEFAULT 'unspecified', provenance TEXT NOT NULL DEFAULT "
        "'', origin TEXT NOT NULL DEFAULT 'analysis', location_kind TEXT NOT NULL DEFAULT 'memory', offset_present "
        "INTEGER NOT NULL DEFAULT 0, reference_offset TEXT NOT NULL DEFAULT '', shift_present INTEGER NOT NULL DEFAULT "
        "0, reference_shift TEXT NOT NULL DEFAULT '', location_name TEXT NOT NULL DEFAULT '');");
    if (!created)
        return std::unexpected(created.error());

    const auto columns = connection.query_text_rows("PRAGMA table_info(references_projection);");
    if (!columns)
        return std::unexpected(columns.error());
    static constexpr std::array<std::pair<std::string_view, std::string_view>, 29> migrations{{
        {"producer_id", "TEXT NOT NULL DEFAULT ''"},
        {"resource_scope", "TEXT NOT NULL DEFAULT ''"},
        {"producer_version", "TEXT NOT NULL DEFAULT ''"},
        {"read_set_fingerprint", "TEXT NOT NULL DEFAULT ''"},
        {"source_space", "TEXT NOT NULL DEFAULT 'ram'"},
        {"target_space", "TEXT NOT NULL DEFAULT ''"},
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
    return connection.execute(
        "CREATE INDEX IF NOT EXISTS references_projection_owner ON references_projection(producer_id,resource_scope);"
        "CREATE INDEX IF NOT EXISTS references_projection_source ON references_projection(source_space,source_address);"
        "CREATE INDEX IF NOT EXISTS references_projection_target ON references_projection(target_space,target_address);");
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
    if (const auto removed = connection.execute(
            "DELETE FROM references_projection WHERE producer_id=? AND resource_scope=?;", owner_values);
        !removed)
        return std::unexpected(removed.error());
    for (const auto& reference : replacement->references) {
        const bool flow_present = reference.flow_override.has_value();
        const bool flow_target_present = flow_present && reference.flow_override->target.has_value();
        const std::vector<std::string> values{
            reference.id.value(),
            replacement->producer_id,
            replacement->scope,
            replacement->producer_version,
            replacement->read_set_fingerprint,
            reference.source.space.name(),
            std::to_string(reference.source.offset),
            reference.target ? reference.target->space.name() : std::string{},
            reference.target ? std::to_string(reference.target->offset) : std::string{},
            reference.target_entity ? reference.target_entity->value() : std::string{},
            reference.operand_index ? std::to_string(*reference.operand_index) : std::string{},
            std::to_string(std::to_underlying(reference.kind)),
            std::string{core::reference_origin_name(reference.origin)},
            std::string{core::reference_location_kind_name(reference.location_kind)},
            reference.offset ? "1" : "0",
            reference.offset ? std::to_string(*reference.offset) : std::string{},
            reference.shift ? "1" : "0",
            reference.shift ? std::to_string(*reference.shift) : std::string{},
            reference.location_name,
            reference.primary ? "1" : "0",
            reference.source_reference ? "1" : "0",
            flow_present ? "1" : "0",
            flow_present ? reference.flow_override->address.space.name() : std::string{},
            flow_present ? std::to_string(reference.flow_override->address.offset) : std::string{},
            flow_present ? reference.flow_override->kind : std::string{},
            flow_target_present ? "1" : "0",
            flow_target_present ? reference.flow_override->target->space.name() : std::string{},
            flow_target_present ? std::to_string(reference.flow_override->target->offset) : std::string{},
            reference.stack_offset ? std::to_string(*reference.stack_offset) : std::string{},
            reference.external ? "1" : "0",
            reference.entry_point ? "1" : "0",
            std::to_string(std::to_underlying(reference.access)),
            reference.provenance};
        if (const auto inserted = connection.execute(
                "INSERT INTO references_projection(entity_id,producer_id,resource_scope,producer_version,"
                "read_set_fingerprint,source_space,source_address,target_space,target_address,target_entity,"
                "operand_index,kind,origin,location_kind,offset_present,reference_offset,shift_present,reference_shift,"
                "location_name,primary_reference,source_reference,flow_override_present,flow_override_space,"
                "flow_override_address,flow_override_kind,flow_override_target_present,flow_override_target_space,"
                "flow_override_target_address,stack_offset,external,entry_point,access,provenance) "
                "VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?);",
                values);
            !inserted)
            return std::unexpected(inserted.error());
    }
    return {};
}

} // namespace recode::runtime::storage
