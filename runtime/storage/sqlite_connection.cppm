// Module purpose: This module owns SQLite connections through RAII and converts database failures into runtime errors,
// centralizing connection lifetime and diagnostics.
module;

#include <sqlite3.h>

export module recode.runtime.storage.sqlite_connection;

import std;
import recode.core.diagnostics;
import recode.runtime.telemetry;
import recode.runtime.storage.sqlite.statement;

export namespace recode::runtime::storage {

namespace core = recode::core;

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
        char* message{};
        const auto result = sqlite3_exec(handle_, std::string(sql).c_str(), nullptr, nullptr, &message);
        if (result != SQLITE_OK) {
            std::string text = message ? message : "SQLite statement failed";
            sqlite3_free(message);
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure, std::move(text)));
        }
        return {};
    }

    /// Executes a parameterized SQL statement with text values.
    /// @param sql SQL statement to prepare or execute.
    /// @param values Ordered values supplied to the encoder or query.
    [[nodiscard]] core::Result<void> execute(std::string_view sql, std::span<const std::string> values) const {
        auto prepared = sqlite::SqliteStatement::prepare(handle_, sql);
        if (!prepared)
            return std::unexpected(prepared.error());
        auto statement = std::move(*prepared);
        for (std::size_t index = 0; index < values.size(); ++index) {
            if (const auto bound = statement.bind_text(index + 1U, values[index]); !bound) {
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
            if (!finalized)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    stepped.error().message + "; statement finalization also failed: " + finalized.error().message));
            return std::unexpected(stepped.error());
        }
        if (!finalized)
            return std::unexpected(finalized.error());
        if (*stepped != sqlite::StepResult::done)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite statement unexpectedly returned a row"));
        return {};
    }

    /// Returns one unsigned integer column from a parameterized query.
    /// @param sql SQL statement to prepare or execute.
    /// @param values Ordered values supplied to the encoder or query.
    [[nodiscard]] core::Result<std::uint64_t> scalar_u64(std::string_view sql,
                                                         std::span<const std::string> values = {}) const {
        auto prepared = sqlite::SqliteStatement::prepare(handle_, sql);
        if (!prepared)
            return std::unexpected(prepared.error());
        auto statement = std::move(*prepared);
        for (std::size_t index = 0; index < values.size(); ++index) {
            if (const auto bound = statement.bind_text(index + 1U, values[index]); !bound) {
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
            const auto finalized = statement.finish();
            if (!finalized)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    stepped.error().message + "; statement finalization also failed: " + finalized.error().message));
            return std::unexpected(stepped.error());
        }
        if (*stepped != sqlite::StepResult::row) {
            const auto finalized = statement.finish();
            if (!finalized)
                return std::unexpected(finalized.error());
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::projection_failure, "SQLite scalar query returned no row"));
        }
        const auto value = static_cast<std::uint64_t>(statement.column_int64(0U));
        if (const auto finalized = statement.finish(); !finalized)
            return std::unexpected(finalized.error());
        return value;
    }

    /// Executes a bounded parameterized query and copies its text columns before finalizing the statement.
    /// @param sql SELECT statement with placeholders for project-owned values.
    /// @param values Ordered text parameters bound without SQL interpolation.
    /// @return Rows in query order, or the preparation, binding, stepping, or finalization error.
    [[nodiscard]] core::Result<std::vector<std::vector<std::string>>>
    query_text_rows(std::string_view sql, std::span<const std::string> values = {}) const {
        auto prepared = sqlite::SqliteStatement::prepare(handle_, sql);
        if (!prepared)
            return std::unexpected(prepared.error());
        auto statement = std::move(*prepared);
        for (std::size_t index = 0; index < values.size(); ++index) {
            if (const auto bound = statement.bind_text(index + 1U, values[index]); !bound)
                return std::unexpected(bound.error());
        }
        std::vector<std::vector<std::string>> rows;
        for (;;) {
            const auto stepped = statement.step();
            if (!stepped)
                return std::unexpected(stepped.error());
            if (*stepped == sqlite::StepResult::done)
                break;
            std::vector<std::string> row;
            row.reserve(statement.column_count());
            for (std::size_t column = 0; column < statement.column_count(); ++column)
                row.push_back(statement.column_text(column));
            rows.push_back(std::move(row));
        }
        if (const auto finalized = statement.finish(); !finalized)
            return std::unexpected(finalized.error());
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
