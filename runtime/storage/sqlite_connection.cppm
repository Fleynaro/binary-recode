// Module purpose: This module owns SQLite connections through RAII, turns SQLite failures into runtime errors, and
// emits bounded OpenTelemetry client spans for executed SQL so storage calls remain visible beneath their RPC or
// service operation without exporting bound values or unredacted SQL literals.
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

/// Owns one SQLite connection and translates SQLite failures into core errors.
class SqliteConnection final {
public:
    /// Opens a SQLite database in read/write/create mode.
    /// @param path Filesystem path of the selected artifact or resource.
    static core::Result<std::shared_ptr<SqliteConnection>> open(const std::filesystem::path& path) {
        sqlite3* handle{};
        const auto result =
            sqlite3_open_v2(path.string().c_str(), &handle,
                            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX, nullptr);
        if (result != SQLITE_OK) {
            const std::string message = handle ? sqlite3_errmsg(handle) : "SQLite could not allocate a connection";
            if (handle)
                sqlite3_close(handle);
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure, message,
                                                     "Check the projection directory and SQLite installation."));
        }
        auto connection = std::shared_ptr<SqliteConnection>(new SqliteConnection(handle));
        if (const auto journal = connection->execute("PRAGMA journal_mode=WAL;"); !journal)
            return std::unexpected(journal.error());
        if (const auto foreign_keys = connection->execute("PRAGMA foreign_keys=ON;"); !foreign_keys)
            return std::unexpected(foreign_keys.error());
        return connection;
    }

    /// Opens an existing database without write access so a pinned query cannot mutate project state.
    /// @param path Filesystem path of the selected artifact or resource.
    /// @return Owned read-only SQLite connection, or an actionable open diagnostic.
    static core::Result<std::shared_ptr<SqliteConnection>> open_readonly(const std::filesystem::path& path) {
        sqlite3* handle{};
        const auto result = sqlite3_open_v2(path.string().c_str(), &handle,
                                            SQLITE_OPEN_READONLY | SQLITE_OPEN_FULLMUTEX, nullptr);
        if (result != SQLITE_OK) {
            const std::string message = handle ? sqlite3_errmsg(handle) : "SQLite could not allocate a connection";
            if (handle)
                sqlite3_close(handle);
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure, message,
                                                     "Check that the project projection exists and is readable."));
        }
        auto connection = std::shared_ptr<SqliteConnection>(new SqliteConnection(handle));
        // A pinned reference reader serves bounded pages from the disk-backed projection; cap its private cache so
        // concurrent snapshots cannot each retain SQLite's multi-megabyte default page budget.
        if (const auto cache_limit = connection->execute("PRAGMA cache_size=-512;"); !cache_limit)
            return std::unexpected(cache_limit.error());
        return connection;
    }

    /// Closes the owned SQLite connection, deferring finalization when active statements still borrow it.
    ~SqliteConnection() {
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
        auto span = sqlite_query_telemetry::begin_query_span(sql);
        span.attribute("recode.storage.sqlite.parameter_count", std::int64_t{0});
        char* message{};
        const auto result = sqlite3_exec(handle_, std::string(sql).c_str(), nullptr, nullptr, &message);
        if (result != SQLITE_OK) {
            std::string text = message ? message : "SQLite statement failed";
            sqlite3_free(message);
            const auto error = core::Error::make(core::DiagnosticCode::projection_failure, std::move(text));
            span.attribute("db.response.status_code", std::to_string(result));
            sqlite_query_telemetry::fail_query_span(span, error, "execute");
            return std::unexpected(error);
        }
        return {};
    }

    /// Executes a parameterized SQL statement with text values.
    /// @param sql SQL statement to prepare or execute.
    /// @param values Ordered values supplied to the encoder or query.
    [[nodiscard]] core::Result<void> execute(std::string_view sql, std::span<const std::string> values) const {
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
        const auto finalized = statement.finish();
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

    /// Returns one unsigned integer column from a parameterized query.
    /// @param sql SQL statement to prepare or execute.
    /// @param values Ordered values supplied to the encoder or query.
    [[nodiscard]] core::Result<std::uint64_t> scalar_u64(std::string_view sql,
                                                         std::span<const std::string> values = {}) const {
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
                return std::unexpected(bound.error());
            }
        }
        std::vector<std::vector<std::string>> rows;
        for (;;) {
            const auto stepped = statement.step();
            if (!stepped) {
                sqlite_query_telemetry::fail_query_span(span, stepped.error(), "step");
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

private:
    /// Stores an already-open native SQLite connection.
    /// @param handle Native database, process, or socket handle owned by the wrapper.
    explicit SqliteConnection(sqlite3* handle) : handle_(handle) {}

    /// Converts the native last-error text into a core error value.
    /// @param fallback Fallback value used when the preferred value is unavailable.
    [[nodiscard]] core::Result<void> sqlite_error(std::string fallback) const {
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 handle_ ? std::string(sqlite3_errmsg(handle_)) : std::move(fallback)));
    }

    /// SQLite database handle owned by this connection.
    sqlite3* handle_{};
};

} // namespace recode::runtime::storage
