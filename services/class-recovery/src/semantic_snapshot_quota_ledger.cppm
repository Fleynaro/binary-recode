// Module purpose: This module keeps a small SQLite projection of immutable semantic snapshot generations and their
// aggregate byte quota. It replaces repeated repository-wide quota scans with indexed lookups, imports legacy file
// generations in one bounded-memory pass, and journals the file-store transitions that must survive process crashes.
module;

#include <sqlite3.h>

export module recode.service.class_recovery.snapshot_quota_ledger;

import std;
import recode.core.diagnostics;

namespace recode::services::class_recovery::snapshot_quota_detail {

/// Closes one SQLite connection after its transaction and statements have released their resources.
struct DatabaseCloser final {
    /// Releases the SQLite connection handle and lets SQLite finish deferred cleanup.
    /// @param database Connection handle owned by a unique pointer.
    void operator()(sqlite3* database) const noexcept {
        if (database)
            sqlite3_close_v2(database);
    }
};

/// Finalizes one SQLite statement before its owning connection is closed.
struct StatementCloser final {
    /// Finalizes one prepared SQL statement.
    /// @param statement Statement handle owned by a unique pointer.
    void operator()(sqlite3_stmt* statement) const noexcept {
        if (statement)
            sqlite3_finalize(statement);
    }
};

using Database = std::unique_ptr<sqlite3, DatabaseCloser>;
using Statement = std::unique_ptr<sqlite3_stmt, StatementCloser>;

/// Opens the ledger database without copying or retaining any snapshot payload.
/// @param path Filesystem path of the per-repository SQLite metadata projection.
/// @param read_only True when the caller only needs a consistent readiness/query check.
/// @return Connection with a bounded busy timeout or a sanitized storage error.
[[nodiscard]] recode::core::Result<Database> open_database(const std::filesystem::path& path, bool read_only) {
    using recode::core::Error;
    const auto utf8_path = path.u8string();
    const std::string database_path{reinterpret_cast<const char*>(utf8_path.data()), utf8_path.size()};
    sqlite3* raw_database{};
    const int flags = read_only ? SQLITE_OPEN_READONLY | SQLITE_OPEN_FULLMUTEX
                                : SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX;
    const int open_result = sqlite3_open_v2(database_path.c_str(), &raw_database, flags, nullptr);
    Database database{raw_database};
    if (open_result != SQLITE_OK)
        return std::unexpected(Error::make(recode::core::DiagnosticCode::resource_unavailable,
                                           "Semantic snapshot quota index could not be opened"));
    if (sqlite3_busy_timeout(database.get(), 5000) != SQLITE_OK)
        return std::unexpected(Error::make(recode::core::DiagnosticCode::resource_unavailable,
                                           "Semantic snapshot quota index lock timeout could not be configured"));
    if (sqlite3_exec(database.get(), "PRAGMA cache_size=-2048; PRAGMA temp_store=FILE;", nullptr, nullptr,
                     nullptr) != SQLITE_OK)
        return std::unexpected(Error::make(recode::core::DiagnosticCode::resource_unavailable,
                                           "Semantic snapshot quota index resource bounds could not be configured"));
    if (!read_only && sqlite3_exec(database.get(), "PRAGMA journal_mode=DELETE; PRAGMA synchronous=FULL;", nullptr,
                                  nullptr, nullptr) != SQLITE_OK)
        return std::unexpected(Error::make(recode::core::DiagnosticCode::resource_unavailable,
                                           "Semantic snapshot quota index durability could not be configured"));
    return database;
}

/// Executes one fixed schema or transaction command and hides SQLite paths and SQL text from diagnostics.
/// @param database Open connection that owns the statement execution.
/// @param sql Null-terminated SQL command selected by the module, never caller input.
/// @return Success when SQLite completed the command.
/// @errors Returns resource_unavailable on storage or database failure.
[[nodiscard]] recode::core::Result<void> execute(sqlite3* database, std::string_view sql) {
    const std::string terminated_sql{sql};
    if (sqlite3_exec(database, terminated_sql.c_str(), nullptr, nullptr, nullptr) != SQLITE_OK)
        return std::unexpected(recode::core::Error::make(
            recode::core::DiagnosticCode::resource_unavailable,
            "Semantic snapshot quota index operation failed"));
    return {};
}

/// Prepares one bounded SQL statement used for indexed metadata operations.
/// @param database Open connection that owns the resulting statement.
/// @param sql Fixed parameterized SQL text selected by the module.
/// @return Finalizable prepared statement or a sanitized storage diagnostic.
[[nodiscard]] recode::core::Result<Statement> prepare(sqlite3* database, std::string_view sql) {
    sqlite3_stmt* raw_statement{};
    if (sqlite3_prepare_v2(database, sql.data(), static_cast<int>(sql.size()), &raw_statement, nullptr) != SQLITE_OK)
        return std::unexpected(recode::core::Error::make(
            recode::core::DiagnosticCode::resource_unavailable,
            "Semantic snapshot quota index query could not be prepared"));
    return Statement{raw_statement};
}

/// Binds one locator string without retaining a pointer into the caller's temporary storage.
/// @param statement Prepared statement with a text parameter at the requested index.
/// @param index One-based SQLite bind parameter index.
/// @param value Canonical SHA-256 locator, never an arbitrary filesystem path.
/// @return Success when SQLite copied the value.
[[nodiscard]] recode::core::Result<void> bind_text(sqlite3_stmt* statement, int index, std::string_view value) {
    // SQLite interprets a null pointer as SQL NULL even when the requested length is zero. Bind an actual empty
    // string so the first keyset page (`locator > ''`) has the same semantics as every later continuation.
    const char* data = value.empty() ? "" : value.data();
    if (sqlite3_bind_text(statement, index, data, static_cast<int>(value.size()), SQLITE_TRANSIENT) != SQLITE_OK)
        return std::unexpected(recode::core::Error::make(
            recode::core::DiagnosticCode::resource_unavailable,
            "Semantic snapshot quota index parameter could not be bound"));
    return {};
}

/// Binds one signed metadata scalar after callers have checked its nonnegative byte-count range.
/// @param statement Prepared statement with an integer parameter at the requested index.
/// @param index One-based SQLite bind parameter index.
/// @param value Signed scalar already proven representable in SQLite's INTEGER domain.
/// @return Success when SQLite copied the scalar.
[[nodiscard]] recode::core::Result<void> bind_integer(sqlite3_stmt* statement, int index, std::int64_t value) {
    if (sqlite3_bind_int64(statement, index, value) != SQLITE_OK)
        return std::unexpected(recode::core::Error::make(
            recode::core::DiagnosticCode::resource_unavailable,
            "Semantic snapshot quota index integer could not be bound"));
    return {};
}

/// Owns one SQLite transaction and rolls it back on every early return.
/// This keeps generation rows, quota totals, and the recovery journal in one atomic metadata change.
class Transaction final {
public:
    /// Starts a write transaction so quota reservations serialize before metadata is changed.
    /// @param database Connection that remains alive for the complete transaction lifetime.
    /// @return Active rollback-on-destruction guard.
    /// @errors Returns resource_unavailable if SQLite cannot acquire the write transaction.
    [[nodiscard]] static recode::core::Result<Transaction> begin(sqlite3* database) {
        auto begun = execute(database, "BEGIN IMMEDIATE");
        if (!begun)
            return std::unexpected(begun.error());
        return Transaction{database};
    }

    /// Rolls back an unfinished transaction before releasing the ledger connection.
    ~Transaction() {
        if (active_)
            sqlite3_exec(database_, "ROLLBACK", nullptr, nullptr, nullptr);
    }

    /// Disallows copying the connection-bound transaction lifetime.
    Transaction(const Transaction&) = delete;
    /// Disallows copy assignment because the transaction has exactly one rollback owner.
    Transaction& operator=(const Transaction&) = delete;

    /// Transfers the unique rollback responsibility to a Result value.
    /// @param other Active transaction guard whose connection and state become owned by this instance.
    Transaction(Transaction&& other) noexcept
        : database_(std::exchange(other.database_, nullptr)), active_(std::exchange(other.active_, false)) {}

    /// Commits all staged index mutations and disables destructor rollback on success.
    /// @return Success after SQLite has atomically committed the transaction.
    /// @errors Returns resource_unavailable while leaving rollback enabled if commit fails.
    [[nodiscard]] recode::core::Result<void> commit() {
        auto committed = execute(database_, "COMMIT");
        if (committed)
            active_ = false;
        return committed;
    }

private:
    /// Creates the guard only after BEGIN IMMEDIATE has succeeded.
    /// @param database Connection whose transaction is owned by this object.
    explicit Transaction(sqlite3* database) : database_(database), active_(true) {}

    /// Connection remains owned by the caller and outlives this guard.
    sqlite3* database_{};
    /// True until commit succeeds or destructor rolls the transaction back.
    bool active_{};
};

} // namespace recode::services::class_recovery::snapshot_quota_detail

export namespace recode::services::class_recovery {

/// Distinguishes a reserved write from a complete or retiring immutable generation.
enum class SnapshotQuotaGenerationState : std::uint8_t {
    reserved = 0,
    committed = 1,
    deleting = 2,
};

/// Describes one indexed artifact without loading its encoded snapshot bytes.
struct SnapshotQuotaGeneration final {
    /// Exact encoded payload size included in the aggregate repository quota.
    std::uint64_t snapshot_bytes{};
    /// Current durable publication phase used for crash recovery.
    SnapshotQuotaGenerationState state{SnapshotQuotaGenerationState::committed};
};

/// One small ordered range of quota-indexed snapshot generations.
struct SnapshotQuotaGenerationPage final {
    /// Content-addressed locators in strict lexical order, with no snapshot payload bytes loaded.
    std::vector<std::pair<std::string, SnapshotQuotaGeneration>> entries;
    /// True when another bounded page follows this one.
    bool has_more{};
};

/// Describes the single filesystem mutation that may need reconciliation after a process exits.
struct SnapshotQuotaJournalEntry final {
    /// `publish` reserves quota before staging; `erase` keeps quota until its directory is removed.
    enum class Operation : std::uint8_t {
        publish = 1,
        erase = 2,
    };

    /// Kind of interrupted mutation to complete or roll back.
    Operation operation{Operation::publish};
    /// Content address of the affected immutable generation.
    std::string locator;
    /// Exact payload size associated with the reservation.
    std::uint64_t snapshot_bytes{};
    /// Safe repository-relative staging directory name for a pending publish.
    std::string staging_directory_name;
};

/// Reports the result of the one-time migration from directory enumeration to indexed quota accounting.
struct SnapshotQuotaInitialization final {
    /// True when this call imported the preexisting repository file tree.
    bool migrated_legacy_repository{};
    /// Filesystem entries examined during this initialization pass; zero after the first successful migration.
    std::uint64_t entries_scanned{};
    /// Content-addressed generations represented in the ledger after initialization.
    std::uint64_t generations_indexed{};
    /// Total counted snapshot and legacy-untracked bytes after initialization.
    std::uint64_t total_bytes{};
    /// Bytes from preexisting files that are not a managed snapshot generation.
    std::uint64_t legacy_untracked_bytes{};
};

/// Maintains an indexed per-repository quota ledger and a single-row write-ahead journal.
/// The caller must hold the repository's cross-process lock for every mutating method. This separation lets the file
/// store keep payloads in atomic generation directories while SQLite serializes O(1) quota lookups and recovery.
class SemanticSnapshotQuotaLedger final {
public:
    /// Associates one SQLite index with a caller-owned immutable snapshot repository.
    /// @param root_directory Existing repository root whose legacy generations may be imported on first use.
    explicit SemanticSnapshotQuotaLedger(std::filesystem::path root_directory)
        : root_directory_(std::move(root_directory)),
          database_path_(root_directory_ / database_file_name) {}

    /// Detects first-use migration or one journal entry left by an interrupted repository mutation.
    /// This check is read-only so callers can first hold a shared repository lock and upgrade only when necessary.
    /// @return True when an exclusive recovery/migration pass is required before normal reads.
    /// @errors Returns resource_unavailable for an unreadable or corrupt existing index.
    [[nodiscard]] recode::core::Result<bool> needs_initialization_or_recovery() const {
        std::error_code filesystem_error;
        if (!std::filesystem::exists(database_path_, filesystem_error)) {
            if (filesystem_error)
                return std::unexpected(index_error("Semantic snapshot quota index could not be inspected"));
            return true;
        }

        auto database = snapshot_quota_detail::open_database(database_path_, true);
        if (!database) {
            const auto database_size = std::filesystem::file_size(database_path_, filesystem_error);
            if (!filesystem_error && database_size == 0U)
                return true;
            return std::unexpected(database.error());
        }
        auto schema = snapshot_quota_detail::prepare(
            database->get(),
            "SELECT COUNT(*) FROM sqlite_master WHERE type='table' AND name='semantic_snapshot_store_state'");
        if (!schema)
            return std::unexpected(schema.error());
        if (sqlite3_step(schema->get()) != SQLITE_ROW)
            return std::unexpected(index_error("Semantic snapshot quota index schema could not be read"));
        if (sqlite3_column_int64(schema->get(), 0) == 0)
            return true;

        auto initialized = snapshot_quota_detail::prepare(
            database->get(),
            "SELECT schema_version, initialized FROM semantic_snapshot_store_state WHERE singleton=1");
        if (!initialized)
            return std::unexpected(initialized.error());
        const int state_result = sqlite3_step(initialized->get());
        if (state_result == SQLITE_DONE)
            return true;
        if (state_result != SQLITE_ROW)
            return std::unexpected(index_error("Semantic snapshot quota index state could not be read"));
        if (sqlite3_column_int(initialized->get(), 0) != schema_version)
            return std::unexpected(index_error("Semantic snapshot quota index schema version is unsupported"));
        if (sqlite3_column_int(initialized->get(), 1) == 0)
            return true;

        auto journal = snapshot_quota_detail::prepare(
            database->get(), "SELECT 1 FROM semantic_snapshot_store_journal WHERE singleton=1");
        if (!journal)
            return std::unexpected(journal.error());
        const int journal_result = sqlite3_step(journal->get());
        if (journal_result == SQLITE_ROW)
            return true;
        if (journal_result != SQLITE_DONE)
            return std::unexpected(index_error("Semantic snapshot quota journal could not be inspected"));
        return false;
    }

    /// Creates the fixed schema and imports the existing file tree once using a streaming directory walk.
    /// @param cancellation_probe Optional nonblocking callback polled every 256 migrated filesystem entries.
    /// @return Initialization and migration counters; a ready ledger returns zero scanned entries.
    /// @errors Returns cancelled, invalid_argument for unsupported/corrupt repository entries, or resource_unavailable
    ///         for SQLite, filesystem, arithmetic, or storage failures.
    [[nodiscard]] recode::core::Result<SnapshotQuotaInitialization> initialize_if_needed(
        const std::function<recode::core::Result<bool>()>& cancellation_probe = {}) const {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        auto database = snapshot_quota_detail::open_database(database_path_, false);
        if (!database)
            return std::unexpected(database.error());
        auto transaction = snapshot_quota_detail::Transaction::begin(database->get());
        if (!transaction)
            return std::unexpected(transaction.error());
        auto schema = create_schema(database->get());
        if (!schema)
            return std::unexpected(schema.error());

        auto state = snapshot_quota_detail::prepare(
            database->get(),
            "SELECT schema_version, initialized, total_bytes, legacy_untracked_bytes "
            "FROM semantic_snapshot_store_state WHERE singleton=1");
        if (!state)
            return std::unexpected(state.error());
        const int state_result = sqlite3_step(state->get());
        if (state_result == SQLITE_ROW) {
            if (sqlite3_column_int(state->get(), 0) != schema_version)
                return std::unexpected(index_error("Semantic snapshot quota index schema version is unsupported"));
            if (sqlite3_column_int(state->get(), 1) != 0) {
                SnapshotQuotaInitialization ready;
                ready.total_bytes = nonnegative_column(state->get(), 2);
                ready.legacy_untracked_bytes = nonnegative_column(state->get(), 3);
                if (has_invalid_nonnegative_column(ready.total_bytes) ||
                    has_invalid_nonnegative_column(ready.legacy_untracked_bytes))
                    return std::unexpected(index_error("Semantic snapshot quota index contains an invalid byte count"));
                auto committed = transaction->commit();
                if (!committed)
                    return std::unexpected(committed.error());
                return ready;
            }
        } else if (state_result != SQLITE_DONE) {
            return std::unexpected(index_error("Semantic snapshot quota index state could not be read"));
        }

        auto clear_partial = snapshot_quota_detail::execute(
            database->get(),
            "DELETE FROM semantic_snapshot_store_generations;"
            "DELETE FROM semantic_snapshot_store_journal;"
            "DELETE FROM semantic_snapshot_store_state;");
        if (!clear_partial)
            return std::unexpected(clear_partial.error());
        auto insert_state = snapshot_quota_detail::prepare(
            database->get(),
            "INSERT INTO semantic_snapshot_store_state(singleton,schema_version,initialized,total_bytes,"
            "legacy_untracked_bytes) VALUES(1,1,0,0,0)");
        if (!insert_state)
            return std::unexpected(insert_state.error());
        if (sqlite3_step(insert_state->get()) != SQLITE_DONE)
            return std::unexpected(index_error("Semantic snapshot quota index initialization row could not be created"));

        SnapshotQuotaInitialization migration;
        migration.migrated_legacy_repository = true;
        std::uint64_t generation_bytes{};
        std::uint64_t untracked_bytes{};
        std::uint64_t generations_indexed{};
        std::uint64_t entries_scanned{};
        auto insert_generation = snapshot_quota_detail::prepare(
            database->get(),
            "INSERT INTO semantic_snapshot_store_generations(locator,snapshot_bytes,state) VALUES(?1,?2,1)");
        if (!insert_generation)
            return std::unexpected(insert_generation.error());

        std::error_code filesystem_error;
        std::filesystem::recursive_directory_iterator entry{
            root_directory_, std::filesystem::directory_options::none, filesystem_error};
        const std::filesystem::recursive_directory_iterator end;
        if (filesystem_error)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Legacy semantic snapshot repository could not be enumerated"));
        constexpr std::uint64_t cancellation_poll_interval{256U};
        while (entry != end) {
            if (entries_scanned % cancellation_poll_interval == 0U && cancellation_probe) {
                const auto cancelled = cancellation_probe();
                if (!cancelled)
                    return std::unexpected(cancelled.error());
                if (*cancelled)
                    return std::unexpected(Error::make(
                        DiagnosticCode::cancelled,
                        "Semantic snapshot quota-index migration was cancelled during repository enumeration"));
            }
            const auto status = entry->symlink_status(filesystem_error);
            if (filesystem_error)
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "Legacy semantic snapshot entry could not be inspected"));
            if (std::filesystem::is_symlink(status))
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Semantic snapshot repository cannot contain symbolic links"));

            const auto relative = entry->path().lexically_relative(root_directory_);
            if (entry.depth() == 0 && std::filesystem::is_directory(status)) {
                const auto name = entry->path().filename().string();
                if (is_valid_locator(name)) {
                    const auto snapshot_path = entry->path() / snapshot_file_name;
                    std::error_code snapshot_error;
                    const auto snapshot_status = std::filesystem::symlink_status(snapshot_path, snapshot_error);
                    if (!snapshot_error && std::filesystem::is_regular_file(snapshot_status)) {
                        const auto bytes = std::filesystem::file_size(snapshot_path, snapshot_error);
                        if (snapshot_error || !add_bytes(generation_bytes, bytes))
                            return std::unexpected(index_error("Legacy snapshot byte total is unavailable"));
                        auto& statement = insert_generation.value();
                        const auto bound_locator = snapshot_quota_detail::bind_text(statement.get(), 1, name);
                        const auto bound_bytes = snapshot_quota_detail::bind_integer(
                            statement.get(), 2, static_cast<std::int64_t>(bytes));
                        if (!bound_locator || !bound_bytes || sqlite3_step(statement.get()) != SQLITE_DONE)
                            return std::unexpected(index_error("Legacy snapshot generation could not be indexed"));
                        ++generations_indexed;
                        sqlite3_reset(statement.get());
                        sqlite3_clear_bindings(statement.get());
                    }
                }
            }

            if (std::filesystem::is_regular_file(status) && !is_index_database_artifact(entry->path())) {
                const bool indexed_payload = is_legacy_snapshot_payload(relative);
                if (!indexed_payload) {
                    const auto bytes = entry->file_size(filesystem_error);
                    if (filesystem_error || !add_bytes(untracked_bytes, bytes))
                        return std::unexpected(index_error("Legacy untracked repository byte total is unavailable"));
                }
            }
            entry.increment(filesystem_error);
            if (filesystem_error)
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "Legacy semantic snapshot enumeration was interrupted"));
            if (entries_scanned != std::numeric_limits<std::uint64_t>::max())
                ++entries_scanned;
        }

        if (generation_bytes > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) - untracked_bytes)
            return std::unexpected(index_error("Legacy semantic snapshot repository byte total exceeds SQLite limits"));
        const auto total_bytes = generation_bytes + untracked_bytes;
        auto update_state = snapshot_quota_detail::prepare(
            database->get(),
            "UPDATE semantic_snapshot_store_state SET initialized=1,total_bytes=?1,legacy_untracked_bytes=?2 "
            "WHERE singleton=1");
        if (!update_state)
            return std::unexpected(update_state.error());
        if (!bind_unsigned(update_state->get(), 1, total_bytes) ||
            !bind_unsigned(update_state->get(), 2, untracked_bytes) ||
            sqlite3_step(update_state->get()) != SQLITE_DONE)
            return std::unexpected(index_error("Legacy semantic snapshot quota total could not be recorded"));
        auto committed = transaction->commit();
        if (!committed)
            return std::unexpected(committed.error());
        migration.entries_scanned = entries_scanned;
        migration.generations_indexed = generations_indexed;
        migration.total_bytes = total_bytes;
        migration.legacy_untracked_bytes = untracked_bytes;
        return migration;
    }

    /// Returns the indexed total without enumerating generation directories.
    /// @return Aggregate committed plus reserved snapshot payload bytes and legacy untracked bytes.
    [[nodiscard]] recode::core::Result<std::uint64_t> total_bytes() const {
        auto database = snapshot_quota_detail::open_database(database_path_, true);
        if (!database)
            return std::unexpected(database.error());
        auto statement = snapshot_quota_detail::prepare(
            database->get(),
            "SELECT total_bytes FROM semantic_snapshot_store_state WHERE singleton=1 AND initialized=1");
        if (!statement)
            return std::unexpected(statement.error());
        if (sqlite3_step(statement->get()) != SQLITE_ROW)
            return std::unexpected(index_error("Semantic snapshot quota total is unavailable"));
        const auto bytes = nonnegative_column(statement->get(), 0);
        if (has_invalid_nonnegative_column(bytes))
            return std::unexpected(index_error("Semantic snapshot quota total is invalid"));
        return bytes;
    }

    /// Performs an O(1) read-only probe without triggering legacy directory migration or journal repair.
    /// @return True when an already-initialized quota index contains at least one candidate generation row.
    [[nodiscard]] recode::core::Result<bool> has_indexed_generations_if_initialized() const {
        std::error_code filesystem_error;
        const bool index_exists = std::filesystem::exists(database_path_, filesystem_error);
        if (filesystem_error)
            return std::unexpected(index_error("Semantic snapshot quota index could not be inspected"));
        if (!index_exists)
            return false;
        auto database = snapshot_quota_detail::open_database(database_path_, true);
        if (!database)
            return std::unexpected(database.error());
        auto schema = snapshot_quota_detail::prepare(
            database->get(),
            "SELECT 1 FROM sqlite_master WHERE type='table' AND name='semantic_snapshot_store_state' LIMIT 1");
        if (!schema)
            return std::unexpected(schema.error());
        const int schema_row = sqlite3_step(schema->get());
        if (schema_row == SQLITE_DONE)
            return false;
        if (schema_row != SQLITE_ROW)
            return std::unexpected(index_error("Semantic snapshot quota schema probe failed"));
        auto state = snapshot_quota_detail::prepare(
            database->get(), "SELECT initialized FROM semantic_snapshot_store_state WHERE singleton=1");
        if (!state)
            return std::unexpected(state.error());
        const int state_row = sqlite3_step(state->get());
        if (state_row == SQLITE_DONE)
            return false;
        if (state_row != SQLITE_ROW)
            return std::unexpected(index_error("Semantic snapshot quota initialization probe failed"));
        if (sqlite3_column_int(state->get(), 0) != 1)
            return false;
        auto generations = snapshot_quota_detail::prepare(
            database->get(), "SELECT EXISTS(SELECT 1 FROM semantic_snapshot_store_generations LIMIT 1)");
        if (!generations)
            return std::unexpected(generations.error());
        if (sqlite3_step(generations->get()) != SQLITE_ROW)
            return std::unexpected(index_error("Semantic snapshot generation-existence probe failed"));
        const int exists = sqlite3_column_int(generations->get(), 0);
        if (exists != 0 && exists != 1)
            return std::unexpected(index_error("Semantic snapshot generation-existence result is invalid"));
        return exists == 1;
    }

    /// Looks up one content locator through the primary-key index without reading its payload.
    /// @param locator Validated stable SHA-256 content locator.
    /// @return Generation size and state when indexed, otherwise no value.
    [[nodiscard]] recode::core::Result<std::optional<SnapshotQuotaGeneration>> find_generation(
        std::string_view locator) const {
        auto database = snapshot_quota_detail::open_database(database_path_, true);
        if (!database)
            return std::unexpected(database.error());
        auto statement = snapshot_quota_detail::prepare(
            database->get(),
            "SELECT snapshot_bytes,state FROM semantic_snapshot_store_generations WHERE locator=?1");
        if (!statement)
            return std::unexpected(statement.error());
        auto bound = snapshot_quota_detail::bind_text(statement->get(), 1, locator);
        if (!bound)
            return std::unexpected(bound.error());
        const int row = sqlite3_step(statement->get());
        if (row == SQLITE_DONE)
            return std::optional<SnapshotQuotaGeneration>{};
        if (row != SQLITE_ROW)
            return std::unexpected(index_error("Semantic snapshot generation index lookup failed"));
        const auto bytes = nonnegative_column(statement->get(), 0);
        if (has_invalid_nonnegative_column(bytes))
            return std::unexpected(index_error("Semantic snapshot generation size is invalid"));
        const int state = sqlite3_column_int(statement->get(), 1);
        if (state < 0 || state > 2)
            return std::unexpected(index_error("Semantic snapshot generation state is invalid"));
        return std::optional<SnapshotQuotaGeneration>{SnapshotQuotaGeneration{
            bytes, static_cast<SnapshotQuotaGenerationState>(state)}};
    }

    /// Reads a bounded keyset page from the quota index for background reachability reconciliation.
    /// @param after_locator Exclusive lexical cursor; empty starts from the first indexed locator.
    /// @param limit Maximum returned rows, restricted to a small maintenance batch.
    /// @return Ordered locator/state metadata only; encoded snapshot files remain on disk.
    [[nodiscard]] recode::core::Result<SnapshotQuotaGenerationPage> generation_page(
        std::string_view after_locator, std::uint32_t limit = 64U) const {
        if (after_locator.size() > 128U || limit == 0U || limit > 256U)
            return std::unexpected(index_error("Semantic snapshot locator page is outside its bounds"));
        auto database = snapshot_quota_detail::open_database(database_path_, true);
        if (!database)
            return std::unexpected(database.error());
        auto statement = snapshot_quota_detail::prepare(
            database->get(),
            "SELECT locator,snapshot_bytes,state FROM semantic_snapshot_store_generations "
            "WHERE locator>?1 ORDER BY locator LIMIT ?2");
        if (!statement)
            return std::unexpected(statement.error());
        const auto bound_locator = snapshot_quota_detail::bind_text(statement->get(), 1, after_locator);
        const auto bound_limit = snapshot_quota_detail::bind_integer(statement->get(), 2,
                                                                      static_cast<std::int64_t>(limit) + 1);
        if (!bound_locator || !bound_limit)
            return std::unexpected(!bound_locator ? bound_locator.error() : bound_limit.error());

        SnapshotQuotaGenerationPage page;
        page.entries.reserve(limit);
        while (true) {
            const int result = sqlite3_step(statement->get());
            if (result == SQLITE_DONE)
                break;
            if (result != SQLITE_ROW)
                return std::unexpected(index_error("Semantic snapshot locator page query failed"));
            if (page.entries.size() == limit) {
                page.has_more = true;
                break;
            }
            const auto* locator_text = reinterpret_cast<const char*>(sqlite3_column_text(statement->get(), 0));
            const int locator_length = sqlite3_column_bytes(statement->get(), 0);
            const auto bytes = nonnegative_column(statement->get(), 1);
            const int state = sqlite3_column_int(statement->get(), 2);
            if (!locator_text || locator_length <= 0 || locator_length > 128 ||
                has_invalid_nonnegative_column(bytes) || state < 0 || state > 2)
                return std::unexpected(index_error("Semantic snapshot locator page contains an invalid row"));
            page.entries.emplace_back(
                std::string{locator_text, static_cast<std::size_t>(locator_length)},
                SnapshotQuotaGeneration{bytes, static_cast<SnapshotQuotaGenerationState>(state)});
        }
        return page;
    }

    /// Atomically reserves quota and records a pending publish before any staging file is created.
    /// @param locator Stable content address of the requested snapshot.
    /// @param snapshot_bytes Exact payload size that will be staged and committed.
    /// @param maximum_store_bytes Configured aggregate quota enforced against the indexed total.
    /// @param staging_directory_name Safe basename that recovery may remove if publication never renames it.
    /// @return Success when the quota reservation and journal row are durably committed.
    /// @errors Returns resource_unavailable when the aggregate quota is full, conflict for duplicate/in-progress
    ///         locator state, and resource_unavailable for SQLite or range failures.
    [[nodiscard]] recode::core::Result<void> reserve_publish(
        std::string_view locator, std::uint64_t snapshot_bytes, std::uint64_t maximum_store_bytes,
        std::string_view staging_directory_name) const {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        auto database = snapshot_quota_detail::open_database(database_path_, false);
        if (!database)
            return std::unexpected(database.error());
        auto transaction = snapshot_quota_detail::Transaction::begin(database->get());
        if (!transaction)
            return std::unexpected(transaction.error());
        auto state = read_state(database->get());
        if (!state)
            return std::unexpected(state.error());
        if (!state->initialized)
            return std::unexpected(index_error("Semantic snapshot quota index was not initialized"));
        constexpr auto sqlite_maximum = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (maximum_store_bytes > sqlite_maximum || snapshot_bytes > sqlite_maximum - state->total_bytes ||
            state->total_bytes > maximum_store_bytes ||
            snapshot_bytes > maximum_store_bytes - state->total_bytes)
            return std::unexpected(Error::make(
                DiagnosticCode::resource_unavailable,
                "Semantic snapshot repository exceeds its configured disk budget",
                "Increase the repository limit or erase obsolete immutable snapshot generations."));
        auto pending = read_journal(database->get());
        if (!pending)
            return std::unexpected(pending.error());
        if (*pending)
            return std::unexpected(Error::make(DiagnosticCode::conflict,
                                               "Another semantic snapshot mutation requires recovery"));
        auto existing = select_generation(database->get(), locator);
        if (!existing)
            return std::unexpected(existing.error());
        if (*existing)
            return std::unexpected(Error::make(DiagnosticCode::conflict,
                                               "Semantic snapshot generation is already indexed"));

        auto insert_generation = snapshot_quota_detail::prepare(
            database->get(),
            "INSERT INTO semantic_snapshot_store_generations(locator,snapshot_bytes,state) VALUES(?1,?2,0)");
        if (!insert_generation)
            return std::unexpected(insert_generation.error());
        auto bound_locator = snapshot_quota_detail::bind_text(insert_generation->get(), 1, locator);
        auto bound_bytes = bind_unsigned(insert_generation->get(), 2, snapshot_bytes);
        if (!bound_locator || !bound_bytes || sqlite3_step(insert_generation->get()) != SQLITE_DONE)
            return std::unexpected(index_error("Semantic snapshot quota reservation could not be inserted"));
        auto update_total = snapshot_quota_detail::prepare(
            database->get(),
            "UPDATE semantic_snapshot_store_state SET total_bytes=total_bytes+?1 WHERE singleton=1");
        if (!update_total)
            return std::unexpected(update_total.error());
        if (!bind_unsigned(update_total->get(), 1, snapshot_bytes) ||
            sqlite3_step(update_total->get()) != SQLITE_DONE)
            return std::unexpected(index_error("Semantic snapshot quota reservation could not update the total"));
        auto journal_insert = snapshot_quota_detail::prepare(
            database->get(),
            "INSERT INTO semantic_snapshot_store_journal(singleton,operation,locator,snapshot_bytes,"
            "staging_directory_name) VALUES(1,1,?1,?2,?3)");
        if (!journal_insert)
            return std::unexpected(journal_insert.error());
        auto journal_locator = snapshot_quota_detail::bind_text(journal_insert->get(), 1, locator);
        auto journal_bytes = bind_unsigned(journal_insert->get(), 2, snapshot_bytes);
        auto journal_staging = snapshot_quota_detail::bind_text(journal_insert->get(), 3, staging_directory_name);
        if (!journal_locator || !journal_bytes || !journal_staging ||
            sqlite3_step(journal_insert->get()) != SQLITE_DONE)
            return std::unexpected(index_error("Semantic snapshot publish journal could not be recorded"));
        return transaction->commit();
    }

    /// Marks a renamed generation complete and clears its pending publish journal atomically.
    /// @param locator Stable content address of the reserved generation.
    /// @return Success when the reservation becomes a committed indexed generation.
    [[nodiscard]] recode::core::Result<void> commit_publish(std::string_view locator) const {
        auto database = snapshot_quota_detail::open_database(database_path_, false);
        if (!database)
            return std::unexpected(database.error());
        auto transaction = snapshot_quota_detail::Transaction::begin(database->get());
        if (!transaction)
            return std::unexpected(transaction.error());
        auto update = snapshot_quota_detail::prepare(
            database->get(),
            "UPDATE semantic_snapshot_store_generations SET state=1 WHERE locator=?1 AND state=0");
        if (!update)
            return std::unexpected(update.error());
        auto bound = snapshot_quota_detail::bind_text(update->get(), 1, locator);
        if (!bound || sqlite3_step(update->get()) != SQLITE_DONE)
            return std::unexpected(index_error("Semantic snapshot generation could not be committed"));
        if (sqlite3_changes(database->get()) != 1)
            return std::unexpected(index_error("Semantic snapshot publish reservation is missing"));
        auto clear = delete_journal(database->get(), 1, locator);
        if (!clear)
            return std::unexpected(clear.error());
        return transaction->commit();
    }

    /// Rolls back a publish reservation whose atomic directory rename never occurred.
    /// @param locator Stable content address of the reserved generation.
    /// @return Success after the reserved generation bytes are removed from the indexed total.
    [[nodiscard]] recode::core::Result<void> cancel_publish(std::string_view locator) const {
        auto database = snapshot_quota_detail::open_database(database_path_, false);
        if (!database)
            return std::unexpected(database.error());
        auto transaction = snapshot_quota_detail::Transaction::begin(database->get());
        if (!transaction)
            return std::unexpected(transaction.error());
        auto generation = select_generation(database->get(), locator);
        if (!generation)
            return std::unexpected(generation.error());
        if (*generation) {
            if ((**generation).state != SnapshotQuotaGenerationState::reserved)
                return std::unexpected(index_error("Only a pending semantic snapshot publish can be cancelled"));
            auto subtract = subtract_total(database->get(), (**generation).snapshot_bytes);
            if (!subtract)
                return std::unexpected(subtract.error());
            auto remove = delete_generation(database->get(), locator);
            if (!remove)
                return std::unexpected(remove.error());
        }
        auto clear = delete_journal(database->get(), 1, locator);
        if (!clear)
            return std::unexpected(clear.error());
        return transaction->commit();
    }

    /// Changes one committed generation to a journaled deleting state before removing its directory.
    /// @param locator Stable content address of the generation selected for erasure.
    /// @return Payload size when an indexed generation exists, otherwise no value for idempotent absence.
    [[nodiscard]] recode::core::Result<std::optional<std::uint64_t>> begin_erase(std::string_view locator) const {
        auto database = snapshot_quota_detail::open_database(database_path_, false);
        if (!database)
            return std::unexpected(database.error());
        auto transaction = snapshot_quota_detail::Transaction::begin(database->get());
        if (!transaction)
            return std::unexpected(transaction.error());
        auto pending = read_journal(database->get());
        if (!pending)
            return std::unexpected(pending.error());
        if (*pending)
            return std::unexpected(index_error("A semantic snapshot mutation requires recovery before erasure"));
        auto generation = select_generation(database->get(), locator);
        if (!generation)
            return std::unexpected(generation.error());
        if (!*generation) {
            auto committed = transaction->commit();
            if (!committed)
                return std::unexpected(committed.error());
            return std::optional<std::uint64_t>{};
        }
        if ((**generation).state != SnapshotQuotaGenerationState::committed)
            return std::unexpected(index_error("Only a committed semantic snapshot can begin erasure"));
        auto update = snapshot_quota_detail::prepare(
            database->get(),
            "UPDATE semantic_snapshot_store_generations SET state=2 WHERE locator=?1 AND state=1");
        if (!update)
            return std::unexpected(update.error());
        if (!snapshot_quota_detail::bind_text(update->get(), 1, locator) ||
            sqlite3_step(update->get()) != SQLITE_DONE || sqlite3_changes(database->get()) != 1)
            return std::unexpected(index_error("Semantic snapshot generation could not enter deleting state"));
        auto insert = snapshot_quota_detail::prepare(
            database->get(),
            "INSERT INTO semantic_snapshot_store_journal(singleton,operation,locator,snapshot_bytes,"
            "staging_directory_name) VALUES(1,2,?1,?2,'')");
        if (!insert)
            return std::unexpected(insert.error());
        if (!snapshot_quota_detail::bind_text(insert->get(), 1, locator) ||
            !bind_unsigned(insert->get(), 2, (**generation).snapshot_bytes) ||
            sqlite3_step(insert->get()) != SQLITE_DONE)
            return std::unexpected(index_error("Semantic snapshot erase journal could not be recorded"));
        auto committed = transaction->commit();
        if (!committed)
            return std::unexpected(committed.error());
        return std::optional<std::uint64_t>{(**generation).snapshot_bytes};
    }

    /// Removes an already-unlinked generation row and releases its bytes from the aggregate quota total.
    /// @param locator Stable content address of the generation in deleting state.
    /// @return Success after row, total, and erase journal are committed together.
    [[nodiscard]] recode::core::Result<void> commit_erase(std::string_view locator) const {
        auto database = snapshot_quota_detail::open_database(database_path_, false);
        if (!database)
            return std::unexpected(database.error());
        auto transaction = snapshot_quota_detail::Transaction::begin(database->get());
        if (!transaction)
            return std::unexpected(transaction.error());
        auto generation = select_generation(database->get(), locator);
        if (!generation)
            return std::unexpected(generation.error());
        if (*generation) {
            if ((**generation).state != SnapshotQuotaGenerationState::deleting)
                return std::unexpected(index_error("Only a deleting semantic snapshot can release quota"));
            auto subtract = subtract_total(database->get(), (**generation).snapshot_bytes);
            if (!subtract)
                return std::unexpected(subtract.error());
            auto remove = delete_generation(database->get(), locator);
            if (!remove)
                return std::unexpected(remove.error());
        }
        auto clear = delete_journal(database->get(), 2, locator);
        if (!clear)
            return std::unexpected(clear.error());
        return transaction->commit();
    }

    /// Returns the one pending filesystem transition, if a prior process exited before finalizing its ledger row.
    /// @return Pending publish/erase journal record or no value when the repository is settled.
    [[nodiscard]] recode::core::Result<std::optional<SnapshotQuotaJournalEntry>> pending_operation() const {
        auto database = snapshot_quota_detail::open_database(database_path_, true);
        if (!database)
            return std::unexpected(database.error());
        return read_journal(database->get());
    }

private:
    /// SQLite schema version persisted beside the generation directories.
    static constexpr int schema_version{1};
    /// The previous store layout used this file inside each content-addressed generation directory.
    static constexpr std::string_view snapshot_file_name{"snapshot.psm"};
    /// Dedicated index file is excluded from payload quota accounting; its metadata overhead is separately bounded.
    static constexpr std::string_view database_file_name{".semantic-snapshot-index.sqlite3"};
    /// File lock contents are not payload bytes and are excluded from one-time legacy accounting.
    static constexpr std::string_view repository_lock_file_name{".semantic-snapshot-store.lock"};

    /// Creates the schema and locator/state indexes when a repository first gains indexed accounting.
    /// @param database Open writable SQLite connection.
    /// @return Success when every required table and index exists.
    [[nodiscard]] static recode::core::Result<void> create_schema(sqlite3* database) {
        return snapshot_quota_detail::execute(
            database,
            "CREATE TABLE IF NOT EXISTS semantic_snapshot_store_state("
            "singleton INTEGER PRIMARY KEY CHECK(singleton=1),schema_version INTEGER NOT NULL,"
            "initialized INTEGER NOT NULL CHECK(initialized IN(0,1)),total_bytes INTEGER NOT NULL CHECK(total_bytes>=0),"
            "legacy_untracked_bytes INTEGER NOT NULL CHECK(legacy_untracked_bytes>=0));"
            "CREATE TABLE IF NOT EXISTS semantic_snapshot_store_generations("
            "locator TEXT PRIMARY KEY,snapshot_bytes INTEGER NOT NULL CHECK(snapshot_bytes>0),"
            "state INTEGER NOT NULL CHECK(state IN(0,1,2)));"
            "CREATE TABLE IF NOT EXISTS semantic_snapshot_store_journal("
            "singleton INTEGER PRIMARY KEY CHECK(singleton=1),operation INTEGER NOT NULL CHECK(operation IN(1,2)),"
            "locator TEXT NOT NULL,snapshot_bytes INTEGER NOT NULL CHECK(snapshot_bytes>0),"
            "staging_directory_name TEXT NOT NULL);");
    }

    /// Represents one state row without exposing SQLite's signed representation to callers.
    struct RepositoryState final {
        bool initialized{};
        std::uint64_t total_bytes{};
    };

    /// Reads the one singleton state row while the caller owns a ledger transaction.
    /// @param database Writable connection participating in the active transaction.
    /// @return Initialized flag and checked aggregate byte count.
    [[nodiscard]] static recode::core::Result<RepositoryState> read_state(sqlite3* database) {
        auto statement = snapshot_quota_detail::prepare(
            database,
            "SELECT initialized,total_bytes FROM semantic_snapshot_store_state WHERE singleton=1");
        if (!statement)
            return std::unexpected(statement.error());
        const int result = sqlite3_step(statement->get());
        if (result != SQLITE_ROW)
            return std::unexpected(index_error("Semantic snapshot quota ledger state is missing"));
        const auto total = nonnegative_column(statement->get(), 1);
        if (has_invalid_nonnegative_column(total))
            return std::unexpected(index_error("Semantic snapshot quota ledger total is invalid"));
        return RepositoryState{sqlite3_column_int(statement->get(), 0) != 0, total};
    }

    /// Reads one indexed generation while the caller owns a consistent SQLite connection.
    /// @param database Connection used for the primary-key lookup.
    /// @param locator Canonical content address bound as a SQL value.
    /// @return Generation state and byte size, or no value if the locator is not indexed.
    [[nodiscard]] static recode::core::Result<std::optional<SnapshotQuotaGeneration>> select_generation(
        sqlite3* database, std::string_view locator) {
        auto statement = snapshot_quota_detail::prepare(
            database,
            "SELECT snapshot_bytes,state FROM semantic_snapshot_store_generations WHERE locator=?1");
        if (!statement)
            return std::unexpected(statement.error());
        auto bound = snapshot_quota_detail::bind_text(statement->get(), 1, locator);
        if (!bound)
            return std::unexpected(bound.error());
        const int result = sqlite3_step(statement->get());
        if (result == SQLITE_DONE)
            return std::optional<SnapshotQuotaGeneration>{};
        if (result != SQLITE_ROW)
            return std::unexpected(index_error("Semantic snapshot generation lookup failed"));
        const auto bytes = nonnegative_column(statement->get(), 0);
        const int state = sqlite3_column_int(statement->get(), 1);
        if (has_invalid_nonnegative_column(bytes) || state < 0 || state > 2)
            return std::unexpected(index_error("Semantic snapshot generation index row is invalid"));
        return std::optional<SnapshotQuotaGeneration>{SnapshotQuotaGeneration{
            bytes, static_cast<SnapshotQuotaGenerationState>(state)}};
    }

    /// Reads the single journal row and validates the operation enum and payload count.
    /// @param database Connection whose journal is being inspected.
    /// @return Validated recovery entry or no value when no mutation is pending.
    [[nodiscard]] static recode::core::Result<std::optional<SnapshotQuotaJournalEntry>> read_journal(
        sqlite3* database) {
        auto statement = snapshot_quota_detail::prepare(
            database,
            "SELECT operation,locator,snapshot_bytes,staging_directory_name "
            "FROM semantic_snapshot_store_journal WHERE singleton=1");
        if (!statement)
            return std::unexpected(statement.error());
        const int result = sqlite3_step(statement->get());
        if (result == SQLITE_DONE)
            return std::optional<SnapshotQuotaJournalEntry>{};
        if (result != SQLITE_ROW)
            return std::unexpected(index_error("Semantic snapshot mutation journal could not be read"));
        const int operation = sqlite3_column_int(statement->get(), 0);
        const auto* locator_text = reinterpret_cast<const char*>(sqlite3_column_text(statement->get(), 1));
        const int locator_length = sqlite3_column_bytes(statement->get(), 1);
        const auto* staging_text = reinterpret_cast<const char*>(sqlite3_column_text(statement->get(), 3));
        const int staging_length = sqlite3_column_bytes(statement->get(), 3);
        const auto bytes = nonnegative_column(statement->get(), 2);
        if ((operation != 1 && operation != 2) || !locator_text || locator_length <= 0 ||
            !staging_text || staging_length < 0 || has_invalid_nonnegative_column(bytes))
            return std::unexpected(index_error("Semantic snapshot mutation journal row is invalid"));
        SnapshotQuotaJournalEntry entry;
        entry.operation = operation == 1 ? SnapshotQuotaJournalEntry::Operation::publish
                                         : SnapshotQuotaJournalEntry::Operation::erase;
        entry.locator.assign(locator_text, static_cast<std::size_t>(locator_length));
        entry.snapshot_bytes = bytes;
        entry.staging_directory_name.assign(staging_text, static_cast<std::size_t>(staging_length));
        return std::optional<SnapshotQuotaJournalEntry>{std::move(entry)};
    }

    /// Removes one generation row by its primary key inside the caller's transaction.
    /// @param database Connection whose active transaction owns the deletion.
    /// @param locator Canonical content address to remove.
    /// @return Success when SQLite completed the indexed deletion.
    [[nodiscard]] static recode::core::Result<void> delete_generation(sqlite3* database,
                                                                       std::string_view locator) {
        auto statement = snapshot_quota_detail::prepare(
            database, "DELETE FROM semantic_snapshot_store_generations WHERE locator=?1");
        if (!statement)
            return std::unexpected(statement.error());
        auto bound = snapshot_quota_detail::bind_text(statement->get(), 1, locator);
        if (!bound || sqlite3_step(statement->get()) != SQLITE_DONE)
            return std::unexpected(index_error("Semantic snapshot generation index row could not be deleted"));
        return {};
    }

    /// Subtracts a known generation size without allowing signed underflow or masking an inconsistent ledger.
    /// @param database Connection whose active transaction owns the total update.
    /// @param snapshot_bytes Exact indexed payload bytes being released.
    /// @return Success only when the current total covered the released bytes.
    [[nodiscard]] static recode::core::Result<void> subtract_total(sqlite3* database,
                                                                    std::uint64_t snapshot_bytes) {
        auto statement = snapshot_quota_detail::prepare(
            database,
            "UPDATE semantic_snapshot_store_state SET total_bytes=total_bytes-?1 "
            "WHERE singleton=1 AND total_bytes>=?1");
        if (!statement)
            return std::unexpected(statement.error());
        if (!bind_unsigned(statement->get(), 1, snapshot_bytes) ||
            sqlite3_step(statement->get()) != SQLITE_DONE || sqlite3_changes(database) != 1)
            return std::unexpected(index_error("Semantic snapshot quota total cannot release the requested bytes"));
        return {};
    }

    /// Deletes the one journal row only when its operation and locator match the requested transition.
    /// @param database Connection whose active transaction owns the journal mutation.
    /// @param operation Numeric publish/erase kind stored by the schema.
    /// @param locator Canonical generation address attached to the pending operation.
    /// @return Success when the matching intent is cleared.
    [[nodiscard]] static recode::core::Result<void> delete_journal(sqlite3* database, int operation,
                                                                   std::string_view locator) {
        auto statement = snapshot_quota_detail::prepare(
            database,
            "DELETE FROM semantic_snapshot_store_journal WHERE singleton=1 AND operation=?1 AND locator=?2");
        if (!statement)
            return std::unexpected(statement.error());
        if (!snapshot_quota_detail::bind_integer(statement->get(), 1, operation) ||
            !snapshot_quota_detail::bind_text(statement->get(), 2, locator) ||
            sqlite3_step(statement->get()) != SQLITE_DONE)
            return std::unexpected(index_error("Semantic snapshot mutation journal could not be cleared"));
        if (sqlite3_changes(database) == 0)
            return std::unexpected(index_error("Semantic snapshot mutation journal does not match the operation"));
        return {};
    }

    /// Adds one nonnegative size to a migration accumulator without wrapping.
    /// @param total Accumulated repository bytes.
    /// @param bytes Next regular-file size.
    /// @return True when the sum fits both uint64 accounting and SQLite's signed integer range.
    [[nodiscard]] static bool add_bytes(std::uint64_t& total, std::uintmax_t bytes) noexcept {
        constexpr auto maximum = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (bytes > maximum || total > maximum - static_cast<std::uint64_t>(bytes))
            return false;
        total += static_cast<std::uint64_t>(bytes);
        return true;
    }

    /// Binds an unsigned byte count only when it fits SQLite's signed 64-bit INTEGER representation.
    /// @param statement Prepared statement with an integer parameter.
    /// @param index One-based SQLite bind parameter index.
    /// @param value Nonnegative byte count from a configured limit or file size.
    /// @return Success when the count is representable and bound.
    [[nodiscard]] static recode::core::Result<void> bind_unsigned(sqlite3_stmt* statement, int index,
                                                                   std::uint64_t value) {
        if (value > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(index_error("Semantic snapshot byte count exceeds SQLite integer capacity"));
        return snapshot_quota_detail::bind_integer(statement, index, static_cast<std::int64_t>(value));
    }

    /// Converts one SQLite integer to uint64 while retaining an explicit error sentinel for invalid negatives.
    /// @param statement Query row containing the selected integer.
    /// @param column Zero-based result column index.
    /// @return Nonnegative value or UINT64_MAX when stored metadata violates the schema contract.
    [[nodiscard]] static std::uint64_t nonnegative_column(sqlite3_stmt* statement, int column) noexcept {
        const auto value = sqlite3_column_int64(statement, column);
        return value < 0 ? std::numeric_limits<std::uint64_t>::max() : static_cast<std::uint64_t>(value);
    }

    /// Recognizes the reserved sentinel that cannot be a valid SQLite-backed nonnegative byte count.
    /// @param value Value returned by nonnegative_column for a row field.
    /// @return True when the source metadata was negative and therefore violates the quota schema contract.
    [[nodiscard]] static bool has_invalid_nonnegative_column(std::uint64_t value) noexcept {
        return value == std::numeric_limits<std::uint64_t>::max();
    }

    /// Checks the versioned locator grammar before allowing legacy directory names into the SQL index.
    /// @param locator Untrusted top-level path component discovered during migration.
    /// @return True only for the supported prefix and exactly 64 lowercase hexadecimal digits.
    [[nodiscard]] static bool is_valid_locator(std::string_view locator) noexcept {
        constexpr std::string_view prefix{"psm-snapshot-sha256-v1-"};
        if (!locator.starts_with(prefix) || locator.size() != prefix.size() + 64U)
            return false;
        return std::ranges::all_of(locator.substr(prefix.size()), [](char value) {
            return (value >= '0' && value <= '9') || (value >= 'a' && value <= 'f');
        });
    }

    /// Recognizes the one payload path already represented by its parent generation's indexed size.
    /// @param relative Path relative to the repository root found during the one-time migration.
    /// @return True for `<valid-locator>/snapshot.psm`; all other regular files remain in legacy-untracked bytes.
    [[nodiscard]] static bool is_legacy_snapshot_payload(const std::filesystem::path& relative) {
        return relative.filename() == snapshot_file_name && is_valid_locator(relative.parent_path().string());
    }

    /// Excludes the ledger's SQLite database and transient journal files from payload-byte accounting.
    /// @param path Filesystem entry encountered by the one-time migration scan.
    /// @return True for root-level database, rollback journal, WAL, SHM, and lock metadata files.
    [[nodiscard]] bool is_index_database_artifact(const std::filesystem::path& path) const {
        if (path.parent_path() != root_directory_)
            return false;
        const auto name = path.filename().string();
        return name == database_file_name || name == repository_lock_file_name ||
               name == std::string{database_file_name} + "-journal" ||
               name == std::string{database_file_name} + "-wal" ||
               name == std::string{database_file_name} + "-shm";
    }

    /// Creates one sanitized storage/index failure without returning SQLite's path-bearing error string.
    /// @param message Fixed operation-level description safe for client diagnostics and logs.
    /// @return Resource-unavailable error with a bounded recovery hint.
    [[nodiscard]] static recode::core::Error index_error(std::string message) {
        return recode::core::Error::make(recode::core::DiagnosticCode::resource_unavailable,
                                         std::move(message),
                                         "Check repository permissions and preserve the SQLite quota-index sidecar before retrying.");
    }

    /// Location of the caller-owned repository root used for migration and path-safe sidecar placement.
    std::filesystem::path root_directory_;
    /// SQLite file that stores one aggregate total and indexed per-generation metadata rows.
    std::filesystem::path database_path_;
};

} // namespace recode::services::class_recovery
