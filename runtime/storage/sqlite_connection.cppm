// Module purpose: This module owns SQLite connections through RAII, translates SQLite failures, and manages the
// bounded reusable write-statement cache. Direct SQL calls emit bounded client spans; cached reducer writes expose
// aggregate counters to their batch owner without exporting bound values or unredacted SQL literals.
module;

#include <sqlite3.h>

export module recode.runtime.storage.sqlite_connection;

import std;
import recode.core.diagnostics;
import recode.observability.telemetry;
import recode.runtime.storage.sqlite.statement;

namespace recode::runtime::storage::sqlite_query_telemetry {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;

/// Reports whether a byte can continue a SQL identifier or named parameter.
/// @param value Byte from the SQL text being scanned.
/// @return True for ASCII identifier bytes and non-ASCII UTF-8 bytes that must stay attached to their token.
[[nodiscard]] bool is_word_byte(unsigned char value) noexcept {
    return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') || (value >= '0' && value <= '9') ||
           value == '_' || value == '$' || value >= 0x80U;
}

/// Compares a SQL keyword without changing the caller's original spelling.
/// @param token Candidate keyword from a statement.
/// @param expected Lowercase keyword to compare against.
/// @return True when both strings match using ASCII case-insensitive comparison.
[[nodiscard]] bool equals_keyword(std::string_view token, std::string_view expected) noexcept {
    if (token.size() != expected.size())
        return false;
    for (std::size_t index = 0; index < token.size(); ++index) {
        auto value = static_cast<unsigned char>(token[index]);
        if (value >= 'A' && value <= 'Z')
            value = static_cast<unsigned char>(value - 'A' + 'a');
        if (value != static_cast<unsigned char>(expected[index]))
            return false;
    }
    return true;
}

/// Appends text without allowing a telemetry string attribute to exceed its byte budget.
/// @param output Destination string whose existing size must not exceed maximum_bytes.
/// @param value Text to append, truncated at the remaining byte capacity.
/// @param maximum_bytes Maximum permitted output size.
void append_bounded(std::string& output, std::string_view value, std::size_t maximum_bytes) {
    if (output.size() < maximum_bytes)
        output.append(value.substr(0U, maximum_bytes - output.size()));
}

/// Skips a single-quoted SQL literal, including SQLite's doubled-quote escape form.
/// @param sql Complete SQL text being sanitized.
/// @param quote_index Index of the opening single quote.
/// @return Index immediately after the closing quote, or the end of the SQL text for an unterminated literal.
[[nodiscard]] std::size_t skip_string_literal(std::string_view sql, std::size_t quote_index) noexcept {
    auto index = quote_index + 1U;
    while (index < sql.size()) {
        if (sql[index] == '\'') {
            if (index + 1U < sql.size() && sql[index + 1U] == '\'') {
                index += 2U;
                continue;
            }
            return index + 1U;
        }
        ++index;
    }
    return sql.size();
}

/// Skips a backtick or bracket-quoted SQLite identifier, including doubled backtick escapes.
/// @param sql Complete SQL text being scanned.
/// @param quote_index Index of the opening backtick or bracket.
/// @return Index immediately after the closing delimiter, or the end of the SQL text when it is unterminated.
[[nodiscard]] std::size_t skip_quoted_identifier(std::string_view sql, std::size_t quote_index) noexcept {
    const char closing = sql[quote_index] == '[' ? ']' : '`';
    auto index = quote_index + 1U;
    while (index < sql.size()) {
        if (sql[index] == closing) {
            if (closing == '`' && index + 1U < sql.size() && sql[index + 1U] == closing) {
                index += 2U;
                continue;
            }
            return index + 1U;
        }
        ++index;
    }
    return sql.size();
}

/// Returns the first SQL operation keyword for bounded span naming and grouping.
/// @param sql SQL text passed to the SQLite wrapper.
/// @return The first keyword as written, or an empty view when no keyword can be identified.
[[nodiscard]] std::string_view operation_name(std::string_view sql) noexcept {
    std::size_t index = 0U;
    for (;;) {
        while (index < sql.size() && (sql[index] == ' ' || sql[index] == '\t' || sql[index] == '\r' ||
                                      sql[index] == '\n' || sql[index] == '\f' || sql[index] == '\v'))
            ++index;
        if (index + 1U < sql.size() && sql[index] == '-' && sql[index + 1U] == '-') {
            index += 2U;
            while (index < sql.size() && sql[index] != '\r' && sql[index] != '\n')
                ++index;
            continue;
        }
        if (index + 1U < sql.size() && sql[index] == '/' && sql[index + 1U] == '*') {
            index += 2U;
            while (index + 1U < sql.size() && !(sql[index] == '*' && sql[index + 1U] == '/'))
                ++index;
            index = std::min(sql.size(), index + 2U);
            continue;
        }
        break;
    }

    const auto start = index;
    while (index < sql.size()) {
        const auto value = static_cast<unsigned char>(sql[index]);
        if (!((value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') || value == '_'))
            break;
        ++index;
    }
    return sql.substr(start, index - start);
}

/// Counts non-empty SQL statements separated by semicolons outside comments and quoted values.
/// @param sql SQL text passed to a SQLite API that may accept a statement batch.
/// @return Number of logical statements, with an empty or comment-only input reported as zero.
[[nodiscard]] std::size_t statement_count(std::string_view sql) {
    const std::string owned_sql{sql};
    std::size_t count = 0U;
    std::size_t statement_start = 0U;
    for (std::size_t index = 0U; index < owned_sql.size(); ++index) {
        if (owned_sql[index] != ';')
            continue;
        const auto candidate = owned_sql.substr(statement_start, index - statement_start + 1U);
        // SQLite's own completeness check understands comments, quoted values, and trigger bodies better than a
        // second hand-written SQL parser, so internal semicolons do not inflate the batch count.
        if (sqlite3_complete(candidate.c_str()) != 0 && !operation_name(candidate).empty()) {
            ++count;
            statement_start = index + 1U;
        }
    }
    auto trailing = owned_sql.substr(statement_start);
    trailing.push_back(';');
    // SQLite considers a lone semicolon complete, so require a real operation token to avoid treating an empty
    // tail after a normal terminated statement (or a comment-only tail) as a second statement.
    if (sqlite3_complete(trailing.c_str()) != 0 && !operation_name(trailing).empty())
        ++count;
    return count;
}

/// Identifies SQL that may invalidate a prepared statement through a schema or connection change.
/// @param sql SQL text submitted through the direct execution API.
/// @return True for DDL, PRAGMA access, attachment changes, and multi-statement batches.
[[nodiscard]] bool invalidates_prepared_schema(std::string_view sql) {
    if (statement_count(sql) != 1U)
        return true;
    const auto operation = operation_name(sql);
    return equals_keyword(operation, "create") || equals_keyword(operation, "alter") ||
           equals_keyword(operation, "drop") || equals_keyword(operation, "reindex") ||
           equals_keyword(operation, "analyze") || equals_keyword(operation, "vacuum") ||
           equals_keyword(operation, "attach") || equals_keyword(operation, "detach") ||
           equals_keyword(operation, "pragma");
}

/// Removes SQL comments and literal values before query text is attached to telemetry.
/// @param sql SQL text passed to the SQLite wrapper.
/// @return Sanitized SQL with string, numeric, boolean, NULL, and blob literals replaced by question marks.
[[nodiscard]] std::string sanitize_query_text(std::string_view sql) {
    constexpr std::size_t maximum_attribute_bytes = 4096U;
    std::string result;
    result.reserve(std::min(sql.size(), maximum_attribute_bytes));
    std::size_t index = 0U;

    // Scan tokens instead of logging sqlite3_expanded_sql: expanded SQL contains bound values and may expose PII.
    while (index < sql.size() && result.size() < maximum_attribute_bytes) {
        const auto value = static_cast<unsigned char>(sql[index]);
        if (index + 1U < sql.size() && sql[index] == '-' && sql[index + 1U] == '-') {
            result.push_back(' ');
            index += 2U;
            while (index < sql.size() && sql[index] != '\r' && sql[index] != '\n')
                ++index;
            continue;
        }
        if (index + 1U < sql.size() && sql[index] == '/' && sql[index + 1U] == '*') {
            result.push_back(' ');
            index += 2U;
            while (index + 1U < sql.size() && !(sql[index] == '*' && sql[index + 1U] == '/'))
                ++index;
            index = std::min(sql.size(), index + 2U);
            continue;
        }
        if (sql[index] == '\'') {
            result.push_back('?');
            index = skip_string_literal(sql, index);
            continue;
        }
        if (sql[index] == '"') {
            // SQLite accepts double-quoted strings when an identifier lookup fails, so redact them conservatively.
            result.push_back('?');
            ++index;
            while (index < sql.size()) {
                if (sql[index] == '"') {
                    if (index + 1U < sql.size() && sql[index + 1U] == '"') {
                        index += 2U;
                        continue;
                    }
                    ++index;
                    break;
                }
                ++index;
            }
            continue;
        }
        if (sql[index] == '`' || sql[index] == '[') {
            const auto end = skip_quoted_identifier(sql, index);
            append_bounded(result, sql.substr(index, end - index), maximum_attribute_bytes);
            index = end;
            continue;
        }

        // SQLite parameters remain visible as placeholders; no bound parameter values are ever attached.
        if (sql[index] == '?' || sql[index] == ':' || sql[index] == '@' || sql[index] == '$') {
            append_bounded(result, sql.substr(index, 1U), maximum_attribute_bytes);
            ++index;
            while (index < sql.size() && is_word_byte(static_cast<unsigned char>(sql[index])))
                append_bounded(result, sql.substr(index++, 1U), maximum_attribute_bytes);
            continue;
        }

        if ((value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') || value == '_' || value >= 0x80U) {
            const auto start = index++;
            while (index < sql.size() && is_word_byte(static_cast<unsigned char>(sql[index])))
                ++index;
            const auto token = sql.substr(start, index - start);
            if (equals_keyword(token, "true") || equals_keyword(token, "false") || equals_keyword(token, "null")) {
                result.push_back('?');
            } else if (equals_keyword(token, "x") && index < sql.size() && sql[index] == '\'') {
                // SQLite blob literals use the X'hex' form; discard both the marker and its binary contents.
                result.push_back('?');
                index = skip_string_literal(sql, index);
            } else {
                append_bounded(result, token, maximum_attribute_bytes);
            }
            continue;
        }

        const bool starts_number = (value >= '0' && value <= '9') ||
                                   (sql[index] == '.' && index + 1U < sql.size() && sql[index + 1U] >= '0' &&
                                    sql[index + 1U] <= '9');
        const bool follows_identifier = index > 0U && is_word_byte(static_cast<unsigned char>(sql[index - 1U]));
        if (starts_number && !follows_identifier) {
            if (sql[index] == '0' && index + 1U < sql.size() && (sql[index + 1U] == 'x' || sql[index + 1U] == 'X')) {
                index += 2U;
                while (index < sql.size() && ((sql[index] >= '0' && sql[index] <= '9') ||
                                              (sql[index] >= 'a' && sql[index] <= 'f') ||
                                              (sql[index] >= 'A' && sql[index] <= 'F')))
                    ++index;
            } else {
                while (index < sql.size() && sql[index] >= '0' && sql[index] <= '9')
                    ++index;
                if (index < sql.size() && sql[index] == '.') {
                    ++index;
                    while (index < sql.size() && sql[index] >= '0' && sql[index] <= '9')
                        ++index;
                }
                if (index < sql.size() && (sql[index] == 'e' || sql[index] == 'E')) {
                    auto exponent = index + 1U;
                    if (exponent < sql.size() && (sql[exponent] == '+' || sql[exponent] == '-'))
                        ++exponent;
                    const auto digits = exponent;
                    while (exponent < sql.size() && sql[exponent] >= '0' && sql[exponent] <= '9')
                        ++exponent;
                    if (exponent > digits)
                        index = exponent;
                }
            }
            result.push_back('?');
            continue;
        }

        // Quoted identifiers are schema names; retaining them keeps query text useful without exposing SQL literals.
        result.push_back(sql[index++]);
    }

    if (index < sql.size())
        append_bounded(result, " ...", maximum_attribute_bytes);
    return result;
}

/// Starts one child client span for a SQLite API call and records sanitized database attributes.
/// @param sql SQL text passed to the SQLite wrapper.
/// @return Active client span that ends when the wrapper call has completed.
[[nodiscard]] telemetry::Span begin_query_span(std::string_view sql) {
    if (!telemetry::sqlite_query_spans_enabled())
        return telemetry::Span{"sqlite.query", telemetry::current_operation_id(), telemetry::SpanKind::client, "storage",
                               nullptr, false};
    const auto statements = statement_count(sql);
    const auto operation = statements > 1U ? std::string_view{"BATCH"} : operation_name(sql);
    const std::string span_name = operation.empty() ? "sqlite" : std::string{operation};
    telemetry::Span span{span_name, telemetry::current_operation_id(), telemetry::SpanKind::client, "storage"};
    span.attribute("db.system.name", "sqlite");
    if (!operation.empty()) {
        span.attribute("db.operation.name", operation);
        span.attribute("db.query.summary", operation);
    }
    if (statements > 1U)
        span.attribute("db.operation.batch.size", static_cast<std::int64_t>(statements));
    span.attribute("db.query.text", sanitize_query_text(sql));
    return span;
}

/// Marks a database client span as failed without copying SQLite's diagnostic text into telemetry.
/// @param span Active SQLite query span whose status should record the failure.
/// @param error Typed core error returned to the caller; its message may contain SQL token fragments.
/// @param stage Bounded failure stage such as prepare, bind, step, or finalize.
void fail_query_span(telemetry::Span& span, const core::Error& error, std::string_view stage) noexcept {
    if (!span.valid()) {
        const std::array fields{telemetry::Field{"recode.storage.sqlite.failure_stage", std::string{stage}},
                                telemetry::Field{"recode.storage.sqlite.error_code",
                                                 std::string{core::diagnostic_code_name(error.code)}}};
        telemetry::log_required(telemetry::Severity::error, "storage", "SQLite operation failed", fields);
        return;
    }
    span.attribute("recode.storage.sqlite.failure_stage", stage);
    span.attribute("recode.storage.sqlite.error_code", core::diagnostic_code_name(error.code));
    // SQLite diagnostics can echo a nearby token from malformed SQL, so expose only a generic status message here.
    span.fail("SQLite operation failed");
}

} // namespace recode::runtime::storage::sqlite_query_telemetry

export namespace recode::runtime::storage {

namespace core = recode::core;
/// Keeps the storage implementation bound directly to the shared telemetry facade.
namespace telemetry = recode::observability::telemetry;

/// SQLite application ID marking the project-local runtime.sqlite task, dependency, and artifact sidecar.
inline constexpr std::uint32_t runtime_sidecar_application_id{0x52454344U};

/// Selects SQLite temporary-storage behavior while keeping the engine default as the production baseline.
enum class SqliteTempStore : std::uint8_t {
    database_default, ///< Use SQLite's compiled or configured temporary-storage default.
    file,              ///< Keep temporary structures in temporary files.
    memory,            ///< Keep temporary structures in process memory for isolated measurements.
};

/// Selects a synchronous mode that does not weaken the existing full-commit durability contract.
enum class SqliteSynchronousMode : std::uint8_t {
    full,  ///< Sync the rollback journal or WAL at each file-backed transaction commit; this is the default.
    extra, ///< Request SQLite's strongest synchronous mode for file-backed projections that support it.
};

/// Selects the file-backed journal policy for a projection while preserving SQLite's atomic commit behavior.
enum class SqliteJournalMode : std::uint8_t {
    wal,     ///< Allow concurrent readers during writes; this is the ordinary project default.
    delete_, ///< Keep the rollback journal transient instead of retaining a multi-gigabyte WAL sidecar.
};

/// Coordinates shared in-memory SQLite connections so readers can coexist while projection writes wait for snapshots.
struct SqliteMemoryAccessGate final {
    /// Synchronizes writer transactions against the lifetime of active in-memory reader transactions.
    std::shared_mutex mutex;
};

/// Identifies one file database or a named shared in-memory database used by a projection and its readers.
struct SqliteDatabaseLocation final {
    /// Native SQLite filename or URI passed to `sqlite3_open_v2`.
    std::string sqlite_name;
    /// True when SQLite must use a shared, process-local `mode=memory` database.
    bool in_memory{};
    /// Shared read/write gate required because SQLite shared-cache memory databases do not provide WAL snapshots.
    std::shared_ptr<SqliteMemoryAccessGate> memory_access_gate;
};

/// Creates a file-backed SQLite location without changing its caller-owned filesystem path.
/// @param path Durable projection file selected by the project or benchmark.
/// @return Location passed to SQLite's native open API.
[[nodiscard]] inline SqliteDatabaseLocation sqlite_file_location(const std::filesystem::path& path) {
    return {path.string(), false, {}};
}

/// Creates a unique named in-memory SQLite database shared by writer and snapshot-reader connections.
/// @return Process-local URI and synchronization gate; the database exists while any SQLite connection remains open.
[[nodiscard]] inline SqliteDatabaseLocation make_sqlite_memory_location() {
    static std::atomic<std::uint64_t> next_memory_database_id{};
    const auto identifier = next_memory_database_id.fetch_add(1U, std::memory_order_relaxed);
    return {"file:recode-runtime-projection-" + std::to_string(identifier) + "?mode=memory&cache=shared", true,
            std::make_shared<SqliteMemoryAccessGate>()};
}

/// Holds optional, validated SQLite tuning values used by the runtime or isolated storage measurements.
struct SqliteConnectionOptions final {
    /// Uses a process-local named `:memory:` projection instead of a durable SQLite database file.
    bool memory_database{};
    /// Requests memory-mapped reads for file-backed databases; disabled only by explicit connection policy.
    bool mmap_enabled{true};
    /// File-backed journal mode; shared in-memory databases always use SQLite's MEMORY journal.
    SqliteJournalMode journal_mode{SqliteJournalMode::wal};
    /// New-database page size to request before selecting a journal; unset preserves the existing database setting.
    std::optional<std::uint32_t> page_size_bytes;
    /// Per-connection page-cache budget in KiB; unset preserves SQLite's built-in cache budget.
    std::optional<std::uint32_t> cache_size_kib;
    /// Explicit per-connection mapping ceiling in bytes; zero disables mmap and an unset value follows mmap_enabled.
    std::optional<std::uint64_t> mmap_size_bytes;
    /// Temporary-store mode to apply before the schema or event workload is created.
    SqliteTempStore temp_store{SqliteTempStore::database_default};
    /// Synchronous policy; both supported choices preserve FULL-or-stronger commit durability.
    SqliteSynchronousMode synchronous{SqliteSynchronousMode::full};
    /// Maximum time SQLite waits for another connection or process to finish a write transaction.
    std::chrono::milliseconds busy_timeout{std::chrono::seconds{5}};
};

/// Requests SQLite's largest supported mmap window; the library caps it to its compile-time/VFS limit.
inline constexpr std::uint64_t sqlite_mmap_limit_bytes{
    static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())};

/// Reports effective PRAGMA settings read from the live SQLite connection used by the measured workload.
struct SqlitePragmaSettings final {
    /// Effective journal mode: `wal`/`delete` for file projections and `memory` for an in-memory projection.
    std::string journal_mode;
    /// Effective SQLite page size in bytes.
    std::int64_t page_size_bytes{};
    /// Effective page-cache setting; a negative value denotes a KiB budget.
    std::int64_t cache_size{};
    /// Effective memory-map limit in bytes.
    std::int64_t mmap_size_bytes{};
    /// Effective temporary-store discriminator returned by SQLite.
    std::int64_t temp_store{};
    /// Effective synchronous discriminator; FULL is `2` and EXTRA is `3`.
    std::int64_t synchronous{};
};

/// Holds cumulative counters for cached writes so one batch span can report bounded aggregate SQL telemetry.
struct SqliteStatementStatistics final {
    /// Number of cached SQL execution calls, including calls that failed before stepping.
    std::uint64_t execution_calls{};
    /// Number of successful prepared-statement cache misses.
    std::uint64_t preparations{};
    /// Number of calls that reused an existing prepared statement.
    std::uint64_t cache_hits{};
    /// Number of cached entries removed to keep statement memory bounded.
    std::uint64_t cache_evictions{};
    /// Number of DDL/PRAGMA operations that conservatively released cached statements.
    std::uint64_t schema_invalidations{};
    /// Number of parameter values successfully bound across all calls.
    std::uint64_t parameter_count{};
    /// Number of text, integer, or BLOB payload bytes successfully bound.
    std::uint64_t parameter_bytes{};
    /// Total wall-clock duration spent in cached execute calls, in nanoseconds.
    std::uint64_t execution_duration_nanoseconds{};
    /// Number of cached execute calls that exceeded the bounded 10 ms slow-sample threshold.
    std::uint64_t slow_statement_count{};
    /// Longest cached execute-call duration observed, in nanoseconds.
    std::uint64_t maximum_statement_duration_nanoseconds{};
    /// Number of failed cached prepare, bind, step, or reset attempts.
    std::uint64_t failure_count{};
};

/// References text owned by a synchronous caller so high-volume projection batches avoid temporary string copies.
/// The referenced bytes must remain alive through the cached statement's bind and step calls.
struct SqliteTextView final {
    /// UTF-8 bytes copied by SQLite during the synchronous bind operation.
    std::string_view value;
};

/// Represents one parameter whose SQLite storage class must remain explicit at bind time.
using SqliteParameter =
    std::variant<std::string, SqliteTextView, std::int64_t, std::vector<std::byte>, std::array<std::byte, 8U>>;

/// Uses SQLite's integer storage class when a decimal value fits exactly without signed-range narrowing.
/// @param value Decimal integer text whose existing affinity behavior must remain exact.
/// @return Signed integer parameter for representable values, otherwise the original text parameter.
[[nodiscard]] inline SqliteParameter sqlite_integer_or_text(std::string_view value) {
    std::int64_t integer{};
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), integer);
    if (error == std::errc{} && end == value.data() + value.size())
        return integer;
    return std::string{value};
}

/// Uses SQLite's integer storage class for a representable unsigned value without first allocating decimal text.
/// @param value Unsigned value supplied by a migration or projection reducer.
/// @return Signed SQLite integer when representable, otherwise exact decimal text.
[[nodiscard]] inline SqliteParameter sqlite_integer_or_text(std::uint64_t value) {
    if (value <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
        return static_cast<std::int64_t>(value);
    return std::to_string(value);
}

/// Owns one SQLite connection, its bounded cached-write statements, and the synchronization boundary for SQL access.
class SqliteConnection final {
public:
    /// Opens a file database or a private named in-memory database when selected by the connection options.
    /// @param path Filesystem path ignored only when `options.memory_database` requests a volatile database.
    /// @param options In-memory selection, mmap policy, and optional tuning values for reproducible measurements.
    /// @return Owned connection with the requested effective settings, or an open/tuning diagnostic.
    static core::Result<std::shared_ptr<SqliteConnection>> open(const std::filesystem::path& path,
                                                                 SqliteConnectionOptions options = {}) {
        if (options.memory_database)
            return open(make_sqlite_memory_location(), std::move(options));
        return open(sqlite_file_location(path), std::move(options));
    }

    /// Opens a file-backed or shared in-memory SQLite database with validated read/write settings.
    /// @param location Exact SQLite filename/URI and optional synchronization gate shared with readers.
    /// @param options Validated cache, mmap, and temporary-storage settings for this connection.
    /// @return Owned connection with effective settings, or an open/tuning diagnostic.
    static core::Result<std::shared_ptr<SqliteConnection>> open(const SqliteDatabaseLocation& location,
                                                                 SqliteConnectionOptions options = {}) {
        if (location.in_memory != options.memory_database ||
            (location.in_memory && !location.memory_access_gate))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "SQLite connection options do not match the selected database location",
                "Use a named memory location with memory mode enabled, or a file location with memory mode disabled."));
        if (options.page_size_bytes &&
            (*options.page_size_bytes < 512U || *options.page_size_bytes > 65'536U ||
             !std::has_single_bit(*options.page_size_bytes)))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "SQLite page size must be a power of two from 512 through 65536 bytes"));
        if (options.cache_size_kib &&
            (*options.cache_size_kib == 0U ||
             *options.cache_size_kib > static_cast<std::uint32_t>(std::numeric_limits<int>::max())))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "SQLite cache size must be a positive KiB value within the signed PRAGMA limit"));
        if (options.mmap_size_bytes &&
            *options.mmap_size_bytes > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "SQLite mmap size must fit the signed PRAGMA limit"));
        if (options.temp_store != SqliteTempStore::database_default && options.temp_store != SqliteTempStore::file &&
            options.temp_store != SqliteTempStore::memory)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "SQLite temporary-store mode is not supported"));
        if (options.journal_mode != SqliteJournalMode::wal && options.journal_mode != SqliteJournalMode::delete_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "SQLite projection journal mode is not supported"));
        if (options.synchronous != SqliteSynchronousMode::full && options.synchronous != SqliteSynchronousMode::extra)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "SQLite synchronous mode must be FULL or EXTRA"));
        if (options.busy_timeout < std::chrono::milliseconds::zero() ||
            options.busy_timeout > std::chrono::seconds{60})
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "SQLite busy timeout must be between zero and sixty seconds"));
        sqlite3* handle{};
        const int open_flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_FULLMUTEX |
                               (location.in_memory ? SQLITE_OPEN_URI : SQLITE_OPEN_CREATE);
        const auto result = sqlite3_open_v2(location.sqlite_name.c_str(), &handle, open_flags, nullptr);
        if (result != SQLITE_OK) {
            const std::string message = handle ? sqlite3_errmsg(handle) : "SQLite could not allocate a connection";
            if (handle)
                sqlite3_close(handle);
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure, message,
                                                     "Check the projection directory and SQLite installation."));
        }
        auto connection = std::shared_ptr<SqliteConnection>(new SqliteConnection(handle, location));
        // The runtime sidecar is intentionally shared by independent queue and dependency-index connections; a
        // bounded SQLite retry absorbs short WAL writer collisions without turning transient contention into lost
        // durable work.
        const auto busy_timeout_result = sqlite3_busy_timeout(handle, static_cast<int>(options.busy_timeout.count()));
        if (busy_timeout_result != SQLITE_OK)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, sqlite3_errmsg(handle),
                "SQLite could not configure its bounded cross-connection writer wait."));
        // SQLite only accepts a page-size change before pages are written and before the journal is selected.
        if (options.page_size_bytes) {
            if (const auto page_size = connection->execute("PRAGMA page_size=" +
                                                           std::to_string(*options.page_size_bytes) + ";");
                !page_size)
                return std::unexpected(page_size.error());
            const auto actual_page_size = connection->scalar_u64("PRAGMA page_size;");
            if (!actual_page_size)
                return std::unexpected(actual_page_size.error());
            if (*actual_page_size != *options.page_size_bytes)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "SQLite could not change the existing database page size before WAL initialization",
                    "Use the requested page size only with a new database file."));
        }
        const auto journal_name = location.in_memory
                                      ? "MEMORY"
                                      : options.journal_mode == SqliteJournalMode::delete_ ? "DELETE" : "WAL";
        const auto expected_journal_mode = location.in_memory
                                               ? "memory"
                                               : options.journal_mode == SqliteJournalMode::delete_ ? "delete" : "wal";
        const auto journal_mode =
            connection->query_text_rows("PRAGMA journal_mode=" + std::string{journal_name} + ";");
        std::string effective_journal_mode;
        if (journal_mode && journal_mode->size() == 1U && journal_mode->front().size() == 1U) {
            effective_journal_mode = journal_mode->front().front();
        } else if (!journal_mode && !location.in_memory && options.journal_mode == SqliteJournalMode::delete_) {
            // Switching a legacy WAL projection to DELETE requires an exclusive journal transition. A concurrent
            // snapshot reader can make that PRAGMA fail with SQLITE_LOCKED even though ordinary WAL access is safe;
            // preserve the existing mode so opening the project does not fail. A later idle open may retry DELETE.
            const auto existing_journal_mode = connection->query_text_rows("PRAGMA journal_mode;");
            if (!existing_journal_mode || existing_journal_mode->size() != 1U ||
                existing_journal_mode->front().size() != 1U || existing_journal_mode->front().front() != "wal")
                return std::unexpected(journal_mode.error());
            effective_journal_mode = existing_journal_mode->front().front();
        } else if (!journal_mode) {
            return std::unexpected(journal_mode.error());
        }
        const bool retained_existing_wal = !location.in_memory &&
                                           options.journal_mode == SqliteJournalMode::delete_ &&
                                           effective_journal_mode == "wal";
        if (effective_journal_mode != expected_journal_mode && !retained_existing_wal)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite could not enable the requested journal mode",
                location.in_memory
                    ? "The in-memory projection requires SQLite's MEMORY journal mode."
                    : options.journal_mode == SqliteJournalMode::delete_
                          ? "Close other project readers and verify the projection database is writable."
                          : "Use a writable filesystem that supports SQLite WAL and its shared-memory files."));
        const auto synchronous = options.synchronous == SqliteSynchronousMode::full ? "FULL" : "EXTRA";
        if (const auto durability = connection->execute("PRAGMA synchronous=" + std::string{synchronous} + ";");
            !durability)
            return std::unexpected(durability.error());
        const auto effective_synchronous = connection->scalar_u64("PRAGMA synchronous;");
        if (!effective_synchronous)
            return std::unexpected(effective_synchronous.error());
        if (!location.in_memory && *effective_synchronous < 2U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite did not retain FULL-or-stronger synchronous durability",
                "Check the SQLite build and filesystem before opening the project projection."));
        if (const auto foreign_keys = connection->execute("PRAGMA foreign_keys=ON;"); !foreign_keys)
            return std::unexpected(foreign_keys.error());
        // In-memory databases already keep their full contents in SQLite's memory VFS.
        const auto cache_size_kib = options.cache_size_kib.value_or(location.in_memory ? 65'536U : 0U);
        if (options.cache_size_kib || location.in_memory) {
            if (const auto cache = connection->execute("PRAGMA cache_size=-" +
                                                       std::to_string(cache_size_kib) + ";");
                !cache)
                return std::unexpected(cache.error());
        }
        // Mapped I/O applies only to file-backed databases; explicitly write zero when disabled so nonstandard
        // SQLite builds cannot retain a compile-time mapping default from an earlier connection policy.
        if (!location.in_memory) {
            const auto mmap_size_bytes = options.mmap_size_bytes.value_or(
                options.mmap_enabled ? sqlite_mmap_limit_bytes : std::uint64_t{});
            if (const auto mmap = connection->execute("PRAGMA mmap_size=" +
                                                      std::to_string(mmap_size_bytes) + ";");
                !mmap)
                return std::unexpected(mmap.error());
        }
        // In-memory projections keep transient sort/index structures in RAM unless a benchmark explicitly overrides.
        if (options.temp_store != SqliteTempStore::database_default || location.in_memory) {
            const auto temp_store = options.temp_store == SqliteTempStore::memory ||
                                            (location.in_memory &&
                                             options.temp_store == SqliteTempStore::database_default)
                                        ? "MEMORY"
                                        : "FILE";
            if (const auto configured = connection->execute("PRAGMA temp_store=" + std::string{temp_store} + ";");
                !configured)
                return std::unexpected(configured.error());
        }
        return connection;
    }

    /// Verifies that an existing file is empty or belongs to the runtime task/artifact schema.
    /// Legacy sidecars without an application ID are accepted only when their version table already identifies a
    /// runtime component; unrelated SQLite databases are rejected without changing their journal mode or schema.
    /// @return Success for a new or recognized runtime sidecar, or a diagnostic that leaves unrelated data intact.
    [[nodiscard]] core::Result<void> verify_runtime_sidecar_identity() const {
        const auto application_id = scalar_u64("PRAGMA application_id;");
        if (!application_id)
            return std::unexpected(application_id.error());
        if (*application_id == runtime_sidecar_application_id)
            return {};
        if (*application_id != 0U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "SQLite file belongs to a different application and cannot be used as the runtime sidecar",
                "Keep the file in place and configure the project to use its runtime.sqlite sidecar."));

        const auto tables = query_text_rows(
            "SELECT name FROM sqlite_master WHERE type='table' AND name NOT LIKE 'sqlite_%';");
        if (!tables)
            return std::unexpected(tables.error());
        if (!tables->empty()) {
            const auto schema_table = query_text_rows(
                "SELECT name FROM sqlite_master WHERE type='table' AND name='runtime_schema_versions';");
            if (!schema_table)
                return std::unexpected(schema_table.error());
            if (schema_table->empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "SQLite file has application tables but is not a recognized runtime sidecar",
                    "Preserve the database and restore the project's runtime.sqlite file before reopening."));
            const auto runtime_component = query_text_rows(
                "SELECT component FROM runtime_schema_versions WHERE component IN ('task_queue','dependency_index') "
                "LIMIT 1;");
            if (!runtime_component)
                return std::unexpected(runtime_component.error());
            if (runtime_component->empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "SQLite file has no recognized task-queue or dependency-index schema",
                    "Preserve the database and restore a compatible runtime.sqlite sidecar."));
        }
        return {};
    }

    /// Installs the stable runtime application ID after a caller has verified the existing file is compatible.
    /// @return Success with the sidecar identity recorded, or an actionable SQLite write diagnostic.
    [[nodiscard]] core::Result<void> ensure_runtime_sidecar_identity() const {
        if (const auto verified = verify_runtime_sidecar_identity(); !verified)
            return std::unexpected(verified.error());
        const auto application_id = scalar_u64("PRAGMA application_id;");
        if (!application_id)
            return std::unexpected(application_id.error());
        if (*application_id == runtime_sidecar_application_id)
            return {};
        if (const auto marked = execute("PRAGMA application_id=" +
                                        std::to_string(runtime_sidecar_application_id) + ";"); !marked)
            return std::unexpected(marked.error());
        return {};
    }

    /// Runs SQLite's full-page integrity scan for explicit maintenance diagnostics.
    /// This operation is proportional to database size and must not run on the project-open request path.
    /// @return Success for a single `ok` result, or a recovery diagnostic that preserves the sidecar file.
    [[nodiscard]] core::Result<void> verify_integrity() const {
        const auto result = query_text_rows("PRAGMA integrity_check(1);");
        if (!result)
            return std::unexpected(result.error());
        if (result->size() == 1U && result->front().size() == 1U && result->front().front() == "ok")
            return {};
        const auto detail = result->empty() || result->front().empty() ? std::string{"No integrity result was returned"}
                                                                       : result->front().front();
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::projection_failure,
            "Runtime SQLite sidecar failed its integrity check: " + detail,
            "Keep runtime.sqlite unchanged and restore or repair it from a known-good copy before reopening the project."));
    }

    /// Opens an existing database without write access so a pinned query cannot mutate project state.
    /// @param path Filesystem path of the selected artifact or resource.
    /// @param mmap_enabled Whether to request mapped reads for the file-backed database.
    /// @param mmap_size_bytes Optional explicit mapping ceiling that overrides the boolean policy when present.
    /// @return Owned read-only SQLite connection, or an actionable open diagnostic.
    static core::Result<std::shared_ptr<SqliteConnection>> open_readonly(const std::filesystem::path& path,
                                                                          bool mmap_enabled = true,
                                                                          std::optional<std::uint64_t> mmap_size_bytes =
                                                                              std::nullopt) {
        return open_readonly(sqlite_file_location(path), mmap_enabled, mmap_size_bytes);
    }

    /// Opens a read-only file connection or query-only connection to a shared in-memory projection.
    /// @param location Exact SQLite database identity shared with its writer.
    /// @param mmap_enabled Whether to request mapped reads for the file-backed database.
    /// @param mmap_size_bytes Optional explicit mapping ceiling that overrides the boolean policy when present.
    /// @return Owned query-only SQLite connection, or an actionable open diagnostic.
    static core::Result<std::shared_ptr<SqliteConnection>> open_readonly(const SqliteDatabaseLocation& location,
                                                                          bool mmap_enabled = true,
                                                                          std::optional<std::uint64_t> mmap_size_bytes =
                                                                              std::nullopt) {
        if (location.in_memory && !location.memory_access_gate)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "SQLite memory reader requires its shared access gate"));
        if (mmap_size_bytes &&
            *mmap_size_bytes > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument, "SQLite mmap size must fit the signed PRAGMA limit"));
        sqlite3* handle{};
        // A shared-cache memory URI is opened read/write by SQLite; query_only restores this reader's no-write contract.
        const int open_flags = location.in_memory
                                   ? SQLITE_OPEN_READWRITE | SQLITE_OPEN_URI | SQLITE_OPEN_FULLMUTEX
                                   : SQLITE_OPEN_READONLY | SQLITE_OPEN_FULLMUTEX;
        const auto result = sqlite3_open_v2(location.sqlite_name.c_str(), &handle, open_flags, nullptr);
        if (result != SQLITE_OK) {
            const std::string message = handle ? sqlite3_errmsg(handle) : "SQLite could not allocate a connection";
            if (handle)
                sqlite3_close(handle);
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure, message,
                                                     "Check that the project projection exists and is readable."));
        }
        auto connection = std::shared_ptr<SqliteConnection>(new SqliteConnection(handle, location));
        if (location.in_memory) {
            // Shared-cache table locks otherwise fail writes with SQLITE_LOCKED; holding the shared gate for the
            // reader lifetime lets immutable snapshots overlap while writer transactions wait until they are gone.
            connection->memory_read_lock_.emplace(location.memory_access_gate->mutex);
            if (const auto query_only = connection->execute("PRAGMA query_only=ON;"); !query_only)
                return std::unexpected(query_only.error());
        }
        if (!location.in_memory) {
            // File snapshots retain their bounded private page cache; only memory readers skip this because their
            // cache is shared with the writer and reapplying a smaller reader limit could evict the RAM projection.
            if (const auto cache_limit = connection->execute("PRAGMA cache_size=-512;"); !cache_limit)
                return std::unexpected(cache_limit.error());
            const auto effective_mmap_size = mmap_size_bytes.value_or(
                mmap_enabled ? sqlite_mmap_limit_bytes : std::uint64_t{});
            if (const auto mmap = connection->execute("PRAGMA mmap_size=" +
                                                      std::to_string(effective_mmap_size) + ";");
                !mmap)
                return std::unexpected(mmap.error());
        }
        if (location.in_memory) {
            if (const auto temp_store = connection->execute("PRAGMA temp_store=MEMORY;"); !temp_store)
                return std::unexpected(temp_store.error());
        }
        return connection;
    }

    /// Reports whether this handle addresses the process-local shared in-memory database.
    [[nodiscard]] bool is_in_memory() const noexcept { return location_.in_memory; }

    /// Opens one bounded read-only peer for this exact database identity, with mmap disabled.
    [[nodiscard]] core::Result<std::shared_ptr<SqliteConnection>> open_readonly_peer() const {
        return open_readonly(location_, false, std::uint64_t{0});
    }

    /// Closes the owned SQLite connection, deferring finalization when active statements still borrow it.
    ~SqliteConnection() {
        {
            const std::scoped_lock lock{statement_mutex_};
            statement_cache_.clear();
        }
        if (handle_ == nullptr)
            return;
        const auto close_result = sqlite3_close(handle_);
        if (close_result == SQLITE_OK) {
            handle_ = nullptr;
            return;
        }

        // sqlite3_close leaves the native handle open on SQLITE_BUSY; close_v2 prevents losing that handle while
        // outstanding borrowed statements finish their RAII finalization.
        const auto deferred_result = sqlite3_close_v2(handle_);
        telemetry::log(deferred_result == SQLITE_OK ? telemetry::Severity::warning : telemetry::Severity::error,
                       "storage", "SQLite connection close required deferred finalization",
                       std::array{telemetry::Field{"recode.storage.sqlite.close_result",
                                                   static_cast<std::int64_t>(close_result)},
                                  telemetry::Field{"recode.storage.sqlite.deferred_close_result",
                                                   static_cast<std::int64_t>(deferred_result)},
                                  telemetry::Field{"recode.storage.sqlite.close_error",
                                                   std::string{sqlite3_errstr(close_result)}}});
        if (deferred_result == SQLITE_OK)
            handle_ = nullptr;
    }

    /// Prevents copying a native database handle.
    SqliteConnection(const SqliteConnection& /* Source connection whose native handle ownership cannot be copied. */) =
        delete;

    /// Prevents copying a native database handle.
    SqliteConnection& operator=(
        const SqliteConnection& /* Source connection whose native handle ownership cannot be reassigned. */) = delete;

    /// Executes one SQL statement without returning rows.
    /// @param sql SQL statement to prepare or execute.
    [[nodiscard]] core::Result<void> execute(std::string_view sql) const {
        const auto operation = sqlite_query_telemetry::operation_name(sql);
        const bool begins_memory_write = location_.in_memory && !memory_read_lock_ &&
                                         sqlite_query_telemetry::equals_keyword(operation, "begin");
        const bool ends_memory_transaction = sqlite_query_telemetry::equals_keyword(operation, "commit") ||
                                             sqlite_query_telemetry::equals_keyword(operation, "rollback");
        const bool invalidates_schema = sqlite_query_telemetry::invalidates_prepared_schema(sql);
        const bool rolls_back_transaction =
            sqlite_query_telemetry::equals_keyword(sqlite_query_telemetry::operation_name(sql), "rollback");
        const std::unique_lock cache_lock{statement_mutex_};
        // SQLite shared-cache memory databases return SQLITE_LOCKED for table-lock conflicts; hold an application
        // writer gate from BEGIN through COMMIT/ROLLBACK so snapshot readers can coexist without partial visibility.
        std::optional<std::unique_lock<std::shared_mutex>> pending_write_lock;
        if (begins_memory_write)
            pending_write_lock.emplace(location_.memory_access_gate->mutex);
        std::optional<std::unique_lock<std::shared_mutex>> standalone_memory_write_lock;
        if (location_.in_memory && !memory_read_lock_ && !memory_write_lock_ && !begins_memory_write &&
            !ends_memory_transaction)
            standalone_memory_write_lock.emplace(location_.memory_access_gate->mutex);
        auto span = sqlite_query_telemetry::begin_query_span(sql);
        span.attribute("recode.storage.sqlite.parameter_count", std::int64_t{0});
        char* message{};
        const auto result = sqlite3_exec(handle_, std::string(sql).c_str(), nullptr, nullptr, &message);
        // A multi-statement DDL batch can change part of the schema before a later statement fails.
        if (invalidates_schema)
            invalidate_statements_locked();
        // A rolled-back address-space insert can invalidate a positive in-memory ID even though SQLite is unchanged.
        if (result == SQLITE_OK && rolls_back_transaction)
            reference_address_space_ids_.clear();
        if (result != SQLITE_OK) {
            std::string text = message ? message : "SQLite statement failed";
            sqlite3_free(message);
            const auto error = core::Error::make(core::DiagnosticCode::projection_failure, std::move(text));
            span.attribute("db.response.status_code", std::to_string(result));
            sqlite_query_telemetry::fail_query_span(span, error, "execute");
            return std::unexpected(error);
        }
        if (pending_write_lock)
            memory_write_lock_.emplace(std::move(*pending_write_lock));
        if (ends_memory_transaction && memory_write_lock_)
            memory_write_lock_.reset();
        return {};
    }

    /// Executes a parameterized SQL statement with text values.
    /// @param sql SQL statement to prepare or execute.
    /// @param values Ordered values supplied to the encoder or query.
    [[nodiscard]] core::Result<void> execute(std::string_view sql, std::span<const std::string> values) const {
        const bool invalidates_schema = sqlite_query_telemetry::invalidates_prepared_schema(sql);
        const bool rolls_back_transaction =
            sqlite_query_telemetry::equals_keyword(sqlite_query_telemetry::operation_name(sql), "rollback");
        const std::unique_lock cache_lock{statement_mutex_};
        auto span = sqlite_query_telemetry::begin_query_span(sql);
        span.attribute("recode.storage.sqlite.parameter_count", static_cast<std::int64_t>(values.size()));
        auto prepared = sqlite::SqliteStatement::prepare(handle_, sql);
        if (!prepared) {
            sqlite_query_telemetry::fail_query_span(span, prepared.error(), "prepare");
            return std::unexpected(prepared.error());
        }
        auto statement = std::move(*prepared);
        const auto expected_parameter_count = statement.bind_parameter_count();
        if (values.size() > expected_parameter_count) {
            const auto error = core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite query declares " + std::to_string(expected_parameter_count) +
                    " text parameters but received " + std::to_string(values.size()));
            sqlite_query_telemetry::fail_query_span(span, error, "validate_parameter_count");
            return std::unexpected(error);
        }
        for (std::size_t index = 0; index < values.size(); ++index) {
            if (const auto bound = statement.bind_text(index + 1U, values[index]); !bound) {
                sqlite_query_telemetry::fail_query_span(span, bound.error(), "bind");
                const auto finalized = statement.finish();
                if (!finalized)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        bound.error().message + "; statement finalization also failed: " + finalized.error().message));
                return std::unexpected(bound.error());
            }
        }
        const auto stepped = statement.step();
        const auto finalized = statement.finish();
        if (invalidates_schema)
            invalidate_statements_locked();
        // A rolled-back address-space insert can invalidate a positive in-memory ID even though SQLite is unchanged.
        if (stepped && *stepped == sqlite::StepResult::done && finalized && rolls_back_transaction)
            reference_address_space_ids_.clear();
        if (!stepped) {
            sqlite_query_telemetry::fail_query_span(span, stepped.error(), "step");
            if (!finalized)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    stepped.error().message + "; statement finalization also failed: " + finalized.error().message));
            return std::unexpected(stepped.error());
        }
        if (!finalized) {
            sqlite_query_telemetry::fail_query_span(span, finalized.error(), "finalize");
            return std::unexpected(finalized.error());
        }
        if (*stepped != sqlite::StepResult::done) {
            // The execute API deliberately rejects row-producing SQL so callers cannot silently discard data.
            const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "SQLite statement unexpectedly returned a row");
            sqlite_query_telemetry::fail_query_span(span, error, "unexpected_row");
            return std::unexpected(error);
        }
        return {};
    }

    /// Executes one stable write statement through a bounded reusable statement cache without a per-row span.
    /// @param sql Stable single-statement SQL text; DDL and PRAGMA changes use direct execute and invalidate the cache.
    /// @param values Ordered UTF-8/text parameters bound to this execution.
    /// @return SQLite's changed-row count, or the first preparation, binding, stepping, or reset error.
    [[nodiscard]] core::Result<std::int64_t> execute_cached(std::string_view sql,
                                                            std::span<const std::string> values = {}) const {
        return execute_cached_impl(sql, values);
    }

    /// Executes one stable write statement with explicit text, integer, and BLOB parameter storage classes.
    /// @param sql Stable single-statement SQL text; DDL and PRAGMA changes use direct execute and invalidate the cache.
    /// @param values Ordered typed values bound to this execution.
    /// @return SQLite's changed-row count, or the first preparation, binding, stepping, or reset error.
    [[nodiscard]] core::Result<std::int64_t>
    execute_cached(std::string_view sql, std::span<const SqliteParameter> values) const {
        return execute_cached_impl(sql, values);
    }

    /// Reports SQLite's effective bind-variable ceiling for the active connection.
    /// @return Maximum bind parameter index accepted by SQLite before the statement must be split into batches.
    [[nodiscard]] std::size_t variable_limit() const {
        const std::scoped_lock lock{statement_mutex_};
        return static_cast<std::size_t>(std::max(0, sqlite3_limit(handle_, SQLITE_LIMIT_VARIABLE_NUMBER, -1)));
    }

    /// Returns one unsigned integer column from a parameterized query.
    /// @param sql SQL statement to prepare or execute.
    /// @param values Ordered values supplied to the encoder or query.
    [[nodiscard]] core::Result<std::uint64_t> scalar_u64(std::string_view sql,
                                                         std::span<const std::string> values = {}) const {
        const bool invalidates_schema = sqlite_query_telemetry::invalidates_prepared_schema(sql);
        const std::scoped_lock lock{statement_mutex_};
        // The generic scalar API can execute PRAGMAs, so release cached bytecode before a connection setting changes.
        if (invalidates_schema)
            invalidate_statements_locked();
        auto span = sqlite_query_telemetry::begin_query_span(sql);
        span.attribute("recode.storage.sqlite.parameter_count", static_cast<std::int64_t>(values.size()));
        auto prepared = sqlite::SqliteStatement::prepare(handle_, sql);
        if (!prepared) {
            sqlite_query_telemetry::fail_query_span(span, prepared.error(), "prepare");
            return std::unexpected(prepared.error());
        }
        auto statement = std::move(*prepared);
        for (std::size_t index = 0; index < values.size(); ++index) {
            if (const auto bound = statement.bind_text(index + 1U, values[index]); !bound) {
                sqlite_query_telemetry::fail_query_span(span, bound.error(), "bind");
                const auto finalized = statement.finish();
                if (!finalized)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        bound.error().message + "; statement finalization also failed: " + finalized.error().message));
                return std::unexpected(bound.error());
            }
        }
        const auto stepped = statement.step();
        if (!stepped) {
            sqlite_query_telemetry::fail_query_span(span, stepped.error(), "step");
            const auto finalized = statement.finish();
            if (!finalized)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    stepped.error().message + "; statement finalization also failed: " + finalized.error().message));
            return std::unexpected(stepped.error());
        }
        if (*stepped != sqlite::StepResult::row) {
            // A scalar query without a row violates this wrapper's result contract and is visible as a failed span.
            const auto error =
                core::Error::make(core::DiagnosticCode::projection_failure, "SQLite scalar query returned no row");
            sqlite_query_telemetry::fail_query_span(span, error, "no_row");
            const auto finalized = statement.finish();
            if (!finalized)
                return std::unexpected(finalized.error());
            return std::unexpected(error);
        }
        const auto value = static_cast<std::uint64_t>(statement.column_int64(0U));
        if (const auto finalized = statement.finish(); !finalized) {
            sqlite_query_telemetry::fail_query_span(span, finalized.error(), "finalize");
            return std::unexpected(finalized.error());
        }
        span.attribute("db.response.returned_rows", std::int64_t{1});
        return value;
    }

    /// Executes a bounded parameterized query and copies its text columns before finalizing the statement.
    /// @param sql SELECT statement with placeholders for project-owned values.
    /// @param values Ordered text parameters bound without SQL interpolation.
    /// @return Rows in query order, or the preparation, binding, stepping, or finalization error.
    [[nodiscard]] core::Result<std::vector<std::vector<std::string>>>
    query_text_rows(std::string_view sql, std::span<const std::string> values = {}) const {
        return query_text_rows_impl(sql, values, true);
    }

    /// Executes a bounded parameterized query with explicit integer and BLOB input storage classes.
    /// @param sql SELECT statement with placeholders for project-owned values.
    /// @param values Ordered text, signed-integer, or BLOB parameters bound without SQL interpolation.
    /// @return Rows in query order, or the preparation, binding, stepping, or finalization error.
    [[nodiscard]] core::Result<std::vector<std::vector<std::string>>>
    query_parameter_rows(std::string_view sql, std::span<const SqliteParameter> values) const {
        return query_parameter_rows_impl(sql, values);
    }

    /// Executes an internal per-event lookup under its enclosing batch span to avoid one child span per entity.
    /// @param sql SELECT statement with placeholders for project-owned values.
    /// @param values Ordered text parameters bound without SQL interpolation.
    /// @return Rows in query order, or the preparation, binding, stepping, or finalization error.
    [[nodiscard]] core::Result<std::vector<std::vector<std::string>>>
    query_text_rows_without_span(std::string_view sql, std::span<const std::string> values = {}) const {
        return query_text_rows_impl(sql, values, false);
    }

private:
    /// Executes a bounded text-row query with optional instrumentation at the surrounding operation boundary.
    /// @param sql SELECT statement with placeholders for project-owned values.
    /// @param values Ordered text parameters bound without SQL interpolation.
    /// @param capture_span Whether this query owns a child span or reports failures through its enclosing batch.
    /// @return Rows in query order, or the preparation, binding, stepping, or finalization error.
    [[nodiscard]] core::Result<std::vector<std::vector<std::string>>> query_text_rows_impl(
        std::string_view sql, std::span<const std::string> values, bool capture_span) const {
        const bool invalidates_schema = sqlite_query_telemetry::invalidates_prepared_schema(sql);
        const bool instrument_generated_source_file_id =
            !capture_span && sql.find("generated_source_files WHERE project_id=? AND file_id=?") !=
                                 std::string_view::npos;
        std::optional<telemetry::Span> generated_source_file_query_span;
        if (instrument_generated_source_file_id) {
            generated_source_file_query_span.emplace("storage.sqlite_connection.generated_source_file_id",
                                                      telemetry::current_operation_id(),
                                                      telemetry::SpanKind::client, "storage");
            generated_source_file_query_span->attribute("recode.storage.sqlite.query_shape",
                                                        "generated_source_file_by_id");
        }
        const auto mutex_wait_started = std::chrono::steady_clock::now();
        const std::scoped_lock lock{statement_mutex_};
        const auto mutex_acquired = std::chrono::steady_clock::now();
        if (generated_source_file_query_span)
            generated_source_file_query_span->attribute(
                "recode.storage.sqlite.statement_mutex_wait_us",
                std::chrono::duration_cast<std::chrono::microseconds>(mutex_acquired - mutex_wait_started).count());
        const auto query_execution_started = mutex_acquired;
        // PRAGMA reads and row-producing schema operations share this API, so invalidate conservatively before use.
        if (invalidates_schema)
            invalidate_statements_locked();
        std::optional<telemetry::Span> span;
        if (capture_span) {
            span.emplace(sqlite_query_telemetry::begin_query_span(sql));
            span->attribute("recode.storage.sqlite.parameter_count", static_cast<std::int64_t>(values.size()));
        }
        auto prepared = sqlite::SqliteStatement::prepare(handle_, sql);
        if (!prepared) {
            if (span)
                sqlite_query_telemetry::fail_query_span(*span, prepared.error(), "prepare");
            return std::unexpected(prepared.error());
        }
        auto statement = std::move(*prepared);
        const auto expected_parameter_count = statement.bind_parameter_count();
        if (values.size() > expected_parameter_count) {
            const auto error = core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite query declares " + std::to_string(expected_parameter_count) +
                    " text parameters but received " + std::to_string(values.size()));
            if (span)
                sqlite_query_telemetry::fail_query_span(*span, error, "validate_parameter_count");
            return std::unexpected(error);
        }
        for (std::size_t index = 0; index < values.size(); ++index) {
            if (const auto bound = statement.bind_text(index + 1U, values[index]); !bound) {
                if (span)
                    sqlite_query_telemetry::fail_query_span(*span, bound.error(), "bind");
                return std::unexpected(bound.error());
            }
        }
        std::vector<std::vector<std::string>> rows;
        for (;;) {
            const auto stepped = statement.step();
            if (!stepped) {
                if (span)
                    sqlite_query_telemetry::fail_query_span(*span, stepped.error(), "step");
                return std::unexpected(stepped.error());
            }
            if (*stepped == sqlite::StepResult::done)
                break;
            std::vector<std::string> row;
            row.reserve(statement.column_count());
            for (std::size_t column = 0; column < statement.column_count(); ++column)
                row.push_back(statement.column_text(column));
            rows.push_back(std::move(row));
        }
        if (const auto finalized = statement.finish(); !finalized) {
            if (span)
                sqlite_query_telemetry::fail_query_span(*span, finalized.error(), "finalize");
            return std::unexpected(finalized.error());
        }
        if (span)
            span->attribute("db.response.returned_rows", static_cast<std::int64_t>(rows.size()));
        if (generated_source_file_query_span) {
            generated_source_file_query_span->attribute(
                "recode.storage.sqlite.query_execution_us",
                std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                      query_execution_started)
                    .count());
            generated_source_file_query_span->attribute("recode.storage.sqlite.returned_rows",
                                                        static_cast<std::int64_t>(rows.size()));
            generated_source_file_query_span->result("query_completed");
        }
        return rows;
    }

    /// Executes a bounded query while preserving each declared SQLite parameter storage class.
    /// @param sql SELECT statement with placeholders for project-owned values.
    /// @param values Ordered text, integer, or BLOB values supplied by the caller.
    /// @return Rows copied before statement finalization, or the first preparation, binding, stepping, or finalization error.
    [[nodiscard]] core::Result<std::vector<std::vector<std::string>>> query_parameter_rows_impl(
        std::string_view sql, std::span<const SqliteParameter> values) const {
        const bool invalidates_schema = sqlite_query_telemetry::invalidates_prepared_schema(sql);
        const std::scoped_lock lock{statement_mutex_};
        if (invalidates_schema)
            invalidate_statements_locked();
        auto span = sqlite_query_telemetry::begin_query_span(sql);
        span.attribute("recode.storage.sqlite.parameter_count", static_cast<std::int64_t>(values.size()));
        auto prepared = sqlite::SqliteStatement::prepare(handle_, sql);
        if (!prepared) {
            sqlite_query_telemetry::fail_query_span(span, prepared.error(), "prepare");
            return std::unexpected(prepared.error());
        }
        auto statement = std::move(*prepared);
        for (std::size_t index = 0; index < values.size(); ++index) {
            if (const auto bound = bind_cached_parameter(statement, index + 1U, values[index]); !bound) {
                sqlite_query_telemetry::fail_query_span(span, bound.error(), "bind");
                const auto finalized = statement.finish();
                if (!finalized)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        bound.error().message + "; statement finalization also failed: " + finalized.error().message));
                return std::unexpected(bound.error());
            }
        }
        std::vector<std::vector<std::string>> rows;
        for (;;) {
            const auto stepped = statement.step();
            if (!stepped) {
                sqlite_query_telemetry::fail_query_span(span, stepped.error(), "step");
                const auto finalized = statement.finish();
                if (!finalized)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        stepped.error().message + "; statement finalization also failed: " + finalized.error().message));
                return std::unexpected(stepped.error());
            }
            if (*stepped == sqlite::StepResult::done)
                break;
            std::vector<std::string> row;
            row.reserve(statement.column_count());
            for (std::size_t column = 0; column < statement.column_count(); ++column)
                row.push_back(statement.column_text(column));
            rows.push_back(std::move(row));
        }
        if (const auto finalized = statement.finish(); !finalized) {
            sqlite_query_telemetry::fail_query_span(span, finalized.error(), "finalize");
            return std::unexpected(finalized.error());
        }
        span.attribute("db.response.returned_rows", static_cast<std::int64_t>(rows.size()));
        return rows;
    }

public:
    /// Reads effective journal, page, cache, mapping, temp-store, and synchronous PRAGMA values from this connection.
    /// @return Actual live connection settings, or the first PRAGMA query/decoding error.
    [[nodiscard]] core::Result<SqlitePragmaSettings> pragma_settings() const {
        // Keep scalar PRAGMA decoding in one place so benchmark readback applies the same shape checks to every setting.
        const auto read_text = [&](std::string_view pragma) -> core::Result<std::string> {
            const auto rows = query_text_rows(pragma);
            if (!rows)
                return std::unexpected(rows.error());
            if (rows->size() != 1U || rows->front().size() != 1U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure, "SQLite PRAGMA did not return one scalar value"));
            return rows->front().front();
        };
        // SQLite exposes PRAGMA scalars as text through this wrapper; parse the complete signed decimal value.
        const auto read_integer = [&](std::string_view pragma) -> core::Result<std::int64_t> {
            const auto text = read_text(pragma);
            if (!text)
                return std::unexpected(text.error());
            std::int64_t value{};
            const auto [end, error] = std::from_chars(text->data(), text->data() + text->size(), value);
            if (error != std::errc{} || end != text->data() + text->size())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure, "SQLite PRAGMA returned a non-integer value"));
            return value;
        };
        auto journal_mode = read_text("PRAGMA journal_mode;");
        auto page_size = read_integer("PRAGMA page_size;");
        auto cache_size = read_integer("PRAGMA cache_size;");
        // SQLite may return no row for mmap_size on the memory VFS, where mapped file reads are inapplicable.
        auto mmap_size = location_.in_memory ? core::Result<std::int64_t>{std::int64_t{0}}
                                             : read_integer("PRAGMA mmap_size;");
        auto temp_store = read_integer("PRAGMA temp_store;");
        auto synchronous = read_integer("PRAGMA synchronous;");
        if (!journal_mode || !page_size || !cache_size || !mmap_size || !temp_store || !synchronous) {
            const auto* error = !journal_mode ? &journal_mode.error()
                              : !page_size    ? &page_size.error()
                              : !cache_size   ? &cache_size.error()
                              : !mmap_size    ? &mmap_size.error()
                              : !temp_store   ? &temp_store.error()
                                              : &synchronous.error();
            return std::unexpected(*error);
        }
        return SqlitePragmaSettings{std::move(*journal_mode), *page_size, *cache_size, *mmap_size, *temp_store,
                                    *synchronous};
    }

    /// Copies cumulative cache and write counters under the statement-cache lock.
    /// @return Aggregate counters suitable for an outer batch span or benchmark delta.
    [[nodiscard]] SqliteStatementStatistics statement_statistics() const {
        const std::scoped_lock lock{statement_mutex_};
        return statement_statistics_;
    }

    /// Returns one address-space dictionary ID already resolved on this connection.
    /// @param name Canonical address-space name used as the per-connection cache key.
    /// @return Cached positive SQLite identity, or no value when this connection has not resolved the name.
    [[nodiscard]] std::optional<std::int64_t> cached_reference_address_space_id(std::string_view name) const {
        const std::scoped_lock lock{statement_mutex_};
        const auto found = reference_address_space_ids_.find(std::string{name});
        return found == reference_address_space_ids_.end() ? std::nullopt : std::optional{found->second};
    }

    /// Retains one resolved address-space ID for the lifetime of its owning SQLite connection.
    /// @param name Canonical address-space name whose dictionary mapping has been verified in SQLite.
    /// @param id Positive SQLite row identity returned by the project dictionary.
    void cache_reference_address_space_id(std::string name, std::int64_t id) const {
        const std::scoped_lock lock{statement_mutex_};
        reference_address_space_ids_.insert_or_assign(std::move(name), id);
    }

private:
    /// Owns one cached write statement and releases it before the connection handle closes.
    struct CachedStatementEntry final {
        /// Move-only statement borrowed from the enclosing live connection.
        sqlite::SqliteStatement statement;

        /// Takes ownership of one freshly prepared stable SQL statement.
        /// @param prepared Statement compiled by SQLite for this connection.
        explicit CachedStatementEntry(sqlite::SqliteStatement prepared) : statement(std::move(prepared)) {}
    };

    /// Binds one text cache parameter without changing its established storage class.
    /// @param statement Prepared cached statement receiving the value.
    /// @param index One-based placeholder index.
    /// @param value Text value copied by SQLite during the bind call.
    /// @return SQLite bind status.
    [[nodiscard]] static core::Result<void> bind_cached_parameter(sqlite::SqliteStatement& statement,
                                                                  std::size_t index,
                                                                  const std::string& value) {
        return statement.bind_text(index, value);
    }

    /// Binds one typed cache parameter without coercing integers or BLOBs through text.
    /// @param statement Prepared cached statement receiving the value.
    /// @param index One-based placeholder index.
    /// @param value Owned or synchronously borrowed text, signed integer, or BLOB value.
    /// @return SQLite bind status for the selected storage class.
    [[nodiscard]] static core::Result<void> bind_cached_parameter(sqlite::SqliteStatement& statement,
                                                                  std::size_t index,
                                                                  const SqliteParameter& value) {
        // Visit the declared parameter alternative so integers and BLOBs never pass through text affinity.
        return std::visit(
            [&](const auto& typed_value) -> core::Result<void> {
                using Value = std::remove_cvref_t<decltype(typed_value)>;
                if constexpr (std::is_same_v<Value, std::string>)
                    return statement.bind_text(index, typed_value);
                else if constexpr (std::is_same_v<Value, SqliteTextView>)
                    return statement.bind_text(index, typed_value.value);
                else if constexpr (std::is_same_v<Value, std::int64_t>)
                    return statement.bind_int64(index, typed_value);
                else if constexpr (std::is_same_v<Value, std::array<std::byte, 8U>>)
                    return statement.bind_blob(index, std::span<const std::byte>{typed_value});
                else
                    return statement.bind_blob(index, typed_value);
            },
            value);
    }

    /// Returns the payload byte count recorded for one text cache parameter.
    /// @param value Text value successfully supplied to SQLite.
    /// @return Number of bytes in the UTF-8/text payload.
    [[nodiscard]] static std::uint64_t parameter_size(const std::string& value) noexcept {
        return static_cast<std::uint64_t>(value.size());
    }

    /// Returns the payload byte count recorded for one typed cache parameter.
    /// @param value Explicit text, signed integer, or BLOB value supplied to SQLite.
    /// @return Text/BLOB byte count or the fixed signed-integer storage size.
    [[nodiscard]] static std::uint64_t parameter_size(const SqliteParameter& value) noexcept {
        // Count copied payload bytes while treating a bound integer as its fixed-width SQLite storage value.
        return std::visit(
            [](const auto& typed_value) -> std::uint64_t {
                using Value = std::remove_cvref_t<decltype(typed_value)>;
                if constexpr (std::is_same_v<Value, std::string> ||
                              std::is_same_v<Value, std::vector<std::byte>>)
                    return static_cast<std::uint64_t>(typed_value.size());
                else if constexpr (std::is_same_v<Value, SqliteTextView>)
                    return static_cast<std::uint64_t>(typed_value.value.size());
                else if constexpr (std::is_same_v<Value, std::array<std::byte, 8U>>)
                    return static_cast<std::uint64_t>(typed_value.size());
                else
                    return sizeof(typed_value);
            },
            value);
    }

    /// Saturating-adds one metric so long-lived backends cannot wrap bounded telemetry counters.
    /// @param total Cumulative counter to update.
    /// @param increment Nonnegative increment to add.
    static void add_metric(std::uint64_t& total, std::uint64_t increment) noexcept {
        const auto maximum = std::numeric_limits<std::uint64_t>::max();
        total = increment > maximum - total ? maximum : total + increment;
    }

    /// Records one call's elapsed time and the bounded slow-statement sample threshold.
    /// @param started Monotonic start time captured before cache lookup and binding.
    void record_cached_duration(std::chrono::steady_clock::time_point started) const noexcept {
        const auto elapsed = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - started).count());
        add_metric(statement_statistics_.execution_duration_nanoseconds, elapsed);
        statement_statistics_.maximum_statement_duration_nanoseconds =
            std::max(statement_statistics_.maximum_statement_duration_nanoseconds, elapsed);
        if (elapsed >= 10'000'000U)
            add_metric(statement_statistics_.slow_statement_count, 1U);
    }

    /// Releases every prepared statement after a schema or connection setting may have invalidated its bytecode.
    void invalidate_statements_locked() const noexcept {
        if (statement_cache_.empty())
            return;
        statement_cache_.clear();
        add_metric(statement_statistics_.schema_invalidations, 1U);
    }

    /// Executes one stable parameterized write and updates cumulative non-span metrics.
    /// @tparam Value Text or explicitly tagged SQLite parameter type.
    /// @param sql One stable statement whose compiled form is safe to reuse until schema invalidation.
    /// @param values Ordered values for each one-based SQLite placeholder.
    /// @return SQLite changed-row count or a diagnostic; all error paths discard unsafe cached statements.
    template <typename Value>
    [[nodiscard]] core::Result<std::int64_t> execute_cached_impl(std::string_view sql,
                                                                 std::span<const Value> values) const {
        const auto started = std::chrono::steady_clock::now();
        const std::scoped_lock lock{statement_mutex_};
        // Production projection mutations run inside an explicit gated transaction; guard standalone writes too so
        // future in-memory callers cannot accidentally bypass reader/writer serialization.
        std::optional<std::unique_lock<std::shared_mutex>> standalone_memory_write_lock;
        if (location_.in_memory && !memory_read_lock_ && !memory_write_lock_)
            standalone_memory_write_lock.emplace(location_.memory_access_gate->mutex);
        add_metric(statement_statistics_.execution_calls, 1U);
        // Keep every prepare, bind, step, and reset failure on the same counter/timing path.
        const auto failed = [&](const core::Error& error) -> core::Result<std::int64_t> {
            add_metric(statement_statistics_.failure_count, 1U);
            record_cached_duration(started);
            return std::unexpected(error);
        };
        // Cached writes are deliberately limited to one stable non-schema-changing operation.
        if (sqlite_query_telemetry::statement_count(sql) != 1U ||
            sqlite_query_telemetry::invalidates_prepared_schema(sql))
            return failed(core::Error::make(core::DiagnosticCode::invalid_argument,
                                            "Cached SQLite execution requires one stable non-DDL statement"));

        const std::string key{sql};
        auto iterator = statement_cache_.find(key);
        if (iterator == statement_cache_.end()) {
            auto prepared = sqlite::SqliteStatement::prepare(handle_, sql);
            if (!prepared)
                return failed(prepared.error());
            add_metric(statement_statistics_.preparations, 1U);
            if (statement_cache_.size() >= maximum_cached_statements) {
                // Stable reducer SQL has a small fixed working set; arbitrary eviction bounds future dynamic callers.
                statement_cache_.erase(statement_cache_.begin());
                add_metric(statement_statistics_.cache_evictions, 1U);
            }
            iterator = statement_cache_.emplace(key, CachedStatementEntry{std::move(*prepared)}).first;
        } else {
            add_metric(statement_statistics_.cache_hits, 1U);
        }

        auto& statement = iterator->second.statement;
        for (std::size_t index = 0U; index < values.size(); ++index) {
            if (const auto bound = bind_cached_parameter(statement, index + 1U, values[index]); !bound) {
                const auto error = bound.error();
                // A bind can fail after earlier placeholders succeeded, so clear the partial value set before reuse.
                if (!statement.reset_for_reuse())
                    statement_cache_.erase(iterator);
                return failed(error);
            }
            add_metric(statement_statistics_.parameter_count, 1U);
            add_metric(statement_statistics_.parameter_bytes, parameter_size(values[index]));
        }

        const auto stepped = statement.step();
        if (!stepped) {
            const auto error = stepped.error();
            // A failed step can leave SQLite's statement state undefined for retry; discard it before rollback.
            statement_cache_.erase(iterator);
            return failed(error);
        }
        if (*stepped != sqlite::StepResult::done) {
            const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Cached SQLite write unexpectedly returned a row");
            statement_cache_.erase(iterator);
            return failed(error);
        }
        const auto changed_rows = sqlite3_changes64(handle_);
        if (const auto reset = statement.reset_for_reuse(); !reset) {
            const auto error = reset.error();
            statement_cache_.erase(iterator);
            return failed(error);
        }
        record_cached_duration(started);
        return changed_rows;
    }

    /// Stores an opened SQLite connection and retains the shared database identity for its full lifetime.
    /// @param handle Native database handle owned by the wrapper.
    /// @param location File or named in-memory database identity used to open the handle.
    explicit SqliteConnection(sqlite3* handle, SqliteDatabaseLocation location)
        : handle_(handle), location_(std::move(location)) {}

    /// Converts the native last-error text into a core error value.
    /// @param fallback Fallback value used when the preferred value is unavailable.
    [[nodiscard]] core::Result<void> sqlite_error(std::string fallback) const {
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 handle_ ? std::string(sqlite3_errmsg(handle_)) : std::move(fallback)));
    }

    /// Maximum number of stable prepared writes retained by one connection.
    static constexpr std::size_t maximum_cached_statements{64U};
    /// SQLite database handle owned by this connection; cached statements are cleared before it closes.
    sqlite3* handle_{};
    /// Location and shared gate coupling this connection to the other handles for the same runtime projection.
    SqliteDatabaseLocation location_;
    /// Read lock retained for the lifetime of a named in-memory reader's pinned or live transaction connection.
    std::optional<std::shared_lock<std::shared_mutex>> memory_read_lock_;
    /// Write lock retained between BEGIN and COMMIT/ROLLBACK on the in-memory projection's writer handle.
    mutable std::optional<std::unique_lock<std::shared_mutex>> memory_write_lock_;
    /// Serializes cached statement use and protects cumulative write counters.
    mutable std::mutex statement_mutex_;
    /// Bounded stable-write cache keyed by exact SQL text.
    mutable std::unordered_map<std::string, CachedStatementEntry> statement_cache_;
    /// Small project dictionary cache that avoids a text-to-integer lookup for every reference row.
    mutable std::unordered_map<std::string, std::int64_t> reference_address_space_ids_;
    /// Cumulative counters copied into outer batch spans and benchmark reports.
    mutable SqliteStatementStatistics statement_statistics_;
};

} // namespace recode::runtime::storage
