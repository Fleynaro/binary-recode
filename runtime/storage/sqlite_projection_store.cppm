// Module purpose: This module persists event identities, payloads, checkpoints, and materialized software-model rows in
// SQLite so projection state can be recovered durably.
export module recode.runtime.storage.projection;

import std;
import recode.core;
import recode.core.contracts.projection;
import recode.core.events.event;
import recode.core.events.hypothesis;
import recode.core.function_candidates;
import recode.core.struct_field;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.reference_projection;
import recode.runtime.telemetry;

export namespace recode::runtime::storage {

namespace core = recode::core;
namespace telemetry = recode::runtime::telemetry;

/// Persists a replaceable projection checkpoint and applied-event identity in SQLite.
class SqliteProjectionStore final : public core::contracts::IProjectionStore {
public:
    /// Creates a store over the project projection path.
    /// @param path Filesystem path of the selected artifact or resource.
    explicit SqliteProjectionStore(std::filesystem::path path) : path_(std::move(path)) {}

    /// Opens the database and initializes the durable projection schema.
    /// @param project Project identity that scopes this operation.
    [[nodiscard]] core::Result<void> open(const core::ProjectId& project) override {
        telemetry::Span span{"storage.sqlite_projection.open", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project.value());
        auto connection = SqliteConnection::open(path_);
        if (!connection) {
            span.attribute("recode.storage.sqlite.failure_stage", "open_connection");
            span.fail(connection.error(), "open_connection");
            return std::unexpected(connection.error());
        }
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
            "CREATE TABLE IF NOT EXISTS event_history_fts_v2_keys(project_id TEXT NOT NULL,event_id TEXT NOT NULL,"
            "PRIMARY KEY(project_id,event_id));"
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
            "CREATE TABLE IF NOT EXISTS data_objects(entity_id TEXT PRIMARY KEY, address INTEGER NOT NULL, type TEXT "
            "NOT NULL, value TEXT NOT NULL);"
            "CREATE TABLE IF NOT EXISTS data_types(entity_id TEXT PRIMARY KEY, name TEXT NOT NULL, kind TEXT NOT NULL, "
            "size INTEGER NOT NULL, payload TEXT NOT NULL, revision INTEGER NOT NULL);"
            "CREATE TABLE IF NOT EXISTS data_type_files(entity_id TEXT PRIMARY KEY, relative_path TEXT NOT NULL, "
            "payload TEXT NOT NULL, revision INTEGER NOT NULL);");
        if (!schema) {
            span.attribute("recode.storage.sqlite.failure_stage", "create_schema");
            span.fail(schema.error(), "create_schema");
            return std::unexpected(schema.error());
        }
        // Older databases may still have only the original placeholder columns, so migrate this replaceable view
        // before event replay attempts to insert complete producer-owned rows.
        if (const auto reference_schema = ensure_analyzer_reference_projection_schema(*connection_); !reference_schema) {
            span.attribute("recode.storage.sqlite.failure_stage", "migrate_reference_schema");
            span.fail(reference_schema.error(), "migrate_reference_schema");
            return std::unexpected(reference_schema.error());
        }
        // Existing projections add this replaceable presentation column in place; startup replay repopulates it from
        // the authoritative event log without changing durable event payloads or their compatibility contract.
        const auto history_columns = connection_->query_text_rows("PRAGMA table_info(event_history);", {});
        if (!history_columns) {
            span.attribute("recode.storage.sqlite.failure_stage", "inspect_history_schema");
            span.fail(history_columns.error(), "inspect_history_schema");
            return std::unexpected(history_columns.error());
        }
        const bool has_description_column = std::ranges::any_of(*history_columns, [](const auto& column) {
            return column.size() > 1U && column[1] == "description";
        });
        if (!has_description_column) {
            if (const auto migrated = connection_->execute(
                    "ALTER TABLE event_history ADD COLUMN description TEXT NOT NULL DEFAULT '';");
                !migrated) {
                span.attribute("recode.storage.sqlite.failure_stage", "migrate_history_description");
                span.fail(migrated.error(), "migrate_history_description");
                return std::unexpected(migrated.error());
            }
        }
        // The prior unicode-word index cannot match substrings inside identifiers such as GetTickCount. Rebuild the
        // replacement trigram index atomically from the persisted search projection before retiring that old table.
        const auto indexed_rows = connection_->query_text_rows("SELECT 1 FROM event_history_fts_v2 LIMIT 1;", {});
        if (!indexed_rows) {
            span.attribute("recode.storage.sqlite.failure_stage", "inspect_search_index");
            span.fail(indexed_rows.error(), "inspect_search_index");
            return std::unexpected(indexed_rows.error());
        }
        bool search_index_rebuilt{};
        if (indexed_rows->empty()) {
            const auto history_rows = connection_->query_text_rows("SELECT 1 FROM event_history LIMIT 1;", {});
            if (!history_rows) {
                span.attribute("recode.storage.sqlite.failure_stage", "inspect_search_source");
                span.fail(history_rows.error(), "inspect_search_source");
                return std::unexpected(history_rows.error());
            }
            if (!history_rows->empty()) {
                const auto rebuilt = connection_->execute(
                    "INSERT INTO event_history_fts_v2(project_id,event_id,search_text) "
                    "SELECT project_id,event_id,search_text FROM event_history;");
                if (!rebuilt) {
                    span.attribute("recode.storage.sqlite.failure_stage", "rebuild_search_index");
                    span.fail(rebuilt.error(), "rebuild_search_index");
                    return std::unexpected(rebuilt.error());
                }
                search_index_rebuilt = true;
            }
        }
        // FTS5 does not index its UNINDEXED identity columns. Mirror existing identities into a B-tree so writes can
        // test idempotency without scanning the entire virtual table once for every event.
        const auto indexed_keys = connection_->execute(
            "INSERT OR IGNORE INTO event_history_fts_v2_keys(project_id,event_id) "
            "SELECT project_id,event_id FROM event_history_fts_v2;");
        if (!indexed_keys) {
            span.attribute("recode.storage.sqlite.failure_stage", "backfill_search_index_keys");
            span.fail(indexed_keys.error(), "backfill_search_index_keys");
            return std::unexpected(indexed_keys.error());
        }
        const auto retired_index = connection_->execute("DROP TABLE IF EXISTS event_history_fts;");
        if (!retired_index) {
            span.attribute("recode.storage.sqlite.failure_stage", "retire_legacy_search_index");
            span.fail(retired_index.error(), "retire_legacy_search_index");
            return std::unexpected(retired_index.error());
        }
        const std::vector<std::string> project_value{project.value()};
        const auto metadata = connection_->execute(
            "INSERT OR IGNORE INTO project_metadata(project_id,state) VALUES(?, 'ready');", project_value);
        if (!metadata) {
            span.attribute("recode.storage.sqlite.failure_stage", "ensure_project_metadata");
            span.fail(metadata.error(), "ensure_project_metadata");
            return std::unexpected(metadata.error());
        }
        span.attribute("recode.storage.sqlite.search_index_rebuilt", search_index_rebuilt);
        span.result("opened_and_migrated");
        return {};
    }

    /// Persists one event through the same transaction path used for larger commits.
    /// @param event Committed event envelope whose durable rows and checkpoint must be advanced.
    /// @return Success after the event is stored, or a SQLite persistence error.
    [[nodiscard]] core::Result<void> persist(const core::events::EventEnvelope& event) override {
        return persist_batch(std::span{&event, 1});
    }

    /// Persists a complete event batch in one SQLite transaction.
    /// @param events Committed event envelopes whose durable rows and checkpoint must be advanced in input order.
    /// @return Success after commit, or the persistence error with the transaction rolled back when possible.
    [[nodiscard]] core::Result<void>
    persist_batch(std::span<const core::events::EventEnvelope> events) override {
        telemetry::Span span{"storage.sqlite_projection.persist_batch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.sqlite.event_count", static_cast<std::int64_t>(events.size()));
        if (!connection_ || !project_) {
            auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                           "SQLite projection store is not open");
            span.fail(error, "validate_store");
            return std::unexpected(std::move(error));
        }
        if (events.empty()) {
            // Empty appends have no projection state to advance and should not create a SQLite transaction.
            span.result("empty_batch");
            return {};
        }
        // A single transaction amortizes WAL commits across the complete result and prevents a failed batch from
        // leaving the durable projection checkpoint at an intermediate event.
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun) {
            span.fail(begun.error(), "begin_transaction");
            return std::unexpected(begun.error());
        }

        // Preserve the original write error while making a rollback failure actionable to the recovery caller.
        const auto rollback = [&](const core::Error& error) -> core::Result<void> {
            if (const auto rolled_back = connection_->execute("ROLLBACK;"); !rolled_back) {
                auto combined = error;
                combined.message.append("; SQLite rollback also failed (");
                combined.message.append(core::diagnostic_code_name(rolled_back.error().code));
                combined.message.append("): ");
                combined.message.append(rolled_back.error().message);
                combined.remediation =
                    "Close the project and rebuild its projection from the authoritative event history before retrying.";
                return std::unexpected(std::move(combined));
            }
            return std::unexpected(error);
        };

        // Event encoding remains unchanged; only its transaction owner moves from each event to the whole batch.
        for (std::size_t index = 0; index < events.size(); ++index) {
            if (const auto persisted = persist_event_in_transaction(events[index]); !persisted) {
                span.attribute("recode.storage.sqlite.failure_event_index", static_cast<std::int64_t>(index));
                span.attribute("recode.event.sequence",
                               static_cast<std::int64_t>(events[index].global_sequence));
                span.attribute("recode.event.type", events[index].event_type);
                auto error = rollback(persisted.error());
                span.fail(error.error(), "persist_event");
                return error;
            }
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            auto error = rollback(committed.error());
            span.fail(error.error(), "commit_transaction");
            return error;
        }
        span.result("persisted");
        return {};
    }

private:
    /// Writes one event's projection rows while the caller owns the enclosing SQLite transaction.
    /// @param event Committed event envelope whose history, entity state, and checkpoint rows are written.
    /// @return Success after its rows are staged, or the first encoding or SQLite statement error.
    /// @pre An active SQLite transaction exists; the batch owner rolls back when this function returns an error.
    [[nodiscard]] core::Result<void>
    persist_event_in_transaction(const core::events::EventEnvelope& event) {
        const auto fail = [](const core::Error& error) -> core::Result<void> {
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

        auto fields = history_fields(event.event_type, event.schema_version, event.payload);
        const auto related_facts = hypothesis_context_fields(event, fields);
        if (!related_facts)
            return fail(related_facts.error());
        fields.insert(fields.end(), related_facts->begin(), related_facts->end());
        std::vector<core::events::EventHistoryField> previous_type_fields;
        std::vector<core::events::EventHistoryField> previous_function_metadata_fields;
        bool previous_type_was_removed = false;
        if (event.event_type == "TypeStateChanged") {
            // Replay can start with materialized tables at final state, so only a lower-sequence event is a valid before-state.
            const auto previous = previous_type_state(event);
            if (!previous)
                return fail(previous.error());
            if (*previous) {
                previous_type_was_removed = (**previous).first == "TypeRemoved";
                previous_type_fields = std::move((**previous).second);
            }
        } else if (event.event_type == "FunctionMetadataStateChanged") {
            // Metadata snapshots share their own aggregate partition, so a body event can never become their before-state.
            const auto previous = previous_event_fields(event.aggregate_kind, event.aggregate_id, event.event_type,
                                                        event.global_sequence);
            if (!previous)
                return fail(previous.error());
            previous_function_metadata_fields = std::move(*previous);
        }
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
        const auto description = history_description(event, fields, previous_type_fields, previous_type_was_removed,
                                                     previous_function_metadata_fields);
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
        const std::vector<std::string> search_key_values{project_->value(), event_id};
        const auto search_key_exists = connection_->scalar_u64(
            "SELECT EXISTS(SELECT 1 FROM event_history_fts_v2_keys WHERE project_id=? AND event_id=?);",
            search_key_values);
        if (!search_key_exists)
            return fail(search_key_exists.error());
        if (*search_key_exists == 0U) {
            // The ordinary primary-key table bounds this check to one B-tree lookup; the prior equivalent FTS5
            // subquery scanned every unindexed identity row and made large first-time batches quadratic.
            const std::vector<std::string> search_values{project_->value(), event_id, searchable_text};
            if (const auto indexed = connection_->execute(
                    "INSERT INTO event_history_fts_v2(project_id,event_id,search_text) VALUES(?,?,?);", search_values);
                !indexed)
                return fail(indexed.error());
            if (const auto keyed = connection_->execute(
                    "INSERT INTO event_history_fts_v2_keys(project_id,event_id) VALUES(?,?);", search_key_values);
                !keyed)
                return fail(keyed.error());
        }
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
        if (event.event_type == core::events::analyzer_reference_set_state_changed_event_type) {
            entity_result = persist_analyzer_reference_set(*connection_, event);
        } else if (event.event_type == "MemoryStateChanged") {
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
        return {};
    }

public:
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
        telemetry::Span span{"storage.sqlite_projection.flush", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.sqlite.checkpoint.mode", "PASSIVE");
        if (!connection_)
            return {};
        const auto checkpoint = connection_->query_text_rows("PRAGMA wal_checkpoint(PASSIVE);");
        if (!checkpoint) {
            span.attribute("recode.storage.sqlite.failure_stage", "passive_checkpoint");
            span.fail(checkpoint.error(), "passive_checkpoint");
            return std::unexpected(checkpoint.error());
        }
        if (checkpoint->size() != 1U || checkpoint->front().size() != 3U) {
            auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                           "SQLite passive checkpoint returned an unexpected result shape");
            span.attribute("recode.storage.sqlite.failure_stage", "decode_checkpoint_result");
            span.fail(error, "decode_checkpoint_result");
            return std::unexpected(std::move(error));
        }
        std::array<std::int64_t, 3> checkpoint_values{};
        for (std::size_t index = 0; index < checkpoint_values.size(); ++index) {
            const auto& value = checkpoint->front()[index];
            const auto [end, parse_error] =
                std::from_chars(value.data(), value.data() + value.size(), checkpoint_values[index]);
            if (parse_error != std::errc{} || end != value.data() + value.size()) {
                auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                               "SQLite passive checkpoint returned non-integer progress");
                span.attribute("recode.storage.sqlite.failure_stage", "decode_checkpoint_progress");
                span.fail(error, "decode_checkpoint_progress");
                return std::unexpected(std::move(error));
            }
        }
        const auto busy = checkpoint_values[0];
        const auto log_pages = checkpoint_values[1];
        const auto checkpointed_pages = checkpoint_values[2];
        const bool checkpoint_complete = busy == 0 && log_pages == checkpointed_pages;
        span.attribute("recode.storage.sqlite.checkpoint.busy", busy);
        span.attribute("recode.storage.sqlite.checkpoint.log_pages", log_pages);
        span.attribute("recode.storage.sqlite.checkpoint.checkpointed_pages", checkpointed_pages);
        span.attribute("recode.storage.sqlite.checkpoint.complete", checkpoint_complete);
        span.result(checkpoint_complete ? "checkpoint_complete" : "partial_checkpoint");
        telemetry::log(telemetry::Severity::debug, "storage", "SQLite passive checkpoint completed",
                       std::array{telemetry::Field{"recode.storage.sqlite.checkpoint.mode", std::string{"PASSIVE"}},
                                  telemetry::Field{"recode.storage.sqlite.checkpoint.busy", busy},
                                  telemetry::Field{"recode.storage.sqlite.checkpoint.log_pages", log_pages},
                                  telemetry::Field{"recode.storage.sqlite.checkpoint.checkpointed_pages",
                                                   checkpointed_pages},
                                  telemetry::Field{"recode.storage.sqlite.checkpoint.complete",
                                                   checkpoint_complete}});
        return {};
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

    /// Loads the latest preceding state event for the same type aggregate from the immutable history projection.
    /// @param event Current complete type snapshot; its aggregate identity and sequence define the lookup boundary.
    /// @return The prior event kind and decoded facts, or an empty value when this is the first recorded state.
    [[nodiscard]] core::Result<std::optional<std::pair<std::string, std::vector<core::events::EventHistoryField>>>>
    previous_type_state(const core::events::EventEnvelope& event) const {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite project history is not open"));
        const std::vector<std::string> values{project_->value(), event.aggregate_kind, event.aggregate_id,
                                              padded_decimal(event.global_sequence)};
        const auto rows = connection_->query_text_rows(
            "SELECT h.event_type,h.schema_version,p.payload FROM event_history h "
            "JOIN projection_events p ON p.event_id=h.event_id WHERE h.project_id=? AND h.aggregate_kind=? AND "
            "h.aggregate_id=? AND h.sequence_key<? AND h.event_type IN ('TypeStateChanged','TypeRemoved') "
            "ORDER BY h.sequence_key DESC LIMIT 1;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<std::pair<std::string, std::vector<core::events::EventHistoryField>>>{};
        const auto& row = rows->front();
        if (row.size() != 3U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite type history row has an unexpected shape"));
        const auto schema_version = parse_decimal(row[1]);
        if (!schema_version || *schema_version > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite type history schema version is malformed"));
        auto fields = history_fields(row[0], static_cast<std::uint32_t>(*schema_version), row[2]);
        return std::optional<std::pair<std::string, std::vector<core::events::EventHistoryField>>>{
            std::in_place, row[0], std::move(fields)};
    }

    /// Loads an earlier typed event for a bounded, exact aggregate reference during event projection.
    /// @param aggregate_kind Aggregate namespace that owns the requested immutable record.
    /// @param aggregate_id Stable record identity named by the current event.
    /// @param event_type Exact schema event spelling expected for the historical record.
    /// @param before_sequence Exclusive upper sequence bound that keeps replay explanations deterministic.
    /// @return Decoded facts from the latest matching event, or an empty vector when the reference is unavailable.
    [[nodiscard]] core::Result<std::vector<core::events::EventHistoryField>> previous_event_fields(
        std::string_view aggregate_kind, std::string_view aggregate_id, std::string_view event_type,
        std::uint64_t before_sequence) const {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite project history is not open"));
        const std::vector<std::string> values{project_->value(), std::string{aggregate_kind},
                                              std::string{aggregate_id}, std::string{event_type},
                                              padded_decimal(before_sequence)};
        const auto rows = connection_->query_text_rows(
            "SELECT h.schema_version,p.payload FROM event_history h JOIN projection_events p ON p.event_id=h.event_id "
            "WHERE h.project_id=? AND h.aggregate_kind=? AND h.aggregate_id=? AND h.event_type=? AND "
            "h.sequence_key<? ORDER BY h.sequence_key DESC LIMIT 1;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::vector<core::events::EventHistoryField>{};
        const auto& row = rows->front();
        if (row.size() != 2U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite related event row has an unexpected shape"));
        const auto schema_version = parse_decimal(row[0]);
        if (!schema_version || *schema_version > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite related event schema version is malformed"));
        return history_fields(event_type, static_cast<std::uint32_t>(*schema_version), row[1]);
    }

    /// Resolves only the candidate facts needed to explain derivation and support lifecycle events.
    /// @param event Current derivation, activation, or withdrawal whose sequence pins every lookup.
    /// @param fields Decoded facts identifying the derivation or support activation referenced by the event.
    /// @return Bounded, human-readable candidate facts; missing historical references remain an honest omission.
    [[nodiscard]] core::Result<std::vector<core::events::EventHistoryField>> hypothesis_context_fields(
        const core::events::EventEnvelope& event,
        const std::vector<core::events::EventHistoryField>& fields) const {
        using core::events::EventHistoryField;
        const auto value = [](const std::vector<EventHistoryField>& source, std::string_view key) -> std::string_view {
            const auto found = std::ranges::find(source, key, &EventHistoryField::key);
            return found == source.end() ? std::string_view{} : found->value;
        };
        if (event.event_type != core::events::derivation_recorded_event_type &&
            event.event_type != core::events::support_activated_event_type &&
            event.event_type != core::events::support_withdrawn_event_type)
            return std::vector<EventHistoryField>{};

        std::string derivation_id;
        std::string conclusion_id;
        if (event.event_type == core::events::derivation_recorded_event_type) {
            derivation_id = event.aggregate_id;
            conclusion_id = std::string{value(fields, "conclusion hypothesis")};
        } else if (event.event_type == core::events::support_activated_event_type) {
            derivation_id = std::string{value(fields, "derivation")};
        } else {
            const auto activation = previous_event_fields("support-activation", event.aggregate_id,
                                                          core::events::support_activated_event_type,
                                                          event.global_sequence);
            if (!activation)
                return std::unexpected(activation.error());
            derivation_id = std::string{value(*activation, "derivation")};
        }

        if (conclusion_id.empty() && !derivation_id.empty() &&
            event.event_type != core::events::derivation_recorded_event_type) {
            const auto derivation = previous_event_fields("derivation", derivation_id,
                                                          core::events::derivation_recorded_event_type,
                                                          event.global_sequence);
            if (!derivation)
                return std::unexpected(derivation.error());
            conclusion_id = std::string{value(*derivation, "conclusion hypothesis")};
        }
        if (conclusion_id.empty())
            return std::vector<EventHistoryField>{};

        const auto hypothesis = previous_event_fields("hypothesis", conclusion_id,
                                                      core::events::hypothesis_recorded_event_type,
                                                      event.global_sequence);
        if (!hypothesis)
            return std::unexpected(hypothesis.error());
        static constexpr std::array descriptive_facts{
            "kind", "candidate byte offset", "candidate storage width bytes", "candidate type interpretation",
            "candidate has path guard", "candidate guard precision", "candidate has condition context",
            "candidate body range count", "candidate instruction count", "candidate instruction evidence bytes"};
        std::vector<EventHistoryField> related;
        related.reserve(descriptive_facts.size());
        for (const auto key : descriptive_facts) {
            const auto fact = value(*hypothesis, key);
            if (!fact.empty())
                related.push_back(EventHistoryField{"related hypothesis " + std::string{key}, std::string{fact}});
        }
        return related;
    }

    /// Adds safe summary facts from known meaning-bearing candidate payload codecs.
    /// @param fields Destination history fields retained for inspector and presentation use.
    /// @param kind Versioned hypothesis kind that selects a typed payload decoder.
    /// @param payload_key Canonical opaque bytes owned by the hypothesis identity; bytes are never rendered directly.
    static void append_hypothesis_payload_facts(std::vector<core::events::EventHistoryField>& fields,
                                                std::string_view kind, std::string_view payload_key) {
        const auto append = [&](std::string key, std::string value) {
            if (fields.size() < 64U && value.size() <= 4096U)
                fields.push_back(core::events::EventHistoryField{std::move(key), std::move(value)});
        };
        if (kind == core::struct_field_hypothesis_kind) {
            const auto candidate = core::decode_struct_field_hypothesis_payload(payload_key);
            if (!candidate)
                return;
            append("candidate byte offset", std::to_string(candidate->byte_offset));
            append("candidate storage width bytes", std::to_string(candidate->storage_width_bytes));
            append("candidate type interpretation",
                   candidate->field_type
                       ? std::string{core::type_interpretation_level_name(candidate->field_type->level)}
                       : std::string{"unknown"});
            append("candidate has path guard", candidate->guard_expression ? "yes" : "no");
            const auto precision = candidate->guard_precision == core::GuardPrecision::exact
                                       ? "exact"
                                   : candidate->guard_precision == core::GuardPrecision::necessary_overapproximation
                                       ? "necessary over-approximation"
                                       : "unknown";
            append("candidate guard precision", precision);
            append("candidate has condition context", candidate->condition_context.value().empty() ? "no" : "yes");
        } else if (kind == core::array_field_hypothesis_kind) {
            const auto candidate = core::decode_array_field_hypothesis_payload(payload_key);
            if (!candidate)
                return;
            append("candidate byte offset", std::to_string(candidate->byte_offset));
            append("candidate pointer width bytes", std::to_string(candidate->pointer_width_bytes));
            append("candidate access width bytes", std::to_string(candidate->access_width_bytes));
            append("candidate dimension count", std::to_string(candidate->dimensions.size()));
            append("candidate extent knowledge", "unknown");
            for (std::size_t index = 0U; index < candidate->dimensions.size(); ++index) {
                const auto prefix = "candidate dimension " + std::to_string(index + 1U);
                append(prefix + " stride bytes", std::to_string(candidate->dimensions[index].stride_bytes));
                append(prefix + " extent", candidate->dimensions[index].extent
                                               ? std::to_string(*candidate->dimensions[index].extent)
                                               : std::string{"unknown"});
            }
        } else if (kind == "FunctionBodyHypothesis.v1") {
            const auto candidate = core::decode_function_body_hypothesis_payload(payload_key);
            if (!candidate)
                return;
            std::uint64_t evidence_bytes{};
            for (const auto& instruction : candidate->instruction_evidence)
                evidence_bytes += static_cast<std::uint64_t>(instruction.bytes.size());
            append("candidate body range count", std::to_string(candidate->body_ranges.size()));
            append("candidate instruction count", std::to_string(candidate->instruction_starts.size()));
            append("candidate instruction evidence bytes", std::to_string(evidence_bytes));
        }
    }

    /// Identifies durable event kinds whose payload contract is the escaped key/value codec.
    /// @param event_type Exact versioned event spelling from the authoritative envelope.
    /// @return True only when the decoder may safely treat payload bytes as UTF-8 key/value text.
    [[nodiscard]] static bool is_field_payload_event(std::string_view event_type) {
        static constexpr std::array event_types{
            "ProjectCreated", "ProjectInputsChanged", "MemoryStateChanged", "ListingStateChanged",
            "FunctionStateChanged", "FunctionMetadataStateChanged", "SymbolStateChanged", "TypeStateChanged",
            "TypeFileStateChanged", "TypeRemoved", "TypeFileRemoved", "AnalysisRunStateChanged",
            "LegacyFunctionStateMigrationManifestRecorded", "SemanticAuthorityChanged"};
        return event_type == core::events::analyzer_reference_set_state_changed_event_type ||
               std::ranges::find(event_types, event_type) != event_types.end();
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
        if (event_type == core::events::analyzer_reference_set_state_changed_event_type) {
            const auto decoded = core::events::decode_fields(payload);
            const auto append = [&](std::string key, std::string_view source_key) {
                const auto found = decoded.find(std::string{source_key});
                if (found != decoded.end() && found->second.size() <= 4096U)
                    fields.push_back(EventHistoryField{std::move(key), found->second});
            };
            // Large complete-set payloads remain exact in the inspector bytes, while their decoded summary stays
            // bounded so a history detail never expands one analyzer run into an unbounded JSON object.
            append("producer", "producer_id");
            append("producer version", "producer_version");
            append("scope", "scope");
            append("read-set fingerprint", "read_set_fingerprint");
            append("reference count", "reference_count");
            const auto count = decoded.find("reference_count");
            std::uint64_t reference_count{};
            if (count != decoded.end()) {
                const auto [end, error] = std::from_chars(count->second.data(),
                                                          count->second.data() + count->second.size(),
                                                          reference_count);
                if (error == std::errc{} && end == count->second.data() + count->second.size()) {
                    for (std::uint64_t index = 0; index < std::min<std::uint64_t>(reference_count, 4U); ++index) {
                        const auto prefix = "reference." + std::to_string(index) + ".";
                        append("reference " + std::to_string(index + 1U) + " source space",
                               prefix + "source_space");
                        append("reference " + std::to_string(index + 1U) + " source address",
                               prefix + "source_address");
                        append("reference " + std::to_string(index + 1U) + " target address",
                               prefix + "target_address");
                        append("reference " + std::to_string(index + 1U) + " kind", prefix + "kind");
                        append("reference " + std::to_string(index + 1U) + " access", prefix + "access");
                    }
                }
            }
            return fields;
        }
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
                    append_hypothesis_payload_facts(fields, record.identity.kind, record.identity.payload_key);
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
            "producer", "producer version", "recipe key", "reference count"};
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
            {"LegacyFunctionStateMigrationManifestRecorded", "Import legacy function state"},
            {"HypothesisRecorded", "Record hypothesis candidate"},
            {"DerivationRecorded", "Record derivation evidence"},
            {"HypothesisSupportActivated", "Activate hypothesis support"},
            {"HypothesisSupportWithdrawn", "Withdraw hypothesis support"},
            {"HypothesisProducerPublicationSet", "Update producer support set"},
            {"SemanticAuthorityChanged", "Change semantic authority"}};
        const auto title = titles.find(event.event_type);
        std::string readable_title = event.event_type == core::events::analyzer_reference_set_state_changed_event_type
                                         ? "Update analyzer references"
                                         : title == titles.end() ? humanize_event_type(event.event_type) : title->second;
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
        } else if (event.event_type == core::events::analyzer_reference_set_state_changed_event_type) {
            summary = std::string{field("reference count")} + " analyzer references";
        } else if (event.event_type == "SemanticAuthorityChanged") {
            summary = std::string{field("kind")} + " → " + std::string{field("authority")};
        }
        if (summary.size() > 180U)
            summary.resize(180U);
        return {std::move(readable_title), std::move(summary)};
    }

    /// Describes a complete type snapshot, using its prior recorded state when that state is available.
    /// @param fields Complete decoded facts from the current snapshot.
    /// @param previous_fields Facts from the immediately preceding type-state event for this aggregate.
    /// @param previous_was_removed True when a TypeRemoved event separates this snapshot from its predecessor.
    /// @return Bounded prose describing the current layout or concrete changes without exposing opaque IDs.
    [[nodiscard]] static std::string describe_type_snapshot(
        const std::vector<core::events::EventHistoryField>& fields,
        const std::vector<core::events::EventHistoryField>& previous_fields, bool previous_was_removed) {
        using Field = core::events::EventHistoryField;
        const auto value = [](const std::vector<Field>& source, std::string_view key) -> std::string_view {
            const auto found = std::ranges::find(source, key, &Field::key);
            return found == source.end() ? std::string_view{} : found->value;
        };
        const auto has_field = [](const std::vector<Field>& source, std::string_view key) {
            return std::ranges::find(source, key, &Field::key) != source.end();
        };
        const auto readable = [&](const std::vector<Field>& source, std::string_view key) -> std::string {
            const auto candidate = value(source, key);
            if (candidate.size() > 180U || std::ranges::any_of(candidate, [](char raw) {
                    return static_cast<unsigned char>(raw) < 0x20U;
                }))
                return {};
            return std::string{candidate};
        };
        const auto number = [&](const std::vector<Field>& source, std::string_view key)
            -> std::optional<std::uint64_t> {
            const auto text = value(source, key);
            if (text.empty() || text.size() > 20U ||
                !std::ranges::all_of(text, [](char digit) { return digit >= '0' && digit <= '9'; }))
                return std::nullopt;
            std::uint64_t parsed{};
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed);
            if (error != std::errc{} || end != text.data() + text.size())
                return std::nullopt;
            return parsed;
        };
        const auto count_phrase = [](std::uint64_t count, std::string_view singular,
                                     std::string_view plural) {
            return std::to_string(count) + " " + std::string{count == 1U ? singular : plural};
        };

        const auto name = readable(fields, "name");
        auto kind = readable(fields, "kind");
        std::ranges::replace(kind, '_', ' ');
        const auto size = number(fields, "size");
        const auto alignment = number(fields, "alignment");
        std::string description = previous_was_removed ? "Restored data type" :
                                  previous_fields.empty() ? "Recorded data type" : "Updated data type";
        if (!name.empty())
            description += " \"" + name + "\"";
        if (!kind.empty())
            description += (kind.front() == 'a' || kind.front() == 'e' || kind.front() == 'i' ||
                                    kind.front() == 'o' || kind.front() == 'u'
                                ? " as an "
                                : " as a ") + kind;
        if (size)
            description += " occupying " + std::to_string(*size) + " bytes";
        if (alignment)
            description += " with " + std::to_string(*alignment) + "-byte alignment";

        const auto field_count = number(fields, "field_count");
        const auto enum_count = number(fields, "enum_count");
        const auto parameter_count = number(fields, "signature.parameter_count");
        if (field_count && (kind == "structure" || kind == "union"))
            description += " and " + count_phrase(*field_count, "member", "members");
        else if (enum_count && kind == "enumeration")
            description += " and " + count_phrase(*enum_count, "named value", "named values");
        else if (parameter_count && kind == "function definition")
            description += " and " + count_phrase(*parameter_count, "signature parameter", "signature parameters");
        if (kind == "array")
            if (const auto elements = number(fields, "element_count"))
                description += " containing " + count_phrase(*elements, "element", "elements");

        if (previous_fields.empty() || previous_was_removed) {
            // A first-known snapshot cannot prove an earlier value, so summarize only facts encoded in this payload.
            if (field_count && *field_count > 0U && (kind == "structure" || kind == "union")) {
                const auto shown = std::min<std::uint64_t>(*field_count, 3U);
                for (std::uint64_t index = 0; index < shown; ++index) {
                    const auto prefix = "field." + std::to_string(index) + ".";
                    const auto member_name = readable(fields, prefix + "name");
                    const auto offset = number(fields, prefix + "offset");
                    const auto length = number(fields, prefix + "length");
                    if (member_name.empty())
                        continue;
                    description += index == 0U ? ": " : "; ";
                    description += "\"" + member_name + "\"";
                    if (offset)
                        description += " at byte offset " + std::to_string(*offset);
                    if (length)
                        description += " (" + std::to_string(*length) + " bytes)";
                    if (const auto bit_size = number(fields, prefix + "bit_size"); bit_size && *bit_size > 0U)
                        description += ", " + std::to_string(*bit_size) + " bits";
                }
                if (*field_count > shown)
                    description += "; and " + count_phrase(*field_count - shown, "additional member",
                                                               "additional members");
            } else if (enum_count && *enum_count > 0U && kind == "enumeration") {
                const auto shown = std::min<std::uint64_t>(*enum_count, 3U);
                for (std::uint64_t index = 0; index < shown; ++index) {
                    const auto prefix = "enum." + std::to_string(index) + ".";
                    const auto item_name = readable(fields, prefix + "name");
                    const auto item_value = readable(fields, prefix + "value");
                    if (item_name.empty())
                        continue;
                    description += index == 0U ? ": " : "; ";
                    description += item_name;
                    if (!item_value.empty())
                        description += " = " + item_value;
                }
                if (*enum_count > shown)
                    description += "; and " + count_phrase(*enum_count - shown, "additional value",
                                                               "additional values");
            } else if (parameter_count && *parameter_count > 0U && kind == "function definition") {
                const auto shown = std::min<std::uint64_t>(*parameter_count, 3U);
                for (std::uint64_t index = 0; index < shown; ++index) {
                    const auto parameter_name = readable(
                        fields, "signature.parameter." + std::to_string(index) + ".name");
                    if (parameter_name.empty())
                        continue;
                    description += index == 0U ? ": " : "; ";
                    description += "parameter \"" + parameter_name + "\"";
                }
                if (*parameter_count > shown)
                    description += "; and " + count_phrase(*parameter_count - shown, "additional parameter",
                                                               "additional parameters");
            }
            description += previous_was_removed
                               ? ". The prior type entry had been removed before this snapshot was recorded."
                               : ". This event records the complete type snapshot represented in the project registry.";
            return description;
        }

        std::vector<std::string> changes;
        std::size_t change_count{};
        const auto add_change = [&](std::string change) {
            ++change_count;
            if (changes.size() < 4U)
                changes.push_back(std::move(change));
        };
        const auto compare_text = [&](std::string_view key, std::string_view label) {
            // Older schemas may not have serialized a newer fact; absence is unknown, not an empty prior value.
            if (!has_field(previous_fields, key) || !has_field(fields, key))
                return;
            const auto before = readable(previous_fields, key);
            const auto after = readable(fields, key);
            if (before != after)
                add_change("Changed its " + std::string{label} + " from \"" + before + "\" to \"" + after + "\"");
        };
        const auto old_name = readable(previous_fields, "name");
        if (has_field(previous_fields, "name") && has_field(fields, "name") && old_name != name) {
            if (!old_name.empty() && !name.empty())
                add_change("Renamed it from \"" + old_name + "\" to \"" + name + "\"");
            else
                add_change("Changed its name");
        }
        compare_text("kind", "kind");
        if (has_field(previous_fields, "size") && has_field(fields, "size"))
            if (const auto previous_size = number(previous_fields, "size"); previous_size != size)
                add_change("Changed its size from " +
                           (previous_size ? std::to_string(*previous_size) : std::string{"unknown"}) + " to " +
                           (size ? std::to_string(*size) : std::string{"unknown"}) + " bytes");
        if (has_field(previous_fields, "alignment") && has_field(fields, "alignment"))
            if (const auto previous_alignment = number(previous_fields, "alignment");
                previous_alignment != alignment)
                add_change("Changed its alignment");
        if (has_field(previous_fields, "signed") && has_field(fields, "signed") &&
            value(previous_fields, "signed") != value(fields, "signed"))
            add_change("Changed its signedness");
        if (has_field(previous_fields, "element_type") && has_field(fields, "element_type") &&
            value(previous_fields, "element_type") != value(fields, "element_type"))
            add_change("Changed its referenced element type");
        if (has_field(previous_fields, "element_count") && has_field(fields, "element_count") &&
            value(previous_fields, "element_count") != value(fields, "element_count"))
            add_change("Changed its element count");
        if (has_field(previous_fields, "declaration") && has_field(fields, "declaration") &&
            value(previous_fields, "declaration") != value(fields, "declaration"))
            add_change("Updated its recorded declaration");
        if (has_field(previous_fields, "comment") && has_field(fields, "comment") &&
            value(previous_fields, "comment") != value(fields, "comment"))
            add_change("Updated its comment");
        if (has_field(previous_fields, "path") && has_field(fields, "path") &&
            value(previous_fields, "path") != value(fields, "path"))
            add_change("Changed its project path");
        if (has_field(previous_fields, "source_archive") && has_field(fields, "source_archive") &&
            value(previous_fields, "source_archive") != value(fields, "source_archive"))
            add_change("Changed its source archive association");
        if (has_field(previous_fields, "file_id") && has_field(fields, "file_id") &&
            value(previous_fields, "file_id") != value(fields, "file_id"))
            add_change("Changed its generated type-file association");
        if (has_field(previous_fields, "has_signature") && has_field(fields, "has_signature") &&
            value(previous_fields, "has_signature") != value(fields, "has_signature"))
            add_change("Added or removed its function signature");
        if (has_field(previous_fields, "signature.return_type") && has_field(fields, "signature.return_type") &&
            value(previous_fields, "signature.return_type") != value(fields, "signature.return_type"))
            add_change("Changed its signature return type");
        compare_text("signature.calling_convention", "signature calling convention");
        if (has_field(previous_fields, "signature.parameter_count") &&
            has_field(fields, "signature.parameter_count") &&
            value(previous_fields, "signature.parameter_count") != value(fields, "signature.parameter_count"))
            add_change("Changed its signature parameter count");
        static constexpr std::array<std::pair<std::string_view, std::string_view>, 4> signature_flags{{
            {"signature.variadic", "variadic signature flag"},
            {"signature.no_return", "no-return signature flag"},
            {"signature.inline", "inline signature flag"},
            {"signature.this_call", "this-call signature flag"}}};
        for (const auto& [key, label] : signature_flags) {
            if (has_field(previous_fields, key) && has_field(fields, key) &&
                value(previous_fields, key) != value(fields, key))
                add_change("Changed its " + std::string{label});
        }

        using ChildFacts = std::map<std::string, std::map<std::string, std::string>>;
        const auto load_children = [&](const std::vector<Field>& source, std::string_view prefix,
                                       std::string_view count_key, std::span<const std::string_view> properties) {
            ChildFacts children;
            std::vector<std::string> ordered_ids;
            const auto count = number(source, count_key);
            if (!count)
                return std::pair{std::move(children), std::move(ordered_ids)};
            // Payload bounds keep decoding finite; this cap also bounds replay-time diff work for adversarial histories.
            const auto inspected = std::min<std::uint64_t>(*count, 4096U);
            for (std::uint64_t index = 0; index < inspected; ++index) {
                const auto item_prefix = std::string{prefix} + std::to_string(index) + ".";
                const auto id = value(source, item_prefix + "id");
                if (id.empty())
                    continue;
                auto& facts = children[std::string{id}];
                for (const auto property : properties) {
                    const auto fact = value(source, item_prefix + std::string{property});
                    if (!fact.empty())
                        facts.emplace(property, fact);
                }
                if (ordered_ids.empty() || ordered_ids.back() != id)
                    ordered_ids.emplace_back(id);
            }
            return std::pair{std::move(children), std::move(ordered_ids)};
        };
        static constexpr std::array<std::string_view, 8> field_properties{
            "name", "type_id", "offset", "length", "bit_offset", "bit_size", "ordinal", "comment"};
        const auto [old_fields, old_field_order] = load_children(previous_fields, "field.", "field_count",
                                                                  std::span{field_properties});
        const auto [new_fields, new_field_order] = load_children(fields, "field.", "field_count",
                                                                  std::span{field_properties});
        const bool field_details_comparable = number(previous_fields, "field_count").has_value() &&
                                             number(fields, "field_count").has_value();
        if (!field_details_comparable && number(fields, "field_count").value_or(0U) > 0U &&
            !number(previous_fields, "field_count"))
            add_change("Recorded current member details that the prior event schema did not retain");
        if (field_details_comparable) {
            for (const auto& id : new_field_order) {
                const auto& current = new_fields.at(id);
                const auto old = old_fields.find(id);
                const auto current_name = current.contains("name") ? current.at("name") : std::string{};
                if (old == old_fields.end()) {
                    auto added = "Added field" + (current_name.empty() ? std::string{} : " \"" + current_name + "\"");
                    if (current.contains("offset"))
                        added += " at byte offset " + current.at("offset");
                    if (current.contains("length"))
                        added += " (" + current.at("length") + " bytes)";
                    add_change(std::move(added));
                    continue;
                }
                const auto& previous = old->second;
                const auto previous_name = previous.contains("name") ? previous.at("name") : std::string{};
                if (previous_name != current_name && !previous_name.empty() && !current_name.empty())
                    add_change("Renamed field \"" + previous_name + "\" to \"" + current_name + "\"");
                const auto display_name = current_name.empty() ? previous_name : current_name;
                if (previous.contains("type_id") != current.contains("type_id") ||
                    (previous.contains("type_id") && previous.at("type_id") != current.at("type_id")))
                    add_change("Changed the referenced type of field \"" + display_name + "\"");
                const auto old_offset = previous.contains("offset") ? previous.at("offset") : std::string{};
                const auto new_offset = current.contains("offset") ? current.at("offset") : std::string{};
                const auto old_length = previous.contains("length") ? previous.at("length") : std::string{};
                const auto new_length = current.contains("length") ? current.at("length") : std::string{};
                if (old_offset != new_offset || old_length != new_length)
                    add_change("Changed the byte layout of field \"" + display_name + "\" from offset " +
                               (old_offset.empty() ? std::string{"unknown"} : old_offset) + " and width " +
                               (old_length.empty() ? std::string{"unknown"} : old_length) + " to offset " +
                               (new_offset.empty() ? std::string{"unknown"} : new_offset) + " and width " +
                               (new_length.empty() ? std::string{"unknown"} : new_length) + " bytes");
                if (previous.contains("bit_offset") != current.contains("bit_offset") ||
                    previous.contains("bit_size") != current.contains("bit_size") ||
                    (previous.contains("bit_offset") && previous.at("bit_offset") != current.at("bit_offset")) ||
                    (previous.contains("bit_size") && previous.at("bit_size") != current.at("bit_size")))
                    add_change("Changed the bit layout of field \"" + display_name + "\"");
                if (previous.contains("ordinal") && current.contains("ordinal") &&
                    previous.at("ordinal") != current.at("ordinal") && old_offset == new_offset)
                    add_change("Changed the display order of field \"" + display_name + "\"");
                if (previous.contains("comment") != current.contains("comment") ||
                    (previous.contains("comment") && previous.at("comment") != current.at("comment")))
                    add_change("Updated the comment on field \"" + display_name + "\"");
            }
            for (const auto& id : old_field_order) {
                if (new_fields.contains(id))
                    continue;
                const auto& previous = old_fields.at(id);
                const auto old_member_name = previous.contains("name") ? previous.at("name") : std::string{};
                add_change("Removed field" + (old_member_name.empty() ? std::string{} : " \"" + old_member_name + "\""));
            }
        }

        static constexpr std::array<std::string_view, 4> enum_properties{"name", "value", "ordinal", "comment"};
        const auto [old_enums, old_enum_order] = load_children(previous_fields, "enum.", "enum_count",
                                                               std::span{enum_properties});
        const auto [new_enums, new_enum_order] = load_children(fields, "enum.", "enum_count",
                                                               std::span{enum_properties});
        const bool enum_details_comparable = number(previous_fields, "enum_count").has_value() &&
                                             number(fields, "enum_count").has_value();
        if (!enum_details_comparable && number(fields, "enum_count").value_or(0U) > 0U &&
            !number(previous_fields, "enum_count"))
            add_change("Recorded current enumeration details that the prior event schema did not retain");
        if (enum_details_comparable) {
            for (const auto& id : new_enum_order) {
                const auto& current = new_enums.at(id);
                const auto old = old_enums.find(id);
                const auto current_name = current.contains("name") ? current.at("name") : std::string{};
                if (old == old_enums.end()) {
                    add_change("Added enumeration value" +
                               (current_name.empty() ? std::string{} : " \"" + current_name + "\""));
                    continue;
                }
                const auto& previous = old->second;
                const auto previous_name = previous.contains("name") ? previous.at("name") : std::string{};
                if (previous_name != current_name && !previous_name.empty() && !current_name.empty())
                    add_change("Renamed enumeration value \"" + previous_name + "\" to \"" + current_name + "\"");
                if (previous.contains("value") != current.contains("value") ||
                    (previous.contains("value") && previous.at("value") != current.at("value")))
                    add_change("Changed the numeric value of enumeration member \"" + current_name + "\"");
                if (previous.contains("ordinal") && current.contains("ordinal") &&
                    previous.at("ordinal") != current.at("ordinal"))
                    add_change("Changed the display order of enumeration member \"" + current_name + "\"");
                if (previous.contains("comment") != current.contains("comment") ||
                    (previous.contains("comment") && previous.at("comment") != current.at("comment")))
                    add_change("Updated the comment on enumeration member \"" + current_name + "\"");
            }
            for (const auto& id : old_enum_order) {
                if (new_enums.contains(id))
                    continue;
                const auto& previous = old_enums.at(id);
                const auto old_item_name = previous.contains("name") ? previous.at("name") : std::string{};
                add_change("Removed enumeration value" +
                           (old_item_name.empty() ? std::string{} : " \"" + old_item_name + "\""));
            }
        }

        static constexpr std::array<std::string_view, 5> parameter_properties{
            "name", "type_id", "ordinal", "storage", "comment"};
        const auto [old_parameters, old_parameter_order] = load_children(
            previous_fields, "signature.parameter.", "signature.parameter_count", std::span{parameter_properties});
        const auto [new_parameters, new_parameter_order] = load_children(
            fields, "signature.parameter.", "signature.parameter_count", std::span{parameter_properties});
        const bool parameter_details_comparable = number(previous_fields, "signature.parameter_count").has_value() &&
                                                  number(fields, "signature.parameter_count").has_value();
        if (!parameter_details_comparable && number(fields, "signature.parameter_count").value_or(0U) > 0U &&
            !number(previous_fields, "signature.parameter_count"))
            add_change("Recorded current parameter details that the prior event schema did not retain");
        if (parameter_details_comparable) {
            for (const auto& id : new_parameter_order) {
                const auto& current = new_parameters.at(id);
                const auto old = old_parameters.find(id);
                const auto current_name = current.contains("name") ? current.at("name") : std::string{};
                if (old == old_parameters.end()) {
                    add_change("Added signature parameter" +
                               (current_name.empty() ? std::string{} : " \"" + current_name + "\""));
                    continue;
                }
                const auto& previous = old->second;
                const auto previous_name = previous.contains("name") ? previous.at("name") : std::string{};
                if (previous_name != current_name && !previous_name.empty() && !current_name.empty())
                    add_change("Renamed signature parameter \"" + previous_name + "\" to \"" + current_name + "\"");
                const auto display_name = current_name.empty() ? previous_name : current_name;
                if (previous.contains("type_id") != current.contains("type_id") ||
                    (previous.contains("type_id") && previous.at("type_id") != current.at("type_id")))
                    add_change("Changed the referenced type of signature parameter \"" + display_name + "\"");
                if (previous.contains("ordinal") && current.contains("ordinal") &&
                    previous.at("ordinal") != current.at("ordinal"))
                    add_change("Changed the position of signature parameter \"" + display_name + "\"");
                if (previous.contains("storage") != current.contains("storage") ||
                    (previous.contains("storage") && previous.at("storage") != current.at("storage")))
                    add_change("Changed the ABI storage of signature parameter \"" + display_name + "\"");
                if (previous.contains("comment") != current.contains("comment") ||
                    (previous.contains("comment") && previous.at("comment") != current.at("comment")))
                    add_change("Updated the comment on signature parameter \"" + display_name + "\"");
            }
            for (const auto& id : old_parameter_order) {
                if (new_parameters.contains(id))
                    continue;
                const auto& previous = old_parameters.at(id);
                const auto old_parameter_name = previous.contains("name") ? previous.at("name") : std::string{};
                add_change("Removed signature parameter" + (old_parameter_name.empty()
                                                                      ? std::string{}
                                                                      : " \"" + old_parameter_name + "\""));
            }
        }

        const bool comparison_truncated = number(fields, "field_count").value_or(0U) > 4096U ||
                                          number(previous_fields, "field_count").value_or(0U) > 4096U ||
                                          number(fields, "enum_count").value_or(0U) > 4096U ||
                                          number(previous_fields, "enum_count").value_or(0U) > 4096U ||
                                          number(fields, "signature.parameter_count").value_or(0U) > 4096U ||
                                          number(previous_fields, "signature.parameter_count").value_or(0U) > 4096U;
        if (changes.empty()) {
            description += ". No difference was found in the compared top-level and stable-ID member facts; "
                           "the prior event schema or unrendered metadata may contain details this comparison cannot "
                           "establish.";
            if (comparison_truncated)
                description += " Some child records exceeded the bounded comparison limit.";
            return description;
        }
        description += ": ";
        for (std::size_t index = 0; index < changes.size(); ++index) {
            if (index > 0U)
                description += "; ";
            description += changes[index];
        }
        if (change_count > changes.size())
            description += "; and " + std::to_string(change_count - changes.size()) + " additional recorded changes";
        description += ".";
        if (comparison_truncated)
            description += " Some child records exceeded the bounded comparison limit.";
        return description;
    }

    /// Describes a metadata-only function snapshot against the preceding event in its own aggregate partition.
    /// @param fields Complete decoded function metadata facts from the current event.
    /// @param previous_fields Facts from the lower-sequence metadata event, or empty for a first-known snapshot.
    /// @return Bounded prose about signature edits that does not claim a function-body change.
    [[nodiscard]] static std::string describe_function_metadata(
        const std::vector<core::events::EventHistoryField>& fields,
        const std::vector<core::events::EventHistoryField>& previous_fields) {
        using Field = core::events::EventHistoryField;
        const auto value = [](const std::vector<Field>& source, std::string_view key) -> std::string_view {
            const auto found = std::ranges::find(source, key, &Field::key);
            return found == source.end() ? std::string_view{} : found->value;
        };
        const auto has_field = [](const std::vector<Field>& source, std::string_view key) {
            return std::ranges::find(source, key, &Field::key) != source.end();
        };
        const auto readable = [&](const std::vector<Field>& source, std::string_view key) {
            const auto text = value(source, key);
            if (text.size() > 180U || std::ranges::any_of(text, [](char raw) {
                    return static_cast<unsigned char>(raw) < 0x20U;
                }))
                return std::string{};
            return std::string{text};
        };
        const auto count = [&](const std::vector<Field>& source, std::string_view key)
            -> std::optional<std::uint64_t> {
            const auto text = value(source, key);
            if (text.empty() || text.size() > 20U ||
                !std::ranges::all_of(text, [](char digit) { return digit >= '0' && digit <= '9'; }))
                return std::nullopt;
            std::uint64_t parsed{};
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed);
            if (error != std::errc{} || end != text.data() + text.size())
                return std::nullopt;
            return parsed;
        };
        const auto count_phrase = [](std::uint64_t amount, std::string_view singular, std::string_view plural) {
            return std::to_string(amount) + " " + std::string{amount == 1U ? singular : plural};
        };
        const auto name = readable(fields, "name");
        const auto calling_convention = readable(fields, "signature.calling_convention");
        const auto parameter_count = count(fields, "signature.parameter_count");
        std::string description = previous_fields.empty() ? "Recorded metadata for function" :
                                                            "Updated metadata for function";
        if (!name.empty())
            description += " \"" + name + "\"";
        if (parameter_count)
            description += " with " + count_phrase(*parameter_count, "signature parameter", "signature parameters");
        if (!calling_convention.empty())
            description += " using the \"" + calling_convention + "\" calling convention";

        if (previous_fields.empty()) {
            if (parameter_count && *parameter_count > 0U) {
                const auto shown = std::min<std::uint64_t>(*parameter_count, 4U);
                for (std::uint64_t index = 0; index < shown; ++index) {
                    const auto parameter_name = readable(fields, "signature.parameter." + std::to_string(index) + ".name");
                    if (parameter_name.empty())
                        continue;
                    description += index == 0U ? ": " : "; ";
                    description += "parameter \"" + parameter_name + "\"";
                }
                if (*parameter_count > shown)
                    description += "; and " + count_phrase(*parameter_count - shown, "additional parameter",
                                                               "additional parameters");
            }
            if (has_field(fields, "signature.return_type"))
                description += "; a return type is recorded";
            if (value(fields, "signature.no_return") == "1")
                description += "; marked as no-return";
            if (value(fields, "signature.variadic") == "1")
                description += "; accepts variadic arguments";
            description += ". The separately tracked function body is unchanged by this metadata-only event.";
            return description;
        }

        std::vector<std::string> changes;
        std::size_t change_count{};
        const auto add_change = [&](std::string change) {
            ++change_count;
            if (changes.size() < 4U)
                changes.push_back(std::move(change));
        };
        const auto old_name = readable(previous_fields, "name");
        if (has_field(previous_fields, "name") && has_field(fields, "name") && old_name != name)
            add_change(!old_name.empty() && !name.empty()
                           ? "Renamed the function from \"" + old_name + "\" to \"" + name + "\""
                           : "Changed the function name");
        const auto compare_fact = [&](std::string_view key, std::string_view label) {
            if (has_field(previous_fields, key) && has_field(fields, key) &&
                value(previous_fields, key) != value(fields, key))
                add_change("Changed its " + std::string{label});
        };
        if (has_field(previous_fields, "signature.calling_convention") &&
            has_field(fields, "signature.calling_convention") &&
            value(previous_fields, "signature.calling_convention") != value(fields, "signature.calling_convention")) {
            const auto previous_convention = readable(previous_fields, "signature.calling_convention");
            add_change("Changed the calling convention from \"" + previous_convention + "\" to \"" +
                       calling_convention + "\"");
        }
        compare_fact("signature.return_type", "signature return type");
        compare_fact("signature.no_return", "no-return flag");
        compare_fact("signature.variadic", "variadic signature flag");
        compare_fact("signature.inline", "inline signature flag");
        compare_fact("signature.this_call", "this-call signature flag");
        compare_fact("signature.comment", "signature comment");
        compare_fact("signature.source", "signature source metadata");
        compare_fact("status", "recorded analysis status");
        compare_fact("signature.parameter_count", "signature parameter count");
        compare_fact("signature.return_storage_count", "ABI return-storage layout");

        using ParameterFacts = std::map<std::string, std::map<std::string, std::string>>;
        const auto load_parameters = [&](const std::vector<Field>& source) {
            ParameterFacts parameters;
            std::vector<std::string> ordered_ids;
            const auto amount = count(source, "signature.parameter_count");
            if (!amount)
                return std::pair{std::move(parameters), std::move(ordered_ids)};
            const auto inspected = std::min<std::uint64_t>(*amount, 4096U);
            static constexpr std::array<std::string_view, 7> properties{
                "name", "type", "ordinal", "indirect", "comment", "storage_count", "id"};
            for (std::uint64_t index = 0; index < inspected; ++index) {
                const auto prefix = "signature.parameter." + std::to_string(index) + ".";
                const auto id = value(source, prefix + "id");
                if (id.empty())
                    continue;
                auto& facts = parameters[std::string{id}];
                for (const auto property : properties) {
                    const auto fact = value(source, prefix + std::string{property});
                    if (!fact.empty())
                        facts.emplace(property, fact);
                }
                ordered_ids.emplace_back(id);
            }
            return std::pair{std::move(parameters), std::move(ordered_ids)};
        };
        const auto [old_parameters, old_order] = load_parameters(previous_fields);
        const auto [new_parameters, new_order] = load_parameters(fields);
        const bool parameters_comparable = count(previous_fields, "signature.parameter_count").has_value() &&
                                           count(fields, "signature.parameter_count").has_value();
        if (!parameters_comparable && count(fields, "signature.parameter_count").value_or(0U) > 0U &&
            !count(previous_fields, "signature.parameter_count"))
            add_change("Recorded signature parameters that the prior event schema did not retain");
        if (parameters_comparable) {
            for (const auto& id : new_order) {
                const auto& current = new_parameters.at(id);
                const auto old = old_parameters.find(id);
                const auto current_name = current.contains("name") ? current.at("name") : std::string{};
                if (old == old_parameters.end()) {
                    add_change("Added signature parameter" +
                               (current_name.empty() ? std::string{} : " \"" + current_name + "\""));
                    continue;
                }
                const auto& prior = old->second;
                const auto prior_name = prior.contains("name") ? prior.at("name") : std::string{};
                if (prior_name != current_name && !prior_name.empty() && !current_name.empty())
                    add_change("Renamed parameter \"" + prior_name + "\" to \"" + current_name + "\"");
                const auto display_name = current_name.empty() ? prior_name : current_name;
                if (prior.contains("type") != current.contains("type") ||
                    (prior.contains("type") && prior.at("type") != current.at("type")))
                    add_change("Changed the referenced type of parameter \"" + display_name + "\"");
                if (prior.contains("ordinal") && current.contains("ordinal") &&
                    prior.at("ordinal") != current.at("ordinal"))
                    add_change("Changed the position of parameter \"" + display_name + "\"");
                if (prior.contains("indirect") != current.contains("indirect") ||
                    (prior.contains("indirect") && prior.at("indirect") != current.at("indirect")))
                    add_change("Changed whether parameter \"" + display_name + "\" is passed indirectly");
                bool storage_changed = prior.contains("storage_count") != current.contains("storage_count") ||
                                       (prior.contains("storage_count") && current.contains("storage_count") &&
                                        prior.at("storage_count") != current.at("storage_count"));
                const auto storage_count = count(fields, "signature.parameter." +
                                                              std::to_string(std::ranges::find(new_order, id) -
                                                                             new_order.begin()) +
                                                              ".storage_count");
                if (storage_count && *storage_count <= 32U) {
                    const auto current_index = static_cast<std::size_t>(std::ranges::find(new_order, id) -
                                                                        new_order.begin());
                    const auto old_index = static_cast<std::size_t>(std::ranges::find(old_order, id) -
                                                                    old_order.begin());
                    for (std::uint64_t piece = 0; piece < *storage_count && !storage_changed; ++piece) {
                        for (const auto component : {"space", "offset", "size"}) {
                            const auto suffix = ".storage." + std::to_string(piece) + "." + component;
                            const auto current_key = "signature.parameter." + std::to_string(current_index) + suffix;
                            const auto old_key = "signature.parameter." + std::to_string(old_index) + suffix;
                            if (value(previous_fields, old_key) != value(fields, current_key)) {
                                storage_changed = true;
                                break;
                            }
                        }
                    }
                }
                if (storage_changed)
                    add_change("Changed ABI storage for parameter \"" + display_name + "\"");
                if (prior.contains("comment") != current.contains("comment") ||
                    (prior.contains("comment") && prior.at("comment") != current.at("comment")))
                    add_change("Updated the comment on parameter \"" + display_name + "\"");
            }
            for (const auto& id : old_order) {
                if (new_parameters.contains(id))
                    continue;
                const auto& prior = old_parameters.at(id);
                const auto prior_name = prior.contains("name") ? prior.at("name") : std::string{};
                add_change("Removed signature parameter" +
                           (prior_name.empty() ? std::string{} : " \"" + prior_name + "\""));
            }
        }

        if (changes.empty()) {
            description += ". No difference was found in the compared function and signature facts; "
                           "the prior schema or unrendered metadata may contain details this comparison cannot establish.";
        } else {
            description += ": ";
            for (std::size_t index = 0; index < changes.size(); ++index) {
                if (index > 0U)
                    description += "; ";
                description += changes[index];
            }
            if (change_count > changes.size())
                description += "; and " + std::to_string(change_count - changes.size()) +
                               " additional recorded changes";
            description += ".";
        }
        description += " This metadata-only event leaves the separately tracked function body unchanged.";
        return description;
    }

    /// Builds a detailed, bounded explanation of the project state represented by one event.
    /// @param event Committed envelope whose kind identifies the state partition being recorded.
    /// @param fields Schema-decoded facts, including bounded historical context for support events.
    /// @param previous_type_fields The immediately preceding type snapshot facts, when the event changes a type.
    /// @param previous_type_was_removed Whether a removal separates this snapshot from the prior type snapshot.
    /// @param previous_function_metadata_fields The preceding metadata-only function snapshot, when available.
    /// @return Human-readable state-change explanation, including a cautious fallback for unknown event kinds.
    [[nodiscard]] static std::string history_description(
        const core::events::EventEnvelope& event, const std::vector<core::events::EventHistoryField>& fields,
        const std::vector<core::events::EventHistoryField>& previous_type_fields = {},
        bool previous_type_was_removed = false,
        const std::vector<core::events::EventHistoryField>& previous_function_metadata_fields = {}) {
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
        const auto is_bounded_decimal = [](std::string_view value) {
            return !value.empty() && value.size() <= 20U &&
                   std::ranges::all_of(value, [](char character) { return character >= '0' && character <= '9'; });
        };
        const auto candidate_clause = [&](std::string_view kind, std::string_view prefix) {
            std::string facts;
            const auto fact = [&](std::string_view name) {
                return field(std::string{prefix} + std::string{name});
            };
            if (kind == core::struct_field_hypothesis_kind) {
                const auto offset = fact("candidate byte offset");
                const auto width = fact("candidate storage width bytes");
                if (is_bounded_decimal(offset))
                    facts += " at byte offset " + std::string{offset};
                if (is_bounded_decimal(width) && width != "0")
                    facts += " with a proposed member width of " + std::string{width} + " bytes";
                const auto interpretation = readable_value(fact("candidate type interpretation"));
                if (interpretation == "unknown")
                    facts += "; its field type is unknown";
                else if (!interpretation.empty())
                    facts += "; its field type uses the " + interpretation + " interpretation";
                if (fact("candidate has path guard") == "yes") {
                    const auto precision = readable_value(fact("candidate guard precision"));
                    facts += "; applicability has a " + (precision.empty() ? std::string{"recorded"} : precision) +
                             " path guard";
                }
                if (fact("candidate has condition context") == "yes")
                    facts += "; it is restricted to a recorded analysis context";
            } else if (kind == core::array_field_hypothesis_kind) {
                const auto offset = fact("candidate byte offset");
                const auto width = fact("candidate access width bytes");
                const auto dimensions = fact("candidate dimension count");
                if (is_bounded_decimal(offset))
                    facts += " from byte offset " + std::string{offset};
                if (is_bounded_decimal(width) && width != "0")
                    facts += " with an observed access width of " + std::string{width} + " bytes";
                if (is_bounded_decimal(dimensions) && dimensions != "0")
                    facts += " across " + count_phrase(dimensions, "index term", "index terms");
                facts += "; element type and extent remain unknown";
            } else if (kind == "FunctionBodyHypothesis.v1") {
                const auto ranges = count_phrase(fact("candidate body range count"), "body range", "body ranges");
                const auto instructions = count_phrase(fact("candidate instruction count"), "decoded instruction",
                                                       "decoded instructions");
                const auto evidence = count_phrase(fact("candidate instruction evidence bytes"), "byte",
                                                   "bytes");
                if (!ranges.empty())
                    facts += " spanning " + ranges;
                if (!instructions.empty())
                    facts += (ranges.empty() ? " with " : " and ") + instructions;
                if (!evidence.empty())
                    facts += (instructions.empty() && ranges.empty() ? " with " : " backed by ") +
                             evidence + " of exact decoder evidence";
            }
            return facts;
        };

        // Event payloads record the resulting snapshot, not a general before/after pair, so descriptions avoid
        // claiming that an entity was newly created or that a specific old value was replaced unless encoded.
        std::string description;
        if (event.event_type == core::events::analyzer_reference_set_state_changed_event_type) {
            const auto producer = readable_field("producer");
            const auto rows = count_phrase(field("reference count"), "analyzer reference", "analyzer references");
            description = "Replaced the complete analyzer reference set";
            if (!producer.empty())
                description += " owned by" + named(producer);
            if (!rows.empty())
                description += " with " + rows;
            description += ". The event records the exact output scope and input fingerprint for replay.";
        } else if (event.event_type == "ProjectCreated") {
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
            description = describe_function_metadata(fields, previous_function_metadata_fields);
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
            description = describe_type_snapshot(fields, previous_type_fields, previous_type_was_removed);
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
        } else if (event.event_type == "LegacyFunctionStateMigrationManifestRecorded") {
            const auto status = readable_field("import_status");
            description = "Recorded the legacy function and referenced-type import outcome";
            if (!status.empty())
                description += " as " + status;
            const auto function_mappings = count_phrase(field("mapping_count"), "legacy function mapping",
                                                       "legacy function mappings");
            const auto type_mappings = count_phrase(field("data_type_mapping_count"), "data-type candidate",
                                                    "data-type candidates");
            if (!function_mappings.empty())
                description += "; created " + function_mappings;
            if (!type_mappings.empty())
                description += "; created " + type_mappings;
            const auto skipped = count_phrase(field("skipped_count"), "function skipped", "functions skipped");
            const auto unresolved = count_phrase(field("unresolved_type_reference_count"),
                                                 "unresolved type reference", "unresolved type references");
            const auto withdrawn = count_phrase(field("withdrawn_support_count"), "stale support withdrawn",
                                                 "stale supports withdrawn");
            if (!skipped.empty() && field("skipped_count") != "0")
                description += "; " + skipped;
            if (!unresolved.empty() && field("unresolved_type_reference_count") != "0")
                description += "; retained " + unresolved;
            if (!withdrawn.empty() && field("withdrawn_support_count") != "0")
                description += "; " + withdrawn;
            description += ". The manifest records which legacy rows were imported into shadow hypothesis state.";
        } else if (event.event_type == "AnalysisRunStateChanged") {
            const auto status = readable_field("status");
            description = "Recorded the analysis run status";
            if (!status.empty())
                description += " as" + named(status);
            description += ". This updates the durable run lifecycle state.";
        } else if (event.event_type == "HypothesisRecorded") {
            const auto kind = readable_field("kind");
            const auto details = candidate_clause(kind, "");
            if (kind == core::struct_field_hypothesis_kind) {
                description = "Recorded a structure-field candidate" + details +
                              ". It remains evidence only and does not change the selected structure declaration.";
            } else if (kind == core::array_field_hypothesis_kind) {
                description = "Recorded a possible indexed array-member candidate" + details +
                              ". It preserves affine access evidence without asserting source element type or bounds.";
            } else if (kind == "FunctionBodyHypothesis.v1") {
                description = "Recorded a function-body candidate" + details +
                              ". It remains an alternative and does not select the project's function body.";
            } else {
                description = "Recorded an immutable hypothesis candidate";
                if (!kind.empty())
                    description += " of kind" + named(kind);
                description += " in project evidence history. Recording a candidate alone does not activate its support.";
            }
        } else if (event.event_type == "DerivationRecorded") {
            const auto recipe = readable_field("recipe key");
            const auto premises = count_phrase(field("premise count"), "premise", "premises");
            const auto related_kind = readable_field("related hypothesis kind");
            const auto related_details = candidate_clause(related_kind, "related hypothesis ");
            description = "Recorded a derivation recipe" + named(recipe);
            if (!related_kind.empty())
                description += " for a " +
                               (related_kind == core::struct_field_hypothesis_kind ? std::string{"structure-field"}
                                : related_kind == core::array_field_hypothesis_kind ? std::string{"array-member"}
                                : related_kind == "FunctionBodyHypothesis.v1" ? std::string{"function-body"}
                                                                              : std::string{"recorded"}) +
                               " candidate" + related_details;
            if (!premises.empty())
                description += " with " + premises;
            description += ". This adds provenance evidence; a separate activation event determines whether "
                           "the derivation currently supports its conclusion.";
        } else if (event.event_type == "HypothesisSupportActivated") {
            const auto related_kind = readable_field("related hypothesis kind");
            const auto related_details = candidate_clause(related_kind, "related hypothesis ");
            description = "Activated support for a recorded derivation";
            if (!related_kind.empty())
                description += " backing a " +
                               (related_kind == core::struct_field_hypothesis_kind ? std::string{"structure-field"}
                                : related_kind == core::array_field_hypothesis_kind ? std::string{"array-member"}
                                : related_kind == "FunctionBodyHypothesis.v1" ? std::string{"function-body"}
                                                                              : std::string{"recorded"}) +
                               " candidate" + related_details;
            description += ". Its conclusion can become eligible "
                           "when the derivation's required premises are also eligible.";
        } else if (event.event_type == "HypothesisSupportWithdrawn") {
            const auto related_kind = readable_field("related hypothesis kind");
            const auto related_details = candidate_clause(related_kind, "related hypothesis ");
            description = "Withdrew one support activation";
            if (!related_kind.empty())
                description += " from a derivation backing a " +
                               (related_kind == core::struct_field_hypothesis_kind ? std::string{"structure-field"}
                                : related_kind == "FunctionBodyHypothesis.v1" ? std::string{"function-body"}
                                                                              : std::string{"recorded"}) +
                               " candidate" + related_details;
            description += ". The associated derivation no longer uses this "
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
