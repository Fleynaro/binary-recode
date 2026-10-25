// Module purpose: This module persists event identities, searchable history metadata, checkpoints, and materialized
// software-model rows in SQLite so current projection state can be queried and rebuilt from the authoritative event log.
module;

#include <nlohmann/json.hpp>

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

export namespace recode::runtime::storage {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;
namespace storage_objects = recode::runtime::storage::objects;

namespace migration_projection_detail {

/// Bounds a single normalized record while allowing large saved-memory/file-byte entities from binary migrations.
inline constexpr std::size_t maximum_migration_snapshot_record_bytes{512U * 1024U * 1024U};

/// Rounds migration insert statements to stable bounded shapes so SQLite can reuse their compiled bytecode.
inline constexpr std::size_t migration_projection_statement_row_granularity{512U};

/// Checks whether one complete NDJSON record fits the migration's explicit per-record memory budget.
/// @param record_bytes Exact UTF-8 byte count of one record, excluding its line terminator.
/// @return True when the record fits the fixed 512 MiB ceiling used by the streaming projection reader.
[[nodiscard]] inline constexpr bool migration_snapshot_record_size_is_supported(std::size_t record_bytes) noexcept {
    return record_bytes <= maximum_migration_snapshot_record_bytes;
}

/// Chooses a cached multi-row statement capacity for one nonempty bounded batch.
/// @param pending_rows Number of validated entities ready to insert.
/// @param maximum_rows Largest row count allowed by the live SQLite bind-variable limit.
/// @return The smallest 512-row statement bucket that fits the batch, capped at `maximum_rows`.
[[nodiscard]] inline constexpr std::size_t migration_projection_statement_capacity(
    std::size_t pending_rows, std::size_t maximum_rows) noexcept {
    if (pending_rows == 0U)
        return 0U;
    const auto rounded_rows =
        ((pending_rows + migration_projection_statement_row_granularity - 1U) /
         migration_projection_statement_row_granularity) * migration_projection_statement_row_granularity;
    return std::min(rounded_rows, maximum_rows);
}

/// Builds one reusable append statement with project and event identities shared across every row.
/// @param row_capacity Number of entity tuples accepted by the statement, including filtered padding slots.
/// @return SQL whose parameter count remains within the caller's validated SQLite variable limit. A deferred unique
/// index validates identities after the full snapshot has been appended, avoiding a B-tree lookup per source row.
[[nodiscard]] inline std::string migration_projection_insert_sql(std::size_t row_capacity) {
    std::string sql{"INSERT INTO migration_entities(project_id,event_id,kind,source_id,payload_json) "
                    "SELECT ?1,?2,column1,column2,column3 FROM (VALUES "};
    sql.reserve(sql.size() + row_capacity * 18U + 140U);
    for (std::size_t index{}; index < row_capacity; ++index) {
        if (index != 0U)
            sql.push_back(',');
        sql.append("(?,?,?)");
    }
    sql.append(") WHERE column1 <> '';");
    return sql;
}

/// Exposes the stable envelope fields and exact payload slice of one migration snapshot entity line.
struct MigrationSnapshotEntityView final {
    /// Provider-neutral family key stored in the migration entity projection.
    std::string kind;
    /// Stable source identity retained for paging and re-import idempotency.
    std::string source_id;
    /// Snapshot-writer serialized payload bytes borrowed from the current NDJSON line.
    std::string_view payload_json;
    /// Source-line size used to enforce the migration reference batch's byte ceiling.
    std::size_t source_record_bytes{};
};

/// Finds the closing quote of one JSON string token without interpreting escaped quotes as terminators.
/// @param line Complete migration snapshot line being scanned.
/// @param start Index of the opening quote.
/// @return One-past-the-closing-quote index, or a corruption error for an invalid or incomplete token.
[[nodiscard]] inline core::Result<std::size_t> migration_json_string_end(std::string_view line, std::size_t start) {
    if (start >= line.size() || line[start] != '"')
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "Migration snapshot entity contains an invalid string field"));
    for (std::size_t index = start + 1U; index < line.size(); ++index) {
        if (line[index] == '\\') {
            if (++index >= line.size())
                break;
            continue;
        }
        if (line[index] == '"')
            return index + 1U;
        if (static_cast<unsigned char>(line[index]) < 0x20U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Migration snapshot entity contains an invalid string field"));
    }
    return std::unexpected(core::Error::make(
        core::DiagnosticCode::event_corrupt, "Migration snapshot entity contains an unterminated string field"));
}

/// Locates the end of one JSON object payload while respecting nested arrays, objects, and escaped string content.
/// @param line Complete entity line whose payload starts at `start`.
/// @param start Index of the payload object's opening brace.
/// @return One-past-the-payload-object index, or a corruption error for incomplete structure.
[[nodiscard]] inline core::Result<std::size_t> migration_json_object_end(std::string_view line, std::size_t start) {
    if (start >= line.size() || line[start] != '{')
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "Migration snapshot entity payload must be a JSON object"));
    std::size_t object_depth{};
    std::size_t array_depth{};
    bool in_string{};
    bool escaped{};
    for (std::size_t index = start; index < line.size(); ++index) {
        const auto value = line[index];
        if (in_string) {
            if (escaped) {
                escaped = false;
            } else if (value == '\\') {
                escaped = true;
            } else if (value == '"') {
                in_string = false;
            }
            continue;
        }
        if (value == '"') {
            in_string = true;
        } else if (value == '{') {
            ++object_depth;
        } else if (value == '}') {
            if (object_depth == 0U)
                break;
            --object_depth;
            if (object_depth == 0U && array_depth == 0U)
                return index + 1U;
        } else if (value == '[') {
            ++array_depth;
        } else if (value == ']') {
            if (array_depth == 0U)
                break;
            --array_depth;
        }
    }
    return std::unexpected(core::Error::make(
        core::DiagnosticCode::event_corrupt, "Migration snapshot entity payload is incomplete"));
}

/// Parses and validates the fixed compact entity envelope without allocating a JSON DOM for its payload.
/// @param line Exact entity line emitted by the migration snapshot writer, excluding its newline terminator.
/// @return Decoded family and source identity plus a view of writer-serialized payload bytes, or a boundary diagnostic.
[[nodiscard]] inline core::Result<MigrationSnapshotEntityView>
parse_migration_snapshot_entity(std::string_view line) {
    constexpr std::string_view prefix{"{\"record\":\"entity\",\"schema_version\":1,\"kind\":"};
    if (!line.starts_with(prefix))
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "Migration snapshot entity envelope has an unsupported schema"));
    std::size_t cursor = prefix.size();
    const auto decode_string = [&](std::size_t start) -> core::Result<std::pair<std::string, std::size_t>> {
        const auto end = migration_json_string_end(line, start);
        if (!end)
            return std::unexpected(end.error());
        const auto token = line.substr(start, *end - start);
        // Snapshot identities are serialized from typed migration entities before they enter the content-addressed
        // object store. Their common unescaped spelling can therefore be copied directly after boundary scanning.
        if (token.find('\\') == std::string_view::npos) {
            return std::pair{std::string{token.substr(1U, token.size() - 2U)}, *end};
        }
        try {
            auto parsed = nlohmann::json::parse(token);
            if (!parsed.is_string())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Migration snapshot entity identity must be a string"));
            return std::pair{parsed.get<std::string>(), *end};
        } catch (const nlohmann::json::exception&) {
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Migration snapshot entity identity is malformed JSON"));
        }
    };
    const auto kind = decode_string(cursor);
    if (!kind)
        return std::unexpected(kind.error());
    cursor = kind->second;
    constexpr std::string_view source_marker{",\"source_id\":"};
    if (!line.substr(cursor).starts_with(source_marker))
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "Migration snapshot entity source identity is missing"));
    cursor += source_marker.size();
    const auto source_id = decode_string(cursor);
    if (!source_id)
        return std::unexpected(source_id.error());
    cursor = source_id->second;
    constexpr std::string_view payload_marker{",\"payload\":"};
    if (!line.substr(cursor).starts_with(payload_marker))
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "Migration snapshot entity payload is missing"));
    cursor += payload_marker.size();
    const auto payload_end = migration_json_object_end(line, cursor);
    if (!payload_end || *payload_end + 1U != line.size() || line[*payload_end] != '}')
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "Migration snapshot entity envelope is malformed"));
    const auto payload = line.substr(cursor, *payload_end - cursor);
    // The migration writer serializes each typed payload before publishing this immutable object and computes its
    // content digest there. Re-validating every payload here would scan multi-gigabyte snapshots twice; the envelope
    // scanner still checks nesting and quoted-string boundaries, while reference rows are fully decoded below.
    return MigrationSnapshotEntityView{std::move(kind->first), std::move(source_id->first), payload, line.size()};
}

/// Parses normalized hexadecimal addresses into their saved project address space.
/// @param value Address text emitted by a migration reader, including an optional named-space prefix.
/// @return A typed address for valid hexadecimal keys, or no value for a non-addressable external key.
[[nodiscard]] inline std::optional<core::Address> parse_migration_address(std::string_view value) {
    const bool opaque_ghidra_key = value.starts_with("ghidra-key:");
    const auto marker = opaque_ghidra_key
                            ? value.find("0x", std::string_view{"ghidra-key:"}.size())
                            : value.rfind("0x");
    if (marker == std::string_view::npos)
        return std::nullopt;
    const auto digits = value.substr(marker + 2U);
    std::uint64_t offset{};
    const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), offset, 16);
    if (error != std::errc{} || end != digits.data() + digits.size())
        return std::nullopt;
    auto space = opaque_ghidra_key ? std::string{"ghidra"} : std::string{value.substr(0U, marker)};
    if (space.empty())
        space = "ram";
    if (space.ends_with(':'))
        space.pop_back();
    if (space.empty())
        space = "ram";
    return core::Address{core::AddressSpaceId{std::move(space)}, offset};
}

/// Converts one common-format migration reference into the shared bidirectional reference projection.
/// @param payload Provider-neutral fields for exactly one directed source-to-target relation.
/// @param entity_id Stable migration identity retained for indexed reference lookups.
/// @return A typed relation with its source semantics, or a corruption diagnostic for malformed fields.
[[nodiscard]] inline core::Result<core::Reference> decode_migration_reference(
    const nlohmann::json& payload, std::string_view entity_id) {
    if (!payload.is_object() || entity_id.empty() || !payload.contains("source_address") ||
        !payload["source_address"].is_string() || !payload.contains("target_address") ||
        !payload["target_address"].is_string() || !payload.contains("kind") || !payload["kind"].is_string() ||
        !payload.contains("origin") || !payload["origin"].is_string())
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "A normalized migration reference is missing required fields"));
    const auto source_text = payload["source_address"].get_ref<const std::string&>();
    const auto target_text = payload["target_address"].get_ref<const std::string&>();
    const auto source = parse_migration_address(source_text);
    if (!source)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "A normalized migration reference has an invalid source address"));
    static const std::map<std::string_view, core::ReferenceKind> kinds{
        {"fallthrough", core::ReferenceKind::fallthrough},
        {"conditional_jump", core::ReferenceKind::conditional_jump},
        {"unconditional_jump", core::ReferenceKind::unconditional_jump},
        {"conditional_call", core::ReferenceKind::conditional_call},
        {"unconditional_call", core::ReferenceKind::unconditional_call},
        {"computed_jump", core::ReferenceKind::computed_jump}, {"computed_call", core::ReferenceKind::computed_call},
        {"data", core::ReferenceKind::data}, {"scalar", core::ReferenceKind::scalar},
        {"stack", core::ReferenceKind::stack}, {"external", core::ReferenceKind::external},
        {"read", core::ReferenceKind::read}, {"write", core::ReferenceKind::write},
        {"read_write", core::ReferenceKind::read_write}, {"read_indirect", core::ReferenceKind::read_indirect},
        {"write_indirect", core::ReferenceKind::write_indirect},
        {"read_write_indirect", core::ReferenceKind::read_write_indirect},
        {"parameter", core::ReferenceKind::parameter}, {"indirection", core::ReferenceKind::indirection},
        {"call_override_unconditional", core::ReferenceKind::call_override_unconditional},
        {"jump_override_unconditional", core::ReferenceKind::jump_override_unconditional},
        {"callother_override_call", core::ReferenceKind::callother_override_call},
        {"callother_override_jump", core::ReferenceKind::callother_override_jump},
        {"thunk", core::ReferenceKind::thunk}, {"external_reference", core::ReferenceKind::external_reference},
        {"conditional_computed_jump", core::ReferenceKind::conditional_computed_jump},
        {"conditional_computed_call", core::ReferenceKind::conditional_computed_call},
        {"data_indirect", core::ReferenceKind::data_indirect}};
    static const std::map<std::string_view, core::ReferenceOrigin> origins{
        {"default", core::ReferenceOrigin::default_origin}, {"analysis", core::ReferenceOrigin::analysis},
        {"imported", core::ReferenceOrigin::imported}, {"user_defined", core::ReferenceOrigin::user_defined},
        {"ai", core::ReferenceOrigin::ai}};
    static const std::map<std::string_view, core::ReferenceLocationKind> locations{
        {"memory", core::ReferenceLocationKind::memory},
        {"offset_memory", core::ReferenceLocationKind::offset_memory},
        {"shifted_memory", core::ReferenceLocationKind::shifted_memory},
        {"stack", core::ReferenceLocationKind::stack},
        {"register", core::ReferenceLocationKind::register_location},
        {"external", core::ReferenceLocationKind::external}};
    const auto kind = kinds.find(payload["kind"].get_ref<const std::string&>());
    const auto origin = origins.find(payload["origin"].get_ref<const std::string&>());
    if (kind == kinds.end() || origin == origins.end())
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "A normalized migration reference has an unknown relationship kind"));

    core::Reference result;
    result.id = core::EntityId{std::string{entity_id}};
    result.source = *source;
    result.kind = kind->second;
    result.origin = origin->second;
    if (const auto item = payload.find("location_kind"); item != payload.end() && item->is_string()) {
        const auto decoded = locations.find(item->get_ref<const std::string&>());
        if (decoded == locations.end())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A normalized migration reference has an unknown location kind"));
        result.location_kind = decoded->second;
    }
    if (const auto target = parse_migration_address(target_text)) {
        result.target = *target;
    } else if (target_text.starts_with("ghidra-key:")) {
        result.location_name = target_text;
        result.external = true;
        result.location_kind = core::ReferenceLocationKind::external;
    } else {
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "A normalized migration reference has an invalid target address"));
    }
    if (const auto item = payload.find("target_entity"); item != payload.end()) {
        if (!item->is_string())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A normalized migration reference has an invalid target entity"));
        result.target_entity = core::EntityId{item->get<std::string>()};
    }
    if (const auto item = payload.find("operand_index"); item != payload.end()) {
        if (!item->is_number_unsigned() || item->get<std::uint64_t>() > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A normalized migration reference has an invalid operand index"));
        result.operand_index = item->get<std::uint32_t>();
    }
    if (const auto item = payload.find("offset"); item != payload.end()) {
        if (!item->is_number_integer())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A normalized migration reference has an invalid offset"));
        result.offset = item->get<std::int64_t>();
    }
    if (const auto item = payload.find("shift"); item != payload.end()) {
        if (!item->is_number_unsigned() || item->get<std::uint64_t>() > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A normalized migration reference has an invalid shift"));
        result.shift = item->get<std::uint32_t>();
    }
    if (const auto item = payload.find("access"); item != payload.end()) {
        if (!item->is_string())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A normalized migration reference has an invalid access kind"));
        const auto& access = item->get_ref<const std::string&>();
        if (access == "read") result.access = core::ReferenceAccess::read;
        else if (access == "write") result.access = core::ReferenceAccess::write;
        else if (access == "read_write") result.access = core::ReferenceAccess::read_write;
        else if (access != "unspecified")
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A normalized migration reference has an invalid access kind"));
    }
    const auto read_boolean = [&](std::string_view name, bool& destination) -> bool {
        const auto item = payload.find(std::string{name});
        if (item == payload.end())
            return true;
        if (!item->is_boolean())
            return false;
        destination = item->get<bool>();
        return true;
    };
    if (!read_boolean("primary", result.primary) || !read_boolean("source_reference", result.source_reference) ||
        !read_boolean("external", result.external) || !read_boolean("entry_point", result.entry_point))
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "A normalized migration reference has an invalid boolean field"));
    if (const auto item = payload.find("provenance"); item != payload.end()) {
        if (!item->is_string())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A normalized migration reference has invalid provenance"));
        result.provenance = item->get<std::string>();
    }
    return result;
}

} // namespace migration_projection_detail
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

/// Persists a replaceable projection checkpoint and applied-event identity in SQLite.
class SqliteProjectionStore final : public core::contracts::IProjectionStore {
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

    /// Opens the database and initializes the durable projection schema.
    /// @param project Project identity that scopes this operation.
    [[nodiscard]] core::Result<void> open(const core::ProjectId& project) override {
        telemetry::Span span{"storage.sqlite_projection.open", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project.value());
        span.attribute("recode.storage.sqlite.ram_mode", database_location_.in_memory);
        span.attribute("recode.storage.sqlite.mmap_enabled", connection_options_.mmap_enabled);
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
            std::string_view{"analysis_runs"}, std::string_view{"data_objects"},
            std::string_view{"data_object_string_search_fts"}, std::string_view{"symbol_search_fts"},
            std::string_view{"data_types"}, std::string_view{"data_type_files"},
            std::string_view{"data_type_search_documents"}, std::string_view{"data_type_search_fts"},
            std::string_view{"current_entity_events"}, std::string_view{"function_current_by_entry"},
            std::string_view{"function_current_by_range"}, std::string_view{"function_current_prototypes"},
            std::string_view{"function_current_by_name"}, std::string_view{"current_type_file_members"},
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
        const auto schema = connection_->execute(
            "CREATE TABLE IF NOT EXISTS projection_checkpoint(project_id TEXT PRIMARY KEY, sequence INTEGER NOT NULL, "
            "last_event_id TEXT NOT NULL, branch_identity TEXT NOT NULL, log_prefix_identity TEXT NOT NULL, "
            "schema_version INTEGER NOT NULL, resolver_version INTEGER NOT NULL, object_manifest_identity TEXT NOT NULL);"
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
            "CREATE INDEX IF NOT EXISTS listing_chunks_publication ON listing_chunks(project_id,publication_id);"
            "CREATE INDEX IF NOT EXISTS listing_instruction_overlays_address ON listing_instruction_overlays(project_id,"
            "space,address_key,module_id,candidate_id,event_sequence);"
            "CREATE TABLE IF NOT EXISTS functions(entity_id TEXT PRIMARY KEY, space TEXT NOT NULL, entry_address "
            "INTEGER NOT NULL, end_address INTEGER NOT NULL, name TEXT NOT NULL, status TEXT NOT NULL, "
            "source_service TEXT NOT NULL);"
            "CREATE TABLE IF NOT EXISTS memory_regions(entity_id TEXT PRIMARY KEY, space TEXT NOT NULL, "
            "start_address INTEGER NOT NULL, end_address INTEGER NOT NULL, name TEXT NOT NULL, readable INTEGER NOT "
            "NULL, writable INTEGER NOT NULL, executable INTEGER NOT NULL, initialized INTEGER NOT NULL, headers INTEGER "
            "NOT NULL, file_backed INTEGER NOT NULL, artifact_range_state INTEGER NOT NULL, artifact_range_start TEXT "
            "NOT NULL, artifact_range_length TEXT NOT NULL, provenance TEXT NOT NULL);"
            "CREATE TABLE IF NOT EXISTS symbols(entity_id TEXT PRIMARY KEY, space TEXT, address INTEGER, name TEXT "
            "NOT NULL, namespace TEXT NOT NULL, priority INTEGER NOT NULL, kind TEXT NOT NULL, source TEXT NOT NULL, "
            "global_search_text TEXT NOT NULL);"
            "CREATE INDEX IF NOT EXISTS symbols_by_classification ON symbols(kind,source,entity_id);"
            "CREATE VIRTUAL TABLE IF NOT EXISTS symbol_search_fts USING "
            "fts5(name,global_text,tokenize='trigram',detail=none);"
            "CREATE TABLE IF NOT EXISTS analysis_runs(run_id TEXT PRIMARY KEY, status TEXT NOT NULL, sequence INTEGER "
            "NOT NULL);"
            "CREATE TABLE IF NOT EXISTS migration_imports(project_id TEXT NOT NULL,event_id TEXT PRIMARY KEY,"
            "format_id TEXT NOT NULL,source_name TEXT NOT NULL,source_path TEXT NOT NULL,source_snapshot_id TEXT NOT NULL,"
            "object_namespace TEXT NOT NULL,object_sha256 TEXT NOT NULL,object_schema_version INTEGER NOT NULL,"
            "object_byte_length TEXT NOT NULL,entity_counts_json TEXT NOT NULL,source_metadata_json TEXT NOT NULL,"
            "sequence INTEGER NOT NULL);"
            "CREATE INDEX IF NOT EXISTS migration_imports_by_sequence ON migration_imports(project_id,sequence DESC);"
            // Migration snapshots arrive in source order, so an unindexed rowid table gives each append an amortized
            // sequential write. A unique family-order index is built after full snapshot validation, preserving
            // duplicate rejection and keyset paging without a B-tree lookup per source row.
            "CREATE TABLE IF NOT EXISTS migration_entities(project_id TEXT NOT NULL,event_id TEXT NOT NULL,"
            "kind TEXT NOT NULL,source_id TEXT NOT NULL,payload_json TEXT NOT NULL);"
            "CREATE INDEX IF NOT EXISTS migration_entities_by_model_id ON migration_entities(project_id,event_id,kind,"
            "json_extract(payload_json,'$.model.id')) WHERE kind IN ('data_type','data_type_file') AND "
            "json_extract(payload_json,'$.model.id') IS NOT NULL;"
            "CREATE TABLE IF NOT EXISTS data_objects(entity_id TEXT PRIMARY KEY, space TEXT NOT NULL, "
            "start_address TEXT NOT NULL, start_key TEXT NOT NULL, end_address TEXT NOT NULL, end_key TEXT NOT NULL, "
            "type_state INTEGER NOT NULL, type TEXT NOT NULL, display TEXT NOT NULL, value_state INTEGER NOT NULL, "
            "value TEXT NOT NULL, read_only INTEGER NOT NULL, aligned INTEGER NOT NULL, string_value INTEGER NOT NULL, "
            "selection INTEGER NOT NULL, provenance TEXT NOT NULL);"
            "CREATE INDEX IF NOT EXISTS data_objects_by_range ON data_objects(space,start_key,end_key,selection,entity_id);"
            "CREATE INDEX IF NOT EXISTS data_objects_by_string_identity ON data_objects(entity_id) WHERE string_value=1;"
            "CREATE VIRTUAL TABLE IF NOT EXISTS data_object_string_search_fts USING "
            "fts5(display,value,content='data_objects',content_rowid='rowid',tokenize='trigram');"
            "CREATE TABLE IF NOT EXISTS data_types(entity_id TEXT PRIMARY KEY, name TEXT NOT NULL, kind TEXT NOT NULL, "
            "size INTEGER NOT NULL, payload TEXT NOT NULL, revision INTEGER NOT NULL);"
            "CREATE TABLE IF NOT EXISTS data_type_files(entity_id TEXT PRIMARY KEY, relative_path TEXT NOT NULL, "
            "payload TEXT NOT NULL, revision INTEGER NOT NULL);"
            "CREATE INDEX IF NOT EXISTS data_type_files_by_path ON data_type_files(relative_path,entity_id);"
            "CREATE TABLE IF NOT EXISTS data_type_search_documents(project_id TEXT NOT NULL,type_id TEXT NOT NULL,"
            "result_id TEXT NOT NULL,event_id TEXT NOT NULL,category TEXT NOT NULL,name TEXT NOT NULL,"
            "namespace TEXT NOT NULL,parent_name TEXT NOT NULL,type_path TEXT NOT NULL,field_type_id TEXT NOT NULL,"
            "search_text TEXT NOT NULL,PRIMARY KEY(project_id,result_id));"
            "CREATE INDEX IF NOT EXISTS data_type_search_by_type ON data_type_search_documents(project_id,type_id);"
            "CREATE INDEX IF NOT EXISTS data_type_search_by_category ON data_type_search_documents(project_id,category);"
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
            "CREATE TABLE IF NOT EXISTS function_current_by_name(project_id TEXT NOT NULL,entity_id TEXT NOT NULL,"
            "name TEXT NOT NULL,namespace TEXT NOT NULL,event_id TEXT NOT NULL,sequence_key TEXT NOT NULL,"
            "PRIMARY KEY(project_id,entity_id));"
            "CREATE INDEX IF NOT EXISTS function_current_by_name_namespace ON function_current_by_name(project_id,"
            "name,namespace,entity_id);"
            "CREATE INDEX IF NOT EXISTS function_current_by_event ON function_current_by_name(project_id,event_id,"
            "entity_id);"
            "CREATE TABLE IF NOT EXISTS current_type_file_members(project_id TEXT NOT NULL,file_id TEXT NOT NULL,"
            "ordinal INTEGER NOT NULL,type_id TEXT NOT NULL,PRIMARY KEY(project_id,file_id,ordinal));"
            "CREATE INDEX IF NOT EXISTS current_type_file_members_by_type ON current_type_file_members(project_id,"
            "type_id,file_id);"
            "CREATE TABLE IF NOT EXISTS instruction_current_by_address(project_id TEXT NOT NULL,space TEXT NOT NULL,"
            "address_key TEXT NOT NULL,entity_id TEXT NOT NULL,event_id TEXT NOT NULL,sequence_key TEXT NOT NULL,"
            "PRIMARY KEY(project_id,space,address_key));"
            "CREATE INDEX IF NOT EXISTS instruction_current_by_address_entity ON instruction_current_by_address(project_id,"
            "entity_id);"
            "CREATE INDEX IF NOT EXISTS functions_by_name ON functions(name,entity_id);"
            "CREATE INDEX IF NOT EXISTS symbols_by_name_namespace ON symbols(name,namespace,entity_id);"
            "CREATE INDEX IF NOT EXISTS symbols_by_scope_address ON symbols(namespace,space,address,entity_id);"
            "CREATE INDEX IF NOT EXISTS regions_by_address ON memory_regions(space,start_address,end_address);");
        if (!schema) {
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
        span.attribute("recode.storage.sqlite.search_index_rebuilt", search_index_rebuilt);
        span.result("opened");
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
        const auto maximum_sequence = pending_events.back()->global_sequence;
        std::uint64_t payload_bytes{};
        bool object_manifest_changed{};
        // Only the uncheckpointed suffix is reduced; the same pass derives its checkpoint and payload-byte totals.
        for (const auto* event : pending_events) {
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
        // One transaction applies the full batch and prevents a failed projection from advancing its checkpoint.
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun) {
            record_statement_metrics();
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

        // Event encoding remains unchanged; already durable events are excluded from tail replay.
        for (std::size_t index = 0U; index < pending_events.size(); ++index) {
            const auto& event = *pending_events[index];
            if (const auto persisted = persist_event_in_transaction(event); !persisted) {
                span.attribute("recode.storage.sqlite.failure_event_index", static_cast<std::int64_t>(index));
                span.attribute("recode.event.sequence", static_cast<std::int64_t>(event.global_sequence));
                span.attribute("recode.event.type", event.event_type);
                auto error = rollback(persisted.error());
                record_statement_metrics();
                span.fail(error.error(), "persist_event");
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
            static_cast<std::int64_t>(format_versions::sqlite_projection_resolver), object_manifest_identity};
        if (const auto checkpoint = connection_->execute_cached(
                "INSERT INTO projection_checkpoint(project_id,sequence,last_event_id,branch_identity,log_prefix_identity,"
                "schema_version,resolver_version,object_manifest_identity) VALUES(?,?,?,?,?,?,?,?) "
                "ON CONFLICT(project_id) DO UPDATE SET sequence=excluded.sequence,last_event_id=excluded.last_event_id,"
                "branch_identity=excluded.branch_identity,log_prefix_identity=excluded.log_prefix_identity,"
                "schema_version=excluded.schema_version,resolver_version=excluded.resolver_version,"
                "object_manifest_identity=excluded.object_manifest_identity;",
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
                             telemetry::SpanKind::internal, "storage"};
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

private:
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

    /// Removes current rows owned by one listing producer in an aligned scope and deletes their derived flow facts.
    /// @param owner Producer and address-space identity recorded by the chunk event.
    /// @param scope_start Inclusive aligned scope start.
    /// @param scope_end_inclusive Inclusive aligned scope end.
    /// @param sequence Event order for the replacement/invalidation transition.
    /// @return Success after owned instruction and direct-flow rows are removed.
    [[nodiscard]] core::Result<void> clear_listing_producer_scope(const listing::ListingChunkScopeOwner& owner,
                                                                  std::uint64_t scope_start,
                                                                  std::uint64_t scope_end_inclusive,
                                                                  std::uint64_t sequence) {
        if (object_store_) {
            const std::vector<std::string> manifest_values{project_->value(), owner.address_space, owner.module_id,
                                                           owner.producer_id};
            const auto prior_chunks = connection_->query_text_rows(
                "SELECT scope_start,object_id,object_namespace,object_schema,object_byte_length "
                "FROM listing_chunk_scopes WHERE project_id=? AND space=? AND module_id=? AND producer_id=?;",
                manifest_values);
            if (!prior_chunks)
                return std::unexpected(prior_chunks.error());
            for (const auto& row : *prior_chunks) {
                if (row.size() != 5U)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Listing chunk cleanup query returned an unexpected manifest row shape"));
                std::uint64_t prior_start{};
                const auto [start_end, start_error] =
                    std::from_chars(row[0].data(), row[0].data() + row[0].size(), prior_start);
                if (start_error != std::errc{} || start_end != row[0].data() + row[0].size())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Listing chunk cleanup found an invalid scope start"));
                if (prior_start < scope_start || prior_start > scope_end_inclusive)
                    continue;
                std::uint64_t object_schema{};
                std::uint64_t object_length{};
                const auto [schema_end, schema_error] =
                    std::from_chars(row[3].data(), row[3].data() + row[3].size(), object_schema);
                const auto [length_end, length_error] =
                    std::from_chars(row[4].data(), row[4].data() + row[4].size(), object_length);
                if (schema_error != std::errc{} || schema_end != row[3].data() + row[3].size() || object_schema == 0U ||
                    object_schema > std::numeric_limits<std::uint32_t>::max() || length_error != std::errc{} ||
                    length_end != row[4].data() + row[4].size() || object_length == 0U)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Listing chunk cleanup found an invalid object reference"));
                const storage_objects::ObjectReference object{
                    storage_objects::ObjectId{row[1]}, row[2], static_cast<std::uint32_t>(object_schema), object_length};
                // The full-range read performs the complete digest check as it decodes the checksummed segments.
                const auto bytes = object_store_->read_range(object, 0U, object.byte_length);
                if (!bytes)
                    return std::unexpected(bytes.error());
                const auto byte_span = std::span{reinterpret_cast<const std::byte*>(bytes->data()), bytes->size()};
                auto prior_chunk = listing::InstructionChunk::deserialize(byte_span);
                if (!prior_chunk)
                    return std::unexpected(prior_chunk.error());
                for (const auto& record : prior_chunk->records())
                    if (const auto removed_flow = persist_listing_flow_reference(
                            *connection_, owner.address_space, std::to_string(record.address_offset), "0", {}, {},
                            owner.producer_id, sequence);
                        !removed_flow)
                        return removed_flow;
            }
        }
        const auto signed_max = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (scope_end_inclusive <= signed_max) {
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
            if (const auto removed_flow = persist_listing_flow_reference(*connection_, owner.address_space, row[1],
                                                                         "0", {}, {}, owner.producer_id, sequence);
                !removed_flow)
                return removed_flow;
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
    [[nodiscard]] core::Result<void> persist_listing_chunk_event(const core::events::EventEnvelope& event) {
        auto metadata = listing::decode_listing_chunk_event(event);
        if (!metadata)
            return std::unexpected(metadata.error());
        const bool unpublish = event.event_type == "ListingChunkUnpublished";
        const bool replace_producer_scope =
            metadata->semantics == core::events::ListingChunkReplacementSemantics::replace_producer_scope;
        if (replace_producer_scope || unpublish) {
            if (const auto cleared = clear_listing_producer_scope(metadata->owner, metadata->scope_start,
                                                                  metadata->scope_end_inclusive,
                                                                  event.global_sequence);
                !cleared)
                return cleared;
        }
        std::string active_delete_sql =
            "DELETE FROM listing_active_publications WHERE project_id=? AND space=? AND module_id=? AND producer_id=? "
            "AND scope_start_key BETWEEN ? AND ?";
        std::vector<SqliteParameter> active_delete_values{
            project_->value(), metadata->owner.address_space, metadata->owner.module_id, metadata->owner.producer_id,
            padded_decimal(metadata->scope_start), padded_decimal(metadata->scope_end_inclusive)};
        if (!replace_producer_scope && !unpublish) {
            active_delete_sql += " AND candidate_id=?";
            active_delete_values.emplace_back(metadata->owner.candidate_identity);
        }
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
        std::vector<SqliteParameter> delete_values = delete_values_base;
        if (!replace_producer_scope && !unpublish) {
            delete_sql += " AND candidate_id=?";
            delete_values.emplace_back(metadata->owner.candidate_identity);
        }
        if (const auto removed = connection_->execute_cached(delete_sql, delete_values); !removed)
            return std::unexpected(removed.error());
        if (const auto removed_orphans = connection_->execute_cached(
                "DELETE FROM listing_chunks WHERE project_id=? AND publication_id NOT IN "
                "(SELECT publication_id FROM listing_active_publications WHERE project_id=?);",
                std::vector<SqliteParameter>{project_->value(), project_->value()});
            !removed_orphans)
            return std::unexpected(removed_orphans.error());
        if (unpublish)
            return {};
        if (!object_store_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "SQLite replay cannot resolve an instruction chunk without its object store"));

        auto chunk = listing::load_instruction_chunk(*object_store_, event);
        if (!chunk)
            return std::unexpected(chunk.error());
        // Verify each compatibility snapshot still names the compact boundary before extracting its direct-flow fact.
        for (const auto& record : chunk->records()) {
            auto snapshot = listing::listing_snapshot_payload(record);
            if (!snapshot)
                return std::unexpected(snapshot.error());
            const auto fields = core::events::decode_fields(*snapshot);
            const auto address = fields.find("address");
            const auto length = fields.find("length");
            if (address == fields.end() || length == fields.end())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Chunk listing snapshot is missing its boundary fields"));
            std::uint64_t parsed_address{};
            std::uint64_t parsed_length{};
            const auto [address_end, address_error] = std::from_chars(
                address->second.data(), address->second.data() + address->second.size(), parsed_address);
            const auto [length_end, length_error] = std::from_chars(
                length->second.data(), length->second.data() + length->second.size(), parsed_length);
            if (address_error != std::errc{} || address_end != address->second.data() + address->second.size() ||
                length_error != std::errc{} || length_end != length->second.data() + length->second.size() ||
                parsed_address != record.address_offset || parsed_length != record.length)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Chunk listing snapshot disagrees with its boundary record"));
            const auto flow_kind = fields.find("flow_kind");
            const auto flow_target = fields.find("flow_target");
            if (flow_kind == fields.end())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Chunk listing snapshot is missing its flow kind"));
            if (const auto flow = persist_listing_flow_reference(
                    *connection_, metadata->owner.address_space, address->second, flow_kind->second,
                    fields.contains("flow_target_space") ? std::string_view{fields.at("flow_target_space")}
                                                          : std::string_view{},
                    flow_target == fields.end() ? std::string_view{} : std::string_view{flow_target->second},
                    event.source_service, event.global_sequence);
                !flow)
                return flow;
        }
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
            if (targets->front()[5] == "replace" || targets->front()[5] == "undefine" ||
                targets->front()[5] == "alternative")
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
            (operation != "replace" && operation != "undefine" && operation != "alternative" &&
             operation != "set_mask" && operation != "set_context"))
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

        const bool alternative = operation == "alternative";
        if (alternative && candidate_id == base_candidate_id)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Instruction alternative identity does not match its operation"));

        const auto instruction_payload = field("instruction");
        if (operation == "replace" || alternative) {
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
            std::int64_t{1}, static_cast<std::int64_t>(alternative),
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

        if (operation == "replace" || operation == "undefine" || alternative)
            return persist_selected_overlay_flow(space, std::to_string(*address), module_id, base_producer_id,
                                                 base_candidate_id, base_rows->front().front(),
                                                 event.global_sequence);
        return {};
    }

    /// Rebuilds one deterministic selected direct-flow fact from an immutable base and its active sparse edits.
    /// @param space Exact address-space name containing the instruction candidate.
    /// @param address Unsigned decimal instruction start used by the listing and reference indexes.
    /// @param module_id Module whose candidate publication is the overlay's base.
    /// @param producer_id Immutable producer owning the base candidate.
    /// @param candidate_id Immutable candidate identity that owns the edited address.
    /// @param publication_id Exact base publication identity validated for the overlay.
    /// @param sequence Event sequence recorded on the derived direct-flow fact.
    /// @return Success after restoring the selected flow row, or an object, SQLite, or corruption diagnostic.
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

        struct FlowCandidate final {
            /// Whether this logical candidate is part of the active deterministic view.
            bool visible{};
            /// Whether an alternative's append-only creation event remains active.
            bool created{};
            /// Decoded instruction flow selected by the latest active replacement.
            core::FlowInfo flow;
            /// Source service preserved by the base record or assigned by the user override.
            std::string provenance;
        };
        std::map<std::string, FlowCandidate> candidates;
        candidates.emplace(std::string{candidate_id},
                           FlowCandidate{true, true, base_instruction->flow, base_record->provenance});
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
            auto& state = candidates[row[0]];
            if (row[1] == "replace" || row[1] == "alternative") {
                const auto fields = core::events::decode_fields(row[3]);
                const auto instruction = fields.find("instruction");
                if (instruction == fields.end())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Instruction flow override has no snapshot"));
                auto decoded = listing::decode_listing_snapshot(instruction->second, "user");
                if (!decoded)
                    return std::unexpected(decoded.error());
                if (row[1] == "alternative")
                    state.created = true;
                if (row[0] == candidate_id || state.created) {
                    state.flow = decoded->flow;
                    state.provenance = "user";
                    state.visible = true;
                }
            } else if (row[1] == "undefine") {
                state.visible = false;
            } else if (row[1] != "set_mask" && row[1] != "set_context") {
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Instruction flow override has an unknown operation"));
            }
        }

        auto selected = candidates.find(std::string{candidate_id});
        if (selected == candidates.end() || !selected->second.visible)
            selected = std::ranges::find_if(candidates, [](const auto& item) { return item.second.visible; });
        if (selected == candidates.end())
            return persist_listing_flow_reference(*connection_, space, address, "0", {}, {}, "user", sequence);
        const auto& flow = selected->second.flow;
        const auto kind = std::to_string(std::to_underlying(flow.kind));
        const auto target_space = flow.target ? std::string{flow.target->space.name()} : std::string{};
        const auto target = flow.target ? std::to_string(flow.target->offset) : std::string{};
        return persist_listing_flow_reference(*connection_, space, address, kind, target_space, target,
                                              selected->second.provenance, sequence);
    }

    /// Materializes the normalized entity rows referenced by one completed migration event.
    /// @param event Committed migration event whose immutable snapshot identity is authoritative.
    /// @param fields Decoded event fields containing the snapshot object reference and source metadata.
    /// @param object_schema Positive object schema version decoded from the event.
    /// @param object_length Exact normalized NDJSON byte length declared by the object reference.
    /// @return Success after every record and the completion marker match the event manifest.
    /// @pre The caller owns the SQLite event transaction and `object_store_` is open.
    [[nodiscard]] core::Result<void> persist_migration_snapshot(
        const core::events::EventEnvelope& event, const std::map<std::string, std::string>& fields,
        std::uint64_t object_schema, std::uint64_t object_length) {
        if (object_length == 0U || object_schema == 0U || !object_store_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Migration snapshot object is not available for projection"));
        const storage_objects::ObjectReference reference{
            storage_objects::ObjectId{fields.at("object_sha256")}, fields.at("object_namespace"),
            static_cast<std::uint32_t>(object_schema), object_length};
        nlohmann::json expected_counts;
        nlohmann::json source_metadata;
        try {
            expected_counts = nlohmann::json::parse(fields.at("entity_counts_json"));
            source_metadata = nlohmann::json::parse(fields.at("source_metadata_json"));
        } catch (const nlohmann::json::exception&) {
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Migration event metadata is not valid JSON"));
        }
        if (!expected_counts.is_object() || !source_metadata.is_object())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Migration event metadata must contain JSON objects"));
        std::uint64_t expected_entity_count{};
        for (auto iterator = expected_counts.begin(); iterator != expected_counts.end(); ++iterator) {
            if (!iterator.value().is_number_unsigned())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Migration entity count manifest contains a nonnumeric value"));
            const auto expected = iterator.value().get<std::uint64_t>();
            if (expected > std::numeric_limits<std::uint64_t>::max() - expected_entity_count)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Migration entity count manifest exceeds its supported range"));
            expected_entity_count += expected;
        }
        // A larger migration-only page cache avoids repeatedly evicting B-tree pages during the multi-gigabyte
        // insert and post-load index scan. Its exact 256 MiB ceiling is per writer connection and is restored on
        // every return path, so ordinary project queries keep their normal cache policy.
        struct RestoreMigrationPageCache final {
            /// Projection writer whose temporary page-cache setting is being scoped to this import.
            SqliteConnection& connection;
            /// Previous signed SQLite cache-size value, preserving both page and KiB representations.
            std::int64_t previous_size{};

            /// Releases the migration-only working set and restores the connection's preceding bounded policy.
            ~RestoreMigrationPageCache() noexcept {
                try {
                    if (const auto restored = connection.execute("PRAGMA cache_size=" +
                                                                 std::to_string(previous_size) + ";");
                        !restored)
                        telemetry::log(
                            telemetry::Severity::warning, "storage",
                            "SQLite migration page-cache policy could not be restored",
                            std::array{telemetry::Field{"recode.error.code",
                                                        std::string{core::diagnostic_code_name(restored.error().code)}}});
                } catch (...) {
                    // Cache cleanup must never replace the migration's original result or exception.
                }
            }
        };
        const auto previous_cache_rows = connection_->query_text_rows_without_span("PRAGMA cache_size;");
        if (!previous_cache_rows)
            return std::unexpected(previous_cache_rows.error());
        if (previous_cache_rows->size() != 1U || previous_cache_rows->front().size() != 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite returned an invalid page-cache setting"));
        std::int64_t previous_cache_size{};
        const auto& previous_cache_text = previous_cache_rows->front().front();
        const auto [cache_end, cache_error] = std::from_chars(
            previous_cache_text.data(), previous_cache_text.data() + previous_cache_text.size(), previous_cache_size);
        if (cache_error != std::errc{} || cache_end != previous_cache_text.data() + previous_cache_text.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite returned a malformed page-cache setting"));
        constexpr std::uint32_t migration_cache_size_kib{256U * 1024U};
        if (const auto configured = connection_->execute(
                "PRAGMA cache_size=-" + std::to_string(migration_cache_size_kib) + ";");
            !configured)
            return std::unexpected(configured.error());
        RestoreMigrationPageCache restore_migration_cache{*connection_, previous_cache_size};
        // The import is one transaction, so these disposable query indexes can be rebuilt once from the completed
        // rows instead of paying their maintenance cost for every one of millions of imported entities.
        if (const auto dropped = connection_->execute(
                "DROP INDEX IF EXISTS migration_entities_by_kind;"
                "DROP INDEX IF EXISTS migration_entities_by_model_id;"
                "DROP INDEX IF EXISTS references_projection_identity;"
                "DROP INDEX IF EXISTS references_projection_owner;"
                "DROP INDEX IF EXISTS references_projection_source_key;"
                "DROP INDEX IF EXISTS references_projection_target_key;");
            !dropped)
            return std::unexpected(dropped.error());
        if (const auto cleared = clear_migration_reference_projection(*connection_); !cleared)
            return std::unexpected(cleared.error());

        telemetry::Span projection_span{"storage.sqlite_projection.persist_migration_snapshot",
                                        telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        projection_span.attribute("recode.migration.format_id", fields.at("format_id"));
        projection_span.attribute("recode.migration.snapshot_bytes", static_cast<std::int64_t>(std::min<std::uint64_t>(
            object_length, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        projection_span.attribute("recode.storage.sqlite.journal_mode",
                                  connection_options_.journal_mode == SqliteJournalMode::delete_ ? "delete" : "wal");
        projection_span.attribute("recode.migration.sqlite_cache_budget_kib",
                                  static_cast<std::int64_t>(migration_cache_size_kib));
        projection_span.attribute("recode.migration.entity_count", static_cast<std::int64_t>(std::min<std::uint64_t>(
            expected_entity_count, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        constexpr std::uint64_t chunk_size = 1024U * 1024U;
        constexpr auto maximum_record_bytes = migration_projection_detail::maximum_migration_snapshot_record_bytes;
        const auto projection_started_at = std::chrono::steady_clock::now();
        auto last_projection_log = projection_started_at;
        std::map<std::string, std::uint64_t> observed_counts;
        /// Owns decoded identities and borrows one validated payload until the bounded SQLite batch is flushed.
        struct PendingMigrationRow final {
            /// Normalized family key used by Global Search and family paging.
            std::string kind;
            /// Stable identity from the imported source snapshot.
            std::string source_id;
            /// Compact payload borrowed from the current line buffer until this bounded batch is flushed.
            std::string_view payload_json;
        };
        // The row ceiling amortizes SQLite statement setup while the byte ceiling bounds retained payload text. Use
        // the live bind limit to size VALUES clauses safely across SQLite builds with different compile-time caps.
        constexpr std::size_t projection_columns_per_row{3U};
        constexpr std::size_t projection_shared_columns{2U};
        constexpr std::size_t preferred_projection_batch_rows{16'384U};
        constexpr std::size_t reference_columns_per_row{38U};
        constexpr std::size_t maximum_reference_statement_rows{512U};
        const auto sqlite_bind_variable_limit = connection_->variable_limit();
        const auto maximum_projection_batch_rows = sqlite_bind_variable_limit <= projection_shared_columns
                                                       ? 0U
                                                       : std::min(preferred_projection_batch_rows,
                                                                  (sqlite_bind_variable_limit -
                                                                   projection_shared_columns) /
                                                                      projection_columns_per_row);
        const auto maximum_reference_statement_rows_by_limit =
            std::min(maximum_reference_statement_rows, sqlite_bind_variable_limit / reference_columns_per_row);
        if (maximum_projection_batch_rows == 0U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite bind-variable limit is too small for a migration entity row"));
        constexpr std::size_t maximum_projection_batch_bytes{4U * 1024U * 1024U};
        std::vector<PendingMigrationRow> pending_rows;
        pending_rows.reserve(maximum_projection_batch_rows);
        // The 512-row SQL buckets cap cached bytecode variants while avoiding a prepare for every tail length.
        std::map<std::size_t, std::string> migration_insert_sql_by_capacity;
        // Reference rows are decoded in a bounded buffer, then inserted with variable-limit-aware multi-row SQL.
        // Both row and byte caps keep working memory independent of archive size while avoiding per-edge SQLite calls.
        constexpr std::size_t maximum_reference_batch_rows{512U};
        constexpr std::size_t maximum_reference_batch_bytes{4U * 1024U * 1024U};
        std::vector<core::Reference> pending_references;
        pending_references.reserve(maximum_reference_batch_rows);
        std::size_t pending_reference_bytes{};
        std::uint64_t first_reference_order_index{};
        std::uint64_t reference_projection_row_count{};
        std::uint64_t reference_projection_batch_count{};
        auto last_reference_projection_log = std::chrono::steady_clock::now();
        std::size_t pending_row_bytes{};
        std::uint64_t projection_batch_count{};
        std::string pending_line;
        std::uint64_t offset{};
        std::uint64_t entity_count{};
        std::uint64_t declared_count{};
        bool completion_seen{};
        const auto sqlite_statistics_before = connection_->statement_statistics();
        telemetry::log_required(
            telemetry::Severity::info, "storage", "GZF migration projection started",
            std::array{telemetry::Field{"recode.migration.phase", std::string{"projection"}},
                       telemetry::Field{"recode.migration.snapshot_bytes_total",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            object_length,
                                            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.entity_count_total",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            expected_entity_count,
                                            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.entity_family_count",
                                        static_cast<std::int64_t>(expected_counts.size())},
                       telemetry::Field{"recode.migration.projection_batch_row_limit",
                                        static_cast<std::int64_t>(maximum_projection_batch_rows)},
                       telemetry::Field{"recode.migration.projection_batch_byte_limit",
                                        static_cast<std::int64_t>(maximum_projection_batch_bytes)},
                       telemetry::Field{"recode.migration.sqlite_bind_variable_limit",
                                        static_cast<std::int64_t>(std::min<std::size_t>(
                                            sqlite_bind_variable_limit,
                                            static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.reference_statement_row_limit",
                                        static_cast<std::int64_t>(maximum_reference_statement_rows_by_limit)}});
        projection_span.attribute("recode.migration.projection_batch_row_limit",
                                  static_cast<std::int64_t>(maximum_projection_batch_rows));
        projection_span.attribute(
            "recode.migration.projection_statement_shape_limit",
            static_cast<std::int64_t>((maximum_projection_batch_rows +
                                       migration_projection_detail::migration_projection_statement_row_granularity - 1U) /
                                      migration_projection_detail::migration_projection_statement_row_granularity));
        projection_span.attribute("recode.migration.reference_statement_row_limit",
                                  static_cast<std::int64_t>(maximum_reference_statement_rows_by_limit));
        projection_span.attribute("recode.migration.sqlite_bind_variable_limit",
                                  static_cast<std::int64_t>(std::min<std::size_t>(
                                      sqlite_bind_variable_limit,
                                      static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))));
        // Per-family denominators make a live projection trace useful before rows arrive in the SQLite tables.
        for (auto iterator = expected_counts.begin(); iterator != expected_counts.end(); ++iterator)
            telemetry::log_required(
                telemetry::Severity::info, "storage", "GZF migration projection family planned",
                std::array{telemetry::Field{"recode.migration.phase", std::string{"projection"}},
                           telemetry::Field{"recode.migration.entity_kind", iterator.key()},
                           telemetry::Field{"recode.migration.family_total",
                                            static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                iterator.value().get<std::uint64_t>(),
                                                static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))}});
        const auto flush_reference_batch = [&]() -> core::Result<void> {
            if (pending_references.empty())
                return {};
            const auto rows_in_batch = static_cast<std::uint64_t>(std::ranges::count_if(
                pending_references, [](const auto& reference) {
                    return reference.kind != core::ReferenceKind::fallthrough ||
                           reference.origin == core::ReferenceOrigin::user_defined;
                }));
            const auto persisted = persist_migration_references(
                *connection_, event, std::move(pending_references), first_reference_order_index);
            pending_references.clear();
            pending_references.reserve(maximum_reference_batch_rows);
            pending_reference_bytes = 0U;
            if (!persisted)
                return persisted;
            reference_projection_row_count += rows_in_batch;
            ++reference_projection_batch_count;
            const auto now = std::chrono::steady_clock::now();
            if (now - last_reference_projection_log >= std::chrono::seconds{3}) {
                telemetry::log_required(
                    telemetry::Severity::info, "storage", "GZF migration reference projection progress",
                    std::array{telemetry::Field{"recode.migration.phase", std::string{"projection"}},
                               telemetry::Field{"recode.migration.reference_rows_completed",
                                                static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                    reference_projection_row_count,
                                                    static_cast<std::uint64_t>(
                                                        std::numeric_limits<std::int64_t>::max())))},
                               telemetry::Field{"recode.migration.reference_batches_completed",
                                                static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                    reference_projection_batch_count,
                                                    static_cast<std::uint64_t>(
                                                        std::numeric_limits<std::int64_t>::max())))},
                               telemetry::Field{"recode.migration.snapshot_entities_completed",
                                                static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                    entity_count, static_cast<std::uint64_t>(
                                                                     std::numeric_limits<std::int64_t>::max())))}});
                last_reference_projection_log = now;
            }
            return {};
        };
        const auto flush_entity_batch = [&]() -> core::Result<void> {
            if (pending_rows.empty())
                return {};
            const auto statement_capacity = migration_projection_detail::migration_projection_statement_capacity(
                pending_rows.size(), maximum_projection_batch_rows);
            auto [statement_entry, statement_inserted] =
                migration_insert_sql_by_capacity.try_emplace(statement_capacity);
            if (statement_inserted)
                statement_entry->second =
                    migration_projection_detail::migration_projection_insert_sql(statement_capacity);
            std::vector<SqliteParameter> values;
            values.reserve(projection_shared_columns + statement_capacity * projection_columns_per_row);
            values.emplace_back(SqliteTextView{project_->value()});
            values.emplace_back(SqliteTextView{event.event_id.value()});
            for (const auto& row : pending_rows) {
                // SQLite copies borrowed identities and payload bytes synchronously before the pending rows clear.
                values.emplace_back(SqliteTextView{row.kind});
                values.emplace_back(SqliteTextView{row.source_id});
                values.emplace_back(SqliteTextView{row.payload_json});
            }
            // Empty kinds occupy unused slots in the cached SQL shape and are filtered before table constraints run.
            constexpr std::string_view empty_text{};
            for (std::size_t index = pending_rows.size(); index < statement_capacity; ++index) {
                values.emplace_back(SqliteTextView{empty_text});
                values.emplace_back(SqliteTextView{empty_text});
                values.emplace_back(SqliteTextView{empty_text});
            }
            const auto inserted = connection_->execute_cached(statement_entry->second, values);
            if (!inserted)
                return std::unexpected(inserted.error());
            ++projection_batch_count;
            pending_rows.clear();
            pending_row_bytes = 0U;
            return {};
        };
        const auto persist_entity = [&](migration_projection_detail::MigrationSnapshotEntityView entity)
            -> core::Result<void> {
            const auto& kind = entity.kind;
            const auto& source_id = entity.source_id;
            bool queue_entity_row{};
            if (completion_seen)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Migration snapshot contains data after its completion marker"));
            if (kind.empty() || kind.size() > 128U || source_id.empty() || source_id.size() > 1024U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Migration snapshot entity identity exceeds its limits"));
            if (kind != "reference") {
                if (const auto flushed = flush_reference_batch(); !flushed)
                    return flushed;
            }
            if (kind == "reference") {
                if (!pending_references.empty() &&
                    (pending_references.size() >= maximum_reference_batch_rows ||
                     pending_reference_bytes >= maximum_reference_batch_bytes ||
                     entity.source_record_bytes > maximum_reference_batch_bytes - pending_reference_bytes)) {
                    if (const auto flushed = flush_reference_batch(); !flushed)
                        return flushed;
                }
                if (pending_references.empty())
                    first_reference_order_index = entity_count;
                nlohmann::json reference_payload;
                try {
                    reference_payload = nlohmann::json::parse(entity.payload_json);
                } catch (const nlohmann::json::exception&) {
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Migration reference payload is malformed JSON"));
                }
                auto reference = migration_projection_detail::decode_migration_reference(reference_payload, source_id);
                if (!reference)
                    return std::unexpected(reference.error());
                pending_references.push_back(std::move(*reference));
                pending_reference_bytes += entity.source_record_bytes;
            }
            if (entity.payload_json.size() > maximum_projection_batch_bytes) {
                // Large saved-byte entities must not be copied into a second owning string or retained beside a
                // normal batch. SQLite copies these transient views during the single synchronous statement step.
                if (const auto flushed = flush_entity_batch(); !flushed)
                    return flushed;
                constexpr std::string_view insert_sql{
                    "INSERT INTO migration_entities(project_id,event_id,kind,source_id,payload_json) VALUES "
                    "(?,?,?,?,?);"};
                const std::array<SqliteParameter, 5U> values{
                    SqliteTextView{project_->value()}, SqliteTextView{event.event_id.value()},
                    SqliteTextView{kind}, SqliteTextView{source_id}, SqliteTextView{entity.payload_json}};
                const auto inserted = connection_->execute_cached(insert_sql, values);
                if (!inserted)
                    return std::unexpected(inserted.error());
                ++projection_batch_count;
            } else {
                const auto row_bytes = kind.size() + source_id.size() + entity.payload_json.size();
                if (!pending_rows.empty() &&
                    (pending_rows.size() >= maximum_projection_batch_rows ||
                     row_bytes > maximum_projection_batch_bytes - pending_row_bytes)) {
                    if (const auto flushed = flush_entity_batch(); !flushed)
                        return flushed;
                }
                pending_row_bytes += row_bytes;
                queue_entity_row = true;
            }
            ++observed_counts[kind];
            ++entity_count;
            if (entity_count % 1024U == 0U) {
                const auto now = std::chrono::steady_clock::now();
                if (now - last_projection_log >= std::chrono::seconds{3}) {
                    const auto family_total = expected_counts.contains(kind)
                                                  ? expected_counts[kind].get<std::uint64_t>() : 0U;
                    const auto overall_percent = expected_entity_count == 0U ? 100.0 : std::min(
                        100.0, static_cast<double>(entity_count) * 100.0 /
                                   static_cast<double>(expected_entity_count));
                    const auto family_percent = family_total == 0U ? 100.0 : std::min(
                        100.0, static_cast<double>(observed_counts[kind]) * 100.0 /
                                   static_cast<double>(family_total));
                    telemetry::log_required(
                        telemetry::Severity::info, "storage", "GZF migration projection progress",
                        std::array{telemetry::Field{"recode.migration.phase", std::string{"projection"}},
                                   telemetry::Field{"recode.migration.entity_kind", kind},
                                   telemetry::Field{"recode.migration.family_completed",
                                                    static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                        observed_counts[kind], static_cast<std::uint64_t>(
                                                            std::numeric_limits<std::int64_t>::max())))},
                                   telemetry::Field{"recode.migration.family_total",
                                                    static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                        family_total, static_cast<std::uint64_t>(
                                                            std::numeric_limits<std::int64_t>::max())))},
                                   telemetry::Field{"recode.migration.family_progress_percent", family_percent},
                                   telemetry::Field{"recode.migration.completed_work",
                                                    static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                        entity_count, static_cast<std::uint64_t>(
                                                            std::numeric_limits<std::int64_t>::max())))},
                                   telemetry::Field{"recode.migration.total_work",
                                                    static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                        expected_entity_count, static_cast<std::uint64_t>(
                                                            std::numeric_limits<std::int64_t>::max())))},
                                   telemetry::Field{"recode.migration.progress_percent", overall_percent},
                                   telemetry::Field{"recode.migration.snapshot_bytes_completed",
                                                    static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                        offset, static_cast<std::uint64_t>(
                                                            std::numeric_limits<std::int64_t>::max())))},
                                   telemetry::Field{"recode.migration.snapshot_bytes_total",
                                                    static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                        object_length, static_cast<std::uint64_t>(
                                                            std::numeric_limits<std::int64_t>::max())))},
                                   telemetry::Field{"recode.migration.elapsed_ms",
                                                    std::chrono::duration<double, std::milli>(
                                                        now - projection_started_at).count()}});
                    last_projection_log = now;
                }
            }
            if (queue_entity_row) {
                // The parser owns decoded identity strings for this callback; transfer them into the bounded batch
                // instead of allocating a second pair of strings for every saved entity.
                pending_rows.push_back(PendingMigrationRow{
                    std::move(entity.kind), std::move(entity.source_id), entity.payload_json});
            }
            if (pending_row_bytes >= maximum_projection_batch_bytes ||
                pending_rows.size() >= maximum_projection_batch_rows) {
                if (const auto flushed = flush_entity_batch(); !flushed)
                    return flushed;
            }
            return {};
        };
        const auto persist_line = [&](std::string_view line) -> core::Result<void> {
            if (line.empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Migration snapshot contains an empty record"));
            constexpr std::string_view entity_prefix{"{\"record\":\"entity\",\"schema_version\":1,\"kind\":"};
            if (line.starts_with(entity_prefix)) {
                auto entity = migration_projection_detail::parse_migration_snapshot_entity(line);
                if (!entity)
                    return std::unexpected(entity.error());
                try {
                    return persist_entity(std::move(*entity));
                } catch (const std::exception& exception) {
                    auto message = std::string{exception.what()};
                    constexpr std::size_t maximum_exception_message_bytes{512U};
                    if (message.size() > maximum_exception_message_bytes)
                        message.resize(maximum_exception_message_bytes);
                    const auto exception_type = std::string{typeid(exception).name()};
                    telemetry::log_required(
                        telemetry::Severity::error, "storage", "GZF migration entity projection raised an exception",
                        std::array{telemetry::Field{"recode.migration.phase", std::string{"projection"}},
                                   telemetry::Field{"recode.migration.entity_count_completed",
                                                    static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                        entity_count, static_cast<std::uint64_t>(
                                                                         std::numeric_limits<std::int64_t>::max())))},
                                   telemetry::Field{"recode.migration.snapshot_bytes_completed",
                                                    static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                        offset, static_cast<std::uint64_t>(
                                                                   std::numeric_limits<std::int64_t>::max())))},
                                   telemetry::Field{"recode.error.exception_type", exception_type},
                                   telemetry::Field{"recode.error.exception_message", std::move(message)}});
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "A standard exception interrupted migration entity projection"));
                } catch (...) {
                    telemetry::log_required(
                        telemetry::Severity::error, "storage", "GZF migration entity projection raised an unknown exception",
                        std::array{telemetry::Field{"recode.migration.phase", std::string{"projection"}},
                                   telemetry::Field{"recode.migration.entity_count_completed",
                                                    static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                        entity_count, static_cast<std::uint64_t>(
                                                                         std::numeric_limits<std::int64_t>::max())))},
                                   telemetry::Field{"recode.migration.snapshot_bytes_completed",
                                                    static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                        offset, static_cast<std::uint64_t>(
                                                                   std::numeric_limits<std::int64_t>::max())))}});
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "An unknown exception interrupted migration entity projection"));
                }
            }
            nlohmann::json record;
            try {
                record = nlohmann::json::parse(line);
            } catch (const nlohmann::json::exception&) {
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Migration snapshot contains malformed JSON"));
            }
            if (!record.is_object() || !record.contains("record") || !record["record"].is_string() ||
                !record.contains("schema_version") || !record["schema_version"].is_number_unsigned() ||
                record["schema_version"].get<std::uint64_t>() != 1U ||
                record["record"].get_ref<const std::string&>() != "complete" || completion_seen ||
                !record.contains("entity_count") || !record["entity_count"].is_number_unsigned())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Migration snapshot completion marker is malformed"));
            if (const auto flushed = flush_reference_batch(); !flushed)
                return flushed;
            if (const auto flushed = flush_entity_batch(); !flushed)
                return flushed;
            declared_count = record["entity_count"].get<std::uint64_t>();
            completion_seen = true;
            return {};
        };
        while (offset < object_length) {
            const auto length = std::min(chunk_size, object_length - offset);
            const auto bytes = object_store_->read_range(reference, offset, length);
            if (!bytes)
                return std::unexpected(bytes.error());
            pending_line.append(*bytes);
            std::size_t line_start{};
            while (true) {
                const auto newline = pending_line.find('\n', line_start);
                if (newline == std::string::npos) {
                    // Pending rows borrow payload slices from this buffer. Flush before erase or a later append can
                    // move the bytes and invalidate those views; both row and byte limits remain unchanged.
                    if (line_start != 0U) {
                        if (const auto flushed = flush_entity_batch(); !flushed)
                            return flushed;
                    }
                    pending_line.erase(0U, line_start);
                    break;
                }
                auto line_end = newline;
                if (line_end > line_start && pending_line[line_end - 1U] == '\r')
                    --line_end;
                if (line_end - line_start > maximum_record_bytes)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Migration snapshot record exceeds its safe size limit"));
                if (completion_seen)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Migration snapshot contains data after its completion marker"));
                if (const auto persisted = persist_line(std::string_view{pending_line}.substr(
                        line_start, line_end - line_start)); !persisted)
                    return persisted;
                line_start = newline + 1U;
            }
            if (pending_line.size() > maximum_record_bytes)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Migration snapshot record exceeds its safe size limit"));
            offset += length;
        }
        if (!pending_line.empty()) {
            if (completion_seen)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Migration snapshot contains data after its completion marker"));
            if (const auto persisted = persist_line(pending_line); !persisted)
                return persisted;
        }
        if (const auto flushed = flush_reference_batch(); !flushed)
            return flushed;
        if (const auto flushed = flush_entity_batch(); !flushed)
            return flushed;
        for (auto iterator = expected_counts.begin(); iterator != expected_counts.end(); ++iterator) {
            const auto expected = iterator.value().get<std::uint64_t>();
            const auto observed = observed_counts.find(iterator.key());
            if (observed == observed_counts.end() || observed->second != expected)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Migration snapshot entity counts do not match its event"));
        }
        if (!completion_seen || declared_count != entity_count || expected_entity_count != entity_count ||
            expected_counts.size() != observed_counts.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Migration snapshot is incomplete or its entity totals disagree"));
        const auto index_rebuild_started_at = std::chrono::steady_clock::now();
        telemetry::log_required(
            telemetry::Severity::info, "storage", "GZF migration query-index rebuild started",
            std::array{telemetry::Field{"recode.migration.phase", std::string{"projection_index_rebuild"}},
                       telemetry::Field{"recode.migration.entity_count_completed",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            entity_count, static_cast<std::uint64_t>(
                                                             std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.reference_rows_completed",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            reference_projection_row_count, static_cast<std::uint64_t>(
                                                                               std::numeric_limits<std::int64_t>::max())))}});
        // One SQLite connection can build only one index at a time; child spans make each table scan visible.
        const std::array index_definitions{
            std::pair{std::string_view{"migration_entities_by_kind"},
                      std::string_view{"CREATE UNIQUE INDEX IF NOT EXISTS migration_entities_by_kind ON "
                                       "migration_entities(project_id,event_id,kind,source_id);"}},
            std::pair{std::string_view{"migration_entities_by_model_id"},
                      std::string_view{
                          "CREATE INDEX IF NOT EXISTS migration_entities_by_model_id ON "
                          "migration_entities(project_id,event_id,kind,json_extract(payload_json,'$.model.id')) "
                          "WHERE kind IN ('data_type','data_type_file') AND "
                          "json_extract(payload_json,'$.model.id') IS NOT NULL;"}},
            std::pair{std::string_view{"references_projection_identity"},
                      std::string_view{"CREATE UNIQUE INDEX IF NOT EXISTS references_projection_identity ON "
                                       "references_projection(set_id,entity_id);"}},
            std::pair{std::string_view{"references_projection_owner"},
                      std::string_view{"CREATE INDEX IF NOT EXISTS references_projection_owner ON "
                                       "references_projection(producer_id,resource_scope,set_id);"}},
            std::pair{std::string_view{"references_projection_source_key"},
                      std::string_view{"CREATE INDEX IF NOT EXISTS references_projection_source_key ON "
                                       "references_projection(source_space_id,source_address_key,order_sequence,"
                                       "order_index,entity_id,kind);"}},
            std::pair{std::string_view{"references_projection_target_key"},
                      std::string_view{"CREATE INDEX IF NOT EXISTS references_projection_target_key ON "
                                       "references_projection(target_space_id,target_address_key,order_sequence,"
                                       "order_index,entity_id,kind);"}},
        };
        for (const auto& [index_name, index_sql] : index_definitions) {
            telemetry::Span index_span{"storage.sqlite_projection.rebuild_migration_index",
                                       telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
            const auto index_input_rows = index_name.starts_with("references_")
                                              ? reference_projection_row_count
                                              : entity_count;
            index_span.attribute("recode.migration.index_name", index_name);
            index_span.attribute("recode.migration.index_input_row_count",
                                 static_cast<std::int64_t>(std::min<std::uint64_t>(
                                     index_input_rows, static_cast<std::uint64_t>(
                                                           std::numeric_limits<std::int64_t>::max()))));
            telemetry::log_required(
                telemetry::Severity::info, "storage", "GZF migration query index started",
                std::array{telemetry::Field{"recode.migration.phase", std::string{"projection_index_rebuild"}},
                           telemetry::Field{"recode.migration.index_name", std::string{index_name}},
                           telemetry::Field{"recode.migration.index_input_row_count",
                                            static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                index_input_rows, static_cast<std::uint64_t>(
                                                                      std::numeric_limits<std::int64_t>::max())))}});
            const auto index_started_at = std::chrono::steady_clock::now();
            const auto indexed = connection_->execute(index_sql);
            const auto index_duration_ms = std::chrono::duration<double, std::milli>(
                                               std::chrono::steady_clock::now() - index_started_at)
                                               .count();
            index_span.attribute("recode.migration.index_duration_ms", index_duration_ms);
            if (!indexed) {
                index_span.fail(indexed.error(), "create_index");
                projection_span.attribute("recode.migration.failed_index", index_name);
                projection_span.fail(indexed.error(), "rebuild_query_index");
                return std::unexpected(indexed.error());
            }
            index_span.result("completed");
            telemetry::log_required(
                telemetry::Severity::info, "storage", "GZF migration query index completed",
                std::array{telemetry::Field{"recode.migration.phase", std::string{"projection_index_rebuild"}},
                           telemetry::Field{"recode.migration.index_name", std::string{index_name}},
                           telemetry::Field{"recode.migration.index_input_row_count",
                                            static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                index_input_rows, static_cast<std::uint64_t>(
                                                                      std::numeric_limits<std::int64_t>::max())))},
                           telemetry::Field{"recode.migration.index_duration_ms", index_duration_ms}});
        }
        const auto index_rebuild_duration_ms = std::chrono::duration<double, std::milli>(
                                                   std::chrono::steady_clock::now() - index_rebuild_started_at)
                                                   .count();
        const auto sqlite_statistics_after = connection_->statement_statistics();
        // This delta isolates cached parameterized writes from the separately timed DDL index rebuilds.
        const auto statistics_delta = [](std::uint64_t newer, std::uint64_t older) {
            return newer >= older ? newer - older : 0U;
        };
        const auto statistic_value = [](std::uint64_t value) {
            return static_cast<std::int64_t>(std::min<std::uint64_t>(
                value, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())));
        };
        const auto projection_statement_executions =
            statistics_delta(sqlite_statistics_after.execution_calls, sqlite_statistics_before.execution_calls);
        const auto projection_statement_preparations =
            statistics_delta(sqlite_statistics_after.preparations, sqlite_statistics_before.preparations);
        const auto projection_statement_cache_hits =
            statistics_delta(sqlite_statistics_after.cache_hits, sqlite_statistics_before.cache_hits);
        const auto projection_statement_cache_evictions =
            statistics_delta(sqlite_statistics_after.cache_evictions, sqlite_statistics_before.cache_evictions);
        const auto projection_statement_parameters =
            statistics_delta(sqlite_statistics_after.parameter_count, sqlite_statistics_before.parameter_count);
        const auto projection_statement_duration_ns = statistics_delta(
            sqlite_statistics_after.execution_duration_nanoseconds,
            sqlite_statistics_before.execution_duration_nanoseconds);
        telemetry::log_required(
            telemetry::Severity::info, "storage", "GZF migration query-index rebuild completed",
            std::array{telemetry::Field{"recode.migration.phase", std::string{"projection_index_rebuild"}},
                       telemetry::Field{"recode.migration.index_rebuild_duration_ms", index_rebuild_duration_ms},
                       telemetry::Field{"recode.migration.entity_count_completed",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            entity_count, static_cast<std::uint64_t>(
                                                             std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.reference_rows_completed",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            reference_projection_row_count, static_cast<std::uint64_t>(
                                                                               std::numeric_limits<std::int64_t>::max())))}});
        projection_span.attribute("recode.migration.projected_entity_count", static_cast<std::int64_t>(std::min<
            std::uint64_t>(entity_count, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        projection_span.attribute("recode.migration.snapshot_bytes_read", static_cast<std::int64_t>(std::min<std::uint64_t>(
            offset, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        projection_span.attribute("recode.migration.projection_batch_count", static_cast<std::int64_t>(std::min<
            std::uint64_t>(projection_batch_count,
                           static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        projection_span.attribute("recode.migration.reference_projection_row_count",
                                  static_cast<std::int64_t>(std::min<std::uint64_t>(
                                      reference_projection_row_count,
                                      static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        projection_span.attribute("recode.migration.reference_projection_batch_count",
                                  static_cast<std::int64_t>(std::min<std::uint64_t>(
                                      reference_projection_batch_count,
                                      static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        projection_span.attribute("recode.migration.index_rebuild_duration_ms", index_rebuild_duration_ms);
        projection_span.attribute("recode.migration.sqlite_cached_write_execution_count",
                                  statistic_value(projection_statement_executions));
        projection_span.attribute("recode.migration.sqlite_cached_write_preparation_count",
                                  statistic_value(projection_statement_preparations));
        projection_span.attribute("recode.migration.sqlite_cached_write_cache_hit_count",
                                  statistic_value(projection_statement_cache_hits));
        projection_span.attribute("recode.migration.sqlite_cached_write_cache_eviction_count",
                                  statistic_value(projection_statement_cache_evictions));
        projection_span.attribute("recode.migration.sqlite_cached_write_parameter_count",
                                  statistic_value(projection_statement_parameters));
        projection_span.attribute("recode.migration.sqlite_cached_write_duration_ms",
                                  static_cast<double>(projection_statement_duration_ns) / 1'000'000.0);
        projection_span.attribute("recode.migration.duration_ms", std::chrono::duration<double, std::milli>(
                                      std::chrono::steady_clock::now() - projection_started_at).count());
        projection_span.result("completed");
        telemetry::log_required(
            telemetry::Severity::info, "storage", "GZF migration projection completed",
            std::array{telemetry::Field{"recode.migration.phase", std::string{"projection"}},
                       telemetry::Field{"recode.migration.entity_count_completed",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            entity_count,
                                            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.entity_count_total",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            expected_entity_count,
                                            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.snapshot_bytes_completed",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            offset, static_cast<std::uint64_t>(
                                                       std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.snapshot_bytes_total",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            object_length,
                                            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.reference_rows_completed",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            reference_projection_row_count, static_cast<std::uint64_t>(
                                                                               std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.reference_batches_completed",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            reference_projection_batch_count, static_cast<std::uint64_t>(
                                                                               std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.index_rebuild_duration_ms", index_rebuild_duration_ms},
                       telemetry::Field{"recode.migration.duration_ms",
                                        std::chrono::duration<double, std::milli>(
                                            std::chrono::steady_clock::now() - projection_started_at).count()}});
        return {};
    }

    /// Writes one event's projection rows while the caller owns the enclosing SQLite transaction.
    /// @param event Committed event envelope whose shared history and reducer rows are written within its batch.
    /// @return Success after its rows are staged, or the first encoding or SQLite statement error.
    /// @pre An active SQLite transaction exists; the batch owner rolls back when this function returns an error.
    [[nodiscard]] core::Result<void>
    persist_event_in_transaction(const core::events::EventEnvelope& event) {
        // Preserve the reducer's first write error until the batch owner can roll back its complete transaction.
        const auto fail = [](const core::Error& error) -> core::Result<void> {
            return std::unexpected(error);
        };
        const std::vector<SqliteParameter> event_values{event.event_id.value(),
                                                        sqlite_integer_or_text(std::to_string(event.global_sequence)),
                                                        event.event_type};
        if (const auto inserted = connection_->execute_cached(
                "INSERT OR IGNORE INTO applied_events(event_id,sequence,event_type) VALUES(?,?,?);", event_values);
            !inserted)
            return fail(inserted.error());

        auto fields = history_fields(event.event_type, event.schema_version, event.payload);
        std::vector<core::events::EventHistoryField> previous_type_fields;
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
        }
        // Event decoders supply optional fields as absent strings; each reducer validates required numbers separately.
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
        const auto description = history_description(event, fields, previous_type_fields, previous_type_was_removed);
        const auto operation_id = field("operation_id");
        const std::vector<std::string> history_values{
            project_->value(), event_id, sequence_key, created_key, event.aggregate_kind, event.aggregate_id,
            event.event_type, std::to_string(event.schema_version), event.correlation.value(),
            event.causation ? event.causation->value() : std::string{}, event.source_service, idempotency_key,
            std::to_string(event.payload_length), std::to_string(event.checksum), searchable_text, title, summary,
            description, operation_id};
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
        if (*keyed > 0) {
            const std::vector<std::string> search_values{project_->value(), event_id, searchable_text};
            if (const auto indexed = connection_->execute_cached(
                    "INSERT INTO event_history_fts_v2(project_id,event_id,search_text) VALUES(?,?,?);", search_values);
                !indexed)
                return fail(indexed.error());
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
        if (event.event_type == core::events::analyzer_reference_set_state_changed_event_type) {
            entity_result = persist_analyzer_reference_set(*connection_, event);
        } else if (event.event_type == core::events::analyzer_reference_set_part_event_type) {
            entity_result = persist_analyzer_reference_set_part(*connection_, event);
        } else if (event.event_type == core::events::analyzer_reference_set_manifest_event_type) {
            entity_result = persist_analyzer_reference_set_manifest(*connection_, event);
        } else if (event.event_type == "MemoryStateChanged") {
            auto start = number("start");
            auto end = number("end");
            if (!start || !end)
                return fail((!start ? start.error() : end.error()));
            const std::vector<SqliteParameter> values{
                field("id"), field("space"), sqlite_integer_or_text(*start), sqlite_integer_or_text(*end), field("name"),
                sqlite_integer_or_text(field("r") == "1" ? "1" : "0"),
                sqlite_integer_or_text(field("w") == "1" ? "1" : "0"),
                sqlite_integer_or_text(field("x") == "1" ? "1" : "0"),
                sqlite_integer_or_text(field("initialized")), sqlite_integer_or_text(field("headers")),
                sqlite_integer_or_text(field("file_backed")), sqlite_integer_or_text(field("artifact_range_state")),
                field("artifact_range_start"), field("artifact_range_length"), field("provenance")};
            entity_result = execute_entity(
                "INSERT INTO memory_regions(entity_id,space,start_address,end_address,name,readable,writable,"
                "executable,initialized,headers,file_backed,artifact_range_state,artifact_range_start,"
                "artifact_range_length,provenance) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?) "
                "ON CONFLICT(entity_id) DO UPDATE SET space=excluded.space,"
                "start_address=excluded.start_address,end_address=excluded.end_address,name=excluded.name,"
                "readable=excluded.readable,writable=excluded.writable,executable=excluded.executable,"
                "initialized=excluded.initialized,headers=excluded.headers,file_backed=excluded.file_backed,"
                "artifact_range_state=excluded.artifact_range_state,artifact_range_start=excluded.artifact_range_start,"
                "artifact_range_length=excluded.artifact_range_length,provenance=excluded.provenance;",
                values);
        } else if (event.event_type == "InstructionOverrideChanged") {
            entity_result = persist_instruction_override(event);
        } else if (event.event_type == "ListingStateChanged") {
            entity_result = persist_listing_snapshot(event, core::events::decode_fields(event.payload));
        } else if (event.event_type == "ListingChunkPublished" || event.event_type == "ListingChunkUnpublished") {
            entity_result = persist_listing_chunk_event(event);
        } else if (event.event_type == "FunctionStateChanged") {
            auto entry = number("entry");
            auto end = number("end");
            if (!entry || !end)
                return fail(!entry ? entry.error() : end.error());
            const std::vector<SqliteParameter> values{
                field("id"), field("space"), sqlite_integer_or_text(*entry), sqlite_integer_or_text(*end), field("name"),
                field("status"), event.source_service};
            entity_result = execute_entity(
                "INSERT INTO functions(entity_id,space,entry_address,end_address,name,status,source_service) "
                "VALUES(?,?,?,?,?,?,?) ON CONFLICT(entity_id) DO UPDATE SET space=excluded.space,"
                "entry_address=excluded.entry_address,end_address=excluded.end_address,name=excluded.name,"
                "status=excluded.status,source_service=excluded.source_service;",
                values);
        } else if (event.event_type == "SymbolStateChanged") {
            const auto address = field("address");
            const auto entity_id = field("id");
            const auto name = field("name");
            // The UI searches globals by the exact hexadecimal address spelling returned by address_string().
            std::string global_search_text = entity_id + " " + name;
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
                                                       sqlite_integer_or_text(field("priority")),
                                                       field("kind"),
                                                       field("source"),
                                                       global_search_text};
            entity_result = execute_entity(
                "INSERT INTO symbols(entity_id,space,address,name,namespace,priority,kind,source,global_search_text) "
                "VALUES(?,?,?,?,?,?,?,?,?) "
                "ON CONFLICT(entity_id) DO UPDATE SET space=excluded.space,address=excluded.address,"
                "name=excluded.name,namespace=excluded.namespace,priority=excluded.priority,kind=excluded.kind,"
                "source=excluded.source,global_search_text=excluded.global_search_text;",
                values);
            const std::vector<SqliteParameter> identity_values{entity_id};
            // Keep the trigram row in the same event transaction so rename/classification changes cannot leave stale hits.
            if (entity_result)
                entity_result = execute_entity(
                    "DELETE FROM symbol_search_fts WHERE rowid=(SELECT rowid FROM symbols WHERE entity_id=?);",
                    identity_values);
            if (entity_result)
                entity_result = execute_entity(
                    "INSERT INTO symbol_search_fts(rowid,name,global_text) "
                    "SELECT rowid,name,global_search_text FROM symbols WHERE entity_id=?;",
                    identity_values);
        } else if (event.event_type == "DataObjectStateChanged") {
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
        } else if (event.event_type == "DataObjectRemoved") {
            const std::vector<SqliteParameter> values{field("id")};
            entity_result = execute_entity(
                "DELETE FROM data_object_string_search_fts WHERE rowid="
                "(SELECT rowid FROM data_objects WHERE entity_id=? AND string_value=1 "
                "AND (display<>'' OR value<>''));",
                values);
            if (entity_result)
                entity_result = execute_entity("DELETE FROM data_objects WHERE entity_id=?;", values);
        } else if (event.event_type == "TypeRemoved") {
            const std::vector<std::string> values{field("id")};
            entity_result = execute_entity("DELETE FROM data_types WHERE entity_id=?;", values);
        } else if (event.event_type == "TypeFileRemoved") {
            const std::vector<std::string> values{field("id")};
            entity_result = execute_entity("DELETE FROM data_type_files WHERE entity_id=?;", values);
        } else if (event.event_type == "TypeStateChanged") {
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
        } else if (event.event_type == "TypeFileStateChanged") {
            const std::vector<SqliteParameter> values{
                field("id"), field("relative_path"), std::string{},
                sqlite_integer_or_text(std::to_string(event.global_sequence))};
            entity_result = execute_entity(
                "INSERT INTO data_type_files(entity_id,relative_path,payload,revision) VALUES(?,?,?,?) "
                "ON CONFLICT(entity_id) DO UPDATE SET relative_path=excluded.relative_path,payload=excluded.payload,"
                "revision=excluded.revision;",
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
            std::uint64_t object_schema{};
            std::uint64_t object_length{};
            const auto schema_text = migration_fields.at("object_schema_version");
            const auto length_text = migration_fields.at("object_byte_length");
            const auto [schema_end, schema_error] = std::from_chars(
                schema_text.data(), schema_text.data() + schema_text.size(), object_schema);
            const auto [length_end, length_error] = std::from_chars(
                length_text.data(), length_text.data() + length_text.size(), object_length);
            if (schema_error != std::errc{} || schema_end != schema_text.data() + schema_text.size() ||
                length_error != std::errc{} || length_end != length_text.data() + length_text.size() ||
                object_schema > std::numeric_limits<std::uint32_t>::max())
                return fail(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Project migration snapshot reference is malformed"));
            const std::vector<SqliteParameter> import_values{
                project_->value(), event_id, migration_fields.at("format_id"), migration_fields.at("source_name"),
                migration_fields.at("source_path"), migration_fields.at("source_snapshot_id"),
                migration_fields.at("object_namespace"), migration_fields.at("object_sha256"),
                sqlite_integer_or_text(std::to_string(object_schema)),
                sqlite_integer_or_text(std::to_string(object_length)), migration_fields.at("entity_counts_json"),
                migration_fields.at("source_metadata_json"),
                sqlite_integer_or_text(std::to_string(event.global_sequence))};
            entity_result = execute_entity(
                "INSERT INTO migration_imports(project_id,event_id,format_id,source_name,source_path,source_snapshot_id,"
                "object_namespace,object_sha256,object_schema_version,object_byte_length,entity_counts_json,"
                "source_metadata_json,sequence) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?) ON CONFLICT(event_id) DO UPDATE SET "
                "format_id=excluded.format_id,source_name=excluded.source_name,source_path=excluded.source_path,"
                "source_snapshot_id=excluded.source_snapshot_id,object_namespace=excluded.object_namespace,"
                "object_sha256=excluded.object_sha256,object_schema_version=excluded.object_schema_version,"
                "object_byte_length=excluded.object_byte_length,entity_counts_json=excluded.entity_counts_json,"
                "source_metadata_json=excluded.source_metadata_json,sequence=excluded.sequence;",
                import_values);
            if (entity_result)
                entity_result = persist_migration_snapshot(event, migration_fields, object_schema, object_length);
        }
        if (!entity_result)
            return fail(entity_result.error());
        if (const auto indexed = update_current_query_indices(event); !indexed)
            return fail(indexed.error());

        return {};
    }

    /// Advances the small address/entity indexes used by revision-pinned typed query pages.
    /// @param event Current-state event whose reducer already updated its SQLite materialization in this transaction.
    /// @return Success after the exact event pointer is indexed, or a validation/SQLite diagnostic.
    [[nodiscard]] core::Result<void> update_current_query_indices(const core::events::EventEnvelope& event) {
        // The import snapshot owns its own typed projection table and does not masquerade as native per-entity events.
        if (event.event_type == "ProjectMigrationImported")
            return {};
        const auto fields = core::events::decode_fields(event.payload);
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
        if (event.event_type == "TypeRemoved" || event.event_type == "TypeFileRemoved") {
            const auto removed = execute(
                "DELETE FROM current_entity_events WHERE project_id=? AND aggregate_kind=? AND entity_id=?;",
                {project_->value(), event.aggregate_kind, event.aggregate_id});
            if (!removed)
                return removed;
            if (event.event_type == "TypeRemoved") {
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
                return execute("DELETE FROM current_type_file_members WHERE project_id=? AND type_id=?;",
                               {project_->value(), event.aggregate_id});
            }
            return execute("DELETE FROM current_type_file_members WHERE project_id=? AND file_id=?;",
                           {project_->value(), event.aggregate_id});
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

        const bool function_event = event.event_type == "FunctionStateChanged";
        const bool direct_instruction_event = event.event_type == "ListingStateChanged";
        if (function_event &&
            (event.schema_version != core::events::function_event_schema_version ||
             !core::events::has_supported_function_event_fields_v3(fields)))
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
            (event.schema_version != core::events::memory_event_schema_version ||
             !core::events::has_supported_memory_event_fields_v2(fields)))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Memory event schema or field set is unsupported"));
        if (event.event_type == "SymbolStateChanged" &&
            (event.schema_version != core::events::symbol_event_schema_version ||
             !core::events::has_supported_symbol_event_fields_v3(fields)))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Symbol event schema or field set is unsupported"));
        if (event.event_type == "TypeStateChanged" &&
            (event.schema_version != core::events::type_event_schema_version ||
             !core::events::has_supported_type_event_fields_v2(fields)))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Type event schema or field set is unsupported"));
        const bool indexed_entity_event = function_event || direct_instruction_event ||
                                          event.event_type == "MemoryStateChanged" ||
                                          event.event_type == "DataObjectStateChanged" ||
                                          event.event_type == "SymbolStateChanged" ||
                                          event.event_type == "TypeStateChanged" ||
                                          event.event_type == "TypeFileStateChanged";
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
            // Replace only this type's search rows inside the same event transaction, keeping indexed matches aligned
            // with the authoritative current-entity pointer.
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
                if (kind == "union")
                    return "union";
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
            const auto type_path = field("path");
            const auto type_comment = field("comment");
            const auto kind = field("kind");
            const auto type_size = field("size");
            const auto field_count = parse_offset(field("field_count"));
            if (!field_count || *field_count > fields.size())
                return std::unexpected(!field_count ? field_count.error()
                                                    : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                        "Type search field count exceeds its event fields"));
            const auto insert_document = [&](std::string_view result_id, std::string_view category,
                                             std::string_view name, std::string_view name_space,
                                             std::string_view parent_name, std::string_view source_path,
                                             std::string_view field_type_id, const std::string& search_text)
                -> core::Result<void> {
                if (const auto inserted = execute(
                        "INSERT INTO data_type_search_documents(project_id,type_id,result_id,event_id,category,name,"
                        "namespace,parent_name,type_path,field_type_id,search_text) VALUES(?,?,?,?,?,?,?,?,?,?,?);",
                        {project_->value(), entity_id, std::string{result_id}, event.event_id.value(),
                         std::string{category}, std::string{name}, std::string{name_space},
                         std::string{parent_name}, std::string{source_path}, std::string{field_type_id}, search_text});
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
                                                       {}, type_path, {}, type_search_text);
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
                                                           type_name, type_path, field_type_id, field_search_text);
                    !inserted)
                    return inserted;
            }
        }

        if (function_event) {
            const auto space = field("space");
            const auto name = field("name");
            const auto name_space = field("namespace");
            const auto has_signature = field("has_signature");
            const auto signature_id = field("signature_id");
            const auto entry = parse_offset(field("entry"));
            const auto end = parse_offset(field("end"));
            if (space.empty() || name.empty() || !entry || !end)
                return std::unexpected(!entry ? entry.error()
                                             : !end ? end.error()
                                                    : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                        "Function query index is missing its address or name"));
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
                    "INSERT INTO function_current_by_name(project_id,entity_id,name,namespace,event_id,sequence_key) "
                    "VALUES(?,?,?,?,?,?);",
                    {project_->value(), entity_id, name, name_space, event.event_id.value(),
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
        if (event.event_type == "TypeFileStateChanged") {
            const auto member_count = parse_offset(field("type_count"));
            if (!member_count || *member_count > fields.size())
                return std::unexpected(!member_count ? member_count.error()
                                                     : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                         "Type-file member count exceeds its event fields"));
            if (const auto cleared = execute(
                    "DELETE FROM current_type_file_members WHERE project_id=? AND file_id=?;",
                    {project_->value(), entity_id});
                !cleared)
                return cleared;
            for (std::uint64_t index = 0U; index < *member_count; ++index) {
                const auto member_id = field("type." + std::to_string(index));
                if (member_id.empty())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Type-file event is missing a member identity"));
                if (const auto inserted = execute(
                        "INSERT INTO current_type_file_members(project_id,file_id,ordinal,type_id) VALUES(?,?,?,?);",
                        {project_->value(), entity_id, static_cast<std::int64_t>(index), member_id});
                    !inserted)
                    return inserted;
            }
            return {};
        }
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

    /// Confirms this checkpoint uses active reducers and exactly matches verified current listing objects.
    /// @param checkpoint Persisted metadata selected by checkpoint_state.
    /// @return True only when versions and all active immutable object references agree; false selects a rebuild.
    [[nodiscard]] core::Result<bool> checkpoint_state_is_current(
        const core::contracts::ProjectionCheckpoint& checkpoint) const override {
        if (!connection_ || !project_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite projection store is not open"));
        if (checkpoint.project != *project_ || checkpoint.schema_version != format_versions::sqlite_projection_schema ||
            checkpoint.resolver_version != format_versions::sqlite_projection_resolver)
            return false;
        const auto manifest_identity = current_object_manifest_identity(true);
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
        static constexpr std::array<std::string_view, 34> derived_tables{
            "projection_checkpoint", "applied_events", "event_history", "event_history_fts_v2_keys",
            "event_history_fts_v2", "instructions", "listing_chunk_scopes", "listing_scopes", "listing_chunks",
            "listing_active_publications", "listing_instruction_overlays", "functions", "memory_regions", "symbols",
            "symbol_search_fts", "analysis_runs", "migration_imports", "migration_entities",
            "data_object_string_search_fts", "data_objects", "data_types",
            "data_type_files",
            "data_type_search_documents", "data_type_search_fts", "reference_scope_heads",
            "reference_set_parts", "references_projection",
            "current_entity_events", "function_current_by_entry", "function_current_by_range",
            "function_current_by_name", "function_current_prototypes",
            "current_type_file_members", "instruction_current_by_address"};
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
        if (row[1] == "TypeStateChanged" &&
            *schema_version != core::events::type_event_schema_version)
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
            "InstructionOverrideChanged",
            "ListingChunkPublished", "ListingChunkUnpublished", "AnalyzerReferenceSetPart",
            "AnalyzerReferenceSetManifest",
            "FunctionStateChanged", "SymbolStateChanged", "TypeStateChanged",
            "TypeFileStateChanged", "TypeRemoved", "TypeFileRemoved", "AnalysisRunStateChanged",
            "ProjectMigrationImported"};
        return event_type == core::events::analyzer_reference_set_state_changed_event_type ||
               event_type == core::events::analyzer_reference_set_part_event_type ||
               event_type == core::events::analyzer_reference_set_manifest_event_type ||
               std::ranges::find(event_types, event_type) != event_types.end();
    }

    /// Returns a stable payload schema label before any bytes cross the RPC boundary.
    /// @param event_type Exact event spelling persisted in the authoritative envelope.
    /// @return A known payload codec or `opaque` for event kinds without a registered decoder.
    [[nodiscard]] static std::string history_payload_encoding(std::string_view event_type) {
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
            const auto decoded = core::events::decode_fields(payload);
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
            const auto decoded = core::events::decode_fields(payload);
            fields.reserve(decoded.size());
            for (const auto& [key, value] : decoded)
                fields.push_back(EventHistoryField{key, value});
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
            "format_id", "source_name",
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
            {"TypeStateChanged", "Update data type"},
            {"TypeFileStateChanged", "Update type file"},
            {"TypeRemoved", "Remove data type"},
            {"TypeFileRemoved", "Remove type file"},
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
        if (value(previous_fields, "file_id") != value(fields, "file_id"))
            add_change("Changed its generated type-file association");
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
            const auto semantics = field("replacement_semantics");
            if (semantics == "replace_producer_scope")
                description += ". This replaces the producer's prior visible candidate claims in that scope.";
            else if (semantics == "add_candidate")
                description += ". This adds a visible candidate while retaining other candidate claims.";
            else
            description += ". The recorded replacement semantics are unsupported by this presenter.";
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
        } else if (event.event_type == "TypeStateChanged") {
            description = describe_type_snapshot(fields, previous_type_fields, previous_type_was_removed);
        } else if (event.event_type == "TypeFileStateChanged") {
            description = "Updated the generated type-file binding" + named(readable_field("relative_path"));
            const auto types = count_phrase(field("type_count"), "data type", "data types");
            if (!types.empty())
                description += " to include " + types;
            description += ".";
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
        } else if (event.event_type == "TypeFileRemoved") {
            description = "Removed a generated type-file binding from the project. "
                           "Its historical event remains in the project log.";
        } else if (event.event_type == "ProjectMigrationImported") {
            const auto source_name = readable_field("source_name");
            const auto format_id = readable_field("format_id");
            description = "Imported a validated project snapshot";
            if (!source_name.empty())
                description += " from \"" + source_name + "\"";
            if (!format_id.empty())
                description += " using " + format_id;
            description += ". Normalized entities remain available in the migration projection and immutable snapshot.";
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
    /// SQLite connection used to read and persist the current projection.
    std::shared_ptr<SqliteConnection> connection_;
    /// Project identity that scopes this value or operation.
    std::optional<core::ProjectId> project_;
    /// Last committed projection sequence cached between single-writer SQLite batch transactions.
    mutable core::Revision checkpoint_revision_;
    /// Active immutable listing-manifest identity cached until a publication event changes the manifest.
    mutable std::string object_manifest_identity_{empty_object_manifest_identity()};
};

} // namespace recode::runtime::storage
