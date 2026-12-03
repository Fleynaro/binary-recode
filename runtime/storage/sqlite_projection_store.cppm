// Module purpose: This module persists event identities, searchable history metadata, checkpoints, and materialized
// software-model rows in SQLite so current projection state can be queried and rebuilt from the authoritative event log.
export module recode.runtime.storage.projection;

import std;
import recode.core;
import recode.core.contracts.event_store;
import recode.core.contracts.projection;
import recode.core.events.event;
import recode.core.events.schema_registry;
import recode.core.events.function;
import recode.core.events.symbol;
import recode.core.events.type;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.format_versions;
import recode.runtime.storage.reference_projection;
import recode.runtime.storage.sqlite_reference_query;
import recode.runtime.storage.sqlite_listing_query;
import recode.runtime.storage.sqlite_entity_query;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.listing.instruction_chunk;
import recode.runtime.storage.listing.instruction_chunk_publisher;
import recode.observability.telemetry;

namespace recode::runtime::storage {

namespace {

/// Resolves the namespace leaf persisted beside its full path for indexed unqualified-prefix search.
/// @param path Current namespace path whose segments are separated by `::`.
/// @return The final path component, or the full path when it has no separator.
[[nodiscard]] std::string namespace_leaf_name(std::string_view path) {
    const auto separator = path.rfind("::");
    return std::string{separator == std::string_view::npos ? path : path.substr(separator + 2U)};
}

} // namespace

} // namespace recode::runtime::storage

namespace recode::runtime::storage::detail {

namespace {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;

/// Reports whether two projected rows are the same effective mapped region, ignoring their source identity and the
/// header flag. GZF import may not preserve that flag, while the PE loader does; callers merge the flag across the pair.
/// Conflicting bounds, permissions, metadata, or backing bytes remain visible to the caller as an error.
[[nodiscard]] bool same_mapped_region_payload(const std::vector<std::string>& left,
                                              const std::vector<std::string>& right) noexcept {
    if (left.size() != 19U || right.size() != 19U)
        return false;
    for (std::size_t index = 1U; index < left.size(); ++index) {
        if (index == 9U || index == 14U) // Header metadata and provenance may differ between import/load producers.
            continue;
        if (left[index] != right[index])
            return false;
    }
    return true;
}

/// Compares decoded rows by their effective mapping and backing object while ignoring entity ID and provenance.
[[nodiscard]] bool same_mapped_region_payload(const core::MemoryRegion& left,
                                              const core::MemoryRegion& right) noexcept {
    return left.range == right.range && left.name == right.name &&
           left.permissions.readable == right.permissions.readable &&
           left.permissions.writable == right.permissions.writable &&
           left.permissions.executable == right.permissions.executable && left.initialized == right.initialized &&
           left.file_backed == right.file_backed && left.artifact_range == right.artifact_range &&
           left.artifact_range_state == right.artifact_range_state &&
           left.content_object_id == right.content_object_id &&
           left.content_object_namespace == right.content_object_namespace &&
           left.content_object_schema_version == right.content_object_schema_version &&
           left.content_object_byte_length == right.content_object_byte_length;
}

/// Temporary page-cache limit used only while one canonical project-migration batch is being projected.
constexpr std::uint32_t migration_projection_cache_kib{256U * 1024U};
constexpr std::string_view migration_correlation_prefix{"migration-"};
constexpr std::size_t migration_search_index_batch_size{1500U};

/// One bounded event's fields decoded once for history and current-entity projection writes.
struct DecodedProjectionEvent final {
    const core::events::EventEnvelope* envelope{};
    std::map<std::string, std::string> fields;
};

/// One bounded event's history text prepared on migration workers before ordered SQLite projection writes.
struct PreparedEventHistory final {
    std::string search_text;
    std::string title;
    std::string summary;
    std::string description;
    bool ready{};
};

/// Appends bound values in place so large projection batches do not copy an initializer_list of temporary variants.
template <class Value>
void append_sqlite_parameter(std::vector<SqliteParameter>& output, Value&& value) {
    output.emplace_back(std::forward<Value>(value));
}

/// Appends one row's already ordered SQLite values without constructing an intermediate initializer_list.
template <class... Values>
void append_sqlite_parameters(std::vector<SqliteParameter>& output, Values&&... values) {
    (append_sqlite_parameter(output, std::forward<Values>(values)), ...);
}

/// Owns temporary bounded SQLite settings for one fresh project-import build.
struct MigrationProjectionCacheRestore final {
    SqliteConnection* connection{};
    std::int64_t previous_cache_setting{};
    std::int64_t previous_synchronous_setting{2};
    bool active{};

    [[nodiscard]] core::Result<void> restore() {
        if (!active)
            return {};
        const auto synchronous = connection->execute(
            "PRAGMA synchronous=" + std::to_string(previous_synchronous_setting) + ";");
        if (!synchronous)
            return std::unexpected(synchronous.error());
        const auto restored = connection->execute("PRAGMA cache_size=" +
                                                  std::to_string(previous_cache_setting) + ";");
        if (!restored)
            return std::unexpected(restored.error());
        const auto shrunk = connection->execute("PRAGMA shrink_memory;");
        if (!shrunk)
            return std::unexpected(shrunk.error());
        active = false;
        return {};
    }

};

} // namespace

} // namespace recode::runtime::storage::detail

export namespace recode::runtime::storage {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;
namespace storage_objects = recode::runtime::storage::objects;

/// Couples entity, reference, and listing readers to one SQLite transaction so a query snapshot cannot mix revisions.
struct SqliteProjectQuerySnapshot final {
    /// Current entity index reader that hydrates selected events from authoritative history.
    std::shared_ptr<SqliteEntityQuery> entities;
    /// Reference projection reader sharing the snapshot's read-only connection.
    std::shared_ptr<SqliteReferenceQuery> references;
    /// Chunk manifest reader sharing the snapshot's read-only connection when the project owns an object store.
    std::shared_ptr<SqliteListingQuery> listing;
    /// Optional listing-reader limitation while no immutable object store is available for chunk-backed queries.
    std::optional<core::Error> listing_error;
};

namespace sqlite_bookmark_detail {

/// Builds a safe trigram conjunction for common ASCII bookmark search terms.
[[nodiscard]] inline std::optional<std::string> fts_trigram_conjunction(std::string_view query) {
    if (query.size() < 3U ||
        !std::ranges::all_of(query, [](unsigned char value) {
            return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
                   (value >= '0' && value <= '9') || value == '_';
        }))
        return std::nullopt;
    std::set<std::string_view, std::less<>> terms;
    for (std::size_t offset{}; offset + 3U <= query.size(); ++offset)
        terms.emplace(query.substr(offset, 3U));
    std::string result;
    result.reserve(terms.size() * 8U);
    for (const auto term : terms) {
        if (!result.empty())
            result.append(" AND ");
        result.push_back('"');
        result.append(term);
        result.push_back('"');
    }
    return result;
}

/// Escapes a literal substring for SQLite LIKE while preserving the existing search semantics.
[[nodiscard]] inline std::string literal_like_pattern(std::string_view query) {
    std::string pattern{"%"};
    pattern.reserve(query.size() + 2U);
    for (const char character : query) {
        if (character == '%' || character == '_' || character == '\\')
            pattern.push_back('\\');
        pattern.push_back(character);
    }
    pattern.push_back('%');
    return pattern;
}

/// Decodes one complete bookmark row returned by a typed SQLite projection query.
[[nodiscard]] inline core::Result<core::ListingBookmark> decode_row(const std::vector<std::string>& row) {
    if (row.size() != 10U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "SQLite bookmark query returned an unexpected row shape"));
    std::uint64_t address{};
    const auto [address_end, address_error] =
        std::from_chars(row[3].data(), row[3].data() + row[3].size(), address);
    std::uint64_t last_modified{};
    const auto [timestamp_end, timestamp_error] =
        std::from_chars(row[8].data(), row[8].data() + row[8].size(), last_modified);
    if (row[0].empty() || row[2].empty() || address_error != std::errc{} ||
        address_end != row[3].data() + row[3].size() || timestamp_error != std::errc{} ||
        timestamp_end != row[8].data() + row[8].size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "SQLite bookmark row contains invalid identity or address data"));
    core::ListingBookmark bookmark;
    bookmark.id = row[0];
    bookmark.entry_id = row[1];
    bookmark.address = core::Address{core::AddressSpaceId{row[2]}, address};
    bookmark.color = row[4];
    bookmark.comment = row[5];
    bookmark.name = row[6];
    bookmark.category = row[7];
    bookmark.last_modified = last_modified;
    bookmark.source = row[9];
    return bookmark;
}

} // namespace sqlite_bookmark_detail

/// Progress snapshot for the bounded compatibility rebuild of exact Listing row ranks.
struct ListingRankBackfillProgress final {
    /// Whether the exact global rank index is ready for positional Listing requests.
    bool ready{};
    /// Whether the persistent scope work queue has been fully populated.
    bool queue_initialized{};
    /// Number of completed 16 KiB scopes reported by the current backfill.
    std::uint64_t completed_scopes{};
    /// Total 16 KiB scopes queued from the existing SQLite projection.
    std::uint64_t total_scopes{};
};

/// Persists a replaceable projection checkpoint and applied-event identity in SQLite.
class SqliteProjectionStore final : public core::contracts::IProjectionStore,
                                    public core::contracts::IEventLogIndex {
public:
    /// Creates a store over the project projection path.
    /// @param path Filesystem path of the selected artifact or resource.
    /// @param connection_options Optional SQLite settings for reproducible storage measurements.
    /// @param object_store Project-local immutable objects used to materialize object-backed listing events.
    /// @param event_store Authoritative history reader used only for selected details and preceding type facts.
    explicit SqliteProjectionStore(std::filesystem::path path,
                                   SqliteConnectionOptions connection_options = {},
                                   std::shared_ptr<storage_objects::ObjectStore> object_store = {},
                                   std::shared_ptr<core::contracts::IEventStore> event_store = {})
        : path_(std::move(path)), connection_options_(std::move(connection_options)),
           database_location_(connection_options_.memory_database ? make_sqlite_memory_location()
                                                                  : sqlite_file_location(path_)),
           object_store_(std::move(object_store)), event_store_(std::move(event_store)) {}

    /// Attaches the authoritative log after SQLite is open so the log can use this projection's bounded lookup index.
    /// @param event_store Event-log reader used for selected details and sequence-bounded historical facts.
    /// @return Success when a non-null event store is attached, or an argument diagnostic.
    [[nodiscard]] core::Result<void>
    attach_event_store(std::shared_ptr<core::contracts::IEventStore> event_store) {
        if (!event_store)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument, "An open SQLite projection requires an event store"));
        std::scoped_lock writer_lock{writer_mutex_};
        event_store_ = std::move(event_store);
        return {};
    }

    /// Begins temporary SQLite cache and synchronous settings for one canonical bulk projection build.
    /// The event log remains authoritative; the disposable projection's normal settings are restored before use.
    /// @return Success when configured or when the optional cache tuning is unavailable; a diagnostic if closed.
    [[nodiscard]] core::Result<void> begin_bulk_projection_build() {
        std::scoped_lock writer_lock{writer_mutex_};
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite projection store is not open"));
        const auto begun = begin_bulk_projection_build_locked();
        if (begun) {
            migration_listing_rank_deferred_ = true;
            explicit_bulk_projection_build_ = true;
        }
        return begun;
    }

    /// Rebuilds deferred listing ranks and search postings, then restores normal SQLite settings and releases cached
    /// pages.
    /// @return Success after the bulk indexes and settings are finalized, or the first SQLite error.
    [[nodiscard]] core::Result<void> finish_bulk_projection_build(bool restore_runtime_journal_mode = false) {
        std::scoped_lock writer_lock{writer_mutex_};
        if (!connection_)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::projection_failure, "SQLite projection store is not open"));
        const auto finished = finish_bulk_projection_build_locked(restore_runtime_journal_mode);
        if (finished)
            explicit_bulk_projection_build_ = false;
        return finished;
    }

    /// Opens the database and initializes the durable projection schema.
    /// @param project Project identity that scopes this operation.
    [[nodiscard]] core::Result<void> open(const core::ProjectId& project) override {
        telemetry::Span span{"storage.sqlite_projection.open", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project.value());
        span.attribute("recode.storage.sqlite.ram_mode", database_location_.in_memory);
        span.attribute("recode.storage.sqlite.mmap_enabled", connection_options_.mmap_enabled);
        if (connection_ && migration_projection_cache_.active) {
            const auto restored = finish_bulk_projection_build_locked();
            if (!restored) {
                span.fail(restored.error(), "finish_previous_bulk_projection_build");
                return std::unexpected(restored.error());
            }
            migration_projection_cache_.connection = nullptr;
        }
        auto connection = SqliteConnection::open(database_location_, connection_options_);
        if (!connection) {
            if (is_rebuildable_sqlite_corruption(connection.error())) {
                if (const auto removed = remove_projection_database_files(); !removed) {
                    span.fail(removed.error(), "remove_corrupt_projection");
                    return removed;
                }
                return open(project);
            }
            span.attribute("recode.storage.sqlite.failure_stage", "open_connection");
            span.fail(connection.error(), "open_connection");
            return std::unexpected(connection.error());
        }
        connection_ = std::move(*connection);
        project_ = project;
        if (const auto settings = connection_->pragma_settings(); settings) {
            span.attribute("recode.storage.sqlite.effective_journal_mode", settings->journal_mode);
            span.attribute("recode.storage.sqlite.retained_wal_after_delete_request",
                           connection_options_.journal_mode == SqliteJournalMode::delete_ &&
                               settings->journal_mode == "wal");
        }
        checkpoint_revision_ = core::Revision{0U};
        object_manifest_identity_ = empty_object_manifest_identity();
        const auto stored_schema_version = connection_->scalar_u64("PRAGMA user_version;");
        if (!stored_schema_version) {
            span.attribute("recode.storage.sqlite.failure_stage", "read_active_schema_version");
            span.fail(stored_schema_version.error(), "read_active_schema_version");
            return std::unexpected(stored_schema_version.error());
        }
        const auto existing_tables = connection_->query_text_rows(
            "SELECT name FROM sqlite_master WHERE type='table' AND name NOT LIKE 'sqlite_%';", {});
        if (!existing_tables) {
            span.attribute("recode.storage.sqlite.failure_stage", "inspect_active_schema");
            span.fail(existing_tables.error(), "inspect_active_schema");
            return std::unexpected(existing_tables.error());
        }
        static constexpr std::array active_tables{
            std::string_view{"projection_checkpoint"}, std::string_view{"applied_events"},
            std::string_view{"event_history"}, std::string_view{"event_history_fts_v2"},
            std::string_view{"event_history_fts_v2_keys"}, std::string_view{"project_metadata"},
            std::string_view{"instructions"}, std::string_view{"listing_chunk_scopes"},
            std::string_view{"listing_scopes"}, std::string_view{"listing_chunks"},
            std::string_view{"listing_active_publications"}, std::string_view{"listing_instruction_overlays"},
            std::string_view{"functions"}, std::string_view{"memory_regions"}, std::string_view{"symbols"},
            std::string_view{"listing_bookmarks"}, std::string_view{"listing_bookmark_search_fts"},
            std::string_view{"analysis_runs"}, std::string_view{"data_objects"},
            std::string_view{"data_object_string_search_fts"}, std::string_view{"symbol_search_fts"},
            std::string_view{"data_types"},
            std::string_view{"data_type_search_documents"}, std::string_view{"data_type_search_fts"},
            std::string_view{"current_type_references"},
            std::string_view{"current_entity_events"}, std::string_view{"function_current_by_entry"},
            std::string_view{"project_namespaces"},
            std::string_view{"function_current_by_range"}, std::string_view{"function_current_prototypes"},
            std::string_view{"function_current_by_name"},
            std::string_view{"instruction_current_by_address"}, std::string_view{"reference_address_spaces"},
            std::string_view{"reference_scope_heads"}, std::string_view{"reference_set_parts"},
            std::string_view{"references_projection"}};
        const bool has_existing_tables = !existing_tables->empty();
        const bool missing_active_table = std::ranges::any_of(active_tables, [&](std::string_view expected) {
            return !std::ranges::any_of(*existing_tables, [&](const auto& row) {
                return !row.empty() && row.front() == expected;
            });
        });
        const bool active_version = *stored_schema_version == format_versions::sqlite_projection_schema;
        const bool unsupported_existing_database =
            (*stored_schema_version != 0U || has_existing_tables) && !active_version;
        if (unsupported_existing_database || (active_version && missing_active_table)) {
            // SQLite is a disposable projection. An unversioned, superseded, or incomplete layout is recreated from
            // events.log so no previous schema, column, or row representation is translated into the active model.
            if (const auto removed = remove_projection_database_files(); !removed) {
                span.attribute("recode.storage.sqlite.failure_stage", "reset_unsupported_projection_schema");
                span.fail(removed.error(), "reset_unsupported_projection_schema");
                return removed;
            }
            telemetry::log(telemetry::Severity::info, "storage",
                           "Discarded an unsupported disposable SQLite projection schema",
                           std::array{telemetry::Field{"recode.storage.sqlite.schema_version",
                                                       static_cast<std::int64_t>(*stored_schema_version)},
                                      telemetry::Field{"recode.storage.sqlite.reset_reason",
                                                       std::string{active_version ? "missing_active_table"
                                                                                  : "unsupported_schema_version"}}});
            return open(project);
        }
        const auto prior_checkpoint_columns = connection_->query_text_rows("PRAGMA table_info(projection_checkpoint);");
        if (!prior_checkpoint_columns) {
            if (is_rebuildable_sqlite_corruption(prior_checkpoint_columns.error())) {
                if (const auto removed = remove_projection_database_files(); !removed) {
                    span.fail(removed.error(), "remove_corrupt_projection");
                    return removed;
                }
                return open(project);
            }
            span.attribute("recode.storage.sqlite.failure_stage", "inspect_checkpoint_schema");
            span.fail(prior_checkpoint_columns.error(), "inspect_checkpoint_schema");
            return std::unexpected(prior_checkpoint_columns.error());
        }
        if (!prior_checkpoint_columns->empty()) {
            const auto has_column = [&](std::string_view name) {
                return std::ranges::any_of(*prior_checkpoint_columns, [name](const auto& row) {
                    return row.size() > 1U && row[1] == name;
                });
            };
            const bool checkpoint_is_verified =
                has_column("last_event_id") && has_column("branch_identity") &&
                has_column("log_prefix_identity") && has_column("schema_version") &&
                has_column("resolver_version") && has_column("object_manifest_identity");
            if (!checkpoint_is_verified) {
                // Projection rows are disposable; an unsupported checkpoint layout is discarded in full and rebuilt
                // from the active event log without translating or preserving any previous storage representation.
                if (const auto removed = remove_projection_database_files(); !removed) {
                    span.attribute("recode.storage.sqlite.failure_stage", "reset_unsupported_projection_layout");
                    span.fail(removed.error(), "reset_unsupported_projection_layout");
                    return removed;
                }
                return open(project);
            }
        }
        // Keep fresh-schema DDL in one SQLite transaction. Without this, each CREATE TABLE/INDEX/FTS statement can
        // force its own FULL-synchronous DELETE-journal commit while opening a new project.
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun) {
            span.attribute("recode.storage.sqlite.failure_stage", "begin_schema_transaction");
            span.fail(begun.error(), "begin_schema_transaction");
            return std::unexpected(begun.error());
        }
        const auto schema = connection_->execute(
            "CREATE TABLE IF NOT EXISTS projection_checkpoint(project_id TEXT PRIMARY KEY, sequence INTEGER NOT NULL, "
            "last_event_id TEXT NOT NULL, branch_identity TEXT NOT NULL, log_prefix_identity TEXT NOT NULL, "
            "schema_version INTEGER NOT NULL, resolver_version INTEGER NOT NULL, object_manifest_identity TEXT NOT NULL, "
            "symbol_revision_key TEXT NOT NULL DEFAULT '00000000000000000000', "
            "type_revision_key TEXT NOT NULL DEFAULT '00000000000000000000');"
            "CREATE TABLE IF NOT EXISTS applied_events(event_id TEXT PRIMARY KEY, sequence INTEGER NOT NULL, "
            "event_type TEXT NOT NULL);"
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
            "CREATE TABLE IF NOT EXISTS projection_runtime_metadata(key TEXT PRIMARY KEY,value TEXT NOT NULL);"
            "CREATE TABLE IF NOT EXISTS instructions(entity_id TEXT PRIMARY KEY, space TEXT NOT NULL, address "
            "INTEGER NOT NULL, length INTEGER NOT NULL, mnemonic TEXT NOT NULL, assembly TEXT NOT NULL, bytes TEXT "
            "NOT NULL, instruction_mask TEXT NOT NULL, flow_kind INTEGER NOT NULL, flow_fallthrough INTEGER NOT NULL, "
            "flow_terminal INTEGER NOT NULL, flow_target INTEGER, pcode_count INTEGER NOT NULL, source_service TEXT "
            "NOT NULL);"
            "CREATE TABLE IF NOT EXISTS listing_chunk_scopes(project_id TEXT NOT NULL,space TEXT NOT NULL,module_id TEXT "
            "NOT NULL,producer_id TEXT NOT NULL,candidate_id TEXT NOT NULL,scope_start TEXT NOT NULL,scope_end TEXT NOT "
            "NULL,input_digest TEXT NOT NULL,decoder_fingerprint TEXT NOT NULL,object_id TEXT NOT NULL,object_namespace "
            "TEXT NOT NULL,object_schema INTEGER NOT NULL,object_byte_length TEXT NOT NULL,entry_count INTEGER NOT NULL,"
            "publication_id TEXT NOT NULL,PRIMARY KEY(project_id,space,module_id,producer_id,candidate_id,scope_start));"
            "CREATE INDEX IF NOT EXISTS listing_chunk_scopes_owner ON listing_chunk_scopes(project_id,space,module_id,"
            "producer_id,scope_start);"
            "CREATE TABLE IF NOT EXISTS listing_scopes(project_id TEXT NOT NULL,space TEXT NOT NULL,module_id TEXT NOT NULL,"
            "producer_id TEXT NOT NULL,scope_start TEXT NOT NULL,scope_start_key TEXT NOT NULL,scope_end TEXT NOT NULL,"
            "scope_version TEXT NOT NULL,visible INTEGER NOT NULL,provenance TEXT NOT NULL,"
            "PRIMARY KEY(project_id,space,module_id,producer_id,scope_start));"
            "CREATE TABLE IF NOT EXISTS listing_chunks(project_id TEXT NOT NULL,publication_id TEXT NOT NULL,"
            "candidate_id TEXT NOT NULL,object_id TEXT NOT NULL,object_namespace TEXT NOT NULL,object_schema INTEGER NOT NULL,"
            "object_byte_length TEXT NOT NULL,entry_count INTEGER NOT NULL,publication_sequence TEXT NOT NULL,"
            "PRIMARY KEY(project_id,publication_id));"
            "CREATE TABLE IF NOT EXISTS listing_active_publications(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "module_id TEXT NOT NULL,producer_id TEXT NOT NULL,candidate_id TEXT NOT NULL,scope_start TEXT NOT NULL,"
            "scope_start_key TEXT NOT NULL,publication_id TEXT NOT NULL,"
            "PRIMARY KEY(project_id,space,module_id,producer_id,candidate_id,scope_start));"
            "CREATE TABLE IF NOT EXISTS listing_instruction_overlays(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "module_id TEXT NOT NULL,address TEXT NOT NULL,address_key TEXT NOT NULL,candidate_id TEXT NOT NULL,"
            "base_producer_id TEXT NOT NULL,base_candidate_id TEXT NOT NULL,base_publication_id TEXT NOT NULL,"
            "override_id TEXT NOT NULL,operation TEXT NOT NULL,active INTEGER NOT NULL,is_alternative INTEGER NOT NULL,"
            "event_sequence TEXT NOT NULL,payload TEXT NOT NULL,PRIMARY KEY(project_id,override_id));"
            "CREATE INDEX IF NOT EXISTS listing_scopes_address ON listing_scopes(project_id,space,scope_start_key,scope_end);"
            "CREATE INDEX IF NOT EXISTS listing_active_scope ON listing_active_publications(project_id,space,"
            "scope_start_key);"
            "CREATE INDEX IF NOT EXISTS listing_active_owner ON listing_active_publications(project_id,module_id,producer_id,scope_start);"
            "CREATE INDEX IF NOT EXISTS listing_active_by_publication ON listing_active_publications(project_id,publication_id);"
            "CREATE INDEX IF NOT EXISTS listing_chunks_publication ON listing_chunks(project_id,publication_id);"
            // Count-only ranks preserve the Listing's absolute virtual positions without retaining a project-wide
            // row vector. The data is derived from the canonical entity/chunk projections and is rebuilt alongside
            // their event transaction; it deliberately is not an active-schema gate for older disposable databases.
            "CREATE TABLE IF NOT EXISTS listing_scope_row_counts(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "scope_start TEXT NOT NULL,scope_start_key TEXT NOT NULL,expanded_rows INTEGER NOT NULL,"
            "compact_rows INTEGER NOT NULL,candidate_rows INTEGER NOT NULL DEFAULT 0,instruction_rows INTEGER NOT NULL,"
            "function_header_rows INTEGER NOT NULL,"
            "data_rows INTEGER NOT NULL,unknown_bytes INTEGER NOT NULL,unknown_runs INTEGER NOT NULL,"
            "segment_headers INTEGER NOT NULL,PRIMARY KEY(project_id,space,scope_start));"
            "CREATE INDEX IF NOT EXISTS listing_scope_row_counts_address ON listing_scope_row_counts(project_id,space,"
            "scope_start_key);"
            "CREATE TABLE IF NOT EXISTS listing_rank_dirty_scopes(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "scope_start TEXT NOT NULL,scope_start_key TEXT NOT NULL);"
            "CREATE INDEX IF NOT EXISTS listing_rank_dirty_scopes_address ON listing_rank_dirty_scopes(project_id,space,"
            "scope_start_key);"
            // Fixed 1,024-scope leaves, 1,024-leaf parents, and 1,024-parent levels keep absolute Listing rank
            // selection within bounded indexed groups. A megablock spans 16 TiB and may still have up to 524,288
            // siblings across the signed SQLite address range, so gigablocks bound that final search to at most 512
            // summaries per address space. No instruction-sized RAM index is built or retained.
            "CREATE TABLE IF NOT EXISTS listing_rank_blocks(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "block_index INTEGER NOT NULL,superblock_index INTEGER NOT NULL,expanded_rows INTEGER NOT NULL,"
            "compact_rows INTEGER NOT NULL,candidate_rows INTEGER NOT NULL DEFAULT 0,"
            "PRIMARY KEY(project_id,space,block_index));"
            "CREATE INDEX IF NOT EXISTS listing_rank_blocks_super ON listing_rank_blocks(project_id,space,"
            "superblock_index,block_index);"
            "CREATE TABLE IF NOT EXISTS listing_rank_superblocks(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "superblock_index INTEGER NOT NULL,megablock_index INTEGER NOT NULL,expanded_rows INTEGER NOT NULL,"
            "compact_rows INTEGER NOT NULL,candidate_rows INTEGER NOT NULL DEFAULT 0,"
            "PRIMARY KEY(project_id,space,superblock_index));"
            "CREATE INDEX IF NOT EXISTS listing_rank_superblocks_mega ON listing_rank_superblocks(project_id,space,"
            "megablock_index,superblock_index);"
            "CREATE TABLE IF NOT EXISTS listing_rank_megablocks(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "megablock_index INTEGER NOT NULL,expanded_rows INTEGER NOT NULL,compact_rows INTEGER NOT NULL,"
            "candidate_rows INTEGER NOT NULL DEFAULT 0,"
            "PRIMARY KEY(project_id,space,megablock_index));"
            "CREATE TABLE IF NOT EXISTS listing_rank_gigablocks(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "gigablock_index INTEGER NOT NULL,expanded_rows INTEGER NOT NULL,compact_rows INTEGER NOT NULL,"
            "candidate_rows INTEGER NOT NULL DEFAULT 0,PRIMARY KEY(project_id,space,gigablock_index));"
            "CREATE TABLE IF NOT EXISTS listing_rank_totals(project_id TEXT PRIMARY KEY,expanded_rows INTEGER NOT NULL,"
            "compact_rows INTEGER NOT NULL,candidate_rows INTEGER NOT NULL DEFAULT 0);"
            "CREATE TABLE IF NOT EXISTS listing_rank_schema_state(project_id TEXT PRIMARY KEY,version INTEGER NOT NULL);"
            "CREATE TABLE IF NOT EXISTS listing_rank_backfill_state(project_id TEXT PRIMARY KEY,ready INTEGER NOT NULL,"
            "queue_initialized INTEGER NOT NULL,completed_scopes INTEGER NOT NULL,total_scopes INTEGER NOT NULL);"
            "CREATE TABLE IF NOT EXISTS listing_rank_backfill_scopes(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "scope_start TEXT NOT NULL,scope_start_key TEXT NOT NULL,PRIMARY KEY(project_id,space,scope_start));"
            "CREATE INDEX IF NOT EXISTS listing_rank_backfill_scopes_order ON listing_rank_backfill_scopes(project_id,"
            "space,scope_start_key);"
            "CREATE TABLE IF NOT EXISTS listing_rank_dirty_blocks(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "block_index INTEGER NOT NULL);"
            "CREATE INDEX IF NOT EXISTS listing_rank_dirty_blocks_order ON listing_rank_dirty_blocks(project_id,space,"
            "block_index);"
            "CREATE TABLE IF NOT EXISTS listing_rank_dirty_superblocks(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "superblock_index INTEGER NOT NULL);"
            "CREATE INDEX IF NOT EXISTS listing_rank_dirty_superblocks_order ON listing_rank_dirty_superblocks(project_id,"
            "space,superblock_index);"
            "CREATE TABLE IF NOT EXISTS listing_rank_dirty_megablocks(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "megablock_index INTEGER NOT NULL);"
            "CREATE INDEX IF NOT EXISTS listing_rank_dirty_megablocks_order ON listing_rank_dirty_megablocks(project_id,"
            "space,megablock_index);"
            "CREATE TABLE IF NOT EXISTS listing_rank_dirty_gigablocks(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "gigablock_index INTEGER NOT NULL);"
            "CREATE INDEX IF NOT EXISTS listing_rank_dirty_gigablocks_order ON listing_rank_dirty_gigablocks(project_id,"
            "space,gigablock_index);"
            "CREATE INDEX IF NOT EXISTS listing_instruction_overlays_address ON listing_instruction_overlays(project_id,"
            "space,address_key,module_id,candidate_id,event_sequence);"
            "CREATE TABLE IF NOT EXISTS functions(entity_id TEXT PRIMARY KEY, space TEXT NOT NULL, entry_address "
            "INTEGER NOT NULL, end_address INTEGER NOT NULL, name TEXT NOT NULL, status TEXT NOT NULL, "
            "source_service TEXT NOT NULL, undefined INTEGER NOT NULL);"
            "CREATE TABLE IF NOT EXISTS memory_regions(entity_id TEXT PRIMARY KEY, space TEXT NOT NULL, "
            "start_address INTEGER NOT NULL, end_address INTEGER NOT NULL, name TEXT NOT NULL, readable INTEGER NOT "
            "NULL, writable INTEGER NOT NULL, executable INTEGER NOT NULL, initialized INTEGER NOT NULL, headers "
            "INTEGER "
            "NOT NULL, file_backed INTEGER NOT NULL, artifact_range_state INTEGER NOT NULL, artifact_range_start TEXT "
            "NOT NULL, artifact_range_length TEXT NOT NULL, provenance TEXT NOT NULL, content_object_id TEXT NOT NULL "
            "DEFAULT '', content_object_namespace TEXT NOT NULL DEFAULT '', content_object_schema_version INTEGER NOT "
            "NULL DEFAULT 0, content_object_byte_length TEXT NOT NULL DEFAULT '0');"
            "CREATE TABLE IF NOT EXISTS symbols(entity_id TEXT PRIMARY KEY, space TEXT, address INTEGER, name TEXT "
            "NOT NULL, namespace TEXT NOT NULL, namespace_id TEXT NOT NULL DEFAULT '', priority INTEGER NOT NULL, "
            "kind TEXT NOT NULL, source TEXT NOT NULL, "
            "global_search_text TEXT NOT NULL, comment TEXT NOT NULL DEFAULT '', source_name TEXT NOT NULL DEFAULT '', "
            "source_name_base TEXT NOT NULL DEFAULT '', source_name_suffix INTEGER NOT NULL DEFAULT 0);"
            "CREATE TABLE IF NOT EXISTS global_symbol_names(entity_id TEXT PRIMARY KEY,name TEXT NOT NULL,"
            "source_name TEXT NOT NULL,source_name_base TEXT NOT NULL,source_name_suffix INTEGER NOT NULL,"
            "space TEXT NOT NULL,address INTEGER NOT NULL);"
            "CREATE INDEX IF NOT EXISTS global_symbol_names_by_base_suffix ON "
            "global_symbol_names(source_name_base,source_name_suffix,entity_id);"
            "CREATE INDEX IF NOT EXISTS global_symbol_names_by_name ON global_symbol_names(name,entity_id);"
            "CREATE INDEX IF NOT EXISTS symbols_by_classification ON symbols(kind,source,entity_id);"
            "CREATE INDEX IF NOT EXISTS symbols_by_namespace_name ON symbols(namespace_id,name,entity_id) "
            "WHERE namespace_id<>'';"
            "CREATE TABLE IF NOT EXISTS listing_bookmarks(project_id TEXT NOT NULL,bookmark_id TEXT NOT NULL,"
            "entry_id TEXT NOT NULL,address_space TEXT NOT NULL,address TEXT NOT NULL,color TEXT NOT NULL,"
            "comment TEXT NOT NULL,name TEXT NOT NULL,category TEXT NOT NULL,last_modified INTEGER NOT NULL,"
            "source TEXT NOT NULL,search_text TEXT NOT NULL,PRIMARY KEY(project_id,bookmark_id));"
            "CREATE INDEX IF NOT EXISTS listing_bookmarks_by_address ON listing_bookmarks(project_id,address_space,address,bookmark_id);"
            "CREATE INDEX IF NOT EXISTS listing_bookmarks_by_recent ON listing_bookmarks(project_id,last_modified DESC,bookmark_id ASC);"
            "CREATE VIRTUAL TABLE IF NOT EXISTS listing_bookmark_search_fts USING "
            "fts5(project_id UNINDEXED,bookmark_id UNINDEXED,search_text,tokenize='trigram',detail=none);"
            "DROP TRIGGER IF EXISTS listing_bookmark_search_insert;"
            "DROP TRIGGER IF EXISTS listing_bookmark_search_update;"
            "DROP TRIGGER IF EXISTS listing_bookmark_search_delete;"
            // These triggers only enqueue distinct address scopes touched by ordinary entity writes. The projection
            // transaction drains that small dirty set and recomputes each count row once, avoiding an extra lookup per
            // imported event while keeping rank changes atomic with the facts they summarize.
            "CREATE TRIGGER IF NOT EXISTS listing_rank_instruction_insert AFTER INSERT ON instructions BEGIN "
            "INSERT OR IGNORE INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT project_id,NEW.space,CAST((NEW.address/16384)*16384 AS TEXT),"
            "printf('%020d',(NEW.address/16384)*16384) FROM project_metadata; END;"
            "DROP TRIGGER IF EXISTS listing_rank_instruction_update;"
            "CREATE TRIGGER listing_rank_instruction_update AFTER UPDATE ON instructions BEGIN "
            "INSERT INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT project_id,OLD.space,CAST((OLD.address/16384)*16384 AS TEXT),"
            "printf('%020d',(OLD.address/16384)*16384) FROM project_metadata WHERE 1 "
            "ON CONFLICT(project_id,space,scope_start) DO NOTHING; "
            "INSERT INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT project_id,NEW.space,CAST((NEW.address/16384)*16384 AS TEXT),"
            "printf('%020d',(NEW.address/16384)*16384) FROM project_metadata WHERE 1 "
            "ON CONFLICT(project_id,space,scope_start) DO NOTHING; END;"
            "CREATE TRIGGER IF NOT EXISTS listing_rank_instruction_delete AFTER DELETE ON instructions BEGIN "
            "INSERT OR IGNORE INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT project_id,OLD.space,CAST((OLD.address/16384)*16384 AS TEXT),"
            "printf('%020d',(OLD.address/16384)*16384) FROM project_metadata; END;"
            "CREATE TRIGGER IF NOT EXISTS listing_rank_function_insert AFTER INSERT ON functions BEGIN "
            "INSERT OR IGNORE INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT project_id,NEW.space,CAST((NEW.entry_address/16384)*16384 AS TEXT),"
            "printf('%020d',(NEW.entry_address/16384)*16384) FROM project_metadata; END;"
            "DROP TRIGGER IF EXISTS listing_rank_function_update;"
            "CREATE TRIGGER listing_rank_function_update AFTER UPDATE ON functions BEGIN "
            "INSERT INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT project_id,OLD.space,CAST((OLD.entry_address/16384)*16384 AS TEXT),"
            "printf('%020d',(OLD.entry_address/16384)*16384) FROM project_metadata WHERE 1 "
            "ON CONFLICT(project_id,space,scope_start) DO NOTHING; "
            "INSERT INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT project_id,NEW.space,CAST((NEW.entry_address/16384)*16384 AS TEXT),"
            "printf('%020d',(NEW.entry_address/16384)*16384) FROM project_metadata WHERE 1 "
            "ON CONFLICT(project_id,space,scope_start) DO NOTHING; END;"
            "CREATE TRIGGER IF NOT EXISTS listing_rank_function_delete AFTER DELETE ON functions BEGIN "
            "INSERT OR IGNORE INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT project_id,OLD.space,CAST((OLD.entry_address/16384)*16384 AS TEXT),"
            "printf('%020d',(OLD.entry_address/16384)*16384) FROM project_metadata; END;"
            "CREATE TRIGGER IF NOT EXISTS listing_rank_symbol_insert AFTER INSERT ON symbols "
            "WHEN NEW.address IS NOT NULL BEGIN "
            "INSERT OR IGNORE INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT project_id,NEW.space,CAST((NEW.address/16384)*16384 AS TEXT),"
            "printf('%020d',(NEW.address/16384)*16384) FROM project_metadata; END;"
            "DROP TRIGGER IF EXISTS listing_rank_symbol_update;"
            "CREATE TRIGGER listing_rank_symbol_update AFTER UPDATE ON symbols BEGIN "
            "INSERT INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT project_id,OLD.space,CAST((OLD.address/16384)*16384 AS TEXT),"
            "printf('%020d',(OLD.address/16384)*16384) FROM project_metadata WHERE OLD.address IS NOT NULL "
            "ON CONFLICT(project_id,space,scope_start) DO NOTHING; "
            "INSERT INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT project_id,NEW.space,CAST((NEW.address/16384)*16384 AS TEXT),"
            "printf('%020d',(NEW.address/16384)*16384) FROM project_metadata WHERE NEW.address IS NOT NULL "
            "ON CONFLICT(project_id,space,scope_start) DO NOTHING; END;"
            "CREATE TRIGGER IF NOT EXISTS listing_rank_symbol_delete AFTER DELETE ON symbols "
            "WHEN OLD.address IS NOT NULL BEGIN "
            "INSERT OR IGNORE INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT project_id,OLD.space,CAST((OLD.address/16384)*16384 AS TEXT),"
            "printf('%020d',(OLD.address/16384)*16384) FROM project_metadata; END;"
            "CREATE TRIGGER IF NOT EXISTS listing_rank_publication_insert AFTER INSERT ON listing_active_publications BEGIN "
            "INSERT OR IGNORE INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "VALUES(NEW.project_id,NEW.space,NEW.scope_start,NEW.scope_start_key); END;"
            "DROP TRIGGER IF EXISTS listing_rank_publication_update;"
            "CREATE TRIGGER listing_rank_publication_update AFTER UPDATE ON listing_active_publications BEGIN "
            "INSERT INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "VALUES(OLD.project_id,OLD.space,OLD.scope_start,OLD.scope_start_key) "
            "ON CONFLICT(project_id,space,scope_start) DO NOTHING; "
            "INSERT INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "VALUES(NEW.project_id,NEW.space,NEW.scope_start,NEW.scope_start_key) "
            "ON CONFLICT(project_id,space,scope_start) DO NOTHING; END;"
            "CREATE TRIGGER IF NOT EXISTS listing_rank_publication_delete AFTER DELETE ON listing_active_publications BEGIN "
            "INSERT OR IGNORE INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "VALUES(OLD.project_id,OLD.space,OLD.scope_start,OLD.scope_start_key); END;"
            "CREATE TRIGGER IF NOT EXISTS listing_rank_overlay_insert AFTER INSERT ON listing_instruction_overlays BEGIN "
            "INSERT OR IGNORE INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "VALUES(NEW.project_id,NEW.space,CAST((CAST(NEW.address AS INTEGER)/16384)*16384 AS TEXT),"
            "printf('%020d',(CAST(NEW.address AS INTEGER)/16384)*16384)); END;"
            "DROP TRIGGER IF EXISTS listing_rank_overlay_update;"
            "CREATE TRIGGER listing_rank_overlay_update AFTER UPDATE ON listing_instruction_overlays BEGIN "
            "INSERT INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "VALUES(OLD.project_id,OLD.space,CAST((CAST(OLD.address AS INTEGER)/16384)*16384 AS TEXT),"
            "printf('%020d',(CAST(OLD.address AS INTEGER)/16384)*16384)) "
            "ON CONFLICT(project_id,space,scope_start) DO NOTHING; "
            "INSERT INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "VALUES(NEW.project_id,NEW.space,CAST((CAST(NEW.address AS INTEGER)/16384)*16384 AS TEXT),"
            "printf('%020d',(CAST(NEW.address AS INTEGER)/16384)*16384)) "
            "ON CONFLICT(project_id,space,scope_start) DO NOTHING; END;"
            "CREATE TRIGGER IF NOT EXISTS listing_rank_overlay_delete AFTER DELETE ON listing_instruction_overlays BEGIN "
            "INSERT OR IGNORE INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "VALUES(OLD.project_id,OLD.space,CAST((CAST(OLD.address AS INTEGER)/16384)*16384 AS TEXT),"
            "printf('%020d',(CAST(OLD.address AS INTEGER)/16384)*16384)); END;"
            "CREATE VIRTUAL TABLE IF NOT EXISTS symbol_search_fts USING "
            "fts5(name,global_text,tokenize='trigram',detail=none);"
            "CREATE TABLE IF NOT EXISTS analysis_runs(run_id TEXT PRIMARY KEY, status TEXT NOT NULL, sequence INTEGER "
            "NOT NULL);"
            // Previous builds kept migration metadata and a duplicate snapshot projection in dedicated tables. Both
            // are disposable derived state; imported projects now use the ordinary event and listing-chunk tables.
            "DROP TABLE IF EXISTS migration_imports;"
            "DROP INDEX IF EXISTS migration_entities_by_kind;"
            "DROP INDEX IF EXISTS migration_entities_by_model_id;"
            "DROP TABLE IF EXISTS migration_entities;"
            "DROP INDEX IF EXISTS migration_type_search_identity;"
            "DROP INDEX IF EXISTS migration_type_search_by_category;"
            "DROP TABLE IF EXISTS migration_type_search_documents;"
            "DROP TABLE IF EXISTS migration_type_search_fts;"
            "CREATE TABLE IF NOT EXISTS data_objects(entity_id TEXT PRIMARY KEY, space TEXT NOT NULL, "
            "start_address TEXT NOT NULL, start_key TEXT NOT NULL, end_address TEXT NOT NULL, end_key TEXT NOT NULL, "
            "type_state INTEGER NOT NULL, type TEXT NOT NULL, display TEXT NOT NULL, value_state INTEGER NOT NULL, "
            "value TEXT NOT NULL, read_only INTEGER NOT NULL, aligned INTEGER NOT NULL, string_value INTEGER NOT NULL, "
            "selection INTEGER NOT NULL, provenance TEXT NOT NULL);"
            "CREATE INDEX IF NOT EXISTS data_objects_by_range ON data_objects(space,start_key,end_key,selection,entity_id);"
            "CREATE INDEX IF NOT EXISTS data_objects_selected_by_start ON "
            "data_objects(space,start_key DESC,end_key DESC,entity_id) WHERE selection=1;"
            "CREATE INDEX IF NOT EXISTS data_objects_by_provenance_entity ON data_objects(provenance,entity_id);"
            "CREATE INDEX IF NOT EXISTS data_objects_by_string_identity ON data_objects(entity_id) WHERE string_value=1;"
            "CREATE VIRTUAL TABLE IF NOT EXISTS data_object_string_search_fts USING "
            "fts5(display,value,content='data_objects',content_rowid='rowid',tokenize='trigram');"
            "CREATE TABLE IF NOT EXISTS data_types(entity_id TEXT PRIMARY KEY, name TEXT NOT NULL, kind TEXT NOT NULL, "
            "size INTEGER NOT NULL, payload TEXT NOT NULL, revision INTEGER NOT NULL);"
            "CREATE INDEX IF NOT EXISTS data_types_by_size ON data_types(size DESC);"
            "CREATE TABLE IF NOT EXISTS project_namespaces(project_id TEXT NOT NULL,namespace_id TEXT NOT NULL,"
            "original_path TEXT NOT NULL,current_path TEXT NOT NULL,leaf_name TEXT NOT NULL DEFAULT '',"
            "source_path TEXT NOT NULL,"
            "revision INTEGER NOT NULL DEFAULT 0,"
            "PRIMARY KEY(project_id,namespace_id),UNIQUE(project_id,current_path));"
            "CREATE INDEX IF NOT EXISTS project_namespaces_by_current_path ON "
            "project_namespaces(project_id,current_path,namespace_id);"
            "CREATE INDEX IF NOT EXISTS project_namespaces_by_search_path ON "
            "project_namespaces(project_id,current_path COLLATE NOCASE,namespace_id);"
            "CREATE INDEX IF NOT EXISTS project_namespaces_by_leaf_name ON "
            "project_namespaces(project_id,leaf_name COLLATE NOCASE,namespace_id);"
            "CREATE INDEX IF NOT EXISTS project_namespaces_by_source_path ON "
            "project_namespaces(project_id,source_path,namespace_id);"
            "CREATE TABLE IF NOT EXISTS generated_source_files(project_id TEXT NOT NULL,file_id TEXT NOT NULL,"
            "relative_path TEXT NOT NULL,kind TEXT NOT NULL,order_mode TEXT NOT NULL,sort_key TEXT NOT NULL,"
            "group_by_namespace INTEGER NOT NULL,revision INTEGER NOT NULL,payload TEXT NOT NULL,event_id TEXT NOT NULL,"
            "sequence_key TEXT NOT NULL,PRIMARY KEY(project_id,file_id));"
            "CREATE UNIQUE INDEX IF NOT EXISTS generated_source_files_by_path ON "
            "generated_source_files(project_id,relative_path);"
            "CREATE INDEX IF NOT EXISTS generated_source_files_by_kind_path ON "
            "generated_source_files(project_id,kind,relative_path);"
            "CREATE TABLE IF NOT EXISTS current_generated_source_members(project_id TEXT NOT NULL,file_id TEXT NOT NULL,"
            "ordinal INTEGER NOT NULL,entity_kind TEXT NOT NULL,entity_id TEXT NOT NULL,role TEXT NOT NULL,"
            "PRIMARY KEY(project_id,entity_kind,entity_id,role));"
            "CREATE INDEX IF NOT EXISTS current_generated_source_members_by_entity ON "
            "current_generated_source_members(project_id,entity_kind,entity_id,role,file_id);"
            "CREATE INDEX IF NOT EXISTS current_generated_source_members_by_file ON "
            "current_generated_source_members(project_id,file_id,ordinal);"
            "CREATE TABLE IF NOT EXISTS data_type_search_documents(project_id TEXT NOT NULL,type_id TEXT NOT NULL,"
            "result_id TEXT NOT NULL,event_id TEXT NOT NULL,category TEXT NOT NULL,name TEXT NOT NULL,"
            "namespace TEXT NOT NULL,namespace_id TEXT NOT NULL,parent_name TEXT NOT NULL,type_path TEXT NOT NULL,"
            "field_type_id TEXT NOT NULL,"
            "search_text TEXT NOT NULL,PRIMARY KEY(project_id,result_id));"
            "CREATE INDEX IF NOT EXISTS data_type_search_by_type ON data_type_search_documents(project_id,type_id);"
            "CREATE TABLE IF NOT EXISTS data_type_search_page_documents(project_id TEXT NOT NULL,type_id TEXT NOT NULL,"
            "result_id TEXT NOT NULL,category TEXT NOT NULL,created_key TEXT NOT NULL,"
            "PRIMARY KEY(project_id,result_id));"
            "CREATE TABLE IF NOT EXISTS data_type_search_category_counts(project_id TEXT NOT NULL,category TEXT NOT NULL,"
            "document_count INTEGER NOT NULL CHECK(document_count>=0),PRIMARY KEY(project_id,category));"
            "CREATE TABLE IF NOT EXISTS data_type_search_page_state(project_id TEXT PRIMARY KEY,version INTEGER NOT NULL);"
            "CREATE INDEX IF NOT EXISTS data_type_search_by_name ON "
            "data_type_search_documents(project_id,namespace,name,type_id) WHERE category<>'field';"
            "CREATE INDEX IF NOT EXISTS data_type_search_by_namespace_id ON "
            "data_type_search_documents(project_id,namespace_id,name,type_id) WHERE category<>'field';"
            "CREATE INDEX IF NOT EXISTS data_type_search_by_unqualified_name ON "
            "data_type_search_documents(project_id,name,type_id) WHERE category<>'field';"
            "CREATE INDEX IF NOT EXISTS data_type_search_by_name_prefix ON "
            "data_type_search_documents(project_id,name COLLATE NOCASE,category,type_id);"
            "CREATE INDEX IF NOT EXISTS data_type_search_by_namespace_prefix ON "
            "data_type_search_documents(project_id,namespace COLLATE NOCASE,name,type_id) WHERE category<>'field';"
            "CREATE INDEX IF NOT EXISTS data_type_search_by_category ON data_type_search_documents(project_id,category);"
            "CREATE INDEX IF NOT EXISTS data_type_search_by_field_type ON "
            "data_type_search_documents(project_id,field_type_id) WHERE category='field';"
            "CREATE VIRTUAL TABLE IF NOT EXISTS data_type_search_fts USING fts5(search_text,tokenize='trigram',detail=none);"
            "CREATE TABLE IF NOT EXISTS current_entity_events(project_id TEXT NOT NULL,aggregate_kind TEXT NOT NULL,"
            "entity_id TEXT NOT NULL,event_id TEXT NOT NULL,sequence_key TEXT NOT NULL,created_key TEXT NOT NULL,"
            "PRIMARY KEY(project_id,aggregate_kind,entity_id));"
            "CREATE INDEX IF NOT EXISTS current_entity_events_identity ON current_entity_events(project_id,"
            "aggregate_kind,entity_id,event_id);"
            "CREATE INDEX IF NOT EXISTS current_function_events_by_recent ON current_entity_events(project_id,"
            "created_key DESC,entity_id ASC) WHERE aggregate_kind='function';"
            "CREATE INDEX IF NOT EXISTS current_symbol_events_by_recent ON current_entity_events(project_id,"
            "created_key DESC,entity_id ASC) WHERE aggregate_kind='symbol';"
            "CREATE TABLE IF NOT EXISTS function_current_by_entry(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "entry_key TEXT NOT NULL,end_key TEXT NOT NULL,entity_id TEXT NOT NULL,event_id TEXT NOT NULL,"
            "sequence_key TEXT NOT NULL,PRIMARY KEY(project_id,space,entry_key,entity_id));"
            "CREATE INDEX IF NOT EXISTS function_current_by_entry_entity ON function_current_by_entry(project_id,"
            "entity_id);"
            "CREATE INDEX IF NOT EXISTS function_current_by_body ON function_current_by_entry(project_id,space,"
            "end_key,entry_key,entity_id);"
            "CREATE TABLE IF NOT EXISTS function_current_by_range(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "start_key TEXT NOT NULL,end_key TEXT NOT NULL,range_ordinal INTEGER NOT NULL,entity_id TEXT NOT NULL,"
            "event_id TEXT NOT NULL,sequence_key TEXT NOT NULL,"
            "PRIMARY KEY(project_id,entity_id,range_ordinal));"
            "CREATE INDEX IF NOT EXISTS function_current_by_range_address ON function_current_by_range(project_id,"
            "space,start_key,end_key,entity_id);"
            "CREATE TABLE IF NOT EXISTS function_current_prototypes(project_id TEXT NOT NULL,entity_id TEXT NOT NULL,"
            "signature_id TEXT NOT NULL,event_id TEXT NOT NULL,sequence_key TEXT NOT NULL,"
            "PRIMARY KEY(project_id,entity_id));"
            "CREATE INDEX IF NOT EXISTS function_current_prototypes_identity ON function_current_prototypes(project_id,"
            "signature_id,entity_id);"
            "CREATE TABLE IF NOT EXISTS current_type_references(project_id TEXT NOT NULL,owner_kind TEXT NOT NULL,"
            "owner_id TEXT NOT NULL,type_id TEXT NOT NULL,PRIMARY KEY(project_id,owner_kind,owner_id,type_id));"
            "CREATE INDEX IF NOT EXISTS current_type_references_by_target ON "
            "current_type_references(project_id,type_id,owner_kind,owner_id);"
            "CREATE TABLE IF NOT EXISTS function_current_by_name(project_id TEXT NOT NULL,entity_id TEXT NOT NULL,"
            "name TEXT NOT NULL,namespace TEXT NOT NULL,namespace_id TEXT NOT NULL,external INTEGER NOT NULL,"
            "is_undefined INTEGER NOT NULL,"
            "event_id TEXT NOT NULL,"
            "sequence_key TEXT NOT NULL,"
            "PRIMARY KEY(project_id,entity_id));"
            "CREATE INDEX IF NOT EXISTS function_current_by_name_namespace ON function_current_by_name(project_id,"
            "name,namespace_id,entity_id);"
            "CREATE INDEX IF NOT EXISTS function_current_by_namespace_name ON function_current_by_name(project_id,"
            "namespace_id,name,external,entity_id);"
            "CREATE INDEX IF NOT EXISTS function_current_by_external ON function_current_by_name(project_id,external,"
            "entity_id);"
            "CREATE INDEX IF NOT EXISTS function_current_by_undefined ON function_current_by_name(project_id,is_undefined,"
            "external,entity_id);"
            "CREATE INDEX IF NOT EXISTS function_current_by_event ON function_current_by_name(project_id,event_id,"
            "entity_id);"
            "CREATE TABLE IF NOT EXISTS instruction_current_by_address(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "address_key TEXT NOT NULL,entity_id TEXT NOT NULL,event_id TEXT NOT NULL,sequence_key TEXT NOT NULL,"
            "PRIMARY KEY(project_id,space,address_key));"
            "CREATE INDEX IF NOT EXISTS instruction_current_by_address_entity ON instruction_current_by_address(project_id,"
            "entity_id);"
            "CREATE INDEX IF NOT EXISTS functions_by_name ON functions(name,entity_id);"
            "CREATE INDEX IF NOT EXISTS functions_by_space_entry ON functions(space,entry_address);"
            "CREATE INDEX IF NOT EXISTS symbols_by_name_namespace ON symbols(name,namespace,entity_id);"
            "CREATE INDEX IF NOT EXISTS symbols_by_current_name ON symbols(name,namespace_id,entity_id);"
            "CREATE INDEX IF NOT EXISTS symbols_by_scope_address ON symbols(namespace,space,address,entity_id);"
            "CREATE INDEX IF NOT EXISTS symbols_by_address ON symbols(space,address,entity_id);"
            "CREATE INDEX IF NOT EXISTS symbols_by_kind_address ON symbols(space,kind,address,entity_id);"
            "CREATE INDEX IF NOT EXISTS regions_by_address ON memory_regions(space,start_address,end_address);");
        if (!schema) {
            static_cast<void>(connection_->execute("ROLLBACK;"));
            if (is_rebuildable_sqlite_corruption(schema.error())) {
                if (const auto removed = remove_projection_database_files(); !removed) {
                    span.fail(removed.error(), "remove_corrupt_projection");
                    return removed;
                }
                return open(project);
            }
            span.attribute("recode.storage.sqlite.failure_stage", "create_schema");
            span.fail(schema.error(), "create_schema");
            return std::unexpected(schema.error());
        }
        if (!prior_checkpoint_columns->empty()) {
            const auto has_column = [&](std::string_view name) {
                return std::ranges::any_of(*prior_checkpoint_columns, [name](const auto& row) {
                    return row.size() > 1U && row[1] == name;
                });
            };
            if (!has_column("symbol_revision_key")) {
                if (const auto added = connection_->execute(
                        "ALTER TABLE projection_checkpoint ADD COLUMN symbol_revision_key TEXT NOT NULL "
                        "DEFAULT '00000000000000000000';"); !added) {
                    static_cast<void>(connection_->execute("ROLLBACK;"));
                    span.fail(added.error(), "add_symbol_family_watermark");
                    return std::unexpected(added.error());
                }
            }
            if (!has_column("type_revision_key")) {
                if (const auto added = connection_->execute(
                        "ALTER TABLE projection_checkpoint ADD COLUMN type_revision_key TEXT NOT NULL "
                        "DEFAULT '00000000000000000000';"); !added) {
                    static_cast<void>(connection_->execute("ROLLBACK;"));
                    span.fail(added.error(), "add_type_family_watermark");
                    return std::unexpected(added.error());
                }
            }
        }
        const auto symbol_columns = connection_->query_text_rows("PRAGMA table_info(symbols);");
        if (!symbol_columns) {
            static_cast<void>(connection_->execute("ROLLBACK;"));
            span.attribute("recode.storage.sqlite.failure_stage", "inspect_symbol_schema");
            span.fail(symbol_columns.error(), "inspect_symbol_schema");
            return std::unexpected(symbol_columns.error());
        }
        const auto has_symbol_column = [&](std::string_view name) {
            return std::ranges::any_of(*symbol_columns, [name](const auto& row) {
                return row.size() > 1U && row[1] == name;
            });
        };
        if (!has_symbol_column("comment")) {
            if (const auto added =
                    connection_->execute("ALTER TABLE symbols ADD COLUMN comment TEXT NOT NULL DEFAULT '';");
                !added) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(added.error(), "add_symbol_comment_column");
                return std::unexpected(added.error());
            }
        }
        if (!has_symbol_column("source_name")) {
            if (const auto added =
                    connection_->execute("ALTER TABLE symbols ADD COLUMN source_name TEXT NOT NULL DEFAULT '';");
                !added) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(added.error(), "add_symbol_source_name_column");
                return std::unexpected(added.error());
            }
        }
        if (!has_symbol_column("source_name_base")) {
            if (const auto added = connection_->execute(
                    "ALTER TABLE symbols ADD COLUMN source_name_base TEXT NOT NULL DEFAULT '';");
                !added) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(added.error(), "add_symbol_source_name_base_column");
                return std::unexpected(added.error());
            }
        }
        if (!has_symbol_column("source_name_suffix")) {
            if (const auto added = connection_->execute(
                    "ALTER TABLE symbols ADD COLUMN source_name_suffix INTEGER NOT NULL DEFAULT 0;");
                !added) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(added.error(), "add_symbol_source_name_suffix_column");
                return std::unexpected(added.error());
            }
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            static_cast<void>(connection_->execute("ROLLBACK;"));
            span.attribute("recode.storage.sqlite.failure_stage", "commit_schema_transaction");
            span.fail(committed.error(), "commit_schema_transaction");
            return std::unexpected(committed.error());
        }
        {
            // Build this retry B-tree as a separately timed additive migration, then keep it online across bulk chunks.
            telemetry::Span index_span{"storage.sqlite_projection.event_idempotency_index",
                                       telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
            const auto started = std::chrono::steady_clock::now();
            const auto exists = connection_->scalar_u64(
                "SELECT EXISTS(SELECT 1 FROM sqlite_master WHERE type='index' "
                "AND name='event_history_idempotency');",
                {});
            if (!exists) {
                span.attribute("recode.storage.sqlite.failure_stage", "inspect_idempotency_index");
                index_span.fail(exists.error(), "inspect_index");
                return std::unexpected(exists.error());
            }
            const bool created = *exists == 0U;
            if (created) {
                const auto built = connection_->execute(
                    "CREATE INDEX IF NOT EXISTS event_history_idempotency ON "
                    "event_history(project_id,idempotency_key,sequence_key) WHERE idempotency_key<>'';");
                if (!built) {
                    span.attribute("recode.storage.sqlite.failure_stage", "build_idempotency_index");
                    index_span.fail(built.error(), "build_index");
                    return std::unexpected(built.error());
                }
            }
            const auto elapsed_ms = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - started).count();
            index_span.attribute("recode.storage.sqlite.index.created", created);
            index_span.attribute("recode.storage.sqlite.index.elapsed_ms", elapsed_ms);
            index_span.result(created ? "created" : "reused");
            if (created)
                telemetry::log_required(
                    telemetry::Severity::info, "storage", "Built the SQLite event-idempotency lookup index",
                    std::array{telemetry::Field{"recode.storage.sqlite.index.created", true},
                               telemetry::Field{"recode.storage.sqlite.index.elapsed_ms", elapsed_ms}});
        }
        if (const auto page_search = ensure_type_search_page_projection(project); !page_search) {
            span.attribute("recode.storage.sqlite.failure_stage", "ensure_type_search_page_projection");
            span.fail(page_search.error(), "ensure_type_search_page_projection");
            return std::unexpected(page_search.error());
        }
        // Candidate APIs share the same persistent count-only rank hierarchy as the mixed Listing. Upgrade old
        // disposable projections additively; no entity rows or payloads are copied into process memory.
        bool candidate_rank_columns_added{};
        constexpr std::array candidate_rank_tables{
            std::string_view{"listing_scope_row_counts"}, std::string_view{"listing_rank_blocks"},
            std::string_view{"listing_rank_superblocks"}, std::string_view{"listing_rank_megablocks"},
            std::string_view{"listing_rank_gigablocks"},
            std::string_view{"listing_rank_totals"}};
        for (const auto table : candidate_rank_tables) {
            const auto columns = connection_->query_text_rows("PRAGMA table_info(" + std::string{table} + ");", {});
            if (!columns) {
                span.attribute("recode.storage.sqlite.failure_stage", "inspect_listing_candidate_rank_schema");
                span.fail(columns.error(), "inspect_listing_candidate_rank_schema");
                return std::unexpected(columns.error());
            }
            const auto has_candidate_rows = std::ranges::any_of(*columns, [](const auto& column) {
                return column.size() > 1U && column[1] == "candidate_rows";
            });
            if (has_candidate_rows)
                continue;
            const auto altered = connection_->execute("ALTER TABLE " + std::string{table} +
                                                      " ADD COLUMN candidate_rows INTEGER NOT NULL DEFAULT 0;");
            if (!altered) {
                span.attribute("recode.storage.sqlite.failure_stage", "upgrade_listing_candidate_rank_schema");
                span.fail(altered.error(), "upgrade_listing_candidate_rank_schema");
                return std::unexpected(altered.error());
            }
            candidate_rank_columns_added = true;
        }
        if (candidate_rank_columns_added) {
            const std::vector<std::string> project_value{project.value()};
            const auto checkpoint_rows = connection_->query_text_rows(
                "SELECT 1 FROM projection_checkpoint WHERE project_id=? LIMIT 1;", project_value);
            if (!checkpoint_rows) {
                span.attribute("recode.storage.sqlite.failure_stage", "inspect_candidate_rank_checkpoint");
                span.fail(checkpoint_rows.error(), "inspect_candidate_rank_checkpoint");
                return std::unexpected(checkpoint_rows.error());
            }
            if (!checkpoint_rows->empty()) {
                const auto cleared_queue = connection_->execute_cached(
                    "DELETE FROM listing_rank_backfill_scopes WHERE project_id=?;",
                    std::array<SqliteParameter, 1>{project.value()});
                if (!cleared_queue) {
                    span.attribute("recode.storage.sqlite.failure_stage", "reset_candidate_rank_backfill_queue");
                    span.fail(cleared_queue.error(), "reset_candidate_rank_backfill_queue");
                    return std::unexpected(cleared_queue.error());
                }
                const auto reset_state = connection_->execute_cached(
                    "UPDATE listing_rank_backfill_state SET ready=0,queue_initialized=0,completed_scopes=0,"
                    "total_scopes=0 WHERE project_id=?;",
                    std::array<SqliteParameter, 1>{project.value()});
                if (!reset_state) {
                    span.attribute("recode.storage.sqlite.failure_stage", "reset_candidate_rank_backfill_state");
                    span.fail(reset_state.error(), "reset_candidate_rank_backfill_state");
                    return std::unexpected(reset_state.error());
                }
            }
        }
        // A higher rank level bounds absolute-position selection even for sparse addresses across the signed 64-bit
        // space. Existing projections become temporarily unavailable until the cancellable rank worker backfills it.
        const auto rank_schema = connection_->query_text_rows(
            "SELECT CAST(version AS TEXT) FROM listing_rank_schema_state WHERE project_id=?;",
            std::array<std::string, 1>{project.value()});
        if (!rank_schema) {
            span.attribute("recode.storage.sqlite.failure_stage", "read_listing_rank_schema_state");
            span.fail(rank_schema.error(), "read_listing_rank_schema_state");
            return std::unexpected(rank_schema.error());
        }
        if (rank_schema->empty() || rank_schema->size() != 1U || rank_schema->front().size() != 1U ||
            rank_schema->front().front() != "3") {
            const std::vector<std::string> project_value{project.value()};
            const auto checkpoint_rows = connection_->query_text_rows(
                "SELECT 1 FROM projection_checkpoint WHERE project_id=? LIMIT 1;", project_value);
            if (!checkpoint_rows) {
                span.attribute("recode.storage.sqlite.failure_stage", "inspect_listing_rank_schema_checkpoint");
                span.fail(checkpoint_rows.error(), "inspect_listing_rank_schema_checkpoint");
                return std::unexpected(checkpoint_rows.error());
            }
            if (!checkpoint_rows->empty()) {
                const auto cleared_queue = connection_->execute_cached(
                    "DELETE FROM listing_rank_backfill_scopes WHERE project_id=?;",
                    std::array<SqliteParameter, 1>{project.value()});
                if (!cleared_queue) {
                    span.attribute("recode.storage.sqlite.failure_stage", "reset_listing_rank_schema_queue");
                    span.fail(cleared_queue.error(), "reset_listing_rank_schema_queue");
                    return std::unexpected(cleared_queue.error());
                }
                const auto reset_state = connection_->execute_cached(
                    "UPDATE listing_rank_backfill_state SET ready=0,queue_initialized=0,completed_scopes=0,"
                    "total_scopes=0 WHERE project_id=?;",
                    std::array<SqliteParameter, 1>{project.value()});
                if (!reset_state) {
                    span.attribute("recode.storage.sqlite.failure_stage", "reset_listing_rank_schema_state");
                    span.fail(reset_state.error(), "reset_listing_rank_schema_state");
                    return std::unexpected(reset_state.error());
                }
            }
            const auto updated_schema = connection_->execute_cached(
                "INSERT INTO listing_rank_schema_state(project_id,version) VALUES(?,3) "
                "ON CONFLICT(project_id) DO UPDATE SET version=excluded.version;",
                std::array<SqliteParameter, 1>{project.value()});
            if (!updated_schema) {
                span.attribute("recode.storage.sqlite.failure_stage", "write_listing_rank_schema_state");
                span.fail(updated_schema.error(), "write_listing_rank_schema_state");
                return std::unexpected(updated_schema.error());
            }
        }
        // The dirty queue is transaction-local work, not durable projection state. Recreate it with a unique key so
        // ordinary writes and migration batches enqueue each scope once. Update triggers use an explicit UPSERT
        // action because an enclosing entity UPSERT overrides legacy INSERT OR IGNORE trigger conflict handling.
        if (const auto reset_dirty_queue = connection_->execute(
                "DROP TABLE IF EXISTS listing_rank_dirty_scopes;"
                "CREATE TABLE listing_rank_dirty_scopes(project_id TEXT NOT NULL,space TEXT NOT NULL,"
                "scope_start TEXT NOT NULL,scope_start_key TEXT NOT NULL);"
                "CREATE INDEX listing_rank_dirty_scopes_address ON listing_rank_dirty_scopes(project_id,space,"
                "scope_start_key);"
                "CREATE UNIQUE INDEX listing_rank_dirty_scopes_identity ON "
                "listing_rank_dirty_scopes(project_id,space,scope_start);");
            !reset_dirty_queue) {
            span.attribute("recode.storage.sqlite.failure_stage", "reset_listing_rank_dirty_queue");
            span.fail(reset_dirty_queue.error(), "reset_listing_rank_dirty_queue");
            return std::unexpected(reset_dirty_queue.error());
        }
        if (const auto reference_schema = create_analyzer_reference_projection_schema(*connection_); !reference_schema) {
            span.attribute("recode.storage.sqlite.failure_stage", "create_reference_schema");
            span.fail(reference_schema.error(), "create_reference_schema");
            return std::unexpected(reference_schema.error());
        }
        // An empty active trigram index with existing history indicates interrupted cache population; rebuild only
        // this disposable search accelerator from the current event-history projection.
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
        // FTS5 does not index its UNINDEXED identity columns. Backfill their B-tree once; normal writes maintain both
        // indexes together, so an up-to-date projection must not rescan all history on every open.
        const auto search_keys_marker = connection_->query_text_rows(
            "SELECT value FROM projection_runtime_metadata WHERE key='event_history_fts_v2_keys_v1' LIMIT 1;", {});
        if (!search_keys_marker) {
            span.attribute("recode.storage.sqlite.failure_stage", "inspect_search_index_keys");
            span.fail(search_keys_marker.error(), "inspect_search_index_keys");
            return std::unexpected(search_keys_marker.error());
        }
        if (search_keys_marker->size() > 1U ||
            (!search_keys_marker->empty() &&
             (search_keys_marker->front().size() != 1U || search_keys_marker->front().front() != "complete"))) {
            const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "SQLite search-index backfill metadata is malformed");
            span.attribute("recode.storage.sqlite.failure_stage", "validate_search_index_keys");
            span.fail(error, "validate_search_index_keys");
            return std::unexpected(error);
        }
        bool search_keys_backfilled{};
        if (search_keys_marker->empty()) {
            const auto indexed_keys = connection_->execute(
                "INSERT OR IGNORE INTO event_history_fts_v2_keys(project_id,event_id) "
                "SELECT project_id,event_id FROM event_history_fts_v2;");
            if (!indexed_keys) {
                span.attribute("recode.storage.sqlite.failure_stage", "backfill_search_index_keys");
                span.fail(indexed_keys.error(), "backfill_search_index_keys");
                return std::unexpected(indexed_keys.error());
            }
            const auto recorded = connection_->execute(
                "INSERT INTO projection_runtime_metadata(key,value) "
                "VALUES('event_history_fts_v2_keys_v1','complete') "
                "ON CONFLICT(key) DO UPDATE SET value=excluded.value;");
            if (!recorded) {
                span.attribute("recode.storage.sqlite.failure_stage", "record_search_index_keys_backfill");
                span.fail(recorded.error(), "record_search_index_keys_backfill");
                return std::unexpected(recorded.error());
            }
            search_keys_backfilled = true;
        }
        if (const auto versioned = connection_->execute(
                "PRAGMA user_version=" + std::to_string(format_versions::sqlite_projection_schema) + ";");
            !versioned) {
            span.attribute("recode.storage.sqlite.failure_stage", "write_active_schema_version");
            span.fail(versioned.error(), "write_active_schema_version");
            return std::unexpected(versioned.error());
        }
        const std::vector<std::string> project_value{project.value()};
        const auto metadata = connection_->execute(
            "INSERT OR IGNORE INTO project_metadata(project_id,state) VALUES(?, 'ready');", project_value);
        if (!metadata) {
            span.attribute("recode.storage.sqlite.failure_stage", "ensure_project_metadata");
            span.fail(metadata.error(), "ensure_project_metadata");
            return std::unexpected(metadata.error());
        }
        const auto listing_totals = connection_->execute(
            "INSERT OR IGNORE INTO listing_rank_totals(project_id,expanded_rows,compact_rows,candidate_rows) "
            "VALUES(?,0,0,0);",
            project_value);
        if (!listing_totals) {
            span.attribute("recode.storage.sqlite.failure_stage", "ensure_listing_rank_totals");
            span.fail(listing_totals.error(), "ensure_listing_rank_totals");
            return std::unexpected(listing_totals.error());
        }
        const auto rank_backfill_state = connection_->query_text_rows(
            "SELECT ready,queue_initialized,completed_scopes,total_scopes FROM listing_rank_backfill_state "
            "WHERE project_id=?;",
            project_value);
        if (!rank_backfill_state) {
            span.attribute("recode.storage.sqlite.failure_stage", "read_listing_rank_backfill_state");
            span.fail(rank_backfill_state.error(), "read_listing_rank_backfill_state");
            return std::unexpected(rank_backfill_state.error());
        }
        if (rank_backfill_state->empty()) {
            // A checkpoint proves this database already contains current entities. Do not rebuild their exact ranks
            // on the project-open path; the session starts a resumable bounded worker after recovery completes.
            const auto checkpoint_rows = connection_->query_text_rows(
                "SELECT 1 FROM projection_checkpoint WHERE project_id=? LIMIT 1;", project_value);
            if (!checkpoint_rows) {
                span.attribute("recode.storage.sqlite.failure_stage", "inspect_listing_rank_checkpoint");
                span.fail(checkpoint_rows.error(), "inspect_listing_rank_checkpoint");
                return std::unexpected(checkpoint_rows.error());
            }
            const std::vector<SqliteParameter> initialized_values{
                project.value(), static_cast<std::int64_t>(checkpoint_rows->empty() ? 1 : 0)};
            const auto initialized = connection_->execute_cached(
                "INSERT INTO listing_rank_backfill_state(project_id,ready,queue_initialized,completed_scopes,"
                "total_scopes) VALUES(?,?,0,0,0);",
                initialized_values);
            if (!initialized) {
                span.attribute("recode.storage.sqlite.failure_stage", "initialize_listing_rank_backfill_state");
                span.fail(initialized.error(), "initialize_listing_rank_backfill_state");
                return std::unexpected(initialized.error());
            }
        } else if (rank_backfill_state->size() != 1U || rank_backfill_state->front().size() != 4U ||
                   (rank_backfill_state->front()[0] != "0" && rank_backfill_state->front()[0] != "1") ||
                   (rank_backfill_state->front()[1] != "0" && rank_backfill_state->front()[1] != "1")) {
            const auto error = core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite Listing rank backfill state contains an invalid row");
            span.attribute("recode.storage.sqlite.failure_stage", "validate_listing_rank_backfill_state");
            span.fail(error, "validate_listing_rank_backfill_state");
            return std::unexpected(error);
        }
        span.attribute("recode.storage.sqlite.listing_rank_backfill_pending",
                       rank_backfill_state->empty() || rank_backfill_state->front()[0] == "0");
        span.attribute("recode.storage.sqlite.search_index_rebuilt", search_index_rebuilt);
        span.attribute("recode.storage.sqlite.search_keys_backfilled", search_keys_backfilled);
        span.result("opened");
        return {};
    }

    /// Maintains bounded recent type/field pages without walking the search-document table on each query.
    /// @param project Project whose disposable search-page projection is being ensured.
    /// @return Success with its recent-page index and exact category counters ready, or a storage error.
    [[nodiscard]] core::Result<void> ensure_type_search_page_projection(const core::ProjectId& project) {
        telemetry::Span span{"storage.sqlite_projection.type_search_page_index", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project.value());
        const std::vector<std::string> project_value{project.value()};
        const auto state_rows = connection_->query_text_rows(
            "SELECT CAST(version AS TEXT) FROM data_type_search_page_state WHERE project_id=? LIMIT 1;",
            project_value);
        if (!state_rows) {
            span.fail(state_rows.error(), "read_state");
            return std::unexpected(state_rows.error());
        }
        if (state_rows->size() > 1U || (!state_rows->empty() &&
                                        (state_rows->front().size() != 1U ||
                                         (state_rows->front().front() != "1" &&
                                          state_rows->front().front() != "2")))) {
            const auto error = core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite type-search page projection state is malformed or unsupported");
            span.fail(error, "validate_state");
            return std::unexpected(error);
        }

        constexpr std::string_view count_triggers{
            "CREATE TRIGGER IF NOT EXISTS data_type_search_page_count_insert "
            "AFTER INSERT ON data_type_search_page_documents BEGIN "
            "INSERT INTO data_type_search_category_counts(project_id,category,document_count) "
            "VALUES(NEW.project_id,NEW.category,1) ON CONFLICT(project_id,category) DO UPDATE SET "
            "document_count=document_count+1; END;"
            "CREATE TRIGGER IF NOT EXISTS data_type_search_page_count_delete "
            "AFTER DELETE ON data_type_search_page_documents BEGIN "
            "UPDATE data_type_search_category_counts SET document_count=document_count-1 "
            "WHERE project_id=OLD.project_id AND category=OLD.category AND document_count>0; END;"};
        constexpr std::string_view page_indexes{
            "CREATE INDEX IF NOT EXISTS data_type_search_page_by_recent "
            "ON data_type_search_page_documents(project_id,category,created_key DESC,result_id ASC);"};
        if (!state_rows->empty() && state_rows->front().front() == "2") {
            const auto accelerator_state = connection_->query_text_rows(
                "SELECT EXISTS(SELECT 1 FROM sqlite_schema WHERE type='index' AND "
                "name='data_type_search_page_by_recent'),"
                "EXISTS(SELECT 1 FROM sqlite_schema WHERE type='trigger' AND "
                "name='data_type_search_page_count_insert'),"
                "EXISTS(SELECT 1 FROM sqlite_schema WHERE type='trigger' AND "
                "name='data_type_search_page_count_delete');");
            if (!accelerator_state) {
                span.fail(accelerator_state.error(), "inspect_page_accelerators");
                return std::unexpected(accelerator_state.error());
            }
            if (accelerator_state->size() != 1U || accelerator_state->front().size() != 3U) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "SQLite type-search page accelerator state returned an unexpected row shape");
                span.fail(error, "validate_page_accelerators");
                return std::unexpected(error);
            }
            if (std::ranges::all_of(accelerator_state->front(), [](const auto& value) { return value == "1"; })) {
                span.result("ready");
                return {};
            }

            // A migration interrupted after dropping its deferred B-tree/triggers leaves durable sidecar rows but
            // stale counters. Repair only when the missing schema objects prove bulk finalization did not finish.
            const auto repair_started = std::chrono::steady_clock::now();
            if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun) {
                span.fail(begun.error(), "begin_interrupted_bulk_repair");
                return std::unexpected(begun.error());
            }
            const auto fail_repair = [&](const core::Error& error, std::string_view stage)
                -> core::Result<void> {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(error, stage);
                return std::unexpected(error);
            };
            if (const auto cleared = connection_->execute_cached(
                    "DELETE FROM data_type_search_category_counts WHERE project_id=?;", project_value);
                !cleared)
                return fail_repair(cleared.error(), "clear_interrupted_category_counts");
            if (const auto rebuilt = connection_->execute_cached(
                    "INSERT INTO data_type_search_category_counts(project_id,category,document_count) "
                    "SELECT project_id,category,COUNT(*) FROM data_type_search_page_documents WHERE project_id=? "
                    "GROUP BY project_id,category;",
                    project_value);
                !rebuilt)
                return fail_repair(rebuilt.error(), "rebuild_interrupted_category_counts");
            if (const auto ensured = connection_->execute(page_indexes); !ensured)
                return fail_repair(ensured.error(), "restore_interrupted_page_index");
            if (const auto ensured = connection_->execute(count_triggers); !ensured)
                return fail_repair(ensured.error(), "restore_interrupted_count_triggers");
            if (const auto committed = connection_->execute("COMMIT;"); !committed)
                return fail_repair(committed.error(), "commit_interrupted_page_repair");
            span.attribute("recode.storage.sqlite.type_search.page_repaired_after_interrupted_bulk", true);
            span.attribute("recode.storage.sqlite.type_search.page_repair_elapsed_ms",
                           std::chrono::duration<double, std::milli>(
                               std::chrono::steady_clock::now() - repair_started).count());
            span.result("repaired_after_interrupted_bulk");
            return {};
        }

        const auto started = std::chrono::steady_clock::now();
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun) {
            span.fail(begun.error(), "begin_backfill");
            return std::unexpected(begun.error());
        }
        const auto fail_backfill = [&](const core::Error& error, std::string_view stage) -> core::Result<void> {
            static_cast<void>(connection_->execute("ROLLBACK;"));
            span.fail(error, stage);
            return std::unexpected(error);
        };
        if (const auto dropped = connection_->execute(
                "DROP TRIGGER IF EXISTS data_type_search_page_count_insert;"
                "DROP TRIGGER IF EXISTS data_type_search_page_count_delete;"
                "DROP INDEX IF EXISTS data_type_search_page_by_recent;");
            !dropped)
            return fail_backfill(dropped.error(), "drop_backfill_accelerators");
        const auto cleared = connection_->execute_cached(
            "DELETE FROM data_type_search_page_documents WHERE project_id=?;", project_value);
        if (!cleared)
            return fail_backfill(cleared.error(), "clear_page_documents");
        const auto cleared_counts = connection_->execute_cached(
            "DELETE FROM data_type_search_category_counts WHERE project_id=?;", project_value);
        if (!cleared_counts)
            return fail_backfill(cleared_counts.error(), "clear_category_counts");
        const auto indexed = connection_->execute_cached(
            "INSERT INTO data_type_search_page_documents(project_id,type_id,result_id,category,created_key) "
            "SELECT d.project_id,d.type_id,d.result_id,d.category,current.created_key "
            "FROM data_type_search_documents d JOIN current_entity_events current ON "
            "current.project_id=d.project_id AND current.aggregate_kind='type' AND "
            "current.entity_id=d.type_id AND current.event_id=d.event_id WHERE d.project_id=?;",
            project_value);
        if (!indexed)
            return fail_backfill(indexed.error(), "backfill_page_documents");
        const auto indexed_count = connection_->scalar_u64("SELECT changes();");
        if (!indexed_count)
            return fail_backfill(indexed_count.error(), "read_backfill_count");
        const auto counts = connection_->execute_cached(
            "INSERT INTO data_type_search_category_counts(project_id,category,document_count) "
            "SELECT project_id,category,COUNT(*) FROM data_type_search_page_documents WHERE project_id=? "
            "GROUP BY project_id,category;",
            project_value);
        if (!counts)
            return fail_backfill(counts.error(), "backfill_category_counts");
        const auto state = connection_->execute_cached(
            "INSERT INTO data_type_search_page_state(project_id,version) VALUES(?,2) "
            "ON CONFLICT(project_id) DO UPDATE SET version=excluded.version;",
            project_value);
        if (!state)
            return fail_backfill(state.error(), "write_state");
        if (const auto ensured = connection_->execute(page_indexes); !ensured)
            return fail_backfill(ensured.error(), "create_indexes");
        if (const auto ensured = connection_->execute(count_triggers); !ensured)
            return fail_backfill(ensured.error(), "create_count_triggers");
        if (const auto committed = connection_->execute("COMMIT;"); !committed)
            return fail_backfill(committed.error(), "commit_backfill");
        const auto elapsed_ms = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - started).count();
        span.attribute("recode.storage.sqlite.type_search.page_document_count",
                       static_cast<std::int64_t>(*indexed_count));
        span.attribute("recode.storage.sqlite.type_search.page_index_backfill_elapsed_ms", elapsed_ms);
        span.result("backfilled");
        return {};
    }

    /// Reads the effective SQLite tuning values from the live writer connection for benchmark reporting.
    /// @return Effective per-connection PRAGMAs or an actionable storage diagnostic.
    [[nodiscard]] core::Result<SqlitePragmaSettings> pragma_settings() const {
        if (!connection_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite projection store is not open"));
        return connection_->pragma_settings();
    }

    /// Copies cumulative prepared-write counters for telemetry checks and isolated benchmark reporting.
    /// @return Aggregate statement statistics, or zero counters while the store is closed.
    [[nodiscard]] SqliteStatementStatistics statement_statistics() const {
        return connection_ ? connection_->statement_statistics() : SqliteStatementStatistics{};
    }

    /// Reads whether the exact global Listing rank index has completed its compatibility backfill.
    [[nodiscard]] core::Result<bool> listing_rank_index_ready() const {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing rank readiness requires an open project database"));
        std::scoped_lock writer_lock{writer_mutex_};
        const std::vector<std::string> values{project_->value()};
        const auto rows = connection_->query_text_rows(
            "SELECT ready FROM listing_rank_backfill_state WHERE project_id=?;", values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != 1U || rows->front().size() != 1U ||
            (rows->front().front() != "0" && rows->front().front() != "1"))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing rank readiness row is missing or malformed"));
        return rows->front().front() == "1";
    }

    /// Rebuilds a bounded batch of exact Listing scope ranks for an existing projection.
    /// @param maximum_scopes Maximum 16 KiB scopes processed in this transaction; values above 128 are rejected.
    /// @param cancellation Cooperative project-close request checked between selected scopes.
    /// @return Durable progress after one batch, or a storage, object-integrity, cancellation, or state error.
    [[nodiscard]] core::Result<ListingRankBackfillProgress>
    backfill_listing_rank_batch(std::size_t maximum_scopes = 16U, std::stop_token cancellation = {}) {
        telemetry::Span span{"storage.sqlite_listing.rank_backfill_batch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_ ? project_->value() : std::string{});
        if (maximum_scopes == 0U || maximum_scopes > 128U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument, "Listing rank backfill batches must contain 1 to 128 scopes"));
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing rank backfill requires an open project database"));
        std::scoped_lock writer_lock{writer_mutex_};
        auto state = listing_rank_backfill_state();
        if (!state) {
            span.fail(state.error(), "read_state");
            return std::unexpected(state.error());
        }
        if (state->ready) {
            span.attribute("recode.listing.rank_backfill.ready", true);
            span.attribute("recode.listing.rank_backfill.completed_scopes",
                           static_cast<std::int64_t>(state->completed_scopes));
            span.attribute("recode.listing.rank_backfill.total_scopes",
                           static_cast<std::int64_t>(state->total_scopes));
            span.result("already_ready");
            return *state;
        }
        if (cancellation.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Listing rank backfill was cancelled"));

        const auto fail_transaction = [&](const core::Error& error, std::string_view stage)
            -> core::Result<ListingRankBackfillProgress> {
            const auto rolled_back = connection_->execute("ROLLBACK;");
            if (!rolled_back) {
                auto combined = error;
                combined.message.append("; SQLite rollback also failed: ");
                combined.message.append(rolled_back.error().message);
                span.fail(combined, stage);
                return std::unexpected(std::move(combined));
            }
            span.fail(error, stage);
            return std::unexpected(error);
        };

        if (!state->queue_initialized) {
            if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun) {
                span.fail(begun.error(), "begin_queue_initialization");
                return std::unexpected(begun.error());
            }
            if (const auto queued = enqueue_listing_rank_backfill_scopes(); !queued)
                return fail_transaction(queued.error(), "queue_existing_scopes");
            const std::vector<std::string> project_value{project_->value()};
            const auto counts = connection_->query_text_rows(
                "SELECT CAST(COUNT(*) AS TEXT) FROM listing_rank_backfill_scopes WHERE project_id=?;",
                project_value);
            if (!counts || counts->size() != 1U || counts->front().size() != 1U)
                return fail_transaction(counts ? core::Error::make(
                                                    core::DiagnosticCode::projection_failure,
                                                    "Listing rank backfill scope count has an invalid result shape")
                                              : counts.error(),
                                        "count_queued_scopes");
            const auto total = parse_decimal(counts->front().front());
            if (!total || *total > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                return fail_transaction(total ? core::Error::make(
                                                    core::DiagnosticCode::resource_unavailable,
                                                    "Listing rank backfill scope count exceeds SQLite integer range")
                                              : total.error(),
                                        "validate_queued_scopes");
            const std::vector<SqliteParameter> values{static_cast<std::int64_t>(*total), project_->value()};
            const auto initialized = connection_->execute_cached(
                "UPDATE listing_rank_backfill_state SET queue_initialized=1,total_scopes=? WHERE project_id=?;",
                values);
            if (!initialized)
                return fail_transaction(initialized.error(), "persist_queue_state");
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                const auto error = committed.error();
                const auto rolled_back = connection_->execute("ROLLBACK;");
                if (!rolled_back)
                    span.fail(rolled_back.error(), "rollback_queue_initialization");
                span.fail(error, "commit_queue_initialization");
                return std::unexpected(error);
            }
            state = listing_rank_backfill_state();
            if (!state) {
                span.fail(state.error(), "read_initialized_state");
                return std::unexpected(state.error());
            }
        }

        if (cancellation.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Listing rank backfill was cancelled"));
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun) {
            span.fail(begun.error(), "begin_scope_batch");
            return std::unexpected(begun.error());
        }
        const std::vector<std::string> select_values{project_->value(), std::to_string(maximum_scopes)};
        const auto selected = connection_->query_text_rows(
            "SELECT space,scope_start FROM listing_rank_backfill_scopes WHERE project_id=? "
            "ORDER BY space COLLATE BINARY,scope_start_key LIMIT ?;",
            select_values);
        if (!selected)
            return fail_transaction(selected.error(), "select_scope_batch");
        for (const auto& row : *selected) {
            if (cancellation.stop_requested())
                return fail_transaction(core::Error::make(core::DiagnosticCode::cancelled,
                                                          "Listing rank backfill was cancelled"),
                                        "cancel_scope_batch");
            if (row.size() != 2U || row[0].empty())
                return fail_transaction(core::Error::make(
                                            core::DiagnosticCode::event_corrupt,
                                            "Listing rank backfill queue contains a malformed scope"),
                                        "validate_scope_batch");
            const auto start = parse_decimal(row[1]);
            if (!start)
                return fail_transaction(start.error(), "parse_scope_start");
            if (const auto rebuilt = rebuild_listing_scope_row_count(row[0], *start); !rebuilt)
                return fail_transaction(rebuilt.error(), "rebuild_scope_rank");
            const std::vector<SqliteParameter> delete_values{project_->value(), row[0], row[1]};
            const auto removed = connection_->execute_cached(
                "DELETE FROM listing_rank_backfill_scopes WHERE project_id=? AND space=? AND scope_start=?;",
                delete_values);
            if (!removed)
                return fail_transaction(removed.error(), "remove_completed_scope");
        }
        if (const auto blocks = rebuild_dirty_listing_rank_blocks(); !blocks)
            return fail_transaction(blocks.error(), "rebuild_rank_blocks");
        if (const auto superblocks = rebuild_dirty_listing_rank_superblocks(); !superblocks)
            return fail_transaction(superblocks.error(), "rebuild_rank_superblocks");
        if (const auto megablocks = rebuild_dirty_listing_rank_megablocks(); !megablocks)
            return fail_transaction(megablocks.error(), "rebuild_rank_megablocks");
        if (const auto gigablocks = rebuild_dirty_listing_rank_gigablocks(); !gigablocks)
            return fail_transaction(gigablocks.error(), "rebuild_rank_gigablocks");
        const std::vector<std::string> remaining_values{project_->value()};
        const auto remaining = connection_->query_text_rows(
            "SELECT 1 FROM listing_rank_backfill_scopes WHERE project_id=? LIMIT 1;",
            remaining_values);
        if (!remaining)
            return fail_transaction(remaining.error(), "check_remaining_scopes");
        const auto ready = remaining->empty();
        const std::vector<SqliteParameter> progress_values{
            static_cast<std::int64_t>(selected->size()), static_cast<std::int64_t>(ready), project_->value()};
        const auto updated = connection_->execute_cached(
            "UPDATE listing_rank_backfill_state SET completed_scopes=completed_scopes+?,ready=? "
            "WHERE project_id=?;",
            progress_values);
        if (!updated)
            return fail_transaction(updated.error(), "persist_scope_progress");
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            const auto error = committed.error();
            const auto rolled_back = connection_->execute("ROLLBACK;");
            if (!rolled_back)
                span.fail(rolled_back.error(), "rollback_scope_batch");
            span.fail(error, "commit_scope_batch");
            return std::unexpected(error);
        }
        state = listing_rank_backfill_state();
        if (!state) {
            span.fail(state.error(), "read_updated_state");
            return std::unexpected(state.error());
        }
        span.attribute("recode.listing.rank_backfill.batch_scopes",
                       static_cast<std::int64_t>(selected->size()));
        span.attribute("recode.listing.rank_backfill.completed_scopes",
                       static_cast<std::int64_t>(state->completed_scopes));
        span.attribute("recode.listing.rank_backfill.total_scopes",
                       static_cast<std::int64_t>(state->total_scopes));
        span.attribute("recode.listing.rank_backfill.ready", state->ready);
        span.result(state->ready ? "completed" : "progressed");
        return *state;
    }

    /// Marks ranks complete after a verified full replay has rebuilt every source scope transactionally.
    [[nodiscard]] core::Result<void> mark_listing_rank_index_ready() {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing rank readiness requires an open project database"));
        std::scoped_lock writer_lock{writer_mutex_};
        const std::vector<SqliteParameter> values{project_->value()};
        const auto cleared = connection_->execute_cached(
            "DELETE FROM listing_rank_backfill_scopes WHERE project_id=?;", values);
        if (!cleared)
            return std::unexpected(cleared.error());
        const auto updated = connection_->execute_cached(
            "UPDATE listing_rank_backfill_state SET ready=1,queue_initialized=1 WHERE project_id=?;", values);
        if (!updated)
            return std::unexpected(updated.error());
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
        return persist_batch(events, std::nullopt);
    }

    /// Persists a batch with the verified log boundary supplied by streaming recovery when available.
    /// @param events Committed event envelopes whose durable rows and checkpoint must be advanced in input order.
    /// @param history_position Exact event-log prefix ending at the final envelope, or empty for ordinary writes.
    /// @return Success after commit, or the persistence error with the transaction rolled back when possible.
    [[nodiscard]] core::Result<void>
    persist_batch(std::span<const core::events::EventEnvelope> events,
                  const std::optional<core::contracts::EventHistoryPosition>& history_position) override {
        telemetry::Span span{"storage.sqlite_projection.persist_batch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.sqlite.event_count", static_cast<std::int64_t>(events.size()));
        std::scoped_lock writer_lock{writer_mutex_};
        if (!connection_ || !project_) {
            auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                           "SQLite projection store is not open");
            span.fail(error, "validate_store");
            return std::unexpected(std::move(error));
        }
        for (const auto& event : events) {
            if (const auto active_schema = core::events::validate_active_event_schema(event.event_type,
                                                                                      event.schema_version);
                !active_schema) {
                span.attribute("recode.event.type", event.event_type);
                span.attribute("recode.event.schema_version", static_cast<std::int64_t>(event.schema_version));
                span.fail(active_schema.error(), "validate_active_event_schema");
                return std::unexpected(active_schema.error());
            }
        }
        const auto statistics_before = connection_->statement_statistics();
        // Export one counter delta on the batch span instead of attaching a child span to every cached SQL write.
        const auto record_statement_metrics = [&] {
            const auto after = connection_->statement_statistics();
            // Saturating connection counters should never produce a negative batch delta if they reach their limit.
            const auto delta = [](std::uint64_t newer, std::uint64_t older) {
                return newer >= older ? newer - older : 0U;
            };
            const auto executions = delta(after.execution_calls, statistics_before.execution_calls);
            const auto preparations = delta(after.preparations, statistics_before.preparations);
            const auto cache_hits = delta(after.cache_hits, statistics_before.cache_hits);
            const auto parameters = delta(after.parameter_count, statistics_before.parameter_count);
            const auto parameter_bytes = delta(after.parameter_bytes, statistics_before.parameter_bytes);
            const auto duration = delta(after.execution_duration_nanoseconds,
                                        statistics_before.execution_duration_nanoseconds);
            const auto slow_count = delta(after.slow_statement_count, statistics_before.slow_statement_count);
            const auto failures = delta(after.failure_count, statistics_before.failure_count);
            // OpenTelemetry integer fields are signed, so clamp rather than narrowing a long-lived counter.
            const auto metric_value = [](std::uint64_t value) {
                return static_cast<std::int64_t>(std::min(
                    value, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())));
            };
            const auto maximum_duration = after.maximum_statement_duration_nanoseconds;
            span.attribute("recode.storage.sqlite.batch.statement_execution_count", metric_value(executions));
            span.attribute("recode.storage.sqlite.batch.statement_preparation_count", metric_value(preparations));
            span.attribute("recode.storage.sqlite.batch.statement_cache_hit_count", metric_value(cache_hits));
            span.attribute("recode.storage.sqlite.batch.parameter_count", metric_value(parameters));
            span.attribute("recode.storage.sqlite.batch.parameter_bytes", metric_value(parameter_bytes));
            span.attribute("recode.storage.sqlite.batch.cached_statement_span_count", std::int64_t{0});
            span.attribute("recode.storage.sqlite.batch.statement_duration_ms",
                           static_cast<double>(duration) / 1'000'000.0);
            span.attribute("recode.storage.sqlite.batch.slow_statement_count", metric_value(slow_count));
            span.attribute("recode.storage.sqlite.batch.failure_count", metric_value(failures));
            if (slow_count > 0U) {
                // Emit only sparse warnings for batches with at least one statement over the 10 ms sample threshold.
                const auto maximum_connection_duration =
                    std::min(maximum_duration, std::uint64_t{10'000'000'000U});
                const auto maximum_connection_ms = static_cast<double>(maximum_connection_duration) / 1'000'000.0;
                span.attribute("recode.storage.sqlite.connection.maximum_statement_duration_ms",
                               maximum_connection_ms);
                telemetry::log(
                    telemetry::Severity::warning, "storage", "SQLite projection batch contained slow statements",
                    std::array{telemetry::Field{"recode.storage.sqlite.batch.event_count",
                                                metric_value(events.size())},
                               telemetry::Field{"recode.storage.sqlite.batch.statement_execution_count",
                                                metric_value(executions)},
                               telemetry::Field{"recode.storage.sqlite.batch.slow_statement_count",
                                                metric_value(slow_count)},
                               telemetry::Field{"recode.storage.sqlite.connection.maximum_statement_duration_ms",
                                                maximum_connection_ms}});
            }
        };
        if (events.empty()) {
            // Empty appends have no projection state to advance and should not create a SQLite transaction.
            record_statement_metrics();
            span.result("empty_batch");
            return {};
        }
        const auto durable_checkpoint = checkpoint_revision_;
        std::vector<const core::events::EventEnvelope*> ordered_events;
        ordered_events.reserve(events.size());
        for (const auto& event : events) {
            if (event.project != *project_ || event.global_sequence == 0U) {
                auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "SQLite projection batch has a wrong project identity or invalid event sequence");
                span.fail(error, "validate_batch_identity");
                return std::unexpected(std::move(error));
            }
            ordered_events.push_back(&event);
        }
        // Idempotent retries preserve draft order, which can interleave older committed events with a new suffix.
        std::ranges::stable_sort(ordered_events, {}, [](const auto* event) { return event->global_sequence; });
        for (std::size_t index = 1U; index < ordered_events.size(); ++index) {
            if (ordered_events[index - 1U]->global_sequence == ordered_events[index]->global_sequence &&
                ordered_events[index - 1U]->event_id != ordered_events[index]->event_id) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "SQLite projection batch assigns one global sequence to different event identities");
                span.fail(error, "validate_duplicate_sequence");
                return std::unexpected(error);
            }
        }
        if (history_position &&
            (history_position->project != *project_ ||
             history_position->revision.value != ordered_events.back()->global_sequence ||
             !history_position->last_event_id || *history_position->last_event_id != ordered_events.back()->event_id ||
             history_position->prefix_identity.empty())) {
            auto error = core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "SQLite projection batch was paired with a mismatched event-log history position");
            span.fail(error, "validate_history_position");
            return std::unexpected(std::move(error));
        }
        std::vector<const core::events::EventEnvelope*> pending_events;
        pending_events.reserve(ordered_events.size());
        for (const auto* event : ordered_events)
            if (event->global_sequence > durable_checkpoint.value)
                pending_events.push_back(event);
        if (pending_events.empty()) {
            record_statement_metrics();
            span.attribute("recode.storage.sqlite.event_count_already_checkpointed",
                           static_cast<std::int64_t>(events.size()));
            span.result("already_checkpointed");
            return {};
        }
        // A repeated draft can identify one event twice; keep one reducer application per global event sequence.
        pending_events.erase(std::unique(pending_events.begin(), pending_events.end(), [](const auto* left,
                                                                                         const auto* right) {
                                 return left->global_sequence == right->global_sequence;
                             }),
                             pending_events.end());
        const auto& migration_correlation = pending_events.front()->correlation.value();
        // The outer import scope is authoritative when active because correction batches may carry independent
        // correlations. A cache opened only by legacy migration-correlation inference remains implicit and is
        // finalized when the next ordinary commit arrives.
        const bool correlation_migration_batch =
            pending_events.size() > 1U && migration_correlation.starts_with(detail::migration_correlation_prefix) &&
            std::ranges::all_of(pending_events, [&](const auto* event) {
                return event->correlation.value() == migration_correlation;
            });
        const bool migration_batch = explicit_bulk_projection_build_ || correlation_migration_batch;
        const auto sqlite_variable_limit = std::max<std::size_t>(1U, connection_->variable_limit());
        const auto search_batch_limit = migration_batch
                                            ? std::max<std::size_t>(
                                                  1U, std::min(detail::migration_search_index_batch_size,
                                                               sqlite_variable_limit > 1U ? sqlite_variable_limit - 1U
                                                                                         : 1U))
                                            : search_index_batch_size;
        span.attribute("recode.storage.sqlite.search_index_batch_size",
                       static_cast<std::int64_t>(search_batch_limit));
        if (migration_batch) {
            if (const auto configured = begin_bulk_projection_build_locked(); !configured) {
                span.attribute("recode.storage.sqlite.migration_cache.enabled", false);
                telemetry::log(telemetry::Severity::warning, "storage",
                               "Unable to raise the bounded SQLite page cache for migration projection",
                               std::array{telemetry::Field{"recode.error.message", configured.error().message}});
            } else {
                span.attribute("recode.storage.sqlite.migration_cache.enabled", true);
                span.attribute("recode.storage.sqlite.migration_cache.limit_kib",
                               static_cast<std::int64_t>(detail::migration_projection_cache_kib));
            }
            migration_listing_rank_deferred_ = migration_listing_rank_deferred_ || migration_projection_cache_.active;
        } else if (migration_projection_cache_.active) {
            // Recover safely if a caller exits its bulk-import scope before the explicit finalizer runs.
            if (const auto restored = finish_bulk_projection_build_locked(); !restored)
                telemetry::log(telemetry::Severity::warning, "storage",
                               "Unable to release SQLite page cache before an ordinary projection batch",
                               std::array{telemetry::Field{"recode.error.message", restored.error().message}});
        }
        const auto maximum_sequence = pending_events.back()->global_sequence;
        std::uint64_t payload_bytes{};
        std::uint64_t symbol_family_revision{};
        std::uint64_t type_family_revision{};
        bool object_manifest_changed{};
        // Only the uncheckpointed suffix is reduced; the same pass derives its checkpoint and payload-byte totals.
        for (const auto* event : pending_events) {
            if (event->aggregate_kind == "symbol")
                symbol_family_revision = std::max(symbol_family_revision, event->global_sequence);
            else if (event->aggregate_kind == "type")
                type_family_revision = std::max(type_family_revision, event->global_sequence);
            else if (event->event_type == "NamespaceRenamed" || event->event_type == "NamespaceCreated") {
                // Namespace names and path ownership are part of cached type and symbol display metadata even
                // though their stable entity snapshots do not change. Advance both cache watermarks so subsequent
                // decompilations rebuild their bounded name caches from NamespaceId-resolved current paths.
                symbol_family_revision = std::max(symbol_family_revision, event->global_sequence);
                type_family_revision = std::max(type_family_revision, event->global_sequence);
            }
            object_manifest_changed = object_manifest_changed || event->event_type == "ListingChunkPublished" ||
                                     event->event_type == "ListingChunkUnpublished";
            const auto maximum = std::numeric_limits<std::uint64_t>::max();
            payload_bytes = event->payload_length > maximum - payload_bytes ? maximum : payload_bytes + event->payload_length;
        }
        span.attribute("recode.storage.sqlite.batch.count", std::int64_t{1});
        span.attribute("recode.storage.sqlite.event_count_to_persist",
                       static_cast<std::int64_t>(pending_events.size()));
        span.attribute("recode.storage.sqlite.batch.payload_bytes",
                       static_cast<std::int64_t>(std::min(
                           payload_bytes, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        // FTS5 maintenance is set-oriented within the transaction. Retain only a bounded list of entity IDs; event
        // search text is read back from the just-updated event_history rows when the batch is flushed.
        std::vector<std::string> pending_event_history_fts_ids;
        std::vector<std::string> pending_symbol_fts_ids;
        pending_event_history_fts_ids.reserve(search_batch_limit);
        pending_symbol_fts_ids.reserve(search_batch_limit);
        std::vector<detail::DecodedProjectionEvent> pending_function_events;
        std::vector<detail::DecodedProjectionEvent> pending_type_events;
        std::vector<detail::DecodedProjectionEvent> pending_symbol_events;
        std::vector<detail::DecodedProjectionEvent> pending_data_object_events;
        std::size_t function_event_count{};
        std::size_t type_event_count{};
        std::size_t symbol_event_count{};
        std::size_t data_object_event_count{};
        for (const auto* event : pending_events) {
            if (event->event_type == "FunctionStateChanged")
                ++function_event_count;
            else if (event->event_type == "TypeStateChanged")
                ++type_event_count;
            else if (event->event_type == "SymbolStateChanged")
                ++symbol_event_count;
            else if (event->event_type == "DataObjectStateChanged" || event->event_type == "DataObjectRemoved")
                ++data_object_event_count;
        }
        pending_function_events.reserve(function_event_count);
        pending_type_events.reserve(type_event_count);
        pending_symbol_events.reserve(symbol_event_count);
        pending_data_object_events.reserve(data_object_event_count);
        std::vector<detail::DecodedProjectionEvent*> decoded_event_by_input_index(pending_events.size(), nullptr);
        for (std::size_t index{}; index < pending_events.size(); ++index) {
            const auto* event = pending_events[index];
            auto* destination = event->event_type == "FunctionStateChanged" ? &pending_function_events
                              : event->event_type == "TypeStateChanged" ? &pending_type_events
                              : event->event_type == "SymbolStateChanged" ? &pending_symbol_events
                              : event->event_type == "DataObjectStateChanged" ||
                                        event->event_type == "DataObjectRemoved"
                                  ? &pending_data_object_events
                                                                             : nullptr;
            if (destination != nullptr) {
                destination->push_back(detail::DecodedProjectionEvent{event, {}});
                decoded_event_by_input_index[index] = &destination->back();
            }
        }

        std::vector<detail::DecodedProjectionEvent*> migration_field_decode_work;
        migration_field_decode_work.reserve(function_event_count + type_event_count + symbol_event_count +
                                            data_object_event_count);
        const auto append_decode_targets = [&migration_field_decode_work](
                                              std::vector<detail::DecodedProjectionEvent>& events) {
            for (auto& event : events)
                migration_field_decode_work.push_back(&event);
        };
        append_decode_targets(pending_function_events);
        append_decode_targets(pending_type_events);
        append_decode_targets(pending_symbol_events);
        append_decode_targets(pending_data_object_events);

        std::size_t field_decode_worker_count{};
        double field_decode_elapsed_ms{};
        if (!migration_field_decode_work.empty()) {
            telemetry::Span decode_span{"storage.sqlite_projection.decode_event_fields",
                                        telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
            const auto decode_started = std::chrono::steady_clock::now();
            constexpr std::size_t migration_field_decode_worker_limit{16U};
            constexpr std::size_t parallel_field_decode_minimum_events{256U};
            const auto hardware_workers = static_cast<std::size_t>(std::thread::hardware_concurrency());
            const auto requested_workers = migration_batch && migration_field_decode_work.size() >=
                                                               parallel_field_decode_minimum_events
                                               ? std::min(migration_field_decode_worker_limit,
                                                          std::max<std::size_t>(1U, hardware_workers))
                                               : 1U;
            std::atomic_size_t next_decode_target{};
            std::atomic_bool decode_failed{};
            std::mutex decode_failure_mutex;
            std::exception_ptr decode_failure;
            const auto decode_worker = [&] {
                while (!decode_failed.load(std::memory_order_relaxed)) {
                    const auto index = next_decode_target.fetch_add(1U, std::memory_order_relaxed);
                    if (index >= migration_field_decode_work.size())
                        return;
                    auto* decoded_event = migration_field_decode_work[index];
                    try {
                        decoded_event->fields = core::events::decode_fields(decoded_event->envelope->payload);
                    } catch (...) {
                        {
                            const std::scoped_lock lock{decode_failure_mutex};
                            if (!decode_failure)
                                decode_failure = std::current_exception();
                        }
                        decode_failed.store(true, std::memory_order_relaxed);
                        return;
                    }
                }
            };
            std::vector<std::jthread> decode_workers;
            if (requested_workers > 1U) {
                decode_workers.reserve(requested_workers - 1U);
                try {
                    for (std::size_t index = 1U; index < requested_workers; ++index)
                        decode_workers.emplace_back(decode_worker);
                } catch (const std::system_error& error) {
                    telemetry::log(telemetry::Severity::warning, "storage",
                                   "SQLite migration field decoder pool started fewer workers than requested",
                                   std::array{telemetry::Field{"recode.storage.sqlite.decode_worker_start_error",
                                                               std::string{error.what()}},
                                              telemetry::Field{"recode.storage.sqlite.decode_workers_started",
                                                               static_cast<std::int64_t>(decode_workers.size() + 1U)}});
                }
            }
            field_decode_worker_count = decode_workers.size() + 1U;
            decode_worker();
            for (auto& worker : decode_workers)
                if (worker.joinable())
                    worker.join();
            field_decode_elapsed_ms = std::chrono::duration<double, std::milli>(
                                          std::chrono::steady_clock::now() - decode_started)
                                          .count();
            decode_span.attribute("recode.storage.sqlite.decode_event_count",
                                  static_cast<std::int64_t>(migration_field_decode_work.size()));
            decode_span.attribute("recode.storage.sqlite.decode_worker_count",
                                  static_cast<std::int64_t>(field_decode_worker_count));
            decode_span.attribute("recode.storage.sqlite.decode_elapsed_ms", field_decode_elapsed_ms);
            if (decode_failure) {
                std::string detail;
                try {
                    std::rethrow_exception(decode_failure);
                } catch (const std::exception& error) {
                    detail = error.what();
                } catch (...) {
                    detail = "unknown worker exception";
                }
                auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                               "SQLite projection could not decode a bounded migration event batch",
                                               std::move(detail));
                record_statement_metrics();
                decode_span.fail(error, "decode_event_fields");
                span.fail(error, "decode_event_fields");
                return std::unexpected(std::move(error));
            }
            decode_span.result("completed");
        }
        span.attribute("recode.storage.sqlite.decode_event_count",
                       static_cast<std::int64_t>(migration_field_decode_work.size()));
        span.attribute("recode.storage.sqlite.decode_worker_count",
                       static_cast<std::int64_t>(field_decode_worker_count));
        span.attribute("recode.storage.sqlite.decode_elapsed_ms", field_decode_elapsed_ms);

        // Keep JSON parsing and bounded work-list allocation outside the exclusive writer transaction. One atomic
        // transaction still covers every projection row, FTS posting, and the exact event-history checkpoint.
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun) {
            record_statement_metrics();
            span.fail(begun.error(), "begin_transaction");
            return std::unexpected(begun.error());
        }
        const bool function_projection_batch = pending_function_events.size() > 1U;
        const bool type_projection_batch = pending_type_events.size() > 1U;
        const bool contains_symbol_removal =
            std::ranges::any_of(pending_events, [](const auto* event) { return event->event_type == "SymbolRemoved"; });
        // A mixed update/removal batch for the same identity must retain event order; apply it through the
        // single-event reducer instead of flushing all upserts after tombstones.
        const bool symbol_projection_batch = pending_symbol_events.size() > 1U && !contains_symbol_removal;
        const bool data_object_projection_batch = pending_data_object_events.size() > 1U;
        if (symbol_projection_batch)
            pending_symbol_fts_ids.reserve(pending_symbol_events.size());

        // Type history descriptions can refer to an earlier type event from the same input batch. Keep the original
        // ordered write path for such batches; all other event histories can be coalesced without changing reducers.
        std::unordered_set<std::string> type_history_event_ids;
        type_history_event_ids.reserve(pending_events.size());
        // Keep event-history identity keys and FTS rows deferred throughout an explicit migration build, including
        // singleton correction commits. Otherwise each such commit writes a key that the final full rebuild drops.
        bool defer_event_history_batch = migration_batch || pending_events.size() > 1U;
        if (defer_event_history_batch) {
            for (const auto* event : pending_events) {
                if (event->event_type != "TypeStateChanged" && event->event_type != "TypeRemoved")
                    continue;
                if (!type_history_event_ids.emplace(event->aggregate_id).second) {
                    defer_event_history_batch = false;
                    break;
                }
            }
        }
        DeferredEventHistoryWrites deferred_event_history;
        if (defer_event_history_batch) {
            deferred_event_history.applied_rows.reserve(search_batch_limit * 3U);
            deferred_event_history.history_rows.reserve(search_batch_limit * 19U);
            deferred_event_history.event_ids.reserve(search_batch_limit);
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

        // A fresh import normally introduces many distinct type IDs. Find all IDs with earlier history in bounded
        // indexed queries so the event loop need not issue one preceding-state query for every first definition.
        std::unordered_set<std::string> type_ids_with_history;
        bool skip_type_history_lookup_for_new_ids{};
        if (type_projection_batch) {
            std::vector<std::string> type_ids;
            type_ids.reserve(pending_type_events.size());
            std::unordered_set<std::string> unique_type_ids;
            unique_type_ids.reserve(pending_type_events.size());
            bool unique_identities = true;
            for (const auto& decoded_event : pending_type_events) {
                const auto* event = decoded_event.envelope;
                if (!unique_type_ids.emplace(event->aggregate_id).second) {
                    unique_identities = false;
                    break;
                }
                type_ids.push_back(event->aggregate_id);
            }
            if (unique_identities) {
                const auto variable_limit = std::max<std::size_t>(1U, connection_->variable_limit());
                const auto ids_per_query = std::max<std::size_t>(1U, variable_limit > 1U ? variable_limit - 1U : 1U);
                for (std::size_t first{}; first < type_ids.size(); first += ids_per_query) {
                    const auto count = std::min(ids_per_query, type_ids.size() - first);
                    std::string sql{
                        "SELECT DISTINCT aggregate_id FROM event_history WHERE project_id=? AND aggregate_kind='type' "
                        "AND event_type IN ('TypeStateChanged','TypeRemoved') AND aggregate_id IN ("};
                    sql += search_index_placeholders(count);
                    sql += ");";
                    std::vector<std::string> values;
                    values.reserve(count + 1U);
                    values.push_back(project_->value());
                    values.insert(values.end(), type_ids.begin() + static_cast<std::ptrdiff_t>(first),
                                  type_ids.begin() + static_cast<std::ptrdiff_t>(first + count));
                    const auto existing = connection_->query_text_rows(sql, values);
                    if (!existing) {
                        auto error = rollback(existing.error());
                        record_statement_metrics();
                        span.fail(error.error(), "find_prior_type_history_batch");
                        return error;
                    }
                    for (const auto& row : *existing) {
                        if (row.size() != 1U) {
                            const auto malformed = core::Error::make(
                                core::DiagnosticCode::projection_failure,
                                "Prior type-history batch query returned an unexpected row shape");
                            auto error = rollback(malformed);
                            record_statement_metrics();
                            span.fail(error.error(), "validate_prior_type_history_batch");
                            return error;
                        }
                        type_ids_with_history.emplace(row.front());
                    }
                }
                skip_type_history_lookup_for_new_ids = true;
            }
        }

        // History presentation is a pure transformation over each event's already decoded fields. Prepare these
        // bounded rows concurrently, then retain the existing ordered single-writer reducer for SQLite correctness.
        constexpr std::size_t migration_history_prepare_worker_limit{16U};
        constexpr std::size_t parallel_history_prepare_minimum_events{256U};
        std::vector<detail::PreparedEventHistory> prepared_history_by_input_index;
        std::size_t history_prepare_worker_count{};
        double history_prepare_elapsed_ms{};
        double history_prepare_worker_work_ms{};
        if (migration_batch) {
            std::vector<std::size_t> history_prepare_work;
            history_prepare_work.reserve(decoded_event_by_input_index.size());
            for (std::size_t index{}; index < decoded_event_by_input_index.size(); ++index) {
                if (decoded_event_by_input_index[index] == nullptr)
                    continue;
                const auto& event = *pending_events[index];
                const bool requires_prior_type_state = event.event_type == "TypeStateChanged" &&
                    (!skip_type_history_lookup_for_new_ids || type_ids_with_history.contains(event.aggregate_id));
                if (!requires_prior_type_state)
                    history_prepare_work.push_back(index);
            }

            if (history_prepare_work.size() >= parallel_history_prepare_minimum_events) {
                telemetry::Span history_span{"storage.sqlite_projection.prepare_event_history",
                                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                             "storage"};
                const auto history_started = std::chrono::steady_clock::now();
                prepared_history_by_input_index.resize(pending_events.size());
                const auto hardware_workers = static_cast<std::size_t>(std::thread::hardware_concurrency());
                const auto requested_workers = std::min(migration_history_prepare_worker_limit,
                                                        std::max<std::size_t>(1U, hardware_workers));
                std::vector<double> worker_work_ms(requested_workers);
                std::atomic_size_t next_history_item{};
                std::atomic_bool history_failed{};
                std::mutex history_failure_mutex;
                std::exception_ptr history_failure;
                const auto prepare_worker = [&](std::size_t worker_index) {
                    while (!history_failed.load(std::memory_order_relaxed)) {
                        const auto work_index = next_history_item.fetch_add(1U, std::memory_order_relaxed);
                        if (work_index >= history_prepare_work.size())
                            return;
                        const auto input_index = history_prepare_work[work_index];
                        const auto& event = *pending_events[input_index];
                        const auto* decoded = decoded_event_by_input_index[input_index];
                        try {
                            const auto item_started = std::chrono::steady_clock::now();
                            const auto fields = history_fields(event.event_type, event.schema_version,
                                                               event.payload, &decoded->fields);
                            auto presentation = history_presentation(event, fields);
                            auto& prepared = prepared_history_by_input_index[input_index];
                            prepared.search_text = history_search_text(event, fields);
                            prepared.title = std::move(presentation.first);
                            prepared.summary = std::move(presentation.second);
                            prepared.description = history_description(event, fields);
                            prepared.ready = true;
                            worker_work_ms[worker_index] += std::chrono::duration<double, std::milli>(
                                std::chrono::steady_clock::now() - item_started).count();
                        } catch (...) {
                            {
                                const std::scoped_lock lock{history_failure_mutex};
                                if (!history_failure)
                                    history_failure = std::current_exception();
                            }
                            history_failed.store(true, std::memory_order_relaxed);
                            return;
                        }
                    }
                };
                std::vector<std::jthread> workers;
                if (requested_workers > 1U) {
                    workers.reserve(requested_workers - 1U);
                    try {
                        for (std::size_t worker_index = 1U; worker_index < requested_workers; ++worker_index)
                            workers.emplace_back(prepare_worker, worker_index);
                    } catch (const std::system_error& error) {
                        telemetry::log(telemetry::Severity::warning, "storage",
                                       "SQLite migration history workers started below the requested count",
                                       std::array{telemetry::Field{"recode.storage.history_worker_start_error",
                                                                   std::string{error.what()}},
                                                  telemetry::Field{"recode.storage.history_workers_started",
                                                                   static_cast<std::int64_t>(workers.size() + 1U)}});
                    }
                }
                history_prepare_worker_count = workers.size() + 1U;
                prepare_worker(0U);
                for (auto& worker : workers)
                    if (worker.joinable())
                        worker.join();
                history_prepare_elapsed_ms = std::chrono::duration<double, std::milli>(
                    std::chrono::steady_clock::now() - history_started).count();
                for (const auto work_ms : worker_work_ms)
                    history_prepare_worker_work_ms += work_ms;
                history_span.attribute("recode.storage.sqlite.history_event_count",
                                       static_cast<std::int64_t>(history_prepare_work.size()));
                history_span.attribute("recode.storage.sqlite.history_worker_count",
                                       static_cast<std::int64_t>(history_prepare_worker_count));
                history_span.attribute("recode.storage.sqlite.history_elapsed_ms", history_prepare_elapsed_ms);
                history_span.attribute("recode.storage.sqlite.history_worker_work_ms",
                                       history_prepare_worker_work_ms);
                if (history_failure) {
                    std::string detail;
                    try {
                        std::rethrow_exception(history_failure);
                    } catch (const std::exception& error) {
                        detail = error.what();
                    } catch (...) {
                        detail = "unknown worker exception";
                    }
                    auto error = core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "SQLite projection could not prepare a bounded migration history batch", std::move(detail));
                    auto rolled_back = rollback(error);
                    record_statement_metrics();
                    history_span.fail(rolled_back.error(), "prepare_event_history");
                    span.fail(rolled_back.error(), "prepare_event_history");
                    return rolled_back;
                }
                history_span.result("completed");
            }
        }

        std::unordered_set<const core::events::EventEnvelope*> migration_listing_events;
        if (migration_batch) {
            const auto migration_events = std::span<const core::events::EventEnvelope* const>{
                pending_events.data(), pending_events.size()};
            auto projected = persist_migration_listing_chunk_batch(migration_events);
            if (!projected) {
                auto error = rollback(projected.error());
                record_statement_metrics();
                span.fail(error.error(), "persist_migration_listing_chunk_batch");
                return error;
            }
            if (projected->has_value()) {
                migration_listing_events.reserve(projected->value().size());
                for (const auto* event : projected->value())
                    migration_listing_events.emplace(event);
            }
        }

        std::size_t function_fields_index{};
        std::size_t type_fields_index{};
        std::size_t symbol_fields_index{};
        std::size_t data_object_fields_index{};
        const auto event_reducer_started = std::chrono::steady_clock::now();
        // Event encoding remains unchanged; already durable events are excluded from tail replay.
        for (std::size_t index = 0U; index < pending_events.size(); ++index) {
            const auto& event = *pending_events[index];
            const bool reference_part =
                event.event_type == core::events::analyzer_reference_set_part_event_type;
            if (reference_part &&
                (index == 0U || pending_events[index - 1U]->event_type !=
                                    core::events::analyzer_reference_set_part_event_type)) {
                auto group_end = index + 1U;
                while (group_end < pending_events.size() &&
                       pending_events[group_end]->event_type == core::events::analyzer_reference_set_part_event_type)
                    ++group_end;
                const auto part_batch = std::span<const core::events::EventEnvelope* const>{
                    pending_events.data() + index, group_end - index};
                if (const auto staged = persist_analyzer_reference_set_part_batch(*connection_, part_batch); !staged) {
                    auto error = rollback(staged.error());
                    record_statement_metrics();
                    span.fail(error.error(), "persist_reference_set_part_batch");
                    return error;
                }
            }
            const std::map<std::string, std::string>* decoded_fields{};
            if (event.event_type == "FunctionStateChanged")
                decoded_fields = &pending_function_events[function_fields_index++].fields;
            else if (event.event_type == "TypeStateChanged")
                decoded_fields = &pending_type_events[type_fields_index++].fields;
            else if (event.event_type == "SymbolStateChanged")
                decoded_fields = &pending_symbol_events[symbol_fields_index++].fields;
            else if (event.event_type == "DataObjectStateChanged" || event.event_type == "DataObjectRemoved")
                decoded_fields = &pending_data_object_events[data_object_fields_index++].fields;
            auto* prepared_history = !prepared_history_by_input_index.empty() &&
                                             prepared_history_by_input_index[index].ready
                                         ? &prepared_history_by_input_index[index]
                                         : nullptr;
            if (const auto persisted = persist_event_in_transaction(
                    event, pending_event_history_fts_ids, pending_symbol_fts_ids, function_projection_batch,
                    type_projection_batch, symbol_projection_batch,
                    data_object_projection_batch, defer_event_history_batch ? &deferred_event_history : nullptr,
                    skip_type_history_lookup_for_new_ids && !type_ids_with_history.contains(event.aggregate_id),
                    decoded_fields, prepared_history, reference_part, migration_listing_events.contains(&event));
                !persisted) {
                span.attribute("recode.storage.sqlite.failure_event_index", static_cast<std::int64_t>(index));
                span.attribute("recode.event.sequence", static_cast<std::int64_t>(event.global_sequence));
                span.attribute("recode.event.type", event.event_type);
                auto cause = persisted.error();
                cause.message = std::format("{} (event index {}, type {}, aggregate kind {}, aggregate ID {})",
                                             cause.message, index, event.event_type, event.aggregate_kind,
                                             event.aggregate_id);
                auto error = rollback(cause);
                record_statement_metrics();
                span.fail(error.error(), "persist_event");
                return error;
            }
            if (defer_event_history_batch &&
                (deferred_event_history.event_ids.size() >= search_batch_limit ||
                 deferred_event_history.payload_bytes >= event_history_buffer_payload_limit)) {
                if (const auto flushed = flush_event_history_writes(deferred_event_history,
                                                                      pending_event_history_fts_ids,
                                                                      search_batch_limit);
                    !flushed) {
                    auto error = rollback(flushed.error());
                    record_statement_metrics();
                    span.fail(error.error(), "persist_event_history_batch");
                    return error;
                }
            }
            if (pending_event_history_fts_ids.size() >= search_batch_limit) {
                if (const auto indexed = flush_event_history_fts(pending_event_history_fts_ids,
                                                                search_batch_limit); !indexed) {
                    auto error = rollback(indexed.error());
                    record_statement_metrics();
                    span.fail(error.error(), "index_event_history_search_batch");
                    return error;
                }
            }
            if (!symbol_projection_batch && pending_symbol_fts_ids.size() >= search_batch_limit) {
                if (const auto indexed = flush_symbol_search_fts(pending_symbol_fts_ids, search_batch_limit); !indexed) {
                    auto error = rollback(indexed.error());
                    record_statement_metrics();
                    span.fail(error.error(), "index_symbol_search_batch");
                    return error;
                }
            }
        }
        span.attribute("recode.storage.sqlite.event_reducer_duration_ms",
                       std::chrono::duration<double, std::milli>(
                           std::chrono::steady_clock::now() - event_reducer_started).count());
        if (const auto flushed = flush_event_history_writes(deferred_event_history, pending_event_history_fts_ids,
                                                             search_batch_limit);
            !flushed) {
            auto error = rollback(flushed.error());
            record_statement_metrics();
            span.fail(error.error(), "persist_event_history_batch");
            return error;
        }
        if (function_projection_batch) {
            const auto projection_started = std::chrono::steady_clock::now();
            const auto projected = persist_function_projection_batch(pending_function_events);
            span.attribute("recode.storage.sqlite.function_projection_duration_ms",
                           std::chrono::duration<double, std::milli>(
                               std::chrono::steady_clock::now() - projection_started).count());
            if (!projected) {
                auto error = rollback(projected.error());
                record_statement_metrics();
                span.fail(error.error(), "persist_function_projection_batch");
                return error;
            }
            span.attribute("recode.storage.sqlite.function_projection_batch", true);
            span.attribute("recode.storage.sqlite.function_projection_batch_entity_count",
                           static_cast<std::int64_t>(pending_function_events.size()));
        }
        if (type_projection_batch) {
            std::uint64_t search_document_count{};
            const auto projection_started = std::chrono::steady_clock::now();
            const auto projected = persist_type_projection_batch(pending_type_events, search_document_count);
            span.attribute("recode.storage.sqlite.type_projection_duration_ms",
                           std::chrono::duration<double, std::milli>(
                               std::chrono::steady_clock::now() - projection_started).count());
            if (!projected) {
                auto error = rollback(projected.error());
                record_statement_metrics();
                span.fail(error.error(), "persist_type_projection_batch");
                return error;
            }
            span.attribute("recode.storage.sqlite.type_projection_batch", true);
            span.attribute("recode.storage.sqlite.type_projection_batch_entity_count",
                           static_cast<std::int64_t>(pending_type_events.size()));
            span.attribute("recode.storage.sqlite.type_projection_batch_search_document_count",
                           static_cast<std::int64_t>(std::min<std::uint64_t>(
                               search_document_count, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        }
        if (symbol_projection_batch) {
            const auto projection_started = std::chrono::steady_clock::now();
            const auto projected = persist_symbol_projection_batch(pending_symbol_events);
            span.attribute("recode.storage.sqlite.symbol_projection_duration_ms",
                           std::chrono::duration<double, std::milli>(
                               std::chrono::steady_clock::now() - projection_started).count());
            if (!projected) {
                auto error = rollback(projected.error());
                record_statement_metrics();
                span.fail(error.error(), "persist_symbol_projection_batch");
                return error;
            }
            span.attribute("recode.storage.sqlite.symbol_projection_batch", true);
            span.attribute("recode.storage.sqlite.symbol_projection_batch_entity_count",
                           static_cast<std::int64_t>(pending_symbol_events.size()));
        }
        if (data_object_projection_batch) {
            const auto projection_started = std::chrono::steady_clock::now();
            const auto projected = persist_data_object_projection_batch(pending_data_object_events);
            span.attribute("recode.storage.sqlite.data_object_projection_duration_ms",
                           std::chrono::duration<double, std::milli>(
                               std::chrono::steady_clock::now() - projection_started).count());
            if (!projected) {
                auto error = rollback(projected.error());
                record_statement_metrics();
                span.fail(error.error(), "persist_data_object_projection_batch");
                return error;
            }
            span.attribute("recode.storage.sqlite.data_object_projection_batch", true);
            span.attribute("recode.storage.sqlite.data_object_projection_batch_entity_count",
                           static_cast<std::int64_t>(pending_data_object_events.size()));
        }
        if (const auto indexed = flush_event_history_fts(pending_event_history_fts_ids, search_batch_limit); !indexed) {
            auto error = rollback(indexed.error());
            record_statement_metrics();
            span.fail(error.error(), "index_event_history_search_batch");
            return error;
        }
        if (const auto indexed = flush_symbol_search_fts(pending_symbol_fts_ids, search_batch_limit); !indexed) {
            auto error = rollback(indexed.error());
            record_statement_metrics();
            span.fail(error.error(), "index_symbol_search_batch");
            return error;
        }
        if (migration_listing_rank_deferred_) {
            span.attribute("recode.storage.sqlite.migration_listing_rank_deferred", true);
        } else {
            if (const auto ranks = rebuild_dirty_listing_scope_row_counts(); !ranks) {
                span.attribute("recode.storage.sqlite.failure_stage", "rebuild_listing_scope_row_counts");
                auto error = rollback(ranks.error());
                record_statement_metrics();
                span.fail(error.error(), "rebuild_listing_scope_row_counts");
                return error;
            }
        }
        std::string last_event_id;
        std::string prefix_identity{"unverified-event-store-not-attached"};
        std::string branch_identity{
            core::contracts::projection_branch_identity(*project_, prefix_identity)};
        if (history_position) {
            last_event_id = history_position->last_event_id->value();
            prefix_identity = history_position->prefix_identity;
            branch_identity = core::contracts::projection_branch_identity(*project_, prefix_identity);
        } else if (event_store_) {
            const auto position = event_store_->history_position(*project_, core::Revision{maximum_sequence});
            if (!position || !*position || (**position).last_event_id != pending_events.back()->event_id ||
                (**position).revision.value != maximum_sequence) {
                const auto error =
                    position ? core::Error::make(
                                   core::DiagnosticCode::event_corrupt,
                                   "SQLite checkpoint does not end at an authoritative project event boundary")
                             : position.error();
                auto rolled_back = rollback(error);
                record_statement_metrics();
                span.fail(rolled_back.error(), "verify_history_prefix");
                return rolled_back;
            }
            last_event_id = (**position).last_event_id->value();
            prefix_identity = (**position).prefix_identity;
            branch_identity = core::contracts::projection_branch_identity(*project_, prefix_identity);
        } else {
            last_event_id = pending_events.back()->event_id.value();
        }
        auto object_manifest_identity = object_manifest_identity_;
        if (object_manifest_changed) {
            const auto updated_manifest = current_object_manifest_identity(false);
            if (!updated_manifest) {
                auto error = rollback(updated_manifest.error());
                record_statement_metrics();
                span.fail(error.error(), "fingerprint_object_manifest");
                return error;
            }
            object_manifest_identity = *updated_manifest;
        }
        const std::vector<SqliteParameter> checkpoint_values{
            project_->value(), sqlite_integer_or_text(std::to_string(maximum_sequence)), last_event_id,
            branch_identity, prefix_identity, static_cast<std::int64_t>(format_versions::sqlite_projection_schema),
            static_cast<std::int64_t>(format_versions::sqlite_projection_resolver), object_manifest_identity,
            padded_decimal(symbol_family_revision), padded_decimal(type_family_revision)};
        if (const auto checkpoint = connection_->execute_cached(
                "INSERT INTO projection_checkpoint(project_id,sequence,last_event_id,branch_identity,log_prefix_identity,"
                "schema_version,resolver_version,object_manifest_identity,symbol_revision_key,type_revision_key) "
                "VALUES(?,?,?,?,?,?,?,?,?,?) "
                "ON CONFLICT(project_id) DO UPDATE SET sequence=excluded.sequence,last_event_id=excluded.last_event_id,"
                "branch_identity=excluded.branch_identity,log_prefix_identity=excluded.log_prefix_identity,"
                "schema_version=excluded.schema_version,resolver_version=excluded.resolver_version,"
                "object_manifest_identity=excluded.object_manifest_identity,"
                "symbol_revision_key=CASE WHEN excluded.symbol_revision_key>'00000000000000000000' "
                "THEN excluded.symbol_revision_key ELSE projection_checkpoint.symbol_revision_key END,"
                "type_revision_key=CASE WHEN excluded.type_revision_key>'00000000000000000000' "
                "THEN excluded.type_revision_key ELSE projection_checkpoint.type_revision_key END;",
                checkpoint_values);
            !checkpoint) {
            span.attribute("recode.storage.sqlite.failure_stage", "advance_batch_checkpoint");
            auto error = rollback(checkpoint.error());
            record_statement_metrics();
            span.fail(error.error(), "advance_batch_checkpoint");
            return error;
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            auto error = rollback(committed.error());
            record_statement_metrics();
            span.fail(error.error(), "commit_transaction");
            return error;
        }
        checkpoint_revision_ = core::Revision{maximum_sequence};
        object_manifest_identity_ = std::move(object_manifest_identity);
        record_statement_metrics();
        span.result("persisted");
        return {};
    }

    /// Reads one bounded recent-first bookmark page through the maintained keyset index.
    [[nodiscard]] core::Result<core::ListingBookmarkPage>
    listing_bookmarks_page(std::optional<std::uint64_t> cursor_last_modified, std::string_view cursor_id,
                           std::size_t limit) const {
        constexpr std::size_t maximum_page_size = 512U;
        if (limit == 0U || limit > maximum_page_size || cursor_last_modified.has_value() != !cursor_id.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Bookmark page is outside its supported bounds"));
        std::scoped_lock writer_lock{writer_mutex_};
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite projection store is not open"));
        std::vector<std::string> values{project_->value()};
        std::string query =
            "SELECT bookmark_id,entry_id,address_space,address,color,comment,name,category,"
            "CAST(last_modified AS TEXT),source FROM listing_bookmarks WHERE project_id=? ";
        if (cursor_last_modified) {
            const auto timestamp = std::to_string(*cursor_last_modified);
            values.push_back(timestamp);
            values.push_back(timestamp);
            values.emplace_back(cursor_id);
            query += "AND (last_modified<? OR (last_modified=? AND bookmark_id COLLATE BINARY>?)) ";
        }
        values.push_back(std::to_string(limit + 1U));
        query += "ORDER BY last_modified DESC,bookmark_id COLLATE BINARY ASC LIMIT ?;";
        const auto rows = connection_->query_text_rows(query, values);
        if (!rows)
            return std::unexpected(rows.error());
        core::ListingBookmarkPage page;
        page.items.reserve(std::min(rows->size(), limit + 1U));
        for (const auto& row : *rows) {
            auto bookmark = sqlite_bookmark_detail::decode_row(row);
            if (!bookmark)
                return std::unexpected(bookmark.error());
            page.items.push_back(std::move(*bookmark));
        }
        if (page.items.size() > limit) {
            page.has_more = true;
            page.items.pop_back();
            const auto& last = page.items.back();
            page.next_cursor = std::pair{last.last_modified, last.id};
        }
        return page;
    }

    /// Resolves one newest bookmark for each address in a bounded Listing page with one indexed SQL statement.
    [[nodiscard]] core::Result<std::vector<core::ListingBookmark>>
    listing_bookmarks_at_addresses(std::span<const core::Address> addresses) const {
        telemetry::Span span{"storage.sqlite_projection.listing_bookmarks_at_addresses",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.bookmarks.requested_address_count",
                       static_cast<std::int64_t>(addresses.size()));
        constexpr std::size_t maximum_address_count = 512U;
        if (addresses.size() > maximum_address_count) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Listing bookmark address batch must not exceed 512");
            span.fail(error, "address_batch_exceeded_limit");
            return std::unexpected(error);
        }
        if (addresses.empty()) {
            span.result("empty_address_batch");
            return std::vector<core::ListingBookmark>{};
        }

        std::set<core::Address> unique_addresses(addresses.begin(), addresses.end());
        span.attribute("recode.storage.bookmarks.unique_address_count",
                       static_cast<std::int64_t>(unique_addresses.size()));
        std::scoped_lock writer_lock{writer_mutex_};
        if (!connection_ || !project_) {
            const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "SQLite projection store is not open");
            span.fail(error, "projection_not_open");
            return std::unexpected(error);
        }

        std::string query =
            "WITH requested(address_space,address) AS (VALUES ";
        std::vector<std::string> values;
        values.reserve(unique_addresses.size() * 2U + 1U);
        bool first = true;
        for (const auto& address : unique_addresses) {
            if (!first)
                query += ',';
            first = false;
            query += "(?,?)";
            values.push_back(address.space.name());
            values.push_back(std::to_string(address.offset));
        }
        // `requested` is at most one Listing page. Make it the outer loop and seek the composite address index for
        // each item; the reverse join order scans every bookmark in the project before filtering the page and can
        // turn a 512-address read into a project-wide scan.
        query += "), ranked AS (SELECT b.bookmark_id,b.entry_id,b.address_space,b.address,b.color,b.comment,b.name,"
                 "b.category,CAST(b.last_modified AS TEXT) AS last_modified,b.source,"
                 "ROW_NUMBER() OVER(PARTITION BY b.address_space,b.address ORDER BY b.last_modified DESC,"
                 "b.bookmark_id COLLATE BINARY ASC) AS marker_rank FROM requested r CROSS JOIN "
                 "listing_bookmarks b INDEXED BY listing_bookmarks_by_address "
                 "WHERE b.project_id=? AND b.address_space=r.address_space AND b.address=r.address) "
                 "SELECT bookmark_id,entry_id,address_space,address,color,comment,name,category,last_modified,source "
                 "FROM ranked WHERE marker_rank=1;";
        values.push_back(project_->value());
        const auto rows = connection_->query_text_rows(query, values);
        if (!rows) {
            span.fail(rows.error(), "sqlite_query_failed");
            return std::unexpected(rows.error());
        }
        std::vector<core::ListingBookmark> bookmarks;
        bookmarks.reserve(std::min(rows->size(), unique_addresses.size()));
        for (const auto& row : *rows) {
            auto bookmark = sqlite_bookmark_detail::decode_row(row);
            if (!bookmark) {
                span.fail(bookmark.error(), "bookmark_decode_failed");
                return std::unexpected(bookmark.error());
            }
            bookmarks.push_back(std::move(*bookmark));
        }
        span.attribute("recode.storage.bookmarks.returned_count", static_cast<std::int64_t>(bookmarks.size()));
        span.result("indexed_address_batch");
        return bookmarks;
    }

    /// Reads one bookmark by primary-key identity without materializing the project collection.
    [[nodiscard]] core::Result<std::optional<core::ListingBookmark>>
    listing_bookmark(std::string_view bookmark_id) const {
        std::scoped_lock writer_lock{writer_mutex_};
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite projection store is not open"));
        const std::vector<std::string> values{project_->value(), std::string{bookmark_id}};
        const auto rows = connection_->query_text_rows(
            "SELECT bookmark_id,entry_id,address_space,address,color,comment,name,category,"
            "CAST(last_modified AS TEXT),source FROM listing_bookmarks WHERE project_id=? AND bookmark_id=? LIMIT 1;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<core::ListingBookmark>{};
        auto bookmark = sqlite_bookmark_detail::decode_row(rows->front());
        if (!bookmark)
            return std::unexpected(bookmark.error());
        return std::optional<core::ListingBookmark>{std::move(*bookmark)};
    }

    /// Searches bookmark state through the maintained trigram index and returns one bounded page with an exact count.
    /// Indexed cost is proportional to matching FTS candidates and returned rows; empty queries use the recent index.
    [[nodiscard]] core::Result<core::ListingBookmarkSearchPage>
    search_listing_bookmarks(std::string_view query, std::optional<std::uint64_t> cursor_last_modified,
                             std::string_view cursor_id, std::size_t limit) const {
        if (limit == 0U || limit > 30U || cursor_last_modified.has_value() != !cursor_id.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Bookmark search is outside its supported page bounds"));
        std::scoped_lock writer_lock{writer_mutex_};
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite projection store is not open"));
        std::string normalized_query{query};
        std::ranges::transform(normalized_query, normalized_query.begin(), [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        });
        const auto fts_match = sqlite_bookmark_detail::fts_trigram_conjunction(normalized_query);
        const auto pattern = sqlite_bookmark_detail::literal_like_pattern(normalized_query);
        const auto count_sql = normalized_query.empty()
            ? "SELECT COUNT(*) FROM listing_bookmarks WHERE project_id=?;"
            : fts_match
                ? "SELECT COUNT(*) FROM listing_bookmarks b JOIN listing_bookmark_search_fts "
                  "ON listing_bookmark_search_fts.project_id=b.project_id "
                  "AND listing_bookmark_search_fts.bookmark_id=b.bookmark_id "
                  "WHERE listing_bookmark_search_fts MATCH ? AND b.project_id=? AND b.search_text LIKE ? ESCAPE '\\';"
                : "SELECT COUNT(*) FROM listing_bookmarks WHERE project_id=? AND search_text LIKE ? ESCAPE '\\';";
        std::vector<std::string> count_values;
        if (normalized_query.empty())
            count_values = {project_->value()};
        else if (fts_match)
            count_values = {*fts_match, project_->value(), pattern};
        else
            count_values = {project_->value(), pattern};
        const auto counts = connection_->query_text_rows(count_sql, count_values);
        if (!counts)
            return std::unexpected(counts.error());
        std::uint64_t total_count{};
        if (counts->size() != 1U || counts->front().size() != 1U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite bookmark count query returned an unexpected row shape"));
        const auto& count_text = counts->front().front();
        const auto [count_end, count_error] =
            std::from_chars(count_text.data(), count_text.data() + count_text.size(), total_count);
        if (count_error != std::errc{} || count_end != count_text.data() + count_text.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite bookmark count is invalid"));

        std::string page_sql{
            "SELECT b.bookmark_id,b.entry_id,b.address_space,b.address,b.color,b.comment,b.name,b.category,"
            "CAST(b.last_modified AS TEXT),b.source FROM listing_bookmarks b "};
        std::vector<std::string> page_values;
        if (fts_match) {
            page_sql += "JOIN listing_bookmark_search_fts ON listing_bookmark_search_fts.project_id=b.project_id "
                        "AND listing_bookmark_search_fts.bookmark_id=b.bookmark_id ";
            page_sql += "WHERE listing_bookmark_search_fts MATCH ? AND b.project_id=? AND b.search_text LIKE ? ESCAPE '\\' ";
            page_values = {*fts_match, project_->value(), pattern};
        } else {
            page_sql += "WHERE b.project_id=? ";
            page_values = {project_->value()};
            if (!normalized_query.empty()) {
                page_sql += "AND b.search_text LIKE ? ESCAPE '\\' ";
                page_values.push_back(pattern);
            }
        }
        if (cursor_last_modified) {
            page_sql += "AND (b.last_modified<? OR (b.last_modified=? AND b.bookmark_id COLLATE BINARY>?)) ";
            const auto cursor = std::to_string(*cursor_last_modified);
            page_values.insert(page_values.end(), {cursor, cursor, std::string{cursor_id}});
        }
        page_sql += "ORDER BY b.last_modified DESC,b.bookmark_id COLLATE BINARY ASC LIMIT ?;";
        page_values.push_back(std::to_string(limit));
        const auto rows = connection_->query_text_rows(page_sql, page_values);
        if (!rows)
            return std::unexpected(rows.error());
        core::ListingBookmarkSearchPage page;
        page.total_count = total_count;
        page.items.reserve(rows->size());
        for (const auto& row : *rows) {
            auto bookmark = sqlite_bookmark_detail::decode_row(row);
            if (!bookmark)
                return std::unexpected(bookmark.error());
            page.items.push_back(std::move(*bookmark));
        }
        return page;
    }

    /// Creates a lightweight facade that opens a short-lived read-only connection for each live query.
    /// @return Shared query facade, or an empty pointer while the project store is closed.
    [[nodiscard]] std::shared_ptr<SqliteReferenceQuery> reference_query() const {
        if (!connection_ || !project_)
            return {};
        // Live reference reads use an isolated read-only connection so async listing work cannot collide with the
        // projection's writer connection while it commits analyzer or listing events.
        return std::make_shared<SqliteReferenceQuery>(database_location_, connection_options_.mmap_enabled,
                                                      connection_options_.mmap_size_bytes);
    }

    /// Opens an immutable read transaction whose reference rows match one exact project revision.
    /// @param revision Revision captured by the software-model snapshot being constructed.
    /// @return Reader pinned to the matching SQLite checkpoint, or a projection diagnostic when revisions differ.
    [[nodiscard]] core::Result<std::shared_ptr<SqliteReferenceQuery>>
    reference_snapshot(core::Revision revision) const {
        telemetry::Span span{"storage.sqlite_reference.snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_ ? project_->value() : std::string{});
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision.value));
        if (!project_) {
            const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "SQLite reference snapshot requires an open project store");
            span.fail(error, "validate_store");
            return std::unexpected(error);
        }
        auto connection = SqliteConnection::open_readonly(database_location_, connection_options_.mmap_enabled,
                                                           connection_options_.mmap_size_bytes);
        if (!connection) {
            span.fail(connection.error(), "open_reader");
            return std::unexpected(connection.error());
        }
        if (const auto begun = (*connection)->execute("BEGIN;"); !begun) {
            span.fail(begun.error(), "begin_read_transaction");
            return std::unexpected(begun.error());
        }
        const std::vector<std::string> values{project_->value()};
        const auto rows = (*connection)->query_text_rows(
            "SELECT sequence FROM projection_checkpoint WHERE project_id=?;", values);
        if (!rows) {
            span.fail(rows.error(), "read_checkpoint");
            return std::unexpected(rows.error());
        }
        std::uint64_t checkpoint{};
        if (!rows->empty()) {
            const auto& text = rows->front().front();
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), checkpoint);
            if (error != std::errc{} || end != text.data() + text.size()) {
                const auto diagnostic = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                          "SQLite reference snapshot has an invalid checkpoint");
                span.fail(diagnostic, "decode_checkpoint");
                return std::unexpected(diagnostic);
            }
        }
        if (checkpoint != revision.value) {
            const auto error = core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite reference projection and software-model snapshot have different revisions",
                "Retry the query after the active project commit has finished.");
            span.attribute("recode.storage.sqlite.reference_snapshot_checkpoint",
                           static_cast<std::int64_t>(checkpoint));
            span.fail(error, "revision_mismatch");
            return std::unexpected(error);
        }
        span.result("pinned");
        return std::make_shared<SqliteReferenceQuery>(std::move(*connection));
    }

    /// Opens an immutable listing manifest view for one exact software-model checkpoint.
    /// @param revision Revision captured by the software-model query snapshot being constructed.
    /// @return Reader that pins active scope visibility and object references, or a revision/storage diagnostic.
    [[nodiscard]] core::Result<std::shared_ptr<SqliteListingQuery>> listing_snapshot(core::Revision revision) const {
        telemetry::Span span{"storage.sqlite_listing.snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_ ? project_->value() : std::string{});
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision.value));
        if (!project_ || !object_store_) {
            const auto error = core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "A chunk-backed listing snapshot requires an open project and immutable object store");
            span.fail(error, "validate_store");
            return std::unexpected(error);
        }
        auto connection = SqliteConnection::open_readonly(database_location_, connection_options_.mmap_enabled,
                                                           connection_options_.mmap_size_bytes);
        if (!connection) {
            span.fail(connection.error(), "open_reader");
            return std::unexpected(connection.error());
        }
        if (const auto begun = (*connection)->execute("BEGIN;"); !begun) {
            span.fail(begun.error(), "begin_read_transaction");
            return std::unexpected(begun.error());
        }
        const std::vector<std::string> values{project_->value()};
        const auto rows = (*connection)->query_text_rows(
            "SELECT sequence FROM projection_checkpoint WHERE project_id=?;", values);
        if (!rows) {
            span.fail(rows.error(), "read_checkpoint");
            return std::unexpected(rows.error());
        }
        std::uint64_t checkpoint{};
        if (!rows->empty()) {
            const auto& text = rows->front().front();
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), checkpoint);
            if (error != std::errc{} || end != text.data() + text.size()) {
                const auto diagnostic = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                          "SQLite listing snapshot has an invalid checkpoint");
                span.fail(diagnostic, "decode_checkpoint");
                return std::unexpected(diagnostic);
            }
        }
        if (checkpoint != revision.value) {
            const auto error = core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite listing manifest and software-model snapshot have different revisions",
                "Retry the query after the active project commit has finished.");
            span.attribute("recode.storage.sqlite.listing_snapshot_checkpoint",
                           static_cast<std::int64_t>(checkpoint));
            span.fail(error, "revision_mismatch");
            return std::unexpected(error);
        }
        span.result("pinned");
        return std::make_shared<SqliteListingQuery>(std::move(*connection), object_store_, *project_, revision);
    }

    /// Opens both read providers from one SQLite transaction at the software-model checkpoint.
    /// @param revision Revision captured by the software-model snapshot being constructed.
    /// @return Coherent reference/listing readers, or a checkpoint, storage, or database diagnostic.
    [[nodiscard]] core::Result<SqliteProjectQuerySnapshot> query_snapshot(core::Revision revision) const {
        telemetry::Span span{"storage.sqlite_projection.query_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage", nullptr,
                             telemetry::detailed_span_enabled("storage.sqlite_projection.query_snapshot", "storage")};
        span.attribute("recode.project.id", project_ ? project_->value() : std::string{});
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision.value));
        if (!project_) {
            const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "SQLite query snapshot requires an open project store");
            span.fail(error, "validate_store");
            return std::unexpected(error);
        }
        auto connection = SqliteConnection::open_readonly(database_location_, connection_options_.mmap_enabled,
                                                           connection_options_.mmap_size_bytes);
        if (!connection) {
            span.fail(connection.error(), "open_reader");
            return std::unexpected(connection.error());
        }
        if (const auto begun = (*connection)->execute("BEGIN;"); !begun) {
            span.fail(begun.error(), "begin_read_transaction");
            return std::unexpected(begun.error());
        }
        const std::vector<std::string> values{project_->value()};
        const auto rows = (*connection)->query_text_rows(
            "SELECT sequence FROM projection_checkpoint WHERE project_id=?;", values);
        if (!rows) {
            span.fail(rows.error(), "read_checkpoint");
            return std::unexpected(rows.error());
        }
        std::uint64_t checkpoint{};
        if (!rows->empty()) {
            const auto& text = rows->front().front();
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), checkpoint);
            if (error != std::errc{} || end != text.data() + text.size()) {
                const auto diagnostic = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                          "SQLite query snapshot has an invalid checkpoint");
                span.fail(diagnostic, "decode_checkpoint");
                return std::unexpected(diagnostic);
            }
        }
        if (checkpoint != revision.value) {
            const auto error = core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite query projection and software-model snapshot have different revisions (checkpoint " +
                    std::to_string(checkpoint) + ", model " + std::to_string(revision.value) + ")",
                "Retry the query after the active project commit has finished.");
            span.attribute("recode.storage.sqlite.query_snapshot_checkpoint", static_cast<std::int64_t>(checkpoint));
            span.fail(error, "revision_mismatch");
            return std::unexpected(error);
        }

        SqliteProjectQuerySnapshot snapshot;
        if (event_store_)
            snapshot.entities = std::make_shared<SqliteEntityQuery>(*connection, event_store_, *project_, revision);
        snapshot.references = std::make_shared<SqliteReferenceQuery>(*connection);
        if (!object_store_) {
            // Direct instruction snapshots remain queryable when this session has not opened an object store.
            snapshot.listing_error = core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "A chunk-backed listing snapshot requires an open immutable object store");
        } else {
            snapshot.listing = std::make_shared<SqliteListingQuery>(*connection, object_store_, *project_, revision);
        }
        span.result(snapshot.listing_error ? "pinned_with_listing_error" : "pinned");
        return snapshot;
    }

    /// Rebuilds the bounded type/field recent-page projection after bulk migration source bindings are published.
    /// @return Success when the page rows and exact category counts match current type events.
    [[nodiscard]] core::Result<void> rebuild_type_search_page_projection() {
        telemetry::Span span{"storage.sqlite_projection.type_search_page_rebuild", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        std::scoped_lock writer_lock{writer_mutex_};
        if (!connection_ || !project_) {
            const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Type-search page rebuild requires an open project store");
            span.fail(error, "validate_store");
            return std::unexpected(error);
        }
        const std::vector<std::string> project_value{project_->value()};
        if (const auto invalidated = connection_->execute_cached(
                "DELETE FROM data_type_search_page_state WHERE project_id=?;", project_value);
            !invalidated) {
            span.fail(invalidated.error(), "invalidate_page_state");
            return std::unexpected(invalidated.error());
        }
        if (const auto rebuilt = ensure_type_search_page_projection(*project_); !rebuilt) {
            span.fail(rebuilt.error(), "rebuild_page_projection");
            return std::unexpected(rebuilt.error());
        }
        span.result("rebuilt");
        return {};
    }

private:
    /// Bounded, grouped SQLite rows shared by all dirty Listing scopes in one rank-finalization page.
    struct ListingRankScopeBatchInputs final {
        std::vector<std::vector<std::vector<std::string>>> regions;
        std::vector<std::vector<std::vector<std::string>>> functions;
        std::vector<std::vector<std::vector<std::string>>> symbols;
    };

    /// Bounded result of recomputing one Listing scope, staged until its 128-scope page is written set-wise.
    struct ListingRankScopeRowUpdate final {
        std::string address_space;
        std::uint64_t scope_start{};
        bool remove{};
        std::array<std::int64_t, 9U> counts{};
    };

    /// Reads memory regions, function entries, and symbol addresses for a bounded scope page in three indexed joins.
    /// @param dirty_scopes Ordered `(space, scope_start)` rows selected from the dirty-scope index.
    /// @return Grouped page inputs, or empty when a dense page exceeds the row budget and should use per-scope reads.
    [[nodiscard]] core::Result<std::optional<ListingRankScopeBatchInputs>> query_listing_rank_scope_batch_inputs(
        std::span<const std::vector<std::string>> dirty_scopes) const {
        constexpr std::size_t maximum_scopes_per_page{128U};
        constexpr std::size_t maximum_grouped_rows_per_page{65'536U};
        constexpr std::uint64_t scope_size = listing::instruction_chunk_scope_size;
        if (dirty_scopes.empty())
            return std::optional<ListingRankScopeBatchInputs>{ListingRankScopeBatchInputs{}};
        if (dirty_scopes.size() > maximum_scopes_per_page)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument, "Listing rank input page exceeds 128 scopes"));
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing rank batch query requires an open project DB"));
        const auto bind_limit = connection_->variable_limit();
        const auto available_scope_count = bind_limit > 1U ? (bind_limit - 1U) / 4U : 0U;
        if (dirty_scopes.size() > available_scope_count)
            return std::optional<ListingRankScopeBatchInputs>{};

        std::string targets_sql{"WITH targets(target_index,space,scope_start,scope_end) AS (VALUES "};
        std::vector<std::string> target_values;
        target_values.reserve(dirty_scopes.size() * 4U);
        for (std::size_t index{}; index < dirty_scopes.size(); ++index) {
            const auto& scope = dirty_scopes[index];
            if (scope.size() != 2U || scope[0].empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Dirty Listing rank scope is malformed"));
            const auto parsed_start = parse_decimal(scope[1]);
            if (!parsed_start)
                return std::unexpected(parsed_start.error());
            const auto scope_end = *parsed_start > std::numeric_limits<std::uint64_t>::max() - (scope_size - 1U)
                                       ? std::numeric_limits<std::uint64_t>::max()
                                       : *parsed_start + scope_size - 1U;
            if (index != 0U)
                targets_sql.push_back(',');
            targets_sql.append("(?,?,?,?)");
            target_values.push_back(std::to_string(index));
            target_values.push_back(scope[0]);
            target_values.push_back(std::to_string(*parsed_start));
            target_values.push_back(std::to_string(scope_end));
        }
        targets_sql.push_back(')');

        ListingRankScopeBatchInputs result;
        result.regions.resize(dirty_scopes.size());
        result.functions.resize(dirty_scopes.size());
        result.symbols.resize(dirty_scopes.size());
        std::size_t grouped_row_count{};
        const auto append_grouped_rows = [&](auto& rows, auto&& select_scope) -> core::Result<bool> {
            const auto remaining = maximum_grouped_rows_per_page - grouped_row_count;
            const auto query_limit = remaining + 1U;
            std::string sql{targets_sql};
            sql.append(select_scope(query_limit));
            auto selected = connection_->query_text_rows(sql, target_values);
            if (!selected)
                return std::unexpected(selected.error());
            if (selected->size() > remaining)
                return false;
            grouped_row_count += selected->size();
            for (auto& row : *selected) {
                if (row.empty())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "Listing rank batch query omitted its scope index"));
                const auto selected_index = parse_decimal(row[0]);
                if (!selected_index || *selected_index >= dirty_scopes.size())
                    return std::unexpected(!selected_index ? selected_index.error() : core::Error::make(
                        core::DiagnosticCode::projection_failure, "Listing rank batch query returned an invalid scope index"));
                row.erase(row.begin());
                rows[static_cast<std::size_t>(*selected_index)].push_back(std::move(row));
            }
            return true;
        };

        const auto regions = append_grouped_rows(
            result.regions, [](std::size_t limit) {
                return "SELECT CAST(t.target_index AS TEXT),CAST(r.start_address AS TEXT),CAST(r.end_address AS TEXT),"
                       "CAST(r.executable AS TEXT) FROM targets t JOIN memory_regions r ON r.space=t.space "
                       "AND r.start_address<=t.scope_end "
                       "AND r.end_address>=t.scope_start ORDER BY CAST(t.target_index AS INTEGER),r.start_address,r.entity_id LIMIT " +
                       std::to_string(limit) + ";";
            });
        if (!regions)
            return std::unexpected(regions.error());
        if (!*regions)
            return std::optional<ListingRankScopeBatchInputs>{};

        const auto functions = append_grouped_rows(
            result.functions, [](std::size_t limit) {
                return "SELECT CAST(t.target_index AS TEXT),CAST(f.entry_address AS TEXT),CAST(COUNT(*) AS TEXT),"
                       "CAST(SUM(CASE WHEN n.external=1 THEN 1 ELSE 0 END) AS TEXT) "
                       "FROM targets t JOIN functions f ON f.space=t.space "
                       "JOIN function_current_by_name n ON n.entity_id=f.entity_id "
                       "AND f.entry_address>=t.scope_start AND f.entry_address<=t.scope_end "
                       "GROUP BY t.target_index,f.entry_address "
                       "ORDER BY CAST(t.target_index AS INTEGER),f.entry_address LIMIT " +
                       std::to_string(limit) + ";";
            });
        if (!functions)
            return std::unexpected(functions.error());
        if (!*functions)
            return std::optional<ListingRankScopeBatchInputs>{};

        const auto symbols = append_grouped_rows(
            result.symbols, [](std::size_t limit) {
                return "SELECT CAST(t.target_index AS TEXT),CAST(s.address AS TEXT),CAST(COUNT(*) AS TEXT),"
                       "CAST(SUM(CASE WHEN s.kind='external' AND s.source='import' THEN 1 ELSE 0 END) AS TEXT) "
                       "FROM targets t JOIN symbols s ON s.space=t.space "
                       "AND s.address>=t.scope_start AND s.address<=t.scope_end "
                       "GROUP BY t.target_index,s.address "
                       "ORDER BY CAST(t.target_index AS INTEGER),s.address LIMIT " +
                       std::to_string(limit) + ";";
            });
        if (!symbols)
            return std::unexpected(symbols.error());
        if (!*symbols)
            return std::optional<ListingRankScopeBatchInputs>{};
        return std::optional<ListingRankScopeBatchInputs>{std::move(result)};
    }

    /// Reserves the measured, bounded page cache for the whole import rather than clearing it per event batch.
    /// Caller owns writer_mutex_ or is still constructing this store.
    [[nodiscard]] core::Result<void> begin_bulk_projection_build_locked() {
        if (migration_projection_cache_.active && migration_secondary_indexes_deferred_)
            return {};
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite projection store is not open"));
        if (!database_location_.in_memory && connection_options_.journal_mode == SqliteJournalMode::wal) {
            // Use rollback journaling only while the bulk import has no interactive readers. Runtime WAL is restored
            // after finalization so pinned Listing/search readers cannot block subsequent user bookmark writes.
            const auto journal_mode = connection_->query_text_rows("PRAGMA journal_mode=DELETE;");
            if (!journal_mode)
                return std::unexpected(journal_mode.error());
            if (journal_mode->size() != 1U || journal_mode->front().size() != 1U ||
                journal_mode->front().front() != "delete")
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "SQLite could not select DELETE journaling for the isolated bulk projection build"));
        }
        // Queue tables are transient work lists, but their old schema allowed duplicate keys. Canonical imports
        // produce many repeated scope/block invalidations (one per function or symbol); compact each queue once and
        // make subsequent INSERT OR IGNORE operations genuinely idempotent before the large event stream begins.
        constexpr std::string_view listing_rank_queue_indexes{
            "DELETE FROM listing_rank_dirty_scopes WHERE rowid NOT IN (SELECT MIN(rowid) FROM listing_rank_dirty_scopes "
            "GROUP BY project_id,space,scope_start);"
            "DELETE FROM listing_rank_dirty_blocks WHERE rowid NOT IN (SELECT MIN(rowid) FROM listing_rank_dirty_blocks "
            "GROUP BY project_id,space,block_index);"
            "DELETE FROM listing_rank_dirty_superblocks WHERE rowid NOT IN (SELECT MIN(rowid) FROM "
            "listing_rank_dirty_superblocks GROUP BY project_id,space,superblock_index);"
            "DELETE FROM listing_rank_dirty_megablocks WHERE rowid NOT IN (SELECT MIN(rowid) FROM "
            "listing_rank_dirty_megablocks GROUP BY project_id,space,megablock_index);"
            "DELETE FROM listing_rank_dirty_gigablocks WHERE rowid NOT IN (SELECT MIN(rowid) FROM "
            "listing_rank_dirty_gigablocks GROUP BY project_id,space,gigablock_index);"
            "CREATE UNIQUE INDEX IF NOT EXISTS listing_rank_dirty_scopes_identity ON "
            "listing_rank_dirty_scopes(project_id,space,scope_start);"
            "CREATE UNIQUE INDEX IF NOT EXISTS listing_rank_dirty_blocks_identity ON "
            "listing_rank_dirty_blocks(project_id,space,block_index);"
            "CREATE UNIQUE INDEX IF NOT EXISTS listing_rank_dirty_superblocks_identity ON "
            "listing_rank_dirty_superblocks(project_id,space,superblock_index);"
            "CREATE UNIQUE INDEX IF NOT EXISTS listing_rank_dirty_megablocks_identity ON "
            "listing_rank_dirty_megablocks(project_id,space,megablock_index);"
            "CREATE UNIQUE INDEX IF NOT EXISTS listing_rank_dirty_gigablocks_identity ON "
            "listing_rank_dirty_gigablocks(project_id,space,gigablock_index);"};
        if (const auto indexed = connection_->execute(listing_rank_queue_indexes); !indexed)
            return std::unexpected(indexed.error());
        // Decide once per bulk-build cycle while the event-history kind index is still online. Do not query
        // applied_events here: it has no event-type index and even an existence check could scan the whole history.
        migration_listing_flow_replacement_safe_.reset();
        if (!migration_projection_cache_.active) {
            const auto settings = connection_->pragma_settings();
            if (!settings)
                return std::unexpected(settings.error());
            migration_projection_cache_.connection = connection_.get();
            migration_projection_cache_.previous_cache_setting = settings->cache_size;
            migration_projection_cache_.previous_synchronous_setting = settings->synchronous;
            migration_projection_cache_.active = true;
            const auto target_cache_setting = -static_cast<std::int64_t>(detail::migration_projection_cache_kib);
            if (settings->cache_size != target_cache_setting) {
                const auto configured = connection_->execute("PRAGMA cache_size=-" +
                    std::to_string(detail::migration_projection_cache_kib) + ";");
                if (!configured) {
                    const auto original_error = configured.error();
                    static_cast<void>(migration_projection_cache_.restore());
                    return std::unexpected(original_error);
                }
            }
            if (settings->synchronous != 0) {
                const auto configured = connection_->execute("PRAGMA synchronous=OFF;");
                if (!configured) {
                    const auto original_error = configured.error();
                    static_cast<void>(migration_projection_cache_.restore());
                    return std::unexpected(original_error);
                }
            }
        }

        const std::vector<std::string> project_values{project_->value()};
        const auto prior_legacy_listing_snapshots = connection_->scalar_u64(
            "SELECT EXISTS(SELECT 1 FROM event_history INDEXED BY event_history_kind_recent "
            "WHERE project_id=? AND event_type='ListingStateChanged');",
            project_values);
        if (!prior_legacy_listing_snapshots) {
            const auto original_error = prior_legacy_listing_snapshots.error();
            static_cast<void>(migration_projection_cache_.restore());
            return std::unexpected(original_error);
        }
        migration_listing_flow_replacement_safe_ = *prior_legacy_listing_snapshots == 0U;

        if (!migration_secondary_indexes_deferred_) {
            telemetry::Span span{"storage.sqlite_projection.migration_secondary_indexes_deferred",
                                 telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
            const auto started = std::chrono::steady_clock::now();
            if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun) {
                static_cast<void>(migration_projection_cache_.restore());
                span.fail(begun.error(), "begin_defer_secondary_indexes");
                return std::unexpected(begun.error());
            }
            const auto dropped = connection_->execute(
                "DROP INDEX IF EXISTS event_history_recent;"
                "DROP INDEX IF EXISTS event_history_kind_recent;"
                "DROP INDEX IF EXISTS event_history_source_recent;"
                "DROP INDEX IF EXISTS event_history_target_recent;"
                "DROP INDEX IF EXISTS event_history_operation_recent;"
                "DROP INDEX IF EXISTS references_projection_source_key;"
                "DROP INDEX IF EXISTS references_projection_target_key;"
                "DROP INDEX IF EXISTS references_projection_source_flow_key;"
                "DROP INDEX IF EXISTS references_projection_target_flow_key;"
                "DROP INDEX IF EXISTS references_projection_identity;"
                "DROP INDEX IF EXISTS references_projection_owner;"
                "DROP INDEX IF EXISTS functions_by_name;"
                "DROP INDEX IF EXISTS functions_by_space_entry;"
                "DROP INDEX IF EXISTS symbols_by_classification;"
                "DROP INDEX IF EXISTS symbols_by_name_namespace;"
                "DROP INDEX IF EXISTS symbols_by_namespace_name;"
                "DROP INDEX IF EXISTS project_namespaces_by_search_path;"
                "DROP INDEX IF EXISTS project_namespaces_by_leaf_name;"
                "DROP INDEX IF EXISTS symbols_by_scope_address;"
                "DROP INDEX IF EXISTS symbols_by_address;"
                "DROP INDEX IF EXISTS regions_by_address;"
                "DROP INDEX IF EXISTS data_objects_by_range;"
                "DROP INDEX IF EXISTS data_objects_selected_by_start;"
                "DROP INDEX IF EXISTS data_objects_by_provenance_entity;"
                "DROP INDEX IF EXISTS data_objects_by_string_identity;"
                "DROP INDEX IF EXISTS data_type_search_by_unqualified_name;"
                "DROP INDEX IF EXISTS data_type_search_by_category;"
                "DROP INDEX IF EXISTS data_type_search_by_field_type;"
                "DROP INDEX IF EXISTS data_type_search_page_by_recent;"
                "DROP INDEX IF EXISTS generated_source_files_by_path;"
                "DROP INDEX IF EXISTS function_current_by_namespace_name;"
                "DROP INDEX IF EXISTS function_current_by_external;"
                "DROP INDEX IF EXISTS function_current_by_undefined;"
                // Do not perform one dirty-scope B-tree lookup per imported function and symbol. Finalization
                // derives the distinct affected scopes with set-based scans, then restores these runtime triggers.
                "DROP TRIGGER IF EXISTS listing_rank_function_insert;"
                "DROP TRIGGER IF EXISTS listing_rank_symbol_insert;"
                // The exact type/field category counters are updated once after bulk projection, not once per row.
                "DROP TRIGGER IF EXISTS data_type_search_page_count_insert;"
                "DROP TRIGGER IF EXISTS data_type_search_page_count_delete;");
            if (!dropped) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                static_cast<void>(migration_projection_cache_.restore());
                span.fail(dropped.error(), "drop_deferred_secondary_indexes");
                return std::unexpected(dropped.error());
            }
            const auto invalidate_type_search_page_state = connection_->execute_cached(
                "INSERT INTO data_type_search_page_state(project_id,version) VALUES(?,1) "
                "ON CONFLICT(project_id) DO UPDATE SET version=excluded.version;",
                project_values);
            if (!invalidate_type_search_page_state) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                static_cast<void>(migration_projection_cache_.restore());
                span.fail(invalidate_type_search_page_state.error(), "invalidate_type_search_page_state");
                return std::unexpected(invalidate_type_search_page_state.error());
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                static_cast<void>(migration_projection_cache_.restore());
                span.fail(committed.error(), "commit_deferred_secondary_index_drop");
                return std::unexpected(committed.error());
            }
            migration_secondary_indexes_deferred_ = true;
            const auto elapsed_ms = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - started).count();
            span.attribute("recode.storage.sqlite.secondary_index.count", migration_deferred_secondary_index_count);
            span.attribute("recode.storage.sqlite.secondary_index.elapsed_ms", elapsed_ms);
            span.result("deferred");
        }
        return {};
    }

    /// Restores runtime cache and journal settings after the bounded bulk build has finished or aborted.
    /// Caller owns writer_mutex_ or is still constructing this store.
    [[nodiscard]] core::Result<void> finish_bulk_projection_build_locked(bool restore_runtime_journal_mode = false) {
        const bool restore_runtime_wal =
            restore_runtime_journal_mode && !database_location_.in_memory &&
            connection_options_.journal_mode == SqliteJournalMode::wal;
        if (!migration_projection_cache_.active && !migration_secondary_indexes_deferred_ &&
            !migration_listing_rank_deferred_ && !restore_runtime_wal)
            return {};
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite projection store is not open"));
        if (migration_secondary_indexes_deferred_) {
            telemetry::Span span{"storage.sqlite_projection.migration_secondary_indexes_rebuild",
                                 telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
            const auto started = std::chrono::steady_clock::now();
            if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun) {
                span.fail(begun.error(), "begin_secondary_index_rebuild");
                return std::unexpected(begun.error());
            }
            auto restored_indexes = std::string{
                "CREATE INDEX IF NOT EXISTS event_history_recent ON event_history(project_id,sequence_key DESC);"
                "CREATE INDEX IF NOT EXISTS event_history_idempotency ON event_history(project_id,idempotency_key,sequence_key) "
                "WHERE idempotency_key<>'';"
                "CREATE INDEX IF NOT EXISTS event_history_kind_recent ON event_history(project_id,event_type,sequence_key DESC);"
                "CREATE INDEX IF NOT EXISTS event_history_source_recent ON event_history(project_id,source_service,sequence_key DESC);"
                "CREATE INDEX IF NOT EXISTS event_history_target_recent ON event_history(project_id,aggregate_kind,aggregate_id,sequence_key DESC);"
                "CREATE INDEX IF NOT EXISTS event_history_operation_recent ON event_history(project_id,operation_id,sequence_key DESC);"
                "CREATE INDEX IF NOT EXISTS references_projection_source_key ON "
                "references_projection(source_space_id,source_address_key,order_sequence,order_index,entity_id,kind);"
                "CREATE INDEX IF NOT EXISTS references_projection_target_key ON "
                "references_projection(target_space_id,target_address_key,order_sequence,order_index,entity_id,kind);"
                "CREATE UNIQUE INDEX IF NOT EXISTS references_projection_identity ON references_projection(set_id,entity_id);"
                "CREATE INDEX IF NOT EXISTS references_projection_owner ON "
                "references_projection(producer_id,resource_scope,set_id);"
                "CREATE INDEX IF NOT EXISTS functions_by_name ON functions(name,entity_id);"
                "CREATE INDEX IF NOT EXISTS functions_by_space_entry ON functions(space,entry_address);"
                "CREATE INDEX IF NOT EXISTS symbols_by_classification ON symbols(kind,source,entity_id);"
                "CREATE INDEX IF NOT EXISTS symbols_by_name_namespace ON symbols(name,namespace,entity_id);"
                "CREATE UNIQUE INDEX IF NOT EXISTS generated_source_files_by_path ON "
                "generated_source_files(project_id,relative_path);"
                "CREATE INDEX IF NOT EXISTS symbols_by_namespace_name ON symbols(namespace_id,name,entity_id) "
                "WHERE namespace_id<>'';"
                "CREATE INDEX IF NOT EXISTS symbols_by_current_name ON symbols(name,namespace_id,entity_id);"
                "CREATE INDEX IF NOT EXISTS symbols_by_scope_address ON symbols(namespace,space,address,entity_id);"
                "CREATE INDEX IF NOT EXISTS symbols_by_address ON symbols(space,address,entity_id);"
                "CREATE INDEX IF NOT EXISTS symbols_by_kind_address ON symbols(space,kind,address,entity_id);"
                "CREATE INDEX IF NOT EXISTS regions_by_address ON memory_regions(space,start_address,end_address);"
                "CREATE INDEX IF NOT EXISTS data_objects_by_range ON "
                "data_objects(space,start_key,end_key,selection,entity_id);"
                "CREATE INDEX IF NOT EXISTS data_objects_selected_by_start ON "
                "data_objects(space,start_key DESC,end_key DESC,entity_id) WHERE selection=1;"
                "CREATE INDEX IF NOT EXISTS data_objects_by_provenance_entity ON data_objects(provenance,entity_id);"
                "CREATE INDEX IF NOT EXISTS data_objects_by_string_identity ON data_objects(entity_id) "
                "WHERE string_value=1;"
                "CREATE INDEX IF NOT EXISTS data_type_search_by_category ON "
                "data_type_search_documents(project_id,category);"
                "CREATE INDEX IF NOT EXISTS data_type_search_by_unqualified_name ON "
                "data_type_search_documents(project_id,name,type_id) WHERE category<>'field';"
                "CREATE INDEX IF NOT EXISTS data_type_search_by_namespace_id ON "
                "data_type_search_documents(project_id,namespace_id,name,type_id) WHERE category<>'field';"
                "CREATE INDEX IF NOT EXISTS data_type_search_by_name_prefix ON "
                "data_type_search_documents(project_id,name COLLATE NOCASE,category,type_id);"
                "CREATE INDEX IF NOT EXISTS data_type_search_by_namespace_prefix ON "
                "data_type_search_documents(project_id,namespace COLLATE NOCASE,name,type_id) WHERE category<>'field';"
                "CREATE INDEX IF NOT EXISTS data_type_search_by_field_type ON "
                "data_type_search_documents(project_id,field_type_id) WHERE category='field';"
                "CREATE INDEX IF NOT EXISTS function_current_by_namespace_name ON function_current_by_name(project_id,"
                "namespace_id,name,external,entity_id);"
                "CREATE INDEX IF NOT EXISTS function_current_by_external ON function_current_by_name(project_id,external,"
                "entity_id);"
                "CREATE INDEX IF NOT EXISTS function_current_by_undefined ON function_current_by_name(project_id,is_undefined,"
                "external,entity_id);"
                "CREATE INDEX IF NOT EXISTS project_namespaces_by_search_path ON "
                "project_namespaces(project_id,current_path COLLATE NOCASE,namespace_id);"
                "CREATE INDEX IF NOT EXISTS project_namespaces_by_leaf_name ON "
                "project_namespaces(project_id,leaf_name COLLATE NOCASE,namespace_id);"};
            restored_indexes += control_flow_reference_index_statements();
            const auto restored = connection_->execute(restored_indexes);
            if (!restored) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(restored.error(), "create_secondary_indexes");
                return std::unexpected(restored.error());
            }
            const std::vector<std::string> project_values{project_->value()};
            const auto dropped_type_search_accelerators = connection_->execute(
                "DROP TRIGGER IF EXISTS data_type_search_page_count_insert;"
                "DROP TRIGGER IF EXISTS data_type_search_page_count_delete;"
                "DROP INDEX IF EXISTS data_type_search_page_by_recent;");
            if (!dropped_type_search_accelerators) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(dropped_type_search_accelerators.error(), "drop_type_search_page_accelerators");
                return std::unexpected(dropped_type_search_accelerators.error());
            }
            const auto cleared_type_search_pages = connection_->execute_cached(
                "DELETE FROM data_type_search_page_documents WHERE project_id=?;", project_values);
            if (!cleared_type_search_pages) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(cleared_type_search_pages.error(), "clear_type_search_page_documents");
                return std::unexpected(cleared_type_search_pages.error());
            }
            const auto rebuilt_type_search_pages = connection_->execute_cached(
                "INSERT INTO data_type_search_page_documents(project_id,type_id,result_id,category,created_key) "
                "SELECT d.project_id,d.type_id,d.result_id,d.category,current.created_key "
                "FROM data_type_search_documents d JOIN current_entity_events current ON "
                "current.project_id=d.project_id AND current.aggregate_kind='type' AND "
                "current.entity_id=d.type_id AND current.event_id=d.event_id WHERE d.project_id=?;",
                project_values);
            if (!rebuilt_type_search_pages) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(rebuilt_type_search_pages.error(), "rebuild_type_search_page_documents");
                return std::unexpected(rebuilt_type_search_pages.error());
            }
            const auto type_search_page_count = connection_->scalar_u64("SELECT changes();");
            if (!type_search_page_count) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(type_search_page_count.error(), "read_type_search_page_count");
                return std::unexpected(type_search_page_count.error());
            }
            const auto restored_type_search_page_index = connection_->execute(
                "CREATE INDEX IF NOT EXISTS data_type_search_page_by_recent ON "
                "data_type_search_page_documents(project_id,category,created_key DESC,result_id ASC);");
            if (!restored_type_search_page_index) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(restored_type_search_page_index.error(), "create_type_search_page_index");
                return std::unexpected(restored_type_search_page_index.error());
            }
            const auto cleared_type_search_counts = connection_->execute_cached(
                "DELETE FROM data_type_search_category_counts WHERE project_id=?;", project_values);
            if (!cleared_type_search_counts) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(cleared_type_search_counts.error(), "clear_type_search_category_counts");
                return std::unexpected(cleared_type_search_counts.error());
            }
            const auto rebuilt_type_search_counts = connection_->execute_cached(
                "INSERT INTO data_type_search_category_counts(project_id,category,document_count) "
                "SELECT project_id,category,COUNT(*) FROM data_type_search_page_documents WHERE project_id=? "
                "GROUP BY project_id,category;",
                project_values);
            if (!rebuilt_type_search_counts) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(rebuilt_type_search_counts.error(), "rebuild_type_search_category_counts");
                return std::unexpected(rebuilt_type_search_counts.error());
            }
            const auto restored_type_search_count_triggers = connection_->execute(
                "CREATE TRIGGER IF NOT EXISTS data_type_search_page_count_insert "
                "AFTER INSERT ON data_type_search_page_documents BEGIN "
                "INSERT INTO data_type_search_category_counts(project_id,category,document_count) "
                "VALUES(NEW.project_id,NEW.category,1) ON CONFLICT(project_id,category) DO UPDATE SET "
                "document_count=document_count+1; END;"
                "CREATE TRIGGER IF NOT EXISTS data_type_search_page_count_delete "
                "AFTER DELETE ON data_type_search_page_documents BEGIN "
                "UPDATE data_type_search_category_counts SET document_count=document_count-1 "
                "WHERE project_id=OLD.project_id AND category=OLD.category AND document_count>0; END;");
            if (!restored_type_search_count_triggers) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(restored_type_search_count_triggers.error(), "restore_type_search_count_triggers");
                return std::unexpected(restored_type_search_count_triggers.error());
            }
            const auto current_type_search_page_state = connection_->execute_cached(
                "INSERT INTO data_type_search_page_state(project_id,version) VALUES(?,2) "
                "ON CONFLICT(project_id) DO UPDATE SET version=excluded.version;",
                project_values);
            if (!current_type_search_page_state) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(current_type_search_page_state.error(), "update_type_search_page_state");
                return std::unexpected(current_type_search_page_state.error());
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(committed.error(), "commit_secondary_index_rebuild");
                return std::unexpected(committed.error());
            }
            migration_secondary_indexes_deferred_ = false;
            const auto elapsed_ms = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - started).count();
            span.attribute("recode.storage.sqlite.secondary_index.count", migration_deferred_secondary_index_count);
            span.attribute("recode.storage.sqlite.secondary_index.elapsed_ms", elapsed_ms);
            span.attribute("recode.storage.sqlite.type_search.page_document_count",
                           static_cast<std::int64_t>(*type_search_page_count));
            span.result("rebuilt");
            telemetry::log_required(
                telemetry::Severity::info, "storage", "Deferred migration secondary indexes rebuilt",
                std::array{telemetry::Field{"recode.storage.sqlite.secondary_index.count",
                                            migration_deferred_secondary_index_count},
                           telemetry::Field{"recode.storage.sqlite.secondary_index.elapsed_ms", elapsed_ms}});
        }
        if (migration_listing_rank_deferred_) {
            telemetry::Span span{"storage.sqlite_projection.migration_listing_rank_rebuild",
                                 telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
            const auto started = std::chrono::steady_clock::now();
            constexpr std::string_view rank_insert_triggers{
                "CREATE TRIGGER IF NOT EXISTS listing_rank_function_insert AFTER INSERT ON functions BEGIN "
                "INSERT OR IGNORE INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
                "SELECT project_id,NEW.space,CAST((NEW.entry_address/16384)*16384 AS TEXT),"
                "printf('%020d',(NEW.entry_address/16384)*16384) FROM project_metadata; END;"
                "CREATE TRIGGER IF NOT EXISTS listing_rank_symbol_insert AFTER INSERT ON symbols "
                "WHEN NEW.address IS NOT NULL BEGIN "
                "INSERT OR IGNORE INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
                "SELECT project_id,NEW.space,CAST((NEW.address/16384)*16384 AS TEXT),"
                "printf('%020d',(NEW.address/16384)*16384) FROM project_metadata; END;"};
            const auto restore_rank_insert_triggers = [&]() -> core::Result<void> {
                return connection_->execute(rank_insert_triggers);
            };
            const auto fail_rank_rebuild = [&](const core::Error& error, std::string_view stage)
                -> core::Result<void> {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                const auto restored = restore_rank_insert_triggers();
                if (!restored)
                    telemetry::log_required(
                        telemetry::Severity::warning, "storage",
                        "Unable to restore Listing rank insert triggers after migration finalization failed",
                        std::array{telemetry::Field{"recode.error.message", restored.error().message}});
                span.fail(error, stage);
                return std::unexpected(error);
            };
            if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun) {
                const auto restored = restore_rank_insert_triggers();
                if (!restored)
                    telemetry::log_required(
                        telemetry::Severity::warning, "storage",
                        "Unable to restore Listing rank insert triggers after migration finalization could not start",
                        std::array{telemetry::Field{"recode.error.message", restored.error().message}});
                span.fail(begun.error(), "begin_listing_rank_rebuild");
                return std::unexpected(begun.error());
            }
            const std::vector<std::string> values{project_->value()};
            const auto backfilled_functions = connection_->execute_cached(
                "INSERT OR IGNORE INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
                "SELECT ?,space,CAST((entry_address/16384)*16384 AS TEXT),"
                "printf('%020d',(entry_address/16384)*16384) FROM functions "
                "GROUP BY space,(entry_address/16384);",
                values);
            if (!backfilled_functions)
                return fail_rank_rebuild(backfilled_functions.error(), "backfill_function_rank_scopes");
            const auto backfilled_symbols = connection_->execute_cached(
                "INSERT OR IGNORE INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
                "SELECT ?,space,CAST((address/16384)*16384 AS TEXT),printf('%020d',(address/16384)*16384) "
                "FROM symbols WHERE address IS NOT NULL GROUP BY space,(address/16384);",
                values);
            if (!backfilled_symbols)
                return fail_rank_rebuild(backfilled_symbols.error(), "backfill_symbol_rank_scopes");
            if (const auto restored = restore_rank_insert_triggers(); !restored)
                return fail_rank_rebuild(restored.error(), "restore_rank_insert_triggers");
            const auto dirty_scope_count = connection_->scalar_u64(
                "SELECT COUNT(*) FROM listing_rank_dirty_scopes WHERE project_id=?;", values);
            if (!dirty_scope_count)
                return fail_rank_rebuild(dirty_scope_count.error(), "count_dirty_listing_scopes");
            if (const auto rebuilt = rebuild_dirty_listing_scope_row_counts(); !rebuilt) {
                return fail_rank_rebuild(rebuilt.error(), "rebuild_dirty_listing_scopes");
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                return fail_rank_rebuild(committed.error(), "commit_listing_rank_rebuild");
            }
            migration_listing_rank_deferred_ = false;
            const auto elapsed_ms = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - started).count();
            span.attribute("recode.storage.sqlite.listing_rank.rebuilt_scope_count",
                           static_cast<std::int64_t>(std::min<std::uint64_t>(
                               *dirty_scope_count, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            span.attribute("recode.storage.sqlite.listing_rank.elapsed_ms", elapsed_ms);
            span.result("completed");
            telemetry::log_required(
                telemetry::Severity::info, "storage", "Deferred migration Listing ranks rebuilt",
                std::array{telemetry::Field{"recode.storage.sqlite.listing_rank.rebuilt_scope_count",
                                            static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                *dirty_scope_count,
                                            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                           telemetry::Field{"recode.storage.sqlite.listing_rank.elapsed_ms", elapsed_ms}});
        }
        if (migration_symbol_search_fts_dirty_ || migration_event_history_fts_dirty_ ||
            migration_bookmark_search_fts_dirty_) {
            telemetry::Span span{"storage.sqlite_projection.migration_search_indexes_rebuild",
                                 telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
            const auto started = std::chrono::steady_clock::now();
            if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun) {
                span.fail(begun.error(), "begin_search_index_rebuild");
                return std::unexpected(begun.error());
            }
            std::uint64_t event_search_rows{};
            std::uint64_t symbol_search_rows{};
            std::uint64_t bookmark_search_rows{};
            if (migration_event_history_fts_dirty_) {
                if (const auto cleared = connection_->execute("DELETE FROM event_history_fts_v2;"); !cleared) {
                    static_cast<void>(connection_->execute("ROLLBACK;"));
                    span.fail(cleared.error(), "clear_event_history_search_index");
                    return std::unexpected(cleared.error());
                }
                if (const auto cleared = connection_->execute("DELETE FROM event_history_fts_v2_keys;"); !cleared) {
                    static_cast<void>(connection_->execute("ROLLBACK;"));
                    span.fail(cleared.error(), "clear_event_history_search_keys");
                    return std::unexpected(cleared.error());
                }
                const std::vector<SqliteParameter> no_parameters;
                const auto keyed = connection_->execute_cached(
                    "INSERT OR IGNORE INTO event_history_fts_v2_keys(project_id,event_id) "
                    "SELECT project_id,event_id FROM event_history;",
                    no_parameters);
                if (!keyed) {
                    static_cast<void>(connection_->execute("ROLLBACK;"));
                    span.fail(keyed.error(), "rebuild_event_history_search_keys");
                    return std::unexpected(keyed.error());
                }
                const auto indexed = connection_->execute_cached(
                    "INSERT INTO event_history_fts_v2(project_id,event_id,search_text) "
                    "SELECT project_id,event_id,search_text FROM event_history;",
                    no_parameters);
                if (!indexed) {
                    static_cast<void>(connection_->execute("ROLLBACK;"));
                    span.fail(indexed.error(), "rebuild_event_history_search_index");
                    return std::unexpected(indexed.error());
                }
                event_search_rows = static_cast<std::uint64_t>(*indexed);
            }
            if (migration_symbol_search_fts_dirty_) {
                if (const auto cleared = connection_->execute("DELETE FROM symbol_search_fts;"); !cleared) {
                    static_cast<void>(connection_->execute("ROLLBACK;"));
                    span.fail(cleared.error(), "clear_symbol_search_index");
                    return std::unexpected(cleared.error());
                }
                const std::vector<SqliteParameter> no_parameters;
                const auto indexed = connection_->execute_cached(
                    "INSERT INTO symbol_search_fts(rowid,name,global_text) "
                    "SELECT rowid,name,global_search_text FROM symbols;",
                    no_parameters);
                if (!indexed) {
                    static_cast<void>(connection_->execute("ROLLBACK;"));
                    span.fail(indexed.error(), "rebuild_symbol_search_index");
                    return std::unexpected(indexed.error());
                }
                symbol_search_rows = static_cast<std::uint64_t>(*indexed);
            }
            if (migration_bookmark_search_fts_dirty_) {
                if (const auto cleared = connection_->execute("DELETE FROM listing_bookmark_search_fts;"); !cleared) {
                    static_cast<void>(connection_->execute("ROLLBACK;"));
                    span.fail(cleared.error(), "clear_bookmark_search_index");
                    return std::unexpected(cleared.error());
                }
                const std::vector<SqliteParameter> no_parameters;
                const auto indexed = connection_->execute_cached(
                    "INSERT INTO listing_bookmark_search_fts(rowid,project_id,bookmark_id,search_text) "
                    "SELECT rowid,project_id,bookmark_id,search_text FROM listing_bookmarks;",
                    no_parameters);
                if (!indexed) {
                    static_cast<void>(connection_->execute("ROLLBACK;"));
                    span.fail(indexed.error(), "rebuild_bookmark_search_index");
                    return std::unexpected(indexed.error());
                }
                bookmark_search_rows = static_cast<std::uint64_t>(*indexed);
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                span.fail(committed.error(), "commit_search_index_rebuild");
                return std::unexpected(committed.error());
            }
            migration_symbol_search_fts_dirty_ = false;
            migration_event_history_fts_dirty_ = false;
            migration_bookmark_search_fts_dirty_ = false;
            span.attribute("recode.storage.sqlite.event_history_search.rebuilt_row_count",
                           static_cast<std::int64_t>(event_search_rows));
            span.attribute("recode.storage.sqlite.symbol_search.rebuilt_row_count",
                           static_cast<std::int64_t>(symbol_search_rows));
            span.attribute("recode.storage.sqlite.bookmark_search.rebuilt_row_count",
                           static_cast<std::int64_t>(bookmark_search_rows));
            const auto elapsed_ms = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - started).count();
            span.attribute("recode.storage.sqlite.search_indexes.elapsed_ms", elapsed_ms);
            span.result("rebuilt");
            telemetry::log_required(
                telemetry::Severity::info, "storage", "Deferred migration search indexes rebuilt",
                std::array{telemetry::Field{"recode.storage.sqlite.event_history_search.rebuilt_row_count",
                                            static_cast<std::int64_t>(event_search_rows)},
                           telemetry::Field{"recode.storage.sqlite.symbol_search.rebuilt_row_count",
                                            static_cast<std::int64_t>(symbol_search_rows)},
                           telemetry::Field{"recode.storage.sqlite.bookmark_search.rebuilt_row_count",
                                            static_cast<std::int64_t>(bookmark_search_rows)},
                           telemetry::Field{"recode.storage.sqlite.search_indexes.elapsed_ms", elapsed_ms}});
        }
        if (const auto restored = migration_projection_cache_.restore(); !restored)
            return restored;
        if (restore_runtime_wal) {
            const auto journal_mode = connection_->query_text_rows("PRAGMA journal_mode=WAL;");
            if (!journal_mode)
                return std::unexpected(journal_mode.error());
            if (journal_mode->size() != 1U || journal_mode->front().size() != 1U ||
                journal_mode->front().front() != "wal")
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "SQLite could not restore WAL journaling after the bulk projection build"));
        }
        explicit_bulk_projection_build_ = false;
        return {};
    }

    /// Maximum number of IDs retained while coalescing FTS5 updates inside one SQLite transaction.
    static constexpr std::size_t search_index_batch_size = 400U;
    /// Query-side B-trees deferred during migration and rebuilt before the project is made ready.
    static constexpr std::int64_t migration_deferred_secondary_index_count{30};
    /// Maximum source-payload bytes represented by one deferred event-history working set.
    static constexpr std::uint64_t event_history_buffer_payload_limit = 8U * 1024U * 1024U;

    /// Bounded staging rows used to replace per-event applied/history/key writes with set-oriented SQL.
    struct DeferredEventHistoryWrites final {
        std::vector<SqliteParameter> applied_rows;
        std::vector<SqliteParameter> history_rows;
        std::vector<std::string> event_ids;
        std::uint64_t payload_bytes{};
    };

    /// Persists the buffered canonical event-history rows and adds FTS postings only for newly indexed event IDs.
    [[nodiscard]] core::Result<void> flush_event_history_writes(
        DeferredEventHistoryWrites& writes, std::vector<std::string>& pending_event_history_fts_ids,
        std::size_t search_batch_limit) {
        if (writes.event_ids.empty())
            return {};
        if (!connection_ || !project_ || writes.applied_rows.size() != writes.event_ids.size() * 3U ||
            writes.history_rows.size() != writes.event_ids.size() * 19U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Deferred event-history write batch has an invalid shape"));

        const auto variable_limit = std::max<std::size_t>(1U, connection_->variable_limit());
        const auto make_rows_sql = [](std::string_view prefix, std::size_t count, std::size_t columns,
                                      std::string_view suffix) {
            std::string sql{prefix};
            sql.reserve(prefix.size() + count * (columns * 2U + 3U) + suffix.size());
            for (std::size_t row{}; row < count; ++row) {
                if (row != 0U)
                    sql.push_back(',');
                sql.push_back('(');
                for (std::size_t column{}; column < columns; ++column) {
                    if (column != 0U)
                        sql.push_back(',');
                    sql.push_back('?');
                }
                sql.push_back(')');
            }
            sql.append(suffix);
            return sql;
        };
        const auto execute_rows = [&](std::string_view prefix, std::string_view suffix, std::size_t columns,
                                      const std::vector<SqliteParameter>& values) -> core::Result<void> {
            const auto total_rows = values.size() / columns;
            const auto rows_per_statement = std::max<std::size_t>(1U, variable_limit / columns);
            for (std::size_t first{}; first < total_rows;) {
                const auto count = std::min(rows_per_statement, total_rows - first);
                const auto sql = make_rows_sql(prefix, count, columns, suffix);
                const auto offset = first * columns;
                const auto parameter_count = count * columns;
                if (const auto inserted = connection_->execute_cached(
                        sql, std::span<const SqliteParameter>{values}.subspan(offset, parameter_count));
                    !inserted)
                    return std::unexpected(inserted.error());
                first += count;
            }
            return {};
        };

        if (const auto applied = execute_rows(
                "INSERT OR IGNORE INTO applied_events(event_id,sequence,event_type) VALUES ", ";", 3U,
                writes.applied_rows);
            !applied)
            return applied;
        if (const auto history = execute_rows(
                "INSERT INTO event_history(project_id,event_id,sequence_key,created_key,aggregate_kind,aggregate_id,"
                "event_type,schema_version,correlation_id,causation_id,source_service,idempotency_key,payload_length,"
                "checksum,search_text,title,summary,description,operation_id) VALUES ",
                " ON CONFLICT(project_id,event_id) DO UPDATE SET search_text=excluded.search_text,title=excluded.title,"
                "summary=excluded.summary,description=excluded.description,operation_id=excluded.operation_id;",
                19U, writes.history_rows);
            !history)
            return history;

        if (migration_projection_cache_.active) {
            // The migration writes a fresh canonical event history. Rebuild its disposable trigram index and
            // idempotency keys from that history once after all event batches have committed.
            migration_event_history_fts_dirty_ = true;
            pending_event_history_fts_ids.clear();
            writes.applied_rows.clear();
            writes.history_rows.clear();
            writes.event_ids.clear();
            writes.payload_bytes = 0U;
            return {};
        }

        // event_history_fts_v2_keys is the idempotency guard for the external-content-free FTS table. Query it in
        // bounded indexed chunks, then batch-insert keys and FTS rows without adding duplicate postings on retries.
        std::vector<std::string> unique_event_ids;
        unique_event_ids.reserve(writes.event_ids.size());
        std::unordered_set<std::string> unique_event_id_set;
        unique_event_id_set.reserve(writes.event_ids.size());
        for (const auto& event_id : writes.event_ids)
            if (unique_event_id_set.emplace(event_id).second)
                unique_event_ids.push_back(event_id);
        const auto ids_per_query = std::max<std::size_t>(
            1U, std::min(search_batch_limit, variable_limit > 1U ? variable_limit - 1U : 1U));
        std::unordered_set<std::string> existing_event_ids;
        existing_event_ids.reserve(unique_event_ids.size());
        for (std::size_t first{}; first < unique_event_ids.size();) {
            const auto count = std::min(ids_per_query, unique_event_ids.size() - first);
            std::string sql{
                "SELECT event_id FROM event_history_fts_v2_keys WHERE project_id=? AND event_id IN ("};
            sql += search_index_placeholders(count);
            sql += ");";
            std::vector<std::string> values;
            values.reserve(count + 1U);
            values.push_back(project_->value());
            values.insert(values.end(), unique_event_ids.begin() + static_cast<std::ptrdiff_t>(first),
                          unique_event_ids.begin() + static_cast<std::ptrdiff_t>(first + count));
            const auto existing = connection_->query_text_rows(sql, values);
            if (!existing)
                return std::unexpected(existing.error());
            for (const auto& row : *existing) {
                if (row.size() != 1U)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Event-history FTS key lookup returned an unexpected row shape"));
                existing_event_ids.emplace(row.front());
            }
            first += count;
        }
        std::vector<SqliteParameter> fts_key_rows;
        fts_key_rows.reserve(unique_event_ids.size() * 2U);
        for (const auto& event_id : unique_event_ids) {
            fts_key_rows.emplace_back(project_->value());
            fts_key_rows.emplace_back(event_id);
            if (!existing_event_ids.contains(event_id))
                pending_event_history_fts_ids.push_back(event_id);
        }
        if (const auto keys = execute_rows(
                "INSERT OR IGNORE INTO event_history_fts_v2_keys(project_id,event_id) VALUES ", ";", 2U,
                fts_key_rows);
            !keys)
            return keys;
        if (const auto indexed = flush_event_history_fts(pending_event_history_fts_ids, search_batch_limit); !indexed)
            return indexed;

        writes.applied_rows.clear();
        writes.history_rows.clear();
        writes.event_ids.clear();
        writes.payload_bytes = 0U;
        return {};
    }

    /// Builds the bounded placeholder list used by the two batched trigram indexes.
    [[nodiscard]] static std::string search_index_placeholders(std::size_t count) {
        std::string result;
        result.reserve(count * 2U);
        for (std::size_t index = 0U; index < count; ++index) {
            if (index != 0U)
                result.push_back(',');
            result.push_back('?');
        }
        return result;
    }

    /// Inserts the pending event-history FTS rows from indexed event metadata in one bounded statement.
    [[nodiscard]] core::Result<void> flush_event_history_fts(std::vector<std::string>& event_ids,
                                                             std::size_t search_batch_limit) {
        if (event_ids.empty())
            return {};
        if (migration_projection_cache_.active) {
            migration_event_history_fts_dirty_ = true;
            event_ids.clear();
            return {};
        }
        if (!connection_ || !project_ || event_ids.size() > search_batch_limit)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Event-history search batch exceeds its bounded write limit"));
        std::string sql =
            "INSERT INTO event_history_fts_v2(project_id,event_id,search_text) "
            "SELECT h.project_id,h.event_id,h.search_text FROM event_history h "
            "WHERE h.project_id=? AND h.event_id IN (";
        sql += search_index_placeholders(event_ids.size());
        sql += ");";
        std::vector<std::string> values;
        values.reserve(event_ids.size() + 1U);
        values.push_back(project_->value());
        values.insert(values.end(), event_ids.begin(), event_ids.end());
        const auto indexed = connection_->execute_cached(sql, values);
        if (!indexed)
            return std::unexpected(indexed.error());
        event_ids.clear();
        return {};
    }

    /// Replaces the selected current-symbol FTS rows with bounded set-oriented statements.
    [[nodiscard]] core::Result<void> flush_symbol_search_fts(std::vector<std::string>& entity_ids,
                                                             std::size_t search_batch_limit) {
        if (entity_ids.empty())
            return {};
        if (migration_projection_cache_.active) {
            // Keep the canonical symbol rows authoritative while deferring the expensive trigram postings. One final
            // set-oriented rebuild avoids repeated FTS segment creation across dozens of migration commits.
            migration_symbol_search_fts_dirty_ = true;
            entity_ids.clear();
            return {};
        }
        // A migration transaction may contain a larger, still globally bounded entity family than a search-index
        // statement. Keep the family buffer under the event-frame cap and split SQL writes by SQLite's variable limit.
        if (!connection_ || entity_ids.size() > core::contracts::maximum_event_batch_event_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Symbol search batch exceeds its bounded write limit"));
        const auto ids_per_statement = std::max<std::size_t>(
            1U, std::min(search_batch_limit, connection_->variable_limit()));
        for (std::size_t first{}; first < entity_ids.size();) {
            const auto count = std::min(ids_per_statement, entity_ids.size() - first);
            const auto placeholders = search_index_placeholders(count);
            const std::vector<std::string> values(
                entity_ids.begin() + static_cast<std::ptrdiff_t>(first),
                entity_ids.begin() + static_cast<std::ptrdiff_t>(first + count));
            std::string delete_sql =
                "DELETE FROM symbol_search_fts WHERE rowid IN "
                "(SELECT rowid FROM symbols WHERE entity_id IN (";
            delete_sql += placeholders;
            delete_sql += "));";
            const auto deleted = connection_->execute_cached(delete_sql, values);
            if (!deleted)
                return std::unexpected(deleted.error());
            std::string insert_sql =
                "INSERT INTO symbol_search_fts(rowid,name,global_text) "
                "SELECT rowid,name,global_search_text FROM symbols WHERE entity_id IN (";
            insert_sql += placeholders;
            insert_sql += ");";
            const auto inserted = connection_->execute_cached(insert_sql, values);
            if (!inserted)
                return std::unexpected(inserted.error());
            first += count;
        }
        entity_ids.clear();
        return {};
    }

    /// Reads the durable state of the exact-rank compatibility worker.
    [[nodiscard]] core::Result<ListingRankBackfillProgress> listing_rank_backfill_state() const {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing rank backfill state requires an open database"));
        const std::vector<std::string> values{project_->value()};
        const auto rows = connection_->query_text_rows(
            "SELECT ready,queue_initialized,CAST(completed_scopes AS TEXT),CAST(total_scopes AS TEXT) "
            "FROM listing_rank_backfill_state WHERE project_id=?;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != 1U || rows->front().size() != 4U ||
            (rows->front()[0] != "0" && rows->front()[0] != "1") ||
            (rows->front()[1] != "0" && rows->front()[1] != "1"))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing rank backfill state row is missing or malformed"));
        const auto completed = parse_decimal(rows->front()[2]);
        const auto total = parse_decimal(rows->front()[3]);
        if (!completed || !total)
            return std::unexpected(!completed ? completed.error() : total.error());
        return ListingRankBackfillProgress{rows->front()[0] == "1", rows->front()[1] == "1", *completed, *total};
    }

    /// Seeds the resumable queue from indexed current-state tables without hydrating entity rows into C++ memory.
    [[nodiscard]] core::Result<void> enqueue_listing_rank_backfill_scopes() {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing rank scope queue requires an open database"));
        const std::vector<SqliteParameter> project_value{project_->value()};
        const auto existing_ranks = connection_->execute_cached(
            "INSERT OR IGNORE INTO listing_rank_backfill_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT project_id,space,scope_start,scope_start_key FROM listing_scope_row_counts WHERE project_id=?;",
            project_value);
        if (!existing_ranks)
            return std::unexpected(existing_ranks.error());
        const auto published_scopes = connection_->execute_cached(
            "INSERT OR IGNORE INTO listing_rank_backfill_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT project_id,space,scope_start,printf('%020d',CAST(scope_start AS INTEGER)) "
            "FROM listing_active_publications WHERE project_id=?;",
            project_value);
        if (!published_scopes)
            return std::unexpected(published_scopes.error());
        const auto instruction_scopes = connection_->execute_cached(
            "INSERT OR IGNORE INTO listing_rank_backfill_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT ?,space,CAST((address/16384)*16384 AS TEXT),printf('%020d',(address/16384)*16384) "
            "FROM instructions GROUP BY space,(address/16384)*16384;",
            project_value);
        if (!instruction_scopes)
            return std::unexpected(instruction_scopes.error());
        const auto function_scopes = connection_->execute_cached(
            "INSERT OR IGNORE INTO listing_rank_backfill_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT ?,space,CAST((entry_address/16384)*16384 AS TEXT),printf('%020d',(entry_address/16384)*16384) "
            "FROM functions GROUP BY space,(entry_address/16384)*16384;",
            project_value);
        if (!function_scopes)
            return std::unexpected(function_scopes.error());
        const auto symbol_scopes = connection_->execute_cached(
            "INSERT OR IGNORE INTO listing_rank_backfill_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT ?,space,CAST((address/16384)*16384 AS TEXT),printf('%020d',(address/16384)*16384) "
            "FROM symbols GROUP BY space,(address/16384)*16384;",
            project_value);
        if (!symbol_scopes)
            return std::unexpected(symbol_scopes.error());
        const auto region_scopes = connection_->execute_cached(
            "WITH RECURSIVE scopes(space,scope_start,region_end) AS ("
            "SELECT space,(start_address/16384)*16384,end_address FROM memory_regions "
            "WHERE start_address<=end_address UNION ALL "
            "SELECT space,scope_start+16384,region_end FROM scopes "
            "WHERE scope_start+16384<=(region_end/16384)*16384) "
            "INSERT OR IGNORE INTO listing_rank_backfill_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT ?,space,CAST(scope_start AS TEXT),printf('%020d',scope_start) FROM scopes;",
            project_value);
        if (!region_scopes)
            return std::unexpected(region_scopes.error());
        return {};
    }

    /// Recomputes one bounded 16 KiB Listing scope from current entity rows and immutable chunk boundaries.
    /// @param address_space Project address-space identity for the selected rank row.
    /// @param scope_start Inclusive aligned 16 KiB scope start.
    /// @param batch_inputs Optional grouped address metadata for the caller's bounded dirty-scope page.
    /// @param batch_index Scope index within `batch_inputs`, when supplied.
    /// @return Success after replacing the count-only rank, or a query/object integrity diagnostic.
    [[nodiscard]] core::Result<void> rebuild_listing_scope_row_count(std::string_view address_space,
                                                                      std::uint64_t scope_start,
                                                                      const ListingRankScopeBatchInputs* batch_inputs = nullptr,
                                                                       std::size_t batch_index = 0U,
                                                                       std::vector<ListingRankScopeRowUpdate>* staged_updates = nullptr) {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing rank rebuild requires an open project database"));
        constexpr std::uint64_t scope_size = listing::instruction_chunk_scope_size;
        const auto scope_end = scope_start > std::numeric_limits<std::uint64_t>::max() - (scope_size - 1U)
                                   ? std::numeric_limits<std::uint64_t>::max()
                                   : scope_start + scope_size - 1U;
        const auto scope_start_text = std::to_string(scope_start);
        const auto scope_start_key = padded_decimal(scope_start);
        struct AddressInterval final {
            std::uint64_t start{};
            std::uint64_t end{};
        };
        struct Region final {
            std::uint64_t start{};
            std::uint64_t end{};
            bool executable{};
        };
        const auto parse_value = [](std::string_view value, std::string_view field)
            -> core::Result<std::uint64_t> {
            std::uint64_t parsed{};
            const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed);
            if (error != std::errc{} || end != value.data() + value.size())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Listing rank contains an invalid " + std::string{field}));
            return parsed;
        };
        const auto query_failure = [](const core::Error& error) -> core::Result<void> {
            return std::unexpected(error);
        };

        std::vector<std::vector<std::string>> owned_region_rows;
        const std::vector<std::vector<std::string>>* region_rows{};
        if (batch_inputs != nullptr) {
            if (batch_index >= batch_inputs->regions.size())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure, "Listing rank batch is missing region rows"));
            region_rows = &batch_inputs->regions[batch_index];
        } else {
            const std::vector<std::string> region_values{std::string{address_space}, std::to_string(scope_end),
                                                         scope_start_text};
            const auto selected = connection_->query_text_rows(
                "SELECT CAST(start_address AS TEXT),CAST(end_address AS TEXT),executable FROM memory_regions "
                "WHERE space=? AND start_address<=? AND end_address>=? "
                "ORDER BY start_address,entity_id;",
                region_values);
            if (!selected)
                return query_failure(selected.error());
            owned_region_rows = std::move(*selected);
            region_rows = &owned_region_rows;
        }
        std::vector<Region> regions;
        regions.reserve(region_rows->size());
        for (const auto& row : *region_rows) {
            if (row.size() != 3U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure, "Listing rank region query returned a malformed row"));
            const auto start = parse_value(row[0], "region start");
            const auto end = parse_value(row[1], "region end");
            if (!start || !end || *start > *end)
                return std::unexpected(!start ? start.error()
                                               : !end ? end.error()
                                                      : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                          "Listing rank region bounds are reversed"));
            regions.push_back(Region{std::max(*start, scope_start), std::min(*end, scope_end), row[2] == "1"});
        }

        // Reuse the exact active candidate and sparse-overlay semantics used by interactive reads, but consume the
        // already-indexed chunk boundaries directly. Rank counts need address/length only; decoding every mnemonic,
        // operand, p-code field, and full instruction snapshot here repeated the migration's most expensive work.
        SqliteListingQuery listing_query{connection_, object_store_, *project_, checkpoint_revision_};
        bool chunked_scope{};

        std::uint64_t published_candidate_count{};
        std::vector<AddressInterval> instruction_intervals;
        const auto visited = listing_query.visit_scope_boundaries(
            address_space, scope_start,
            [&](std::uint64_t start, std::uint32_t length) -> core::Result<void> {
                if (published_candidate_count == std::numeric_limits<std::uint64_t>::max())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Listing rank candidate count exceeds uint64"));
                ++published_candidate_count;
                const auto boundary_length = std::max<std::uint64_t>(length, 1U);
                const auto last = start > std::numeric_limits<std::uint64_t>::max() - (boundary_length - 1U)
                                      ? std::numeric_limits<std::uint64_t>::max()
                                      : start + boundary_length - 1U;
                instruction_intervals.push_back(AddressInterval{start, last});
                return {};
            },
            {}, core::contracts::QueryAccessPattern::sequential_scan, &chunked_scope);
        if (!visited)
            return query_failure(visited.error());
        if (chunked_scope && !object_store_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Listing rank rebuild cannot read candidate objects without an open object store"));

        // Legacy direct ListingStateChanged rows remain the only instruction source for scopes that have no chunk
        // publication. This prevents a direct snapshot and its chunked replacement from being counted twice.
        if (!chunked_scope) {
            const std::vector<std::string> instruction_values{std::string{address_space}, scope_start_text,
                                                              std::to_string(scope_end)};
            const auto instruction_rows = connection_->query_text_rows(
                "SELECT CAST(address AS TEXT),length FROM instructions WHERE space=? AND address BETWEEN ? AND ? "
                "ORDER BY address,entity_id;",
                instruction_values);
            if (!instruction_rows)
                return query_failure(instruction_rows.error());
            instruction_intervals.reserve(instruction_rows->size());
            for (const auto& row : *instruction_rows) {
                if (row.size() != 2U)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "Direct instruction rank row is malformed"));
                const auto start = parse_value(row[0], "instruction address");
                const auto length = parse_value(row[1], "instruction length");
                if (!start || !length || *length == 0U)
                    return std::unexpected(!start ? start.error()
                                                   : !length ? length.error()
                                                             : core::Error::make(
                                                                   core::DiagnosticCode::event_corrupt,
                                                                   "Direct Listing instruction has zero length"));
                const auto last = *start > std::numeric_limits<std::uint64_t>::max() - (*length - 1U)
                                      ? std::numeric_limits<std::uint64_t>::max()
                                      : *start + (*length - 1U);
                instruction_intervals.push_back(AddressInterval{*start, last});
            }
        }
        const auto candidate_count = chunked_scope ? published_candidate_count : std::uint64_t{};
        if (chunked_scope && candidate_count != instruction_intervals.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Listing rank instruction boundaries disagree with the active candidate count"));

        std::vector<std::vector<std::string>> owned_function_rows;
        const std::vector<std::vector<std::string>>* function_rows{};
        if (batch_inputs != nullptr) {
            if (batch_index >= batch_inputs->functions.size())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure, "Listing rank batch is missing function rows"));
            function_rows = &batch_inputs->functions[batch_index];
        } else {
            const std::vector<std::string> function_values{std::string{address_space}, scope_start_text,
                                                           std::to_string(scope_end)};
            const auto selected = connection_->query_text_rows(
                "SELECT CAST(f.entry_address AS TEXT),COUNT(*),SUM(CASE WHEN n.external=1 THEN 1 ELSE 0 END) "
                "FROM functions f JOIN function_current_by_name n ON n.entity_id=f.entity_id "
                "WHERE f.space=? AND f.entry_address BETWEEN ? AND ? GROUP BY f.entry_address ORDER BY f.entry_address;",
                function_values);
            if (!selected)
                return query_failure(selected.error());
            owned_function_rows = std::move(*selected);
            function_rows = &owned_function_rows;
        }
        struct FunctionAddressFact final {
            std::uint64_t address{};
            std::uint64_t count{};
            std::uint64_t external_count{};
        };
        std::vector<FunctionAddressFact> function_entries;
        function_entries.reserve(function_rows->size());
        for (const auto& row : *function_rows) {
            if (row.size() != 3U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure, "Listing rank function query returned a malformed row"));
            const auto address = parse_value(row[0], "function entry");
            const auto count = parse_value(row[1], "function entry count");
            const auto external_count = parse_value(row[2], "external function entry count");
            if (!address || !count || !external_count || *external_count > *count)
                return std::unexpected(!address ? address.error() : !count ? count.error()
                                                      : !external_count ? external_count.error()
                                                                        : core::Error::make(
                                                                              core::DiagnosticCode::event_corrupt,
                                                                              "External function count exceeds its address total"));
            function_entries.push_back(FunctionAddressFact{*address, *count, *external_count});
        }

        std::vector<std::vector<std::string>> owned_symbol_rows;
        const std::vector<std::vector<std::string>>* symbol_rows{};
        if (batch_inputs != nullptr) {
            if (batch_index >= batch_inputs->symbols.size())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure, "Listing rank batch is missing symbol rows"));
            symbol_rows = &batch_inputs->symbols[batch_index];
        } else {
            const std::vector<std::string> symbol_values{std::string{address_space}, scope_start_text,
                                                         std::to_string(scope_end)};
            const auto selected = connection_->query_text_rows(
                "SELECT CAST(address AS TEXT),COUNT(*),SUM(CASE WHEN kind='external' AND source='import' THEN 1 ELSE 0 END) "
                "FROM symbols WHERE space=? AND address BETWEEN ? AND ? GROUP BY address ORDER BY address;",
                symbol_values);
            if (!selected)
                return query_failure(selected.error());
            owned_symbol_rows = std::move(*selected);
            symbol_rows = &owned_symbol_rows;
        }
        struct SymbolAddressFact final {
            std::uint64_t address{};
            bool has_imported_external{};
            bool has_non_imported{};
        };
        std::vector<SymbolAddressFact> symbol_addresses;
        symbol_addresses.reserve(symbol_rows->size());
        for (const auto& row : *symbol_rows) {
            if (row.size() != 3U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure, "Listing rank symbol query returned a malformed row"));
            const auto address = parse_value(row[0], "symbol address");
            const auto count = parse_value(row[1], "symbol count");
            const auto imported = parse_value(row[2], "imported symbol count");
            if (!address || !count || !imported)
                return std::unexpected(!address ? address.error() : !count ? count.error() : imported.error());
            symbol_addresses.push_back(SymbolAddressFact{*address, *imported != 0U, *count > *imported});
        }

        const bool has_mapped_regions = !regions.empty();
        const auto executable_address = [&](std::uint64_t address) {
            if (!has_mapped_regions)
                return true;
            return std::ranges::any_of(regions, [&](const Region& region) {
                return region.executable && region.start <= address && address <= region.end;
            });
        };
        const auto mapped_address = [&](std::uint64_t address) {
            return std::ranges::any_of(regions, [&](const Region& region) {
                return region.start <= address && address <= region.end;
            });
        };
        // Instructions can be imported without a memory map, but function declarations require a mapped executable
        // address to represent code in the Listing. Unmapped imported declarations remain searchable as symbols.
        std::erase_if(instruction_intervals, [&](const AddressInterval& interval) {
            return !executable_address(interval.start);
        });
        std::uint64_t instruction_rows_count{};
        for (const auto& interval : instruction_intervals)
            if (executable_address(interval.start))
                ++instruction_rows_count;
        std::uint64_t function_header_rows{};
        for (const auto& function : function_entries) {
            if (!has_mapped_regions)
                continue;
            if (executable_address(function.address))
                function_header_rows += function.count;
            else if (mapped_address(function.address))
                function_header_rows += function.external_count;
        }

        std::ranges::sort(instruction_intervals, [](const AddressInterval& left, const AddressInterval& right) {
            return std::tie(left.start, left.end) < std::tie(right.start, right.end);
        });
        std::vector<AddressInterval> instruction_coverage;
        instruction_coverage.reserve(instruction_intervals.size());
        for (const auto& interval : instruction_intervals) {
            if (!instruction_coverage.empty() && interval.start <= instruction_coverage.back().end +
                                                                      (instruction_coverage.back().end !=
                                                                       std::numeric_limits<std::uint64_t>::max()))
                instruction_coverage.back().end = std::max(instruction_coverage.back().end, interval.end);
            else
                instruction_coverage.push_back(interval);
        }
        const auto instruction_covers = [&](std::uint64_t address) {
            const auto found = std::upper_bound(instruction_coverage.begin(), instruction_coverage.end(), address,
                                                [](std::uint64_t selected, const AddressInterval& interval) {
                                                    return selected < interval.start;
                                                });
            if (found == instruction_coverage.begin())
                return false;
            const auto& interval = *(found - 1);
            return interval.start <= address && address <= interval.end;
        };
        std::uint64_t data_rows{};
        std::vector<std::uint64_t> symbol_coverage;
        symbol_coverage.reserve(symbol_addresses.size());
        for (const auto& symbol : symbol_addresses) {
            const auto address = symbol.address;
            const auto has_imported_external = symbol.has_imported_external;
            if (!has_mapped_regions && !symbol.has_non_imported)
                continue;
            symbol_coverage.push_back(address);
            const auto entry = std::ranges::lower_bound(
                function_entries, address, {}, [](const auto& value) { return value.address; });
            // Keep data-row suppression aligned with the visible function-header rule for this scope.
            const bool function_entry = has_mapped_regions && entry != function_entries.end() && entry->address == address &&
                                        executable_address(address);
            if ((!function_entry || has_imported_external) && !instruction_covers(address))
                ++data_rows;
        }

        std::uint64_t unknown_bytes{};
        std::uint64_t unknown_runs{};
        std::uint64_t segment_headers{};
        for (const auto& row : *region_rows) {
            const auto original_start = parse_value(row[0], "region start");
            const auto original_end = parse_value(row[1], "region end");
            if (!original_start || !original_end)
                return std::unexpected(!original_start ? original_start.error() : original_end.error());
            const auto region_start = std::max(*original_start, scope_start);
            const auto region_end = std::min(*original_end, scope_end);
            if (region_start > region_end)
                continue;
            if (*original_start >= scope_start && *original_start <= scope_end)
                ++segment_headers;
            std::vector<AddressInterval> coverage;
            coverage.reserve(instruction_coverage.size() + symbol_coverage.size());
            if (row[2] == "1")
                for (const auto& interval : instruction_coverage)
                    if (interval.end >= region_start && interval.start <= region_end)
                        coverage.push_back(AddressInterval{std::max(interval.start, region_start),
                                                           std::min(interval.end, region_end)});
            for (const auto address : symbol_coverage)
                if (address >= region_start && address <= region_end)
                    coverage.push_back(AddressInterval{address, address});
            std::ranges::sort(coverage, [](const AddressInterval& left, const AddressInterval& right) {
                return std::tie(left.start, left.end) < std::tie(right.start, right.end);
            });
            auto cursor = region_start;
            bool covered_to_end{};
            for (const auto& interval : coverage) {
                if (interval.end < cursor)
                    continue;
                if (interval.start > cursor) {
                    unknown_bytes += interval.start - cursor;
                    ++unknown_runs;
                }
                if (interval.end == std::numeric_limits<std::uint64_t>::max()) {
                    covered_to_end = true;
                    break;
                }
                cursor = std::max(cursor, interval.end + 1U);
                if (cursor > region_end) {
                    covered_to_end = true;
                    break;
                }
            }
            if (!covered_to_end && cursor <= region_end) {
                unknown_bytes += region_end - cursor + 1U;
                ++unknown_runs;
            }
        }

        const auto checked_add = [](std::uint64_t left, std::uint64_t right) -> core::Result<std::uint64_t> {
            if (right > std::numeric_limits<std::uint64_t>::max() - left)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable, "Listing scope row count overflowed uint64"));
            return left + right;
        };
        auto expanded = checked_add(instruction_rows_count, function_header_rows);
        if (expanded)
            expanded = checked_add(*expanded, data_rows);
        if (expanded)
            expanded = checked_add(*expanded, unknown_bytes);
        if (expanded)
            expanded = checked_add(*expanded, segment_headers);
        auto compact = checked_add(instruction_rows_count, function_header_rows);
        if (compact)
            compact = checked_add(*compact, data_rows);
        if (compact)
            compact = checked_add(*compact, unknown_runs);
        if (compact)
            compact = checked_add(*compact, segment_headers);
        if (!expanded || !compact)
            return std::unexpected(!expanded ? expanded.error() : compact.error());
        if (*expanded > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
            *compact > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
            candidate_count > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
            instruction_rows_count > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
            function_header_rows > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
            data_rows > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
            unknown_bytes > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
            unknown_runs > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
            segment_headers > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Listing scope row count exceeds SQLite integer range"));
        if (*expanded == 0U && *compact == 0U && candidate_count == 0U) {
            if (staged_updates != nullptr) {
                staged_updates->push_back(ListingRankScopeRowUpdate{std::string{address_space}, scope_start, true, {}});
                return {};
            }
            const std::vector<SqliteParameter> delete_values{
                project_->value(), std::string{address_space}, scope_start_text};
            const auto deleted = connection_->execute_cached(
                "DELETE FROM listing_scope_row_counts WHERE project_id=? AND space=? AND scope_start=?;",
                delete_values);
            if (!deleted)
                return std::unexpected(deleted.error());
            return enqueue_listing_rank_block(address_space, scope_start);
        }
        const std::array<std::int64_t, 9U> counts{
            static_cast<std::int64_t>(*expanded), static_cast<std::int64_t>(*compact),
            static_cast<std::int64_t>(candidate_count), static_cast<std::int64_t>(instruction_rows_count),
            static_cast<std::int64_t>(function_header_rows), static_cast<std::int64_t>(data_rows),
            static_cast<std::int64_t>(unknown_bytes), static_cast<std::int64_t>(unknown_runs),
            static_cast<std::int64_t>(segment_headers)};
        if (staged_updates != nullptr) {
            staged_updates->push_back(ListingRankScopeRowUpdate{std::string{address_space}, scope_start, false, counts});
            return {};
        }
        const std::vector<SqliteParameter> rank_values{
            project_->value(), std::string{address_space}, scope_start_text, scope_start_key,
            counts[0], counts[1], counts[2], counts[3], counts[4], counts[5], counts[6], counts[7], counts[8]};
        const auto updated = connection_->execute_cached(
            "INSERT INTO listing_scope_row_counts(project_id,space,scope_start,scope_start_key,expanded_rows,"
            "compact_rows,candidate_rows,instruction_rows,function_header_rows,data_rows,unknown_bytes,unknown_runs,"
            "segment_headers) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?) ON CONFLICT(project_id,space,scope_start) DO UPDATE SET "
            "scope_start_key=excluded.scope_start_key,expanded_rows=excluded.expanded_rows,"
            "compact_rows=excluded.compact_rows,candidate_rows=excluded.candidate_rows,"
            "instruction_rows=excluded.instruction_rows,"
            "function_header_rows=excluded.function_header_rows,data_rows=excluded.data_rows,"
            "unknown_bytes=excluded.unknown_bytes,unknown_runs=excluded.unknown_runs,"
            "segment_headers=excluded.segment_headers;",
            rank_values);
        if (!updated)
            return std::unexpected(updated.error());
        return enqueue_listing_rank_block(address_space, scope_start);
    }

    /// Queues one fixed-size Listing rank block after one scope count changes.
    [[nodiscard]] core::Result<void> enqueue_listing_rank_block(std::string_view address_space,
                                                                 std::uint64_t scope_start) {
        constexpr std::uint64_t bytes_per_block =
            listing::instruction_chunk_scope_size * std::uint64_t{1024U};
        const auto block_index = scope_start / bytes_per_block;
        if (block_index > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Listing rank block index exceeds SQLite integer range"));
        const std::vector<SqliteParameter> values{project_->value(), std::string{address_space},
                                                   static_cast<std::int64_t>(block_index)};
        const auto queued = connection_->execute_cached(
            "INSERT OR IGNORE INTO listing_rank_dirty_blocks(project_id,space,block_index) VALUES(?,?,?);", values);
        if (!queued)
            return std::unexpected(queued.error());
        return {};
    }

    /// Persists one bounded rank page with set-wise SQL and queues each affected rank block once.
    [[nodiscard]] core::Result<void> persist_listing_rank_scope_update_batch(
        std::span<const ListingRankScopeRowUpdate> updates) {
        if (updates.empty())
            return {};
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing rank batch requires an open project database"));
        const auto variable_limit = std::max<std::size_t>(1U, connection_->variable_limit());
        constexpr std::size_t upsert_parameter_count{13U};
        std::vector<const ListingRankScopeRowUpdate*> upserts;
        std::vector<const ListingRankScopeRowUpdate*> removals;
        std::vector<std::pair<std::string, std::uint64_t>> blocks;
        upserts.reserve(updates.size());
        removals.reserve(updates.size());
        blocks.reserve(updates.size());
        constexpr std::uint64_t bytes_per_rank_block =
            listing::instruction_chunk_scope_size * std::uint64_t{1024U};
        for (const auto& update : updates) {
            if (update.remove)
                removals.push_back(std::addressof(update));
            else
                upserts.push_back(std::addressof(update));
            blocks.emplace_back(update.address_space, update.scope_start / bytes_per_rank_block);
        }

        if ((!upserts.empty() && variable_limit < upsert_parameter_count) ||
            (!removals.empty() && variable_limit < 3U) || (!blocks.empty() && variable_limit < 3U))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite bind-variable limit is too small for a bounded Listing rank page"));
        const auto upsert_limit = variable_limit / upsert_parameter_count;
        for (std::size_t first{}; first < upserts.size(); first += upsert_limit) {
            const auto count = std::min(upsert_limit, upserts.size() - first);
            std::string sql{
                "INSERT INTO listing_scope_row_counts(project_id,space,scope_start,scope_start_key,expanded_rows,"
                "compact_rows,candidate_rows,instruction_rows,function_header_rows,data_rows,unknown_bytes,unknown_runs,"
                "segment_headers) VALUES "};
            std::vector<SqliteParameter> values;
            values.reserve(count * upsert_parameter_count);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql.append("(?,?,?,?,?,?,?,?,?,?,?,?,?)");
                const auto& update = *upserts[first + index];
                values.emplace_back(project_->value());
                values.emplace_back(update.address_space);
                values.emplace_back(std::to_string(update.scope_start));
                values.emplace_back(padded_decimal(update.scope_start));
                for (const auto count_value : update.counts)
                    values.emplace_back(count_value);
            }
            sql.append(" ON CONFLICT(project_id,space,scope_start) DO UPDATE SET ");
            sql.append("scope_start_key=excluded.scope_start_key,expanded_rows=excluded.expanded_rows,");
            sql.append("compact_rows=excluded.compact_rows,candidate_rows=excluded.candidate_rows,");
            sql.append("instruction_rows=excluded.instruction_rows,function_header_rows=excluded.function_header_rows,");
            sql.append("data_rows=excluded.data_rows,unknown_bytes=excluded.unknown_bytes,unknown_runs=excluded.unknown_runs,");
            sql.append("segment_headers=excluded.segment_headers;");
            if (const auto persisted = connection_->execute_cached(sql, values); !persisted)
                return std::unexpected(persisted.error());
        }

        const auto delete_limit = (variable_limit - 1U) / 2U;
        for (std::size_t first{}; first < removals.size(); first += delete_limit) {
            const auto count = std::min(delete_limit, removals.size() - first);
            std::string sql{"DELETE FROM listing_scope_row_counts WHERE project_id=? AND ("};
            std::vector<SqliteParameter> values;
            values.reserve(1U + count * 2U);
            values.emplace_back(project_->value());
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.append(" OR ");
                sql.append("(space=? AND scope_start=?)");
                const auto& update = *removals[first + index];
                values.emplace_back(update.address_space);
                values.emplace_back(std::to_string(update.scope_start));
            }
            sql.append(");");
            if (const auto removed = connection_->execute_cached(sql, values); !removed)
                return std::unexpected(removed.error());
        }

        std::ranges::sort(blocks);
        blocks.erase(std::unique(blocks.begin(), blocks.end()), blocks.end());
        const auto block_limit = variable_limit / 3U;
        for (std::size_t first{}; first < blocks.size(); first += block_limit) {
            const auto count = std::min(block_limit, blocks.size() - first);
            std::string sql{"INSERT OR IGNORE INTO listing_rank_dirty_blocks(project_id,space,block_index) VALUES "};
            std::vector<SqliteParameter> values;
            values.reserve(count * 3U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql.append("(?,?,?)");
                const auto& [space, block_index] = blocks[first + index];
                if (block_index > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable, "Listing rank block index exceeds SQLite range"));
                values.emplace_back(project_->value());
                values.emplace_back(space);
                values.emplace_back(static_cast<std::int64_t>(block_index));
            }
            sql.push_back(';');
            if (const auto queued = connection_->execute_cached(sql, values); !queued)
                return std::unexpected(queued.error());
        }
        return {};
    }

    /// Seeds exact unknown-byte counts for a newly mapped PE range without walking every scope in C++.
    /// @param address_space Address space that contains the memory region.
    /// @param start Inclusive region start.
    /// @param end Inclusive region end.
    /// @return Success after the indexed scope rows are inserted, or a SQLite range error.
    [[nodiscard]] core::Result<void> seed_listing_region_scope_rows(std::string_view address_space,
                                                                    std::uint64_t start,
                                                                    std::uint64_t end) {
        if (start > end || end > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "SQLite Listing scope ranks currently require signed-address memory regions"));
        constexpr std::uint64_t scope_size = listing::instruction_chunk_scope_size;
        const auto first_scope = start - (start % scope_size);
        const auto last_scope = end - (end % scope_size);
        const std::vector<SqliteParameter> values{
            sqlite_integer_or_text(std::to_string(start)), sqlite_integer_or_text(std::to_string(end)),
            std::string{project_->value()}, std::string{address_space}, sqlite_integer_or_text(std::to_string(start)),
            sqlite_integer_or_text(std::to_string(end)),
            sqlite_integer_or_text(std::to_string(first_scope))};
        const auto inserted = connection_->execute_cached(
            "WITH RECURSIVE scopes(scope_start) AS ("
            "SELECT (?1/16384)*16384 UNION ALL SELECT scope_start+16384 FROM scopes WHERE scope_start+16384<=(?2/16384)*16384) "
            "INSERT OR IGNORE INTO listing_scope_row_counts(project_id,space,scope_start,scope_start_key,expanded_rows,"
            "compact_rows,instruction_rows,function_header_rows,data_rows,unknown_bytes,unknown_runs,segment_headers) "
            "SELECT ?3,?4,CAST(scope_start AS TEXT),printf('%020d',scope_start),"
            "MIN(?6,scope_start+16383)-MAX(?5,scope_start)+1+(scope_start=(?7/16384)*16384),"
            "1+(scope_start=(?7/16384)*16384),0,0,0,"
            "MIN(?6,scope_start+16383)-MAX(?5,scope_start)+1,1,(scope_start=(?7/16384)*16384) FROM scopes;",
            values);
        if (!inserted)
            return std::unexpected(inserted.error());
        constexpr std::uint64_t bytes_per_rank_block =
            scope_size * std::uint64_t{1024U};
        const std::vector<SqliteParameter> rank_values{
            sqlite_integer_or_text(std::to_string(first_scope / bytes_per_rank_block)),
            sqlite_integer_or_text(std::to_string(last_scope / bytes_per_rank_block)),
            project_->value(), std::string{address_space}};
        const auto queued = connection_->execute_cached(
            "WITH RECURSIVE blocks(block_index) AS (SELECT ?1 UNION ALL SELECT block_index+1 FROM blocks "
            "WHERE block_index<?2) INSERT OR IGNORE INTO listing_rank_dirty_blocks(project_id,space,block_index) "
            "SELECT ?3,?4,block_index FROM blocks;",
            rank_values);
        if (!queued)
            return std::unexpected(queued.error());
        return {};
    }

    /// Marks already-ranked scopes intersecting a mapped range so region edits refresh only affected summaries.
    /// @param address_space Address space whose persisted region changed.
    /// @param start Inclusive lower byte address.
    /// @param end Inclusive upper byte address.
    /// @return Success after a bounded indexed insert, or a SQLite error.
    [[nodiscard]] core::Result<void> mark_listing_region_rank_rows_dirty(std::string_view address_space,
                                                                          std::uint64_t start,
                                                                          std::uint64_t end) {
        if (start > end)
            return {};
        constexpr std::uint64_t scope_size = listing::instruction_chunk_scope_size;
        const auto first_scope = start - (start % scope_size);
        const auto last_scope = end - (end % scope_size);
        const std::vector<SqliteParameter> values{
            project_->value(), std::string{address_space}, padded_decimal(first_scope), padded_decimal(last_scope)};
        const auto inserted = connection_->execute_cached(
            "INSERT OR IGNORE INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT project_id,space,scope_start,scope_start_key FROM listing_scope_row_counts "
            "WHERE project_id=? AND space=? AND scope_start_key BETWEEN ? AND ?;",
            values);
        if (!inserted)
            return std::unexpected(inserted.error());
        return {};
    }

    /// Marks only extant function, instruction, symbol, or chunk scopes intersecting a newly mapped region.
    /// @param address_space Address space of the region.
    /// @param start Inclusive lower byte address.
    /// @param end Inclusive upper byte address.
    /// @return Success after selecting the sparse affected scope keys with the existing address indexes.
    [[nodiscard]] core::Result<void> mark_listing_region_entity_scopes_dirty(std::string_view address_space,
                                                                              std::uint64_t start,
                                                                              std::uint64_t end) {
        if (start > end)
            return {};
        constexpr std::uint64_t scope_size = listing::instruction_chunk_scope_size;
        const auto first_scope = start - (start % scope_size);
        const auto last_scope = end - (end % scope_size);
        const std::vector<SqliteParameter> values{
            project_->value(), std::string{address_space}, sqlite_integer_or_text(std::to_string(start)),
            sqlite_integer_or_text(std::to_string(end)), std::string{address_space},
            sqlite_integer_or_text(std::to_string(start)), sqlite_integer_or_text(std::to_string(end)),
            std::string{address_space}, sqlite_integer_or_text(std::to_string(start)),
            sqlite_integer_or_text(std::to_string(end)), project_->value(), std::string{address_space},
            padded_decimal(first_scope), padded_decimal(last_scope)};
        const auto inserted = connection_->execute_cached(
            "WITH touched(space,scope_start,scope_start_key) AS ("
            "SELECT space,CAST((entry_address/16384)*16384 AS TEXT),printf('%020d',(entry_address/16384)*16384) "
            "FROM functions WHERE space=?2 AND entry_address BETWEEN ?3 AND ?4 "
            "UNION SELECT space,CAST((address/16384)*16384 AS TEXT),printf('%020d',(address/16384)*16384) "
            "FROM symbols WHERE space=?5 AND address BETWEEN ?6 AND ?7 "
            "UNION SELECT space,CAST((address/16384)*16384 AS TEXT),printf('%020d',(address/16384)*16384) "
            "FROM instructions WHERE space=?8 AND address BETWEEN ?9 AND ?10 "
            "UNION SELECT space,scope_start,scope_start_key FROM listing_active_publications "
            "WHERE project_id=?11 AND space=?12 AND scope_start_key BETWEEN ?13 AND ?14) "
            "INSERT OR IGNORE INTO listing_rank_dirty_scopes(project_id,space,scope_start,scope_start_key) "
            "SELECT ?1,space,scope_start,scope_start_key FROM touched;",
            values);
        if (!inserted)
            return std::unexpected(inserted.error());
        return {};
    }

    /// Rebuilds compact 1,024-scope leaf summaries and applies their count deltas to the exact project totals.
    [[nodiscard]] core::Result<void> rebuild_dirty_listing_rank_blocks() {
        constexpr std::uint64_t scopes_per_block{1024U};
        constexpr std::uint64_t bytes_per_block = listing::instruction_chunk_scope_size * scopes_per_block;
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing rank block rebuild requires an open project DB"));
        const std::vector<std::string> project_value{project_->value()};
        for (;;) {
            const auto dirty = connection_->query_text_rows(
                "SELECT DISTINCT space,CAST(block_index AS TEXT) FROM listing_rank_dirty_blocks WHERE project_id=? "
                "ORDER BY space COLLATE BINARY,block_index LIMIT 128;",
                project_value);
            if (!dirty)
                return std::unexpected(dirty.error());
            if (dirty->empty())
                return {};
            std::string delete_sql{"DELETE FROM listing_rank_dirty_blocks WHERE project_id=? AND ("};
            std::vector<SqliteParameter> delete_values{project_->value()};
            for (std::size_t index{}; index < dirty->size(); ++index) {
                const auto& row = (*dirty)[index];
                if (row.size() != 2U || row[0].empty())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Dirty Listing rank block is malformed"));
                const auto parsed_index = parse_decimal(row[1]);
                if (!parsed_index || *parsed_index > std::numeric_limits<std::uint64_t>::max() / bytes_per_block)
                    return std::unexpected(!parsed_index ? parsed_index.error() : core::Error::make(
                        core::DiagnosticCode::resource_unavailable, "Listing rank block address overflowed uint64"));
                const auto block_index = *parsed_index;
                const auto block_start = block_index * bytes_per_block;
                const auto block_end = block_start > std::numeric_limits<std::uint64_t>::max() - (bytes_per_block - 1U)
                                           ? std::numeric_limits<std::uint64_t>::max()
                                           : block_start + bytes_per_block - 1U;
                if (block_end > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Listing rank block exceeds the supported signed SQLite address range"));
                const auto block_index_i64 = static_cast<std::int64_t>(block_index);
                const auto old_rows = connection_->query_text_rows(
                    "SELECT CAST(expanded_rows AS TEXT),CAST(compact_rows AS TEXT),CAST(candidate_rows AS TEXT) "
                    "FROM listing_rank_blocks "
                    "WHERE project_id=? AND space=? AND block_index=?;",
                    std::array<std::string, 3>{project_->value(), row[0], std::to_string(block_index)});
                if (!old_rows)
                    return std::unexpected(old_rows.error());
                if (old_rows->size() > 1U || (!old_rows->empty() && old_rows->front().size() != 3U))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Listing rank block summary is malformed"));
                const auto old_expanded = old_rows->empty() ? core::Result<std::uint64_t>{0U}
                                                             : parse_decimal(old_rows->front()[0]);
                const auto old_compact = old_rows->empty() ? core::Result<std::uint64_t>{0U}
                                                            : parse_decimal(old_rows->front()[1]);
                const auto old_candidates = old_rows->empty() ? core::Result<std::uint64_t>{0U}
                                                               : parse_decimal(old_rows->front()[2]);
                if (!old_expanded || !old_compact || !old_candidates)
                    return std::unexpected(!old_expanded ? old_expanded.error()
                                                         : !old_compact ? old_compact.error() : old_candidates.error());
                const auto lower_key = padded_decimal(block_start);
                const auto upper_key = padded_decimal(block_end);
                const auto sums = connection_->query_text_rows(
                    "SELECT CAST(COALESCE(SUM(expanded_rows),0) AS TEXT),"
                    "CAST(COALESCE(SUM(compact_rows),0) AS TEXT),"
                    "CAST(COALESCE(SUM(candidate_rows),0) AS TEXT) FROM listing_scope_row_counts "
                    "WHERE project_id=? AND space=? AND scope_start_key BETWEEN ? AND ?;",
                    std::array<std::string, 4>{project_->value(), row[0], lower_key, upper_key});
                if (!sums || sums->size() != 1U || sums->front().size() != 3U)
                    return std::unexpected(!sums ? sums.error() : core::Error::make(
                        core::DiagnosticCode::projection_failure, "Listing rank block aggregate is malformed"));
                const auto expanded = parse_decimal(sums->front()[0]);
                const auto compact = parse_decimal(sums->front()[1]);
                const auto candidates = parse_decimal(sums->front()[2]);
                if (!expanded || !compact || !candidates ||
                    *expanded > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
                    *compact > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
                    *candidates > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                    return std::unexpected(!expanded ? expanded.error() : !compact ? compact.error()
                                               : !candidates ? candidates.error() : core::Error::make(
                        core::DiagnosticCode::resource_unavailable, "Listing rank block exceeds SQLite integer range"));
                if (*expanded == 0U && *compact == 0U && *candidates == 0U) {
                    const std::vector<SqliteParameter> values{project_->value(), row[0], block_index_i64};
                    const auto deleted = connection_->execute_cached(
                        "DELETE FROM listing_rank_blocks WHERE project_id=? AND space=? AND block_index=?;", values);
                    if (!deleted)
                        return std::unexpected(deleted.error());
                } else {
                    const auto superblock_index = block_index / scopes_per_block;
                    if (superblock_index > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable, "Listing rank parent index exceeds SQLite range"));
                    const std::vector<SqliteParameter> values{
                        project_->value(), row[0], block_index_i64, static_cast<std::int64_t>(superblock_index),
                        static_cast<std::int64_t>(*expanded), static_cast<std::int64_t>(*compact),
                        static_cast<std::int64_t>(*candidates)};
                    const auto updated = connection_->execute_cached(
                        "INSERT INTO listing_rank_blocks(project_id,space,block_index,superblock_index,expanded_rows,"
                        "compact_rows,candidate_rows) VALUES(?,?,?,?,?,?,?) "
                        "ON CONFLICT(project_id,space,block_index) DO UPDATE SET "
                        "superblock_index=excluded.superblock_index,expanded_rows=excluded.expanded_rows,"
                        "compact_rows=excluded.compact_rows,candidate_rows=excluded.candidate_rows;",
                        values);
                    if (!updated)
                        return std::unexpected(updated.error());
                }
                const auto signed_delta = [](std::uint64_t previous, std::uint64_t next) -> std::int64_t {
                    return next >= previous ? static_cast<std::int64_t>(next - previous)
                                            : -static_cast<std::int64_t>(previous - next);
                };
                const auto expanded_delta = signed_delta(*old_expanded, *expanded);
                const auto compact_delta = signed_delta(*old_compact, *compact);
                const auto candidate_delta = signed_delta(*old_candidates, *candidates);
                if (expanded_delta != 0 || compact_delta != 0 || candidate_delta != 0) {
                    const std::vector<SqliteParameter> total_values{
                        expanded_delta, compact_delta, candidate_delta, project_->value()};
                    const auto adjusted = connection_->execute_cached(
                        "UPDATE listing_rank_totals SET expanded_rows=expanded_rows+?,compact_rows=compact_rows+?,"
                        "candidate_rows=candidate_rows+? WHERE project_id=?;",
                        total_values);
                    if (!adjusted)
                        return std::unexpected(adjusted.error());
                }
                const std::vector<SqliteParameter> parent_values{
                    project_->value(), row[0], static_cast<std::int64_t>(block_index / scopes_per_block)};
                const auto queued_parent = connection_->execute_cached(
                    "INSERT OR IGNORE INTO listing_rank_dirty_superblocks(project_id,space,superblock_index) VALUES(?,?,?);",
                    parent_values);
                if (!queued_parent)
                    return std::unexpected(queued_parent.error());
                if (index != 0U)
                    delete_sql += " OR ";
                delete_sql += "(space=? AND block_index=?)";
                delete_values.emplace_back(row[0]);
                delete_values.emplace_back(block_index_i64);
            }
            delete_sql += ");";
            const auto deleted = connection_->execute_cached(delete_sql, delete_values);
            if (!deleted)
                return std::unexpected(deleted.error());
        }
    }

    /// Rebuilds a parent summary from no more than 1,024 compact rank blocks.
    [[nodiscard]] core::Result<void> rebuild_dirty_listing_rank_superblocks() {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing rank parent rebuild requires an open project DB"));
        const std::vector<std::string> project_value{project_->value()};
        for (;;) {
            const auto dirty = connection_->query_text_rows(
                "SELECT DISTINCT space,CAST(superblock_index AS TEXT) FROM listing_rank_dirty_superblocks "
                "WHERE project_id=? ORDER BY space COLLATE BINARY,superblock_index LIMIT 128;",
                project_value);
            if (!dirty)
                return std::unexpected(dirty.error());
            if (dirty->empty())
                return {};
            std::string delete_sql{"DELETE FROM listing_rank_dirty_superblocks WHERE project_id=? AND ("};
            std::vector<SqliteParameter> delete_values{project_->value()};
            for (std::size_t index{}; index < dirty->size(); ++index) {
                const auto& row = (*dirty)[index];
                if (row.size() != 2U || row[0].empty())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Dirty Listing rank parent is malformed"));
                const auto parent = parse_decimal(row[1]);
                if (!parent || *parent > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                    return std::unexpected(!parent ? parent.error() : core::Error::make(
                        core::DiagnosticCode::resource_unavailable, "Listing rank parent exceeds SQLite range"));
                const auto sums = connection_->query_text_rows(
                    "SELECT CAST(COALESCE(SUM(expanded_rows),0) AS TEXT),"
                    "CAST(COALESCE(SUM(compact_rows),0) AS TEXT),"
                    "CAST(COALESCE(SUM(candidate_rows),0) AS TEXT) FROM listing_rank_blocks "
                    "WHERE project_id=? AND space=? AND superblock_index=?;",
                    std::array<std::string, 3>{project_->value(), row[0], std::to_string(*parent)});
                if (!sums || sums->size() != 1U || sums->front().size() != 3U)
                    return std::unexpected(!sums ? sums.error() : core::Error::make(
                        core::DiagnosticCode::projection_failure, "Listing rank parent aggregate is malformed"));
                const auto expanded = parse_decimal(sums->front()[0]);
                const auto compact = parse_decimal(sums->front()[1]);
                const auto candidates = parse_decimal(sums->front()[2]);
                if (!expanded || !compact || !candidates ||
                    *expanded > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
                    *compact > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
                    *candidates > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                    return std::unexpected(!expanded ? expanded.error() : !compact ? compact.error()
                                               : !candidates ? candidates.error() : core::Error::make(
                        core::DiagnosticCode::resource_unavailable, "Listing rank parent exceeds SQLite integer range"));
                if (*expanded == 0U && *compact == 0U && *candidates == 0U) {
                    const std::vector<SqliteParameter> values{project_->value(), row[0], static_cast<std::int64_t>(*parent)};
                    const auto removed = connection_->execute_cached(
                        "DELETE FROM listing_rank_superblocks WHERE project_id=? AND space=? AND superblock_index=?;",
                        values);
                    if (!removed)
                        return std::unexpected(removed.error());
                } else {
                    constexpr std::uint64_t blocks_per_megablock{1024U};
                    const auto megablock_index = *parent / blocks_per_megablock;
                    const std::vector<SqliteParameter> values{
                        project_->value(), row[0], static_cast<std::int64_t>(*parent),
                        static_cast<std::int64_t>(megablock_index),
                        static_cast<std::int64_t>(*expanded), static_cast<std::int64_t>(*compact),
                        static_cast<std::int64_t>(*candidates)};
                    const auto updated = connection_->execute_cached(
                        "INSERT INTO listing_rank_superblocks(project_id,space,superblock_index,megablock_index,"
                        "expanded_rows,compact_rows,candidate_rows) VALUES(?,?,?,?,?,?,?) "
                        "ON CONFLICT(project_id,space,superblock_index) DO UPDATE SET "
                        "megablock_index=excluded.megablock_index,expanded_rows=excluded.expanded_rows,"
                        "compact_rows=excluded.compact_rows,candidate_rows=excluded.candidate_rows;",
                        values);
                    if (!updated)
                        return std::unexpected(updated.error());
                }
                if (index != 0U)
                    delete_sql += " OR ";
                delete_sql += "(space=? AND superblock_index=?)";
                delete_values.emplace_back(row[0]);
                delete_values.emplace_back(static_cast<std::int64_t>(*parent));
                const auto megablock_index = *parent / std::uint64_t{1024U};
                const std::vector<SqliteParameter> parent_values{
                    project_->value(), row[0], static_cast<std::int64_t>(megablock_index)};
                const auto queued_parent = connection_->execute_cached(
                    "INSERT OR IGNORE INTO listing_rank_dirty_megablocks(project_id,space,megablock_index) VALUES(?,?,?);",
                    parent_values);
                if (!queued_parent)
                    return std::unexpected(queued_parent.error());
            }
            delete_sql += ");";
            const auto deleted = connection_->execute_cached(delete_sql, delete_values);
            if (!deleted)
                return std::unexpected(deleted.error());
        }
    }

    /// Rebuilds the top rank summary from at most 1,024 superblocks per address space.
    [[nodiscard]] core::Result<void> rebuild_dirty_listing_rank_megablocks() {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing rank megablock rebuild requires an open project DB"));
        const std::vector<std::string> project_value{project_->value()};
        for (;;) {
            const auto dirty = connection_->query_text_rows(
                "SELECT DISTINCT space,CAST(megablock_index AS TEXT) FROM listing_rank_dirty_megablocks "
                "WHERE project_id=? ORDER BY space COLLATE BINARY,megablock_index LIMIT 128;",
                project_value);
            if (!dirty)
                return std::unexpected(dirty.error());
            if (dirty->empty())
                return {};
            std::string delete_sql{"DELETE FROM listing_rank_dirty_megablocks WHERE project_id=? AND ("};
            std::vector<SqliteParameter> delete_values{project_->value()};
            for (std::size_t index{}; index < dirty->size(); ++index) {
                const auto& row = (*dirty)[index];
                if (row.size() != 2U || row[0].empty())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Dirty Listing rank megablock is malformed"));
                const auto megablock = parse_decimal(row[1]);
                if (!megablock || *megablock > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                    return std::unexpected(!megablock ? megablock.error() : core::Error::make(
                        core::DiagnosticCode::resource_unavailable, "Listing rank megablock exceeds SQLite range"));
                const auto sums = connection_->query_text_rows(
                    "SELECT CAST(COALESCE(SUM(expanded_rows),0) AS TEXT),"
                    "CAST(COALESCE(SUM(compact_rows),0) AS TEXT),"
                    "CAST(COALESCE(SUM(candidate_rows),0) AS TEXT) FROM listing_rank_superblocks "
                    "WHERE project_id=? AND space=? AND megablock_index=?;",
                    std::array<std::string, 3>{project_->value(), row[0], std::to_string(*megablock)});
                if (!sums || sums->size() != 1U || sums->front().size() != 3U)
                    return std::unexpected(!sums ? sums.error() : core::Error::make(
                        core::DiagnosticCode::projection_failure, "Listing rank megablock aggregate is malformed"));
                const auto expanded = parse_decimal(sums->front()[0]);
                const auto compact = parse_decimal(sums->front()[1]);
                const auto candidates = parse_decimal(sums->front()[2]);
                if (!expanded || !compact || !candidates ||
                    *expanded > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
                    *compact > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
                    *candidates > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                    return std::unexpected(!expanded ? expanded.error() : !compact ? compact.error()
                                               : !candidates ? candidates.error() : core::Error::make(
                        core::DiagnosticCode::resource_unavailable, "Listing rank megablock exceeds SQLite integer range"));
                const std::vector<SqliteParameter> key_values{
                    project_->value(), row[0], static_cast<std::int64_t>(*megablock)};
                if (*expanded == 0U && *compact == 0U && *candidates == 0U) {
                    const auto removed = connection_->execute_cached(
                        "DELETE FROM listing_rank_megablocks WHERE project_id=? AND space=? AND megablock_index=?;",
                        key_values);
                    if (!removed)
                        return std::unexpected(removed.error());
                } else {
                    std::vector<SqliteParameter> values{project_->value(), row[0], static_cast<std::int64_t>(*megablock),
                                                        static_cast<std::int64_t>(*expanded),
                                                        static_cast<std::int64_t>(*compact),
                                                        static_cast<std::int64_t>(*candidates)};
                    const auto updated = connection_->execute_cached(
                        "INSERT INTO listing_rank_megablocks(project_id,space,megablock_index,expanded_rows,compact_rows,"
                        "candidate_rows) VALUES(?,?,?,?,?,?) ON CONFLICT(project_id,space,megablock_index) DO UPDATE SET "
                        "expanded_rows=excluded.expanded_rows,compact_rows=excluded.compact_rows,"
                        "candidate_rows=excluded.candidate_rows;",
                        values);
                    if (!updated)
                        return std::unexpected(updated.error());
                }
                const auto gigablock_index = *megablock / std::uint64_t{1024U};
                const std::vector<SqliteParameter> parent_values{
                    project_->value(), row[0], static_cast<std::int64_t>(gigablock_index)};
                const auto queued_parent = connection_->execute_cached(
                    "INSERT OR IGNORE INTO listing_rank_dirty_gigablocks(project_id,space,gigablock_index) VALUES(?,?,?);",
                    parent_values);
                if (!queued_parent)
                    return std::unexpected(queued_parent.error());
                if (index != 0U)
                    delete_sql += " OR ";
                delete_sql += "(space=? AND megablock_index=?)";
                delete_values.emplace_back(row[0]);
                delete_values.emplace_back(static_cast<std::int64_t>(*megablock));
            }
            delete_sql += ");";
            const auto deleted = connection_->execute_cached(delete_sql, delete_values);
            if (!deleted)
                return std::unexpected(deleted.error());
        }
    }

    /// Rebuilds a top-level rank summary from at most 1,024 compact megablocks.
    [[nodiscard]] core::Result<void> rebuild_dirty_listing_rank_gigablocks() {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing rank gigablock rebuild requires an open project DB"));
        const std::vector<std::string> project_value{project_->value()};
        for (;;) {
            const auto dirty = connection_->query_text_rows(
                "SELECT DISTINCT space,CAST(gigablock_index AS TEXT) FROM listing_rank_dirty_gigablocks "
                "WHERE project_id=? ORDER BY space COLLATE BINARY,gigablock_index LIMIT 128;",
                project_value);
            if (!dirty)
                return std::unexpected(dirty.error());
            if (dirty->empty())
                return {};
            std::string delete_sql{"DELETE FROM listing_rank_dirty_gigablocks WHERE project_id=? AND ("};
            std::vector<SqliteParameter> delete_values{project_->value()};
            for (std::size_t index{}; index < dirty->size(); ++index) {
                const auto& row = (*dirty)[index];
                if (row.size() != 2U || row[0].empty())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Dirty Listing rank gigablock is malformed"));
                const auto parsed_index = parse_decimal(row[1]);
                if (!parsed_index || *parsed_index > std::numeric_limits<std::uint64_t>::max() / 1024U)
                    return std::unexpected(!parsed_index ? parsed_index.error() : core::Error::make(
                        core::DiagnosticCode::resource_unavailable, "Listing rank gigablock range overflowed uint64"));
                const auto gigablock_index = *parsed_index;
                const auto first_megablock = gigablock_index * std::uint64_t{1024U};
                const auto end_megablock = first_megablock + std::uint64_t{1024U};
                const auto sums = connection_->query_text_rows(
                    "SELECT CAST(COALESCE(SUM(expanded_rows),0) AS TEXT),"
                    "CAST(COALESCE(SUM(compact_rows),0) AS TEXT),"
                    "CAST(COALESCE(SUM(candidate_rows),0) AS TEXT) FROM listing_rank_megablocks "
                    "WHERE project_id=? AND space=? AND megablock_index>=? AND megablock_index<?;",
                    std::array<std::string, 4>{project_->value(), row[0], std::to_string(first_megablock),
                                               std::to_string(end_megablock)});
                if (!sums || sums->size() != 1U || sums->front().size() != 3U)
                    return std::unexpected(!sums ? sums.error() : core::Error::make(
                        core::DiagnosticCode::projection_failure, "Listing rank gigablock aggregate is malformed"));
                const auto expanded = parse_decimal(sums->front()[0]);
                const auto compact = parse_decimal(sums->front()[1]);
                const auto candidates = parse_decimal(sums->front()[2]);
                if (!expanded || !compact || !candidates ||
                    *expanded > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
                    *compact > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
                    *candidates > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                    return std::unexpected(!expanded ? expanded.error() : !compact ? compact.error()
                                               : !candidates ? candidates.error() : core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Listing rank gigablock exceeds SQLite integer range"));
                const std::vector<SqliteParameter> key_values{
                    project_->value(), row[0], static_cast<std::int64_t>(gigablock_index)};
                if (*expanded == 0U && *compact == 0U && *candidates == 0U) {
                    const auto removed = connection_->execute_cached(
                        "DELETE FROM listing_rank_gigablocks WHERE project_id=? AND space=? AND gigablock_index=?;",
                        key_values);
                    if (!removed)
                        return std::unexpected(removed.error());
                } else {
                    const std::vector<SqliteParameter> values{
                        project_->value(), row[0], static_cast<std::int64_t>(gigablock_index),
                        static_cast<std::int64_t>(*expanded), static_cast<std::int64_t>(*compact),
                        static_cast<std::int64_t>(*candidates)};
                    const auto updated = connection_->execute_cached(
                        "INSERT INTO listing_rank_gigablocks(project_id,space,gigablock_index,expanded_rows,compact_rows,"
                        "candidate_rows) VALUES(?,?,?,?,?,?) ON CONFLICT(project_id,space,gigablock_index) DO UPDATE SET "
                        "expanded_rows=excluded.expanded_rows,compact_rows=excluded.compact_rows,"
                        "candidate_rows=excluded.candidate_rows;",
                        values);
                    if (!updated)
                        return std::unexpected(updated.error());
                }
                if (index != 0U)
                    delete_sql += " OR ";
                delete_sql += "(space=? AND gigablock_index=?)";
                delete_values.emplace_back(row[0]);
                delete_values.emplace_back(static_cast<std::int64_t>(gigablock_index));
            }
            delete_sql += ");";
            const auto deleted = connection_->execute_cached(delete_sql, delete_values);
            if (!deleted)
                return std::unexpected(deleted.error());
        }
    }

    /// Drains the event batch's distinct dirty Listing scopes in bounded pages inside its existing SQLite transaction.
    /// @return Success after rank rows are consistent with current entities, or the first storage/object error.
    [[nodiscard]] core::Result<void> rebuild_dirty_listing_scope_row_counts() {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing rank maintenance requires an open project database"));
        telemetry::Span span{"storage.sqlite_projection.listing_rank_scope_rebuild",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        const auto started = std::chrono::steady_clock::now();
        const std::vector<std::string> project_value{project_->value()};
        std::uint64_t page_count{};
        std::uint64_t batched_page_count{};
        std::uint64_t dense_fallback_page_count{};
        std::uint64_t scope_count{};
        const auto finish_span = [&](std::string_view result) {
            span.attribute("recode.storage.sqlite.listing_rank.page_count", static_cast<std::int64_t>(page_count));
            span.attribute("recode.storage.sqlite.listing_rank.batched_page_count",
                           static_cast<std::int64_t>(batched_page_count));
            span.attribute("recode.storage.sqlite.listing_rank.dense_fallback_page_count",
                           static_cast<std::int64_t>(dense_fallback_page_count));
            span.attribute("recode.storage.sqlite.listing_rank.scope_count", static_cast<std::int64_t>(scope_count));
            span.attribute("recode.storage.sqlite.listing_rank.elapsed_ms",
                           std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count());
            span.result(result);
        };
        for (;;) {
            const auto rows = connection_->query_text_rows(
                "SELECT DISTINCT space,scope_start FROM listing_rank_dirty_scopes WHERE project_id=? "
                "ORDER BY space COLLATE BINARY,scope_start_key LIMIT 128;",
                project_value);
            if (!rows) {
                span.fail(rows.error(), "select_dirty_listing_scopes");
                return std::unexpected(rows.error());
            }
            if (rows->empty()) {
                if (const auto blocks = rebuild_dirty_listing_rank_blocks(); !blocks) {
                    span.fail(blocks.error(), "rebuild_listing_rank_blocks");
                    return blocks;
                }
                if (const auto superblocks = rebuild_dirty_listing_rank_superblocks(); !superblocks) {
                    span.fail(superblocks.error(), "rebuild_listing_rank_superblocks");
                    return superblocks;
                }
                if (const auto megablocks = rebuild_dirty_listing_rank_megablocks(); !megablocks) {
                    span.fail(megablocks.error(), "rebuild_listing_rank_megablocks");
                    return megablocks;
                }
                if (const auto gigablocks = rebuild_dirty_listing_rank_gigablocks(); !gigablocks) {
                    span.fail(gigablocks.error(), "rebuild_listing_rank_gigablocks");
                    return gigablocks;
                }
                finish_span("completed");
                return {};
            }
            ++page_count;
            scope_count += static_cast<std::uint64_t>(rows->size());
            auto batch_inputs = query_listing_rank_scope_batch_inputs(
                std::span<const std::vector<std::string>>{*rows});
            if (!batch_inputs) {
                span.fail(batch_inputs.error(), "query_listing_rank_scope_batch_inputs");
                return std::unexpected(batch_inputs.error());
            }
            const bool use_batched_inputs = batch_inputs->has_value();
            if (use_batched_inputs)
                ++batched_page_count;
            else
                ++dense_fallback_page_count;
            std::vector<ListingRankScopeRowUpdate> staged_updates;
            if (migration_listing_rank_deferred_)
                staged_updates.reserve(rows->size());
            for (std::size_t index{}; index < rows->size(); ++index) {
                const auto& row = (*rows)[index];
                if (row.size() != 2U || row[0].empty())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Dirty Listing rank scope is malformed"));
                const auto scope_start = parse_decimal(row[1]);
                if (!scope_start) {
                    span.fail(scope_start.error(), "parse_listing_scope_start");
                    return std::unexpected(scope_start.error());
                }
                const auto* inputs = use_batched_inputs ? std::addressof(**batch_inputs) : nullptr;
                if (const auto rebuilt = rebuild_listing_scope_row_count(
                        row[0], *scope_start, inputs, index,
                        migration_listing_rank_deferred_ ? std::addressof(staged_updates) : nullptr);
                    !rebuilt) {
                    span.fail(rebuilt.error(), "rebuild_listing_scope_row_count");
                    return rebuilt;
                }
            }
            if (migration_listing_rank_deferred_) {
                if (const auto persisted = persist_listing_rank_scope_update_batch(staged_updates); !persisted) {
                    span.fail(persisted.error(), "persist_listing_rank_scope_batch");
                    return persisted;
                }
            }
            std::string delete_sql{"DELETE FROM listing_rank_dirty_scopes WHERE project_id=? AND ("};
            std::vector<SqliteParameter> delete_values{project_->value()};
            for (std::size_t index = 0U; index < rows->size(); ++index) {
                if (index != 0U)
                    delete_sql += " OR ";
                delete_sql += "(space=? AND scope_start=?)";
                delete_values.emplace_back((*rows)[index][0]);
                delete_values.emplace_back((*rows)[index][1]);
            }
            delete_sql += ");";
            const auto deleted = connection_->execute_cached(delete_sql, delete_values);
            if (!deleted) {
                span.fail(deleted.error(), "clear_dirty_listing_scopes");
                return std::unexpected(deleted.error());
            }
        }
    }

    /// Recomputes the active listing-object manifest and optionally verifies every referenced immutable pack.
    /// @param verify_objects Whether each object must pass its full content digest and segment checks.
    /// @return Stable digest of current scope-to-publication bindings, or a SQL/object integrity diagnostic.
    [[nodiscard]] core::Result<std::string> current_object_manifest_identity(bool verify_objects) const {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite object-manifest validation requires an open store"));
        const std::vector<std::string> values{project_->value()};
        const auto rows = connection_->query_text_rows(
            "SELECT a.space,a.module_id,a.producer_id,a.candidate_id,a.scope_start,a.publication_id,"
            "c.object_id,c.object_namespace,c.object_schema,c.object_byte_length,c.entry_count "
            "FROM listing_active_publications a LEFT JOIN listing_chunks c "
            "ON c.project_id=a.project_id AND c.publication_id=a.publication_id "
            "WHERE a.project_id=? ORDER BY a.space,a.module_id,a.producer_id,a.candidate_id,a.scope_start_key;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        std::string canonical{"recode-active-listing-object-manifest-v1"};
        const auto append_field = [&canonical](std::string_view field) {
            canonical.append(std::to_string(field.size()));
            canonical.push_back(':');
            canonical.append(field);
            canonical.push_back('|');
        };
        for (const auto& row : *rows) {
            if (row.size() != 11U || row[6].empty() || row[7].empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "An active listing publication has no complete immutable object reference"));
            const auto schema = parse_decimal(row[8]);
            const auto byte_length = parse_decimal(row[9]);
            const auto entry_count = parse_decimal(row[10]);
            if (!schema || !byte_length || !entry_count || *schema == 0U ||
                *schema > std::numeric_limits<std::uint32_t>::max() || *byte_length == 0U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "An active listing object reference is malformed"));
            const auto schema_version = static_cast<std::uint32_t>(*schema);
            const storage_objects::ObjectReference reference{
                storage_objects::ObjectId{row[6]}, row[7], schema_version, *byte_length};
            if (verify_objects) {
                if (!object_store_)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "The active listing manifest cannot be verified without its object store"));
                if (const auto verified = object_store_->verify(reference); !verified)
                    return std::unexpected(verified.error());
            }
            for (std::size_t index = 0U; index < 8U; ++index)
                append_field(row[index]);
            append_field(std::to_string(schema_version));
            append_field(std::to_string(*byte_length));
            append_field(std::to_string(*entry_count));
        }
        return core::sha256_digest_hex(canonical);
    }

    /// Returns the manifest fingerprint for a projection with no active immutable listing publications.
    /// @return Stable SHA-256 identity matching the canonical manifest encoding before any entries are appended.
    [[nodiscard]] static std::string empty_object_manifest_identity() {
        return core::sha256_digest_hex("recode-active-listing-object-manifest-v1");
    }

    /// Closes SQLite and removes only the disposable database plus its known journal sidecars.
    /// @return Success when every existing projection file is removed, or an actionable filesystem diagnostic.
    [[nodiscard]] core::Result<void> remove_projection_database_files() {
        connection_.reset();
        project_.reset();
        checkpoint_revision_ = core::Revision{0U};
        object_manifest_identity_ = empty_object_manifest_identity();
        if (database_location_.in_memory)
            return {};
        const std::array paths{path_, std::filesystem::path{path_.string() + "-wal"},
                               std::filesystem::path{path_.string() + "-shm"},
                               std::filesystem::path{path_.string() + "-journal"}};
        for (const auto& path : paths) {
            std::error_code error;
            static_cast<void>(std::filesystem::remove(path, error));
            if (error)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::io_failure,
                    "Unable to remove a disposable SQLite projection file",
                    "Close other project readers and verify write access to the project runtime directory."));
        }
        return {};
    }

    /// Upserts one direct listing row and its derived direct-flow reference in the active event transaction.
    /// @param event Owning committed event whose source and sequence define deterministic projection ordering.
    /// @param fields Escaped instruction snapshot fields from the active ListingStateChanged payload.
    /// @return Success after both row families change, or a checked payload/SQLite diagnostic.
    [[nodiscard]] core::Result<void> persist_listing_snapshot(
        const core::events::EventEnvelope& event, const std::map<std::string, std::string>& fields) {
        if (event.schema_version != core::events::listing_state_event_schema_version ||
            !core::events::has_supported_listing_state_fields_v2(fields))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Listing snapshot schema or field set is unsupported"));
        // Treat missing optional text as empty, while numeric fields below remain required and strictly parsed.
        const auto field = [&fields](std::string_view name) -> std::string {
            const auto found = fields.find(std::string{name});
            return found == fields.end() ? std::string{} : found->second;
        };
        const auto number = [&field](std::string_view name) -> core::Result<std::uint64_t> {
            const auto value = field(name);
            if (value.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Listing snapshot is missing numeric field " + std::string{name}));
            std::uint64_t parsed{};
            const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed);
            if (error != std::errc{} || end != value.data() + value.size())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Listing snapshot contains an invalid number"));
            return parsed;
        };
        auto address = number("address");
        auto length = number("length");
        if (!address || !length)
            return std::unexpected(!address ? address.error() : length.error());
        if (*length == 0U || *length > listing::instruction_chunk_maximum_instruction_length)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Listing snapshot instruction length is invalid"));
        const std::vector<SqliteParameter> values{
            field("id"), field("space"), sqlite_integer_or_text(std::to_string(*address)),
            sqlite_integer_or_text(std::to_string(*length)),
            field("mnemonic"), field("assembly"), field("bytes"), field("instruction_mask"),
            sqlite_integer_or_text(field("flow_kind")), sqlite_integer_or_text(field("flow_fallthrough")),
            sqlite_integer_or_text(field("flow_terminal")), sqlite_integer_or_text(field("flow_target")),
            sqlite_integer_or_text(field("pcode_count")), event.source_service};
        const auto written = connection_->execute_cached(
            "INSERT INTO instructions(entity_id,space,address,length,mnemonic,assembly,bytes,instruction_mask,"
            "flow_kind,flow_fallthrough,flow_terminal,flow_target,pcode_count,source_service) "
            "VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?) ON CONFLICT(entity_id) DO UPDATE SET space=excluded.space,"
            "address=excluded.address,length=excluded.length,mnemonic=excluded.mnemonic,assembly=excluded.assembly,"
            "bytes=excluded.bytes,instruction_mask=excluded.instruction_mask,flow_kind=excluded.flow_kind,"
            "flow_fallthrough=excluded.flow_fallthrough,flow_terminal=excluded.flow_terminal,"
            "flow_target=excluded.flow_target,pcode_count=excluded.pcode_count,source_service=excluded.source_service;",
            values);
        if (!written)
            return std::unexpected(written.error());
        return persist_listing_flow_reference(*connection_, field("space"), std::to_string(*address),
                                              field("flow_kind"), field("flow_target_space"), field("flow_target"),
                                              event.source_service,
                                              event.global_sequence);
    }

    /// Removes direct snapshots owned by one listing producer in an aligned scope and deletes their flow facts.
    /// @param owner Producer and address-space identity recorded by the chunk event.
    /// @param scope_start Inclusive aligned scope start.
    /// @param scope_end_inclusive Inclusive aligned scope end.
    /// @return Success after owned instruction and direct-flow rows are removed.
    [[nodiscard]] core::Result<void> clear_listing_producer_scope(const listing::ListingChunkScopeOwner& owner,
                                                                  std::uint64_t scope_start,
                                                                  std::uint64_t scope_end_inclusive) {
        // Every derived listing-flow fact is keyed by its source address. Delete that bounded address interval in
        // one indexed statement; loading and decoding the prior immutable chunk only to delete those same rows was
        // redundant work on every producer replacement.
        const auto source_space_id = ensure_reference_address_space_id(*connection_, owner.address_space);
        if (!source_space_id)
            return std::unexpected(source_space_id.error());
        const std::vector<SqliteParameter> flow_values{
            owner.producer_id, *source_space_id, packed_reference_address_key(scope_start),
            packed_reference_address_key(scope_end_inclusive)};
        const auto flows = connection_->execute_cached(
            "DELETE FROM references_projection WHERE producer_id='listing_flow_projection' AND provenance=? AND "
            "source_space_id=? AND source_address_key BETWEEN ? AND ?;",
            flow_values);
        if (!flows)
            return std::unexpected(flows.error());
        const auto signed_max = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (scope_end_inclusive <= signed_max) {
            const std::vector<SqliteParameter> instruction_values{owner.producer_id, owner.address_space,
                                                                  sqlite_integer_or_text(std::to_string(scope_start)),
                                                                  sqlite_integer_or_text(std::to_string(scope_end_inclusive))};
            const auto removed = connection_->execute_cached(
                "DELETE FROM instructions WHERE source_service=? AND space=? AND address BETWEEN ? AND ?;",
                instruction_values);
            if (!removed)
                return std::unexpected(removed.error());
            return {};
        }

        // Signed SQLite comparisons cannot order the upper unsigned address half, so this rare path uses exact keys.
        const std::vector<std::string> values{owner.producer_id, owner.address_space};
        const auto rows = connection_->query_text_rows(
            "SELECT entity_id,CAST(address AS TEXT) FROM instructions WHERE source_service=? AND space=?;", values);
        if (!rows)
            return std::unexpected(rows.error());
        for (const auto& row : *rows) {
            if (row.size() != 2U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Listing scope query returned an unexpected row shape"));
            std::uint64_t address{};
            const auto [end, error] = std::from_chars(row[1].data(), row[1].data() + row[1].size(), address);
            if (error != std::errc{} || end != row[1].data() + row[1].size())
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Listing scope query returned an invalid unsigned address"));
            if (address < scope_start || address > scope_end_inclusive)
                continue;
            const std::vector<SqliteParameter> delete_values{row[0]};
            const auto removed = connection_->execute_cached("DELETE FROM instructions WHERE entity_id=?;", delete_values);
            if (!removed)
                return std::unexpected(removed.error());
        }
        return {};
    }

    /// Applies one chunk object and its ownership row atomically with the event's SQLite checkpoint.
    /// @param event Committed listing publication or invalidation event from the authoritative event log.
    /// @return Success after compatibility rows and current scope ownership agree.
    /// Applies a large, bounded GZF listing batch through conflict-only replacement and set-oriented manifest writes.
    /// @param events Ordered events in one already bounded migration projection transaction.
    /// @return Handled listing events when the batch satisfies the fast-path invariants, or empty to use the general
    /// per-event reducer. Errors are returned only after eligibility is established and writes have begun.
    [[nodiscard]] core::Result<std::optional<std::vector<const core::events::EventEnvelope*>>>
    persist_migration_listing_chunk_batch(
        std::span<const core::events::EventEnvelope* const> events) {
        constexpr std::size_t minimum_listing_chunks{128U};
        constexpr std::size_t maximum_listing_chunks{4096U};
        constexpr std::size_t maximum_metadata_bytes{16U * 1024U * 1024U};
        constexpr std::size_t maximum_conflict_reductions{64U};
        constexpr std::size_t maximum_rows_per_statement{1024U};

        struct Chunk final {
            const core::events::EventEnvelope* event{};
            listing::ListingChunkEventMetadata metadata;
            std::string scope_start_text;
            std::string scope_start_key;
            std::string scope_end_text;
            std::string object_byte_length;
            std::string sequence_text;
            bool conflict{};
        };
        if (!migration_projection_cache_.active || !object_store_ || events.size() < minimum_listing_chunks)
            return std::optional<std::vector<const core::events::EventEnvelope*>>{};

        std::vector<Chunk> chunks;
        chunks.reserve(std::min(events.size(), maximum_listing_chunks));
        std::size_t metadata_bytes{};
        for (const auto* event : events) {
            if (event == nullptr)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Migration listing batch contains a null event"));
            // Namespace creation changes symbol/type path metadata, but cannot alter listing rows or flow edges. Keep
            // it out of the fallback gate so mixed function imports still publish thousands of chunks set-wise.
            if (event->event_type != "ListingChunkPublished" && event->event_type != "FunctionStateChanged" &&
                event->event_type != "DataObjectStateChanged" && event->event_type != "NamespaceCreated")
                return std::optional<std::vector<const core::events::EventEnvelope*>>{};
            if (event->event_type != "ListingChunkPublished")
                continue;
            if (chunks.size() >= maximum_listing_chunks)
                return std::optional<std::vector<const core::events::EventEnvelope*>>{};
            auto metadata = listing::decode_listing_chunk_event(*event);
            if (!metadata)
                return std::unexpected(metadata.error());
            if (!metadata->object)
                return std::optional<std::vector<const core::events::EventEnvelope*>>{};
            const auto added_bytes = metadata->owner.address_space.size() + metadata->owner.module_id.size() +
                                     metadata->owner.producer_id.size() + metadata->owner.candidate_identity.size() +
                                     metadata->input_digest.size() + metadata->decoder_fingerprint.size() +
                                     metadata->publication_identity.size() + metadata->object->object_id.value().size() +
                                     metadata->object->object_namespace.size() + event->source_service.size();
            if (added_bytes > maximum_metadata_bytes - std::min(metadata_bytes, maximum_metadata_bytes))
                return std::optional<std::vector<const core::events::EventEnvelope*>>{};
            metadata_bytes += added_bytes;
            chunks.push_back(Chunk{event, std::move(*metadata), {}, {}, {}, {}, {}, false});
        }
        if (chunks.size() < minimum_listing_chunks)
            return std::optional<std::vector<const core::events::EventEnvelope*>>{};

        const auto& common_owner = chunks.front().metadata.owner;
        std::unordered_set<std::string> publication_ids;
        publication_ids.reserve(chunks.size());
        std::vector<std::size_t> address_order(chunks.size());
        for (std::size_t index{}; index < chunks.size(); ++index) {
            auto& chunk = chunks[index];
            const auto& metadata = chunk.metadata;
            if (metadata.owner.address_space != common_owner.address_space ||
                metadata.owner.module_id != common_owner.module_id ||
                metadata.owner.producer_id != common_owner.producer_id ||
                metadata.scope_start % listing::instruction_chunk_scope_size != 0U ||
                metadata.scope_end_inclusive - metadata.scope_start + 1U != listing::instruction_chunk_scope_size ||
                !publication_ids.emplace(metadata.publication_identity).second)
                return std::optional<std::vector<const core::events::EventEnvelope*>>{};
            chunk.scope_start_text = std::to_string(metadata.scope_start);
            chunk.scope_start_key = padded_decimal(metadata.scope_start);
            chunk.scope_end_text = std::to_string(metadata.scope_end_inclusive);
            chunk.object_byte_length = std::to_string(metadata.object->byte_length);
            chunk.sequence_text = std::to_string(chunk.event->global_sequence);
            address_order[index] = index;
        }
        std::ranges::sort(address_order, [&](std::size_t left, std::size_t right) {
            return chunks[left].metadata.scope_start < chunks[right].metadata.scope_start;
        });
        for (std::size_t index = 1U; index < address_order.size(); ++index) {
            const auto& previous = chunks[address_order[index - 1U]].metadata;
            const auto& current = chunks[address_order[index]].metadata;
            if (previous.scope_end_inclusive >= current.scope_start)
                return std::optional<std::vector<const core::events::EventEnvelope*>>{};
        }

        // Check only the bounded address scopes in this batch. A project-wide owner scan (or orphan anti-join) here
        // made every migration batch revisit all previously published chunks as the listing grew.
        const auto variable_limit = std::max<std::size_t>(1U, connection_->variable_limit());
        if (variable_limit <= 12U)
            return std::optional<std::vector<const core::events::EventEnvelope*>>{};
        const auto scopes_per_query = std::max<std::size_t>(1U, (variable_limit - 12U) / 3U);
        std::unordered_set<std::uint64_t> existing_scope_starts;
        existing_scope_starts.reserve(chunks.size());
        for (std::size_t first{}; first < chunks.size(); first += scopes_per_query) {
            const auto count = std::min(scopes_per_query, chunks.size() - first);
            std::string placeholders;
            placeholders.reserve(count * 2U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    placeholders.push_back(',');
                placeholders.push_back('?');
            }
            const auto query =
                "SELECT scope_start,scope_start_key FROM listing_scopes WHERE project_id=? AND space=? AND "
                "module_id=? AND producer_id=? AND scope_start_key IN (" + placeholders + ") UNION "
                "SELECT scope_start,scope_start_key FROM listing_active_publications WHERE project_id=? AND space=? "
                "AND module_id=? AND producer_id=? AND scope_start_key IN (" + placeholders + ") UNION "
                "SELECT scope_start,'' FROM listing_chunk_scopes WHERE project_id=? AND space=? AND module_id=? AND "
                "producer_id=? AND scope_start IN (" + placeholders + ");";
            std::vector<std::string> values;
            values.reserve(12U + count * 3U);
            const auto append_owner = [&] {
                values.push_back(project_->value());
                values.push_back(common_owner.address_space);
                values.push_back(common_owner.module_id);
                values.push_back(common_owner.producer_id);
            };
            for (std::size_t table{}; table < 3U; ++table) {
                append_owner();
                for (std::size_t index{}; index < count; ++index) {
                    const auto& chunk = chunks[first + index];
                    values.push_back(table == 2U ? chunk.scope_start_text : chunk.scope_start_key);
                }
            }
            const auto matching_scope_rows = connection_->query_text_rows(query, values);
            if (!matching_scope_rows)
                return std::unexpected(matching_scope_rows.error());
            for (const auto& row : *matching_scope_rows) {
                if (row.size() != 2U)
                    return std::optional<std::vector<const core::events::EventEnvelope*>>{};
                std::uint64_t start{};
                const auto [end, error] = std::from_chars(row[0].data(), row[0].data() + row[0].size(), start);
                if (row[0].empty() || error != std::errc{} || end != row[0].data() + row[0].size() ||
                    start % listing::instruction_chunk_scope_size != 0U ||
                    (!row[1].empty() && row[1] != padded_decimal(start)))
                    return std::optional<std::vector<const core::events::EventEnvelope*>>{};
                existing_scope_starts.emplace(start);
            }
        }

        std::size_t conflict_count{};
        for (auto& chunk : chunks) {
            if (existing_scope_starts.contains(chunk.metadata.scope_start)) {
                chunk.conflict = true;
                ++conflict_count;
            }
        }
        if (conflict_count > maximum_conflict_reductions)
            return std::optional<std::vector<const core::events::EventEnvelope*>>{};

        // A migration into a project with direct ListingStateChanged snapshots may leave legacy flow rows outside the
        // chunk manifest. Keep the general reducer for that case. Prior chunk publish/unpublish events are safe: this
        // path checks current owner scopes in bounded batches and reduces every conflicting scope before bulk insert.
        if (!migration_listing_flow_replacement_safe_.value_or(false))
            return std::optional<std::vector<const core::events::EventEnvelope*>>{};

        telemetry::Span span{"storage.sqlite_projection.migration_listing_chunk_batch",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.sqlite.listing.batch.event_count", static_cast<std::int64_t>(chunks.size()));
        span.attribute("recode.storage.sqlite.listing.batch.conflict_reduction_count",
                       static_cast<std::int64_t>(conflict_count));
        span.attribute("recode.storage.sqlite.listing.batch.existing_scope_count",
                       static_cast<std::int64_t>(existing_scope_starts.size()));
        span.attribute("recode.storage.sqlite.listing.batch.metadata_bytes",
                       static_cast<std::int64_t>(metadata_bytes));
        span.attribute("recode.storage.sqlite.listing.batch.flow_replacement_mode",
                       "bounded_owner_scope_conflict_reduction");

        for (const auto& chunk : chunks) {
            if (chunk.conflict) {
                if (const auto replaced = persist_listing_chunk_event(*chunk.event); !replaced) {
                    span.fail(replaced.error(), "replace_conflicting_scope");
                    return std::unexpected(replaced.error());
                }
            }
        }

        MigrationListingFlowReferenceBatchWriter flow_writer{*connection_, false};
        double instruction_chunk_load_elapsed_ms{};
        double flow_record_processing_elapsed_ms{};
        std::uint64_t record_count{};
        std::vector<const core::events::EventEnvelope*> handled_events;
        handled_events.reserve(chunks.size());
        for (const auto& chunk_input : chunks) {
            handled_events.push_back(chunk_input.event);
            if (chunk_input.conflict)
                continue;
            const auto chunk_load_started = std::chrono::steady_clock::now();
            auto loaded = listing::load_instruction_chunk(*object_store_, *chunk_input.event);
            instruction_chunk_load_elapsed_ms += std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - chunk_load_started).count();
            if (!loaded) {
                span.fail(loaded.error(), "load_instruction_chunk");
                return std::unexpected(loaded.error());
            }
            const bool compact_flow_contract =
                (loaded->header().feature_flags & listing::instruction_chunk_feature_compact_flow_projection) != 0U;
            if (!compact_flow_contract) {
                const auto projected = persist_listing_chunk_event(*chunk_input.event);
                if (!projected) {
                    span.fail(projected.error(), "project_legacy_flow_chunk");
                    return std::unexpected(projected.error());
                }
                continue;
            }
            const auto flow_record_processing_started = std::chrono::steady_clock::now();
            for (const auto& record : loaded->records()) {
                const auto compact = listing::decode_listing_flow_projection_snapshot(
                    record, chunk_input.metadata.owner.address_space);
                if (!compact) {
                    span.fail(compact.error(), "decode_compact_flow_snapshot");
                    return std::unexpected(compact.error());
                }
                listing::ListingChunkFlowSnapshot flow;
                if (*compact)
                    flow = std::move(**compact);
                ListingFlowReferenceInput input{
                    .source_space = chunk_input.metadata.owner.address_space,
                    .source_address = record.address_offset,
                    .flow_kind = flow.kind,
                    .target = std::move(flow.target)};
                if (const auto appended = flow_writer.append(input, chunk_input.event->source_service,
                                                             chunk_input.event->global_sequence);
                    !appended) {
                    span.fail(appended.error(), "buffer_flow_reference");
                    return std::unexpected(appended.error());
                }
                ++record_count;
            }
            flow_record_processing_elapsed_ms += std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - flow_record_processing_started).count();
        }
        if (const auto flushed = flow_writer.finish(); !flushed) {
            span.fail(flushed.error(), "flush_flow_reference_batch");
            return std::unexpected(flushed.error());
        }

        std::vector<const Chunk*> writable_chunks;
        writable_chunks.reserve(chunks.size() - conflict_count);
        for (const auto& chunk : chunks)
            if (!chunk.conflict)
                writable_chunks.push_back(&chunk);

        const auto persist_multi_row_table = [&](std::string_view insert_prefix, std::size_t column_count,
                                                 std::string_view conflict_clause,
                                                 auto append_values) -> core::Result<void> {
            if (writable_chunks.empty())
                return {};
            const auto variable_limit = std::max<std::size_t>(1U, connection_->variable_limit());
            const auto rows_per_statement = std::max<std::size_t>(
                1U, std::min(maximum_rows_per_statement, variable_limit / column_count));
            for (std::size_t first{}; first < writable_chunks.size(); first += rows_per_statement) {
                const auto count = std::min(rows_per_statement, writable_chunks.size() - first);
                std::string sql{insert_prefix};
                sql.reserve(sql.size() + count * (column_count * 3U + 4U) + conflict_clause.size() + 1U);
                for (std::size_t row{}; row < count; ++row) {
                    if (row != 0U)
                        sql.push_back(',');
                    sql.push_back('(');
                    for (std::size_t column{}; column < column_count; ++column) {
                        if (column != 0U)
                            sql.push_back(',');
                        sql.push_back('?');
                    }
                    sql.push_back(')');
                }
                sql.append(conflict_clause);
                sql.push_back(';');
                std::vector<SqliteParameter> values;
                values.reserve(count * column_count);
                for (std::size_t row{}; row < count; ++row)
                    append_values(*writable_chunks[first + row], values);
                if (const auto inserted = connection_->execute_cached(sql, values); !inserted)
                    return std::unexpected(inserted.error());
            }
            return {};
        };
        const auto text = [](std::string_view value) { return SqliteParameter{SqliteTextView{value}}; };
        const auto project_text = SqliteTextView{project_->value()};
        const auto chunks_inserted = persist_multi_row_table(
            "INSERT INTO listing_chunks(project_id,publication_id,candidate_id,object_id,object_namespace,object_schema,"
            "object_byte_length,entry_count,publication_sequence) VALUES",
            9U,
            " ON CONFLICT(project_id,publication_id) DO UPDATE SET candidate_id=excluded.candidate_id,"
            "object_id=excluded.object_id,object_namespace=excluded.object_namespace,"
            "object_schema=excluded.object_schema,object_byte_length=excluded.object_byte_length,"
            "entry_count=excluded.entry_count,publication_sequence=excluded.publication_sequence",
            [&](const Chunk& chunk, std::vector<SqliteParameter>& values) {
                const auto& object = *chunk.metadata.object;
                values.emplace_back(project_text);
                values.emplace_back(text(chunk.metadata.publication_identity));
                values.emplace_back(text(chunk.metadata.owner.candidate_identity));
                values.emplace_back(text(object.object_id.value()));
                values.emplace_back(text(object.object_namespace));
                values.emplace_back(static_cast<std::int64_t>(object.schema_version));
                values.emplace_back(text(chunk.object_byte_length));
                values.emplace_back(static_cast<std::int64_t>(chunk.metadata.entry_count));
                values.emplace_back(sqlite_integer_or_text(chunk.sequence_text));
            });
        if (!chunks_inserted) {
            span.fail(chunks_inserted.error(), "bulk_insert_listing_chunks");
            return std::unexpected(chunks_inserted.error());
        }
        const auto scopes_inserted = persist_multi_row_table(
            "INSERT INTO listing_scopes(project_id,space,module_id,producer_id,scope_start,scope_start_key,scope_end,"
            "scope_version,visible,provenance) VALUES",
            10U,
            " ON CONFLICT(project_id,space,module_id,producer_id,scope_start) DO UPDATE SET "
            "scope_start_key=excluded.scope_start_key,scope_end=excluded.scope_end,"
            "scope_version=excluded.scope_version,visible=1,provenance=excluded.provenance",
            [&](const Chunk& chunk, std::vector<SqliteParameter>& values) {
                values.emplace_back(project_text);
                values.emplace_back(text(chunk.metadata.owner.address_space));
                values.emplace_back(text(chunk.metadata.owner.module_id));
                values.emplace_back(text(chunk.metadata.owner.producer_id));
                values.emplace_back(text(chunk.scope_start_text));
                values.emplace_back(text(chunk.scope_start_key));
                values.emplace_back(text(chunk.scope_end_text));
                values.emplace_back(sqlite_integer_or_text(chunk.sequence_text));
                values.emplace_back(std::int64_t{1});
                values.emplace_back(text(chunk.event->source_service));
            });
        if (!scopes_inserted) {
            span.fail(scopes_inserted.error(), "bulk_insert_listing_scopes");
            return std::unexpected(scopes_inserted.error());
        }
        const auto active_inserted = persist_multi_row_table(
            "INSERT INTO listing_active_publications(project_id,space,module_id,producer_id,candidate_id,scope_start,"
            "scope_start_key,publication_id) VALUES",
            8U,
            " ON CONFLICT(project_id,space,module_id,producer_id,candidate_id,scope_start) DO UPDATE SET "
            "scope_start_key=excluded.scope_start_key,publication_id=excluded.publication_id",
            [&](const Chunk& chunk, std::vector<SqliteParameter>& values) {
                values.emplace_back(project_text);
                values.emplace_back(text(chunk.metadata.owner.address_space));
                values.emplace_back(text(chunk.metadata.owner.module_id));
                values.emplace_back(text(chunk.metadata.owner.producer_id));
                values.emplace_back(text(chunk.metadata.owner.candidate_identity));
                values.emplace_back(text(chunk.scope_start_text));
                values.emplace_back(text(chunk.scope_start_key));
                values.emplace_back(text(chunk.metadata.publication_identity));
            });
        if (!active_inserted) {
            span.fail(active_inserted.error(), "bulk_insert_active_publications");
            return std::unexpected(active_inserted.error());
        }
        const auto owner_scopes_inserted = persist_multi_row_table(
            "INSERT INTO listing_chunk_scopes(project_id,space,module_id,producer_id,candidate_id,scope_start,scope_end,"
            "input_digest,decoder_fingerprint,object_id,object_namespace,object_schema,object_byte_length,entry_count,"
            "publication_id) VALUES",
            15U,
            " ON CONFLICT(project_id,space,module_id,producer_id,candidate_id,scope_start) DO UPDATE SET "
            "scope_end=excluded.scope_end,input_digest=excluded.input_digest,"
            "decoder_fingerprint=excluded.decoder_fingerprint,object_id=excluded.object_id,"
            "object_namespace=excluded.object_namespace,object_schema=excluded.object_schema,"
            "object_byte_length=excluded.object_byte_length,entry_count=excluded.entry_count,"
            "publication_id=excluded.publication_id",
            [&](const Chunk& chunk, std::vector<SqliteParameter>& values) {
                const auto& object = *chunk.metadata.object;
                values.emplace_back(project_text);
                values.emplace_back(text(chunk.metadata.owner.address_space));
                values.emplace_back(text(chunk.metadata.owner.module_id));
                values.emplace_back(text(chunk.metadata.owner.producer_id));
                values.emplace_back(text(chunk.metadata.owner.candidate_identity));
                values.emplace_back(text(chunk.scope_start_text));
                values.emplace_back(text(chunk.scope_end_text));
                values.emplace_back(text(chunk.metadata.input_digest));
                values.emplace_back(text(chunk.metadata.decoder_fingerprint));
                values.emplace_back(text(object.object_id.value()));
                values.emplace_back(text(object.object_namespace));
                values.emplace_back(static_cast<std::int64_t>(object.schema_version));
                values.emplace_back(text(chunk.object_byte_length));
                values.emplace_back(static_cast<std::int64_t>(chunk.metadata.entry_count));
                values.emplace_back(text(chunk.metadata.publication_identity));
            });
        if (!owner_scopes_inserted) {
            span.fail(owner_scopes_inserted.error(), "bulk_insert_listing_chunk_scopes");
            return std::unexpected(owner_scopes_inserted.error());
        }
        span.attribute("recode.storage.sqlite.listing.batch.instruction_count", static_cast<std::int64_t>(record_count));
        const auto flow_insert_elapsed_ms = flow_writer.insert_elapsed_ms();
        const auto flow_prepare_elapsed_ms = std::max(0.0, flow_record_processing_elapsed_ms - flow_insert_elapsed_ms);
        span.attribute("recode.storage.sqlite.listing.batch.flow_reference_count",
                       static_cast<std::int64_t>(flow_writer.persisted_flow_count()));
        span.attribute("recode.storage.sqlite.listing.batch.chunk_load_elapsed_ms", instruction_chunk_load_elapsed_ms);
        span.attribute("recode.storage.sqlite.listing.batch.flow_prepare_elapsed_ms", flow_prepare_elapsed_ms);
        span.attribute("recode.storage.sqlite.listing.batch.flow_insert_elapsed_ms", flow_insert_elapsed_ms);
        span.attribute("recode.storage.sqlite.listing.batch.flow_insert_statement_count",
                       static_cast<std::int64_t>(flow_writer.insert_statement_count()));
        telemetry::log_required(
            telemetry::Severity::info, "storage", "Migration Listing flow projection completed",
            std::array{telemetry::Field{"recode.storage.sqlite.listing.batch.instruction_count",
                                        static_cast<std::int64_t>(record_count)},
                       telemetry::Field{"recode.storage.sqlite.listing.batch.flow_reference_count",
                                        static_cast<std::int64_t>(flow_writer.persisted_flow_count())},
                       telemetry::Field{"recode.storage.sqlite.listing.batch.chunk_load_elapsed_ms",
                                        instruction_chunk_load_elapsed_ms},
                       telemetry::Field{"recode.storage.sqlite.listing.batch.flow_prepare_elapsed_ms",
                                        flow_prepare_elapsed_ms},
                       telemetry::Field{"recode.storage.sqlite.listing.batch.flow_insert_elapsed_ms",
                                        flow_insert_elapsed_ms},
                       telemetry::Field{"recode.storage.sqlite.listing.batch.flow_insert_statement_count",
                                        static_cast<std::int64_t>(flow_writer.insert_statement_count())}});
        span.result("bounded_bulk_publication");
        return std::optional<std::vector<const core::events::EventEnvelope*>>{std::move(handled_events)};
    }

    [[nodiscard]] core::Result<void> persist_listing_chunk_event(const core::events::EventEnvelope& event) {
        auto metadata = listing::decode_listing_chunk_event(event);
        if (!metadata)
            return std::unexpected(metadata.error());
        const bool unpublish = event.event_type == "ListingChunkUnpublished";
        if (const auto cleared = clear_listing_producer_scope(metadata->owner, metadata->scope_start,
                                                              metadata->scope_end_inclusive);
            !cleared)
            return cleared;
        std::string prior_publication_sql =
            "SELECT publication_id FROM listing_active_publications WHERE project_id=? AND space=? AND module_id=? "
            "AND producer_id=? AND scope_start_key=?";
        std::vector<std::string> prior_publication_values{
            project_->value(), metadata->owner.address_space, metadata->owner.module_id,
            metadata->owner.producer_id, padded_decimal(metadata->scope_start)};
        const auto prior_publications = connection_->query_text_rows(prior_publication_sql, prior_publication_values);
        if (!prior_publications)
            return std::unexpected(prior_publications.error());
        std::vector<std::string> retired_publications;
        retired_publications.reserve(prior_publications->size());
        for (const auto& row : *prior_publications) {
            if (row.size() != 1U || row.front().empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Listing active-publication cleanup returned a malformed publication identity"));
            retired_publications.push_back(row.front());
        }
        std::ranges::sort(retired_publications);
        retired_publications.erase(std::unique(retired_publications.begin(), retired_publications.end()),
                                   retired_publications.end());

        std::string active_delete_sql =
            "DELETE FROM listing_active_publications WHERE project_id=? AND space=? AND module_id=? AND producer_id=? "
            "AND scope_start_key BETWEEN ? AND ?";
        std::vector<SqliteParameter> active_delete_values{
            project_->value(), metadata->owner.address_space, metadata->owner.module_id, metadata->owner.producer_id,
            padded_decimal(metadata->scope_start), padded_decimal(metadata->scope_end_inclusive)};
        if (const auto removed = connection_->execute_cached(active_delete_sql, active_delete_values); !removed)
            return std::unexpected(removed.error());
        const std::vector<SqliteParameter> scope_visibility_values{
            sqlite_integer_or_text(std::to_string(event.global_sequence)), project_->value(), metadata->owner.address_space,
            metadata->owner.module_id, metadata->owner.producer_id, padded_decimal(metadata->scope_start),
            padded_decimal(metadata->scope_end_inclusive)};
        if (const auto updated = connection_->execute_cached(
                "UPDATE listing_scopes SET scope_version=?,visible=CASE WHEN EXISTS(SELECT 1 FROM "
                "listing_active_publications a WHERE a.project_id=listing_scopes.project_id AND "
                "a.space=listing_scopes.space AND a.module_id=listing_scopes.module_id AND "
                "a.producer_id=listing_scopes.producer_id AND a.scope_start=listing_scopes.scope_start) THEN 1 ELSE 0 END "
                "WHERE project_id=? AND space=? AND module_id=? AND producer_id=? AND scope_start_key BETWEEN ? AND ?;",
                scope_visibility_values);
            !updated)
            return std::unexpected(updated.error());
        std::string delete_sql =
            "DELETE FROM listing_chunk_scopes WHERE project_id=? AND space=? AND module_id=? AND producer_id=? AND "
            "scope_start=?";
        const std::vector<SqliteParameter> delete_values_base{
            project_->value(), metadata->owner.address_space, metadata->owner.module_id,
            metadata->owner.producer_id, std::to_string(metadata->scope_start)};
        const std::vector<SqliteParameter>& delete_values = delete_values_base;
        if (const auto removed = connection_->execute_cached(delete_sql, delete_values); !removed)
            return std::unexpected(removed.error());
        // Retire only publication rows detached by this exact scope transition. A project-wide anti-join here made
        // every chunk publication revisit all older chunks, turning a long import into cumulative O(C squared) work.
        constexpr std::size_t orphan_cleanup_batch_size{256U};
        for (std::size_t offset{}; offset < retired_publications.size(); offset += orphan_cleanup_batch_size) {
            const auto count = std::min(orphan_cleanup_batch_size, retired_publications.size() - offset);
            std::string placeholders;
            placeholders.reserve(count * 2U);
            std::vector<SqliteParameter> orphan_values;
            orphan_values.reserve(count + 1U);
            orphan_values.emplace_back(project_->value());
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    placeholders.push_back(',');
                placeholders.push_back('?');
                orphan_values.emplace_back(retired_publications[offset + index]);
            }
            const std::string orphan_sql =
                "DELETE FROM listing_chunks AS chunk WHERE chunk.project_id=? AND chunk.publication_id IN (" +
                placeholders + ") AND NOT EXISTS (SELECT 1 FROM listing_active_publications active WHERE "
                "active.project_id=chunk.project_id AND active.publication_id=chunk.publication_id);";
            if (const auto removed_orphans = connection_->execute_cached(orphan_sql, orphan_values); !removed_orphans)
                return std::unexpected(removed_orphans.error());
        }
        if (unpublish)
            return {};
        if (!object_store_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "SQLite replay cannot resolve an instruction chunk without its object store"));

        auto chunk = listing::load_instruction_chunk(*object_store_, event);
        if (!chunk)
            return std::unexpected(chunk.error());
        // Current chunks store flow as compact binary extension data. Only legacy chunks pay for decoding the complete
        // listing JSON snapshot; current boundaries and flow facts were serialized from the same Instruction.
        telemetry::Span flow_projection_span{"storage.sqlite.listing_flow_projection",
                                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                             "storage"};
        flow_projection_span.attribute("recode.storage.listing.record_count",
                                       static_cast<std::int64_t>(chunk->records().size()));
        std::vector<ListingFlowReferenceInput> flow_references;
        flow_references.reserve(chunk->records().size());
        std::size_t compact_flow_snapshot_count{};
        std::size_t legacy_json_snapshot_count{};
        const bool compact_flow_snapshot_contract =
            (chunk->header().feature_flags & listing::instruction_chunk_feature_compact_flow_projection) != 0U;
        for (const auto& record : chunk->records()) {
            const auto compact = listing::decode_listing_flow_projection_snapshot(
                record, metadata->owner.address_space);
            if (!compact) {
                flow_projection_span.fail(compact.error(), "decode_compact_flow_snapshot");
                return std::unexpected(compact.error());
            }
            listing::ListingChunkFlowSnapshot flow;
            if (*compact) {
                flow = std::move(**compact);
                ++compact_flow_snapshot_count;
            } else if (compact_flow_snapshot_contract) {
                // Under the declared compact-flow contract, a missing per-record extension means no direct edge.
                ++compact_flow_snapshot_count;
            } else {
                const auto snapshot = listing::listing_snapshot_payload(record);
                if (!snapshot) {
                    flow_projection_span.fail(snapshot.error(), "load_legacy_listing_snapshot");
                    return std::unexpected(snapshot.error());
                }
                const auto decoded = listing::decode_listing_snapshot(*snapshot, record.provenance);
                if (!decoded) {
                    flow_projection_span.fail(decoded.error(), "decode_legacy_listing_snapshot");
                    return std::unexpected(decoded.error());
                }
                if (decoded->key.address.space.name() != metadata->owner.address_space ||
                    decoded->key.address.offset != record.address_offset || decoded->length != record.length) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Chunk listing snapshot disagrees with its compact boundary record");
                    flow_projection_span.fail(error, "validate_legacy_listing_boundary");
                    return std::unexpected(error);
                }
                flow.kind = decoded->flow.kind;
                flow.target = decoded->flow.target;
                ++legacy_json_snapshot_count;
            }
            flow_references.push_back(ListingFlowReferenceInput{
                .source_space = metadata->owner.address_space,
                .source_address = record.address_offset,
                .flow_kind = flow.kind,
                .target = std::move(flow.target)});
        }
        flow_projection_span.attribute("recode.storage.listing.compact_flow_snapshot_count",
                                       static_cast<std::int64_t>(compact_flow_snapshot_count));
        flow_projection_span.attribute("recode.storage.listing.legacy_json_snapshot_count",
                                       static_cast<std::int64_t>(legacy_json_snapshot_count));
        flow_projection_span.result(legacy_json_snapshot_count == 0U ? "compact_flow_snapshots"
                                                                     : "legacy_json_fallback");
        if (const auto flow = persist_listing_flow_reference_batch(
                *connection_, flow_references, event.source_service, event.global_sequence);
            !flow)
            return flow;
        const auto& object = *metadata->object;
        const std::vector<SqliteParameter> chunk_values{
            project_->value(), metadata->publication_identity, metadata->owner.candidate_identity,
            object.object_id.value(), object.object_namespace, static_cast<std::int64_t>(object.schema_version),
            std::to_string(object.byte_length), static_cast<std::int64_t>(metadata->entry_count),
            sqlite_integer_or_text(std::to_string(event.global_sequence))};
        if (const auto stored_chunk = connection_->execute_cached(
                "INSERT INTO listing_chunks(project_id,publication_id,candidate_id,object_id,object_namespace,"
                "object_schema,object_byte_length,entry_count,publication_sequence) VALUES(?,?,?,?,?,?,?,?,?) "
                "ON CONFLICT(project_id,publication_id) DO UPDATE SET candidate_id=excluded.candidate_id,"
                "object_id=excluded.object_id,object_namespace=excluded.object_namespace,"
                "object_schema=excluded.object_schema,object_byte_length=excluded.object_byte_length,"
                "entry_count=excluded.entry_count,publication_sequence=excluded.publication_sequence;",
                chunk_values);
            !stored_chunk)
            return std::unexpected(stored_chunk.error());
        const std::vector<SqliteParameter> scope_manifest_values{
            project_->value(), metadata->owner.address_space, metadata->owner.module_id, metadata->owner.producer_id,
            std::to_string(metadata->scope_start), padded_decimal(metadata->scope_start),
            std::to_string(metadata->scope_end_inclusive), sqlite_integer_or_text(std::to_string(event.global_sequence)),
            std::int64_t{1}, event.source_service};
        if (const auto stored_scope = connection_->execute_cached(
                "INSERT INTO listing_scopes(project_id,space,module_id,producer_id,scope_start,scope_start_key,scope_end,"
                "scope_version,visible,provenance) VALUES(?,?,?,?,?,?,?,?,?,?) ON CONFLICT(project_id,space,module_id,"
                "producer_id,scope_start) DO UPDATE SET scope_start_key=excluded.scope_start_key,scope_end=excluded.scope_end,"
                "scope_version=excluded.scope_version,visible=1,provenance=excluded.provenance;",
                scope_manifest_values);
            !stored_scope)
            return std::unexpected(stored_scope.error());
        const std::vector<SqliteParameter> active_values{
            project_->value(), metadata->owner.address_space, metadata->owner.module_id,
            metadata->owner.producer_id, metadata->owner.candidate_identity, std::to_string(metadata->scope_start),
            padded_decimal(metadata->scope_start), metadata->publication_identity};
        if (const auto activated = connection_->execute_cached(
                "INSERT INTO listing_active_publications(project_id,space,module_id,producer_id,candidate_id,scope_start,"
                "scope_start_key,publication_id) VALUES(?,?,?,?,?,?,?,?) ON CONFLICT(project_id,space,module_id,producer_id,"
                "candidate_id,scope_start) DO UPDATE SET scope_start_key=excluded.scope_start_key,"
                "publication_id=excluded.publication_id;",
                active_values);
            !activated)
            return std::unexpected(activated.error());
        const std::vector<SqliteParameter> scope_values{
            project_->value(), metadata->owner.address_space, metadata->owner.module_id,
            metadata->owner.producer_id, metadata->owner.candidate_identity,
            std::to_string(metadata->scope_start), std::to_string(metadata->scope_end_inclusive),
            metadata->input_digest, metadata->decoder_fingerprint, object.object_id.value(),
            object.object_namespace, static_cast<std::int64_t>(object.schema_version),
            std::to_string(object.byte_length), static_cast<std::int64_t>(metadata->entry_count),
            metadata->publication_identity};
        const auto stored = connection_->execute_cached(
            "INSERT INTO listing_chunk_scopes(project_id,space,module_id,producer_id,candidate_id,scope_start,scope_end,"
            "input_digest,decoder_fingerprint,object_id,object_namespace,object_schema,object_byte_length,entry_count,"
            "publication_id) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?) ON CONFLICT(project_id,space,module_id,producer_id,"
            "candidate_id,scope_start) DO UPDATE SET scope_end=excluded.scope_end,input_digest=excluded.input_digest,"
            "decoder_fingerprint=excluded.decoder_fingerprint,object_id=excluded.object_id,"
            "object_namespace=excluded.object_namespace,object_schema=excluded.object_schema,"
            "object_byte_length=excluded.object_byte_length,entry_count=excluded.entry_count,"
            "publication_id=excluded.publication_id;",
            scope_values);
        if (!stored)
            return std::unexpected(stored.error());
        return {};
    }

    /// Persists one sparse instruction overlay or history-preserving active-state toggle.
    /// @param event Committed user event containing an address, candidate, operation, and optional replacement facts.
    /// @return Success after the indexed overlay row and dependent direct-flow fact are updated atomically.
    /// @pre The caller owns the event batch's SQLite write transaction.
    [[nodiscard]] core::Result<void> persist_instruction_override(const core::events::EventEnvelope& event) {
        if (event.source_service != "user" || event.aggregate_kind != "instruction_overlay")
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Instruction override event has an unexpected producer or aggregate"));
        const auto fields = core::events::decode_fields(event.payload);
        const auto field = [&](std::string_view name) -> std::string {
            const auto found = fields.find(std::string{name});
            return found == fields.end() ? std::string{} : found->second;
        };
        const auto operation = field("operation");
        const auto override_id = field("override_id");
        const auto target_override_id = field("target_override_id");
        if (override_id.empty() || override_id.size() > 256U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Instruction override event has an invalid stable identity"));

        if (operation == "revert" || operation == "restore") {
            if (target_override_id.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Instruction override toggle has no target identity"));
            const std::vector<std::string> target_values{project_->value(), target_override_id};
            const auto targets = connection_->query_text_rows(
                "SELECT space,address,address_key,module_id,candidate_id,operation,payload,base_producer_id,"
                "base_candidate_id,base_publication_id FROM "
                "listing_instruction_overlays WHERE project_id=? AND override_id=?;",
                target_values);
            if (!targets)
                return std::unexpected(targets.error());
            if (targets->size() != 1U || targets->front().size() != 10U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Instruction override history target does not exist"));
            const auto active_value = operation == "restore" ? std::int64_t{1} : std::int64_t{0};
            const std::vector<SqliteParameter> update_values{
                active_value, sqlite_integer_or_text(std::to_string(event.global_sequence)), project_->value(),
                target_override_id};
            if (const auto updated = connection_->execute_cached(
                    "UPDATE listing_instruction_overlays SET active=?,event_sequence=? "
                    "WHERE project_id=? AND override_id=?;",
                    update_values);
                !updated)
                return std::unexpected(updated.error());
            if (targets->front()[5] == "replace" || targets->front()[5] == "undefine")
                return persist_selected_overlay_flow(
                    targets->front()[0], targets->front()[1], targets->front()[3], targets->front()[7],
                    targets->front()[8], targets->front()[9], event.global_sequence);
            return {};
        }

        const auto number = [&](std::string_view name) -> core::Result<std::uint64_t> {
            const auto text = field(name);
            std::uint64_t value{};
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
            if (text.empty() || error != std::errc{} || end != text.data() + text.size())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Instruction override contains an invalid numeric field"));
            return value;
        };
        const auto address = number("address");
        const auto context_count = number("context_count");
        const auto space = field("space");
        const auto module_id = field("module_id");
        const auto base_producer_id = field("base_producer_id");
        const auto base_candidate_id = field("base_candidate_id");
        const auto candidate_id = field("candidate_id");
        const auto base_publication_id = field("base_publication_id");
        if (!address || !context_count || space.empty() || module_id.empty() || base_producer_id.empty() ||
            base_candidate_id.empty() || candidate_id.empty() ||
            (operation != "replace" && operation != "undefine" && operation != "set_mask" &&
             operation != "set_context") || candidate_id != base_candidate_id)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Instruction override event has malformed target metadata"));

        constexpr auto scope_size = listing::instruction_chunk_scope_size;
        const auto scope_start = *address - (*address % scope_size);
        const std::vector<std::string> base_values{
            project_->value(), space, module_id, base_producer_id, base_candidate_id, std::to_string(scope_start)};
        const auto base_rows = connection_->query_text_rows(
            "SELECT publication_id FROM listing_active_publications WHERE project_id=? AND space=? AND module_id=? "
            "AND producer_id=? AND candidate_id=? AND scope_start=?;",
            base_values);
        if (!base_rows)
            return std::unexpected(base_rows.error());
        if (base_rows->size() != 1U || base_rows->front().size() != 1U ||
            (!base_publication_id.empty() && base_rows->front().front() != base_publication_id))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "Instruction override base publication is no longer active",
                "Refresh the candidate list and retry the edit against its current base publication."));

        const auto instruction_payload = field("instruction");
        if (operation == "replace") {
            auto instruction = listing::decode_listing_snapshot(instruction_payload, "user");
            if (!instruction || instruction->key.address.space.name() != space || instruction->key.address.offset != *address ||
                instruction->length == 0U || instruction->bytes.size() != instruction->length)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Instruction override snapshot does not match its target"));
        } else if (!instruction_payload.empty()) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Non-replacement instruction override contains a snapshot"));
        }

        const auto mask_hex = field("instruction_mask");
        if (operation == "set_mask" && (mask_hex.empty() || (mask_hex.size() % 2U) != 0U))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Instruction mask override is empty or malformed"));
        std::set<std::string> context_names;
        if (context_count.value() > 256U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Instruction context override contains too many values"));
        for (std::uint64_t index = 0U; index < *context_count; ++index) {
            const auto name = field("context." + std::to_string(index) + ".name");
            const auto value = field("context." + std::to_string(index) + ".value");
            std::uint64_t parsed_value{};
            const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed_value);
            if (name.empty() || name.size() > 256U || value.empty() || error != std::errc{} ||
                end != value.data() + value.size() || !context_names.insert(name).second)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Instruction context override contains an invalid or duplicate value"));
        }
        if (operation == "set_context" && *context_count == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Processor context overrides must contain named values"));

        const auto address_key = padded_decimal(*address);
        const std::vector<SqliteParameter> insert_values{
            project_->value(), space, module_id, std::to_string(*address), address_key, candidate_id,
            base_producer_id, base_candidate_id, base_rows->front().front(), override_id, operation,
            std::int64_t{1}, std::int64_t{0},
            sqlite_integer_or_text(std::to_string(event.global_sequence)), event.payload};
        const auto inserted = connection_->execute_cached(
                "INSERT INTO listing_instruction_overlays(project_id,space,module_id,address,address_key,candidate_id,"
                "base_producer_id,base_candidate_id,base_publication_id,override_id,operation,active,is_alternative,"
                "event_sequence,payload) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?) "
                "ON CONFLICT(project_id,override_id) DO UPDATE SET active=1,event_sequence=excluded.event_sequence "
                "WHERE listing_instruction_overlays.payload=excluded.payload;",
                insert_values);
        if (!inserted)
            return std::unexpected(inserted.error());
        if (*inserted == 0)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "Instruction override identity is already assigned to a different event payload"));

        if (operation == "replace" || operation == "undefine")
            return persist_selected_overlay_flow(space, std::to_string(*address), module_id, base_producer_id,
                                                 base_candidate_id, base_rows->front().front(),
                                                 event.global_sequence);
        return {};
    }

    /// Rebuilds the direct-flow fact from one immutable base instruction and its active sparse edits.
    /// @param space Exact address-space name containing the instruction candidate.
    /// @param address Unsigned decimal instruction start used by the listing and reference indexes.
    /// @param module_id Module whose candidate publication is the overlay's base.
    /// @param producer_id Immutable producer owning the base candidate.
    /// @param candidate_id Immutable identity of the sole publication that owns the edited address.
    /// @param publication_id Exact base publication identity validated for the overlay.
    /// @param sequence Event sequence recorded on the derived direct-flow fact.
    /// @return Success after restoring the flow row, or an object, SQLite, or corruption diagnostic.
    [[nodiscard]] core::Result<void> persist_selected_overlay_flow(std::string_view space, std::string_view address,
                                                                   std::string_view module_id,
                                                                   std::string_view producer_id,
                                                                   std::string_view candidate_id,
                                                                   std::string_view publication_id,
                                                                   std::uint64_t sequence) {
        const std::vector<std::string> publication_values{project_->value(), std::string{publication_id}};
        const auto objects = connection_->query_text_rows(
            "SELECT object_id,object_namespace,object_schema,object_byte_length FROM listing_chunks "
            "WHERE project_id=? AND publication_id=?;",
            publication_values);
        if (!objects)
            return std::unexpected(objects.error());
        if (objects->size() != 1U || objects->front().size() != 4U || !object_store_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Instruction overlay base object is missing"));
        std::uint64_t schema{};
        std::uint64_t byte_length{};
        const auto [schema_end, schema_error] = std::from_chars(
            objects->front()[2].data(), objects->front()[2].data() + objects->front()[2].size(), schema);
        const auto [length_end, length_error] = std::from_chars(
            objects->front()[3].data(), objects->front()[3].data() + objects->front()[3].size(), byte_length);
        if (schema_error != std::errc{} || schema_end != objects->front()[2].data() + objects->front()[2].size() ||
            length_error != std::errc{} || length_end != objects->front()[3].data() + objects->front()[3].size() ||
            schema == 0U || schema > std::numeric_limits<std::uint32_t>::max() || byte_length == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Instruction overlay base object metadata is malformed"));
        const objects::ObjectReference reference{objects::ObjectId{objects->front()[0]}, objects->front()[1],
                                                  static_cast<std::uint32_t>(schema), byte_length};
        // Verify content identity during the full read instead of scanning the immutable object twice.
        const auto bytes = object_store_->read_range(reference, 0U, byte_length);
        if (!bytes)
            return std::unexpected(bytes.error());
        const auto encoded = std::span{reinterpret_cast<const std::byte*>(bytes->data()), bytes->size()};
        auto chunk = listing::InstructionChunk::deserialize(encoded);
        if (!chunk)
            return std::unexpected(chunk.error());
        std::uint64_t parsed_address{};
        const auto [address_end, address_error] =
            std::from_chars(address.data(), address.data() + address.size(), parsed_address);
        if (address.empty() || address_error != std::errc{} || address_end != address.data() + address.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Instruction overlay has an invalid address"));
        const auto base_record = std::ranges::find_if(chunk->records(), [&](const auto& record) {
            return record.address_offset == parsed_address &&
                   (record.candidate_identity.empty() ? chunk->header().candidate_identity
                                                      : record.candidate_identity) == candidate_id;
        });
        if (base_record == chunk->records().end() || chunk->header().module_id != module_id ||
            chunk->header().producer_id != producer_id || chunk->header().candidate_identity != candidate_id ||
            chunk->header().address_space.name() != space)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Instruction overlay base candidate is absent from its chunk"));
        const auto base_payload = listing::listing_snapshot_payload(*base_record);
        if (!base_payload)
            return std::unexpected(base_payload.error());
        auto base_instruction = listing::decode_listing_snapshot(*base_payload, chunk->header().producer_id);
        if (!base_instruction)
            return std::unexpected(base_instruction.error());

        struct FlowState final {
            /// Whether the sole instruction is visible.
            bool visible{};
            /// Decoded instruction flow from the latest active replacement.
            core::FlowInfo flow;
            /// Source service preserved by the base record or assigned by the user replacement.
            std::string provenance;
        };
        FlowState state{true, base_instruction->flow, base_record->provenance};
        const std::vector<std::string> overlay_values{project_->value(), std::string{space}, std::string{module_id},
                                                      std::string{address}, std::string{producer_id},
                                                      std::string{candidate_id}, std::string{publication_id}};
        const auto overlays = connection_->query_text_rows(
            "SELECT candidate_id,operation,event_sequence,payload FROM listing_instruction_overlays WHERE "
            "project_id=? AND space=? AND module_id=? AND address=? AND base_producer_id=? AND "
            "base_candidate_id=? AND base_publication_id=? AND active=1 ORDER BY event_sequence;",
            overlay_values);
        if (!overlays)
            return std::unexpected(overlays.error());
        for (const auto& row : *overlays) {
            if (row.size() != 4U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Instruction overlay flow row has an unexpected shape"));
            if (row[0] != candidate_id)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Instruction overlay changed its publication identity"));
            if (row[1] == "replace") {
                const auto fields = core::events::decode_fields(row[3]);
                const auto instruction = fields.find("instruction");
                if (instruction == fields.end())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Instruction flow override has no snapshot"));
                auto decoded = listing::decode_listing_snapshot(instruction->second, "user");
                if (!decoded)
                    return std::unexpected(decoded.error());
                state.flow = decoded->flow;
                state.provenance = "user";
                state.visible = true;
            } else if (row[1] == "undefine") {
                state.visible = false;
            } else if (row[1] != "set_mask" && row[1] != "set_context") {
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Instruction flow override has an unknown operation"));
            }
        }

        if (!state.visible)
            return persist_listing_flow_reference(*connection_, space, address, "0", {}, {}, "user", sequence);
        const auto& flow = state.flow;
        const auto kind = std::to_string(std::to_underlying(flow.kind));
        const auto target_space = flow.target ? std::string{flow.target->space.name()} : std::string{};
        const auto target = flow.target ? std::to_string(flow.target->offset) : std::string{};
        return persist_listing_flow_reference(*connection_, space, address, kind, target_space, target,
                                              state.provenance, sequence);
    }

    /// @pre An active SQLite transaction exists; the batch owner rolls back when this function returns an error.
    /// Applies homogeneous function batches with set-oriented SQLite writes instead of issuing index SQL per function.
    /// @param events Ordered function events already written to the canonical event history in this transaction.
    /// @return Success after all current function rows and indexes are replaced atomically, or a validation/SQL error.
    [[nodiscard]] core::Result<void> persist_function_projection_batch(
        std::span<const detail::DecodedProjectionEvent> events) {
        struct BodyRangeRow final {
            std::string space;
            std::string start;
            std::string end;
            std::uint64_t ordinal{};
            std::string entity_id;
            std::string event_id;
            std::string sequence_key;
        };
        struct FunctionRow final {
            std::string entity_id;
            std::string space;
            std::uint64_t entry{};
            std::uint64_t end{};
            std::string name;
            std::string name_space;
            std::string namespace_id;
            bool external{};
            bool undefined{};
            std::string status;
            std::string source_service;
            std::string event_id;
            std::string sequence_key;
            std::string created_key;
            std::string signature_id;
            std::vector<std::string> type_references;
            std::vector<BodyRangeRow> ranges;
        };
        if (events.empty())
            return {};

        const auto parse_number = [](std::string_view value) -> std::optional<std::uint64_t> {
            std::uint64_t parsed{};
            const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed);
            if (value.empty() || error != std::errc{} || end != value.data() + value.size())
                return std::nullopt;
            return parsed;
        };
        std::vector<FunctionRow> rows;
        rows.reserve(events.size());
        std::unordered_map<std::string, std::size_t> row_by_identity;
        row_by_identity.reserve(events.size());
        for (const auto& decoded_event : events) {
            const auto* event = decoded_event.envelope;
            if (event == nullptr || event->event_type != "FunctionStateChanged" ||
                event->aggregate_kind != "function")
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Function projection batch contains a non-function event"));
            const auto& fields = decoded_event.fields;
            if (!core::events::has_supported_function_event_schema(event->schema_version, fields))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Function event schema or field set is unsupported"));
            const auto field = [&fields](std::string_view key) -> std::string_view {
                const auto found = fields.find(std::string{key});
                return found == fields.end() ? std::string_view{} : found->second;
            };
            FunctionRow row;
            row.entity_id = field("id");
            row.space = field("space");
            const auto entry = parse_number(field("entry"));
            const auto end = parse_number(field("end"));
            const auto range_count = parse_number(field("body_range_count"));
            const auto source_name = field("source_name").empty() ? field("name") : field("source_name");
            row.name = core::source_symbol_identifier(source_name);
            row.name_space = field("namespace");
            row.namespace_id = field("namespace_id");
            const auto external = field("external");
            row.external = external == "1";
            const auto undefined = field("is_undefined");
            row.undefined = undefined == "1";
            row.status = field("status");
            row.source_service = event->source_service;
            row.event_id = event->event_id.value();
            row.sequence_key = padded_decimal(event->global_sequence);
            row.created_key = padded_decimal(event->created_at);
            const auto has_signature = field("has_signature");
            row.signature_id = field("signature_id");
            if (row.entity_id.empty() || row.entity_id != event->aggregate_id || row.space.empty() || row.name.empty() ||
                row.name_space.empty() != row.namespace_id.empty() ||
                (external != "0" && external != "1") ||
                !entry || !end || !range_count || *range_count > fields.size() ||
                (has_signature == "1" ? row.signature_id.size() != 64U
                                       : has_signature != "0" || !row.signature_id.empty()))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Function projection batch contains invalid identity or fields"));
            if (has_signature == "1") {
                std::set<std::string, std::less<>> referenced_type_ids;
                const auto return_type = field("signature.return_type");
                if (!return_type.empty())
                    referenced_type_ids.emplace(return_type);
                const auto parameter_count = parse_number(field("signature.parameter_count"));
                if (!parameter_count || *parameter_count > 4096U)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Function signature contains an invalid parameter count for type-reference indexing"));
                for (std::uint64_t ordinal{}; ordinal < *parameter_count; ++ordinal) {
                    const auto parameter_type = field("signature.parameter." + std::to_string(ordinal) + ".type");
                    if (!parameter_type.empty())
                        referenced_type_ids.emplace(parameter_type);
                }
                row.type_references.assign(referenced_type_ids.begin(), referenced_type_ids.end());
            }
            row.entry = *entry;
            row.end = *end;
            row.ranges.reserve(static_cast<std::size_t>(*range_count));
            for (std::uint64_t ordinal{}; ordinal < *range_count; ++ordinal) {
                const auto prefix = "body_range." + std::to_string(ordinal) + ".";
                const auto range_space = field(prefix + "start_space");
                const auto range_end_space = field(prefix + "end_space");
                const auto start = parse_number(field(prefix + "start"));
                const auto range_end = parse_number(field(prefix + "end"));
                if (!start || !range_end || *start > *range_end || range_space != row.space ||
                    range_end_space != row.space)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Function range index received an invalid address range"));
                row.ranges.push_back(BodyRangeRow{row.space, padded_decimal(*start), padded_decimal(*range_end),
                                                   ordinal, row.entity_id, row.event_id, row.sequence_key});
            }
            const auto [found, inserted] = row_by_identity.emplace(row.entity_id, rows.size());
            if (inserted)
                rows.push_back(std::move(row));
            else
                rows[found->second] = std::move(row); // Current indexes must point to the latest event in the batch.
        }

        const auto variable_limit = std::max<std::size_t>(1U, connection_->variable_limit());
        const auto execute_rows = [&](std::string_view prefix, std::string_view suffix, std::size_t column_count,
                                      const std::vector<SqliteParameter>& parameters) -> core::Result<void> {
            if (column_count == 0U || parameters.size() % column_count != 0U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure, "Function batch has an invalid SQL row shape"));
            const auto total_rows = parameters.size() / column_count;
            const auto rows_per_statement = std::max<std::size_t>(1U, variable_limit / column_count);
            for (std::size_t first_row{}; first_row < total_rows;) {
                const auto row_count = std::min(rows_per_statement, total_rows - first_row);
                std::string sql{prefix};
                sql.reserve(prefix.size() + row_count * (column_count * 2U + 3U) + suffix.size());
                for (std::size_t row{}; row < row_count; ++row) {
                    if (row != 0U)
                        sql.push_back(',');
                    sql.push_back('(');
                    for (std::size_t column{}; column < column_count; ++column) {
                        if (column != 0U)
                            sql.push_back(',');
                        sql.push_back('?');
                    }
                    sql.push_back(')');
                }
                sql.append(suffix);
                const auto first_parameter = first_row * column_count;
                const auto parameter_count = row_count * column_count;
                if (const auto written = connection_->execute_cached(
                        sql, std::span<const SqliteParameter>{parameters}.subspan(first_parameter, parameter_count));
                    !written)
                    return std::unexpected(written.error());
                first_row += row_count;
            }
            return {};
        };
        const auto delete_index_rows = [&](std::string_view table) -> core::Result<void> {
            const auto ids_per_statement = variable_limit > 1U ? variable_limit - 1U : 1U;
            for (std::size_t first{}; first < rows.size(); first += ids_per_statement) {
                const auto count = std::min(ids_per_statement, rows.size() - first);
                std::string sql{"DELETE FROM "};
                sql.append(table);
                sql.append(" WHERE project_id=? AND entity_id IN (");
                std::vector<SqliteParameter> values;
                values.reserve(count + 1U);
                values.emplace_back(project_->value());
                for (std::size_t index{}; index < count; ++index) {
                    if (index != 0U)
                        sql.push_back(',');
                    sql.push_back('?');
                    values.emplace_back(rows[first + index].entity_id);
                }
                sql.append(");");
                if (const auto removed = connection_->execute_cached(sql, values); !removed)
                    return std::unexpected(removed.error());
            }
            return {};
        };
        for (const auto table : {"function_current_by_entry", "function_current_by_name",
                                 "function_current_by_range", "function_current_prototypes"})
            if (const auto removed = delete_index_rows(table); !removed)
                return removed;
        const auto ids_per_reference_delete = std::max<std::size_t>(1U, variable_limit - 1U);
        for (std::size_t first{}; first < rows.size(); first += ids_per_reference_delete) {
            const auto count = std::min(ids_per_reference_delete, rows.size() - first);
            std::string sql{
                "DELETE FROM current_type_references WHERE project_id=? AND owner_kind='function' AND owner_id IN ("};
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql.push_back('?');
            }
            sql += ");";
            std::vector<SqliteParameter> values;
            values.reserve(count + 1U);
            values.emplace_back(SqliteTextView{project_->value()});
            for (std::size_t index{}; index < count; ++index)
                values.emplace_back(SqliteTextView{rows[first + index].entity_id});
            if (const auto removed = connection_->execute_cached(sql, values); !removed)
                return std::unexpected(removed.error());
        }

        std::vector<SqliteParameter> functions;
        std::vector<SqliteParameter> current_events;
        std::vector<SqliteParameter> names;
        std::vector<SqliteParameter> entries;
        std::vector<SqliteParameter> prototypes;
        std::vector<SqliteParameter> type_reference_rows;
        std::vector<SqliteParameter> ranges;
        functions.reserve(rows.size() * 8U);
        current_events.reserve(rows.size() * 6U);
        names.reserve(rows.size() * 9U);
        entries.reserve(rows.size() * 7U);
        prototypes.reserve(rows.size() * 5U);
        for (const auto& row : rows) {
            detail::append_sqlite_parameters(functions, SqliteTextView{row.entity_id}, SqliteTextView{row.space},
                                     sqlite_integer_or_text(row.entry), sqlite_integer_or_text(row.end),
                                     SqliteTextView{row.name}, SqliteTextView{row.status},
                                     SqliteTextView{row.source_service}, static_cast<std::int64_t>(row.undefined));
            detail::append_sqlite_parameters(current_events, SqliteTextView{project_->value()},
                                     SqliteTextView{"function"}, SqliteTextView{row.entity_id},
                                     SqliteTextView{row.event_id}, SqliteTextView{row.sequence_key},
                                     SqliteTextView{row.created_key});
            detail::append_sqlite_parameters(names, SqliteTextView{project_->value()}, SqliteTextView{row.entity_id},
                                     SqliteTextView{row.name}, SqliteTextView{row.name_space},
                                     SqliteTextView{row.namespace_id}, static_cast<std::int64_t>(row.external),
                                     static_cast<std::int64_t>(row.undefined),
                                     SqliteTextView{row.event_id},
                                     SqliteTextView{row.sequence_key});
            detail::append_sqlite_parameters(entries, SqliteTextView{project_->value()}, SqliteTextView{row.space},
                                     padded_decimal(row.entry), padded_decimal(row.end),
                                     SqliteTextView{row.entity_id}, SqliteTextView{row.event_id},
                                     SqliteTextView{row.sequence_key});
            detail::append_sqlite_parameters(prototypes, SqliteTextView{project_->value()}, SqliteTextView{row.entity_id},
                                     SqliteTextView{row.signature_id}, SqliteTextView{row.event_id},
                                     SqliteTextView{row.sequence_key});
            for (const auto& referenced_type_id : row.type_references)
                detail::append_sqlite_parameters(type_reference_rows, SqliteTextView{project_->value()},
                                                 SqliteTextView{"function"}, SqliteTextView{row.entity_id},
                                                 SqliteTextView{referenced_type_id});
            for (const auto& range : row.ranges)
                detail::append_sqlite_parameters(ranges, SqliteTextView{project_->value()}, SqliteTextView{range.space},
                                         SqliteTextView{range.start}, SqliteTextView{range.end},
                                         sqlite_integer_or_text(range.ordinal), SqliteTextView{range.entity_id},
                                         SqliteTextView{range.event_id}, SqliteTextView{range.sequence_key});
        }
        if (const auto written = execute_rows(
                "INSERT INTO functions(entity_id,space,entry_address,end_address,name,status,source_service,undefined) VALUES ",
                " ON CONFLICT(entity_id) DO UPDATE SET space=excluded.space,entry_address=excluded.entry_address,"
                "end_address=excluded.end_address,name=excluded.name,status=excluded.status,"
                "source_service=excluded.source_service,undefined=excluded.undefined;", 8U, functions);
            !written)
            return written;
        if (const auto written = execute_rows(
                "INSERT INTO current_entity_events(project_id,aggregate_kind,entity_id,event_id,sequence_key,created_key) VALUES ",
                " ON CONFLICT(project_id,aggregate_kind,entity_id) DO UPDATE SET event_id=excluded.event_id,"
                "sequence_key=excluded.sequence_key,created_key=excluded.created_key;", 6U, current_events);
            !written)
            return written;
        if (const auto written = execute_rows(
                "INSERT INTO function_current_by_name(project_id,entity_id,name,namespace,namespace_id,external,is_undefined,event_id,sequence_key) VALUES ",
                " ON CONFLICT(project_id,entity_id) DO UPDATE SET name=excluded.name,namespace=excluded.namespace,"
                "namespace_id=excluded.namespace_id,external=excluded.external,"
                "is_undefined=excluded.is_undefined,event_id=excluded.event_id,sequence_key=excluded.sequence_key;", 9U, names);
            !written)
            return written;
        if (const auto written = execute_rows(
                "INSERT INTO function_current_by_entry(project_id,space,entry_key,end_key,entity_id,event_id,sequence_key) VALUES ",
                " ON CONFLICT(project_id,space,entry_key,entity_id) DO UPDATE SET end_key=excluded.end_key,"
                "event_id=excluded.event_id,sequence_key=excluded.sequence_key;", 7U, entries);
            !written)
            return written;
        if (const auto written = execute_rows(
                "INSERT INTO function_current_prototypes(project_id,entity_id,signature_id,event_id,sequence_key) VALUES ",
                " ON CONFLICT(project_id,entity_id) DO UPDATE SET signature_id=excluded.signature_id,"
                "event_id=excluded.event_id,sequence_key=excluded.sequence_key;", 5U, prototypes);
            !written)
            return written;
        if (const auto written = execute_rows(
                "INSERT OR IGNORE INTO current_type_references(project_id,owner_kind,owner_id,type_id) VALUES ",
                ";", 4U, type_reference_rows);
            !written)
            return written;
        return execute_rows(
            "INSERT INTO function_current_by_range(project_id,space,start_key,end_key,range_ordinal,entity_id,event_id,sequence_key) VALUES ",
            " ON CONFLICT(project_id,entity_id,range_ordinal) DO UPDATE SET space=excluded.space,start_key=excluded.start_key,"
            "end_key=excluded.end_key,event_id=excluded.event_id,sequence_key=excluded.sequence_key;", 8U, ranges);
    }

    /// @pre An active SQLite transaction exists; the batch owner rolls back when this function returns an error.
    /// Applies homogeneous symbol batches with set-oriented current-row and revision-index writes.
    /// @param events Ordered symbol events already written to canonical event history in this transaction.
    /// @return Success after current symbols and their query pointers are replaced atomically.
    [[nodiscard]] core::Result<void> persist_symbol_projection_batch(
        std::span<const detail::DecodedProjectionEvent> events) {
        struct SymbolRow final {
            std::string id;
            std::string address_space;
            std::string address;
            std::string name;
            std::string name_space;
            std::string namespace_id;
            std::string source_name;
            std::string source_name_base;
            std::string source_name_suffix;
            std::string comment;
            std::string priority;
            std::string kind;
            std::string source;
            std::string global_search_text;
            std::string event_id;
            std::string sequence_key;
            std::string created_key;
        };
        if (events.empty())
            return {};
        std::vector<SymbolRow> rows;
        rows.reserve(events.size());
        std::unordered_map<std::string, std::size_t> row_by_identity;
        row_by_identity.reserve(events.size());
        for (const auto& decoded_event : events) {
            const auto* event = decoded_event.envelope;
            if (event == nullptr || event->event_type != "SymbolStateChanged" ||
                !core::events::has_supported_symbol_event_schema(event->schema_version, decoded_event.fields) ||
                event->aggregate_kind != "symbol")
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Symbol projection batch contains a non-symbol event"));
            const auto& fields = decoded_event.fields;
            const auto field = [&fields](std::string_view key) -> std::string_view {
                const auto found = fields.find(std::string{key});
                return found == fields.end() ? std::string_view{} : found->second;
            };
            SymbolRow row;
            row.id = field("id");
            row.address_space = field("address_space");
            row.address = field("address");
            row.name_space = field("namespace");
            row.namespace_id = field("namespace_id");
            row.source_name = field("source_name").empty() ? std::string{field("name")}
                                                              : std::string{field("source_name")};
            row.source_name_base = field("source_name_base").empty()
                                       ? core::source_symbol_identifier(row.source_name)
                                       : std::string{field("source_name_base")};
            std::uint32_t name_suffix{};
            if (!field("source_name_suffix").empty()) {
                const auto suffix = field("source_name_suffix");
                const auto [end, error] = std::from_chars(suffix.data(), suffix.data() + suffix.size(), name_suffix);
                if (error != std::errc{} || end != suffix.data() + suffix.size())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Symbol collision suffix is invalid"));
            }
            row.name = name_suffix == 0U
                           ? row.source_name_base
                           : core::source_symbol_collision_identifier(row.source_name_base, name_suffix);
            if (row.source_name.empty() || row.source_name_base.empty() ||
                (name_suffix != 0U &&
                 row.name != core::source_symbol_collision_identifier(row.source_name_base, name_suffix)))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Symbol collision metadata is inconsistent with its name"));
            row.source_name_suffix = std::to_string(name_suffix);
            row.comment = field("comment");
            row.priority = field("priority");
            row.kind = field("kind");
            row.source = field("source");
            row.event_id = event->event_id.value();
            row.sequence_key = padded_decimal(event->global_sequence);
            row.created_key = padded_decimal(event->created_at);
            if (row.id.empty() || row.id != event->aggregate_id || row.name.empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Symbol projection batch contains an invalid identity or name"));
            std::uint64_t numeric_address{};
            if (!row.address.empty()) {
                const auto [end, error] =
                    std::from_chars(row.address.data(), row.address.data() + row.address.size(), numeric_address);
                if (error != std::errc{} || end != row.address.data() + row.address.size())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Symbol address cannot be indexed for Global Search"));
            }
            row.global_search_text = row.id + " " + row.name + " " + row.name_space;
            if (!row.name_space.empty())
                row.global_search_text += " " + row.name_space + "::" + row.name;
            if (!row.comment.empty())
                row.global_search_text += " " + row.comment;
            if (!row.address.empty())
                row.global_search_text += " " + row.address + " " + std::format("0x{:X}", numeric_address);
            const auto [found, inserted] = row_by_identity.emplace(row.id, rows.size());
            if (inserted)
                rows.push_back(std::move(row));
            else
                rows[found->second] = std::move(row); // The last event in sequence owns the current symbol row.
        }

        const auto variable_limit = std::max<std::size_t>(1U, connection_->variable_limit());
        const auto execute_rows = [&](std::string_view prefix, std::string_view suffix, std::size_t column_count,
                                      const std::vector<SqliteParameter>& parameters) -> core::Result<void> {
            if (column_count == 0U || parameters.size() % column_count != 0U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure, "Symbol batch has an invalid SQL row shape"));
            const auto total_rows = parameters.size() / column_count;
            const auto rows_per_statement = std::max<std::size_t>(1U, std::min<std::size_t>(4096U,
                                                                                             variable_limit / column_count));
            for (std::size_t first_row{}; first_row < total_rows;) {
                const auto row_count = std::min(rows_per_statement, total_rows - first_row);
                std::string sql{prefix};
                sql.reserve(prefix.size() + row_count * (column_count * 2U + 3U) + suffix.size());
                for (std::size_t row{}; row < row_count; ++row) {
                    if (row != 0U)
                        sql.push_back(',');
                    sql.push_back('(');
                    for (std::size_t column{}; column < column_count; ++column) {
                        if (column != 0U)
                            sql.push_back(',');
                        sql.push_back('?');
                    }
                    sql.push_back(')');
                }
                sql.append(suffix);
                const auto first_parameter = first_row * column_count;
                const auto parameter_count = row_count * column_count;
                if (const auto written = connection_->execute_cached(
                        sql, std::span<const SqliteParameter>{parameters}.subspan(first_parameter, parameter_count));
                    !written)
                    return std::unexpected(written.error());
                first_row += row_count;
            }
            return {};
        };

        std::vector<SqliteParameter> symbol_rows;
        std::vector<SqliteParameter> current_event_rows;
        std::vector<SqliteParameter> global_symbol_rows;
        std::vector<SqliteParameter> non_global_symbol_ids;
        symbol_rows.reserve(rows.size() * 14U);
        current_event_rows.reserve(rows.size() * 6U);
        global_symbol_rows.reserve(rows.size() * 7U);
        non_global_symbol_ids.reserve(rows.size());
        for (const auto& row : rows) {
            detail::append_sqlite_parameters(symbol_rows, SqliteTextView{row.id}, SqliteTextView{row.address_space},
                                     sqlite_integer_or_text(row.address), SqliteTextView{row.name},
                                     SqliteTextView{row.name_space}, SqliteTextView{row.namespace_id},
                                     sqlite_integer_or_text(row.priority),
                                     SqliteTextView{row.kind}, SqliteTextView{row.source},
                                     SqliteTextView{row.comment}, SqliteTextView{row.global_search_text},
                                     SqliteTextView{row.source_name}, SqliteTextView{row.source_name_base},
                                     sqlite_integer_or_text(row.source_name_suffix));
            detail::append_sqlite_parameters(
                current_event_rows, SqliteTextView{project_->value()}, SqliteTextView{"symbol"}, SqliteTextView{row.id},
                SqliteTextView{row.event_id}, SqliteTextView{row.sequence_key}, SqliteTextView{row.created_key});
            if (row.kind == "data" && !row.address.empty()) {
                detail::append_sqlite_parameters(
                    global_symbol_rows, SqliteTextView{row.id}, SqliteTextView{row.name},
                    SqliteTextView{row.source_name}, SqliteTextView{row.source_name_base},
                    sqlite_integer_or_text(row.source_name_suffix), SqliteTextView{row.address_space},
                    sqlite_integer_or_text(row.address));
            } else {
                non_global_symbol_ids.emplace_back(SqliteTextView{row.id});
            }
        }
        const auto symbol_rows_per_statement =
            std::max<std::size_t>(1U, std::min<std::size_t>(4096U, variable_limit / 14U));
        for (std::size_t first{}; first < rows.size();) {
            const auto count = std::min(symbol_rows_per_statement, rows.size() - first);
            std::string sql{
                "INSERT INTO "
                "symbols(entity_id,space,address,name,namespace,namespace_id,priority,kind,source,comment,global_search_text,"
                "source_name,source_name_base,source_name_suffix) "
                "VALUES "};
            sql.reserve(sql.size() + count * 24U + 230U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql.append("(?,?,NULLIF(?,''),?,?,?,?,?,?,?,?,?,?,?)");
            }
            sql.append(
                " ON CONFLICT(entity_id) DO UPDATE SET "
                "space=excluded.space,address=excluded.address,name=excluded.name,"
                "namespace=excluded.namespace,namespace_id=excluded.namespace_id,priority=excluded.priority,"
                "kind=excluded.kind,source=excluded.source,"
                "comment=excluded.comment,global_search_text=excluded.global_search_text,"
                "source_name=excluded.source_name,source_name_base=excluded.source_name_base,"
                "source_name_suffix=excluded.source_name_suffix;");
            const auto written = connection_->execute_cached(
                sql, std::span<const SqliteParameter>{symbol_rows}.subspan(first * 14U, count * 14U));
            if (!written)
                return std::unexpected(written.error());
            first += count;
        }
        const auto global_symbol_rows_per_statement =
            std::max<std::size_t>(1U, std::min<std::size_t>(4096U, variable_limit / 7U));
        for (std::size_t first{}; first < global_symbol_rows.size() / 7U;) {
            const auto total_rows = global_symbol_rows.size() / 7U;
            const auto count = std::min(global_symbol_rows_per_statement, total_rows - first);
            std::string sql{
                "INSERT INTO global_symbol_names(entity_id,name,source_name,source_name_base,source_name_suffix,space,"
                "address) VALUES "};
            sql.reserve(sql.size() + count * 18U + 180U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql.append("(?,?,?,?,?,?,?)");
            }
            sql.append(
                " ON CONFLICT(entity_id) DO UPDATE SET name=excluded.name,source_name=excluded.source_name,"
                "source_name_base=excluded.source_name_base,source_name_suffix=excluded.source_name_suffix,"
                "space=excluded.space,address=excluded.address;");
            if (const auto written = connection_->execute_cached(
                    sql, std::span<const SqliteParameter>{global_symbol_rows}.subspan(first * 7U, count * 7U));
                !written)
                return std::unexpected(written.error());
            first += count;
        }
        if (const auto removed = execute_rows(
                "WITH removed(id) AS (VALUES ", ") DELETE FROM global_symbol_names WHERE entity_id IN (SELECT id FROM removed);",
                1U, non_global_symbol_ids);
            !removed)
            return removed;
        if (const auto current_events = execute_rows(
            "INSERT INTO current_entity_events(project_id,aggregate_kind,entity_id,event_id,sequence_key,created_key) VALUES ",
            " ON CONFLICT(project_id,aggregate_kind,entity_id) DO UPDATE SET event_id=excluded.event_id,"
            "sequence_key=excluded.sequence_key,created_key=excluded.created_key;",
            6U, current_event_rows); !current_events)
            return current_events;
        std::vector<std::string> symbol_search_ids;
        symbol_search_ids.reserve(rows.size());
        for (const auto& row : rows)
            symbol_search_ids.push_back(row.id);
        return flush_symbol_search_fts(symbol_search_ids, search_index_batch_size);
    }

    /// @pre An active SQLite transaction exists; the batch owner rolls back when this function returns an error.
    /// Applies typed-data rows, current-event pointers, and string-search postings with bounded set-oriented writes.
    /// @param events Ordered typed-data state and tombstone events already written to canonical history.
    /// @return Success after each identity's final event has atomically replaced its rows and query indexes.
    [[nodiscard]] core::Result<void> persist_data_object_projection_batch(
        std::span<const detail::DecodedProjectionEvent> events) {
        struct DataObjectRow final {
            std::string id;
            std::string space;
            std::string start;
            std::string start_key;
            std::string end;
            std::string end_key;
            std::string type_state;
            std::string type;
            std::string display;
            std::string value_state;
            std::string value;
            std::string read_only;
            std::string aligned;
            std::string string_value;
            std::string selection;
            std::string provenance;
            std::string event_id;
            std::string sequence_key;
            std::string created_key;
        };
        if (events.empty())
            return {};

        // Batch replay can contain a state change followed by a tombstone (or a later re-add) for one identity.
        // Reduce the bounded input batch to its last event before writing so deferred upserts cannot resurrect rows.
        std::vector<const detail::DecodedProjectionEvent*> latest_events;
        latest_events.reserve(events.size());
        std::unordered_map<std::string, std::size_t> latest_event_by_identity;
        latest_event_by_identity.reserve(events.size());
        for (const auto& decoded_event : events) {
            const auto* event = decoded_event.envelope;
            if (event == nullptr || event->aggregate_kind != "data_object")
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Typed-data projection batch contains a non-data event"));
            const auto& fields = decoded_event.fields;
            const auto id = fields.find("id");
            if (id == fields.end() || id->second.empty() || id->second != event->aggregate_id)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Typed-data projection batch contains an invalid identity"));
            if (event->event_type == "DataObjectStateChanged") {
                if (event->schema_version != core::events::data_object_event_schema_version ||
                    !core::events::has_supported_data_object_event_fields_v1(fields))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Typed-data event schema or field set is unsupported"));
            } else if (event->event_type == "DataObjectRemoved") {
                if (event->schema_version != core::events::data_object_event_schema_version ||
                    !core::events::has_supported_data_object_removed_fields_v1(fields))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Typed-data tombstone schema or fields are unsupported"));
            } else {
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Typed-data projection batch contains an unsupported event"));
            }
            const auto [found, inserted] = latest_event_by_identity.emplace(id->second, latest_events.size());
            if (inserted)
                latest_events.push_back(&decoded_event);
            else
                latest_events[found->second] = &decoded_event;
        }

        const auto parse_address = [](std::string_view value) -> std::optional<std::uint64_t> {
            std::uint64_t address{};
            const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), address);
            if (value.empty() || error != std::errc{} || end != value.data() + value.size())
                return std::nullopt;
            return address;
        };
        std::vector<DataObjectRow> rows;
        std::vector<std::string> removed_ids;
        std::vector<std::string> affected_ids;
        rows.reserve(latest_events.size());
        removed_ids.reserve(latest_events.size());
        affected_ids.reserve(latest_events.size());
        for (const auto* decoded_event : latest_events) {
            const auto* event = decoded_event->envelope;
            const auto& fields = decoded_event->fields;
            const auto field = [&fields](std::string_view key) -> std::string_view {
                const auto found = fields.find(std::string{key});
                return found == fields.end() ? std::string_view{} : found->second;
            };
            const auto id = std::string{field("id")};
            affected_ids.push_back(id);
            if (event->event_type == "DataObjectRemoved") {
                removed_ids.push_back(id);
                continue;
            }

            DataObjectRow row;
            row.id = id;
            row.space = field("start_space");
            row.start = field("start");
            row.end = field("end");
            const auto start = parse_address(row.start);
            const auto end = parse_address(row.end);
            if (row.space.empty() || !start || !end || *start > *end || field("end_space") != row.space)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Typed-data projection batch contains an invalid range"));
            row.start_key = padded_decimal(*start);
            row.end_key = padded_decimal(*end);
            row.type_state = field("type_state");
            row.type = field("type");
            row.display = field("display");
            row.value_state = field("value_state");
            row.value = field("value");
            row.read_only = field("read_only");
            row.aligned = field("aligned");
            row.string_value = field("string_value");
            row.selection = field("selection");
            row.provenance = field("provenance");
            row.event_id = event->event_id.value();
            row.sequence_key = padded_decimal(event->global_sequence);
            row.created_key = padded_decimal(event->created_at);
            rows.push_back(std::move(row));
        }

        const auto variable_limit = std::max<std::size_t>(1U, connection_->variable_limit());
        const auto ids_per_statement = std::max<std::size_t>(
            1U, std::min<std::size_t>(512U, variable_limit > 1U ? variable_limit - 1U : 1U));
        const auto make_placeholders = [](std::size_t count) {
            std::string placeholders;
            placeholders.reserve(count * 2U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    placeholders.push_back(',');
                placeholders.push_back('?');
            }
            return placeholders;
        };
        const auto execute_id_batches = [&](std::string_view prefix, const std::vector<std::string>& ids,
                                            std::string_view suffix) -> core::Result<void> {
            for (std::size_t first{}; first < ids.size();) {
                const auto count = std::min(ids_per_statement, ids.size() - first);
                std::string sql{prefix};
                sql += make_placeholders(count);
                sql.append(suffix);
                const std::vector<std::string> values(
                    ids.begin() + static_cast<std::ptrdiff_t>(first),
                    ids.begin() + static_cast<std::ptrdiff_t>(first + count));
                if (const auto written = connection_->execute_cached(sql, values); !written)
                    return std::unexpected(written.error());
                first += count;
            }
            return {};
        };
        if (const auto removed = execute_id_batches(
                "DELETE FROM data_object_string_search_fts WHERE rowid IN (SELECT rowid FROM data_objects WHERE entity_id IN (",
                affected_ids, ") AND string_value=1 AND (display<>'' OR value<>''));");
            !removed)
            return removed;

        std::vector<SqliteParameter> data_rows;
        std::vector<SqliteParameter> current_event_rows;
        data_rows.reserve(rows.size() * 16U);
        current_event_rows.reserve(rows.size() * 6U);
        std::vector<std::string> state_ids;
        state_ids.reserve(rows.size());
        for (const auto& row : rows) {
            state_ids.push_back(row.id);
            detail::append_sqlite_parameters(data_rows, SqliteTextView{row.id}, SqliteTextView{row.space},
                                             sqlite_integer_or_text(row.start), SqliteTextView{row.start_key},
                                             sqlite_integer_or_text(row.end), SqliteTextView{row.end_key},
                                             sqlite_integer_or_text(row.type_state), SqliteTextView{row.type},
                                             SqliteTextView{row.display}, sqlite_integer_or_text(row.value_state),
                                             SqliteTextView{row.value}, sqlite_integer_or_text(row.read_only),
                                             sqlite_integer_or_text(row.aligned), sqlite_integer_or_text(row.string_value),
                                             sqlite_integer_or_text(row.selection), SqliteTextView{row.provenance});
            detail::append_sqlite_parameters(current_event_rows, SqliteTextView{project_->value()},
                                             SqliteTextView{"data_object"}, SqliteTextView{row.id},
                                             SqliteTextView{row.event_id}, SqliteTextView{row.sequence_key},
                                             SqliteTextView{row.created_key});
        }
        const auto upsert_rows = [&](std::string_view prefix, std::string_view suffix, std::size_t column_count,
                                     const std::vector<SqliteParameter>& values) -> core::Result<void> {
            const auto total_rows = values.size() / column_count;
            const auto rows_per_statement = std::max<std::size_t>(
                1U, std::min<std::size_t>(512U, variable_limit / column_count));
            for (std::size_t first{}; first < total_rows;) {
                const auto count = std::min(rows_per_statement, total_rows - first);
                std::string sql{prefix};
                sql.reserve(prefix.size() + count * (column_count * 2U + 3U) + suffix.size());
                for (std::size_t row{}; row < count; ++row) {
                    if (row != 0U)
                        sql.push_back(',');
                    sql.push_back('(');
                    for (std::size_t column{}; column < column_count; ++column) {
                        if (column != 0U)
                            sql.push_back(',');
                        sql.push_back('?');
                    }
                    sql.push_back(')');
                }
                sql.append(suffix);
                const auto first_parameter = first * column_count;
                const auto parameter_count = count * column_count;
                if (const auto written = connection_->execute_cached(
                        sql, std::span<const SqliteParameter>{values}.subspan(first_parameter, parameter_count));
                    !written)
                    return std::unexpected(written.error());
                first += count;
            }
            return {};
        };
        if (const auto inserted = upsert_rows(
                "INSERT INTO data_objects(entity_id,space,start_address,start_key,end_address,end_key,type_state,type,"
                "display,value_state,value,read_only,aligned,string_value,selection,provenance) VALUES ",
                " ON CONFLICT(entity_id) DO UPDATE SET space=excluded.space,start_address=excluded.start_address,"
                "start_key=excluded.start_key,end_address=excluded.end_address,end_key=excluded.end_key,"
                "type_state=excluded.type_state,type=excluded.type,display=excluded.display,value_state=excluded.value_state,"
                "value=excluded.value,read_only=excluded.read_only,aligned=excluded.aligned,"
                "string_value=excluded.string_value,selection=excluded.selection,provenance=excluded.provenance;",
                16U, data_rows);
            !inserted)
            return inserted;
        if (const auto indexed = execute_id_batches(
                "INSERT INTO data_object_string_search_fts(rowid,display,value) SELECT rowid,display,value FROM data_objects "
                "WHERE entity_id IN (",
                state_ids, ") AND string_value=1 AND (display<>'' OR value<>'');");
            !indexed)
            return indexed;
        if (const auto indexed = upsert_rows(
                "INSERT INTO current_entity_events(project_id,aggregate_kind,entity_id,event_id,sequence_key,created_key) VALUES ",
                " ON CONFLICT(project_id,aggregate_kind,entity_id) DO UPDATE SET event_id=excluded.event_id,"
                "sequence_key=excluded.sequence_key,created_key=excluded.created_key;",
                6U, current_event_rows);
            !indexed)
            return indexed;

        for (std::size_t first{}; first < removed_ids.size();) {
            const auto count = std::min(ids_per_statement, removed_ids.size() - first);
            const std::span<const std::string> page{removed_ids.data() + first, count};
            const auto placeholders = make_placeholders(count);
            std::string data_sql{"DELETE FROM data_objects WHERE entity_id IN ("};
            data_sql += placeholders;
            data_sql.push_back(')');
            if (const auto deleted = connection_->execute_cached(data_sql, page); !deleted)
                return std::unexpected(deleted.error());

            std::string current_sql{
                "DELETE FROM current_entity_events WHERE project_id=? AND aggregate_kind='data_object' AND entity_id IN ("};
            current_sql += placeholders;
            current_sql.push_back(')');
            std::vector<SqliteParameter> current_values;
            current_values.reserve(count + 1U);
            current_values.emplace_back(SqliteTextView{project_->value()});
            for (const auto& id : page)
                current_values.emplace_back(SqliteTextView{id});
            if (const auto deleted = connection_->execute_cached(current_sql, current_values); !deleted)
                return std::unexpected(deleted.error());
            first += count;
        }
        return {};
    }

    /// @pre An active SQLite transaction exists; the batch owner rolls back when this function returns an error.
    /// Replaces type rows and search documents with bounded set-oriented SQLite writes.
    /// @param events Ordered complete type events already written to the canonical event history.
    /// @param search_document_count Receives the number of current type and field search documents inserted.
    /// @return Success after the latest type state and its Global Search documents are committed.
    [[nodiscard]] core::Result<void> persist_type_projection_batch(
        std::span<const detail::DecodedProjectionEvent> events, std::uint64_t& search_document_count) {
        struct TypeRow final {
            std::string id;
            const detail::DecodedProjectionEvent* latest_event{};
            std::string name;
        };
        if (events.empty())
            return {};
        search_document_count = 0U;
        std::vector<TypeRow> types;
        types.reserve(events.size());
        std::unordered_map<std::string, std::size_t> type_by_id;
        type_by_id.reserve(events.size());
        for (const auto& decoded_event : events) {
            const auto* event = decoded_event.envelope;
            if (event == nullptr || event->event_type != "TypeStateChanged" || event->aggregate_kind != "type")
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Type projection batch contains a non-type event"));
            const auto& fields = decoded_event.fields;
            if (!core::events::has_supported_type_event_schema(event->schema_version, fields))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Type event schema or field set is unsupported"));
            const auto id = fields.find("id");
            if (id == fields.end() || id->second.empty() || id->second != event->aggregate_id)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Type projection batch has an invalid entity identity"));
            const auto [found, inserted] = type_by_id.emplace(id->second, types.size());
            if (inserted)
                types.push_back(TypeRow{id->second, &decoded_event});
            else
                types[found->second].latest_event = &decoded_event;
        }

        for (auto& type : types) {
            const auto& fields = type.latest_event->fields;
            const auto source_name_field = fields.find("source_name");
            const auto& source_name = source_name_field == fields.end() || source_name_field->second.empty()
                                          ? fields.at("name")
                                          : source_name_field->second;
            const auto kind = core::events::parse_data_type_kind(fields.at("kind"));
            if (!kind)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Type event contains an unknown kind"));
            type.name = core::events::source_data_type_identifier(source_name, *kind);
        }

        const auto variable_limit = std::max<std::size_t>(1U, connection_->variable_limit());
        const auto ids_per_statement = std::max<std::size_t>(1U, variable_limit > 1U ? variable_limit - 1U : 1U);
        const auto placeholders = [](std::size_t count) {
            std::string value;
            value.reserve(count * 2U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    value.push_back(',');
                value.push_back('?');
            }
            return value;
        };
        std::vector<std::string> type_ids;
        type_ids.reserve(types.size());
        for (const auto& type : types)
            type_ids.push_back(type.id);
        for (std::size_t first{}; first < type_ids.size(); first += ids_per_statement) {
            const auto count = std::min(ids_per_statement, type_ids.size() - first);
            const auto values_begin = type_ids.begin() + static_cast<std::ptrdiff_t>(first);
            const auto values_end = values_begin + static_cast<std::ptrdiff_t>(count);
            std::vector<std::string> values;
            values.reserve(count + 1U);
            values.push_back(project_->value());
            values.insert(values.end(), values_begin, values_end);
            std::string delete_fts{
                "DELETE FROM data_type_search_fts WHERE rowid IN (SELECT rowid FROM data_type_search_documents "
                "WHERE project_id=? AND type_id IN ("};
            delete_fts += placeholders(count);
            delete_fts += "));";
            if (const auto removed = connection_->execute_cached(delete_fts, values); !removed)
                return std::unexpected(removed.error());
            std::string delete_documents{
                "DELETE FROM data_type_search_documents WHERE project_id=? AND type_id IN ("};
            delete_documents += placeholders(count);
            delete_documents += ");";
            if (const auto removed = connection_->execute_cached(delete_documents, values); !removed)
                return std::unexpected(removed.error());
            std::string delete_references{
                "DELETE FROM current_type_references WHERE project_id=? AND owner_kind='type' AND owner_id IN ("};
            delete_references += placeholders(count);
            delete_references += ");";
            if (const auto removed = connection_->execute_cached(delete_references, values); !removed)
                return std::unexpected(removed.error());
        }

        const auto execute_rows = [&](std::string_view prefix, std::string_view suffix, std::size_t column_count,
                                      const std::vector<SqliteParameter>& values) -> core::Result<void> {
            if (column_count == 0U || values.size() % column_count != 0U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure, "Type batch has an invalid SQL row shape"));
            const auto total_rows = values.size() / column_count;
            const auto rows_per_statement = std::max<std::size_t>(1U, variable_limit / column_count);
            for (std::size_t first{}; first < total_rows;) {
                const auto row_count = std::min(rows_per_statement, total_rows - first);
                std::string sql{prefix};
                for (std::size_t row{}; row < row_count; ++row) {
                    if (row != 0U)
                        sql.push_back(',');
                    sql.push_back('(');
                    for (std::size_t column{}; column < column_count; ++column) {
                        if (column != 0U)
                            sql.push_back(',');
                        sql.push_back('?');
                    }
                    sql.push_back(')');
                }
                sql.append(suffix);
                const auto first_parameter = first * column_count;
                const auto parameter_count = row_count * column_count;
                if (const auto written = connection_->execute_cached(
                        sql, std::span<const SqliteParameter>{values}.subspan(first_parameter, parameter_count));
                    !written)
                    return std::unexpected(written.error());
                first += row_count;
            }
            return {};
        };

        std::vector<SqliteParameter> type_rows;
        std::vector<SqliteParameter> current_event_rows;
        std::vector<SqliteParameter> type_reference_rows;
        type_rows.reserve(types.size() * 6U);
        current_event_rows.reserve(types.size() * 6U);
        for (const auto& type : types) {
            const auto& event = *type.latest_event->envelope;
            const auto& fields = type.latest_event->fields;
            std::uint64_t size{};
            const auto& size_text = fields.at("size");
            const auto [size_end, size_error] = std::from_chars(
                size_text.data(), size_text.data() + size_text.size(), size);
            if (size_text.empty() || size_error != std::errc{} || size_end != size_text.data() + size_text.size())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Type event contains an invalid size"));
            detail::append_sqlite_parameters(type_rows, SqliteTextView{type.id}, SqliteTextView{type.name},
                                     SqliteTextView{fields.at("kind")}, sqlite_integer_or_text(size), std::string{},
                                     sqlite_integer_or_text(event.global_sequence));
            detail::append_sqlite_parameters(current_event_rows, SqliteTextView{project_->value()}, SqliteTextView{"type"},
                                     SqliteTextView{type.id}, SqliteTextView{event.event_id.value()},
                                     padded_decimal(event.global_sequence), padded_decimal(event.created_at));
            std::set<std::string, std::less<>> referenced_type_ids;
            const auto element_type = fields.find("element_type");
            if (element_type != fields.end() && !element_type->second.empty())
                referenced_type_ids.emplace(element_type->second);
            const auto field_count = static_cast<std::uint64_t>(std::stoull(fields.at("field_count")));
            for (std::uint64_t ordinal{}; ordinal < field_count; ++ordinal) {
                const auto field_type = fields.find("field." + std::to_string(ordinal) + ".type_id");
                if (field_type != fields.end() && !field_type->second.empty())
                    referenced_type_ids.emplace(field_type->second);
            }
            if (fields.at("has_signature") == "1") {
                const auto return_type = fields.find("signature.return_type");
                if (return_type != fields.end() && !return_type->second.empty())
                    referenced_type_ids.emplace(return_type->second);
                const auto parameter_count = static_cast<std::uint64_t>(
                    std::stoull(fields.at("signature.parameter_count")));
                for (std::uint64_t ordinal{}; ordinal < parameter_count; ++ordinal) {
                    const auto parameter_type = fields.find(
                        "signature.parameter." + std::to_string(ordinal) + ".type_id");
                    if (parameter_type != fields.end() && !parameter_type->second.empty())
                        referenced_type_ids.emplace(parameter_type->second);
                }
            }
            for (const auto& referenced_type_id : referenced_type_ids)
                detail::append_sqlite_parameters(type_reference_rows, SqliteTextView{project_->value()},
                                                 SqliteTextView{"type"}, SqliteTextView{type.id},
                                                 SqliteTextView{referenced_type_id});
        }
        if (const auto written = execute_rows(
                "INSERT INTO data_types(entity_id,name,kind,size,payload,revision) VALUES ",
                " ON CONFLICT(entity_id) DO UPDATE SET name=excluded.name,kind=excluded.kind,size=excluded.size,"
                "payload=excluded.payload,revision=excluded.revision;", 6U, type_rows);
            !written)
            return written;
        if (const auto written = execute_rows(
                "INSERT INTO current_entity_events(project_id,aggregate_kind,entity_id,event_id,sequence_key,created_key) VALUES ",
                " ON CONFLICT(project_id,aggregate_kind,entity_id) DO UPDATE SET event_id=excluded.event_id,"
                "sequence_key=excluded.sequence_key,created_key=excluded.created_key;", 6U, current_event_rows);
            !written)
            return written;
        if (const auto written = execute_rows(
                "INSERT OR IGNORE INTO current_type_references(project_id,owner_kind,owner_id,type_id) VALUES ",
                ";", 4U, type_reference_rows);
            !written)
            return written;

        const auto search_category = [](std::string_view kind) -> std::string_view {
            if (kind == "structure") return "struct";
            if (kind == "enumeration") return "enum";
            if (kind == "typedef") return "typedef";
            if (kind == "pointer") return "pointer";
            if (kind == "array") return "array";
            if (kind == "function_definition") return "function-signature";
            return "primitive";
        };
        const auto append_search_part = [](std::string& text, std::string_view value) {
            if (value.empty() || value.size() > 512U || text.size() >= 16384U)
                return;
            text.push_back(' ');
            text.append(value.substr(0U, 16384U - text.size()));
        };
        constexpr std::size_t document_columns{12U};
        constexpr std::size_t maximum_documents_per_statement{512U};
        const auto documents_per_statement = std::max<std::size_t>(
            1U, std::min(maximum_documents_per_statement, variable_limit / document_columns));
        std::vector<SqliteParameter> documents;
        documents.reserve(documents_per_statement * document_columns);
        const auto flush_documents = [&]() -> core::Result<void> {
            if (documents.empty())
                return {};
            const auto row_count = documents.size() / document_columns;
            std::string sql{
                "INSERT INTO data_type_search_documents(project_id,type_id,result_id,event_id,category,name,namespace,"
                "namespace_id,parent_name,type_path,field_type_id,search_text) VALUES "};
            for (std::size_t row{}; row < row_count; ++row) {
                if (row != 0U)
                    sql.push_back(',');
                sql.append("(?,?,?,?,?,?,?,?,?,?,?,?)");
            }
            sql.push_back(';');
            const auto inserted = connection_->execute_cached(sql, documents);
            if (!inserted)
                return std::unexpected(inserted.error());
            search_document_count += row_count;
            documents.clear();
            return {};
        };
        const auto append_document = [&](std::string_view type_id, const core::events::EventEnvelope& event,
                                         std::string_view result_id, std::string_view category,
                                         std::string_view name, std::string_view name_space,
                                         std::string_view namespace_id, std::string_view parent_name,
                                         std::string_view source_path,
                                         std::string_view field_type_id, const std::string& search_text)
            -> core::Result<void> {
            detail::append_sqlite_parameters(documents, SqliteTextView{project_->value()}, SqliteTextView{type_id},
                                     SqliteTextView{result_id}, SqliteTextView{event.event_id.value()},
                                     SqliteTextView{category}, SqliteTextView{name}, SqliteTextView{name_space},
                                     SqliteTextView{namespace_id}, SqliteTextView{parent_name},
                                     SqliteTextView{source_path},
                                     SqliteTextView{field_type_id}, search_text);
            if (documents.size() / document_columns >= documents_per_statement)
                return flush_documents();
            return {};
        };
        for (const auto& type : types) {
            const auto& event = *type.latest_event->envelope;
            const auto& fields = type.latest_event->fields;
            const auto& type_name = type.name;
            const auto& type_namespace = fields.at("namespace");
            const auto type_namespace_id = fields.find("namespace_id");
            if (type_namespace_id == fields.end())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Type search event has no stable namespace identity"));
            const auto& type_path = fields.at("path");
            const auto& type_comment = fields.at("comment");
            const auto& kind = fields.at("kind");
            const auto& type_size = fields.at("size");
            const auto field_count = static_cast<std::uint64_t>(std::stoull(fields.at("field_count")));
            std::string type_search_text;
            for (const auto value : {std::string_view{type.id}, std::string_view{type_name},
                                     std::string_view{type_namespace}, std::string_view{type_path},
                                     std::string_view{type_comment}, std::string_view{kind},
                                     std::string_view{type_size}})
                append_search_part(type_search_text, value);
            append_search_part(type_search_text, "types/");
            append_search_part(type_search_text, type_name + ".h");
            append_search_part(type_search_text, fields.at("field_count"));
            if (const auto inserted = append_document(type.id, event, type.id, search_category(kind), type_name,
                                                       type_namespace, type_namespace_id->second, {}, type_path, {},
                                                       type_search_text);
                !inserted)
                return inserted;

            for (std::uint64_t index{}; index < field_count; ++index) {
                const auto prefix = "field." + std::to_string(index) + ".";
                const auto field_id = fields.find(prefix + "id");
                const auto field_name = fields.find(prefix + "name");
                const auto field_type_id = fields.find(prefix + "type_id");
                const auto field_comment = fields.find(prefix + "comment");
                if (field_id == fields.end() || field_id->second.empty() || field_name == fields.end() ||
                    field_name->second.empty() || field_type_id == fields.end() || field_comment == fields.end())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Type search field row is missing required identity facts"));
                std::string field_search_text;
                for (const auto value : {std::string_view{field_id->second}, std::string_view{field_name->second},
                                         std::string_view{field_type_id->second}, std::string_view{field_comment->second},
                                         std::string_view{type.id}, std::string_view{type_name},
                                         std::string_view{type_namespace}, std::string_view{type_path}})
                    append_search_part(field_search_text, value);
                if (const auto inserted = append_document(type.id, event, field_id->second, "field", field_name->second,
                                                           type_namespace, type_namespace_id->second, type_name, type_path,
                                                           field_type_id->second, field_search_text);
                    !inserted)
                    return inserted;
            }
        }
        if (const auto inserted = flush_documents(); !inserted)
            return inserted;

        for (std::size_t first{}; first < type_ids.size(); first += search_index_batch_size) {
            const auto count = std::min(search_index_batch_size, type_ids.size() - first);
            std::string sql{
                "INSERT INTO data_type_search_fts(rowid,search_text) SELECT rowid,search_text "
                "FROM data_type_search_documents WHERE project_id=? AND type_id IN ("};
            sql += placeholders(count);
            sql += ");";
            std::vector<std::string> values;
            values.reserve(count + 1U);
            values.push_back(project_->value());
            values.insert(values.end(), type_ids.begin() + static_cast<std::ptrdiff_t>(first),
                          type_ids.begin() + static_cast<std::ptrdiff_t>(first + count));
            if (const auto indexed = connection_->execute_cached(sql, values); !indexed)
                return std::unexpected(indexed.error());
        }
        return {};
    }

    /// @pre An active SQLite transaction exists; the batch owner rolls back when this function returns an error.
    [[nodiscard]] core::Result<void>
    persist_event_in_transaction(const core::events::EventEnvelope& event,
                                 std::vector<std::string>& pending_event_history_fts_ids,
                                 std::vector<std::string>& pending_symbol_fts_ids,
                                 bool defer_function_projection = false,
                                  bool defer_type_projection = false,
                                  bool defer_symbol_projection = false,
                                   bool defer_data_object_projection = false,
                                  DeferredEventHistoryWrites* deferred_event_history = nullptr,
                                  bool skip_type_history_lookup = false,
                                   const std::map<std::string, std::string>* decoded_fields = nullptr,
                                   detail::PreparedEventHistory* prepared_history = nullptr,
                                  bool skip_reference_part_projection = false,
                                  bool skip_listing_chunk_projection = false) {
        // Preserve the reducer's first write error until the batch owner can roll back its complete transaction.
        const auto fail = [](const core::Error& error) -> core::Result<void> {
            return std::unexpected(error);
        };
        if (deferred_event_history) {
            detail::append_sqlite_parameters(deferred_event_history->applied_rows,
                                     SqliteTextView{event.event_id.value()},
                                     sqlite_integer_or_text(event.global_sequence),
                                     SqliteTextView{event.event_type});
        } else {
            std::vector<SqliteParameter> event_values;
            event_values.reserve(3U);
            detail::append_sqlite_parameters(event_values, SqliteTextView{event.event_id.value()},
                                     sqlite_integer_or_text(event.global_sequence), SqliteTextView{event.event_type});
            if (const auto inserted = connection_->execute_cached(
                    "INSERT OR IGNORE INTO applied_events(event_id,sequence,event_type) VALUES(?,?,?);", event_values);
                !inserted)
                return fail(inserted.error());
        }

        std::map<std::string, std::string> owned_decoded_fields;
        const auto* event_fields = decoded_fields;
        if (event_fields == nullptr && is_field_payload_event(event.event_type)) {
            owned_decoded_fields = core::events::decode_fields(event.payload);
            event_fields = &owned_decoded_fields;
        }
        std::vector<core::events::EventHistoryField> fields;
        if (prepared_history == nullptr)
            fields = history_fields(event.event_type, event.schema_version, event.payload, event_fields);
        std::vector<core::events::EventHistoryField> previous_type_fields;
        bool previous_type_was_removed = false;
        if (event.event_type == "TypeStateChanged" && !skip_type_history_lookup) {
            // Replay can start with materialized tables at final state, so only a lower-sequence event is a valid before-state.
            const auto previous = previous_type_state(event);
            if (!previous)
                return fail(previous.error());
            if (*previous) {
                previous_type_was_removed = (**previous).first == "TypeRemoved";
                previous_type_fields = std::move((**previous).second);
            }
        }
        // Event decoders supply optional fields as absent strings; each reducer validates required numbers separately.
        const auto field = [&](std::string_view name) -> std::string {
            if (event_fields != nullptr) {
                const auto iterator = event_fields->find(std::string{name});
                return iterator == event_fields->end() ? std::string{} : iterator->second;
            }
            const auto iterator = std::ranges::find(fields, name, &core::events::EventHistoryField::key);
            return iterator == fields.end() ? std::string{} : iterator->value;
        };
        const auto event_id = event.event_id.value();
        auto sequence_key = padded_decimal(event.global_sequence);
        auto created_key = padded_decimal(event.created_at);
        std::string searchable_text;
        std::string title;
        std::string summary;
        std::string description;
        if (prepared_history != nullptr) {
            searchable_text = std::move(prepared_history->search_text);
            title = std::move(prepared_history->title);
            summary = std::move(prepared_history->summary);
            description = std::move(prepared_history->description);
        } else {
            searchable_text = history_search_text(event, fields);
            auto presentation = history_presentation(event, fields);
            title = std::move(presentation.first);
            summary = std::move(presentation.second);
            description = history_description(event, fields, previous_type_fields, previous_type_was_removed);
        }
        auto operation_id = field("operation_id");
        if (deferred_event_history) {
            detail::append_sqlite_parameters(deferred_event_history->history_rows,
                                     SqliteTextView{project_->value()}, SqliteTextView{event.event_id.value()},
                                     std::move(sequence_key), std::move(created_key),
                                     SqliteTextView{event.aggregate_kind}, SqliteTextView{event.aggregate_id},
                                     SqliteTextView{event.event_type},
                                     sqlite_integer_or_text(static_cast<std::uint64_t>(event.schema_version)),
                                     SqliteTextView{event.correlation.value()},
                                     SqliteTextView{event.causation ? std::string_view{event.causation->value()}
                                                                   : std::string_view{}},
                                     SqliteTextView{event.source_service}, SqliteTextView{event.idempotency_key},
                                     sqlite_integer_or_text(event.payload_length),
                                     sqlite_integer_or_text(event.checksum), std::move(searchable_text),
                                     std::move(title), std::move(summary), std::move(description),
                                     std::move(operation_id));
            deferred_event_history->event_ids.push_back(event_id);
            const auto maximum = std::numeric_limits<std::uint64_t>::max();
            deferred_event_history->payload_bytes =
                event.payload_length > maximum - deferred_event_history->payload_bytes
                    ? maximum
                    : deferred_event_history->payload_bytes + event.payload_length;
        } else {
            std::vector<SqliteParameter> history_values;
            history_values.reserve(19U);
            detail::append_sqlite_parameters(history_values, SqliteTextView{project_->value()}, SqliteTextView{event_id},
                                     SqliteTextView{sequence_key}, SqliteTextView{created_key},
                                     SqliteTextView{event.aggregate_kind}, SqliteTextView{event.aggregate_id},
                                     SqliteTextView{event.event_type},
                                     sqlite_integer_or_text(static_cast<std::uint64_t>(event.schema_version)),
                                     SqliteTextView{event.correlation.value()},
                                     SqliteTextView{event.causation ? std::string_view{event.causation->value()}
                                                                   : std::string_view{}},
                                     SqliteTextView{event.source_service}, SqliteTextView{event.idempotency_key},
                                     sqlite_integer_or_text(event.payload_length),
                                     sqlite_integer_or_text(event.checksum), std::move(searchable_text),
                                     std::move(title), std::move(summary), std::move(description),
                                     SqliteTextView{operation_id});
            if (const auto indexed = connection_->execute_cached(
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
            // The mirror table owns the unique event key, so INSERT OR IGNORE replaces an existence SELECT while keeping
            // the FTS row and its key in the same caller-owned transaction.
            const auto keyed = connection_->execute_cached(
                "INSERT OR IGNORE INTO event_history_fts_v2_keys(project_id,event_id) VALUES(?,?);", search_key_values);
            if (!keyed)
                return fail(keyed.error());
            if (*keyed > 0)
                pending_event_history_fts_ids.push_back(event_id);
        }
        // Validate decimal fields before typed binding so malformed history cannot silently become SQLite text.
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
        // Reducers need success/error, not a row count; keep the transaction adapter's contract as Result<void>.
        const auto execute_entity = [this](std::string_view sql, const auto& values) -> core::Result<void> {
            const auto written = connection_->execute_cached(sql, values);
            if (!written)
                return std::unexpected(written.error());
            return {};
        };
        core::Result<void> entity_result{};
        if (event.event_type == "FunctionStateChanged" || event.event_type == "SymbolStateChanged" ||
            event.event_type == "TypeStateChanged") {
            const auto namespace_id = field("namespace_id");
            const auto external = field("external");
            const auto namespace_path = field("namespace");
            if (namespace_id.size() > 256U || namespace_path.size() > 4096U ||
                namespace_id.empty() != namespace_path.empty())
                return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "Entity snapshot has an invalid stable namespace identity"));
            if (!namespace_path.empty()) {
                const auto prefixes = core::namespace_path_prefixes(namespace_path);
                if (prefixes.empty())
                    return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                  "Entity snapshot contains a malformed namespace path"));
                for (std::size_t index{}; index < prefixes.size(); ++index) {
                    const auto& prefix = prefixes[index];
                    const bool full_path = index + 1U == prefixes.size();
                    const auto occupant = connection_->query_text_rows_without_span(
                        "SELECT namespace_id FROM project_namespaces WHERE project_id=? AND current_path=?;",
                        std::array<std::string, 2U>{project_->value(), prefix});
                    if (!occupant)
                        return fail(occupant.error());
                    if (!occupant->empty()) {
                        if (occupant->size() != 1U || occupant->front().size() != 1U)
                            return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                                          "Namespace path index returned an invalid row"));
                        if (full_path && occupant->front().front() != namespace_id)
                            return fail(core::Error::make(
                                core::DiagnosticCode::conflict,
                                "A different namespace identity already owns this current path"));
                        continue;
                    }
                    return fail(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Entity snapshot references a namespace path without a preceding NamespaceCreated event"));
                }
            }
        }
        if (event.event_type == core::events::analyzer_reference_set_state_changed_event_type) {
            entity_result = persist_analyzer_reference_set(*connection_, event);
        } else if (event.event_type == core::events::analyzer_reference_set_part_event_type) {
            if (!skip_reference_part_projection)
                entity_result = persist_analyzer_reference_set_part(*connection_, event);
        } else if (event.event_type == core::events::analyzer_reference_set_manifest_event_type) {
            entity_result = persist_analyzer_reference_set_manifest(*connection_, event);
        } else if (event.event_type == "MemoryStateChanged") {
            auto start = number("start");
            auto end = number("end");
            if (!start || !end)
                return fail((!start ? start.error() : end.error()));
            const auto start_value = parse_decimal(*start);
            const auto end_value = parse_decimal(*end);
            if (!start_value || !end_value)
                return fail(!start_value ? start_value.error() : end_value.error());
            const std::vector<std::string> prior_region_values{field("id")};
            const auto prior_region_rows = connection_->query_text_rows(
                "SELECT space,CAST(start_address AS TEXT),CAST(end_address AS TEXT) FROM memory_regions "
                "WHERE entity_id=? LIMIT 1;",
                prior_region_values);
            if (!prior_region_rows)
                return fail(prior_region_rows.error());
            if (prior_region_rows->size() > 1U ||
                (!prior_region_rows->empty() && prior_region_rows->front().size() != 3U))
                return fail(core::Error::make(
                    core::DiagnosticCode::projection_failure, "Prior Listing memory region row is malformed"));
            const auto content_object_schema = field("content_object_schema_version").empty()
                                                   ? std::string{"0"}
                                                   : field("content_object_schema_version");
            const auto content_object_length = field("content_object_byte_length").empty()
                                                   ? std::string{"0"}
                                                   : field("content_object_byte_length");
            const std::vector<SqliteParameter> values{
                field("id"), field("space"), sqlite_integer_or_text(*start), sqlite_integer_or_text(*end), field("name"),
                sqlite_integer_or_text(field("r") == "1" ? "1" : "0"),
                sqlite_integer_or_text(field("w") == "1" ? "1" : "0"),
                sqlite_integer_or_text(field("x") == "1" ? "1" : "0"),
                sqlite_integer_or_text(field("initialized")), sqlite_integer_or_text(field("headers")),
                sqlite_integer_or_text(field("file_backed")), sqlite_integer_or_text(field("artifact_range_state")),
                field("artifact_range_start"), field("artifact_range_length"), field("provenance"),
                field("content_object_id"), field("content_object_namespace"),
                sqlite_integer_or_text(content_object_schema), content_object_length};
            entity_result = execute_entity(
                "INSERT INTO memory_regions(entity_id,space,start_address,end_address,name,readable,writable,"
                "executable,initialized,headers,file_backed,artifact_range_state,artifact_range_start,"
                "artifact_range_length,provenance,content_object_id,content_object_namespace,"
                "content_object_schema_version,content_object_byte_length) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?) "
                "ON CONFLICT(entity_id) DO UPDATE SET space=excluded.space,"
                "start_address=excluded.start_address,end_address=excluded.end_address,name=excluded.name,"
                "readable=excluded.readable,writable=excluded.writable,executable=excluded.executable,"
                "initialized=excluded.initialized,headers=excluded.headers,file_backed=excluded.file_backed,"
                "artifact_range_state=excluded.artifact_range_state,artifact_range_start=excluded.artifact_range_start,"
                "artifact_range_length=excluded.artifact_range_length,provenance=excluded.provenance,"
                "content_object_id=excluded.content_object_id,content_object_namespace=excluded.content_object_namespace,"
                "content_object_schema_version=excluded.content_object_schema_version,"
                "content_object_byte_length=excluded.content_object_byte_length;",
                values);
            if (entity_result) {
                // Preserve only already-materialized ranks for an updated/mapped range. Newly inserted scope rows
                // receive exact unknown-byte counts below; dirtying those fresh rows would turn the bounded SQL seed
                // into one C++/SQLite recomputation per mapped 16 KiB scope.
                if (const auto dirtied = mark_listing_region_rank_rows_dirty(field("space"), *start_value, *end_value);
                    !dirtied)
                    entity_result = dirtied;
            }
            if (entity_result) {
                if (const auto seeded = seed_listing_region_scope_rows(field("space"), *start_value, *end_value); !seeded)
                    entity_result = seeded;
            }
            if (entity_result) {
                if (const auto touched = mark_listing_region_entity_scopes_dirty(field("space"), *start_value, *end_value);
                    !touched)
                    entity_result = touched;
            }
            if (entity_result && !prior_region_rows->empty()) {
                const auto old_start = parse_decimal(prior_region_rows->front()[1]);
                const auto old_end = parse_decimal(prior_region_rows->front()[2]);
                if (!old_start || !old_end)
                    entity_result = std::unexpected(!old_start ? old_start.error() : old_end.error());
                else if (const auto dirtied = mark_listing_region_rank_rows_dirty(
                             prior_region_rows->front()[0], *old_start, *old_end);
                         !dirtied)
                    entity_result = dirtied;
            }
        } else if (event.event_type == "InstructionOverrideChanged") {
            entity_result = persist_instruction_override(event);
        } else if (event.event_type == "ListingStateChanged") {
            if (migration_projection_cache_.active)
                migration_listing_flow_replacement_safe_ = false;
            entity_result = persist_listing_snapshot(event, core::events::decode_fields(event.payload));
        } else if (event.event_type == "BookmarkStateChanged") {
            if (event.schema_version != core::events::bookmark_state_event_schema_version ||
                event.aggregate_kind != "bookmark" ||
                !core::events::has_supported_bookmark_state_fields_v1(*event_fields) ||
                field("id") != event.aggregate_id || field("address_space").empty())
                return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "Bookmark event schema or identity is unsupported"));
            const auto address = number("address");
            const auto last_modified = number("last_modified");
            if (!address || !last_modified)
                return fail(!address ? address.error() : last_modified.error());
            const auto numeric_address = parse_decimal(*address);
            if (!numeric_address)
                return fail(numeric_address.error());
            const auto numeric_last_modified = parse_decimal(*last_modified);
            if (!numeric_last_modified)
                return fail(numeric_last_modified.error());
            if (*numeric_last_modified > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "Bookmark timestamp exceeds SQLite's signed integer range"));
            std::string search_text = field("id") + " " + field("entry_id") + " " + field("name") + " " +
                                      field("comment") + " " + field("category") + " " + field("address_space") +
                                      " " + field("address") + " " + std::format("0x{:x}", *numeric_address);
            std::ranges::transform(search_text, search_text.begin(), [](unsigned char character) {
                return static_cast<char>(std::tolower(character));
            });
            const std::vector<SqliteParameter> values{
                project_->value(), field("id"), field("entry_id"), field("address_space"),
                sqlite_integer_or_text(*numeric_address), field("color"), field("comment"), field("name"),
                field("category"), static_cast<std::int64_t>(*numeric_last_modified), field("source"), search_text};
            if (migration_projection_cache_.active) {
                // Skip one trigram-index mutation per imported bookmark and rebuild the disposable index once.
                migration_bookmark_search_fts_dirty_ = true;
            } else {
                const std::vector<SqliteParameter> bookmark_key{project_->value(), field("id")};
                const auto removed_index = execute_entity(
                    "DELETE FROM listing_bookmark_search_fts WHERE rowid IN "
                    "(SELECT rowid FROM listing_bookmarks WHERE project_id=? AND bookmark_id=?);",
                    bookmark_key);
                if (!removed_index)
                    return fail(removed_index.error());
            }
            entity_result = execute_entity(
                "INSERT INTO listing_bookmarks(project_id,bookmark_id,entry_id,address_space,address,color,comment,name,"
                "category,last_modified,source,search_text) VALUES(?,?,?,?,?,?,?,?,?,?,?,?) "
                "ON CONFLICT(project_id,bookmark_id) DO UPDATE SET entry_id=excluded.entry_id,"
                "address_space=excluded.address_space,address=excluded.address,color=excluded.color,"
                "comment=excluded.comment,name=excluded.name,category=excluded.category,"
                "last_modified=excluded.last_modified,source=excluded.source,search_text=excluded.search_text;",
                values);
            if (entity_result && !migration_projection_cache_.active) {
                const std::vector<SqliteParameter> bookmark_key{project_->value(), field("id")};
                entity_result = execute_entity(
                    "INSERT INTO listing_bookmark_search_fts(rowid,project_id,bookmark_id,search_text) "
                    "SELECT rowid,project_id,bookmark_id,search_text FROM listing_bookmarks "
                    "WHERE project_id=? AND bookmark_id=?;",
                    bookmark_key);
            }
        } else if (event.event_type == "BookmarkRemoved") {
            if (event.schema_version != core::events::bookmark_removed_event_schema_version ||
                event.aggregate_kind != "bookmark" ||
                !core::events::has_supported_bookmark_removed_fields_v1(*event_fields) ||
                field("id") != event.aggregate_id)
                return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "Bookmark tombstone schema or identity is unsupported"));
            const std::vector<SqliteParameter> values{project_->value(), field("id")};
            if (migration_projection_cache_.active) {
                migration_bookmark_search_fts_dirty_ = true;
            } else {
                const auto removed_index = execute_entity(
                    "DELETE FROM listing_bookmark_search_fts WHERE rowid IN "
                    "(SELECT rowid FROM listing_bookmarks WHERE project_id=? AND bookmark_id=?);",
                    values);
                if (!removed_index)
                    return fail(removed_index.error());
            }
            entity_result = execute_entity(
                "DELETE FROM listing_bookmarks WHERE project_id=? AND bookmark_id=?;", values);
        } else if (event.event_type == "ListingChunkPublished" || event.event_type == "ListingChunkUnpublished") {
            if (!skip_listing_chunk_projection) {
                if (migration_projection_cache_.active)
                    migration_listing_flow_replacement_safe_ = false;
                entity_result = persist_listing_chunk_event(event);
            }
        } else if (event.event_type == "FunctionStateChanged") {
            if (!defer_function_projection) {
                auto entry = number("entry");
                auto end = number("end");
                if (!entry || !end)
                    return fail(!entry ? entry.error() : end.error());
                const auto undefined = field("is_undefined") == "1" ? std::string_view{"1"}
                                                                       : std::string_view{"0"};
                const std::vector<SqliteParameter> values{
                    field("id"), field("space"), sqlite_integer_or_text(*entry), sqlite_integer_or_text(*end),
                    field("name"), field("status"), event.source_service, SqliteTextView{undefined}};
                entity_result = execute_entity(
                    "INSERT INTO functions(entity_id,space,entry_address,end_address,name,status,source_service,undefined) "
                    "VALUES(?,?,?,?,?,?,?,?) ON CONFLICT(entity_id) DO UPDATE SET space=excluded.space,"
                    "entry_address=excluded.entry_address,end_address=excluded.end_address,name=excluded.name,"
                    "status=excluded.status,source_service=excluded.source_service,undefined=excluded.undefined;",
                    values);
            }
        } else if (event.event_type == "SymbolStateChanged") {
            const auto entity_id = field("id");
            if (!defer_symbol_projection) {
                const auto address = field("address");
                const auto name = field("name");
                // The UI searches globals by the exact hexadecimal address spelling returned by address_string().
                const auto name_space = field("namespace");
                const auto source_name = field("source_name").empty() ? name : field("source_name");
                const auto source_name_base = field("source_name_base").empty()
                                                  ? core::source_symbol_identifier(source_name)
                                                  : field("source_name_base");
                std::uint32_t source_name_suffix{};
                const auto serialized_suffix = field("source_name_suffix");
                if (!serialized_suffix.empty()) {
                    const auto [end, error] = std::from_chars(
                        serialized_suffix.data(), serialized_suffix.data() + serialized_suffix.size(),
                        source_name_suffix);
                    if (error != std::errc{} || end != serialized_suffix.data() + serialized_suffix.size())
                        return fail(core::Error::make(
                            core::DiagnosticCode::event_corrupt, "Symbol collision suffix is invalid"));
                }
                if (source_name.empty() || source_name_base.empty() ||
                    (source_name_suffix != 0U &&
                     name != core::source_symbol_collision_identifier(source_name_base, source_name_suffix)))
                    return fail(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Symbol collision metadata is inconsistent with its name"));
                const auto comment = field("comment");
                std::string global_search_text = entity_id + " " + name + " " + name_space;
                if (!name_space.empty())
                    global_search_text += " " + std::string{name_space} + "::" + name;
                if (!comment.empty())
                    global_search_text += " " + std::string{comment};
                if (!address.empty()) {
                    std::uint64_t numeric_address{};
                    const auto [end, error] =
                        std::from_chars(address.data(), address.data() + address.size(), numeric_address);
                    if (error != std::errc{} || end != address.data() + address.size())
                        return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                      "Symbol address cannot be indexed for Global Search"));
                    global_search_text += " " + address + " " + std::format("0x{:X}", numeric_address);
                }
                const std::vector<SqliteParameter> values{entity_id,
                                                           field("address_space"),
                                                           sqlite_integer_or_text(address),
                                                           name,
                                                           field("namespace"),
                                                           field("namespace_id"),
                                                           sqlite_integer_or_text(field("priority")),
                                                           field("kind"),
                                                           field("source"),
                                                           comment,
                                                           global_search_text,
                                                           source_name,
                                                           source_name_base,
                                                           sqlite_integer_or_text(std::to_string(source_name_suffix))};
                entity_result = execute_entity(
                    "INSERT INTO "
                    "symbols(entity_id,space,address,name,namespace,namespace_id,priority,kind,source,comment,global_search_text,"
                    "source_name,source_name_base,source_name_suffix) "
                    "VALUES(?,?,NULLIF(?,''),?,?,?,?,?,?,?,?,?,?,?) "
                    "ON CONFLICT(entity_id) DO UPDATE SET space=excluded.space,address=excluded.address,"
                    "name=excluded.name,namespace=excluded.namespace,namespace_id=excluded.namespace_id,"
                    "priority=excluded.priority,kind=excluded.kind,"
                    "source=excluded.source,comment=excluded.comment,global_search_text=excluded.global_search_text,"
                    "source_name=excluded.source_name,source_name_base=excluded.source_name_base,"
                    "source_name_suffix=excluded.source_name_suffix;",
                    values);
                if (entity_result) {
                    if (field("kind") == "data" && !address.empty()) {
                        const std::vector<SqliteParameter> global_symbol_values{
                            entity_id, name, source_name, source_name_base,
                            sqlite_integer_or_text(std::to_string(source_name_suffix)),
                            field("address_space"), sqlite_integer_or_text(address)};
                        entity_result = execute_entity(
                            "INSERT INTO "
                            "global_symbol_names(entity_id,name,source_name,source_name_base,source_name_suffix,space,"
                            "address) VALUES(?,?,?,?,?,?,?) ON CONFLICT(entity_id) DO UPDATE SET "
                            "name=excluded.name,source_name=excluded.source_name,"
                            "source_name_base=excluded.source_name_base,source_name_suffix=excluded.source_name_suffix,"
                            "space=excluded.space,address=excluded.address;",
                            global_symbol_values);
                    } else {
                        const std::vector<SqliteParameter> identity_values{entity_id};
                        entity_result = execute_entity(
                            "DELETE FROM global_symbol_names WHERE entity_id=?;", identity_values);
                    }
                }
            }
            if (entity_result && !defer_symbol_projection)
                pending_symbol_fts_ids.push_back(entity_id);
        } else if (event.event_type == "SymbolRemoved") {
            // Remove both the indexed name and its current row in the same transaction so searches cannot return a
            // symbol whose authoritative current-entity pointer is about to be deleted.
            if (event.schema_version != core::events::symbol_removed_event_schema_version ||
                event.aggregate_kind != "symbol" ||
                !core::events::has_supported_symbol_removed_fields_v1(*event_fields) ||
                field("id") != event.aggregate_id)
                return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "Symbol tombstone schema or identity is unsupported"));
            const std::vector<SqliteParameter> values{field("id")};
            entity_result = execute_entity(
                "DELETE FROM symbol_search_fts WHERE rowid=(SELECT rowid FROM symbols WHERE entity_id=?);", values);
            if (entity_result)
                entity_result = execute_entity("DELETE FROM symbols WHERE entity_id=?;", values);
            if (entity_result)
                entity_result = execute_entity("DELETE FROM global_symbol_names WHERE entity_id=?;", values);
        } else if (event.event_type == "DataObjectStateChanged") {
            if (!defer_data_object_projection) {
                const auto start = number("start");
                const auto end = number("end");
                if (!start || !end)
                    return fail(!start ? start.error() : end.error());
                const auto start_value = parse_decimal(*start);
                const auto end_value = parse_decimal(*end);
                if (!start_value || !end_value)
                    return fail(!start_value ? start_value.error() : end_value.error());
                if (*start_value > *end_value || field("start_space") != field("end_space"))
                    return fail(core::Error::make(core::DiagnosticCode::event_corrupt, "Typed-data range is invalid"));
                const std::vector<SqliteParameter> values{
                    field("id"), field("start_space"), field("start"), padded_decimal(*start_value), field("end"),
                    padded_decimal(*end_value), sqlite_integer_or_text(field("type_state")), field("type"), field("display"),
                    sqlite_integer_or_text(field("value_state")), field("value"),
                    sqlite_integer_or_text(field("read_only")), sqlite_integer_or_text(field("aligned")),
                    sqlite_integer_or_text(field("string_value")), sqlite_integer_or_text(field("selection")),
                    field("provenance")};
                const std::vector<SqliteParameter> identity_values{field("id")};
                // Remove old postings only for rows that had an FTS entry; FTS5 reads external content to tokenize deletes.
                entity_result = execute_entity(
                    "DELETE FROM data_object_string_search_fts WHERE rowid="
                    "(SELECT rowid FROM data_objects WHERE entity_id=? AND string_value=1 "
                    "AND (display<>'' OR value<>''));",
                    identity_values);
                if (entity_result)
                    entity_result = execute_entity(
                        "INSERT INTO data_objects(entity_id,space,start_address,start_key,end_address,end_key,type_state,type,"
                        "display,value_state,value,read_only,aligned,string_value,selection,provenance) "
                        "VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?) ON CONFLICT(entity_id) DO UPDATE SET "
                        "space=excluded.space,start_address=excluded.start_address,start_key=excluded.start_key,"
                        "end_address=excluded.end_address,end_key=excluded.end_key,type_state=excluded.type_state,"
                        "type=excluded.type,display=excluded.display,value_state=excluded.value_state,value=excluded.value,"
                        "read_only=excluded.read_only,aligned=excluded.aligned,string_value=excluded.string_value,"
                        "selection=excluded.selection,provenance=excluded.provenance;",
                        values);
                if (entity_result)
                    entity_result = execute_entity(
                        "INSERT INTO data_object_string_search_fts(rowid,display,value) "
                        "SELECT rowid,display,value FROM data_objects WHERE entity_id=? AND string_value=1 "
                        "AND (display<>'' OR value<>'');",
                        identity_values);
            }
        } else if (event.event_type == "DataObjectRemoved") {
            if (event.schema_version != core::events::data_object_event_schema_version ||
                event.aggregate_kind != "data_object" ||
                !core::events::has_supported_data_object_removed_fields_v1(*event_fields) ||
                field("id") != event.aggregate_id)
                return fail(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Typed-data tombstone schema or identity is unsupported"));
            if (!defer_data_object_projection) {
                const std::vector<SqliteParameter> values{field("id")};
                entity_result = execute_entity(
                    "DELETE FROM data_object_string_search_fts WHERE rowid="
                    "(SELECT rowid FROM data_objects WHERE entity_id=? AND string_value=1 "
                    "AND (display<>'' OR value<>''));",
                    values);
                if (entity_result)
                    entity_result = execute_entity("DELETE FROM data_objects WHERE entity_id=?;", values);
            }
        } else if (event.event_type == "TypeRemoved") {
            const std::vector<std::string> values{field("id")};
            entity_result = execute_entity("DELETE FROM data_types WHERE entity_id=?;", values);
            if (entity_result)
                entity_result = execute_entity(
                    "DELETE FROM current_type_references WHERE project_id=? AND owner_kind='type' AND owner_id=?;",
                    std::array<SqliteParameter, 2>{project_->value(), field("id")});
        } else if (event.event_type == "GeneratedSourceFileRemoved") {
            const auto fields = core::events::decode_fields(event.payload);
            if (event.schema_version != core::events::event_schema_versions::generated_source_file_removed ||
                event.aggregate_kind != "generated_source_file" || fields.size() != 1U ||
                !fields.contains("id") || fields.at("id") != event.aggregate_id)
                return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "Generated-source file tombstone schema or identity is unsupported"));
            if (const auto removed = connection_->execute_cached(
                    "DELETE FROM current_generated_source_members WHERE project_id=? AND file_id=?;",
                    std::array<SqliteParameter, 2>{project_->value(), event.aggregate_id});
                !removed)
                return fail(removed.error());
            entity_result = execute_entity("DELETE FROM generated_source_files WHERE project_id=? AND file_id=?;",
                                           std::vector<SqliteParameter>{project_->value(), event.aggregate_id});
        } else if (event.event_type == "GeneratedSourceMemberStateChanged" ||
                   event.event_type == "GeneratedSourceMemberRemoved") {
            const auto fields = core::events::decode_fields(event.payload);
            const bool state_changed = event.event_type == "GeneratedSourceMemberStateChanged";
            const bool supported = state_changed
                                       ? core::events::has_supported_generated_source_member_state_fields_v1(fields)
                                       : core::events::has_supported_generated_source_member_removed_fields_v1(fields);
            if (!supported || event.schema_version != (state_changed
                                                           ? core::events::event_schema_versions::generated_source_member_state_changed
                                                           : core::events::event_schema_versions::generated_source_member_removed) ||
                event.aggregate_kind != "generated_source_member" || event.aggregate_id != field("file_id"))
                return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                              std::format("Generated-source member event schema or identity is "
                                                          "unsupported (type {}, version {}, aggregate kind {}, "
                                                          "aggregate ID {}, payload file ID {}, field count {}, "
                                                          "supported {}).",
                                                          event.event_type, event.schema_version, event.aggregate_kind,
                                                          event.aggregate_id, field("file_id"), fields.size(),
                                                          supported)));
            entity_result = {};
        } else if (event.event_type == "TypeStateChanged") {
            if (!defer_type_projection) {
                auto size = number("size");
                if (!size)
                    return fail(size.error());
                const std::vector<SqliteParameter> values{
                    field("id"), field("name"), field("kind"), sqlite_integer_or_text(*size), std::string{},
                    sqlite_integer_or_text(std::to_string(event.global_sequence))};
                entity_result = execute_entity(
                    "INSERT INTO data_types(entity_id,name,kind,size,payload,revision) VALUES(?,?,?,?,?,?) "
                    "ON CONFLICT(entity_id) DO UPDATE SET name=excluded.name,kind=excluded.kind,size=excluded.size,"
                    "payload=excluded.payload,revision=excluded.revision;",
                    values);
            }
        } else if (event.event_type == "GeneratedSourceFileStateChanged") {
            const auto fields = core::events::decode_fields(event.payload);
            const auto file = core::events::decode_generated_source_file_fields(fields);
            if (event.schema_version != core::events::generated_source_file_event_schema_version || !file ||
                event.aggregate_kind != "generated_source_file" || file->id != event.aggregate_id)
                return fail(!file ? file.error()
                                  : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                      "Generated-source file event schema or identity is unsupported"));
            const std::vector<SqliteParameter> values{
                project_->value(), file->id, file->relative_path,
                file->kind == core::GeneratedSourceFileKind::header ? std::string{"header"}
                                                                     : std::string{"implementation"},
                file->order_mode == core::GeneratedSourceOrderMode::automatic ? std::string{"automatic"}
                                                                               : std::string{"manual"},
                file->sort_key, static_cast<std::int64_t>(file->group_by_namespace ? 1 : 0),
                sqlite_integer_or_text(std::to_string(file->revision)), std::string{}, event.event_id.value(),
                sqlite_integer_or_text(std::to_string(event.global_sequence))};
            entity_result = execute_entity(
                "INSERT INTO generated_source_files(project_id,file_id,relative_path,kind,order_mode,sort_key,"
                "group_by_namespace,revision,payload,event_id,sequence_key) VALUES(?,?,?,?,?,?,?,?,?,?,?) "
                "ON CONFLICT(project_id,file_id) DO UPDATE SET relative_path=excluded.relative_path,kind=excluded.kind,"
                "order_mode=excluded.order_mode,sort_key=excluded.sort_key,"
                "group_by_namespace=excluded.group_by_namespace,revision=excluded.revision,payload=excluded.payload,"
                "event_id=excluded.event_id,sequence_key=excluded.sequence_key;",
                values);
        } else if (event.event_type == "AnalysisRunStateChanged") {
            const std::vector<SqliteParameter> values{
                field("run"), field("status"), sqlite_integer_or_text(std::to_string(event.global_sequence))};
            entity_result = execute_entity(
                "INSERT INTO analysis_runs(run_id,status,sequence) VALUES(?,?,?) ON CONFLICT(run_id) DO UPDATE SET "
                "status=excluded.status,sequence=excluded.sequence;",
                values);
        } else if (event.event_type == "ProjectMigrationImported") {
            const auto migration_fields = core::events::decode_fields(event.payload);
            if (event.aggregate_kind != "migration" || event.source_service != "project_migrator" ||
                !core::events::has_supported_project_migration_import_fields_v1(migration_fields))
                return fail(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Project migration event has an unsupported payload or producer"));
            // Legacy migration-completion envelopes remain readable during history replay, but they no longer create
            // a second persistent entity model. Current imports append canonical model events and listing chunks.
        }
        if (!entity_result)
            return fail(entity_result.error());
        if ((defer_function_projection && event.event_type == "FunctionStateChanged") ||
            (defer_type_projection && event.event_type == "TypeStateChanged") ||
            (defer_symbol_projection && event.event_type == "SymbolStateChanged") ||
            (defer_data_object_projection && (event.event_type == "DataObjectStateChanged" ||
                                              event.event_type == "DataObjectRemoved")))
            return {};
        if (const auto indexed = update_current_query_indices(event, event_fields);
            !indexed)
            return fail(indexed.error());
        return {};
    }

    /// Advances the small address/entity indexes used by revision-pinned typed query pages.
    /// @param event Current-state event whose reducer already updated its SQLite materialization in this transaction.
    /// @return Success after the exact event pointer is indexed, or a validation/SQLite diagnostic.
    [[nodiscard]] core::Result<void> update_current_query_indices(
        const core::events::EventEnvelope& event,
        const std::map<std::string, std::string>* decoded_event_fields = nullptr) {
        // Older history may contain this completion envelope; current migrations publish normal entity events/chunks.
        if (event.event_type == "ProjectMigrationImported")
            return {};
        std::map<std::string, std::string> owned_fields;
        if (decoded_event_fields == nullptr) {
            owned_fields = core::events::decode_fields(event.payload);
            decoded_event_fields = &owned_fields;
        }
        const auto& fields = *decoded_event_fields;
        const auto field = [&fields](std::string_view name) -> std::string {
            const auto found = fields.find(std::string{name});
            return found == fields.end() ? std::string{} : found->second;
        };
        const auto parse_offset = [](std::string_view text) -> core::Result<std::uint64_t> {
            std::uint64_t value{};
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
            if (text.empty() || error != std::errc{} || end != text.data() + text.size())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Current query index event contains an invalid address"));
            return value;
        };
        const auto execute = [this](std::string_view sql,
                                    const std::vector<SqliteParameter>& parameters) -> core::Result<void> {
            const auto changed = connection_->execute_cached(sql, parameters);
            if (!changed)
                return std::unexpected(changed.error());
            return {};
        };
        const auto replace_type_references = [this, &execute](
                                                 std::string_view owner_kind, std::string_view owner_id,
                                                 const std::set<std::string, std::less<>>& referenced_type_ids)
            -> core::Result<void> {
            if (const auto removed = execute(
                    "DELETE FROM current_type_references WHERE project_id=? AND owner_kind=? AND owner_id=?;",
                    {project_->value(), std::string{owner_kind}, std::string{owner_id}});
                !removed)
                return removed;
            if (referenced_type_ids.empty())
                return {};

            constexpr std::size_t columns_per_row{4U};
            const auto variable_limit = connection_->variable_limit();
            if (variable_limit < columns_per_row)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "SQLite variable limit cannot insert one type-reference edge"));
            const auto rows_per_statement = std::max<std::size_t>(1U, variable_limit / columns_per_row);
            auto reference = referenced_type_ids.begin();
            auto remaining = referenced_type_ids.size();
            while (remaining != 0U) {
                const auto count = std::min(rows_per_statement, remaining);
                std::string sql{
                    "INSERT OR IGNORE INTO current_type_references(project_id,owner_kind,owner_id,type_id) VALUES "};
                std::vector<SqliteParameter> parameters;
                parameters.reserve(count * columns_per_row);
                for (std::size_t index{}; index < count; ++index, ++reference) {
                    if (index != 0U)
                        sql.push_back(',');
                    sql += "(?,?,?,?)";
                    detail::append_sqlite_parameters(parameters, SqliteTextView{project_->value()},
                                                     SqliteTextView{owner_kind}, SqliteTextView{owner_id},
                                                     SqliteTextView{*reference});
                }
                sql.push_back(';');
                if (const auto inserted = connection_->execute_cached(sql, parameters); !inserted)
                    return std::unexpected(inserted.error());
                remaining -= count;
            }
            return {};
        };
        // Membership rows have their own indexed relation and no current-entity pointer; apply their compact deltas
        // before the entity-event path validates the different aggregate identity shape.
        if (event.event_type == "GeneratedSourceMemberStateChanged" ||
            event.event_type == "GeneratedSourceMemberRemoved") {
            const bool state_changed = event.event_type == "GeneratedSourceMemberStateChanged";
            const auto member_kind = core::generated_source_entity_kind_from_name(field("entity_kind"));
            const auto member_role = core::generated_source_entity_role_from_name(field("role"));
            if (event.aggregate_kind != "generated_source_member" || field("file_id") != event.aggregate_id ||
                (state_changed
                     ? event.schema_version != core::events::event_schema_versions::generated_source_member_state_changed ||
                           !core::events::has_supported_generated_source_member_state_fields_v1(fields)
                     : event.schema_version != core::events::event_schema_versions::generated_source_member_removed ||
                           !core::events::has_supported_generated_source_member_removed_fields_v1(fields)) ||
                !member_kind || !member_role || field("entity_id").empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Generated-source member event identity or payload is invalid"));
            if (!state_changed)
                return execute(
                    "DELETE FROM current_generated_source_members WHERE project_id=? AND file_id=? "
                    "AND entity_kind=? AND entity_id=? AND role=?;",
                    {project_->value(), field("file_id"),
                     std::string{core::generated_source_entity_kind_name(*member_kind)}, field("entity_id"),
                     std::string{core::generated_source_entity_role_name(*member_role)}});

            const auto ordinal = parse_offset(field("ordinal"));
            if (!ordinal || *ordinal > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                return std::unexpected(ordinal ? core::Error::make(
                                                   core::DiagnosticCode::event_corrupt,
                                                   "Generated-source member ordinal exceeds SQLite's integer range")
                                               : ordinal.error());
            const auto target_exists = connection_->query_text_rows_without_span(
                "SELECT file_id FROM generated_source_files WHERE project_id=? AND file_id=? LIMIT 1;",
                std::array<std::string, 2>{project_->value(), field("file_id")});
            if (!target_exists || target_exists->size() != 1U)
                return std::unexpected(target_exists ? core::Error::make(
                                                           core::DiagnosticCode::event_corrupt,
                                                           "Generated-source member targets an unknown file")
                                                       : target_exists.error());
            return execute(
                "INSERT INTO current_generated_source_members(project_id,file_id,ordinal,entity_kind,entity_id,role) "
                "VALUES(?,?,?,?,?,?) ON CONFLICT(project_id,entity_kind,entity_id,role) DO UPDATE SET "
                "file_id=excluded.file_id,ordinal=excluded.ordinal;",
                {project_->value(), field("file_id"), static_cast<std::int64_t>(*ordinal),
                 std::string{core::generated_source_entity_kind_name(*member_kind)}, field("entity_id"),
                 std::string{core::generated_source_entity_role_name(*member_role)}});
        }
        if (event.event_type == "NamespaceCreated") {
            if (event.schema_version != core::events::namespace_created_event_schema_version ||
                event.aggregate_kind != "namespace" ||
                !core::events::has_supported_namespace_created_fields_v1(fields) ||
                event.aggregate_id != fields.at("namespace_id"))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Namespace creation schema or identity is unsupported"));
            const auto& namespace_id = fields.at("namespace_id");
            const auto& path = fields.at("path");
            const auto existing_id = connection_->query_text_rows_without_span(
                "SELECT current_path FROM project_namespaces WHERE project_id=? AND namespace_id=?;",
                std::array<std::string, 2U>{project_->value(), namespace_id});
            if (!existing_id)
                return std::unexpected(existing_id.error());
            if (!existing_id->empty()) {
                if (existing_id->size() != 1U || existing_id->front().size() != 1U ||
                    existing_id->front().front() != path)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                             "Namespace ID is already assigned to another path"));
                return {};
            }
            const auto occupant = connection_->query_text_rows_without_span(
                "SELECT namespace_id FROM project_namespaces WHERE project_id=? AND current_path=?;",
                std::array<std::string, 2U>{project_->value(), path});
            if (!occupant)
                return std::unexpected(occupant.error());
            if (!occupant->empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "A namespace already owns this current path"));
            return execute("INSERT INTO project_namespaces(project_id,namespace_id,original_path,current_path,leaf_name,source_path,revision) "
                           "VALUES(?,?,?,?,?,?,?);",
                           {project_->value(), namespace_id, path, path, namespace_leaf_name(path),
                            core::source_namespace_identifier_path(path),
                            sqlite_integer_or_text(event.global_sequence)});
        }
        if (event.event_type == "NamespaceRenamed") {
            if (event.schema_version != core::events::namespace_renamed_event_schema_version ||
                event.aggregate_kind != "namespace" ||
                !core::events::has_supported_namespace_renamed_fields_v1(fields) ||
                event.aggregate_id != fields.at("namespace_id"))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Namespace rename schema or identity is unsupported"));
            const auto& namespace_id = fields.at("namespace_id");
            const auto& old_path = fields.at("current_path");
            const auto& new_path = fields.at("new_path");
            if (core::namespace_path_is_within(new_path, old_path))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "A namespace cannot be renamed into its own descendant"));
            const auto existing = connection_->query_text_rows_without_span(
                "SELECT current_path FROM project_namespaces WHERE project_id=? AND namespace_id=?;",
                std::array<std::string, 2U>{project_->value(), namespace_id});
            if (!existing)
                return std::unexpected(existing.error());
            if (existing->size() != 1U || existing->front().size() != 1U ||
                existing->front().front() != old_path)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Namespace path changed before the rename was applied"));

            constexpr std::size_t maximum_namespace_subtree_rename{4096U};
            std::string upper_bound = old_path;
            upper_bound.append("\xF4\x8F\xBF\xBF");
            const auto rows = connection_->query_text_rows_without_span(
                "SELECT namespace_id,current_path FROM project_namespaces INDEXED BY "
                "project_namespaces_by_current_path WHERE project_id=? AND current_path>=? AND current_path<? "
                "ORDER BY current_path;",
                std::array<std::string, 3U>{project_->value(), old_path, upper_bound});
            if (!rows)
                return std::unexpected(rows.error());
            std::vector<std::pair<std::string, std::string>> renamed_paths;
            renamed_paths.reserve(rows->size());
            for (const auto& row : *rows) {
                if (row.size() != 2U || row[0].empty() || row[1].empty())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                             "Namespace catalog contains a malformed path row"));
                if (row[1] != old_path && !core::namespace_path_is_within(row[1], old_path))
                    continue;
                auto replacement = new_path;
                replacement.append(row[1].substr(old_path.size()));
                renamed_paths.emplace_back(row[0], std::move(replacement));
            }
            if (renamed_paths.size() > maximum_namespace_subtree_rename)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Namespace rename affects more than the bounded 4096 namespace catalog entries"));
            if (renamed_paths.empty() ||
                std::ranges::none_of(renamed_paths, [&namespace_id](const auto& row) { return row.first == namespace_id; }))
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Namespace catalog is missing the renamed identity"));

            // Move the affected rows to transaction-local names first. The unique current-path index then rejects
            // collisions with every namespace outside the renamed subtree without a project-wide path scan.
            const auto temporary_prefix = "__recode_namespace_rename_" + event.event_id.value() + "__";
            for (std::size_t index{}; index < renamed_paths.size(); ++index) {
                const auto temporary_path = temporary_prefix + std::to_string(index);
                const auto moved = execute(
                    "UPDATE project_namespaces SET current_path=? WHERE project_id=? AND namespace_id=?;",
                    {temporary_path, project_->value(), renamed_paths[index].first});
                if (!moved)
                    return moved;
            }
            for (const auto& [id, path] : renamed_paths) {
                const auto moved = execute(
                    "UPDATE project_namespaces SET current_path=?,leaf_name=?,source_path=?,revision=? "
                    "WHERE project_id=? AND namespace_id=?;",
                    {path, namespace_leaf_name(path), core::source_namespace_identifier_path(path),
                     sqlite_integer_or_text(event.global_sequence),
                     project_->value(), id});
                if (!moved)
                    return moved;
            }
            return {};
        }
        if (event.event_type == "TypeRemoved" || event.event_type == "GeneratedSourceFileRemoved") {
            const auto removed = execute(
                "DELETE FROM current_entity_events WHERE project_id=? AND aggregate_kind=? AND entity_id=?;",
                {project_->value(), event.aggregate_kind, event.aggregate_id});
            if (!removed)
                return removed;
            if (event.event_type == "TypeRemoved") {
                if (const auto removed_page_rows = execute(
                "DELETE FROM data_type_search_page_documents WHERE project_id=? AND result_id IN "
                "(SELECT result_id FROM data_type_search_documents WHERE project_id=? AND type_id=?);",
                {project_->value(), project_->value(), event.aggregate_id});
                    !removed_page_rows)
                    return removed_page_rows;
                if (const auto removed_fts = execute(
                        "DELETE FROM data_type_search_fts WHERE rowid IN (SELECT rowid FROM "
                        "data_type_search_documents WHERE project_id=? AND type_id=?);",
                        {project_->value(), event.aggregate_id});
                    !removed_fts)
                    return removed_fts;
                if (const auto removed_documents = execute(
                        "DELETE FROM data_type_search_documents WHERE project_id=? AND type_id=?;",
                        {project_->value(), event.aggregate_id});
                    !removed_documents)
                    return removed_documents;
                return execute("DELETE FROM current_generated_source_members WHERE project_id=? AND "
                               "entity_kind='type' AND entity_id=? AND role='declaration';",
                               {project_->value(), event.aggregate_id});
            }
            if (event.event_type == "GeneratedSourceFileRemoved")
                return execute("DELETE FROM current_generated_source_members WHERE project_id=? AND file_id=?;",
                               {project_->value(), event.aggregate_id});
            return {};
        }

        if (event.event_type == "DataObjectRemoved") {
            if (event.schema_version != core::events::data_object_event_schema_version ||
                !core::events::has_supported_data_object_removed_fields_v1(fields) ||
                fields.at("id") != event.aggregate_id)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Typed-data tombstone schema or identity is unsupported"));
            return execute(
                "DELETE FROM current_entity_events WHERE project_id=? AND aggregate_kind='data_object' AND entity_id=?;",
                {project_->value(), event.aggregate_id});
        }

        if (event.event_type == "SymbolRemoved") {
            if (event.schema_version != core::events::symbol_removed_event_schema_version ||
                event.aggregate_kind != "symbol" || !core::events::has_supported_symbol_removed_fields_v1(fields) ||
                fields.at("id") != event.aggregate_id)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Symbol tombstone schema or identity is unsupported"));
            return execute(
                "DELETE FROM current_entity_events WHERE project_id=? AND aggregate_kind='symbol' AND entity_id=?;",
                {project_->value(), event.aggregate_id});
        }

        const bool function_event = event.event_type == "FunctionStateChanged";
        const bool direct_instruction_event = event.event_type == "ListingStateChanged";
        if (function_event &&
            !core::events::has_supported_function_event_schema(event.schema_version, fields))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Function event schema or field set is unsupported"));
        if (direct_instruction_event &&
            (event.schema_version != core::events::listing_state_event_schema_version ||
             !core::events::has_supported_listing_state_fields_v2(fields)))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Listing event schema or field set is unsupported"));
        if (event.event_type == "DataObjectStateChanged" &&
            (event.schema_version != core::events::data_object_event_schema_version ||
             !core::events::has_supported_data_object_event_fields_v1(fields)))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Typed-data event schema or field set is unsupported"));
        if (event.event_type == "MemoryStateChanged" &&
            !((event.schema_version == 2U && core::events::has_supported_memory_event_fields_v2(fields)) ||
              (event.schema_version == core::events::memory_event_schema_version &&
               core::events::has_supported_memory_event_fields_v3(fields))))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Memory event schema or field set is unsupported"));
        if (event.event_type == "SymbolStateChanged" &&
            !core::events::has_supported_symbol_event_schema(event.schema_version, fields))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Symbol event schema or field set is unsupported"));
        if (event.event_type == "TypeStateChanged" &&
            !core::events::has_supported_type_event_schema(event.schema_version, fields))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Type event schema or field set is unsupported"));
        std::optional<core::GeneratedSourceFile> generated_source_file;
        if (event.event_type == "GeneratedSourceFileStateChanged") {
            auto decoded_file = core::events::decode_generated_source_file_fields(fields);
            if (event.schema_version != core::events::generated_source_file_event_schema_version || !decoded_file ||
                event.aggregate_kind != "generated_source_file" || decoded_file->id != event.aggregate_id)
                return std::unexpected(!decoded_file
                                           ? decoded_file.error()
                                           : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                               "Generated-source file schema or identity is unsupported"));
            generated_source_file.emplace(std::move(*decoded_file));
        }
        const bool indexed_entity_event = function_event || direct_instruction_event ||
                                          event.event_type == "MemoryStateChanged" ||
                                          event.event_type == "DataObjectStateChanged" ||
                                          event.event_type == "SymbolStateChanged" ||
                                          event.event_type == "TypeStateChanged" ||
                                          event.event_type == "GeneratedSourceFileStateChanged";
        if (!indexed_entity_event)
            return {};
        const auto entity_id = field("id");
        if (entity_id.empty() || entity_id != event.aggregate_id)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Current query index event identity does not match its aggregate"));

        const std::vector<SqliteParameter> current_event_values{
            project_->value(), event.aggregate_kind, entity_id, event.event_id.value(), padded_decimal(event.global_sequence),
            padded_decimal(event.created_at)};
        if (const auto written = execute(
                "INSERT INTO current_entity_events(project_id,aggregate_kind,entity_id,event_id,sequence_key,created_key) "
                "VALUES(?,?,?,?,?,?) ON CONFLICT(project_id,aggregate_kind,entity_id) DO UPDATE SET "
                "event_id=excluded.event_id,sequence_key=excluded.sequence_key,created_key=excluded.created_key;",
                current_event_values);
            !written)
            return written;

        if (event.event_type == "TypeStateChanged") {
            // Multi-event type batches populate these edges in the set-oriented batch writer. A normal RPC type
            // create/update contains one event and reaches this reducer directly, so replace this owner's reverse
            // edges here as part of the same SQLite transaction.
            std::set<std::string, std::less<>> referenced_type_ids;
            if (const auto element_type = field("element_type"); !element_type.empty())
                referenced_type_ids.emplace(element_type);
            const auto reference_field_count = parse_offset(field("field_count"));
            if (!reference_field_count || *reference_field_count > fields.size())
                return std::unexpected(!reference_field_count ? reference_field_count.error()
                                                    : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                        "Type reference field count exceeds its event fields"));
            for (std::uint64_t ordinal{}; ordinal < *reference_field_count; ++ordinal) {
                const auto field_type = field("field." + std::to_string(ordinal) + ".type_id");
                if (!field_type.empty())
                    referenced_type_ids.emplace(field_type);
            }
            const auto has_signature = field("has_signature");
            if (has_signature == "1") {
                if (const auto return_type = field("signature.return_type"); !return_type.empty())
                    referenced_type_ids.emplace(return_type);
                const auto reference_parameter_count = parse_offset(field("signature.parameter_count"));
                if (!reference_parameter_count || *reference_parameter_count > fields.size())
                    return std::unexpected(!reference_parameter_count ? reference_parameter_count.error()
                                                            : core::Error::make(
                                                                  core::DiagnosticCode::event_corrupt,
                                                                  "Type signature parameter count exceeds its event fields"));
                for (std::uint64_t ordinal{}; ordinal < *reference_parameter_count; ++ordinal) {
                    const auto parameter_type = field("signature.parameter." + std::to_string(ordinal) + ".type_id");
                    if (!parameter_type.empty())
                        referenced_type_ids.emplace(parameter_type);
                }
            }
            if (const auto indexed = replace_type_references("type", entity_id, referenced_type_ids); !indexed)
                return indexed;

            // Replace only this type's search rows inside the same event transaction, keeping indexed matches aligned
            // with the authoritative current-entity pointer.
            if (const auto removed_page_rows = execute(
                    "DELETE FROM data_type_search_page_documents WHERE project_id=? AND result_id IN "
                    "(SELECT result_id FROM data_type_search_documents WHERE project_id=? AND type_id=?);",
                    {project_->value(), project_->value(), entity_id});
                !removed_page_rows)
                return removed_page_rows;
            if (const auto removed_fts = execute(
                    "DELETE FROM data_type_search_fts WHERE rowid IN (SELECT rowid FROM "
                    "data_type_search_documents WHERE project_id=? AND type_id=?);",
                    {project_->value(), entity_id});
                !removed_fts)
                return removed_fts;
            if (const auto removed_documents = execute(
                    "DELETE FROM data_type_search_documents WHERE project_id=? AND type_id=?;",
                    {project_->value(), entity_id});
                !removed_documents)
                return removed_documents;

            const auto search_category = [](std::string_view kind) -> std::string_view {
                if (kind == "structure")
                    return "struct";
                if (kind == "enumeration")
                    return "enum";
                if (kind == "typedef")
                    return "typedef";
                if (kind == "pointer")
                    return "pointer";
                if (kind == "array")
                    return "array";
                if (kind == "function_definition")
                    return "function-signature";
                return "primitive";
            };
            const auto append_search_part = [](std::string& text, std::string_view value) {
                if (value.empty() || value.size() > 512U || text.size() >= 16384U)
                    return;
                text.push_back(' ');
                text.append(value.substr(0U, 16384U - text.size()));
            };
            const auto type_name = field("name");
            const auto type_namespace = field("namespace");
            const auto type_namespace_id = field("namespace_id");
            const auto type_path = field("path");
            const auto type_comment = field("comment");
            const auto kind = field("kind");
            const auto type_size = field("size");
            const auto field_count = parse_offset(field("field_count"));
            if (!field_count || *field_count > fields.size())
                return std::unexpected(!field_count ? field_count.error()
                                                    : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                        "Type search field count exceeds its event fields"));
            const auto created_key = padded_decimal(event.created_at);
            const auto insert_document = [&](std::string_view result_id, std::string_view category,
                                             std::string_view name, std::string_view name_space,
                                             std::string_view namespace_id, std::string_view parent_name,
                                             std::string_view source_path,
                                             std::string_view field_type_id, const std::string& search_text)
                -> core::Result<void> {
                if (const auto inserted = execute(
                        "INSERT INTO data_type_search_documents(project_id,type_id,result_id,event_id,category,name,"
                        "namespace,namespace_id,parent_name,type_path,field_type_id,search_text) "
                        "VALUES(?,?,?,?,?,?,?,?,?,?,?,?);",
                        {project_->value(), entity_id, std::string{result_id}, event.event_id.value(),
                         std::string{category}, std::string{name}, std::string{name_space},
                         std::string{namespace_id}, std::string{parent_name}, std::string{source_path},
                         std::string{field_type_id}, search_text});
                    !inserted)
                    return inserted;
                return execute(
                    "INSERT INTO data_type_search_fts(rowid,search_text) SELECT rowid,search_text FROM "
                    "data_type_search_documents WHERE project_id=? AND result_id=?;",
                    {project_->value(), std::string{result_id}});
            };

            std::string type_search_text;
            for (const auto value : {std::string_view{entity_id}, std::string_view{type_name},
                                     std::string_view{type_namespace}, std::string_view{type_path},
                                     std::string_view{type_comment}, std::string_view{kind},
                                     std::string_view{type_size}})
                append_search_part(type_search_text, value);
            append_search_part(type_search_text, "types/");
            append_search_part(type_search_text, type_name + ".h");
            append_search_part(type_search_text, std::to_string(*field_count));
            if (const auto inserted = insert_document(entity_id, search_category(kind), type_name, type_namespace,
                                                       type_namespace_id, {}, type_path, {}, type_search_text);
                !inserted)
                return inserted;

            for (std::uint64_t index = 0U; index < *field_count; ++index) {
                const auto prefix = "field." + std::to_string(index) + ".";
                const auto field_id = field(prefix + "id");
                const auto field_name = field(prefix + "name");
                const auto field_type_id = field(prefix + "type_id");
                const auto field_comment = field(prefix + "comment");
                if (field_id.empty() || field_name.empty())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Type search field row is missing its identity or name"));
                std::string field_search_text;
                for (const auto value : {std::string_view{field_id}, std::string_view{field_name},
                                         std::string_view{field_type_id}, std::string_view{field_comment},
                                         std::string_view{entity_id}, std::string_view{type_name},
                                         std::string_view{type_namespace}, std::string_view{type_path}})
                    append_search_part(field_search_text, value);
                if (const auto inserted = insert_document(field_id, "field", field_name, type_namespace,
                                                           type_namespace_id, type_name, type_path, field_type_id,
                                                           field_search_text);
                    !inserted)
                    return inserted;
            }
            // Populate all recent-page rows for this type with one indexed INSERT..SELECT after its documents have
            // been replaced. This keeps the extra search projection from adding one SQLite statement per field.
            if (const auto indexed = execute(
                    "INSERT INTO data_type_search_page_documents(project_id,type_id,result_id,category,created_key) "
                    "SELECT project_id,type_id,result_id,category,? FROM data_type_search_documents "
                    "WHERE project_id=? AND type_id=?;",
                    {created_key, project_->value(), entity_id});
                !indexed)
                return indexed;
        }

        if (function_event) {
            // Single-function RPC commits bypass persist_function_projection_batch, but still need current signature
            // edges for indexed type-impact queries. Batch commits are handled by that set-oriented writer.
            std::set<std::string, std::less<>> referenced_type_ids;
            if (field("has_signature") == "1") {
                if (const auto return_type = field("signature.return_type"); !return_type.empty())
                    referenced_type_ids.emplace(return_type);
                const auto reference_parameter_count = parse_offset(field("signature.parameter_count"));
                if (!reference_parameter_count || *reference_parameter_count > 4096U)
                    return std::unexpected(!reference_parameter_count ? reference_parameter_count.error()
                                                            : core::Error::make(
                                                                  core::DiagnosticCode::event_corrupt,
                                                                  "Function signature contains too many parameters for type-reference indexing"));
                for (std::uint64_t ordinal{}; ordinal < *reference_parameter_count; ++ordinal) {
                    const auto parameter_type = field("signature.parameter." + std::to_string(ordinal) + ".type");
                    if (!parameter_type.empty())
                        referenced_type_ids.emplace(parameter_type);
                }
            }
            if (const auto indexed = replace_type_references("function", entity_id, referenced_type_ids); !indexed)
                return indexed;

            const auto space = field("space");
            const auto name = field("name");
            const auto name_space = field("namespace");
            const auto namespace_id = field("namespace_id");
            const auto external = field("external");
            const auto undefined_field = field("is_undefined");
            const std::string_view undefined = undefined_field.empty() ? std::string_view{"0"}
                                                                       : std::string_view{undefined_field};
            const auto has_signature = field("has_signature");
            const auto signature_id = field("signature_id");
            const auto entry = parse_offset(field("entry"));
            const auto end = parse_offset(field("end"));
            if (space.empty() || name.empty() || !entry || !end || (external != "0" && external != "1") ||
                (undefined != "0" && undefined != "1") ||
                name_space.empty() != namespace_id.empty()) {
                std::string invalid_fields;
                const auto append_invalid_field = [&invalid_fields](std::string_view field_name, bool invalid) {
                    if (!invalid)
                        return;
                    if (!invalid_fields.empty())
                        invalid_fields += ",";
                    invalid_fields += field_name;
                };
                append_invalid_field("space", space.empty());
                append_invalid_field("name", name.empty());
                append_invalid_field("entry", !entry);
                append_invalid_field("end", !end);
                append_invalid_field("external", external != "0" && external != "1");
                append_invalid_field("is_undefined", undefined != "0" && undefined != "1");
                append_invalid_field("namespace_identity", name_space.empty() != namespace_id.empty());
                return std::unexpected(!entry ? entry.error()
                                             : !end ? end.error()
                                                    : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                        "Function query index contains invalid fields: " +
                                                                            invalid_fields));
            }
            if (has_signature == "1" ? signature_id.size() != 64U
                                      : has_signature != "0" || !signature_id.empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Function query index received an invalid prototype ID"));
            const auto range_count = parse_offset(field("body_range_count"));
            if (!range_count || *range_count > fields.size())
                return std::unexpected(!range_count ? range_count.error()
                                                    : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                        "Function body range count exceeds its fields"));
            const auto key = padded_decimal(*entry);
            // The entity index removes only this candidate's stale entry; a distinct function may share the address.
            if (const auto removed = execute(
                    "DELETE FROM function_current_by_entry WHERE project_id=? AND entity_id=?;",
                    {project_->value(), entity_id});
                !removed)
                return removed;
            if (const auto removed = execute(
                    "DELETE FROM function_current_by_name WHERE project_id=? AND entity_id=?;",
                    {project_->value(), entity_id});
                !removed)
                return removed;
            if (const auto removed = execute(
                    "DELETE FROM function_current_by_range WHERE project_id=? AND entity_id=?;",
                    {project_->value(), entity_id});
                !removed)
                return removed;
            if (const auto removed = execute(
                    "DELETE FROM function_current_prototypes WHERE project_id=? AND entity_id=?;",
                    {project_->value(), entity_id});
                !removed)
                return removed;
            if (const auto named = execute(
                "INSERT INTO function_current_by_name(project_id,entity_id,name,namespace,namespace_id,external,is_undefined,event_id,sequence_key) "
                "VALUES(?,?,?,?,?,?,?,?,?);",
                {project_->value(), entity_id, name, name_space, namespace_id, external, SqliteTextView{undefined},
                     event.event_id.value(),
                     padded_decimal(event.global_sequence)});
                !named)
                return named;
            for (std::uint64_t index = 0; index < *range_count; ++index) {
                const auto prefix = "body_range." + std::to_string(index) + ".";
                const auto range_space = field(prefix + "start_space");
                const auto range_end_space = field(prefix + "end_space");
                const auto range_start = parse_offset(field(prefix + "start"));
                const auto range_end = parse_offset(field(prefix + "end"));
                if (!range_start || !range_end || *range_start > *range_end || range_space != space ||
                    range_end_space != space)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Function range index received an invalid address range"));
                if (const auto indexed_range = execute(
                        "INSERT INTO function_current_by_range(project_id,space,start_key,end_key,range_ordinal,"
                        "entity_id,event_id,sequence_key) VALUES(?,?,?,?,?,?,?,?);",
                        {project_->value(), space, padded_decimal(*range_start), padded_decimal(*range_end),
                         sqlite_integer_or_text(std::to_string(index)), entity_id, event.event_id.value(),
                         padded_decimal(event.global_sequence)});
                    !indexed_range)
                    return indexed_range;
            }
            if (const auto indexed_prototype = execute(
                    "INSERT INTO function_current_prototypes(project_id,entity_id,signature_id,event_id,sequence_key) "
                    "VALUES(?,?,?,?,?);",
                    {project_->value(), entity_id, signature_id, event.event_id.value(),
                     padded_decimal(event.global_sequence)});
                !indexed_prototype)
                return indexed_prototype;
            return execute(
                "INSERT INTO function_current_by_entry(project_id,space,entry_key,end_key,entity_id,event_id,sequence_key) "
                "VALUES(?,?,?,?,?,?,?) ON CONFLICT(project_id,space,entry_key,entity_id) DO UPDATE SET "
                "end_key=excluded.end_key,entity_id=excluded.entity_id,event_id=excluded.event_id,"
                "sequence_key=excluded.sequence_key;",
                {project_->value(), space, key, padded_decimal(*end), entity_id, event.event_id.value(),
                 padded_decimal(event.global_sequence)});
        }
        if (direct_instruction_event) {
            const auto space = field("space");
            const auto address = parse_offset(field("address"));
            if (space.empty() || !address)
                return std::unexpected(!address ? address.error()
                                               : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                   "Instruction query index is missing its address space"));
            const std::vector<std::string> current_values{project_->value(), space, padded_decimal(*address)};
            const auto previous = connection_->query_text_rows_without_span(
                "SELECT entity_id FROM instruction_current_by_address WHERE project_id=? AND space=? AND address_key=?;",
                current_values);
            if (!previous)
                return std::unexpected(previous.error());
            if (!previous->empty() && previous->front().size() == 1U && previous->front().front() != entity_id) {
                if (const auto removed = execute(
                        "DELETE FROM current_entity_events WHERE project_id=? AND aggregate_kind='instruction' "
                        "AND entity_id=?;",
                        {project_->value(), previous->front().front()});
                    !removed)
                    return removed;
                if (const auto removed = execute("DELETE FROM instructions WHERE entity_id=?;",
                                                 {previous->front().front()});
                    !removed)
                    return removed;
            }
            if (const auto removed = execute(
                    "DELETE FROM instruction_current_by_address WHERE project_id=? AND entity_id=?;",
                    {project_->value(), entity_id});
                !removed)
                return removed;
            return execute(
                "INSERT INTO instruction_current_by_address(project_id,space,address_key,entity_id,event_id,sequence_key) "
                "VALUES(?,?,?,?,?,?) ON CONFLICT(project_id,space,address_key) DO UPDATE SET "
                "entity_id=excluded.entity_id,event_id=excluded.event_id,sequence_key=excluded.sequence_key;",
                {project_->value(), space, padded_decimal(*address), entity_id, event.event_id.value(),
                 padded_decimal(event.global_sequence)});
        }
        if (event.event_type == "GeneratedSourceFileStateChanged") {
            const auto& file = *generated_source_file;
            const auto snapshot_field = fields.find("membership_snapshot");
            if (snapshot_field == fields.end() || (snapshot_field->second != "0" && snapshot_field->second != "1"))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Generated-source layout event has an invalid membership flag"));
            if (snapshot_field->second == "0")
                return {};
            if (const auto cleared = execute(
                    "DELETE FROM current_generated_source_members WHERE project_id=? AND file_id=?;",
                    {project_->value(), entity_id});
                !cleared)
                return cleared;
            for (std::size_t index = 0U; index < file.members.size(); ++index) {
                const auto& member = file.members[index];
                if (const auto inserted = execute(
                        "INSERT INTO current_generated_source_members(project_id,file_id,ordinal,entity_kind,entity_id,role) "
                        "VALUES(?,?,?,?,?,?) ON CONFLICT(project_id,entity_kind,entity_id,role) DO UPDATE SET "
                        "file_id=excluded.file_id,ordinal=excluded.ordinal;",
                        {project_->value(), entity_id, static_cast<std::int64_t>(index),
                         std::string{core::generated_source_entity_kind_name(member.entity_kind)}, member.entity_id,
                         std::string{core::generated_source_entity_role_name(member.role)}});
                    !inserted)
                    return inserted;
            }
            return {};
        }
        return {};
    }

public:
    /// Reads one exact mapped-memory region through the persistent address index.
    /// Query cost is one indexed region lookup and remains independent of instruction or symbol cardinality.
    [[nodiscard]] core::Result<std::optional<core::MemoryRegion>> memory_region_at(
        core::Address address) const {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite project memory is not open"));
        const auto rows = connection_->query_parameter_rows(
            "SELECT entity_id,space,CAST(start_address AS TEXT),CAST(end_address AS TEXT),name,readable,writable,"
            "executable,initialized,headers,file_backed,artifact_range_state,artifact_range_start,"
            "artifact_range_length,provenance,content_object_id,content_object_namespace,"
            "CAST(content_object_schema_version AS TEXT),content_object_byte_length FROM memory_regions "
            "WHERE space=? AND start_address<=? AND end_address>=? "
            "ORDER BY start_address DESC,entity_id LIMIT 2;",
            std::array<SqliteParameter, 3>{address.space.name(), sqlite_integer_or_text(address.offset),
                                           sqlite_integer_or_text(address.offset)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<core::MemoryRegion>{};
        if (rows->front().size() != 19U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite mapped memory row has the wrong shape"));
        if (rows->size() > 1U) {
            if (rows->size() != 2U || !detail::same_mapped_region_payload(rows->front(), rows->back()))
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::conflict,
                                      "More than one distinct mapped memory region contains the requested address"));
            const auto overlapping_count = connection_->query_parameter_rows(
                "SELECT COUNT(*) FROM memory_regions WHERE space=? AND start_address<=? AND end_address>=?;",
                std::array<SqliteParameter, 3>{address.space.name(), sqlite_integer_or_text(address.offset),
                                               sqlite_integer_or_text(address.offset)});
            if (!overlapping_count)
                return std::unexpected(overlapping_count.error());
            if (overlapping_count->size() != 1U || overlapping_count->front().size() != 1U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "SQLite mapped-memory overlap count returned an invalid row shape"));
            const auto count = parse_decimal(overlapping_count->front().front());
            if (!count)
                return std::unexpected(count.error());
            if (*count != 2U)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::conflict,
                                      "The requested address overlaps more than two mapped memory records"));
        }
        if (rows->size() != 1U && rows->size() != 2U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite mapped-memory lookup returned an invalid row count"));
        const auto& row = rows->front();
        const auto start = parse_decimal(row[2]);
        const auto end = parse_decimal(row[3]);
        const auto artifact_state = parse_decimal(row[11]);
        const auto schema = parse_decimal(row[17]);
        const auto object_length = parse_decimal(row[18]);
        if (!start || !end || !artifact_state || !schema || !object_length || *start > *end ||
            *artifact_state > std::to_underlying(core::FactState::present) ||
            *schema > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::projection_failure, "SQLite mapped memory row is malformed"));
        core::MemoryRegion region;
        region.id = core::EntityId{row[0]};
        const core::AddressSpaceId space{row[1]};
        region.range = core::AddressRange{core::Address{space, *start}, core::Address{space, *end}};
        region.name = row[4];
        region.permissions = core::MemoryPermissions{row[5] == "1", row[6] == "1", row[7] == "1"};
        region.initialized = row[8] == "1";
        region.headers = row[9] == "1";
        region.file_backed = row[10] == "1";
        region.artifact_range_state = static_cast<core::FactState>(*artifact_state);
        if (region.artifact_range_state == core::FactState::present) {
            const auto artifact_start = parse_decimal(row[12]);
            const auto artifact_length = parse_decimal(row[13]);
            if (!artifact_start || !artifact_length)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "SQLite memory artifact range is malformed"));
            region.artifact_range = std::pair{*artifact_start, *artifact_length};
        }
        region.provenance = row[14];
        region.content_object_id = row[15];
        region.content_object_namespace = row[16];
        region.content_object_schema_version = static_cast<std::uint32_t>(*schema);
        region.content_object_byte_length = *object_length;
        if (rows->size() == 2U)
            region.headers = row[9] == "1" || rows->back()[9] == "1";
        return std::optional<core::MemoryRegion>{std::move(region)};
    }

    /// Reads only memory-region rows whose starts fall inside one scope plus the region containing its first byte.
    /// The address index bounds the query to the selected scope; result memory is capped at 512 regions.
    [[nodiscard]] core::Result<std::vector<core::MemoryRegion>>
    memory_regions_in_range(core::AddressRange range, std::size_t limit = 512U) const {
        constexpr std::size_t maximum_region_range_page_size{512U};
        if (range.start.space.empty() || range.start.space != range.end.space ||
            range.end.offset < range.start.offset || limit == 0U || limit > maximum_region_range_page_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Mapped memory query requires one valid bounded address range"));
        std::vector<core::MemoryRegion> regions;
        const auto first_region = memory_region_at(range.start);
        if (!first_region)
            return std::unexpected(first_region.error());
        if (*first_region)
            regions.push_back(std::move(**first_region));
        if (range.start.offset < range.end.offset) {
            const auto rows = connection_->query_parameter_rows(
                "SELECT entity_id,space,CAST(start_address AS TEXT),CAST(end_address AS TEXT),name,readable,writable,"
                "executable,initialized,headers,file_backed,artifact_range_state,artifact_range_start,"
                "artifact_range_length,provenance,content_object_id,content_object_namespace,"
                "CAST(content_object_schema_version AS TEXT),content_object_byte_length FROM memory_regions "
                "WHERE space=? AND start_address>? AND start_address<=? ORDER BY start_address LIMIT ?;",
                std::array<SqliteParameter, 4>{range.start.space.name(), sqlite_integer_or_text(range.start.offset),
                                               sqlite_integer_or_text(range.end.offset),
                                               static_cast<std::int64_t>(limit + 1U)});
            if (!rows)
                return std::unexpected(rows.error());
            const auto decode_region = [](const std::vector<std::string>& row) -> core::Result<core::MemoryRegion> {
                if (row.size() != 19U)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                             "SQLite mapped memory row has the wrong shape"));
                const auto start = parse_decimal(row[2]);
                const auto end = parse_decimal(row[3]);
                const auto artifact_state = parse_decimal(row[11]);
                const auto schema = parse_decimal(row[17]);
                const auto object_length = parse_decimal(row[18]);
                if (!start || !end || !artifact_state || !schema || !object_length || *start > *end ||
                    *artifact_state > std::to_underlying(core::FactState::present) ||
                    *schema > std::numeric_limits<std::uint32_t>::max())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                             "SQLite mapped memory row is malformed"));
                core::MemoryRegion region;
                region.id = core::EntityId{row[0]};
                const core::AddressSpaceId space{row[1]};
                region.range = core::AddressRange{core::Address{space, *start}, core::Address{space, *end}};
                region.name = row[4];
                region.permissions = core::MemoryPermissions{row[5] == "1", row[6] == "1", row[7] == "1"};
                region.initialized = row[8] == "1";
                region.headers = row[9] == "1";
                region.file_backed = row[10] == "1";
                region.artifact_range_state = static_cast<core::FactState>(*artifact_state);
                if (region.artifact_range_state == core::FactState::present) {
                    const auto artifact_start = parse_decimal(row[12]);
                    const auto artifact_length = parse_decimal(row[13]);
                    if (!artifact_start || !artifact_length)
                        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                                 "SQLite memory artifact range is malformed"));
                    region.artifact_range = std::pair{*artifact_start, *artifact_length};
                }
                region.provenance = row[14];
                region.content_object_id = row[15];
                region.content_object_namespace = row[16];
                region.content_object_schema_version = static_cast<std::uint32_t>(*schema);
                region.content_object_byte_length = *object_length;
                return region;
            };
            for (const auto& row : *rows) {
                auto region = decode_region(row);
                if (!region)
                    return std::unexpected(region.error());
                regions.push_back(std::move(*region));
            }
        }
        std::ranges::sort(regions, [](const core::MemoryRegion& left, const core::MemoryRegion& right) {
            if (left.range.start != right.range.start)
                return left.range.start < right.range.start;
            if (left.range.end != right.range.end)
                return left.range.end < right.range.end;
            return left.id.value() < right.id.value();
        });
        std::vector<core::MemoryRegion> canonical_regions;
        canonical_regions.reserve(regions.size());
        for (auto& region : regions) {
            if (!canonical_regions.empty() &&
                (canonical_regions.back().id == region.id ||
                 detail::same_mapped_region_payload(canonical_regions.back(), region))) {
                const bool headers = canonical_regions.back().headers || region.headers;
                if (region.headers && !canonical_regions.back().headers)
                    canonical_regions.back() = std::move(region);
                canonical_regions.back().headers = headers;
                continue;
            }
            canonical_regions.push_back(std::move(region));
        }
        regions = std::move(canonical_regions);
        if (regions.size() > limit)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable,
                                  "One mapped-memory scope contains more than 512 overlapping regions"));
        return regions;
    }

    /// Reads a bounded contiguous interval of event kinds from the indexed project history.
    /// @param project Project identity whose event history is inspected.
    /// @param after Exclusive revision at the start of the interval.
    /// @param through Inclusive revision at the end of the interval.
    /// @param maximum_events Hard cap on returned event kinds.
    /// @return Ordered event kinds when the interval is complete and within the cap.
    [[nodiscard]] core::Result<std::vector<std::string>> event_types_between(const core::ProjectId& project,
                                                                             core::Revision after,
                                                                             core::Revision through,
                                                                             std::size_t maximum_events) const {
        constexpr std::size_t hard_maximum_events{4096U};
        telemetry::Span span{"storage.sqlite_event_log_index.event_types_between", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project.value());
        span.attribute("recode.project.revision.after", static_cast<std::int64_t>(after.value));
        span.attribute("recode.project.revision.through", static_cast<std::int64_t>(through.value));
        span.attribute("recode.storage.event_history.maximum_rows", static_cast<std::int64_t>(maximum_events));
        if (!connection_ || !project_ || *project_ != project || through.value <= after.value || maximum_events == 0U ||
            maximum_events > hard_maximum_events) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Event-history interval requires an open project and a bounded range");
            span.fail(error, "validate_interval");
            return std::unexpected(error);
        }
        if (through.value - after.value > maximum_events) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Event-history interval exceeds its bounded inspection limit");
            span.attribute("recode.storage.event_history.result", "over_limit");
            span.fail(error, "validate_interval_size");
            return std::unexpected(error);
        }
        const std::vector<std::string> values{project.value(), padded_decimal(after.value),
                                              padded_decimal(through.value),
                                              std::to_string(static_cast<std::uint64_t>(maximum_events) + 1U)};
        const auto rows = connection_->query_text_rows(
            "SELECT sequence_key,event_type FROM event_history WHERE project_id=? AND sequence_key>? "
            "AND sequence_key<=? ORDER BY sequence_key ASC LIMIT ?;",
            values);
        if (!rows) {
            span.fail(rows.error(), "query_event_types");
            return std::unexpected(rows.error());
        }
        if (rows->size() > maximum_events) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Event-history interval exceeds its bounded inspection limit");
            span.attribute("recode.storage.event_history.result", "over_limit");
            span.fail(error, "validate_interval_size");
            return std::unexpected(error);
        }
        std::vector<std::string> event_types;
        event_types.reserve(rows->size());
        auto expected_sequence = after.value;
        for (const auto& row : *rows) {
            if (row.size() != 2U || row[1].empty()) {
                const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite event-history interval has a malformed row");
                span.fail(error, "validate_event_history_row");
                return std::unexpected(error);
            }
            const auto sequence = parse_decimal(row[0]);
            if (expected_sequence == std::numeric_limits<std::uint64_t>::max() || !sequence ||
                *sequence != expected_sequence + 1U) {
                const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite event-history interval is not contiguous");
                span.fail(error, "validate_event_history_sequence");
                return std::unexpected(error);
            }
            expected_sequence = *sequence;
            event_types.push_back(row[1]);
        }
        if (expected_sequence != through.value) {
            const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "SQLite event-history interval does not reach the requested revision");
            span.fail(error, "validate_event_history_head");
            return std::unexpected(error);
        }
        span.attribute("recode.storage.event_history.returned_rows", static_cast<std::int64_t>(event_types.size()));
        span.result("loaded");
        return event_types;
    }

    /// Reads one bounded, newest-first page from the project history index using an immutable sequence watermark.
    /// @param filter Validated server-side query and exact facet/cursor constraints.
    /// @return Matching summary rows and the next exclusive sequence, or an SQLite/history validation error.
    [[nodiscard]] core::Result<core::events::EventHistoryPage>
    event_history_page(const core::events::EventHistoryFilter& filter) const {
        if (!connection_ || !project_)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::projection_failure, "SQLite project history is not open"));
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

    /// Loads one selected event from authoritative history and exposes its complete canonical payload.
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
            "h.checksum,h.search_text,h.title,h.summary,h.description,h.operation_id "
            "FROM event_history h WHERE h.project_id=? AND h.event_id=? AND h.sequence_key<=? LIMIT 1;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<core::events::EventHistoryDetail>{};
        const auto& row = rows->front();
        if (row.size() != 18U)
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
        if (!event_store_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "The selected event payload cannot be loaded without the authoritative event store",
                "Open the project with its event log attached to the SQLite history projection."));
        auto authoritative = event_store_->read_event(*project_, core::EventId{summary.event_id});
        if (!authoritative)
            return std::unexpected(authoritative.error());
        if (!*authoritative)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "The selected history row has no matching event in authoritative storage",
                "Rebuild the disposable history projection from the active event log."));
        const auto& source_event = **authoritative;
        const auto source_causation = source_event.causation
                                          ? std::optional<std::string>{source_event.causation->value()}
                                          : std::nullopt;
        if (source_event.event_id.value() != summary.event_id || source_event.project != *project_ ||
            source_event.global_sequence != summary.global_sequence || source_event.created_at != summary.created_at ||
            source_event.aggregate_kind != summary.aggregate_kind || source_event.aggregate_id != summary.aggregate_id ||
            source_event.event_type != summary.event_type || source_event.schema_version != summary.schema_version ||
            source_event.correlation.value() != summary.correlation_id || source_causation != summary.causation_id ||
            source_event.source_service != summary.source_service ||
            source_event.idempotency_key != summary.idempotency_key ||
            source_event.payload_length != summary.payload_length || source_event.checksum != summary.checksum ||
            source_event.payload.size() != summary.payload_length)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "The selected SQLite history metadata does not match its authoritative event",
                "Rebuild the disposable history projection from the active event log."));
        core::events::EventHistoryDetail detail;
        detail.summary = std::move(summary);
        detail.payload = source_event.payload;
        detail.payload_encoding = history_payload_encoding(detail.summary.event_type);
        detail.fields = history_fields(detail.summary.event_type, detail.summary.schema_version, detail.payload);
        const bool decoder_supported = detail.payload_encoding != "opaque";
        detail.details_availability = decoder_supported ? "available" : "unsupported";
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
            "SELECT COALESCE((SELECT sequence FROM projection_checkpoint WHERE project_id=?),0);", values);
        if (!sequence) {
            if (sequence.error().message.find("returned no row") != std::string::npos)
                return core::Revision{0};
            return std::unexpected(sequence.error());
        }
        return core::Revision{*sequence};
    }

    /// Reads the complete durable history identity stored with this project's replaceable rows.
    /// @param project Project identity used to select one checkpoint row.
    /// @return Verified-shape metadata, an empty optional when no row exists, or a storage/corruption diagnostic.
    [[nodiscard]] core::Result<std::optional<core::contracts::ProjectionCheckpoint>>
    checkpoint_state(const core::ProjectId& project) const override {
        if (!connection_ || !project_ || *project_ != project)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite projection checkpoint requires the matching project store to be open"));
        const std::vector<std::string> values{project.value()};
        const auto rows = connection_->query_text_rows(
            "SELECT project_id,sequence,last_event_id,branch_identity,log_prefix_identity,schema_version,"
            "resolver_version,object_manifest_identity FROM projection_checkpoint WHERE project_id=?;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<core::contracts::ProjectionCheckpoint>{};
        if (rows->size() != 1U || rows->front().size() != 8U || rows->front()[0] != project.value())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "SQLite projection checkpoint row has an invalid shape"));
        const auto& row = rows->front();
        const auto sequence = parse_decimal(row[1]);
        const auto schema = parse_decimal(row[5]);
        const auto resolver = parse_decimal(row[6]);
        if (!sequence || !schema || !resolver ||
            *schema > std::numeric_limits<std::uint32_t>::max() ||
            *resolver > std::numeric_limits<std::uint32_t>::max() ||
            ((*sequence == 0U) != row[2].empty()) || row[3].empty() || row[4].empty() || row[7].empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "SQLite projection checkpoint metadata is malformed"));
        core::contracts::ProjectionCheckpoint checkpoint{
            project,
            core::Revision{*sequence},
            row[2].empty() ? std::nullopt : std::optional<core::EventId>{core::EventId{row[2]}},
            row[3],
            row[4],
            static_cast<std::uint32_t>(*schema),
            static_cast<std::uint32_t>(*resolver),
            row[7]};
        checkpoint_revision_ = checkpoint.revision;
        object_manifest_identity_ = checkpoint.object_manifest_identity;
        return std::optional<core::contracts::ProjectionCheckpoint>{std::move(checkpoint)};
    }

    /// Reads the projection's durable event-log head after confirming its event-history row agrees with the checkpoint.
    /// @param project Project identity whose current checkpoint and newest event-history row are compared.
    /// @return The exact durable history head, an empty optional for a project with no checkpoint, or a corruption
    /// error.
    [[nodiscard]] core::Result<std::optional<core::contracts::EventHistoryPosition>>
    event_history_head(const core::ProjectId& project) const override {
        telemetry::Span span{"storage.sqlite_event_log_index.history_head", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project.value());
        if (!connection_ || !project_ || *project_ != project) {
            const auto error = core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite event-log index requires the matching project database to be open");
            span.fail(error, "validate_open_store");
            return std::unexpected(error);
        }
        const std::vector<std::string> values{project.value()};
        const auto checkpoint_rows = connection_->query_text_rows(
            "SELECT sequence,last_event_id,log_prefix_identity FROM projection_checkpoint "
            "WHERE project_id=? LIMIT 1;",
            values);
        if (!checkpoint_rows) {
            span.fail(checkpoint_rows.error(), "read_checkpoint_head");
            return std::unexpected(checkpoint_rows.error());
        }
        if (checkpoint_rows->empty()) {
            span.result("no_checkpoint");
            return std::optional<core::contracts::EventHistoryPosition>{};
        }
        if (checkpoint_rows->size() != 1U || checkpoint_rows->front().size() != 3U) {
            const auto error = core::Error::make(
                core::DiagnosticCode::event_corrupt, "SQLite projection checkpoint has an invalid history-head row");
            span.fail(error, "validate_checkpoint_head_shape");
            return std::unexpected(error);
        }
        const auto revision = parse_decimal(checkpoint_rows->front()[0]);
        if (!revision) {
            span.fail(revision.error(), "parse_checkpoint_revision");
            return std::unexpected(revision.error());
        }
        const auto& last_event_value = checkpoint_rows->front()[1];
        const auto& prefix_identity = checkpoint_rows->front()[2];
        const bool empty_checkpoint = *revision == 0U;
        if (prefix_identity.empty() || (empty_checkpoint && !last_event_value.empty()) ||
            (!empty_checkpoint && last_event_value.empty())) {
            const auto error = core::Error::make(
                core::DiagnosticCode::event_corrupt, "SQLite projection checkpoint has an invalid event-history head");
            span.fail(error, "validate_checkpoint_head");
            return std::unexpected(error);
        }
        const auto rows = connection_->query_text_rows(
            "SELECT event_id,sequence_key FROM event_history WHERE project_id=? "
            "ORDER BY sequence_key DESC LIMIT 1;",
            values);
        if (!rows) {
            span.fail(rows.error(), "read_history_head");
            return std::unexpected(rows.error());
        }
        bool history_head_matches = empty_checkpoint ? rows->empty() : false;
        if (!empty_checkpoint && rows->size() == 1U && rows->front().size() == 2U) {
            const auto history_revision = parse_decimal(rows->front()[1]);
            history_head_matches = history_revision && rows->front()[0] == last_event_value &&
                                   *history_revision == *revision;
        }
        if (!history_head_matches) {
            const auto error = core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "SQLite event history head disagrees with its durable projection checkpoint");
            span.fail(error, "validate_history_head");
            return std::unexpected(error);
        }
        core::contracts::EventHistoryPosition position{
            project, core::Revision{*revision},
            empty_checkpoint ? std::optional<core::EventId>{}
                             : std::optional<core::EventId>{core::EventId{last_event_value}},
            prefix_identity};
        span.attribute("recode.project.revision", static_cast<std::int64_t>(position.revision.value));
        span.result("loaded");
        return std::optional<core::contracts::EventHistoryPosition>{std::move(position)};
    }

    /// Resolves event identities through the event-history primary key without loading unrelated log records.
    /// @param project Project identity that scopes the requested IDs.
    /// @param event_ids Stable IDs in caller order; repeated IDs remain repeated in the returned vector.
    /// @return One optional sequence per input ID in the same order, or a bounded SQLite query diagnostic.
    [[nodiscard]] core::Result<std::vector<std::optional<core::Revision>>>
    event_sequences(const core::ProjectId& project, std::span<const core::EventId> event_ids) const override {
        telemetry::Span span{"storage.sqlite_event_log_index.event_sequences", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage", nullptr,
                             telemetry::detailed_span_enabled("storage.sqlite_event_log_index.event_sequences",
                                                              "storage")};
        span.attribute("recode.project.id", project.value());
        span.attribute("recode.event_store.index.requested_count", static_cast<std::int64_t>(event_ids.size()));
        if (!connection_ || !project_ || *project_ != project) {
            const auto error = core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite event-log index requires the matching project database to be open");
            span.fail(error, "validate_open_store");
            return std::unexpected(error);
        }
        std::vector<std::optional<core::Revision>> result(event_ids.size());
        constexpr std::size_t maximum_ids_per_query{900U};
        for (std::size_t first{}; first < event_ids.size(); first += maximum_ids_per_query) {
            const auto count = std::min(maximum_ids_per_query, event_ids.size() - first);
            std::string sql{"SELECT event_id,sequence_key FROM event_history WHERE project_id=? AND event_id IN ("};
            std::vector<std::string> values;
            values.reserve(count + 1U);
            values.push_back(project.value());
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql.push_back('?');
                values.push_back(event_ids[first + index].value());
            }
            sql.append(");");
            const auto rows = connection_->query_text_rows(sql, values);
            if (!rows) {
                span.fail(rows.error(), "lookup_event_ids");
                return std::unexpected(rows.error());
            }
            std::unordered_map<std::string, core::Revision> found;
            found.reserve(rows->size());
            for (const auto& row : *rows) {
                if (row.size() != 2U)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "SQLite event identity index returned an unexpected row shape"));
                const auto revision = parse_decimal(row[1]);
                if (!revision)
                    return std::unexpected(revision.error());
                found.emplace(row[0], core::Revision{*revision});
            }
            for (std::size_t index{}; index < count; ++index) {
                const auto match = found.find(event_ids[first + index].value());
                if (match != found.end())
                    result[first + index] = match->second;
            }
        }
        const auto found_count = static_cast<std::size_t>(std::ranges::count_if(result, [](const auto& value) {
            return value.has_value();
        }));
        span.attribute("recode.event_store.index.found_count", static_cast<std::int64_t>(found_count));
        span.result("resolved");
        return result;
    }

    /// Looks up existing producer keys in bounded chunks of the persistent partial B-tree index.
    /// @param project Project identity that scopes all candidate keys.
    /// @param idempotency_keys Non-empty idempotency keys; duplicates are removed before querying.
    /// @return The earliest matching event for each requested key, or an SQLite/index diagnostic.
    [[nodiscard]] core::Result<std::vector<core::contracts::EventIdempotencyMatch>> event_idempotency_matches(
        const core::ProjectId& project, std::span<const std::string_view> idempotency_keys) const override {
        telemetry::Span span{"storage.sqlite_event_log_index.idempotency", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project.value());
        span.attribute("recode.event_store.index.requested_count",
                       static_cast<std::int64_t>(idempotency_keys.size()));
        if (!connection_ || !project_ || *project_ != project) {
            const auto error = core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite event-log index requires the matching project database to be open");
            span.fail(error, "validate_open_store");
            return std::unexpected(error);
        }
        std::vector<std::string> unique_keys;
        unique_keys.reserve(idempotency_keys.size());
        std::unordered_set<std::string> seen;
        seen.reserve(idempotency_keys.size());
        for (const auto key : idempotency_keys)
            if (!key.empty() && seen.emplace(key).second)
                unique_keys.emplace_back(key);
        std::vector<core::contracts::EventIdempotencyMatch> result;
        constexpr std::size_t maximum_keys_per_query{900U};
        for (std::size_t first{}; first < unique_keys.size(); first += maximum_keys_per_query) {
            const auto count = std::min(maximum_keys_per_query, unique_keys.size() - first);
            std::string sql{
                "SELECT event.idempotency_key,event.event_id,event.sequence_key FROM event_history AS event "
                "WHERE event.project_id=? AND event.idempotency_key<>'' "
                "AND event.idempotency_key IN ("};
            std::vector<std::string> values;
            values.reserve(count + 1U);
            values.push_back(project.value());
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql.push_back('?');
                values.push_back(unique_keys[first + index]);
            }
            // Repeat the partial-index predicate in the correlated MIN subquery. SQLite does not infer that an
            // equality to the outer non-empty key satisfies the partial-index predicate, so omitting it scans every
            // event for this project to find the earliest matching idempotency key.
            sql.append(") AND event.sequence_key=(SELECT MIN(previous.sequence_key) FROM event_history AS previous "
                       "WHERE previous.project_id=event.project_id AND "
                       "previous.idempotency_key=event.idempotency_key AND previous.idempotency_key<>''); ");
            const auto rows = connection_->query_text_rows(sql, values);
            if (!rows) {
                span.fail(rows.error(), "lookup_idempotency_keys");
                return std::unexpected(rows.error());
            }
            for (const auto& row : *rows) {
                if (row.size() != 3U)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "SQLite idempotency index returned an unexpected row shape"));
                const auto revision = parse_decimal(row[2]);
                if (!revision)
                    return std::unexpected(revision.error());
                result.push_back(core::contracts::EventIdempotencyMatch{
                    row[0], core::EventId{row[1]}, core::Revision{*revision}});
            }
        }
        span.attribute("recode.event_store.index.found_count", static_cast<std::int64_t>(result.size()));
        span.result("resolved");
        return result;
    }

    /// Confirms this checkpoint uses active reducers and matches the current listing-object manifest metadata.
    /// Object payloads are content-addressed and checked by ObjectStore when a listing query reads them. Verifying
    /// every immutable pack here would decompress the entire listing store on each project open.
    /// @param checkpoint Persisted metadata selected by checkpoint_state.
    /// @return True when versions and the active manifest identity agree; false selects a rebuild.
    [[nodiscard]] core::Result<bool> checkpoint_state_is_current(
        const core::contracts::ProjectionCheckpoint& checkpoint) const override {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite projection store is not open"));
        if (checkpoint.project != *project_ || checkpoint.schema_version != format_versions::sqlite_projection_schema ||
            checkpoint.resolver_version != format_versions::sqlite_projection_resolver)
            return false;
        // Verify the SQLite scope-to-object manifest without touching object payload bytes. SQLite commits the active
        // manifest and its checkpoint atomically; ObjectStore performs segment checksums when each chunk is read.
        const auto manifest_identity = current_object_manifest_identity(false);
        if (!manifest_identity)
            return std::unexpected(manifest_identity.error());
        return *manifest_identity == checkpoint.object_manifest_identity;
    }

    /// Clears every derived project row in one transaction while preserving the open database and its readers.
    /// @param project Project identity whose disposable current-state rows are being reset.
    /// @return Success after all projection tables are empty, or the first SQLite rollback/storage diagnostic.
    [[nodiscard]] core::Result<void> reset_for_rebuild(const core::ProjectId& project) override {
        telemetry::Span span{"storage.sqlite_projection.reset_for_rebuild", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project.value());
        if (!connection_ || !project_ || *project_ != project) {
            const auto error = core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite projection reset requires the matching project database to be open");
            span.fail(error, "validate_open_store");
            return std::unexpected(error);
        }
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun) {
            span.fail(begun.error(), "begin_reset_transaction");
            return std::unexpected(begun.error());
        }
        static constexpr std::array<std::string_view, 51> derived_tables{
            "projection_checkpoint", "applied_events", "event_history", "event_history_fts_v2_keys",
            "event_history_fts_v2", "instructions", "listing_chunk_scopes", "listing_scopes", "listing_chunks",
            "listing_active_publications", "listing_scope_row_counts", "listing_rank_dirty_scopes",
            "listing_rank_blocks", "listing_rank_superblocks", "listing_rank_megablocks", "listing_rank_gigablocks",
            "listing_rank_totals",
            "listing_rank_backfill_state", "listing_rank_backfill_scopes",
            "listing_rank_dirty_blocks", "listing_rank_dirty_superblocks", "listing_rank_dirty_megablocks",
            "listing_rank_dirty_gigablocks",
            "listing_instruction_overlays", "functions", "memory_regions", "symbols",
            "symbol_search_fts", "analysis_runs",
            "data_object_string_search_fts", "data_objects", "data_types",
            "generated_source_files", "current_generated_source_members",
            "data_type_search_documents", "data_type_search_fts", "data_type_search_page_documents",
            "data_type_search_category_counts", "data_type_search_page_state", "reference_scope_heads",
            "reference_set_parts", "references_projection",
            "current_entity_events", "function_current_by_entry", "function_current_by_range",
            "function_current_by_name", "function_current_prototypes",
            "current_type_references",
            "instruction_current_by_address", "listing_bookmarks",
            "listing_bookmark_search_fts"};
        for (const auto table : derived_tables) {
            // External-content FTS cannot reconstruct prior indexed text after another reset has removed its content.
            const auto statement = table == "data_object_string_search_fts"
                                       ? "INSERT INTO data_object_string_search_fts(data_object_string_search_fts) "
                                         "VALUES('delete-all');"
                                       : "DELETE FROM " + std::string{table} + ";";
            const auto deleted = connection_->execute(statement);
            if (!deleted) {
                const auto rolled_back = connection_->execute("ROLLBACK;");
                auto error = deleted.error();
                if (!rolled_back) {
                    error.message.append("; projection-reset rollback also failed: ");
                    error.message.append(rolled_back.error().message);
                }
                span.fail(error, "clear_derived_table");
                return std::unexpected(std::move(error));
            }
        }
        const std::vector<std::string> totals_values{project.value()};
        const auto totals = connection_->execute(
            "INSERT INTO listing_rank_totals(project_id,expanded_rows,compact_rows,candidate_rows) "
            "VALUES(?,0,0,0);",
            totals_values);
        if (!totals) {
            const auto rolled_back = connection_->execute("ROLLBACK;");
            auto error = totals.error();
            if (!rolled_back) {
                error.message.append("; projection-reset rollback also failed: ");
                error.message.append(rolled_back.error().message);
            }
            span.fail(error, "reset_listing_rank_totals");
            return std::unexpected(std::move(error));
        }
        const auto type_search_state = connection_->execute_cached(
            "INSERT INTO data_type_search_page_state(project_id,version) VALUES(?,1);",
            std::array<SqliteParameter, 1>{project.value()});
        if (!type_search_state) {
            const auto rolled_back = connection_->execute("ROLLBACK;");
            auto error = type_search_state.error();
            if (!rolled_back) {
                error.message.append("; projection-reset rollback also failed: ");
                error.message.append(rolled_back.error().message);
            }
            span.fail(error, "reset_type_search_page_state");
            return std::unexpected(std::move(error));
        }
        const std::vector<SqliteParameter> backfill_state_values{project.value()};
        const auto backfill_state = connection_->execute_cached(
            "INSERT INTO listing_rank_backfill_state(project_id,ready,queue_initialized,completed_scopes,total_scopes) "
            "VALUES(?,0,0,0,0);",
            backfill_state_values);
        if (!backfill_state) {
            const auto rolled_back = connection_->execute("ROLLBACK;");
            auto error = backfill_state.error();
            if (!rolled_back) {
                error.message.append("; projection-reset rollback also failed: ");
                error.message.append(rolled_back.error().message);
            }
            span.fail(error, "reset_listing_rank_backfill_state");
            return std::unexpected(std::move(error));
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            const auto rolled_back = connection_->execute("ROLLBACK;");
            auto error = committed.error();
            if (!rolled_back) {
                error.message.append("; projection-reset rollback also failed: ");
                error.message.append(rolled_back.error().message);
            }
            span.fail(error, "commit_reset_transaction");
            return std::unexpected(std::move(error));
        }
        checkpoint_revision_ = core::Revision{0U};
        object_manifest_identity_ = empty_object_manifest_identity();
        span.result("derived_rows_cleared");
        telemetry::log(telemetry::Severity::info, "storage", "Cleared disposable SQLite projection rows",
                       std::array{telemetry::Field{"recode.project.id", project.value()},
                                  telemetry::Field{"recode.storage.sqlite.reset.reason",
                                                   std::string{"checkpoint_invalid_or_full_rebuild"}}});
        return {};
    }

    /// Flushes the SQLite connection using an explicit checkpoint command.
    [[nodiscard]] core::Result<void> flush() override {
        telemetry::Span span{"storage.sqlite_projection.flush", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.sqlite.checkpoint.mode",
                       database_location_.in_memory ? "not_applicable_memory_database" : "PASSIVE");
        if (!connection_)
            return {};
        if (database_location_.in_memory) {
            // The authoritative event log already owns durable recovery data; an in-memory DB has no WAL to checkpoint.
            span.result("memory_database");
            return {};
        }
        const auto settings = connection_->pragma_settings();
        if (!settings) {
            span.attribute("recode.storage.sqlite.failure_stage", "inspect_journal_mode");
            span.fail(settings.error(), "inspect_journal_mode");
            return std::unexpected(settings.error());
        }
        if (settings->journal_mode == "delete") {
            // DELETE mode removes its rollback journal at each commit, so there is no retained WAL to checkpoint.
            span.attribute("recode.storage.sqlite.checkpoint.mode", "not_applicable_delete_journal");
            span.result("rollback_journal");
            return {};
        }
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
    /// Identifies SQLite's structural corruption diagnostics that can be repaired by rebuilding disposable rows.
    /// @param error Diagnostic returned by opening, inspecting, or creating the projection schema.
    /// @return True only for recognized malformed-database errors; unrelated I/O and permission failures stay visible.
    [[nodiscard]] static bool is_rebuildable_sqlite_corruption(const core::Error& error) {
        std::string message{error.message};
        std::ranges::transform(message, message.begin(), [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        });
        return message.find("malformed") != std::string::npos ||
               message.find("not a database") != std::string::npos ||
               message.find("database disk image") != std::string::npos;
    }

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
            "SELECT h.event_id,h.event_type,h.schema_version FROM event_history h WHERE h.project_id=? AND h.aggregate_kind=? AND "
            "h.aggregate_id=? AND h.sequence_key<? AND h.event_type IN ('TypeStateChanged','TypeRemoved') "
            "ORDER BY h.sequence_key DESC LIMIT 1;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<std::pair<std::string, std::vector<core::events::EventHistoryField>>>{};
        if (!event_store_)
            return std::optional<std::pair<std::string, std::vector<core::events::EventHistoryField>>>{};
        const auto& row = rows->front();
        if (row.size() != 3U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite type history row has an unexpected shape"));
        const auto schema_version = parse_decimal(row[2]);
        if (!schema_version || *schema_version > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite type history schema version is malformed"));
        if (row[1] == "TypeStateChanged" && *schema_version != core::events::type_event_schema_version)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "The preceding type event uses a schema that is unsupported by the active runtime"));
        auto prior = event_store_->read_event(*project_, core::EventId{row[0]});
        if (!prior)
            return std::unexpected(prior.error());
        if (!*prior || (**prior).global_sequence >= event.global_sequence || (**prior).event_type != row[1] ||
            (**prior).schema_version != *schema_version || (**prior).aggregate_kind != event.aggregate_kind ||
            (**prior).aggregate_id != event.aggregate_id)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "The preceding type-history row does not match its authoritative event",
                "Rebuild the disposable type-history projection from the active event log."));
        auto fields = history_fields(row[1], static_cast<std::uint32_t>(*schema_version), (**prior).payload);
        return std::optional<std::pair<std::string, std::vector<core::events::EventHistoryField>>>{
            std::in_place, row[1], std::move(fields)};
    }

    /// Identifies durable event kinds whose payload contract is the escaped key/value codec.
    /// @param event_type Exact versioned event spelling from the authoritative envelope.
    /// @return True only when the decoder may safely treat payload bytes as UTF-8 key/value text.
    [[nodiscard]] static bool is_field_payload_event(std::string_view event_type) {
        static constexpr std::array event_types{
            "ProjectCreated", "ProjectInputsChanged", "MemoryStateChanged", "DataObjectStateChanged",
            "DataObjectRemoved", "ListingStateChanged",
            "BookmarkStateChanged", "BookmarkRemoved",
            "InstructionOverrideChanged",
            "ListingChunkPublished", "ListingChunkUnpublished",
            "AnalyzerReferenceSetManifest",
            "FunctionStateChanged", "SymbolStateChanged", "SymbolRemoved", "TypeStateChanged",
            "TypeRemoved", "GeneratedSourceFileStateChanged",
            "GeneratedSourceFileRemoved", "GeneratedSourceMemberStateChanged", "GeneratedSourceMemberRemoved",
            "AnalysisRunStateChanged",
            "ProjectMigrationImported"};
        return event_type == core::events::analyzer_reference_set_state_changed_event_type ||
               event_type == core::events::analyzer_reference_set_manifest_event_type ||
               std::ranges::find(event_types, event_type) != event_types.end();
    }

    /// Returns a stable payload schema label before any bytes cross the RPC boundary.
    /// @param event_type Exact event spelling persisted in the authoritative envelope.
    /// @return A known payload codec or `opaque` for event kinds without a registered decoder.
    [[nodiscard]] static std::string history_payload_encoding(std::string_view event_type) {
        if (event_type == core::events::analyzer_reference_set_part_event_type)
            return "recode-fields-v1";
        if (is_field_payload_event(event_type))
            return "recode-fields-v1";
        return "opaque";
    }

    /// Decodes inspector parameters through the schema that owns one event kind.
    /// @param event_type Exact envelope type used to select the registered event decoder.
    /// @param schema_version Payload schema version recorded by the event writer.
    /// @param payload Complete or explicitly bounded payload bytes selected for the inspector.
    /// @return Stable readable and technical fields; unsupported schemas retain their raw bytes separately.
    [[nodiscard]] static std::vector<core::events::EventHistoryField>
    history_fields(std::string_view event_type, std::uint32_t schema_version, std::string_view payload,
                   const std::map<std::string, std::string>* decoded_fields = nullptr) {
        using core::events::EventHistoryField;
        std::vector<EventHistoryField> fields;
        std::map<std::string, std::string> owned_decoded_fields;
        bool decoded_fields_loaded{};
        const auto decoded_values = [&]() -> const std::map<std::string, std::string>& {
            if (decoded_fields != nullptr)
                return *decoded_fields;
            if (!decoded_fields_loaded) {
                owned_decoded_fields = core::events::decode_fields(payload);
                decoded_fields_loaded = true;
            }
            return owned_decoded_fields;
        };
        if (event_type == core::events::analyzer_reference_set_part_event_type) {
            // Part payloads carry up to 4 MiB and thousands of references. Their useful publication metadata is
            // already present in the event envelope/manifest; avoid expanding a second copy just to build history UI.
            fields.push_back(EventHistoryField{"payload bytes", std::to_string(payload.size())});
            return fields;
        }
        if (event_type == core::events::analyzer_reference_set_state_changed_event_type) {
            const auto& decoded = decoded_values();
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
                        // The event-schema registry rejects superseded reference layouts before history presentation.
                        append("reference " + std::to_string(index + 1U) + " origin", prefix + "origin");
                        append("reference " + std::to_string(index + 1U) + " location kind", prefix + "location_kind");
                        append("reference " + std::to_string(index + 1U) + " offset", prefix + "reference_offset");
                        append("reference " + std::to_string(index + 1U) + " shift", prefix + "reference_shift");
                        append("reference " + std::to_string(index + 1U) + " location name", prefix + "location_name");
                    }
                }
            }
            return fields;
        }
        if (event_type == core::events::analyzer_reference_set_part_event_type ||
            event_type == core::events::analyzer_reference_set_manifest_event_type) {
            const auto& decoded = decoded_values();
            const auto append = [&](std::string key, std::string_view source_key) {
                const auto found = decoded.find(std::string{source_key});
                if (found != decoded.end() && found->second.size() <= 4096U)
                    fields.push_back(EventHistoryField{std::move(key), found->second});
            };
            // Timeline details expose bounded publication facts without expanding every serialized row field.
            append("producer", "producer_id");
            append("producer version", "producer_version");
            append("scope", "scope");
            append("read-set fingerprint", "read_set_fingerprint");
            append("reference count", "reference_count");
            append("part index", "part_index");
            append("part count", "part_count");
            return fields;
        }
        if (is_field_payload_event(event_type)) {
            const auto& decoded = decoded_values();
            fields.reserve(decoded.size());
            for (const auto& [key, value] : decoded) {
                if (key == "source_name")
                    continue;
                if (key == "name" && event_type == "TypeStateChanged") {
                    const auto kind_field = decoded.find("kind");
                    const auto kind = kind_field == decoded.end()
                                          ? std::optional<core::DataTypeKind>{}
                                          : core::events::parse_data_type_kind(kind_field->second);
                    fields.push_back(EventHistoryField{
                        key, core::events::source_data_type_identifier(
                                 value, kind.value_or(core::DataTypeKind::unknown))});
                } else if (key == "name" && (event_type == "FunctionStateChanged" ||
                                              event_type == "SymbolStateChanged")) {
                    fields.push_back(EventHistoryField{key, core::source_symbol_identifier(value)});
                } else {
                    fields.push_back(EventHistoryField{key, value});
                }
            }
            return fields;
        }
        return fields;
    }

    /// Identifies recorded payload values that are descriptive enough for complete-history search.
    /// @param name Decoder field label for one key/value or typed event fact.
    /// @return True only for bounded labels and semantic facts, never opaque object identities.
    [[nodiscard]] static bool is_readable_history_field(std::string_view name) {
        static constexpr std::array allowed{
            "name", "old_name", "new_name", "symbol", "namespace", "kind", "type", "status", "state",
            "mnemonic", "assembly", "reason", "message", "relative_path", "scope", "operation", "producer",
            "format_id",
            "producer version", "reference count"};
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
            {"DataObjectStateChanged", "Set typed-data candidate"},
            {"DataObjectRemoved", "Remove typed-data candidate"},
            {"ListingStateChanged", "Update instruction"},
            {"InstructionOverrideChanged", "Edit instruction candidate"},
            {"ListingChunkPublished", "Publish instruction chunk"},
            {"ListingChunkUnpublished", "Invalidate instruction chunk"},
            {"AnalyzerReferenceSetPart", "Stage analyzer reference part"},
            {"AnalyzerReferenceSetManifest", "Publish analyzer references"},
            {"FunctionStateChanged", "Update function"},
            {"SymbolStateChanged", "Update symbol"},
            {"SymbolRemoved", "Remove symbol"},
            {"TypeStateChanged", "Update data type"},
            {"TypeRemoved", "Remove data type"},
            {"GeneratedSourceFileStateChanged", "Update generated source file"},
            {"GeneratedSourceFileRemoved", "Remove generated source file"},
            {"GeneratedSourceMemberStateChanged", "Assign entity role to source file"},
            {"GeneratedSourceMemberRemoved", "Remove entity role from source file"},
            {"AnalysisRunStateChanged", "Update analysis run"},
            {"ProjectMigrationImported", "Import external project"}};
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
        } else if (event.event_type == core::events::analyzer_reference_set_state_changed_event_type) {
            summary = std::string{field("reference count")} + " analyzer references";
        } else if (event.event_type == core::events::analyzer_reference_set_part_event_type) {
            const auto index = field("part index");
            const auto count = field("part count");
            const auto rows = field("reference count");
            if (!index.empty() && !count.empty() && !rows.empty())
                summary = "Part " + std::string{index} + " of " + std::string{count} + " (" +
                          std::string{rows} + " rows)";
        } else if (event.event_type == core::events::analyzer_reference_set_manifest_event_type) {
            summary = std::string{field("reference count")} + " analyzer references published";
        } else if (event.event_type == "ProjectMigrationImported") {
            summary = std::string{field("source_name")} + " · " + std::string{field("format_id")};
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
        if (field_count && kind == "structure")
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
            if (field_count && *field_count > 0U && kind == "structure") {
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
            const auto before = readable(previous_fields, key);
            const auto after = readable(fields, key);
            if (before != after)
                add_change("Changed its " + std::string{label} + " from \"" + before + "\" to \"" + after + "\"");
        };
        const auto old_name = readable(previous_fields, "name");
        if (old_name != name) {
            if (!old_name.empty() && !name.empty())
                add_change("Renamed it from \"" + old_name + "\" to \"" + name + "\"");
            else
                add_change("Changed its name");
        }
        compare_text("kind", "kind");
        if (const auto previous_size = number(previous_fields, "size"); previous_size != size)
            add_change("Changed its size from " +
                       (previous_size ? std::to_string(*previous_size) : std::string{"unknown"}) + " to " +
                       (size ? std::to_string(*size) : std::string{"unknown"}) + " bytes");
        if (const auto previous_alignment = number(previous_fields, "alignment"); previous_alignment != alignment)
            add_change("Changed its alignment");
        if (value(previous_fields, "signed") != value(fields, "signed"))
            add_change("Changed its signedness");
        if (value(previous_fields, "element_type") != value(fields, "element_type"))
            add_change("Changed its referenced element type");
        if (value(previous_fields, "element_count") != value(fields, "element_count"))
            add_change("Changed its element count");
        if (value(previous_fields, "declaration") != value(fields, "declaration"))
            add_change("Updated its recorded declaration");
        if (value(previous_fields, "comment") != value(fields, "comment"))
            add_change("Updated its comment");
        if (value(previous_fields, "path") != value(fields, "path"))
            add_change("Changed its project path");
        if (value(previous_fields, "source_archive") != value(fields, "source_archive"))
            add_change("Changed its source archive association");
        if (value(previous_fields, "has_signature") != value(fields, "has_signature"))
            add_change("Added or removed its function signature");
        if (value(previous_fields, "signature.return_type") != value(fields, "signature.return_type"))
            add_change("Changed its signature return type");
        compare_text("signature.calling_convention", "signature calling convention");
        if (value(previous_fields, "signature.parameter_count") != value(fields, "signature.parameter_count"))
            add_change("Changed its signature parameter count");
        static constexpr std::array<std::pair<std::string_view, std::string_view>, 4> signature_flags{{
            {"signature.variadic", "variadic signature flag"},
            {"signature.no_return", "no-return signature flag"},
            {"signature.inline", "inline signature flag"},
            {"signature.this_call", "this-call signature flag"}}};
        for (const auto& [key, label] : signature_flags) {
            if (value(previous_fields, key) != value(fields, key))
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
        const bool field_details_comparable = true;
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
        const bool enum_details_comparable = true;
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
        const bool parameter_details_comparable = true;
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
            description += ". No difference was found in the compared top-level and stable-ID child facts.";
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

    /// Builds a detailed, bounded explanation of the project state represented by one event.
    /// @param event Committed envelope whose kind identifies the state partition being recorded.
    /// @param fields Schema-decoded facts used to describe the recorded state change.
    /// @param previous_type_fields The immediately preceding type snapshot facts, when the event changes a type.
    /// @param previous_type_was_removed Whether a removal separates this snapshot from the prior type snapshot.
    /// @return Human-readable state-change explanation, including a cautious fallback for unknown event kinds.
    [[nodiscard]] static std::string history_description(
        const core::events::EventEnvelope& event, const std::vector<core::events::EventHistoryField>& fields,
        const std::vector<core::events::EventHistoryField>& previous_type_fields = {},
        bool previous_type_was_removed = false) {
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
        if (event.event_type == core::events::analyzer_reference_set_state_changed_event_type) {
            const auto producer = readable_field("producer");
            const auto rows = count_phrase(field("reference count"), "analyzer reference", "analyzer references");
            description = "Replaced the complete analyzer reference set";
            if (!producer.empty())
                description += " owned by" + named(producer);
            if (!rows.empty())
                description += " with " + rows;
            description += ". The event records the exact output scope and input fingerprint for replay.";
        } else if (event.event_type == core::events::analyzer_reference_set_part_event_type) {
            description = "Staged one hidden part of an analyzer reference-set replacement. Queries continue to "
                          "read the prior complete scope until its manifest validates every part.";
        } else if (event.event_type == core::events::analyzer_reference_set_manifest_event_type) {
            const auto rows = count_phrase(field("reference count"), "analyzer reference", "analyzer references");
            description = "Activated a complete analyzer reference set after verifying all staged part digests";
            if (!rows.empty())
                description += " with " + rows;
            description += ". The scope switch and prior-row cleanup share one SQLite event transaction.";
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
        } else if (event.event_type == "ListingChunkPublished") {
            const auto count = count_phrase(field("entry_count"), "instruction candidate", "instruction candidates");
            const auto space = readable_field("space");
            const auto start = readable_field("scope_start");
            const auto end = readable_field("scope_end");
            description = "Published an immutable instruction chunk into the active listing manifest";
            if (!count.empty())
                description += " containing " + count;
            if (!space.empty() && !start.empty() && !end.empty())
                description += " for " + space + " address scope " + start + " through " + end;
            description += ". This replaces the producer's prior visible instruction stream in that scope.";
            description += " Chunk records stay in the immutable object store instead of being duplicated as individual "
                           "instruction rows; direct call and jump facts remain in the reference projection.";
        } else if (event.event_type == "ListingChunkUnpublished") {
            const auto space = readable_field("space");
            const auto start = readable_field("scope_start");
            const auto end = readable_field("scope_end");
            description = "Invalidated the producer's instruction chunk claim";
            if (!space.empty() && !start.empty() && !end.empty())
                description += " for " + space + " address scope " + start + " through " + end;
            description += ". The active manifest no longer exposes that claim, and its owned direct-flow facts were "
                           "removed from the reference projection. Durable publication and invalidation events remain "
                           "available in project history.";
        } else if (event.event_type == "FunctionStateChanged") {
            const auto name = readable_field("name");
            const auto ranges = count_phrase(field("body_range_count"), "body range", "body ranges");
            const auto blocks = count_phrase(field("block_count"), "control-flow block", "control-flow blocks");
            description = "Stored a function body snapshot" + named(name);
            if (!ranges.empty() || !blocks.empty()) {
                description += " with ";
                description += ranges.empty() ? blocks : ranges;
                if (!ranges.empty() && !blocks.empty())
                    description += " and " + blocks;
            }
            if (!field("status").empty())
                description += "; its recorded analysis status is \"" + readable_field("status") + "\"";
            description += ". This is the function body state represented by this event.";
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
        } else if (event.event_type == "SymbolRemoved") {
            description = "Removed the symbol from current project state. Its tombstone remains in project history.";
        } else if (event.event_type == "TypeStateChanged") {
            description = describe_type_snapshot(fields, previous_type_fields, previous_type_was_removed);
        } else if (event.event_type == "GeneratedSourceFileStateChanged") {
            description = "Updated the generated source file" + named(readable_field("relative_path"));
            description += ". Its layout and entity membership are recorded as one shared file state.";
        } else if (event.event_type == "GeneratedSourceMemberStateChanged") {
            description = "Assigned an entity role to a shared generated source file. "
                          "The common membership index now records this file as the role's owner.";
        } else if (event.event_type == "GeneratedSourceMemberRemoved") {
            description = "Removed an entity role from its shared generated source file. "
                          "This membership event does not remove the entity from project state.";
        } else if (event.event_type == "DataObjectStateChanged") {
            description = "Recorded a typed-data candidate";
            if (!readable_field("display").empty())
                description += named(readable_field("display"));
            description += " over " + readable_field("start_space") + ":" + readable_field("start") +
                           " through " + readable_field("end") + ".";
            description += field("selection") == std::to_string(std::to_underlying(core::CandidateSelectionState::selected))
                               ? " This candidate is explicitly selected."
                               : " This candidate remains available alongside other interpretations.";
        } else if (event.event_type == "DataObjectRemoved") {
            description = "Removed the typed-data candidate from current state. Its tombstone remains in project history.";
        } else if (event.event_type == "TypeRemoved") {
            description = "Removed a data type from the current project type registry. "
                           "Its historical event remains in the project log.";
        } else if (event.event_type == "GeneratedSourceFileRemoved") {
            description = "Removed the generated source file from current project state. "
                           "Its tombstone remains in project history.";
        } else if (event.event_type == "ProjectMigrationImported") {
            const auto source_name = readable_field("source_name");
            const auto format_id = readable_field("format_id");
            description = "Imported a validated project snapshot";
            if (!source_name.empty())
                description += " from \"" + source_name + "\"";
            if (!format_id.empty())
                description += " using " + format_id;
            description += ". Current project data is represented by ordinary model events and listing chunks.";
        } else if (event.event_type == "AnalysisRunStateChanged") {
            const auto status = readable_field("status");
            description = "Recorded the analysis run status";
            if (!status.empty())
                description += " as" + named(status);
            description += ". This updates the durable run lifecycle state.";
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
    /// In-memory selection, default mmap behavior, and optional connection tuning selected by runtime or benchmarks.
    SqliteConnectionOptions connection_options_;
    /// Stable per-project database identity shared by the writer and every live or revision-pinned reader.
    SqliteDatabaseLocation database_location_;
    /// Immutable project objects resolved by durable listing-scope reducers.
    std::shared_ptr<storage_objects::ObjectStore> object_store_;
    /// Authoritative event source used for on-demand payload hydration and preceding type snapshots.
    std::shared_ptr<core::contracts::IEventStore> event_store_;
    /// Serializes the single SQLite writer connection across event commits and bounded rank-backfill transactions.
    mutable std::mutex writer_mutex_;
    /// SQLite connection used to read and persist the current projection.
    std::shared_ptr<SqliteConnection> connection_;
    /// Bounded build cache retained across migration event batches and restored before the project becomes ready.
    detail::MigrationProjectionCacheRestore migration_projection_cache_;
    /// An explicit caller-owned bulk-build scope may span commits with unrelated correlation identities.
    bool explicit_bulk_projection_build_{};
    /// Defers only read-side B-trees whose per-row maintenance is unnecessary during one canonical bulk import.
    bool migration_secondary_indexes_deferred_{};
    /// Signals that the symbol FTS5 index must be rebuilt once after all bulk migration symbol rows are durable.
    bool migration_symbol_search_fts_dirty_{};
    bool migration_event_history_fts_dirty_{};
    /// Defers bookmark trigram postings until all imported bookmark rows are durable.
    bool migration_bookmark_search_fts_dirty_{};
    /// Defers exact global Listing rank recomputation until all batches in one bulk migration are durable.
    bool migration_listing_rank_deferred_{};
    /// Caches whether the project has no direct ListingStateChanged snapshots whose flow rows are outside chunk scope.
    std::optional<bool> migration_listing_flow_replacement_safe_;
    /// Project identity that scopes this value or operation.
    std::optional<core::ProjectId> project_;
    /// Last committed projection sequence cached between single-writer SQLite batch transactions.
    mutable core::Revision checkpoint_revision_;
    /// Active immutable listing-manifest identity cached until a publication event changes the manifest.
    mutable std::string object_manifest_identity_{empty_object_manifest_identity()};
};

} // namespace recode::runtime::storage
