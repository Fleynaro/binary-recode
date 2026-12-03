// Module purpose: Verifies SQLite mmap and in-memory projection configuration independently. The tests protect the
// enabled mmap default, opt-in volatile database lifecycle, and reader/writer synchronization needed by pinned views.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests.sqlite_ram_mode;

import recode.runtime.tests;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.sqlite_runtime_configuration;
import std;

namespace recode::runtime::tests {
namespace {

namespace storage = recode::runtime::storage;

/// Verifies independent setting defaults, dotenv precedence, process overrides, and safe malformed-value fallbacks.
/// These assertions protect the public distinction between mmap tuning and an ephemeral in-memory projection.
TEST(SqliteRuntimeConfigurationTest, ResolvesMmapAndRamModeIndependently) {
    const auto defaults =
        storage::resolve_sqlite_runtime_configuration(std::nullopt, std::nullopt, std::nullopt, std::nullopt);
    EXPECT_FALSE(defaults.ram_mode);
    EXPECT_TRUE(defaults.mmap_enabled);
    EXPECT_EQ(defaults.ram_mode_source, storage::SqliteConfigurationSource::default_value);
    EXPECT_EQ(defaults.mmap_source, storage::SqliteConfigurationSource::default_value);
    EXPECT_FALSE(defaults.invalid_ram_mode_override);
    EXPECT_FALSE(defaults.invalid_mmap_override);

    const auto dotenv = storage::resolve_sqlite_runtime_configuration(
        std::nullopt, std::nullopt,
        "# local settings\nexport RECODE_SQLITE_RAM_MODE = 'on'\nRECODE_SQLITE_MMAP_ENABLED=off\n",
        "RECODE_SQLITE_RAM_MODE=off\nRECODE_SQLITE_MMAP_ENABLED=on\n");
    EXPECT_TRUE(dotenv.ram_mode);
    EXPECT_FALSE(dotenv.mmap_enabled);
    EXPECT_EQ(dotenv.ram_mode_source, storage::SqliteConfigurationSource::executable_dotenv);
    EXPECT_EQ(dotenv.mmap_source, storage::SqliteConfigurationSource::executable_dotenv);
    EXPECT_FALSE(dotenv.invalid_ram_mode_override);
    EXPECT_FALSE(dotenv.invalid_mmap_override);

    const auto working_directory = storage::resolve_sqlite_runtime_configuration(
        std::nullopt, std::nullopt, "# no sqlite setting\n",
        "RECODE_SQLITE_RAM_MODE=off\nRECODE_SQLITE_MMAP_ENABLED=off\n");
    EXPECT_FALSE(working_directory.ram_mode);
    EXPECT_FALSE(working_directory.mmap_enabled);
    EXPECT_EQ(working_directory.ram_mode_source, storage::SqliteConfigurationSource::working_directory_dotenv);
    EXPECT_EQ(working_directory.mmap_source, storage::SqliteConfigurationSource::working_directory_dotenv);

    const auto process = storage::resolve_sqlite_runtime_configuration(
        "TrUe", "0", "RECODE_SQLITE_RAM_MODE=off\nRECODE_SQLITE_MMAP_ENABLED=on\n", std::nullopt);
    EXPECT_TRUE(process.ram_mode);
    EXPECT_FALSE(process.mmap_enabled);
    EXPECT_EQ(process.ram_mode_source, storage::SqliteConfigurationSource::process_environment);
    EXPECT_EQ(process.mmap_source, storage::SqliteConfigurationSource::process_environment);
    EXPECT_FALSE(process.invalid_ram_mode_override);
    EXPECT_FALSE(process.invalid_mmap_override);

    const auto invalid = storage::resolve_sqlite_runtime_configuration("sometimes", "invalid", std::nullopt,
                                                                        std::nullopt);
    EXPECT_FALSE(invalid.ram_mode);
    EXPECT_TRUE(invalid.mmap_enabled);
    EXPECT_TRUE(invalid.invalid_ram_mode_override);
    EXPECT_TRUE(invalid.invalid_mmap_override);
}

TEST(SqliteRuntimeConfigurationTest, ResolvesMasmNonStrictErrorsFromDotenvWithStrictOptOut) {
    EXPECT_TRUE(storage::resolve_masm_non_strict_errors(std::nullopt, std::nullopt, std::nullopt));
    EXPECT_TRUE(storage::resolve_masm_non_strict_errors(
        std::nullopt, "RECODE_MASM_NON_STRICT_ERRORS=on\n", "RECODE_MASM_NON_STRICT_ERRORS=off\n"));
    EXPECT_FALSE(storage::resolve_masm_non_strict_errors(
        "0", "RECODE_MASM_NON_STRICT_ERRORS=on\n", std::nullopt));
    EXPECT_TRUE(storage::resolve_masm_non_strict_errors("invalid", std::nullopt, std::nullopt));
}

/// Verifies file-backed databases retain WAL/FULL durability while mmap is enabled by default and can be disabled.
/// The read and write connections must report the same requested mmap policy for their separate handles.
TEST(SqliteMmapConnectionTest, EnablesMappedIoByDefaultAndHonorsExplicitDisable) {
    const auto directory = temporary_project_path("sqlite-mmap-mode");
    const auto database_path = directory / "projection.sqlite";

    auto default_writer = storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(default_writer) << (default_writer ? "" : default_writer.error().message);
    const auto default_writer_settings = (*default_writer)->pragma_settings();
    ASSERT_TRUE(default_writer_settings)
        << (default_writer_settings ? "" : default_writer_settings.error().message);
    EXPECT_EQ(default_writer_settings->journal_mode, "wal");
    EXPECT_GT(default_writer_settings->mmap_size_bytes, 0);
    EXPECT_GE(default_writer_settings->synchronous, 2);

    auto default_reader = storage::SqliteConnection::open_readonly(database_path);
    ASSERT_TRUE(default_reader) << (default_reader ? "" : default_reader.error().message);
    const auto default_reader_settings = (*default_reader)->pragma_settings();
    ASSERT_TRUE(default_reader_settings)
        << (default_reader_settings ? "" : default_reader_settings.error().message);
    EXPECT_GT(default_reader_settings->mmap_size_bytes, 0);

    storage::SqliteConnectionOptions disabled_options;
    disabled_options.mmap_enabled = false;
    const auto disabled_path = directory / "projection-no-mmap.sqlite";
    auto disabled_writer = storage::SqliteConnection::open(disabled_path, disabled_options);
    ASSERT_TRUE(disabled_writer) << (disabled_writer ? "" : disabled_writer.error().message);
    const auto disabled_writer_settings = (*disabled_writer)->pragma_settings();
    ASSERT_TRUE(disabled_writer_settings)
        << (disabled_writer_settings ? "" : disabled_writer_settings.error().message);
    EXPECT_EQ(disabled_writer_settings->mmap_size_bytes, 0);

    auto disabled_reader = storage::SqliteConnection::open_readonly(disabled_path, false);
    ASSERT_TRUE(disabled_reader) << (disabled_reader ? "" : disabled_reader.error().message);
    const auto disabled_reader_settings = (*disabled_reader)->pragma_settings();
    ASSERT_TRUE(disabled_reader_settings)
        << (disabled_reader_settings ? "" : disabled_reader_settings.error().message);
    EXPECT_EQ(disabled_reader_settings->mmap_size_bytes, 0);

    disabled_reader->reset();
    disabled_writer->reset();
    default_reader->reset();
    default_writer->reset();
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    EXPECT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies migrated file projections reopen in DELETE mode without leaving WAL sidecars.
/// FULL synchronous transactions remain durable while the rollback journal is removed after each commit.
TEST(SqliteProjectionJournalModeTest, KeepsMigratedProjectionOutOfWalAcrossReopen) {
    const auto directory = temporary_project_path("sqlite-delete-journal");
    const auto database_path = directory / "projection.sqlite";
    storage::SqliteConnectionOptions options;
    options.journal_mode = storage::SqliteJournalMode::delete_;

    auto writer = storage::SqliteConnection::open(database_path, options);
    ASSERT_TRUE(writer) << (writer ? "" : writer.error().message);
    const auto settings = (*writer)->pragma_settings();
    ASSERT_TRUE(settings) << (settings ? "" : settings.error().message);
    EXPECT_EQ(settings->journal_mode, "delete");
    EXPECT_GE(settings->synchronous, 2);
    ASSERT_TRUE((*writer)->execute("CREATE TABLE migration_probe(value INTEGER NOT NULL);"));
    ASSERT_TRUE((*writer)->execute("INSERT INTO migration_probe(value) VALUES(42);"));
    writer->reset();

    EXPECT_FALSE(std::filesystem::exists(database_path.string() + "-wal"));
    EXPECT_FALSE(std::filesystem::exists(database_path.string() + "-shm"));
    auto reopened = storage::SqliteConnection::open(database_path, options);
    ASSERT_TRUE(reopened) << (reopened ? "" : reopened.error().message);
    const auto reopened_settings = (*reopened)->pragma_settings();
    ASSERT_TRUE(reopened_settings) << (reopened_settings ? "" : reopened_settings.error().message);
    EXPECT_EQ(reopened_settings->journal_mode, "delete");
    const auto value = (*reopened)->scalar_u64("SELECT value FROM migration_probe;");
    ASSERT_TRUE(value) << (value ? "" : value.error().message);
    EXPECT_EQ(*value, 42U);
    reopened->reset();

    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    EXPECT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Keeps an existing WAL projection usable when a pinned reader blocks its requested DELETE-mode transition.
/// The open falls back to the current WAL mode; the next idle open can retry the migration preference.
TEST(SqliteProjectionJournalModeTest, KeepsWalWhenActiveReaderBlocksDeleteTransition) {
    const auto directory = temporary_project_path("sqlite-delete-transition-reader");
    const auto database_path = directory / "projection.sqlite";

    auto writer = storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(writer) << (writer ? "" : writer.error().message);
    ASSERT_TRUE((*writer)->execute("CREATE TABLE transition_probe(value INTEGER NOT NULL);"));
    ASSERT_TRUE((*writer)->execute("INSERT INTO transition_probe(value) VALUES(42);"));

    auto reader = storage::SqliteConnection::open_readonly(database_path);
    ASSERT_TRUE(reader) << (reader ? "" : reader.error().message);
    ASSERT_TRUE((*reader)->execute("BEGIN;"));
    const auto pinned_value = (*reader)->scalar_u64("SELECT value FROM transition_probe;");
    ASSERT_TRUE(pinned_value) << (pinned_value ? "" : pinned_value.error().message);
    EXPECT_EQ(*pinned_value, 42U);
    writer->reset();

    storage::SqliteConnectionOptions delete_options;
    delete_options.journal_mode = storage::SqliteJournalMode::delete_;
    delete_options.busy_timeout = std::chrono::milliseconds{100};
    auto reopened = storage::SqliteConnection::open(database_path, delete_options);
    ASSERT_TRUE(reopened) << (reopened ? "" : reopened.error().message);
    const auto settings = (*reopened)->pragma_settings();
    ASSERT_TRUE(settings) << (settings ? "" : settings.error().message);
    EXPECT_EQ(settings->journal_mode, "wal");
    const auto reopened_value = (*reopened)->scalar_u64("SELECT value FROM transition_probe;");
    ASSERT_TRUE(reopened_value) << (reopened_value ? "" : reopened_value.error().message);
    EXPECT_EQ(*reopened_value, 42U);
    const auto still_pinned_value = (*reader)->scalar_u64("SELECT value FROM transition_probe;");
    ASSERT_TRUE(still_pinned_value) << (still_pinned_value ? "" : still_pinned_value.error().message);
    EXPECT_EQ(*still_pinned_value, 42U);

    reopened->reset();
    reader->reset();
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    EXPECT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies named in-memory readers share projection rows and serialize writer transactions behind pinned snapshots.
/// The gate avoids SQLite shared-cache table-lock errors while preserving immutable reader visibility.
TEST(SqliteMemoryProjectionTest, SharesRowsAndWaitsForPinnedReaderBeforeWriting) {
    const auto location = storage::make_sqlite_memory_location();
    storage::SqliteConnectionOptions options;
    options.memory_database = true;

    auto writer = storage::SqliteConnection::open(location, options);
    ASSERT_TRUE(writer) << (writer ? "" : writer.error().message);
    ASSERT_TRUE((*writer)->execute("CREATE TABLE ram_mode_probe(value INTEGER NOT NULL);"));
    ASSERT_TRUE((*writer)->execute("INSERT INTO ram_mode_probe(value) VALUES(7);"));

    const auto writer_settings = (*writer)->pragma_settings();
    ASSERT_TRUE(writer_settings) << (writer_settings ? "" : writer_settings.error().message);
    EXPECT_EQ(writer_settings->journal_mode, "memory");
    EXPECT_EQ(writer_settings->mmap_size_bytes, 0);
    EXPECT_EQ(writer_settings->temp_store, 2);

    auto reader = storage::SqliteConnection::open_readonly(location);
    ASSERT_TRUE(reader) << (reader ? "" : reader.error().message);
    const auto reader_settings = (*reader)->pragma_settings();
    ASSERT_TRUE(reader_settings) << (reader_settings ? "" : reader_settings.error().message);
    EXPECT_EQ(reader_settings->mmap_size_bytes, 0);
    ASSERT_TRUE((*reader)->execute("BEGIN;"));
    const auto initial_value = (*reader)->scalar_u64("SELECT value FROM ram_mode_probe;");
    ASSERT_TRUE(initial_value) << (initial_value ? "" : initial_value.error().message);
    EXPECT_EQ(*initial_value, 7U);
    EXPECT_FALSE((*reader)->execute("INSERT INTO ram_mode_probe(value) VALUES(8);"));

    // A live/pinned memory reader keeps the shared gate for its connection lifetime, so BEGIN cannot race its view.
    auto writer_handle = *writer;
    auto write_transaction = std::async(std::launch::async, [writer_handle] {
        return writer_handle->execute("BEGIN IMMEDIATE;");
    });
    EXPECT_EQ(write_transaction.wait_for(std::chrono::milliseconds{25}), std::future_status::timeout);
    reader->reset();
    const auto transaction_started = write_transaction.get();
    write_transaction = {};
    writer_handle.reset();
    ASSERT_TRUE(transaction_started) << (transaction_started ? "" : transaction_started.error().message);
    ASSERT_TRUE((*writer)->execute("UPDATE ram_mode_probe SET value=9;"));
    ASSERT_TRUE((*writer)->execute("COMMIT;"));
    const auto updated_value = (*writer)->scalar_u64("SELECT value FROM ram_mode_probe;");
    ASSERT_TRUE(updated_value) << (updated_value ? "" : updated_value.error().message);
    EXPECT_EQ(*updated_value, 9U);

    writer->reset();
    auto recreated = storage::SqliteConnection::open(location, options);
    ASSERT_TRUE(recreated) << (recreated ? "" : recreated.error().message);
    const auto old_table = (*recreated)->query_text_rows(
        "SELECT name FROM sqlite_master WHERE type='table' AND name='ram_mode_probe';");
    ASSERT_TRUE(old_table) << (old_table ? "" : old_table.error().message);
    EXPECT_TRUE(old_table->empty());
    recreated->reset();
}

} // namespace
} // namespace recode::runtime::tests
