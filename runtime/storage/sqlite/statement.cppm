// Module purpose: This module owns SQLite statement preparation, binding, stepping, and finalization so prepared
// database resources are always released safely.
module;

#include <sqlite3.h>

export module recode.runtime.storage.sqlite.statement;

import recode.core.diagnostics;
import std;

export namespace recode::runtime::storage::sqlite {

namespace core = recode::core;

/// Identifies whether one SQLite statement produced a row or completed its execution.
enum class StepResult : std::uint8_t { row, done };

/// Owns one prepared SQLite statement and checks binding, stepping, and explicit finalization results.
/// The database connection is borrowed and must outlive this statement; destruction finalizes any unfinished handle.
class SqliteStatement final {
public:
    /// Prepares SQL against a borrowed native database handle without exposing SQLite types through the module API.
    /// @param database_handle Non-null pointer to an open sqlite3 connection owned by `SqliteConnection`.
    /// @param sql One SQL statement whose lifetime only needs to cover this call.
    /// @return A move-only prepared statement, or the native preparation error.
    [[nodiscard]] static core::Result<SqliteStatement> prepare(void* database_handle, std::string_view sql) {
        auto* database = static_cast<sqlite3*>(database_handle);
        if (database == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite statement requires an open database connection"));
        sqlite3_stmt* statement{};
        const std::string sql_text{sql};
        const auto result = sqlite3_prepare_v2(database, sql_text.c_str(), -1, &statement, nullptr);
        if (result != SQLITE_OK) {
            const auto error = make_error(database, "Unable to prepare SQLite statement");
            if (statement != nullptr)
                static_cast<void>(sqlite3_finalize(statement));
            return std::unexpected(error);
        }
        if (statement == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite statement did not contain executable SQL"));
        return SqliteStatement{database, statement};
    }

    /// Finalizes the owned statement when it has not already been finalized explicitly.
    ~SqliteStatement() {
        if (statement_ != nullptr)
            static_cast<void>(sqlite3_finalize(statement_));
    }

    /// Transfers statement ownership while leaving the borrowed database connection unchanged.
    /// @param other Existing object whose state is transferred into the new value.
    SqliteStatement(SqliteStatement&& other) noexcept
        : database_(std::exchange(other.database_, nullptr)), statement_(std::exchange(other.statement_, nullptr)) {}

    /// Finalizes any currently owned statement before taking ownership from another wrapper.
    /// @param other Existing object whose state is transferred into the new value.
    SqliteStatement& operator=(SqliteStatement&& other) noexcept {
        if (this == &other)
            return *this;
        if (statement_ != nullptr)
            static_cast<void>(sqlite3_finalize(statement_));
        database_ = std::exchange(other.database_, nullptr);
        statement_ = std::exchange(other.statement_, nullptr);
        return *this;
    }

    /// Prevents copying the unique prepared-statement handle.
    SqliteStatement(const SqliteStatement& /* Source statement whose native handle ownership cannot be copied. */) =
        delete;

    /// Prevents copying the unique prepared-statement handle.
    SqliteStatement& operator=(
        const SqliteStatement& /* Source statement whose native handle ownership cannot be reassigned. */) = delete;

    /// Binds a text value at a one-based SQLite parameter index and checks SQLite's return code.
    /// @param index One-based parameter position reported by the SQL statement.
    /// @param value Text bytes to bind; SQLite copies them before this call returns.
    /// @return Success or a diagnostic for an invalid index, oversized value, or native bind failure.
    [[nodiscard]] core::Result<void> bind_text(std::size_t index, std::string_view value) {
        if (statement_ == nullptr || index == 0U || index > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite bind requires an active statement and valid index"));
        if (value.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite text parameter exceeds the supported size"));
        const auto result = sqlite3_bind_text(statement_, static_cast<int>(index), value.data(),
                                              static_cast<int>(value.size()), SQLITE_TRANSIENT);
        if (result != SQLITE_OK)
            return std::unexpected(make_error(database_, "Unable to bind SQLite text parameter"));
        return {};
    }

    /// Advances statement execution and distinguishes result rows from completion.
    /// @return `row` when a result row is available, `done` when execution is complete, or a SQLite diagnostic.
    [[nodiscard]] core::Result<StepResult> step() {
        if (statement_ == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite step requires an active statement"));
        const auto result = sqlite3_step(statement_);
        if (result == SQLITE_ROW)
            return StepResult::row;
        if (result == SQLITE_DONE)
            return StepResult::done;
        return std::unexpected(make_error(database_, "SQLite statement execution failed"));
    }

    /// Reads one signed 64-bit integer column from the current row.
    /// @param index Zero-based result-column index.
    /// @return The SQLite integer value; callers must have observed `StepResult::row` first.
    [[nodiscard]] std::int64_t column_int64(std::size_t index) const noexcept {
        return sqlite3_column_int64(statement_, static_cast<int>(index));
    }

    /// Copies one SQLite text column, preserving its exact byte length until the statement is finalized.
    /// @param index Zero-based result-column index.
    /// @return Column bytes as text; SQL NULL maps to an empty string and callers distinguish that via schema.
    [[nodiscard]] std::string column_text(std::size_t index) const {
        const auto* value = sqlite3_column_text(statement_, static_cast<int>(index));
        const auto length = sqlite3_column_bytes(statement_, static_cast<int>(index));
        return value == nullptr || length <= 0
                   ? std::string{}
                   : std::string{reinterpret_cast<const char*>(value), static_cast<std::size_t>(length)};
    }

    /// Returns the number of result columns exposed by the active SELECT statement.
    [[nodiscard]] std::size_t column_count() const noexcept {
        return static_cast<std::size_t>(sqlite3_column_count(statement_));
    }

    /// Finalizes the statement now and reports SQLite's finalization result.
    /// @return Success or the deferred step/finalization diagnostic; later destruction is a no-op.
    [[nodiscard]] core::Result<void> finish() {
        if (statement_ == nullptr)
            return {};
        auto* statement = std::exchange(statement_, nullptr);
        const auto result = sqlite3_finalize(statement);
        if (result != SQLITE_OK)
            return std::unexpected(make_error(database_, "Unable to finalize SQLite statement"));
        database_ = nullptr;
        return {};
    }

private:
    /// Stores a prepared statement paired with the borrowed connection needed for diagnostics.
    /// @param database SQLite or Function ID database used by this operation.
    /// @param statement Prepared SQLite statement to execute or inspect.
    SqliteStatement(sqlite3* database, sqlite3_stmt* statement) noexcept : database_(database), statement_(statement) {}

    /// Converts the active connection's error text into the runtime projection diagnostic category.
    /// @param database SQLite or Function ID database used by this operation.
    /// @param fallback Fallback value used when the preferred value is unavailable.
    [[nodiscard]] static core::Error make_error(sqlite3* database, std::string fallback) {
        return core::Error::make(core::DiagnosticCode::projection_failure,
                                 database != nullptr ? std::string{sqlite3_errmsg(database)} : std::move(fallback));
    }

    /// Function ID database used by the matching operation.
    sqlite3* database_{};
    /// Prepared SQLite statement owned by this wrapper.
    sqlite3_stmt* statement_{};
};

} // namespace recode::runtime::storage::sqlite
