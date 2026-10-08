// Module purpose: This module persists event identities, payloads, checkpoints, and materialized software-model rows in
// SQLite so projection state can be recovered durably.
export module recode.runtime.storage.projection;

import std;
import recode.core;
import recode.core.contracts.projection;
import recode.core.events.event;
import recode.core.events.hypothesis;
import recode.runtime.storage.sqlite_connection;

export namespace recode::runtime::storage {

namespace core = recode::core;

/// Persists a replaceable projection checkpoint and applied-event identity in SQLite.
class SqliteProjectionStore final : public core::contracts::IProjectionStore {
public:
    /// Creates a store over the project projection path.
    /// @param path Filesystem path of the selected artifact or resource.
    explicit SqliteProjectionStore(std::filesystem::path path) : path_(std::move(path)) {}

    /// Opens the database and initializes the durable projection schema.
    /// @param project Project identity that scopes this operation.
    [[nodiscard]] core::Result<void> open(const core::ProjectId& project) override {
        auto connection = SqliteConnection::open(path_);
        if (!connection)
            return std::unexpected(connection.error());
        connection_ = std::move(*connection);
        project_ = project;
        const auto schema = connection_->execute(
            "CREATE TABLE IF NOT EXISTS projection_checkpoint(project_id TEXT PRIMARY KEY, sequence INTEGER NOT NULL);"
            "CREATE TABLE IF NOT EXISTS applied_events(event_id TEXT PRIMARY KEY, sequence INTEGER NOT NULL, "
            "event_type TEXT NOT NULL);"
            "CREATE TABLE IF NOT EXISTS projection_events(event_id TEXT PRIMARY KEY, sequence INTEGER NOT NULL, "
            "event_type TEXT NOT NULL, source_service TEXT NOT NULL, payload TEXT NOT NULL);"
            "CREATE TABLE IF NOT EXISTS event_history(project_id TEXT NOT NULL, event_id TEXT NOT NULL, "
            "sequence_key TEXT NOT NULL, created_key TEXT NOT NULL, aggregate_kind TEXT NOT NULL, "
            "aggregate_id TEXT NOT NULL, event_type TEXT NOT NULL, schema_version TEXT NOT NULL, "
            "correlation_id TEXT NOT NULL, causation_id TEXT NOT NULL, source_service TEXT NOT NULL, "
            "idempotency_key TEXT NOT NULL, payload_length TEXT NOT NULL, checksum TEXT NOT NULL, "
            "search_text TEXT NOT NULL, title TEXT NOT NULL, summary TEXT NOT NULL, "
            "description TEXT NOT NULL DEFAULT '', operation_id TEXT NOT NULL, "
            "PRIMARY KEY(project_id,event_id));"
            "CREATE INDEX IF NOT EXISTS event_history_recent ON event_history(project_id,sequence_key DESC);"
            "CREATE INDEX IF NOT EXISTS event_history_kind_recent ON event_history(project_id,event_type,sequence_key "
            "DESC);"
            "CREATE INDEX IF NOT EXISTS event_history_source_recent ON event_history(project_id,source_service,"
            "sequence_key DESC);"
            "CREATE INDEX IF NOT EXISTS event_history_target_recent ON event_history(project_id,aggregate_kind,"
            "aggregate_id,sequence_key DESC);"
            "CREATE INDEX IF NOT EXISTS event_history_operation_recent ON event_history(project_id,operation_id,"
            "sequence_key DESC);"
            "CREATE VIRTUAL TABLE IF NOT EXISTS event_history_fts_v2 USING fts5(project_id UNINDEXED,event_id "
            "UNINDEXED,search_text,tokenize='trigram',detail=none);"
            "CREATE TABLE IF NOT EXISTS project_metadata(project_id TEXT PRIMARY KEY, state TEXT NOT NULL);"
            "CREATE TABLE IF NOT EXISTS instructions(entity_id TEXT PRIMARY KEY, space TEXT NOT NULL, address "
            "INTEGER NOT NULL, length INTEGER NOT NULL, mnemonic TEXT NOT NULL, assembly TEXT NOT NULL, bytes TEXT "
            "NOT NULL, instruction_mask TEXT NOT NULL, flow_kind INTEGER NOT NULL, flow_fallthrough INTEGER NOT NULL, "
            "flow_terminal INTEGER NOT NULL, flow_target INTEGER, pcode_count INTEGER NOT NULL, source_service TEXT "
            "NOT NULL);"
            "CREATE TABLE IF NOT EXISTS functions(entity_id TEXT PRIMARY KEY, space TEXT NOT NULL, entry_address "
            "INTEGER NOT NULL, end_address INTEGER NOT NULL, name TEXT NOT NULL, status TEXT NOT NULL, "
            "source_service TEXT NOT NULL);"
            "CREATE TABLE IF NOT EXISTS memory_regions(entity_id TEXT PRIMARY KEY, space TEXT NOT NULL, "
            "start_address INTEGER NOT NULL, end_address INTEGER NOT NULL, name TEXT NOT NULL, readable INTEGER NOT "
            "NULL, writable INTEGER NOT NULL, executable INTEGER NOT NULL);"
            "CREATE TABLE IF NOT EXISTS symbols(entity_id TEXT PRIMARY KEY, space TEXT, address INTEGER, name TEXT "
            "NOT NULL, namespace TEXT NOT NULL, priority INTEGER NOT NULL);"
            "CREATE TABLE IF NOT EXISTS analysis_runs(run_id TEXT PRIMARY KEY, status TEXT NOT NULL, sequence INTEGER "
            "NOT NULL);"
            "CREATE TABLE IF NOT EXISTS references_projection(entity_id TEXT PRIMARY KEY, source_address INTEGER NOT "
            "NULL, target_address INTEGER NOT NULL, kind TEXT NOT NULL);"
            "CREATE TABLE IF NOT EXISTS data_objects(entity_id TEXT PRIMARY KEY, address INTEGER NOT NULL, type TEXT "
            "NOT NULL, value TEXT NOT NULL);"
            "CREATE TABLE IF NOT EXISTS data_types(entity_id TEXT PRIMARY KEY, name TEXT NOT NULL, kind TEXT NOT NULL, "
            "size INTEGER NOT NULL, payload TEXT NOT NULL, revision INTEGER NOT NULL);"
            "CREATE TABLE IF NOT EXISTS data_type_files(entity_id TEXT PRIMARY KEY, relative_path TEXT NOT NULL, "
            "payload TEXT NOT NULL, revision INTEGER NOT NULL);");
        if (!schema)
            return std::unexpected(schema.error());
        // Existing projects add this replaceable presentation column in place; startup replay repopulates it from
        // the authoritative event log without changing durable event payloads or their compatibility contract.
        const auto history_columns = connection_->query_text_rows("PRAGMA table_info(event_history);", {});
        if (!history_columns)
            return std::unexpected(history_columns.error());
        const bool has_description_column = std::ranges::any_of(*history_columns, [](const auto& column) {
            return column.size() > 1U && column[1] == "description";
        });
        if (!has_description_column) {
            if (const auto migrated = connection_->execute(
                    "ALTER TABLE event_history ADD COLUMN description TEXT NOT NULL DEFAULT '';");
                !migrated)
                return std::unexpected(migrated.error());
        }
        // The prior unicode-word index cannot match substrings inside identifiers such as GetTickCount. Rebuild the
        // replacement trigram index atomically from the persisted search projection before retiring that old table.
        const auto indexed_rows = connection_->query_text_rows("SELECT 1 FROM event_history_fts_v2 LIMIT 1;", {});
        if (!indexed_rows)
            return std::unexpected(indexed_rows.error());
        if (indexed_rows->empty()) {
            const auto history_rows = connection_->query_text_rows("SELECT 1 FROM event_history LIMIT 1;", {});
            if (!history_rows)
                return std::unexpected(history_rows.error());
            if (!history_rows->empty()) {
                const auto rebuilt = connection_->execute(
                    "INSERT INTO event_history_fts_v2(project_id,event_id,search_text) "
                    "SELECT project_id,event_id,search_text FROM event_history;");
                if (!rebuilt)
                    return std::unexpected(rebuilt.error());
            }
        }
        const auto retired_index = connection_->execute("DROP TABLE IF EXISTS event_history_fts;");
        if (!retired_index)
            return std::unexpected(retired_index.error());
        const std::vector<std::string> project_value{project.value()};
        const auto metadata = connection_->execute(
            "INSERT OR IGNORE INTO project_metadata(project_id,state) VALUES(?, 'ready');", project_value);
        if (!metadata)
            return std::unexpected(metadata.error());
        return {};
    }

    /// Records an applied event identity and advances the durable checkpoint.
    /// @param event Committed event envelope to encode, apply, or inspect.
    [[nodiscard]] core::Result<void> persist(const core::events::EventEnvelope& event) override {
        if (!connection_ || !project_)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::projection_failure, "SQLite projection store is not open"));
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return std::unexpected(begun.error());

        const auto rollback = [&]() { static_cast<void>(connection_->execute("ROLLBACK;")); };
        const auto fail = [&](const core::Error& error) -> core::Result<void> {
            rollback();
            return std::unexpected(error);
        };
        const std::vector<std::string> event_values{event.event_id.value(), std::to_string(event.global_sequence),
                                                    event.event_type};
        if (const auto inserted = connection_->execute(
                "INSERT OR IGNORE INTO applied_events(event_id,sequence,event_type) VALUES(?,?,?);", event_values);
            !inserted)
            return fail(inserted.error());

        const std::vector<std::string> event_record_values{event.event_id.value(),
                                                           std::to_string(event.global_sequence), event.event_type,
                                                           event.source_service, event.payload};
        if (const auto recorded = connection_->execute(
                "INSERT OR IGNORE INTO projection_events(event_id,sequence,event_type,source_service,payload) "
                "VALUES(?,?,?,?,?);",
                event_record_values);
            !recorded)
            return fail(recorded.error());

        const auto fields = history_fields(event.event_type, event.schema_version, event.payload);
        const auto field = [&](std::string_view name) -> std::string {
            const auto iterator = std::ranges::find(fields, name, &core::events::EventHistoryField::key);
            return iterator == fields.end() ? std::string{} : iterator->value;
        };
        const auto event_id = event.event_id.value();
        const auto sequence_key = padded_decimal(event.global_sequence);
        const auto created_key = padded_decimal(event.created_at);
        const auto idempotency_key = event.idempotency_key;
        const auto searchable_text = history_search_text(event, fields);
        const auto [title, summary] = history_presentation(event, fields);
        const auto description = history_description(event, fields);
        const auto operation_id = field("operation_id");
        const std::vector<std::string> history_values{
            project_->value(), event_id, sequence_key, created_key, event.aggregate_kind, event.aggregate_id,
            event.event_type, std::to_string(event.schema_version), event.correlation.value(),
            event.causation ? event.causation->value() : std::string{}, event.source_service, idempotency_key,
            std::to_string(event.payload_length), std::to_string(event.checksum), searchable_text, title, summary,
            description, operation_id};
        if (const auto indexed = connection_->execute(
                "INSERT INTO event_history(project_id,event_id,sequence_key,created_key,aggregate_kind,"
                "aggregate_id,event_type,schema_version,correlation_id,causation_id,source_service,idempotency_key,"
                "payload_length,checksum,search_text,title,summary,description,operation_id) "
                "VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?) ON CONFLICT(project_id,event_id) DO UPDATE SET "
                "search_text=excluded.search_text,title=excluded.title,summary=excluded.summary,"
                "description=excluded.description,operation_id=excluded.operation_id;",
                history_values);
            !indexed)
            return fail(indexed.error());
        const std::vector<std::string> search_values{project_->value(), event_id, searchable_text,
                                                     project_->value(), event_id};
        if (const auto indexed = connection_->execute(
                "INSERT INTO event_history_fts_v2(project_id,event_id,search_text) "
                "SELECT ?,?,? WHERE NOT EXISTS(SELECT 1 FROM event_history_fts_v2 WHERE project_id=? AND event_id=?);",
                search_values);
            !indexed)
            return fail(indexed.error());
        const auto number = [&](std::string_view name) -> core::Result<std::string> {
            const auto value = field(name);
            if (value.empty())
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "SQLite projection event is missing field " + std::string{name}));
            std::uint64_t parsed{};
            const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed);
            if (error != std::errc{} || end != value.data() + value.size())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "SQLite projection event contains an invalid number"));
            return value;
        };
        core::Result<void> entity_result{};
        if (event.event_type == "MemoryStateChanged") {
            auto start = number("start");
            auto end = number("end");
            if (!start || !end)
                return fail((!start ? start.error() : end.error()));
            const std::vector<std::string> values{field("id"),
                                                  field("space"),
                                                  *start,
                                                  *end,
                                                  field("name"),
                                                  field("r") == "1" ? "1" : "0",
                                                  field("w") == "1" ? "1" : "0",
                                                  field("x") == "1" ? "1" : "0"};
            entity_result = connection_->execute(
                "INSERT INTO memory_regions(entity_id,space,start_address,end_address,name,readable,writable,"
                "executable) VALUES(?,?,?,?,?,?,?,?) ON CONFLICT(entity_id) DO UPDATE SET space=excluded.space,"
                "start_address=excluded.start_address,end_address=excluded.end_address,name=excluded.name,"
                "readable=excluded.readable,writable=excluded.writable,executable=excluded.executable;",
                values);
        } else if (event.event_type == "ListingStateChanged") {
            auto address = number("address");
            auto length = number("length");
            if (!address || !length)
                return fail((!address ? address.error() : length.error()));
            const std::vector<std::string> values{field("id"),
                                                  field("space"),
                                                  *address,
                                                  *length,
                                                  field("mnemonic"),
                                                  field("assembly"),
                                                  field("bytes"),
                                                  field("instruction_mask"),
                                                  field("flow_kind"),
                                                  field("flow_fallthrough"),
                                                  field("flow_terminal"),
                                                  field("flow_target"),
                                                  field("pcode_count"),
                                                  event.source_service};
            entity_result = connection_->execute(
                "INSERT INTO instructions(entity_id,space,address,length,mnemonic,assembly,bytes,instruction_mask,"
                "flow_kind,flow_fallthrough,flow_terminal,flow_target,pcode_count,source_service) "
                "VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?) ON CONFLICT(entity_id) DO UPDATE SET space=excluded.space,"
                "address=excluded.address,length=excluded.length,mnemonic=excluded.mnemonic,assembly=excluded.assembly,"
                "bytes=excluded.bytes,instruction_mask=excluded.instruction_mask,flow_kind=excluded.flow_kind,"
                "flow_fallthrough=excluded.flow_fallthrough,flow_terminal=excluded.flow_terminal,"
                "flow_target=excluded.flow_target,pcode_count=excluded.pcode_count,source_service=excluded.source_"
                "service;",
                values);
        } else if (event.event_type == "FunctionStateChanged" || event.event_type == "FunctionMetadataStateChanged") {
            const bool metadata_only = event.event_type == "FunctionMetadataStateChanged";
            auto entry = number("entry");
            if (!entry)
                return fail(entry.error());
            if (metadata_only) {
                // The legacy SQL schema has no empty-body row, so an insert uses an entry-only anchor while updates
                // preserve the prior body bounds instead of accepting a hypothesis-owned range.
                const std::vector<std::string> values{
                    field("id"), field("space"), *entry, *entry, field("name"), field("status"), event.source_service};
                entity_result = connection_->execute(
                    "INSERT INTO functions(entity_id,space,entry_address,end_address,name,status,source_service) "
                    "VALUES(?,?,?,?,?,?,?) ON CONFLICT(entity_id) DO UPDATE SET name=excluded.name,"
                    "status=excluded.status,source_service=excluded.source_service;",
                    values);
            } else {
                auto end = number("end");
                if (!end)
                    return fail(end.error());
                const std::vector<std::string> values{field("id"),     field("space"),      *entry, *end, field("name"),
                                                      field("status"), event.source_service};
                entity_result = connection_->execute(
                    "INSERT INTO functions(entity_id,space,entry_address,end_address,name,status,source_service) "
                    "VALUES(?,?,?,?,?,?,?) ON CONFLICT(entity_id) DO UPDATE SET space=excluded.space,"
                    "entry_address=excluded.entry_address,end_address=excluded.end_address,name=excluded.name,"
                    "status=excluded.status,source_service=excluded.source_service;",
                    values);
            }
        } else if (event.event_type == "SymbolStateChanged") {
            const auto address = field("address");
            const std::vector<std::string> values{field("id"),   address.empty() ? "" : "ram", address,
                                                  field("name"), field("namespace"),           field("priority")};
            entity_result = connection_->execute(
                "INSERT INTO symbols(entity_id,space,address,name,namespace,priority) VALUES(?,?,?,?,?,?) "
                "ON CONFLICT(entity_id) DO UPDATE SET space=excluded.space,address=excluded.address,"
                "name=excluded.name,namespace=excluded.namespace,priority=excluded.priority;",
                values);
        } else if (event.event_type == "TypeRemoved") {
            const std::vector<std::string> values{field("id")};
            entity_result = connection_->execute("DELETE FROM data_types WHERE entity_id=?;", values);
        } else if (event.event_type == "TypeFileRemoved") {
            const std::vector<std::string> values{field("id")};
            entity_result = connection_->execute("DELETE FROM data_type_files WHERE entity_id=?;", values);
        } else if (event.event_type == "TypeStateChanged") {
            auto size = number("size");
            if (!size)
                return fail(size.error());
            const std::vector<std::string> values{field("id"), field("name"), field("kind"),
                                                  *size,       event.payload, std::to_string(event.global_sequence)};
            entity_result = connection_->execute(
                "INSERT INTO data_types(entity_id,name,kind,size,payload,revision) VALUES(?,?,?,?,?,?) "
                "ON CONFLICT(entity_id) DO UPDATE SET name=excluded.name,kind=excluded.kind,size=excluded.size,"
                "payload=excluded.payload,revision=excluded.revision;",
                values);
        } else if (event.event_type == "TypeFileStateChanged") {
            const std::vector<std::string> values{field("id"), field("relative_path"), event.payload,
                                                  std::to_string(event.global_sequence)};
            entity_result = connection_->execute(
                "INSERT INTO data_type_files(entity_id,relative_path,payload,revision) VALUES(?,?,?,?) "
                "ON CONFLICT(entity_id) DO UPDATE SET relative_path=excluded.relative_path,payload=excluded.payload,"
                "revision=excluded.revision;",
                values);
        } else if (event.event_type == "AnalysisRunStateChanged") {
            const std::vector<std::string> values{field("run"), field("status"), std::to_string(event.global_sequence)};
            entity_result = connection_->execute(
                "INSERT INTO analysis_runs(run_id,status,sequence) VALUES(?,?,?) ON CONFLICT(run_id) DO UPDATE SET "
                "status=excluded.status,sequence=excluded.sequence;",
                values);
        }
        if (!entity_result)
            return fail(entity_result.error());

        const std::vector<std::string> checkpoint_values{project_->value(), std::to_string(event.global_sequence)};
        if (const auto checkpoint = connection_->execute(
                "INSERT INTO projection_checkpoint(project_id,sequence) VALUES(?,?) ON CONFLICT(project_id) DO "
                "UPDATE SET sequence=MAX(projection_checkpoint.sequence,excluded.sequence);",
                checkpoint_values);
            !checkpoint)
            return fail(checkpoint.error());
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return std::unexpected(committed.error());
        }
        return {};
    }

    /// Reads one bounded, newest-first page from the project history index using an immutable sequence watermark.
    /// @param filter Validated server-side query and exact facet/cursor constraints.
    /// @return Matching summary rows and the next exclusive sequence, or an SQLite/history validation error.
    [[nodiscard]] core::Result<core::events::EventHistoryPage>
    event_history_page(const core::events::EventHistoryFilter& filter) const {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite project history is not open"));
        const auto patterns = make_search_patterns(filter.query);
        if (!patterns)
            return std::unexpected(patterns.error());
        const auto project_value = project_->value();
        std::vector<std::string> snapshot_values{project_value};
        auto snapshot_result = connection_->query_text_rows(
            "SELECT sequence_key FROM event_history WHERE project_id=? ORDER BY sequence_key DESC LIMIT 1;",
            snapshot_values);
        if (!snapshot_result)
            return std::unexpected(snapshot_result.error());
        std::uint64_t snapshot{};
        if (filter.snapshot_sequence) {
            snapshot = *filter.snapshot_sequence;
        } else if (!snapshot_result->empty()) {
            const auto parsed = parse_decimal(snapshot_result->front().front());
            if (!parsed)
                return std::unexpected(parsed.error());
            snapshot = *parsed;
        }

        std::string sql =
            "SELECT h.event_id,h.sequence_key,h.created_key,h.aggregate_kind,h.aggregate_id,h.event_type,"
            "h.schema_version,h.correlation_id,h.causation_id,h.source_service,h.idempotency_key,h.payload_length,"
            "h.checksum,h.search_text,h.title,h.summary,h.description,h.operation_id "
            "FROM event_history h WHERE h.project_id=? AND "
            "h.sequence_key<=?";
        std::vector<std::string> values{project_value, padded_decimal(snapshot)};
        if (!filter.kind.empty()) {
            sql += " AND h.event_type=?";
            values.push_back(filter.kind);
        }
        if (!filter.source_service.empty()) {
            sql += " AND h.source_service=?";
            values.push_back(filter.source_service);
        }
        if (!filter.target_kind.empty()) {
            sql += " AND h.aggregate_kind=?";
            values.push_back(filter.target_kind);
        }
        if (!filter.target_id.empty()) {
            sql += " AND h.aggregate_id=?";
            values.push_back(filter.target_id);
        }
        if (filter.from_milliseconds) {
            sql += " AND h.created_key>=?";
            values.push_back(padded_decimal(*filter.from_milliseconds));
        }
        if (filter.to_milliseconds) {
            sql += " AND h.created_key<?";
            values.push_back(padded_decimal(*filter.to_milliseconds));
        }
        if (!filter.operation_id.empty()) {
            sql += " AND h.operation_id=?";
            values.push_back(filter.operation_id);
        }
        if (!patterns->empty()) {
            sql += " AND EXISTS(SELECT 1 FROM event_history_fts_v2 f WHERE f.project_id=h.project_id AND "
                   "f.event_id=h.event_id";
            // Each literal term must occur somewhere in the same event projection; trigram FTS accelerates these
            // substring LIKE predicates without interpreting user text as SQLite FTS query syntax.
            for (const auto& pattern : *patterns) {
                sql += " AND f.search_text LIKE ?";
                values.push_back(pattern);
            }
            sql += ")";
        }
        if (filter.before_sequence) {
            sql += " AND h.sequence_key<?";
            values.push_back(padded_decimal(*filter.before_sequence));
        }
        sql += " ORDER BY h.sequence_key DESC LIMIT ?;";
        values.push_back(std::to_string(static_cast<std::uint64_t>(filter.page_size) + 1U));
        auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return std::unexpected(rows.error());

        core::events::EventHistoryPage result;
        result.snapshot_sequence = snapshot;
        const auto count = std::min<std::size_t>(rows->size(), filter.page_size);
        result.items.reserve(count);
        for (std::size_t index = 0; index < count; ++index) {
            const auto& row = rows->at(index);
            if (row.size() != 18U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "SQLite event history row has an unexpected shape"));
            auto sequence = parse_decimal(row[1]);
            auto created_at = parse_decimal(row[2]);
            auto payload_length = parse_decimal(row[11]);
            auto checksum = parse_decimal(row[12]);
            auto schema_version = parse_decimal(row[6]);
            if (!sequence || !created_at || !payload_length || !checksum || !schema_version)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "SQLite event history metadata is malformed"));
            core::events::EventHistorySummary summary;
            summary.event_id = row[0];
            summary.global_sequence = *sequence;
            summary.created_at = *created_at;
            summary.aggregate_kind = row[3];
            summary.aggregate_id = row[4];
            summary.event_type = row[5];
            summary.schema_version = static_cast<std::uint32_t>(*schema_version);
            summary.correlation_id = row[7];
            if (!row[8].empty())
                summary.causation_id = row[8];
            summary.source_service = row[9];
            summary.idempotency_key = row[10];
            summary.payload_length = *payload_length;
            summary.checksum = static_cast<std::uint32_t>(*checksum);
            summary.search_text = row[13];
            summary.title = row[14];
            summary.summary = row[15];
            summary.description = row[16];
            if (!row[17].empty())
                summary.operation_id = row[17];
            result.items.push_back(std::move(summary));
        }
        if (rows->size() > filter.page_size && !result.items.empty())
            result.next_sequence = result.items.back().global_sequence;
        return result;
    }

    /// Loads the complete technical envelope payload for one exact event selection.
    /// @param event_id Stable event identity selected by the history list.
    /// @param snapshot_sequence Sequence watermark from the list page that supplied the selection.
    /// @return Inspector detail, or an empty optional when the event falls outside that immutable snapshot.
    [[nodiscard]] core::Result<std::optional<core::events::EventHistoryDetail>>
    event_history_detail(std::string_view event_id, std::uint64_t snapshot_sequence) const {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite project history is not open"));
        const std::vector<std::string> values{project_->value(), std::string{event_id},
                                              padded_decimal(snapshot_sequence)};
        auto rows = connection_->query_text_rows(
            "SELECT h.event_id,h.sequence_key,h.created_key,h.aggregate_kind,h.aggregate_id,h.event_type,"
            "h.schema_version,h.correlation_id,h.causation_id,h.source_service,h.idempotency_key,h.payload_length,"
            "h.checksum,h.search_text,h.title,h.summary,h.description,h.operation_id,"
            "substr(p.payload,1,65536) FROM event_history h JOIN "
            "projection_events p ON p.event_id=h.event_id WHERE h.project_id=? AND h.event_id=? AND "
            "h.sequence_key<=? LIMIT 1;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<core::events::EventHistoryDetail>{};
        const auto& row = rows->front();
        if (row.size() != 19U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite event detail row has an unexpected shape"));
        auto sequence = parse_decimal(row[1]);
        auto created_at = parse_decimal(row[2]);
        auto payload_length = parse_decimal(row[11]);
        auto checksum = parse_decimal(row[12]);
        auto schema_version = parse_decimal(row[6]);
        if (!sequence || !created_at || !payload_length || !checksum || !schema_version)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite event detail metadata is malformed"));
        core::events::EventHistorySummary summary;
        summary.event_id = row[0];
        summary.global_sequence = *sequence;
        summary.created_at = *created_at;
        summary.aggregate_kind = row[3];
        summary.aggregate_id = row[4];
        summary.event_type = row[5];
        summary.schema_version = static_cast<std::uint32_t>(*schema_version);
        summary.correlation_id = row[7];
        if (!row[8].empty())
            summary.causation_id = row[8];
        summary.source_service = row[9];
        summary.idempotency_key = row[10];
        summary.payload_length = *payload_length;
        summary.checksum = static_cast<std::uint32_t>(*checksum);
        summary.search_text = row[13];
        summary.title = row[14];
        summary.summary = row[15];
        summary.description = row[16];
        if (!row[17].empty())
            summary.operation_id = row[17];
        core::events::EventHistoryDetail detail;
        detail.summary = std::move(summary);
        detail.payload = row[18];
        detail.payload_encoding = history_payload_encoding(detail.summary.event_type);
        const bool payload_complete = detail.payload.size() == detail.summary.payload_length;
        detail.fields = history_fields(detail.summary.event_type, detail.summary.schema_version, detail.payload);
        const bool decoder_supported = detail.payload_encoding != "opaque" &&
                                       (!is_hypothesis_payload_event(detail.summary.event_type) ||
                                        !payload_complete || !detail.fields.empty());
        detail.details_availability = !decoder_supported ? "unsupported" : payload_complete ? "available" : "partial";
        return std::optional<core::events::EventHistoryDetail>{std::move(detail)};
    }

    /// Reads all distinct event-history filters without loading event pages or payloads.
    /// @return Sorted event-kind, producer, and target-kind values for filter menus.
    [[nodiscard]] core::Result<core::events::EventHistoryFacets> event_history_facets() const {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite project history is not open"));
        core::events::EventHistoryFacets facets;
        const auto read_facet = [&](std::string_view column, std::vector<std::string>& destination)
            -> core::Result<void> {
            const std::string sql = "SELECT DISTINCT " + std::string{column} +
                                    " FROM event_history WHERE project_id=? ORDER BY " + std::string{column} +
                                    " LIMIT 256;";
            const std::vector<std::string> values{project_->value()};
            auto rows = connection_->query_text_rows(sql, values);
            if (!rows)
                return std::unexpected(rows.error());
            destination.reserve(rows->size());
            for (const auto& row : *rows)
                if (!row.empty() && !row.front().empty())
                    destination.push_back(row.front());
            return {};
        };
        if (const auto kinds = read_facet("event_type", facets.kinds); !kinds)
            return std::unexpected(kinds.error());
        if (const auto sources = read_facet("source_service", facets.sources); !sources)
            return std::unexpected(sources.error());
        if (const auto targets = read_facet("aggregate_kind", facets.target_kinds); !targets)
            return std::unexpected(targets.error());
        return facets;
    }

    /// Reads the durable checkpoint for the opened project.
    /// @param project Project identity that scopes this operation.
    [[nodiscard]] core::Result<core::Revision> checkpoint(const core::ProjectId& project) const override {
        if (!connection_)
            return core::Revision{0};
        const std::vector<std::string> values{project.value()};
        auto sequence = connection_->scalar_u64(
            "SELECT COALESCE(sequence,0) FROM projection_checkpoint WHERE project_id=?;", values);
        if (!sequence) {
            if (sequence.error().message.find("returned no row") != std::string::npos)
                return core::Revision{0};
            return std::unexpected(sequence.error());
        }
        return core::Revision{*sequence};
    }

    /// Flushes the SQLite connection using an explicit checkpoint command.
    [[nodiscard]] core::Result<void> flush() override {
        if (!connection_)
            return {};
        return connection_->execute("PRAGMA wal_checkpoint(PASSIVE);");
    }

private:
    /// Formats an unsigned sequence or timestamp so SQLite's lexical order matches its full uint64 value.
    /// @param value Unsigned decimal value whose order must survive SQLite's signed-integer limit.
    /// @return A fixed-width, twenty-digit decimal key suitable for equality and range comparisons.
    [[nodiscard]] static std::string padded_decimal(std::uint64_t value) {
        auto result = std::to_string(value);
        result.insert(0U, 20U - result.size(), '0');
        return result;
    }

    /// Parses a stored unsigned decimal key without narrowing it through SQLite's signed integer representation.
    /// @param value Fixed-width or ordinary decimal text read from a project history row.
    /// @return The exact uint64 value, or a corruption error when bytes are malformed or out of range.
    [[nodiscard]] static core::Result<std::uint64_t> parse_decimal(std::string_view value) {
        std::uint64_t parsed{};
        const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed);
        if (error != std::errc{} || end != value.data() + value.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "SQLite event history contains invalid unsigned metadata"));
        return parsed;
    }

    /// Converts literal user words to bounded substring patterns without forwarding SQLite query syntax.
    /// @param query Bounded UTF-8 search text validated by the RPC boundary.
    /// @return AND-combined literal substring patterns, or a typed input diagnostic.
    [[nodiscard]] static core::Result<std::vector<std::string>> make_search_patterns(std::string_view query) {
        if (query.size() > 256U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Event search text cannot exceed 256 UTF-8 bytes"));
        std::vector<std::string> terms;
        std::string current;
        for (const auto raw : query) {
            const auto character = static_cast<unsigned char>(raw);
            // Treat punctuation, including LIKE wildcards and underscores, as word boundaries so user input remains
            // literal and cannot broaden a query beyond the characters they entered.
            if (std::isalnum(character) != 0 || character >= 0x80U) {
                current.push_back(raw);
            } else if (!current.empty()) {
                terms.push_back(std::exchange(current, {}));
            }
            if (terms.size() == 16U)
                break;
        }
        if (!current.empty() && terms.size() < 16U)
            terms.push_back(std::move(current));
        if (!query.empty() && terms.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Event search must contain at least one letter or number"));
        // Longest terms are added first because FTS5 can use one trigram LIKE constraint to narrow each page scan.
        std::ranges::sort(terms, [](const std::string& left, const std::string& right) {
            return left.size() > right.size();
        });
        std::vector<std::string> patterns;
        patterns.reserve(terms.size());
        for (const auto& term : terms)
            patterns.push_back("%" + term + "%");
        return patterns;
    }

    /// Identifies durable event kinds whose payload contract is the escaped key/value codec.
    /// @param event_type Exact versioned event spelling from the authoritative envelope.
    /// @return True only when the decoder may safely treat payload bytes as UTF-8 key/value text.
    [[nodiscard]] static bool is_field_payload_event(std::string_view event_type) {
        static constexpr std::array event_types{
            "ProjectCreated", "ProjectInputsChanged", "MemoryStateChanged", "ListingStateChanged",
            "FunctionStateChanged", "FunctionMetadataStateChanged", "SymbolStateChanged", "TypeStateChanged",
            "TypeFileStateChanged", "TypeRemoved", "TypeFileRemoved", "AnalysisRunStateChanged",
            "SemanticAuthorityChanged"};
        return std::ranges::find(event_types, event_type) != event_types.end();
    }

    /// Identifies typed hypothesis events that require their versioned binary decoder.
    /// @param event_type Exact event spelling used by the hypothesis event schema registry.
    /// @return True when payload bytes must never be rendered as UTF-8 text.
    [[nodiscard]] static bool is_hypothesis_payload_event(std::string_view event_type) {
        using namespace core::events;
        return event_type == hypothesis_recorded_event_type || event_type == derivation_recorded_event_type ||
               event_type == support_activated_event_type || event_type == support_withdrawn_event_type ||
               event_type == producer_publication_set_recorded_event_type;
    }

    /// Returns a stable payload schema label before any bytes cross the RPC boundary.
    /// @param event_type Exact event spelling persisted in the authoritative envelope.
    /// @return A known payload codec or `opaque` for event kinds without a registered decoder.
    [[nodiscard]] static std::string history_payload_encoding(std::string_view event_type) {
        if (is_field_payload_event(event_type))
            return "recode-fields-v1";
        if (is_hypothesis_payload_event(event_type))
            return "recode-hypothesis-v1";
        return "opaque";
    }

    /// Decodes inspector parameters through the schema that owns one event kind.
    /// @param event_type Exact envelope type used to select the registered event decoder.
    /// @param schema_version Payload schema version recorded by the event writer.
    /// @param payload Complete or explicitly bounded payload bytes selected for the inspector.
    /// @return Stable readable and technical fields; unsupported schemas retain their raw bytes separately.
    [[nodiscard]] static std::vector<core::events::EventHistoryField>
    history_fields(std::string_view event_type, std::uint32_t schema_version, std::string_view payload) {
        using core::events::EventHistoryField;
        std::vector<EventHistoryField> fields;
        if (is_field_payload_event(event_type)) {
            const auto decoded = core::events::decode_fields(payload);
            fields.reserve(decoded.size());
            for (const auto& [key, value] : decoded)
                fields.push_back(EventHistoryField{key, value});
            return fields;
        }
        if (!is_hypothesis_payload_event(event_type))
            return fields;

        auto decoded = core::events::decode_hypothesis_event_payload(event_type, schema_version, payload);
        if (!decoded)
            return fields;
        const auto append = [&](std::string key, std::string value) {
            if (fields.size() < 64U && value.size() <= 4096U)
                fields.push_back(EventHistoryField{std::move(key), std::move(value)});
        };
        std::visit(
            [&](const auto& record) {
                using Record = std::remove_cvref_t<decltype(record)>;
                if constexpr (std::same_as<Record, core::HypothesisRecord>) {
                    append("kind", record.identity.kind);
                    append("subject", record.identity.subject.value());
                    append("scope", record.identity.scope.value());
                    append("required reference count", std::to_string(record.identity.required_references.size()));
                    for (std::size_t index = 0; index < record.identity.required_references.size() && index < 32U;
                         ++index)
                        append("required reference " + std::to_string(index + 1U),
                               record.identity.required_references[index].value());
                } else if constexpr (std::same_as<Record, core::DerivationRecord>) {
                    append("conclusion hypothesis", record.conclusion.value());
                    append("recipe key", record.recipe_key);
                    append("scope", record.scope.value());
                    append("premise count", std::to_string(record.premises.size()));
                    for (std::size_t index = 0; index < record.premises.size() && index < 32U; ++index)
                        append("premise " + std::to_string(index + 1U), record.premises[index].value());
                } else if constexpr (std::same_as<Record, core::events::HypothesisSupportActivation>) {
                    append("derivation", record.derivation_id.value());
                    append("activation", record.activation_id.value());
                } else if constexpr (std::same_as<Record, core::events::HypothesisSupportWithdrawal>) {
                    append("withdrawn activation", record.activation_id.value());
                } else if constexpr (std::same_as<Record, core::events::HypothesisProducerPublicationSet>) {
                    append("producer", record.producer_id);
                    append("producer version", record.producer_version);
                    append("scope", record.scope.value());
                    append("read-set fingerprint", record.read_set_fingerprint);
                    append("activation count", std::to_string(record.activations.size()));
                    for (std::size_t index = 0; index < record.activations.size() && index < 32U; ++index) {
                        append("derivation " + std::to_string(index + 1U),
                               record.activations[index].derivation_id.value());
                        append("activation " + std::to_string(index + 1U),
                               record.activations[index].activation_id.value());
                    }
                }
            },
            *decoded);
        return fields;
    }

    /// Identifies recorded payload values that are descriptive enough for complete-history search.
    /// @param name Decoder field label for one key/value or typed event fact.
    /// @return True only for bounded labels and semantic facts, never opaque object identities.
    [[nodiscard]] static bool is_readable_history_field(std::string_view name) {
        static constexpr std::array allowed{
            "name", "old_name", "new_name", "symbol", "namespace", "kind", "type", "status", "state",
            "mnemonic", "assembly", "reason", "message", "relative_path", "scope", "operation", "authority",
            "producer", "producer version", "recipe key"};
        return std::ranges::find(allowed, name) != allowed.end();
    }

    /// Appends one bounded printable value without indexing opaque bytes or address-like identities.
    /// @param text Destination containing the per-event searchable projection.
    /// @param value Candidate event fact whose canonical bytes remain available in the inspector.
    static void append_readable_value(std::string& text, std::string_view value) {
        if (value.size() > 512U || std::ranges::any_of(value, [](char raw) {
                const auto character = static_cast<unsigned char>(raw);
                return character < 0x20U && character != '\t';
            }))
            return;
        if (!text.empty())
            text.push_back(' ');
        const auto remaining = text.size() < 16384U ? 16384U - text.size() : 0U;
        text.append(value.substr(0U, remaining));
    }

    /// Builds a full-history search projection from the envelope and schema-decoded descriptive fields.
    /// @param event Committed event whose kind, aggregate family, and source remain searchable categories.
    /// @param fields Typed event facts; opaque identity values are excluded from indexed text.
    /// @return Search text capped at 16 KiB so per-event index cost remains bounded.
    [[nodiscard]] static std::string history_search_text(
        const core::events::EventEnvelope& event, const std::vector<core::events::EventHistoryField>& fields) {
        std::string text;
        append_readable_value(text, event.event_type);
        append_readable_value(text, event.aggregate_kind);
        append_readable_value(text, event.source_service);
        for (const auto& field : fields)
            if (is_readable_history_field(field.key))
                append_readable_value(text, field.value);
        return text;
    }

    /// Creates a readable action title and honest summary for a committed event row.
    /// @param event Envelope whose exact kind selects a known or safe generic action label.
    /// @param fields Schema-decoded values used only when they establish a descriptive fact.
    /// @return A compact timeline presentation that leaves technical identities to the inspector.
    [[nodiscard]] static std::pair<std::string, std::string> history_presentation(
        const core::events::EventEnvelope& event, const std::vector<core::events::EventHistoryField>& fields) {
        static const std::unordered_map<std::string, std::string> titles{
            {"ProjectCreated", "Create project"},
            {"ProjectInputsChanged", "Update project inputs"},
            {"MemoryStateChanged", "Update memory region"},
            {"ListingStateChanged", "Update instruction"},
            {"FunctionStateChanged", "Update function"},
            {"FunctionMetadataStateChanged", "Update function metadata"},
            {"SymbolStateChanged", "Update symbol"},
            {"TypeStateChanged", "Update data type"},
            {"TypeFileStateChanged", "Update type file"},
            {"TypeRemoved", "Remove data type"},
            {"TypeFileRemoved", "Remove type file"},
            {"AnalysisRunStateChanged", "Update analysis run"},
            {"HypothesisRecorded", "Record hypothesis candidate"},
            {"DerivationRecorded", "Record derivation evidence"},
            {"HypothesisSupportActivated", "Activate hypothesis support"},
            {"HypothesisSupportWithdrawn", "Withdraw hypothesis support"},
            {"HypothesisProducerPublicationSet", "Update producer support set"},
            {"SemanticAuthorityChanged", "Change semantic authority"}};
        const auto title = titles.find(event.event_type);
        std::string readable_title = title == titles.end() ? humanize_event_type(event.event_type) : title->second;
        const auto field = [&](std::string_view name) -> std::string_view {
            const auto iterator = std::ranges::find(fields, name, &core::events::EventHistoryField::key);
            return iterator == fields.end() ? std::string_view{} : iterator->value;
        };
        std::string summary;
        if (!field("old_name").empty() && !field("new_name").empty()) {
            summary = std::string{field("old_name")} + " → " + std::string{field("new_name")};
        } else if (!field("name").empty()) {
            summary = std::string{field("name")};
            if (!field("namespace").empty())
                summary += " · " + std::string{field("namespace")};
        } else if (!field("mnemonic").empty()) {
            summary = std::string{field("mnemonic")};
            if (!field("assembly").empty())
                summary += "  " + std::string{field("assembly")};
        } else if (!field("relative_path").empty()) {
            summary = std::string{field("relative_path")};
        } else if (!field("status").empty()) {
            summary = std::string{field("status")};
        } else if (!field("reason").empty()) {
            summary = std::string{field("reason")};
        } else if (event.event_type == "HypothesisRecorded") {
            summary = std::string{field("kind")};
        } else if (event.event_type == "DerivationRecorded") {
            summary = std::string{field("recipe key")};
        } else if (event.event_type == "HypothesisProducerPublicationSet") {
            summary = std::string{field("producer")};
        } else if (event.event_type == "SemanticAuthorityChanged") {
            summary = std::string{field("kind")} + " → " + std::string{field("authority")};
        }
        if (summary.size() > 180U)
            summary.resize(180U);
        return {std::move(readable_title), std::move(summary)};
    }

    /// Builds a detailed, bounded explanation of the project state represented by one event.
    /// @param event Committed envelope whose kind identifies the state partition being recorded.
    /// @param fields Schema-decoded facts used only when their labels establish a readable result.
    /// @return Human-readable state-change explanation, including a cautious fallback for unknown event kinds.
    [[nodiscard]] static std::string history_description(
        const core::events::EventEnvelope& event, const std::vector<core::events::EventHistoryField>& fields) {
        const auto field = [&](std::string_view name) -> std::string_view {
            const auto iterator = std::ranges::find(fields, name, &core::events::EventHistoryField::key);
            return iterator == fields.end() ? std::string_view{} : iterator->value;
        };
        const auto readable_value = [](std::string_view value) -> std::string {
            // Event payload text can be user supplied; omit oversized or control-filled values from the UI sentence.
            if (value.size() > 180U || std::ranges::any_of(value, [](char raw) {
                    return static_cast<unsigned char>(raw) < 0x20U;
                }))
                return {};
            return std::string{value};
        };
        const auto readable_field = [&](std::string_view name) { return readable_value(field(name)); };
        const auto named = [](std::string_view value) {
            return value.empty() ? std::string{} : " \"" + std::string{value} + "\"";
        };
        const auto count_phrase = [](std::string_view value, std::string_view singular, std::string_view plural) {
            // Count labels come from serialized payloads, so accept only a bounded decimal before placing them in text.
            if (value.empty() || value.size() > 20U ||
                !std::ranges::all_of(value, [](char character) { return character >= '0' && character <= '9'; }))
                return std::string{};
            return std::string{value} + " " + std::string{value == "1" ? singular : plural};
        };

        // Event payloads record the resulting snapshot, not a general before/after pair, so descriptions avoid
        // claiming that an entity was newly created or that a specific old value was replaced unless encoded.
        std::string description;
        if (event.event_type == "ProjectCreated") {
            description = "Created the project's event history and initialized its persisted project state.";
        } else if (event.event_type == "ProjectInputsChanged") {
            const auto name = readable_field("name");
            const auto format = readable_field("format");
            const auto size = readable_field("size");
            description = "Updated the project's input manifest";
            if (!name.empty())
                description += " to identify \"" + name + "\" as its binary input";
            if (!format.empty() || !size.empty()) {
                description += " (";
                if (!format.empty())
                    description += format + " format";
                if (!format.empty() && !size.empty())
                    description += ", ";
                if (!size.empty())
                    description += size + " bytes";
                description += ")";
            }
            description += ".";
        } else if (event.event_type == "MemoryStateChanged") {
            const auto name = readable_field("name");
            description = "Recorded a mapped memory region";
            if (!name.empty())
                description += " named" + named(name);
            description += " in the project.";
            if (!field("r").empty() || !field("w").empty() || !field("x").empty()) {
                std::vector<std::string> permissions;
                if (field("r") == "1")
                    permissions.emplace_back("readable");
                if (field("w") == "1")
                    permissions.emplace_back("writable");
                if (field("x") == "1")
                    permissions.emplace_back("executable");
                // Permission flags are explicit in this event. An all-false set therefore records no access,
                // rather than an unknown permission state.
                if (permissions.empty()) {
                    description += " It has no read, write, or execute permission.";
                } else {
                    description += " It is marked ";
                    for (std::size_t index = 0; index < permissions.size(); ++index) {
                        if (index > 0U)
                            description += index + 1U == permissions.size() ? " and " : ", ";
                        description += permissions[index];
                    }
                    description += ".";
                }
            }
        } else if (event.event_type == "ListingStateChanged") {
            const auto assembly = readable_field("assembly");
            const auto mnemonic = readable_field("mnemonic");
            const auto length = readable_field("length");
            description = "Updated the project instruction listing";
            if (!assembly.empty())
                description += " with the decoded instruction \"" + assembly + "\"";
            else if (!mnemonic.empty())
                description += " with a decoded " + mnemonic + " instruction";
            if (!length.empty())
                description += " (" + length + " bytes)";
            description += ". The current listing now records this instruction.";
        } else if (event.event_type == "FunctionStateChanged") {
            const auto name = readable_field("name");
            const auto instructions = count_phrase(field("instruction_start_count"), "instruction start",
                                                    "instruction starts");
            const auto blocks = count_phrase(field("block_count"), "control-flow block", "control-flow blocks");
            description = "Stored a function body snapshot" + named(name);
            if (!instructions.empty() || !blocks.empty()) {
                description += " containing ";
                description += instructions.empty() ? blocks : instructions;
                if (!instructions.empty() && !blocks.empty())
                    description += " across " + blocks;
            }
            if (!field("status").empty())
                description += "; its recorded analysis status is \"" + readable_field("status") + "\"";
            description += ". This is the function body state represented by this event.";
        } else if (event.event_type == "FunctionMetadataStateChanged") {
            description = "Updated metadata for function" + named(readable_field("name"));
            const auto parameters = count_phrase(field("signature.parameter_count"), "signature parameter",
                                                 "signature parameters");
            if (!parameters.empty())
                description += " with " + parameters;
            if (!field("signature.calling_convention").empty())
                description += " using the \"" + readable_field("signature.calling_convention") +
                               "\" calling convention";
            description += ". This metadata-only event leaves the separately tracked function body unchanged.";
        } else if (event.event_type == "SymbolStateChanged") {
            const auto name = readable_field("name");
            const auto name_space = readable_field("namespace");
            description = "Set the current project symbol entry to";
            if (!name_space.empty())
                description += " \"" + name_space + "::" + (name.empty() ? std::string{"(unnamed)"} : name) + "\"";
            else if (!name.empty())
                description += " \"" + name + "\"";
            else
                description += " the recorded symbol value";
            description += ".";
        } else if (event.event_type == "TypeStateChanged") {
            const auto name = readable_field("name");
            const auto kind = readable_field("kind");
            const auto size = readable_field("size");
            description = "Stored data type" + named(name);
            if (!kind.empty())
                description += " as a " + kind;
            if (!size.empty())
                description += " occupying " + size + " bytes";
            description += " in the project type registry.";
        } else if (event.event_type == "TypeFileStateChanged") {
            description = "Updated the generated type-file binding" + named(readable_field("relative_path"));
            const auto types = count_phrase(field("type_count"), "data type", "data types");
            if (!types.empty())
                description += " to include " + types;
            description += ".";
        } else if (event.event_type == "TypeRemoved") {
            description = "Removed a data type from the current project type registry. "
                           "Its historical event remains in the project log.";
        } else if (event.event_type == "TypeFileRemoved") {
            description = "Removed a generated type-file binding from the project. "
                           "Its historical event remains in the project log.";
        } else if (event.event_type == "AnalysisRunStateChanged") {
            const auto status = readable_field("status");
            description = "Recorded the analysis run status";
            if (!status.empty())
                description += " as" + named(status);
            description += ". This updates the durable run lifecycle state.";
        } else if (event.event_type == "HypothesisRecorded") {
            const auto kind = readable_field("kind");
            description = "Recorded an immutable hypothesis candidate";
            if (!kind.empty())
                description += " of kind" + named(kind);
            description += " in project evidence history. Recording a candidate alone does not activate its support.";
        } else if (event.event_type == "DerivationRecorded") {
            const auto recipe = readable_field("recipe key");
            const auto premises = count_phrase(field("premise count"), "premise", "premises");
            description = "Recorded a derivation recipe" + named(recipe);
            if (!premises.empty())
                description += " with " + premises;
            description += ". This adds provenance evidence; a separate activation event determines whether "
                           "the derivation currently supports its conclusion.";
        } else if (event.event_type == "HypothesisSupportActivated") {
            description = "Activated support for a recorded derivation. Its conclusion can become eligible "
                           "when the derivation's required premises are also eligible.";
        } else if (event.event_type == "HypothesisSupportWithdrawn") {
            description = "Withdrew one support activation. The associated derivation no longer uses this "
                           "assertion; its conclusion can remain eligible if other active support exists.";
        } else if (event.event_type == "HypothesisProducerPublicationSet") {
            const auto producer = readable_field("producer");
            const auto version = readable_field("producer version");
            const auto scope = readable_field("scope");
            const auto activations = count_phrase(field("activation count"), "support activation",
                                                   "support activations");
            description = producer.empty() ? "Replaced a completed producer output set"
                                            : "Replaced the completed output set published by" + named(producer);
            if (!version.empty())
                description += " (version \"" + version + "\")";
            if (!scope.empty())
                description += " in scope \"" + scope + "\"";
            if (!activations.empty())
                description += " with " + activations;
            description += ". Outputs omitted from the replacement set have their prior support withdrawn.";
        } else if (event.event_type == "SemanticAuthorityChanged") {
            auto kind = readable_field("kind");
            std::ranges::replace(kind, '_', ' ');
            const auto authority = readable_field("authority");
            description = "Changed the authority for this resource's " +
                          (kind.empty() ? std::string{"semantic"} : kind) + " state";
            description += authority.empty() ? " to the recorded source" : " to" + named(authority);
            description += ". Reads for this state now follow that authority.";
        } else {
            // Future event kinds keep a useful history sentence without assigning a state effect this presenter
            // cannot verify.
            const auto event_kind = readable_value(
                event.event_type.substr(0U, std::min<std::size_t>(event.event_type.size(), 128U)));
            const auto kind = humanize_event_type(event_kind.empty() ? std::string_view{"unknown event"} : event_kind);
            const auto aggregate = readable_value(event.aggregate_kind);
            description = "Recorded a " + kind + " event";
            if (!aggregate.empty())
                description += " for the project's " + aggregate + " state";
            description += ". Its precise state effect is not described here; see the recorded event "
                           "facts for details.";
        }
        if (description.size() > 900U) {
            description.resize(897U);
            description += "...";
        }
        return description;
    }

    /// Splits an unknown future event spelling into readable words without assigning it invented semantics.
    /// @param value Exact event kind stored in the envelope.
    /// @return Human-readable words preserving the original kind's meaning and order.
    [[nodiscard]] static std::string humanize_event_type(std::string_view value) {
        std::string result;
        result.reserve(value.size() + 8U);
        for (std::size_t index = 0; index < value.size(); ++index) {
            const auto character = static_cast<unsigned char>(value[index]);
            if (index > 0U && std::isupper(character) != 0 &&
                (std::islower(static_cast<unsigned char>(value[index - 1U])) != 0 ||
                 std::isdigit(static_cast<unsigned char>(value[index - 1U])) != 0))
                result.push_back(' ');
            result.push_back(static_cast<char>(character));
        }
        return result.empty() ? "Unknown event" : result;
    }

    /// Filesystem location of the SQLite database backing these projections.
    std::filesystem::path path_;
    /// SQLite connection used to read and persist the current projection.
    std::shared_ptr<SqliteConnection> connection_;
    /// Project identity that scopes this value or operation.
    std::optional<core::ProjectId> project_;
};

} // namespace recode::runtime::storage
