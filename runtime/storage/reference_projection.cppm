// Module purpose: This module creates the active disposable SQLite schema and atomically replaces materialized rows.
// Analyzer reference-set events and instruction-derived direct flow rows share one rebuildable materialized table;
// the append-only event stream remains authoritative for both.
export module recode.runtime.storage.reference_projection;

import std;
import recode.core;
import recode.core.events.reference;
import recode.runtime.storage.sqlite_connection;

export namespace recode::runtime::storage {

namespace core = recode::core;

/// Returns numeric kind literals for every reference kind that can produce a Listing call/jump edge.
/// @return A comma-separated SQL-safe list derived from the canonical core reference predicates.
[[nodiscard]] std::string control_flow_reference_kind_values_sql() {
    std::string values;
    for (std::uint64_t value{}; value <= std::to_underlying(core::ReferenceKind::data_indirect); ++value) {
        const auto kind = static_cast<core::ReferenceKind>(value);
        if (!core::is_jump_reference(kind) && !core::is_call_reference(kind))
            continue;
        if (!values.empty())
            values.push_back(',');
        values += "'" + std::to_string(value) + "'";
    }
    return values;
}

/// Builds source and target partial indexes that retain only destination-bearing call and jump references.
/// @return SQLite DDL statements shared by initial schema setup and migration index restoration.
[[nodiscard]] std::string control_flow_reference_index_statements() {
    const auto kinds = control_flow_reference_kind_values_sql();
    return "CREATE INDEX IF NOT EXISTS references_projection_source_flow_key ON "
           "references_projection(source_space_id,source_address_key,order_sequence,order_index,entity_id) "
           "WHERE target_address_key<>X'' AND kind IN (" +
           kinds + ");CREATE INDEX IF NOT EXISTS references_projection_target_flow_key ON "
           "references_projection(target_space_id,target_address_key,order_sequence,order_index,entity_id) "
           "WHERE target_address_key<>X'' AND kind IN (" +
           kinds + ");";
}

/// Creates the active reference projection tables and indexes in a newly initialized disposable database.
/// @param connection Open SQLite connection for the project's replaceable projection database.
/// @return Success after every active table and index exists, or the first SQLite diagnostic.
[[nodiscard]] core::Result<void> create_analyzer_reference_projection_schema(SqliteConnection& connection) {
    const auto created = connection.execute(
        "CREATE TABLE IF NOT EXISTS reference_address_spaces(space_id INTEGER PRIMARY KEY,name TEXT NOT NULL UNIQUE);"
        "CREATE TABLE IF NOT EXISTS references_projection(set_id TEXT NOT NULL DEFAULT '', entity_id TEXT NOT NULL, "
        "producer_id TEXT NOT NULL "
        "DEFAULT '', resource_scope TEXT NOT NULL DEFAULT '', producer_version TEXT NOT NULL DEFAULT '', "
        "read_set_fingerprint TEXT NOT NULL DEFAULT '', source_space_id INTEGER NOT NULL, source_address "
        "TEXT NOT NULL, source_address_key BLOB NOT NULL DEFAULT X'', target_space_id INTEGER NOT NULL DEFAULT 0, "
        "target_address TEXT NOT NULL, target_address_key BLOB NOT NULL DEFAULT X'', target_entity "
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
        "NOT NULL DEFAULT 0, order_index INTEGER NOT NULL DEFAULT 0);"
        "CREATE TABLE IF NOT EXISTS reference_scope_heads(producer_id TEXT NOT NULL,resource_scope TEXT NOT NULL,"
        "active_set_id TEXT NOT NULL,PRIMARY KEY(producer_id,resource_scope)) WITHOUT ROWID;"
        "CREATE TABLE IF NOT EXISTS reference_set_parts(set_id TEXT NOT NULL,producer_id TEXT NOT NULL,"
        "resource_scope TEXT NOT NULL,producer_version TEXT NOT NULL,read_set_fingerprint TEXT NOT NULL,"
        "part_index INTEGER NOT NULL,part_count INTEGER NOT NULL,row_count INTEGER NOT NULL,payload_sha256 TEXT NOT NULL,"
        "PRIMARY KEY(set_id,part_index)) WITHOUT ROWID;");
    if (!created)
        return std::unexpected(created.error());

    // SQLite is only a cache of the active event history, so this schema is created after any unsupported database
    // version has been discarded instead of translating columns or rows from an earlier project format.
    auto indexes = std::string{
        "CREATE UNIQUE INDEX IF NOT EXISTS references_projection_identity ON references_projection(set_id,entity_id);"
        "CREATE INDEX IF NOT EXISTS references_projection_owner ON references_projection(producer_id,resource_scope,set_id);"
        "CREATE INDEX IF NOT EXISTS references_projection_source_key ON "
        "references_projection(source_space_id,source_address_key,order_sequence,order_index,entity_id,kind);"
        "CREATE INDEX IF NOT EXISTS references_projection_target_key ON "
        "references_projection(target_space_id,target_address_key,order_sequence,order_index,entity_id,kind);"};
    indexes += control_flow_reference_index_statements();
    indexes += "CREATE INDEX IF NOT EXISTS reference_set_parts_owner ON "
               "reference_set_parts(producer_id,resource_scope,set_id,part_index);";
    return connection.execute(indexes);
}

/// Packs one unsigned address into a fixed-width big-endian key for compact SQLite equality and ordering indexes.
/// @param address Exact 64-bit offset whose unsigned order the BLOB must preserve.
/// @return Eight bytes in network order; empty target addresses use a separate zero-length sentinel.
[[nodiscard]] std::array<std::byte, sizeof(std::uint64_t)> packed_reference_address_key(std::uint64_t address) {
    std::array<std::byte, sizeof(std::uint64_t)> packed{};
    for (std::size_t index = 0; index < packed.size(); ++index) {
        const auto shift = static_cast<unsigned>((packed.size() - index - 1U) * 8U);
        packed[index] = static_cast<std::byte>((address >> shift) & 0xFFU);
    }
    return packed;
}

/// Looks up a project-local integer address-space identity without mutating a read-only query connection.
/// @param connection Open SQLite connection for the selected project projection.
/// @param name Canonical address-space name carried by the reference address.
/// @return Stable numeric ID when known, no value for a space with no projected references, or a SQL/corruption error.
[[nodiscard]] core::Result<std::optional<std::int64_t>> lookup_reference_address_space_id(
    SqliteConnection& connection, std::string_view name) {
    if (const auto cached = connection.cached_reference_address_space_id(name))
        return cached;
    const std::vector<std::string> values{std::string{name}};
    const auto rows = connection.query_text_rows(
        "SELECT space_id FROM reference_address_spaces WHERE name=?;", values);
    if (!rows)
        return std::unexpected(rows.error());
    if (rows->empty())
        return std::optional<std::int64_t>{};
    if (rows->size() != 1U || rows->front().size() != 1U)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "SQLite address-space dictionary returned an invalid row shape"));
    std::int64_t id{};
    const auto& text = rows->front().front();
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), id);
    if (error != std::errc{} || end != text.data() + text.size() || id <= 0)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "SQLite address-space dictionary contains an invalid integer ID"));
    connection.cache_reference_address_space_id(std::string{name}, id);
    return std::optional{id};
}

/// Creates or reuses one project-local integer ID for a canonical address-space name.
/// @param connection Open SQLite connection inside the caller's event transaction.
/// @param name Nonempty address-space name used by event and reference queries.
/// @return Stable positive dictionary ID, or a diagnostic for an invalid name or failed SQLite operation.
[[nodiscard]] core::Result<std::int64_t> ensure_reference_address_space_id(
    SqliteConnection& connection, std::string_view name) {
    if (name.empty())
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "A persisted reference has an empty address-space name"));
    if (const auto cached = connection.cached_reference_address_space_id(name))
        return *cached;
    const std::vector<std::string> values{std::string{name}};
    if (const auto inserted = connection.execute_cached(
            "INSERT INTO reference_address_spaces(name) VALUES(?) ON CONFLICT(name) DO NOTHING;", values);
        !inserted)
        return std::unexpected(inserted.error());
    const auto id = lookup_reference_address_space_id(connection, name);
    if (!id)
        return std::unexpected(id.error());
    if (!*id)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::projection_failure, "SQLite did not retain the reference address-space ID"));
    return **id;
}

/// Inserts one validated complete or staged reference slice under its hidden publication identity.
/// @param connection Open SQLite connection inside the caller's event transaction.
/// @param event Committed event whose sequence and payload ordering anchor the stored rows.
/// @param rows Validated producer-owned reference slice with its original scope and metadata.
/// @param set_id Empty for a single-event replacement or the hidden staging identity for a multipart set.
/// @return Success after every eligible row is inserted, or a diagnostic that rolls back the event transaction.
[[nodiscard]] core::Result<void> persist_reference_rows(SqliteConnection& connection,
                                                        const core::events::EventEnvelope& event,
                                                        const core::events::AnalyzerReferenceSet& rows,
                                                        std::string_view set_id,
                                                        std::uint64_t order_index_offset = 0U) {
    // Stay within the active connection's bind-variable limit and cap each temporary parameter batch at 1,024 rows.
    // At SQLite's common 32,766-variable limit this permits 861 rows per statement instead of 512, cutting statement
    // executions by about 40% for large reference sets while keeping the temporary binding array bounded (~1 MiB).
    constexpr std::size_t columns_per_reference{38U};
    constexpr std::size_t maximum_batch_rows{1024U};
    const auto bind_limit = connection.variable_limit();
    if (bind_limit < columns_per_reference)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::projection_failure,
            "SQLite bind-variable limit is too small for one materialized reference"));
    const auto batch_limit = std::min(maximum_batch_rows, bind_limit / columns_per_reference);
    std::array<std::string, maximum_batch_rows + 1U> insert_sql_by_row_count;
    constexpr SqliteTextView empty_text{std::string_view{}};
    const auto insert_sql = [&](std::size_t row_count) -> const std::string& {
        auto& sql = insert_sql_by_row_count[row_count];
        if (!sql.empty())
            return sql;
        sql = "INSERT INTO references_projection(set_id,entity_id,producer_id,resource_scope,producer_version,"
              "read_set_fingerprint,source_space_id,source_address,source_address_key,target_space_id,target_address,"
              "target_address_key,target_entity,operand_index,kind,origin,location_kind,offset_present,"
              "reference_offset,shift_present,reference_shift,location_name,primary_reference,source_reference,"
              "flow_override_present,flow_override_space,flow_override_address,flow_override_kind,"
              "flow_override_target_present,flow_override_target_space,flow_override_target_address,stack_offset,"
              "external,entry_point,access,provenance,order_sequence,order_index) VALUES ";
        for (std::size_t row{}; row < row_count; ++row) {
            if (row != 0U)
                sql.push_back(',');
            sql.append("(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)");
        }
        sql.push_back(';');
        return sql;
    };
    for (std::size_t batch_start{}; batch_start < rows.references.size(); batch_start += batch_limit) {
        const auto batch_end = std::min(rows.references.size(), batch_start + batch_limit);
        std::vector<SqliteParameter> values;
        values.reserve((batch_end - batch_start) * columns_per_reference);
        std::size_t inserted_rows{};
        for (std::size_t row_index = batch_start; row_index < batch_end; ++row_index) {
            const auto& reference = rows.references[row_index];
            // Ordinary fallthrough is implied by adjacent instruction addresses; only an explicit user override is a
            // meaningful materialized reference and therefore survives this projection.
            if (reference.kind == core::ReferenceKind::fallthrough &&
                reference.origin != core::ReferenceOrigin::user_defined)
                continue;
            if (row_index > std::numeric_limits<std::uint64_t>::max() - order_index_offset)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Reference ordering index exceeds its supported range"));
            const auto source_space_id = ensure_reference_address_space_id(connection, reference.source.space.name());
            if (!source_space_id)
                return std::unexpected(source_space_id.error());
            std::int64_t target_space_id{};
            if (reference.target) {
                const auto resolved_target_space_id =
                    ensure_reference_address_space_id(connection, reference.target->space.name());
                if (!resolved_target_space_id)
                    return std::unexpected(resolved_target_space_id.error());
                target_space_id = *resolved_target_space_id;
            }
            const bool flow_present = reference.flow_override.has_value();
            const bool flow_target_present = flow_present && reference.flow_override->target.has_value();
            // The source rows and owner metadata outlive this synchronous SQLite step; views avoid six duplicate
            // string allocations per edge while SQLite's SQLITE_TRANSIENT binding still takes its own copy.
            values.emplace_back(SqliteTextView{set_id});
            values.emplace_back(SqliteTextView{reference.id.value()});
            values.emplace_back(SqliteTextView{rows.producer_id});
            values.emplace_back(SqliteTextView{rows.scope});
            values.emplace_back(SqliteTextView{rows.producer_version});
            values.emplace_back(SqliteTextView{rows.read_set_fingerprint});
            values.emplace_back(*source_space_id);
            // TEXT affinity keeps the existing decimal-text representation while avoiding a temporary string for
            // every ordinary 64-bit address. The helper preserves the full unsigned range for high-bit addresses.
            values.emplace_back(sqlite_integer_or_text(reference.source.offset));
            values.emplace_back(packed_reference_address_key(reference.source.offset));
            values.emplace_back(target_space_id);
            if (reference.target) {
                values.emplace_back(sqlite_integer_or_text(reference.target->offset));
                values.emplace_back(packed_reference_address_key(reference.target->offset));
            } else {
                values.emplace_back(empty_text);
                values.emplace_back(std::vector<std::byte>{});
            }
            values.emplace_back(SqliteTextView{reference.target_entity
                                                   ? std::string_view{reference.target_entity->value()}
                                                   : empty_text.value});
            if (reference.operand_index)
                values.emplace_back(static_cast<std::int64_t>(*reference.operand_index));
            else
                values.emplace_back(empty_text);
            values.emplace_back(static_cast<std::int64_t>(std::to_underlying(reference.kind)));
            values.emplace_back(SqliteTextView{core::reference_origin_name(reference.origin)});
            values.emplace_back(SqliteTextView{core::reference_location_kind_name(reference.location_kind)});
            values.emplace_back(static_cast<std::int64_t>(reference.offset.has_value()));
            if (reference.offset)
                values.emplace_back(*reference.offset);
            else
                values.emplace_back(empty_text);
            values.emplace_back(static_cast<std::int64_t>(reference.shift.has_value()));
            if (reference.shift)
                values.emplace_back(static_cast<std::int64_t>(*reference.shift));
            else
                values.emplace_back(empty_text);
            values.emplace_back(SqliteTextView{reference.location_name});
            values.emplace_back(static_cast<std::int64_t>(reference.primary));
            values.emplace_back(static_cast<std::int64_t>(reference.source_reference));
            values.emplace_back(static_cast<std::int64_t>(flow_present));
            values.emplace_back(SqliteTextView{flow_present ? reference.flow_override->address.space.name()
                                                            : std::string_view{}});
            if (flow_present)
                values.emplace_back(sqlite_integer_or_text(reference.flow_override->address.offset));
            else
                values.emplace_back(empty_text);
            values.emplace_back(SqliteTextView{flow_present ? std::string_view{reference.flow_override->kind}
                                                            : std::string_view{}});
            values.emplace_back(static_cast<std::int64_t>(flow_target_present));
            values.emplace_back(SqliteTextView{flow_target_present
                                                   ? reference.flow_override->target->space.name()
                                                   : std::string_view{}});
            if (flow_target_present)
                values.emplace_back(sqlite_integer_or_text(reference.flow_override->target->offset));
            else
                values.emplace_back(empty_text);
            if (reference.stack_offset)
                values.emplace_back(*reference.stack_offset);
            else
                values.emplace_back(empty_text);
            values.emplace_back(static_cast<std::int64_t>(reference.external));
            values.emplace_back(static_cast<std::int64_t>(reference.entry_point));
            values.emplace_back(static_cast<std::int64_t>(std::to_underlying(reference.access)));
            values.emplace_back(SqliteTextView{reference.provenance});
            values.emplace_back(sqlite_integer_or_text(event.global_sequence));
            values.emplace_back(sqlite_integer_or_text(order_index_offset + static_cast<std::uint64_t>(row_index)));
            ++inserted_rows;
        }
        if (inserted_rows != 0U) {
            if (const auto inserted = connection.execute_cached(insert_sql(inserted_rows), values); !inserted)
                return std::unexpected(inserted.error());
        }
    }
    return {};
}

/// Removes only the prior compact-import reference owner before a replacement migration snapshot is materialized.
/// @param connection SQLite projection connection inside the committed migration event transaction.
/// @return Success after stale imported rows and hidden owner state are removed, or the first SQLite error.
[[nodiscard]] core::Result<void> clear_migration_reference_projection(SqliteConnection& connection) {
    constexpr std::string_view owner{"project_migration"};
    const std::vector<std::string> owner_values{std::string{owner}};
    for (const auto sql : {"DELETE FROM references_projection WHERE producer_id=?;",
                           "DELETE FROM reference_scope_heads WHERE producer_id=?;",
                           "DELETE FROM reference_set_parts WHERE producer_id=?;"}) {
        if (const auto removed = connection.execute_cached(sql, owner_values); !removed)
            return std::unexpected(removed.error());
    }
    return {};
}

/// Adds one normalized external-project relation without expanding the compact event log into per-reference events.
/// @param connection SQLite projection connection inside the committed migration event transaction.
/// @param event The single durable snapshot event that owns the complete imported relationship set.
/// @param reference One validated provider-neutral relation decoded from the migration snapshot object.
/// @return Success after the indexed reference row is inserted, or a persistence diagnostic.
[[nodiscard]] core::Result<void> persist_migration_references(
    SqliteConnection& connection, const core::events::EventEnvelope& event,
    std::vector<core::Reference> references, std::uint64_t order_index_offset) {
    if (references.empty())
        return {};
    core::events::AnalyzerReferenceSet rows;
    rows.scope = event.event_id.value();
    rows.producer_id = "project_migration";
    rows.producer_version = "1";
    rows.read_set_fingerprint = event.event_id.value();
    rows.references = std::move(references);
    return persist_reference_rows(connection, event, rows, {}, order_index_offset);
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
    if (const auto removed_head = connection.execute_cached(
            "DELETE FROM reference_scope_heads WHERE producer_id=? AND resource_scope=?;", owner_values);
        !removed_head)
        return std::unexpected(removed_head.error());
    if (const auto removed_parts = connection.execute_cached(
            "DELETE FROM reference_set_parts WHERE producer_id=? AND resource_scope=?;", owner_values);
        !removed_parts)
        return std::unexpected(removed_parts.error());
    if (const auto removed = connection.execute_cached(
            "DELETE FROM references_projection WHERE producer_id=? AND resource_scope=?;", owner_values);
        !removed)
        return std::unexpected(removed.error());
    return persist_reference_rows(connection, event, *replacement, {});
}

/// Stages one reference-set part while leaving the currently active producer scope visible to queries.
/// @param connection Open SQLite connection inside the caller's event transaction.
/// @param event Committed part event whose payload digest and ordering are recorded for manifest validation.
/// @return Success after the hidden rows and part metadata are stored, or a diagnostic that rolls back this event.
[[nodiscard]] core::Result<void> persist_analyzer_reference_set_part(
    SqliteConnection& connection, const core::events::EventEnvelope& event) {
    const auto part = core::events::decode_analyzer_reference_set_part(
        event.event_type, event.schema_version, event.payload);
    if (!part)
        return std::unexpected(part.error());
    if (event.source_service != "legacy_analysis" || event.aggregate_kind != "analyzer_reference_set")
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt,
            "SQLite received an analyzer reference-set part from an unexpected source or aggregate family"));

    if (part->part_index == 0U) {
        // Starting a new run drops abandoned hidden rows for this owner while preserving the active generation.
        const std::vector<std::string> stale_values{part->rows.producer_id, part->rows.scope,
                                                    part->rows.producer_id, part->rows.scope};
        if (const auto removed = connection.execute_cached(
                "DELETE FROM references_projection WHERE producer_id=? AND resource_scope=? AND set_id<>"
                "COALESCE((SELECT active_set_id FROM reference_scope_heads WHERE producer_id=? AND resource_scope=?),'');",
                stale_values);
            !removed)
            return std::unexpected(removed.error());
        if (const auto removed = connection.execute_cached(
                "DELETE FROM reference_set_parts WHERE producer_id=? AND resource_scope=? AND set_id<>"
                "COALESCE((SELECT active_set_id FROM reference_scope_heads WHERE producer_id=? AND resource_scope=?),'');",
                stale_values);
            !removed)
            return std::unexpected(removed.error());
    } else {
        const std::vector<std::string> first_part_values{part->set_id, part->rows.producer_id, part->rows.scope};
        const auto first_part = connection.scalar_u64(
            "SELECT COUNT(*) FROM reference_set_parts WHERE set_id=? AND producer_id=? AND resource_scope=? "
            "AND part_index=0;",
            first_part_values);
        if (!first_part)
            return std::unexpected(first_part.error());
        if (*first_part == 0U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Analyzer reference-set part arrived before its publication's first part"));
    }

    const std::vector<std::string> part_values{part->set_id, part->rows.producer_id, part->rows.scope};
    const auto prior_part_count = connection.scalar_u64(
        "SELECT COUNT(*) FROM reference_set_parts WHERE set_id=? AND producer_id=? AND resource_scope=?;",
        part_values);
    if (!prior_part_count)
        return std::unexpected(prior_part_count.error());
    if (*prior_part_count != 0U) {
        const auto metadata = connection.query_text_rows(
            "SELECT part_count,producer_version,read_set_fingerprint FROM reference_set_parts "
            "WHERE set_id=? AND producer_id=? AND resource_scope=? LIMIT 1;",
            part_values);
        if (!metadata)
            return std::unexpected(metadata.error());
        if (metadata->size() != 1U || metadata->front().size() != 3U ||
            metadata->front()[0] != std::to_string(part->part_count) ||
            metadata->front()[1] != part->rows.producer_version ||
            metadata->front()[2] != part->rows.read_set_fingerprint)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Analyzer reference-set parts disagree about their declared publication metadata"));
    }

    const auto payload_sha256 = core::sha256_digest_hex(event.payload);
    const std::vector<SqliteParameter> metadata_values{
        part->set_id,
        part->rows.producer_id,
        part->rows.scope,
        part->rows.producer_version,
        part->rows.read_set_fingerprint,
        static_cast<std::int64_t>(part->part_index),
        static_cast<std::int64_t>(part->part_count),
        static_cast<std::int64_t>(part->rows.references.size()),
        payload_sha256};
    if (const auto inserted = connection.execute_cached(
            "INSERT INTO reference_set_parts(set_id,producer_id,resource_scope,producer_version,read_set_fingerprint,"
            "part_index,part_count,row_count,payload_sha256) VALUES(?,?,?,?,?,?,?,?,?);",
            metadata_values);
        !inserted)
        return std::unexpected(inserted.error());
    return persist_reference_rows(connection, event, part->rows, part->set_id);
}

/// Stages consecutive parts together so one SQLite multi-row statement may span event boundaries.
/// @param connection Open SQLite connection inside the caller's event transaction.
/// @param events Consecutive ordered part envelopes from one bounded event batch.
/// @return Success after every part and reference row is staged, or the first validation/SQLite error.
[[nodiscard]] core::Result<void> persist_analyzer_reference_set_part_batch(
    SqliteConnection& connection, std::span<const core::events::EventEnvelope* const> events) {
    if (events.empty())
        return {};

    constexpr std::size_t reference_columns{38U};
    // These publication fields are invariant across the bounded event batch and use shared numbered placeholders.
    constexpr std::size_t reference_stable_columns{6U};
    constexpr std::size_t reference_row_columns{reference_columns - reference_stable_columns};
    constexpr std::size_t maximum_reference_rows_per_insert{1024U};
    constexpr std::size_t maximum_part_rows_per_insert{256U};
    const auto variable_limit = std::max<std::size_t>(1U, connection.variable_limit());
    if (variable_limit < reference_columns || variable_limit < 9U)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::projection_failure,
            "SQLite bind-variable limit is too small for a reference-set part batch"));
    const auto reference_rows_per_insert = std::max<std::size_t>(
        1U, std::min(maximum_reference_rows_per_insert,
                     (variable_limit - reference_stable_columns) / reference_row_columns));
    const auto parts_per_insert = std::max<std::size_t>(
        1U, std::min(maximum_part_rows_per_insert, variable_limit / 9U));

    std::array<std::string, maximum_reference_rows_per_insert + 1U> reference_insert_sql;
    const auto reference_sql = [&](std::size_t row_count) -> const std::string& {
        auto& sql = reference_insert_sql[row_count];
        if (!sql.empty())
            return sql;
        sql = "INSERT INTO references_projection(set_id,entity_id,producer_id,resource_scope,producer_version,"
              "read_set_fingerprint,source_space_id,source_address,source_address_key,target_space_id,target_address,"
              "target_address_key,target_entity,operand_index,kind,origin,location_kind,offset_present,"
              "reference_offset,shift_present,reference_shift,location_name,primary_reference,source_reference,"
              "flow_override_present,flow_override_space,flow_override_address,flow_override_kind,"
              "flow_override_target_present,flow_override_target_space,flow_override_target_address,stack_offset,"
              "external,entry_point,access,provenance,order_sequence,order_index) VALUES ";
        std::size_t next_row_parameter = reference_stable_columns + 1U;
        const auto append_parameter = [&](std::size_t parameter) {
            sql.push_back('?');
            sql.append(std::to_string(parameter));
        };
        for (std::size_t row{}; row < row_count; ++row) {
            if (row != 0U)
                sql.push_back(',');
            sql.push_back('(');
            for (std::size_t column{}; column < reference_columns; ++column) {
                if (column != 0U)
                    sql.push_back(',');
                switch (column) {
                case 0U: append_parameter(1U); break;  // set_id
                case 2U: append_parameter(2U); break;  // producer_id
                case 3U: append_parameter(3U); break;  // resource_scope
                case 4U: append_parameter(4U); break;  // producer_version
                case 5U: append_parameter(5U); break;  // read_set_fingerprint
                case 35U: append_parameter(6U); break; // provenance
                default: append_parameter(next_row_parameter++); break;
                }
            }
            sql.push_back(')');
        }
        sql.push_back(';');
        return sql;
    };
    std::array<std::string, maximum_part_rows_per_insert + 1U> part_insert_sql;
    const auto part_sql = [&](std::size_t row_count) -> const std::string& {
        auto& sql = part_insert_sql[row_count];
        if (!sql.empty())
            return sql;
        sql = "INSERT INTO reference_set_parts(set_id,producer_id,resource_scope,producer_version,read_set_fingerprint,"
              "part_index,part_count,row_count,payload_sha256) VALUES ";
        for (std::size_t row{}; row < row_count; ++row) {
            if (row != 0U)
                sql.push_back(',');
            sql.append("(?,?,?,?,?,?,?,?,?)");
        }
        sql.push_back(';');
        return sql;
    };

    std::vector<SqliteParameter> reference_values;
    reference_values.reserve(reference_stable_columns + reference_rows_per_insert * reference_row_columns);
    std::vector<SqliteParameter> part_values;
    part_values.reserve(parts_per_insert * 9U);
    std::size_t pending_reference_rows{};
    std::size_t pending_parts{};

    const auto flush_references = [&]() -> core::Result<void> {
        if (pending_reference_rows == 0U)
            return {};
        const auto inserted = connection.execute_cached(reference_sql(pending_reference_rows), reference_values);
        if (!inserted)
            return std::unexpected(inserted.error());
        reference_values.clear();
        pending_reference_rows = 0U;
        return {};
    };
    const auto flush_parts = [&]() -> core::Result<void> {
        if (pending_parts == 0U)
            return {};
        const auto inserted = connection.execute_cached(part_sql(pending_parts), part_values);
        if (!inserted)
            return std::unexpected(inserted.error());
        part_values.clear();
        pending_parts = 0U;
        return {};
    };

    std::optional<std::string> current_set_id;
    std::optional<std::size_t> previous_part_index;
    std::optional<std::size_t> current_part_count;
    std::string current_producer;
    std::string current_scope;
    std::string current_producer_version;
    std::string current_read_set_fingerprint;
    std::string current_provenance;
    constexpr SqliteTextView empty_text{std::string_view{}};
    const auto append_values = [](std::vector<SqliteParameter>& output, auto&&... values) {
        (output.emplace_back(std::forward<decltype(values)>(values)), ...);
    };
    for (const auto* event : events) {
        if (event == nullptr)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "SQLite received a null reference-set part event"));
        const auto part = core::events::decode_analyzer_reference_set_part(
            event->event_type, event->schema_version, event->payload);
        if (!part)
            return std::unexpected(part.error());
        if (event->source_service != "legacy_analysis" || event->aggregate_kind != "analyzer_reference_set")
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "SQLite received an analyzer reference-set part from an unexpected source or aggregate family"));

        if (!current_set_id || *current_set_id != part->set_id || current_producer != part->rows.producer_id ||
            current_scope != part->rows.scope) {
            if (const auto references = flush_references(); !references)
                return references;
            if (const auto parts = flush_parts(); !parts)
                return parts;
            current_set_id = part->set_id;
            current_producer = part->rows.producer_id;
            current_scope = part->rows.scope;
            current_part_count = part->part_count;
            current_producer_version = part->rows.producer_version;
            current_read_set_fingerprint = part->rows.read_set_fingerprint;
            current_provenance = core::events::analyzer_reference_provenance(current_scope, current_producer);
            previous_part_index.reset();

            if (part->part_index != 0U) {
                // Parts can span several projection transactions. Validate the prior committed part zero once at the
                // start of this run, instead of doing two indexed COUNT/metadata queries for every part.
                const std::vector<std::string> first_part_values{part->set_id, part->rows.producer_id,
                                                                 part->rows.scope};
                const auto first_part = connection.query_text_rows(
                    "SELECT part_count,producer_version,read_set_fingerprint FROM reference_set_parts "
                    "WHERE set_id=? AND producer_id=? AND resource_scope=? AND part_index=0 LIMIT 1;",
                    first_part_values);
                if (!first_part)
                    return std::unexpected(first_part.error());
                if (first_part->size() != 1U || first_part->front().size() != 3U ||
                    first_part->front()[0] != std::to_string(part->part_count) ||
                    first_part->front()[1] != part->rows.producer_version ||
                    first_part->front()[2] != part->rows.read_set_fingerprint)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Analyzer reference-set part arrived before a matching publication's first part"));
            }
        }
        if (part->part_count != *current_part_count ||
            part->rows.producer_version != current_producer_version ||
            part->rows.read_set_fingerprint != current_read_set_fingerprint)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Analyzer reference-set parts disagree about their declared publication metadata"));
        if (previous_part_index && part->part_index != *previous_part_index + 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Consecutive analyzer reference-set parts are not in increasing part order"));
        previous_part_index = part->part_index;

        if (part->part_index == 0U) {
            // A new publication retires stale hidden rows once, without probing the parts table for every part.
            const std::vector<std::string> stale_values{part->rows.producer_id, part->rows.scope,
                                                        part->rows.producer_id, part->rows.scope};
            if (const auto removed = connection.execute_cached(
                    "DELETE FROM references_projection WHERE producer_id=? AND resource_scope=? AND set_id<>"
                    "COALESCE((SELECT active_set_id FROM reference_scope_heads WHERE producer_id=? AND resource_scope=?),'');",
                    stale_values);
                !removed)
                return std::unexpected(removed.error());
            if (const auto removed = connection.execute_cached(
                    "DELETE FROM reference_set_parts WHERE producer_id=? AND resource_scope=? AND set_id<>"
                    "COALESCE((SELECT active_set_id FROM reference_scope_heads WHERE producer_id=? AND resource_scope=?),'');",
                    stale_values);
                !removed)
                return std::unexpected(removed.error());
        }

        const auto payload_sha256 = core::sha256_digest_hex(event->payload);
        append_values(
            part_values, SqliteTextView{*current_set_id}, SqliteTextView{current_producer},
            SqliteTextView{current_scope}, SqliteTextView{current_producer_version},
            SqliteTextView{current_read_set_fingerprint}, static_cast<std::int64_t>(part->part_index),
            static_cast<std::int64_t>(part->part_count), static_cast<std::int64_t>(part->rows.references.size()),
            payload_sha256);
        ++pending_parts;
        if (pending_parts >= parts_per_insert) {
            if (const auto inserted = flush_parts(); !inserted)
                return inserted;
        }

        for (std::size_t row_index{}; row_index < part->rows.references.size(); ++row_index) {
            const auto& reference = part->rows.references[row_index];
            if (reference.kind == core::ReferenceKind::fallthrough &&
                reference.origin != core::ReferenceOrigin::user_defined)
                continue;
            const auto source_space_id = ensure_reference_address_space_id(connection, reference.source.space.name());
            if (!source_space_id)
                return std::unexpected(source_space_id.error());
            std::int64_t target_space_id{};
            if (reference.target) {
                const auto target = ensure_reference_address_space_id(connection, reference.target->space.name());
                if (!target)
                    return std::unexpected(target.error());
                target_space_id = *target;
            }
            const bool flow_present = reference.flow_override.has_value();
            const bool flow_target_present = flow_present && reference.flow_override->target.has_value();
            if (pending_reference_rows == 0U) {
                // Bind the six owner/provenance values once for all numbered placeholders in this SQL batch.
                append_values(reference_values, SqliteTextView{*current_set_id}, SqliteTextView{current_producer},
                              SqliteTextView{current_scope}, SqliteTextView{current_producer_version},
                              SqliteTextView{current_read_set_fingerprint}, SqliteTextView{current_provenance});
            }
            append_values(
                reference_values,
                reference.id.value(),
                *source_space_id,
                sqlite_integer_or_text(reference.source.offset),
                packed_reference_address_key(reference.source.offset),
                target_space_id,
                reference.target ? sqlite_integer_or_text(reference.target->offset) : SqliteParameter{empty_text},
                reference.target ? SqliteParameter{packed_reference_address_key(reference.target->offset)}
                                 : SqliteParameter{std::vector<std::byte>{}},
                reference.target_entity ? SqliteParameter{std::string{reference.target_entity->value()}}
                                        : SqliteParameter{empty_text},
                reference.operand_index ? SqliteParameter{static_cast<std::int64_t>(*reference.operand_index)}
                                        : SqliteParameter{empty_text},
                static_cast<std::int64_t>(std::to_underlying(reference.kind)),
                SqliteTextView{core::reference_origin_name(reference.origin)},
                SqliteTextView{core::reference_location_kind_name(reference.location_kind)},
                static_cast<std::int64_t>(reference.offset.has_value()),
                reference.offset ? SqliteParameter{*reference.offset} : SqliteParameter{empty_text},
                static_cast<std::int64_t>(reference.shift.has_value()),
                reference.shift ? SqliteParameter{static_cast<std::int64_t>(*reference.shift)}
                                : SqliteParameter{empty_text},
                reference.location_name,
                static_cast<std::int64_t>(reference.primary),
                static_cast<std::int64_t>(reference.source_reference),
                static_cast<std::int64_t>(flow_present),
                flow_present ? SqliteParameter{std::string{reference.flow_override->address.space.name()}}
                             : SqliteParameter{empty_text},
                flow_present ? sqlite_integer_or_text(reference.flow_override->address.offset)
                             : SqliteParameter{empty_text},
                flow_present ? SqliteParameter{reference.flow_override->kind} : SqliteParameter{empty_text},
                static_cast<std::int64_t>(flow_target_present),
                flow_target_present
                    ? SqliteParameter{std::string{reference.flow_override->target->space.name()}}
                                    : SqliteParameter{empty_text},
                flow_target_present ? sqlite_integer_or_text(reference.flow_override->target->offset)
                                    : SqliteParameter{empty_text},
                reference.stack_offset ? SqliteParameter{*reference.stack_offset} : SqliteParameter{empty_text},
                static_cast<std::int64_t>(reference.external),
                static_cast<std::int64_t>(reference.entry_point),
                static_cast<std::int64_t>(std::to_underlying(reference.access)),
                sqlite_integer_or_text(event->global_sequence),
                sqlite_integer_or_text(static_cast<std::uint64_t>(row_index)));
            ++pending_reference_rows;
            if (pending_reference_rows >= reference_rows_per_insert) {
                if (const auto inserted = flush_references(); !inserted)
                    return inserted;
            }
        }
    }
    if (const auto references = flush_references(); !references)
        return references;
    return flush_parts();
}

/// Verifies a complete set and atomically switches its producer/scope head to the staged generation.
/// @param connection Open SQLite connection inside the caller's event transaction.
/// @param event Committed manifest whose ordered part digests must match all staged rows.
/// @return Success after one active-head update and old-generation removal, or a diagnostic that rolls back the switch.
[[nodiscard]] core::Result<void> persist_analyzer_reference_set_manifest(
    SqliteConnection& connection, const core::events::EventEnvelope& event) {
    const auto manifest = core::events::decode_analyzer_reference_set_manifest(
        event.event_type, event.schema_version, event.payload);
    if (!manifest)
        return std::unexpected(manifest.error());
    if (event.source_service != "legacy_analysis" || event.aggregate_kind != "analyzer_reference_set")
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt,
            "SQLite received an analyzer reference-set manifest from an unexpected source or aggregate family"));

    const std::vector<std::string> scope_values{manifest->set_id, manifest->producer_id, manifest->scope};
    const auto parts = connection.query_text_rows(
        "SELECT part_index,part_count,row_count,payload_sha256,producer_version,read_set_fingerprint "
        "FROM reference_set_parts WHERE set_id=? AND producer_id=? AND resource_scope=? ORDER BY part_index;",
        scope_values);
    if (!parts)
        return std::unexpected(parts.error());
    if (parts->size() != manifest->part_payload_sha256.size())
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt,
            "Analyzer reference-set manifest does not have every declared part"));

    std::uint64_t row_count{};
    for (std::size_t index = 0; index < parts->size(); ++index) {
        const auto& part = (*parts)[index];
        if (part.size() != 6U || part[0] != std::to_string(index) ||
            part[1] != std::to_string(parts->size()) || part[3] != manifest->part_payload_sha256[index] ||
            part[4] != manifest->producer_version || part[5] != manifest->read_set_fingerprint)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Analyzer reference-set manifest part order, digest, or producer metadata is invalid"));
        std::uint64_t part_rows{};
        const auto [end, error] = std::from_chars(part[2].data(), part[2].data() + part[2].size(), part_rows);
        if (error != std::errc{} || end != part[2].data() + part[2].size() ||
            part_rows > core::events::maximum_analyzer_reference_set_part_rows ||
            row_count > std::numeric_limits<std::uint64_t>::max() - part_rows)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Analyzer reference-set manifest contains an invalid staged row count"));
        row_count += part_rows;
    }
    if (row_count != manifest->reference_count)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt,
            "Analyzer reference-set manifest row count does not match its staged parts"));

    const std::vector<SqliteParameter> head_values{manifest->producer_id, manifest->scope, manifest->set_id};
    if (const auto activated = connection.execute_cached(
            "INSERT INTO reference_scope_heads(producer_id,resource_scope,active_set_id) VALUES(?,?,?) "
            "ON CONFLICT(producer_id,resource_scope) DO UPDATE SET active_set_id=excluded.active_set_id;",
            head_values);
        !activated)
        return std::unexpected(activated.error());
    // The event transaction hides the head change and old-row deletion from readers as one logical publication.
    if (const auto removed = connection.execute_cached(
            "DELETE FROM references_projection WHERE producer_id=? AND resource_scope=? AND set_id<>?;",
            head_values);
        !removed)
        return std::unexpected(removed.error());
    if (const auto removed = connection.execute_cached(
            "DELETE FROM reference_set_parts WHERE producer_id=? AND resource_scope=? AND set_id<>?;",
            head_values);
        !removed)
        return std::unexpected(removed.error());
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
    const auto source_space_id = ensure_reference_address_space_id(connection, source_space);
    if (!source_space_id)
        return std::unexpected(source_space_id.error());
    const auto packed_source_key = packed_reference_address_key(parsed_address);
    const std::vector<SqliteParameter> delete_values{"listing_flow_projection", *source_space_id, packed_source_key};
    if (const auto removed = connection.execute_cached(
            "DELETE FROM references_projection WHERE producer_id=? AND source_space_id=? AND source_address_key=?;",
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
    const auto target_space_id = ensure_reference_address_space_id(connection, flow_target_space);
    if (!target_space_id)
        return std::unexpected(target_space_id.error());
    const auto packed_target_key = packed_reference_address_key(parsed_target);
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
        "", identity, "listing_flow_projection", std::string{source_space} + ":" + address_key, "1", "",
        *source_space_id, address_key, packed_source_key, *target_space_id, target_key, packed_target_key, "", "",
        std::to_string(std::to_underlying(*kind)), "default",
        "memory", std::int64_t{0}, "", std::int64_t{0}, "", "", std::int64_t{1}, std::int64_t{0},
        std::int64_t{0}, "", "", "", std::int64_t{0}, "", "", "", std::int64_t{0}, std::int64_t{0},
        std::string{std::to_string(std::to_underlying(core::ReferenceAccess::unspecified))}, std::string{provenance},
        sqlite_integer_or_text(std::to_string(sequence)), std::int64_t{0}};
    const auto written = connection.execute_cached(
        "INSERT INTO references_projection(set_id,entity_id,producer_id,resource_scope,producer_version,"
        "read_set_fingerprint,source_space_id,source_address,source_address_key,target_space_id,target_address,"
        "target_address_key,target_entity,"
        "operand_index,kind,origin,location_kind,offset_present,reference_offset,shift_present,reference_shift,"
        "location_name,primary_reference,source_reference,flow_override_present,flow_override_space,"
        "flow_override_address,flow_override_kind,flow_override_target_present,flow_override_target_space,"
        "flow_override_target_address,stack_offset,external,entry_point,access,provenance,order_sequence,order_index) "
        "VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?);",
        values);
    if (!written)
        return std::unexpected(written.error());
    return {};
}

/// Carries one decoded instruction boundary and its optional direct-flow target into the bounded chunk writer.
struct ListingFlowReferenceInput final {
    /// Named address space containing the source instruction.
    std::string_view source_space;
    /// Unsigned source offset already decoded from the immutable chunk record.
    std::uint64_t source_address{};
    /// Decoded control-flow classification already validated by the chunk writer or legacy snapshot parser.
    core::FlowKind flow_kind{core::FlowKind::none};
    /// Optional direct destination already decoded from the immutable chunk record.
    std::optional<core::Address> target;
};

/// Streams migration-derived direct flows into bounded multi-row SQLite writes without retaining prior instructions.
/// @details A caller may append one instruction at a time across many non-overlapping chunks. The writer retains at
/// most one SQLite-sized flow batch and a sparse address-space ID cache; it does not stage the project listing in RAM.
class MigrationListingFlowReferenceBatchWriter final {
public:
    /// Creates a writer whose retained flow batch is capped by SQLite's active variable limit.
    /// @param connection Open SQLite connection inside the enclosing migration transaction.
    explicit MigrationListingFlowReferenceBatchWriter(SqliteConnection& connection,
                                                       bool replace_existing_rows = true)
        : connection_{connection}, replace_existing_rows_{replace_existing_rows} {
        const auto variable_limit = std::max<std::size_t>(1U, connection_.variable_limit());
        rows_per_insert_ = std::max<std::size_t>(1U, std::min(maximum_insert_rows, variable_limit / reference_columns));
        rows_per_delete_ = std::max<std::size_t>(1U, std::min(maximum_insert_rows, variable_limit - 1U));
        rows_.reserve(rows_per_insert_);
        source_rows_.reserve(rows_per_delete_);
        address_space_ids_.reserve(4U);
    }

    /// Adds one instruction's optional direct flow to the bounded migration INSERT buffer.
    /// @param input One decoded instruction boundary and optional direct-flow target.
    /// @param provenance Event producer retained by the caller through finish().
    /// @param sequence Event sequence that owns this instruction's immutable chunk.
    /// @return Success after validation and any required bounded flush.
    [[nodiscard]] core::Result<void> append(const ListingFlowReferenceInput& input, std::string_view provenance,
                                            std::uint64_t sequence) {
        if (input.source_space.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Listing reference has an empty source address space"));
        if (std::to_underlying(input.flow_kind) > std::to_underlying(core::FlowKind::return_op))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Listing reference has an unsupported flow kind"));

        std::optional<std::int64_t> source_id;
        if (replace_existing_rows_) {
            auto resolved = address_space_id(input.source_space);
            if (!resolved)
                return std::unexpected(resolved.error());
            source_id = *resolved;
            source_rows_.push_back(SourceRow{*resolved, packed_reference_address_key(input.source_address)});
            if (source_rows_.size() >= rows_per_delete_) {
                if (const auto deleted = flush_deletes(); !deleted)
                    return deleted;
            }
        }

        std::optional<core::ReferenceKind> reference_kind;
        switch (input.flow_kind) {
            case core::FlowKind::branch:
                reference_kind = core::ReferenceKind::unconditional_jump;
                break;
            case core::FlowKind::conditional_branch:
                reference_kind = core::ReferenceKind::conditional_jump;
                break;
            case core::FlowKind::conditional_call:
                reference_kind = core::ReferenceKind::conditional_call;
                break;
            case core::FlowKind::call:
                reference_kind = core::ReferenceKind::unconditional_call;
                break;
            case core::FlowKind::none:
            case core::FlowKind::indirect_branch:
            case core::FlowKind::indirect_call:
            case core::FlowKind::return_op:
                break;
        }
        if (!reference_kind || !input.target)
            return {};

        const auto target_space = input.target->space.name();
        if (target_space.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Listing reference target has no address space"));
        const auto target_id = address_space_id(target_space);
        if (!target_id)
            return std::unexpected(target_id.error());
        if (!source_id) {
            auto resolved = address_space_id(input.source_space);
            if (!resolved)
                return std::unexpected(resolved.error());
            source_id = *resolved;
        }

        Row row;
        row.source_space_id = *source_id;
        row.target_space_id = *target_id;
        row.source_decimal = std::to_string(input.source_address);
        row.target_decimal = std::to_string(input.target->offset);
        row.source_key = packed_reference_address_key(input.source_address);
        row.target_key = packed_reference_address_key(input.target->offset);
        row.resource_scope = std::string{input.source_space} + ":" + row.source_decimal;
        row.normalized_kind = core::reference_kind_name(*reference_kind);
        std::ranges::replace(row.normalized_kind, '_', '-');
        row.kind_value = std::to_string(std::to_underlying(*reference_kind));
        row.identity = "listing-flow-reference.v1:";
        append_identity_component(row.identity, input.source_space);
        append_identity_component(row.identity, row.source_decimal);
        append_identity_component(row.identity, row.normalized_kind);
        append_identity_component(row.identity, target_space);
        append_identity_component(row.identity, row.target_decimal);
        row.provenance = provenance;
        row.sequence = sequence;
        rows_.push_back(std::move(row));
        if (rows_.size() >= rows_per_insert_)
            return flush();
        return {};
    }

    /// Flushes the final partial statement after every input chunk has been visited.
    /// @return Success after the remaining direct flows are inserted atomically.
    [[nodiscard]] core::Result<void> finish() {
        if (const auto deleted = flush_deletes(); !deleted)
            return deleted;
        return flush();
    }

    /// Reports how many direct-flow facts this writer has successfully handed to SQLite.
    [[nodiscard]] std::uint64_t persisted_flow_count() const noexcept { return persisted_flow_count_; }

private:
    struct Row final {
        std::int64_t source_space_id{};
        std::int64_t target_space_id{};
        std::string source_decimal;
        std::string target_decimal;
        std::array<std::byte, sizeof(std::uint64_t)> source_key{};
        std::array<std::byte, sizeof(std::uint64_t)> target_key{};
        std::string resource_scope;
        std::string identity;
        std::string normalized_kind;
        std::string kind_value;
        std::string_view provenance;
        std::uint64_t sequence{};
    };

    struct SourceRow final {
        std::int64_t space_id{};
        std::array<std::byte, sizeof(std::uint64_t)> address_key{};
    };

    static constexpr std::size_t reference_columns{38U};
    static constexpr std::size_t maximum_insert_rows{1024U};
    static constexpr std::size_t maximum_cached_address_spaces{16U};

    static void append_identity_component(std::string& identity, std::string_view component) {
        identity += std::to_string(component.size());
        identity.push_back(':');
        identity.append(component);
    }

    [[nodiscard]] core::Result<std::int64_t> address_space_id(std::string_view name) {
        const auto found = address_space_ids_.find(std::string{name});
        if (found != address_space_ids_.end())
            return found->second;
        auto resolved = ensure_reference_address_space_id(connection_, name);
        if (!resolved)
            return std::unexpected(resolved.error());
        if (address_space_ids_.size() >= maximum_cached_address_spaces)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Migration listing reference batch exceeded its bounded address-space cache"));
        address_space_ids_.emplace(name, *resolved);
        return *resolved;
    }

    [[nodiscard]] core::Result<void> flush_deletes() {
        if (source_rows_.empty())
            return {};
        std::unordered_map<std::int64_t, std::vector<std::array<std::byte, sizeof(std::uint64_t)>>> by_space;
        by_space.reserve(address_space_ids_.size());
        for (const auto& row : source_rows_)
            by_space[row.space_id].push_back(row.address_key);
        for (const auto& [space_id, addresses] : by_space) {
            std::string sql{"DELETE FROM references_projection WHERE producer_id='listing_flow_projection' "
                            "AND source_space_id=? AND source_address_key IN ("};
            sql.reserve(sql.size() + addresses.size() * 2U);
            for (std::size_t index{}; index < addresses.size(); ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql.push_back('?');
            }
            sql += ");";
            std::vector<SqliteParameter> values;
            values.reserve(addresses.size() + 1U);
            values.emplace_back(space_id);
            for (const auto& address : addresses)
                values.emplace_back(address);
            if (const auto removed = connection_.execute_cached(sql, values); !removed)
                return std::unexpected(removed.error());
        }
        source_rows_.clear();
        return {};
    }

    [[nodiscard]] core::Result<void> flush() {
        if (rows_.empty())
            return {};
        if (const auto deleted = flush_deletes(); !deleted)
            return deleted;
        std::string sql{
            "INSERT INTO references_projection(set_id,entity_id,producer_id,resource_scope,producer_version,"
            "read_set_fingerprint,source_space_id,source_address,source_address_key,target_space_id,target_address,"
            "target_address_key,target_entity,operand_index,kind,origin,location_kind,offset_present,reference_offset,"
            "shift_present,reference_shift,location_name,primary_reference,source_reference,flow_override_present,"
            "flow_override_space,flow_override_address,flow_override_kind,flow_override_target_present,"
            "flow_override_target_space,flow_override_target_address,stack_offset,external,entry_point,access,provenance,"
            "order_sequence,order_index) VALUES "};
        sql.reserve(sql.size() + rows_.size() * 96U);
        for (std::size_t row{}; row < rows_.size(); ++row) {
            if (row != 0U)
                sql.push_back(',');
            sql.append("(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)");
        }
        sql.push_back(';');
        std::vector<SqliteParameter> values;
        values.reserve(rows_.size() * reference_columns);
        const std::string access_value = std::to_string(std::to_underlying(core::ReferenceAccess::unspecified));
        for (const auto& row : rows_) {
            values.emplace_back(std::string{});
            values.emplace_back(SqliteTextView{row.identity});
            values.emplace_back(SqliteTextView{"listing_flow_projection"});
            values.emplace_back(SqliteTextView{row.resource_scope});
            values.emplace_back(SqliteTextView{"1"});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(row.source_space_id);
            values.emplace_back(SqliteTextView{row.source_decimal});
            values.emplace_back(row.source_key);
            values.emplace_back(row.target_space_id);
            values.emplace_back(SqliteTextView{row.target_decimal});
            values.emplace_back(row.target_key);
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(SqliteTextView{row.kind_value});
            values.emplace_back(SqliteTextView{"default"});
            values.emplace_back(SqliteTextView{"memory"});
            values.emplace_back(std::int64_t{0});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(std::int64_t{0});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(std::int64_t{1});
            values.emplace_back(std::int64_t{0});
            values.emplace_back(std::int64_t{0});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(std::int64_t{0});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(std::int64_t{0});
            values.emplace_back(std::int64_t{0});
            values.emplace_back(SqliteTextView{access_value});
            values.emplace_back(SqliteTextView{row.provenance});
            values.emplace_back(sqlite_integer_or_text(std::to_string(row.sequence)));
            values.emplace_back(std::int64_t{0});
        }
        const auto inserted = connection_.execute_cached(sql, values);
        if (!inserted)
            return std::unexpected(inserted.error());
        persisted_flow_count_ += static_cast<std::uint64_t>(rows_.size());
        rows_.clear();
        return {};
    }

    SqliteConnection& connection_;
    bool replace_existing_rows_{};
    std::size_t rows_per_insert_{};
    std::size_t rows_per_delete_{};
    std::vector<Row> rows_;
    std::vector<SourceRow> source_rows_;
    std::unordered_map<std::string, std::int64_t> address_space_ids_;
    std::uint64_t persisted_flow_count_{};
};

/// Replaces all direct-flow rows for a bounded listing chunk using batched address deletes and multi-row inserts.
/// @param connection Open SQLite connection inside the listing event transaction.
/// @param inputs All instruction boundaries in one bounded immutable listing chunk.
/// @param provenance Source service that produced the durable chunk event.
/// @param sequence Global event sequence that owns the derived flow facts.
/// @return Success after every instruction's current direct-flow row is replaced atomically.
[[nodiscard]] core::Result<void> persist_listing_flow_reference_batch(
    SqliteConnection& connection, std::span<const ListingFlowReferenceInput> inputs,
    std::string_view provenance, std::uint64_t sequence) {
    struct ParsedFlow final {
        const ListingFlowReferenceInput* input{};
        std::uint64_t source_address{};
        std::uint64_t target_address{};
        std::int64_t source_space_id{};
        std::int64_t target_space_id{};
        std::optional<core::ReferenceKind> reference_kind;
        std::string source_decimal;
        std::string target_decimal;
        std::array<std::byte, sizeof(std::uint64_t)> source_key{};
        std::array<std::byte, sizeof(std::uint64_t)> target_key{};
        std::string resource_scope;
        std::string identity;
        std::string normalized_kind;
        std::string kind_value;
    };
    std::vector<ParsedFlow> rows;
    rows.reserve(inputs.size());
    std::unordered_map<std::string, std::int64_t> address_space_ids;
    address_space_ids.reserve(std::min<std::size_t>(inputs.size() * 2U, 16U));
    const auto address_space_id = [&](std::string_view name) -> core::Result<std::int64_t> {
        if (name.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Listing reference has an empty address-space identity"));
        const auto found = address_space_ids.find(std::string{name});
        if (found != address_space_ids.end())
            return found->second;
        auto resolved = ensure_reference_address_space_id(connection, name);
        if (!resolved)
            return std::unexpected(resolved.error());
        address_space_ids.emplace(std::string{name}, *resolved);
        return *resolved;
    };
    for (const auto& input : inputs) {
        if (input.source_space.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Listing reference has an empty source address space"));
        if (std::to_underlying(input.flow_kind) > std::to_underlying(core::FlowKind::return_op))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Listing reference has an unsupported flow kind"));
        ParsedFlow row;
        row.input = &input;
        row.source_address = input.source_address;
        row.source_key = packed_reference_address_key(input.source_address);
        const auto source_id = address_space_id(input.source_space);
        if (!source_id)
            return std::unexpected(source_id.error());
        row.source_space_id = *source_id;

        switch (input.flow_kind) {
            case core::FlowKind::branch:
                row.reference_kind = core::ReferenceKind::unconditional_jump;
                break;
            case core::FlowKind::conditional_branch:
                row.reference_kind = core::ReferenceKind::conditional_jump;
                break;
            case core::FlowKind::conditional_call:
                row.reference_kind = core::ReferenceKind::conditional_call;
                break;
            case core::FlowKind::call:
                row.reference_kind = core::ReferenceKind::unconditional_call;
                break;
            case core::FlowKind::none:
            case core::FlowKind::indirect_branch:
            case core::FlowKind::indirect_call:
            case core::FlowKind::return_op:
                break;
        }
        if (row.reference_kind && !input.target)
            row.reference_kind.reset();
        if (row.reference_kind) {
            const auto target_space = input.target->space.name();
            if (target_space.empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Listing reference target has no address space"));
            const auto target_id = address_space_id(target_space);
            if (!target_id)
                return std::unexpected(target_id.error());
            row.target_space_id = *target_id;
            row.target_address = input.target->offset;
            row.source_decimal = std::to_string(input.source_address);
            row.target_decimal = std::to_string(input.target->offset);
            row.target_key = packed_reference_address_key(input.target->offset);
            row.resource_scope = std::string{input.source_space} + ":" + row.source_decimal;
            const auto reference_kind = core::reference_kind_name(*row.reference_kind);
            row.normalized_kind = reference_kind;
            std::ranges::replace(row.normalized_kind, '_', '-');
            row.kind_value = std::to_string(std::to_underlying(*row.reference_kind));
            const auto append_component = [](std::string& identity, std::string_view component) {
                identity += std::to_string(component.size());
                identity.push_back(':');
                identity.append(component);
            };
            row.identity = "listing-flow-reference.v1:";
            append_component(row.identity, input.source_space);
            append_component(row.identity, row.source_decimal);
            append_component(row.identity, row.normalized_kind);
            append_component(row.identity, target_space);
            append_component(row.identity, row.target_decimal);
        }
        rows.push_back(std::move(row));
    }

    // One indexed delete replaces the prior row for every source instruction, including non-flow instructions.
    const auto variable_limit = std::max<std::size_t>(1U, connection.variable_limit());
    std::unordered_map<std::int64_t, std::vector<const ParsedFlow*>> sources_by_space;
    sources_by_space.reserve(address_space_ids.size());
    for (const auto& row : rows)
        sources_by_space[row.source_space_id].push_back(&row);
    for (const auto& [space_id, sources] : sources_by_space) {
        const auto rows_per_delete = std::max<std::size_t>(1U, variable_limit > 2U ? variable_limit - 2U : 1U);
        for (std::size_t first{}; first < sources.size(); first += rows_per_delete) {
            const auto count = std::min(rows_per_delete, sources.size() - first);
            std::string sql{"DELETE FROM references_projection WHERE producer_id='listing_flow_projection' "
                            "AND source_space_id=? AND source_address_key IN ("};
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql.push_back('?');
            }
            sql += ");";
            std::vector<SqliteParameter> values;
            values.reserve(count + 1U);
            values.emplace_back(space_id);
            for (std::size_t index{}; index < count; ++index)
                values.emplace_back(sources[first + index]->source_key);
            if (const auto removed = connection.execute_cached(sql, values); !removed)
                return std::unexpected(removed.error());
        }
    }

    constexpr std::size_t reference_columns{38U};
    // Match the analyzer-reference writer: the active SQLite bind limit is the natural cap. A 128-row cap forced
    // thousands of small statements while replaying multi-million-instruction listing chunks.
    constexpr std::size_t maximum_insert_rows{1024U};
    const auto rows_per_insert = std::max<std::size_t>(1U, std::min(maximum_insert_rows, variable_limit / reference_columns));
    const std::string access_value = std::to_string(std::to_underlying(core::ReferenceAccess::unspecified));
    const auto insert_rows = [&](std::span<const ParsedFlow* const> batch) -> core::Result<void> {
        if (batch.empty())
            return {};
        std::string sql{
            "INSERT INTO references_projection(set_id,entity_id,producer_id,resource_scope,producer_version,"
            "read_set_fingerprint,source_space_id,source_address,source_address_key,target_space_id,target_address,"
            "target_address_key,target_entity,operand_index,kind,origin,location_kind,offset_present,reference_offset,"
            "shift_present,reference_shift,location_name,primary_reference,source_reference,flow_override_present,"
            "flow_override_space,flow_override_address,flow_override_kind,flow_override_target_present,"
            "flow_override_target_space,flow_override_target_address,stack_offset,external,entry_point,access,provenance,"
            "order_sequence,order_index) VALUES "};
        for (std::size_t row{}; row < batch.size(); ++row) {
            if (row != 0U)
                sql.push_back(',');
            sql.append("(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)");
        }
        sql.push_back(';');
        std::vector<SqliteParameter> values;
        values.reserve(batch.size() * reference_columns);
        for (const auto* row : batch) {
            values.emplace_back(std::string{});
            values.emplace_back(SqliteTextView{row->identity});
            values.emplace_back(SqliteTextView{"listing_flow_projection"});
            values.emplace_back(SqliteTextView{row->resource_scope});
            values.emplace_back(SqliteTextView{"1"});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(row->source_space_id);
            values.emplace_back(SqliteTextView{row->source_decimal});
            values.emplace_back(row->source_key);
            values.emplace_back(row->target_space_id);
            values.emplace_back(SqliteTextView{row->target_decimal});
            values.emplace_back(row->target_key);
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(SqliteTextView{row->kind_value});
            values.emplace_back(SqliteTextView{"default"});
            values.emplace_back(SqliteTextView{"memory"});
            values.emplace_back(std::int64_t{0});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(std::int64_t{0});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(std::int64_t{1});
            values.emplace_back(std::int64_t{0});
            values.emplace_back(std::int64_t{0});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(std::int64_t{0});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(SqliteTextView{""});
            values.emplace_back(std::int64_t{0});
            values.emplace_back(std::int64_t{0});
            values.emplace_back(SqliteTextView{access_value});
            values.emplace_back(SqliteTextView{provenance});
            values.emplace_back(sqlite_integer_or_text(std::to_string(sequence)));
            values.emplace_back(std::int64_t{0});
        }
        const auto inserted = connection.execute_cached(sql, values);
        if (!inserted)
            return std::unexpected(inserted.error());
        return {};
    };

    std::vector<const ParsedFlow*> insert_batch;
    insert_batch.reserve(rows_per_insert);
    for (const auto& row : rows) {
        if (!row.reference_kind)
            continue;
        insert_batch.push_back(&row);
        if (insert_batch.size() == rows_per_insert) {
            if (const auto inserted = insert_rows(insert_batch); !inserted)
                return inserted;
            insert_batch.clear();
        }
    }
    return insert_rows(insert_batch);
}

} // namespace recode::runtime::storage
