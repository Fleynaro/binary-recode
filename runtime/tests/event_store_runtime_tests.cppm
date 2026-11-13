// Module purpose: Covers SQLite statement behavior, active append-only event-log framing, recovery, idempotent retry,
// process-crash recovery, and rejection of superseded physical frame versions.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
// The crash-recovery case terminates its child directly at a persistence boundary.
#include <Windows.h>
#endif

export module recode.runtime.tests.event_store;

import recode.runtime.tests;
import recode.core;
import recode.runtime.event_bus;
import recode.runtime.event_store.log;
import recode.runtime.event_store.codec;
import recode.runtime.analysis.coalescer;
import recode.runtime.analysis.registry;
import recode.runtime.analysis.scheduler;
import recode.runtime.analysis.read_set_currentness;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.projections.software_model.query;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.projection;
import recode.runtime.storage.retained_blob_store;
import recode.observability.telemetry;
import recode.runtime.workers.pool;
import recode.test_report_snapshots;
import recode.runtime.tests.persistence_child_process;
import std;
namespace recode::runtime::tests {
namespace {

namespace telemetry = recode::observability::telemetry;

/// Verifies prepared statements check parameter binding, report execution errors, and finalize on every path.
TEST(RuntimeInfrastructureTest, SqliteStatementChecksBindingSteppingAndFinalization) {
    const auto directory = temporary_project_path("sqlite-statement");
    const auto opened = storage::SqliteConnection::open(directory / "statement.sqlite");
    ASSERT_TRUE(opened);

    ASSERT_TRUE((*opened)->execute("CREATE TABLE values_under_test(value TEXT NOT NULL CHECK(length(value) >= 0));"));
    const std::array<std::string, 1> empty_value{""};
    ASSERT_TRUE((*opened)->execute("INSERT INTO values_under_test(value) VALUES(?);", empty_value));
    const auto empty_length = (*opened)->scalar_u64("SELECT length(value) FROM values_under_test;");
    ASSERT_TRUE(empty_length);
    EXPECT_EQ(*empty_length, 0U);

    const std::array<std::string, 1> unexpected_value{"extra"};
    const auto bind_failure = (*opened)->execute("SELECT 1;", unexpected_value);
    ASSERT_FALSE(bind_failure);
    EXPECT_FALSE(bind_failure.error().message.empty());

    ASSERT_TRUE((*opened)->execute("CREATE TABLE constrained_values(value INTEGER CHECK(value > 0));"));
    const std::array<std::string, 1> rejected_value{"-1"};
    const auto step_failure = (*opened)->execute("INSERT INTO constrained_values(value) VALUES(?);", rejected_value);
    ASSERT_FALSE(step_failure);
    EXPECT_NE(step_failure.error().message.find("CHECK constraint failed"), std::string::npos);

    const auto missing_row = (*opened)->scalar_u64("SELECT value FROM constrained_values;");
    ASSERT_FALSE(missing_row);
    EXPECT_NE(missing_row.error().message.find("returned no row"), std::string::npos);
}

/// Verifies a second connection waits briefly for a WAL writer instead of converting ordinary contention into a
/// failed queue or artifact transaction.
TEST(RuntimeInfrastructureTest, SqliteBusyTimeoutWaitsForConcurrentWriter) {
    const auto directory = temporary_project_path("sqlite-busy-timeout");
    const auto first = storage::SqliteConnection::open(directory / "shared.sqlite");
    ASSERT_TRUE(first);
    const auto second = storage::SqliteConnection::open(directory / "shared.sqlite");
    ASSERT_TRUE(second);
    ASSERT_TRUE((*first)->execute("CREATE TABLE writes(value INTEGER NOT NULL);"));
    ASSERT_TRUE((*first)->execute("BEGIN IMMEDIATE;"));

    // The independent writer must keep the first transaction open long enough to exercise SQLite's busy handler.
    std::jthread release_writer{[connection = *first] {
        std::this_thread::sleep_for(std::chrono::milliseconds{50});
        static_cast<void>(connection->execute("COMMIT;"));
    }};
    ASSERT_TRUE((*second)->execute("INSERT INTO writes(value) VALUES(1);"));
    release_writer.join();

    const auto stored_value = (*second)->scalar_u64("SELECT value FROM writes;");
    ASSERT_TRUE(stored_value);
    EXPECT_EQ(*stored_value, 1U);
}

/// Verifies runtime sidecar identity is tagged, unrelated SQLite data is rejected, and corrupt bytes are preserved.
TEST(RuntimeInfrastructureTest, RuntimeSidecarIdentityRejectsUnrelatedAndCorruptFiles) {
    const auto directory = temporary_project_path("runtime-sidecar-identity");
    const auto valid = storage::SqliteConnection::open(directory / "runtime.sqlite");
    ASSERT_TRUE(valid) << (valid ? "" : valid.error().message);
    ASSERT_TRUE((*valid)->ensure_runtime_sidecar_identity());
    ASSERT_TRUE((*valid)->verify_integrity());
    const auto application_id = (*valid)->scalar_u64("PRAGMA application_id;");
    ASSERT_TRUE(application_id);
    EXPECT_EQ(*application_id, storage::runtime_sidecar_application_id);

    const auto unrelated = storage::SqliteConnection::open(directory / "unrelated.sqlite");
    ASSERT_TRUE(unrelated) << (unrelated ? "" : unrelated.error().message);
    ASSERT_TRUE((*unrelated)->execute("CREATE TABLE unrelated_project_state(value TEXT NOT NULL);"));
    const auto rejected = (*unrelated)->ensure_runtime_sidecar_identity();
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::conflict);
    const auto preserved_table = (*unrelated)->query_text_rows(
        "SELECT name FROM sqlite_master WHERE type='table' AND name='unrelated_project_state';");
    ASSERT_TRUE(preserved_table);
    ASSERT_EQ(preserved_table->size(), 1U);

    const auto corrupt_path = directory / "corrupt.sqlite";
    const std::string corrupt_bytes{"not-a-sqlite-runtime-sidecar"};
    {
        std::ofstream corrupt_file{corrupt_path, std::ios::binary | std::ios::trunc};
        ASSERT_TRUE(corrupt_file);
        corrupt_file.write(corrupt_bytes.data(), static_cast<std::streamsize>(corrupt_bytes.size()));
        ASSERT_TRUE(corrupt_file);
    }
    const auto corrupt_open = storage::SqliteConnection::open(corrupt_path);
    EXPECT_FALSE(corrupt_open);
    std::ifstream retained_file{corrupt_path, std::ios::binary};
    ASSERT_TRUE(retained_file);
    const std::string retained_bytes{std::istreambuf_iterator<char>{retained_file},
                                     std::istreambuf_iterator<char>{}};
    EXPECT_EQ(retained_bytes, corrupt_bytes);
}

/// Verifies typed bindings survive statement reuse and direct schema changes release and reprepare cached SQL.
TEST(RuntimeInfrastructureTest, SqliteCachedTypedBindingsReuseAndInvalidateAfterSchemaChange) {
    const auto directory = temporary_project_path("sqlite-cached-typed-bindings");
    const auto opened = storage::SqliteConnection::open(directory / "typed.sqlite");
    ASSERT_TRUE(opened);
    ASSERT_TRUE((*opened)->execute(
        "CREATE TABLE typed_values(id INTEGER PRIMARY KEY, integer_value INTEGER NOT NULL, blob_value BLOB NOT NULL);"));

    const std::vector<std::byte> binary_value{std::byte{0x00}, std::byte{0xA5}};
    const std::vector<storage::SqliteParameter> first_values{std::int64_t{1}, std::int64_t{42}, binary_value};
    const std::vector<storage::SqliteParameter> second_values{std::int64_t{2}, std::int64_t{43}, binary_value};
    constexpr std::string_view insert_sql{
        "INSERT INTO typed_values(id,integer_value,blob_value) VALUES(?,?,?);"};
    ASSERT_TRUE((*opened)->execute_cached(insert_sql, first_values));
    ASSERT_TRUE((*opened)->execute_cached(insert_sql, second_values));

    auto statistics = (*opened)->statement_statistics();
    EXPECT_EQ(statistics.execution_calls, 2U);
    EXPECT_EQ(statistics.preparations, 1U);
    EXPECT_EQ(statistics.cache_hits, 1U);
    EXPECT_EQ(statistics.parameter_count, 6U);
    EXPECT_EQ(statistics.parameter_bytes, 36U);

    const auto stored_types = (*opened)->query_text_rows(
        "SELECT typeof(integer_value),typeof(blob_value),hex(blob_value) FROM typed_values WHERE id=1;");
    ASSERT_TRUE(stored_types);
    ASSERT_EQ(stored_types->size(), 1U);
    ASSERT_EQ(stored_types->front().size(), 3U);
    EXPECT_EQ(stored_types->front()[0], "integer");
    EXPECT_EQ(stored_types->front()[1], "blob");
    EXPECT_EQ(stored_types->front()[2], "00A5");
    EXPECT_TRUE(std::holds_alternative<std::int64_t>(storage::sqlite_integer_or_text("9223372036854775807")));
    EXPECT_TRUE(std::holds_alternative<std::string>(storage::sqlite_integer_or_text("9223372036854775808")));

    ASSERT_TRUE((*opened)->execute("ALTER TABLE typed_values ADD COLUMN note TEXT NOT NULL DEFAULT '';"));
    const std::vector<storage::SqliteParameter> third_values{std::int64_t{3}, std::int64_t{44}, binary_value};
    ASSERT_TRUE((*opened)->execute_cached(insert_sql, third_values));
    statistics = (*opened)->statement_statistics();
    EXPECT_EQ(statistics.execution_calls, 3U);
    EXPECT_EQ(statistics.preparations, 2U);
    EXPECT_EQ(statistics.cache_hits, 1U);
    EXPECT_EQ(statistics.schema_invalidations, 1U);
}

/// Verifies cached SQLite binds copy borrowed text before a bounded projection batch can release its row storage.
TEST(RuntimeInfrastructureTest, SqliteCachedBorrowedTextViewsCopyBeforeReturning) {
    const auto directory = temporary_project_path("sqlite-borrowed-text-bindings");
    const auto opened = storage::SqliteConnection::open(directory / "borrowed.sqlite");
    ASSERT_TRUE(opened);
    ASSERT_TRUE((*opened)->execute("CREATE TABLE borrowed_values(value TEXT NOT NULL);"));

    std::string source{"migration payload"};
    const std::vector<storage::SqliteParameter> values{storage::SqliteTextView{source}};
    ASSERT_TRUE((*opened)->execute_cached(
        "INSERT INTO borrowed_values(value) VALUES(?);", values));
    source.assign("released and changed");

    const auto stored = (*opened)->query_text_rows("SELECT value FROM borrowed_values;");
    ASSERT_TRUE(stored);
    ASSERT_EQ(stored->size(), 1U);
    ASSERT_EQ(stored->front().size(), 1U);
    EXPECT_EQ(stored->front().front(), "migration payload");
}

/// Verifies that an incomplete trailing frame is discarded while a complete history record survives recovery.
TEST(RuntimeInfrastructureTest, EventLogRecoversIncompleteTail) {
    const auto directory = temporary_project_path("tail-recovery");
    const core::ProjectId project{"tail-project"};
    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    const auto correlation = core::CorrelationId{"tail-correlation"};
    const auto draft = core::events::project_created(project, correlation);
    ASSERT_TRUE((*store)->append(project, std::span{&draft, 1}));
    (*store)->close();
    {
        std::ofstream tail(directory / "events.log", std::ios::binary | std::ios::app);
        tail.write("partial", 7);
    }
    auto recovered = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(recovered);
    const auto stream = (*recovered)->read(project, core::Revision{1});
    ASSERT_TRUE(stream);
    EXPECT_EQ(stream->events.size(), 1U);
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies a current SQLite projection skips full event decoding while indexed event reads and idempotent retries
/// still verify the selected authoritative frame before returning or reusing its identity.
TEST(RuntimeInfrastructureTest, EventLogReopensFromSqliteCheckpointWithoutBuildingEventMaps) {
    const auto directory = temporary_project_path("sqlite-indexed-event-open");
    const auto log_path = directory / "events.log";
    const auto projection_path = directory / "projection.sqlite";
    const core::ProjectId project{"sqlite-indexed-event-project"};
    const core::CorrelationId correlation{"sqlite-indexed-event-correlation"};
    auto projection = std::make_shared<storage::SqliteProjectionStore>(projection_path);
    ASSERT_TRUE(projection->open(project));

    event_store::AppendOnlyLogOptions options;
    options.verify_retained_payloads_on_open = false;
    options.projection_index = projection;
    options.indexed_project = project;
    auto log = event_store::AppendOnlyLog::open(log_path, std::move(options));
    ASSERT_TRUE(log);
    ASSERT_TRUE(projection->attach_event_store(*log));

    auto first_draft = core::events::project_created(project, correlation);
    first_draft.idempotency_key = "sqlite-open-first-event";
    auto second_draft = core::events::project_created(project, correlation);
    second_draft.idempotency_key = "sqlite-open-second-event";
    const std::array initial_events{first_draft, second_draft};
    const auto initial_append = (*log)->append(project, initial_events);
    ASSERT_TRUE(initial_append) << (initial_append ? "" : initial_append.error().message);
    ASSERT_EQ(initial_append->batch.events.size(), initial_events.size());
    const auto first_id = initial_append->batch.events[0U].event_id;
    const auto second_id = initial_append->batch.events[1U].event_id;
    const auto initial_position = (*log)->history_position(project, initial_append->committed_revision);
    ASSERT_TRUE(initial_position);
    ASSERT_TRUE(*initial_position);
    ASSERT_TRUE(projection->persist_batch(
        initial_append->batch.events, std::optional<core::contracts::EventHistoryPosition>{**initial_position}));
    const auto committed_log_size = std::filesystem::file_size(log_path);

    // Releasing both owners closes the original SQLite connection and proves the next open uses persisted state.
    (*log)->close();
    (*log).reset();
    projection.reset();
    auto reopened_projection = std::make_shared<storage::SqliteProjectionStore>(projection_path);
    ASSERT_TRUE(reopened_projection->open(project));
    event_store::AppendOnlyLogOptions reopen_options;
    reopen_options.verify_retained_payloads_on_open = false;
    reopen_options.projection_index = reopened_projection;
    reopen_options.indexed_project = project;
    std::vector<telemetry::CapturedSpanRecord> recovery_spans;
    std::shared_ptr<event_store::AppendOnlyLog> reopened_log;
    {
        telemetry::SpanCaptureScope capture{"event_store.recover"};
        const auto reopened = event_store::AppendOnlyLog::open(log_path, std::move(reopen_options));
        ASSERT_TRUE(reopened) << (reopened ? "" : reopened.error().message);
        reopened_log = *reopened;
        recovery_spans = capture.spans();
    }
    ASSERT_TRUE(reopened_projection->attach_event_store(reopened_log));
    const auto recovery_span = std::ranges::find(recovery_spans, "event_store.recover",
                                                 &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(recovery_span, recovery_spans.end());
    const auto recovery_mode = std::ranges::find_if(recovery_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.event_store.recovery.mode";
    });
    ASSERT_NE(recovery_mode, recovery_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(recovery_mode->value));
    EXPECT_EQ(std::get<std::string>(recovery_mode->value), "sqlite_checkpoint_header_index");
    const auto bytes_scanned = std::ranges::find_if(recovery_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.event_store.recovery.bytes_scanned";
    });
    ASSERT_NE(bytes_scanned, recovery_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(bytes_scanned->value));
    EXPECT_LT(static_cast<std::uint64_t>(std::get<std::int64_t>(bytes_scanned->value)), committed_log_size);
    const auto idempotency_entries = std::ranges::find_if(recovery_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.event_store.recovery.idempotency_index_entry_count";
    });
    ASSERT_NE(idempotency_entries, recovery_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(idempotency_entries->value));
    EXPECT_EQ(std::get<std::int64_t>(idempotency_entries->value), 0);

    const std::array requested_ids{second_id, first_id};
    const auto selected = reopened_log->read_events(project, requested_ids);
    ASSERT_TRUE(selected);
    ASSERT_EQ(selected->size(), requested_ids.size());
    EXPECT_EQ((*selected)[0U].event_id, second_id);
    EXPECT_EQ((*selected)[1U].event_id, first_id);

    const auto duplicate = reopened_log->append(project, std::span{&second_draft, 1U});
    ASSERT_TRUE(duplicate);
    ASSERT_EQ(duplicate->batch.events.size(), 1U);
    EXPECT_EQ(duplicate->batch.events.front().event_id, second_id);
    EXPECT_EQ(std::filesystem::file_size(log_path), committed_log_size);

    // A torn tail invalidates the checkpoint shortcut; the full scanner must validate the committed frame and trim
    // only the incomplete suffix before publishing a usable history head again.
    reopened_log->close();
    reopened_log.reset();
    {
        std::ofstream tail(log_path, std::ios::binary | std::ios::app);
        ASSERT_TRUE(tail);
        tail.write("bad", 3);
        ASSERT_TRUE(tail);
    }
    event_store::AppendOnlyLogOptions fallback_options;
    fallback_options.verify_retained_payloads_on_open = false;
    fallback_options.projection_index = reopened_projection;
    fallback_options.indexed_project = project;
    std::vector<telemetry::CapturedSpanRecord> fallback_spans;
    {
        telemetry::SpanCaptureScope capture{"event_store.recover"};
        const auto recovered = event_store::AppendOnlyLog::open(log_path, std::move(fallback_options));
        ASSERT_TRUE(recovered) << (recovered ? "" : recovered.error().message);
        reopened_log = *recovered;
        fallback_spans = capture.spans();
    }
    ASSERT_TRUE(reopened_projection->attach_event_store(reopened_log));
    EXPECT_EQ(std::filesystem::file_size(log_path), committed_log_size);
    const auto fallback_span = std::ranges::find(fallback_spans, "event_store.recover",
                                                 &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(fallback_span, fallback_spans.end());
    const auto fallback_mode = std::ranges::find_if(fallback_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.event_store.recovery.mode";
    });
    ASSERT_NE(fallback_mode, fallback_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(fallback_mode->value));
    EXPECT_EQ(std::get<std::string>(fallback_mode->value), "full_event_log_scan");

    // The fast open skips event bodies, but the selected record still verifies its containing frame on demand.
    {
        std::fstream bytes(log_path, std::ios::binary | std::ios::in | std::ios::out);
        ASSERT_TRUE(bytes);
        bytes.seekg(-1, std::ios::end);
        char last_byte{};
        bytes.get(last_byte);
        ASSERT_TRUE(bytes);
        bytes.seekp(-1, std::ios::end);
        bytes.put(static_cast<char>(last_byte ^ 0x01));
        bytes.close();
        ASSERT_TRUE(bytes);
    }
    std::error_code timestamp_error;
    const auto modified_at = std::filesystem::last_write_time(log_path, timestamp_error);
    ASSERT_FALSE(timestamp_error);
    std::filesystem::last_write_time(log_path, modified_at + std::chrono::seconds{2}, timestamp_error);
    ASSERT_FALSE(timestamp_error);
    const auto corrupted = reopened_log->read_event(project, second_id);
    ASSERT_FALSE(corrupted);
    EXPECT_EQ(corrupted.error().code, core::DiagnosticCode::event_corrupt);

    // The SQL plan must use the partial key index instead of scanning all durable history for a retry.
    auto index_connection = storage::SqliteConnection::open(projection_path);
    ASSERT_TRUE(index_connection);
    const std::array idempotency_parameters{project.value(), second_draft.idempotency_key};
    const auto plan = (*index_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT event.idempotency_key,event.event_id,event.sequence_key "
        "FROM event_history AS event WHERE event.project_id=? AND event.idempotency_key<>'' "
        "AND event.idempotency_key IN (?) AND event.sequence_key=(SELECT MIN(previous.sequence_key) "
        "FROM event_history AS previous WHERE previous.project_id=event.project_id "
        "AND previous.idempotency_key=event.idempotency_key AND previous.idempotency_key<>'');",
        idempotency_parameters);
    ASSERT_TRUE(plan);
    std::string plan_text;
    for (const auto& row : *plan)
        for (const auto& cell : row)
            plan_text.append(cell).push_back(' ');
    EXPECT_NE(plan_text.find("event_history_idempotency"), std::string::npos);
    EXPECT_NE(plan_text.find("SEARCH previous USING COVERING INDEX event_history_idempotency"), std::string::npos)
        << plan_text;
    EXPECT_EQ(plan_text.find("SEARCH previous USING INDEX event_history_recent"), std::string::npos) << plan_text;

    (*index_connection).reset();
    reopened_log.reset();
    reopened_projection.reset();
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies reopened SQLite sequence lookups build one bounded per-frame offset index and reuse it for later events.
TEST(RuntimeInfrastructureTest, EventLogCachesFrameMemberOffsetsForSqliteSequenceLookups) {
    constexpr std::size_t event_count{2'048U};
    const auto directory = temporary_project_path("sqlite-frame-member-offset-cache");
    const auto log_path = directory / "events.log";
    const auto projection_path = directory / "projection.sqlite";
    const core::ProjectId project{"sqlite-frame-member-offset-project"};
    const core::CorrelationId correlation{"sqlite-frame-member-offset-correlation"};

    auto projection = std::make_shared<storage::SqliteProjectionStore>(projection_path);
    ASSERT_TRUE(projection->open(project));
    event_store::AppendOnlyLogOptions options;
    options.verify_retained_payloads_on_open = false;
    options.projection_index = projection;
    options.indexed_project = project;
    auto log = event_store::AppendOnlyLog::open(log_path, std::move(options));
    ASSERT_TRUE(log);
    ASSERT_TRUE(projection->attach_event_store(*log));

    std::vector<core::events::EventDraft> drafts;
    drafts.reserve(event_count);
    for (std::size_t index{}; index < event_count; ++index) {
        auto draft = core::events::project_created(project, correlation);
        draft.idempotency_key = "frame-member-" + std::to_string(index);
        draft.idempotency_key.append(index % 3U == 0U ? 128U : 0U, 'x');
        drafts.push_back(std::move(draft));
    }
    const auto appended = (*log)->append(project, drafts);
    ASSERT_TRUE(appended) << (appended ? "" : appended.error().message);
    ASSERT_EQ(appended->batch.events.size(), event_count);
    const auto first_id = appended->batch.events.front().event_id;
    const auto early_id = appended->batch.events[29U].event_id;
    const auto last_id = appended->batch.events.back().event_id;
    const auto position = (*log)->history_position(project, appended->committed_revision);
    ASSERT_TRUE(position);
    ASSERT_TRUE(*position);
    const auto persisted = projection->persist_batch(
        appended->batch.events, std::optional<core::contracts::EventHistoryPosition>{**position});
    ASSERT_TRUE(persisted) << (persisted ? "" : persisted.error().message);

    (*log)->close();
    (*log).reset();
    projection.reset();
    auto reopened_projection = std::make_shared<storage::SqliteProjectionStore>(projection_path);
    ASSERT_TRUE(reopened_projection->open(project));
    event_store::AppendOnlyLogOptions reopen_options;
    reopen_options.verify_retained_payloads_on_open = false;
    reopen_options.projection_index = reopened_projection;
    reopen_options.indexed_project = project;
    const auto reopened = event_store::AppendOnlyLog::open(log_path, std::move(reopen_options));
    ASSERT_TRUE(reopened) << (reopened ? "" : reopened.error().message);
    ASSERT_TRUE(reopened_projection->attach_event_store(*reopened));

    const auto read_and_capture_index = [&](const core::EventId& event_id) {
        std::vector<telemetry::CapturedSpanRecord> captured;
        {
            telemetry::SpanCaptureScope spans{"event_store.frame_member_index"};
            const auto result = (*reopened)->read_event(project, event_id);
            EXPECT_TRUE(result) << (result ? "" : result.error().message);
            if (!result || !*result)
                return std::vector<telemetry::Field>{};
            EXPECT_EQ((**result).event_id, event_id);
            captured = spans.spans();
        }
        const auto index_span = std::ranges::find(captured, "event_store.frame_member_index",
                                                  &telemetry::CapturedSpanRecord::name);
        EXPECT_NE(index_span, captured.end());
        return index_span == captured.end() ? std::vector<telemetry::Field>{} : index_span->attributes;
    };
    const auto find_attribute = [](const auto& attributes, std::string_view key) {
        return std::ranges::find_if(attributes, [key](const auto& attribute) { return attribute.key == key; });
    };

    const auto first_attributes = read_and_capture_index(early_id);
    const auto first_hit = find_attribute(first_attributes, "recode.event_store.read.frame_member_index.cache_hit");
    ASSERT_NE(first_hit, first_attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(first_hit->value));
    EXPECT_FALSE(std::get<bool>(first_hit->value));
    const auto indexed_count = find_attribute(
        first_attributes, "recode.event_store.read.frame_member_index.indexed_member_count");
    ASSERT_NE(indexed_count, first_attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(indexed_count->value));
    EXPECT_EQ(std::get<std::int64_t>(indexed_count->value), 30);
    const auto cache_bytes = find_attribute(first_attributes, "recode.event_store.read.frame_member_index.cache_bytes");
    ASSERT_NE(cache_bytes, first_attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(cache_bytes->value));
    EXPECT_GT(std::get<std::int64_t>(cache_bytes->value), 0);
    EXPECT_LE(std::get<std::int64_t>(cache_bytes->value), 8 * 1024 * 1024);

    const auto second_attributes = read_and_capture_index(last_id);
    const auto second_hit = find_attribute(second_attributes, "recode.event_store.read.frame_member_index.cache_hit");
    ASSERT_NE(second_hit, second_attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(second_hit->value));
    EXPECT_FALSE(std::get<bool>(second_hit->value));
    const auto second_indexed_count = find_attribute(
        second_attributes, "recode.event_store.read.frame_member_index.indexed_member_count");
    ASSERT_NE(second_indexed_count, second_attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(second_indexed_count->value));
    EXPECT_EQ(std::get<std::int64_t>(second_indexed_count->value),
              static_cast<std::int64_t>(event_count - 30U));

    const auto third_attributes = read_and_capture_index(first_id);
    const auto third_hit = find_attribute(third_attributes, "recode.event_store.read.frame_member_index.cache_hit");
    ASSERT_NE(third_hit, third_attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(third_hit->value));
    EXPECT_TRUE(std::get<bool>(third_hit->value));
    const auto third_indexed_count = find_attribute(
        third_attributes, "recode.event_store.read.frame_member_index.indexed_member_count");
    ASSERT_NE(third_indexed_count, third_attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(third_indexed_count->value));
    EXPECT_EQ(std::get<std::int64_t>(third_indexed_count->value), 0);

    // Extending one cached frame a member at a time exercises the moved-vector accounting path. The
    // implementation should retain the growing prefix within its 8 MiB budget rather than charging every
    // previous capacity again and eventually rescanning the prefix from the beginning.
    event_store::AppendOnlyLogOptions sequential_options;
    sequential_options.verify_retained_payloads_on_open = false;
    sequential_options.projection_index = reopened_projection;
    sequential_options.indexed_project = project;
    const auto sequential_opened = event_store::AppendOnlyLog::open(log_path, std::move(sequential_options));
    ASSERT_TRUE(sequential_opened) << (sequential_opened ? "" : sequential_opened.error().message);
    const auto sequential_log = *sequential_opened;
    ASSERT_TRUE(reopened_projection->attach_event_store(sequential_log));
    for (std::size_t index{}; index < event_count; ++index) {
        if (index + 1U == event_count) {
            std::vector<telemetry::CapturedSpanRecord> final_index_spans;
            {
                telemetry::SpanCaptureScope spans{"event_store.frame_member_index"};
                const auto result = sequential_log->read_event(project, appended->batch.events[index].event_id);
                ASSERT_TRUE(result) << (result ? "" : result.error().message);
                ASSERT_TRUE(*result);
                EXPECT_EQ((**result).event_id, appended->batch.events[index].event_id);
                final_index_spans = spans.spans();
            }
            const auto final_index_span = std::ranges::find(final_index_spans, "event_store.frame_member_index",
                                                            &telemetry::CapturedSpanRecord::name);
            ASSERT_NE(final_index_span, final_index_spans.end());
            const auto final_cache_bytes = find_attribute(
                final_index_span->attributes, "recode.event_store.read.frame_member_index.cache_bytes");
            ASSERT_NE(final_cache_bytes, final_index_span->attributes.end());
            ASSERT_TRUE(std::holds_alternative<std::int64_t>(final_cache_bytes->value));
            EXPECT_LE(std::get<std::int64_t>(final_cache_bytes->value), 8 * 1024 * 1024);
            const auto final_cache_frames = find_attribute(
                final_index_span->attributes, "recode.event_store.read.frame_member_index.cached_frame_count");
            ASSERT_NE(final_cache_frames, final_index_span->attributes.end());
            ASSERT_TRUE(std::holds_alternative<std::int64_t>(final_cache_frames->value));
            EXPECT_EQ(std::get<std::int64_t>(final_cache_frames->value), 1);
        } else {
            const auto result = sequential_log->read_event(project, appended->batch.events[index].event_id);
            ASSERT_TRUE(result) << (result ? "" : result.error().message);
            ASSERT_TRUE(*result);
            EXPECT_EQ((**result).event_id, appended->batch.events[index].event_id);
        }
    }
    sequential_log->close();

    {
        std::fstream bytes(log_path, std::ios::binary | std::ios::in | std::ios::out);
        ASSERT_TRUE(bytes);
        bytes.seekg(-1, std::ios::end);
        char last_byte{};
        bytes.get(last_byte);
        ASSERT_TRUE(bytes);
        bytes.seekp(-1, std::ios::end);
        bytes.put(static_cast<char>(last_byte ^ 0x01));
        bytes.close();
        ASSERT_TRUE(bytes);
    }
    std::error_code timestamp_error;
    const auto modified_at = std::filesystem::last_write_time(log_path, timestamp_error);
    ASSERT_FALSE(timestamp_error);
    std::filesystem::last_write_time(log_path, modified_at + std::chrono::seconds{2}, timestamp_error);
    ASSERT_FALSE(timestamp_error);
    const auto corrupted = (*reopened)->read_event(project, last_id);
    ASSERT_FALSE(corrupted);
    EXPECT_EQ(corrupted.error().code, core::DiagnosticCode::event_corrupt);

    (*reopened)->close();
    reopened_projection.reset();
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies selected history lookup follows stable event identity after a rewritten log changes physical offsets.
TEST(RuntimeInfrastructureTest, EventLogResolvesSelectedEventsFromRebuiltIdentityIndex) {
    const auto directory = temporary_project_path("event-id-index");
    const core::ProjectId project{"event-id-index-project"};
    const core::CorrelationId correlation{"event-id-index-correlation"};
    const auto make_event = [&](std::string aggregate_id, std::string idempotency_key, std::string payload) {
        return core::events::EventDraft{project, "history", std::move(aggregate_id), "HistoryRecordChanged", 1U,
                                        correlation, std::nullopt, "runtime-test", std::move(idempotency_key),
                                        std::move(payload)};
    };
    const auto create_log_variant = [&](const std::filesystem::path& path, std::string prefix_payload) {
        auto opened = event_store::AppendOnlyLog::open(path);
        EXPECT_TRUE(opened);
        if (!opened)
            return core::EventId{};
        auto prefix = make_event("prefix", "prefix-key", std::move(prefix_payload));
        const auto prefix_result = (*opened)->append(project, std::span{&prefix, 1U});
        EXPECT_TRUE(prefix_result);
        if (!prefix_result)
            return core::EventId{};
        auto selected = make_event("selected", "selected-key", "value=authoritative;");
        const auto selected_result = (*opened)->append(project, std::span{&selected, 1U});
        EXPECT_TRUE(selected_result);
        if (!selected_result)
            return core::EventId{};
        const auto event_id = selected_result->batch.events.front().event_id;
        (*opened)->close();
        return event_id;
    };

    const auto before_path = directory / "before-merge.log";
    const auto after_path = directory / "after-merge.log";
    const auto selected_id = create_log_variant(before_path, "value=x;");
    ASSERT_FALSE(selected_id.value().empty());
    const auto relocated_id = create_log_variant(after_path, "value=" + std::string(8192U, 'x') + ";");
    ASSERT_EQ(relocated_id, selected_id);

    auto reopened = event_store::AppendOnlyLog::open(after_path);
    ASSERT_TRUE(reopened);
    const auto selected = (*reopened)->read_event(project, selected_id);
    ASSERT_TRUE(selected);
    ASSERT_TRUE(*selected);
    EXPECT_EQ((**selected).event_id, selected_id);
    EXPECT_EQ((**selected).global_sequence, 2U);
    EXPECT_EQ((**selected).aggregate_id, "selected");
    EXPECT_EQ((**selected).payload, "value=authoritative;");
    const auto absent = (*reopened)->read_event(project, core::EventId{"event-not-present"});
    ASSERT_TRUE(absent);
    EXPECT_FALSE(*absent);

    // Corrupting a selected frame after open must be caught by its stored frame checksum before payload use.
    {
        std::fstream bytes(after_path, std::ios::binary | std::ios::in | std::ios::out);
        ASSERT_TRUE(bytes);
        bytes.seekg(-1, std::ios::end);
        char last_byte{};
        bytes.get(last_byte);
        ASSERT_TRUE(bytes);
        bytes.seekp(-1, std::ios::end);
        bytes.put(static_cast<char>(last_byte ^ 0x01));
        bytes.close();
        ASSERT_TRUE(bytes);
    }
    // Force a distinct filesystem fingerprint even on filesystems with coarse timestamp granularity.
    std::error_code timestamp_error;
    const auto modified_at = std::filesystem::last_write_time(after_path, timestamp_error);
    ASSERT_FALSE(timestamp_error);
    std::filesystem::last_write_time(after_path, modified_at + std::chrono::seconds{2}, timestamp_error);
    ASSERT_FALSE(timestamp_error);
    const auto corrupted = (*reopened)->read_event(project, selected_id);
    ASSERT_FALSE(corrupted);
    EXPECT_EQ(corrupted.error().code, core::DiagnosticCode::event_corrupt);

    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies repeated point reads reuse a bounded frame checksum while external file changes invalidate it.
TEST(RuntimeInfrastructureTest, EventLogCachesVerifiedFramesAndInvalidatesOnExternalChange) {
    const auto directory = temporary_project_path("event-frame-checksum-cache");
    const auto path = directory / "events.log";
    const core::ProjectId project{"event-frame-cache-project"};
    const core::CorrelationId correlation{"event-frame-cache-correlation"};
    const auto opened = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(opened);

    std::vector<core::events::EventDraft> drafts;
    for (std::size_t index{}; index < 3U; ++index) {
        drafts.emplace_back(project, "history", "cache-entity-" + std::to_string(index), "HistoryRecordChanged", 1U,
                            correlation, std::nullopt, "runtime-test", "cache-key-" + std::to_string(index),
                            "value=" + std::to_string(index) + ";");
    }
    const auto appended = (*opened)->append(project, drafts);
    ASSERT_TRUE(appended);
    const auto first_id = appended->batch.events[0U].event_id;
    const auto second_id = appended->batch.events[1U].event_id;

    const auto captured_cache_hit = [&](const core::EventId& event_id) -> std::optional<bool> {
        std::vector<telemetry::CapturedSpanRecord> captured;
        {
            telemetry::SpanCaptureScope spans{"event_store.read_event"};
            const auto result = (*opened)->read_event(project, event_id);
            EXPECT_TRUE(result);
            if (!result || !*result)
                return std::nullopt;
            captured = spans.spans();
        }
        if (captured.size() != 1U) {
            ADD_FAILURE() << "Expected one captured event read span, got " << captured.size();
            return std::nullopt;
        }
        const auto attribute = std::ranges::find_if(captured.front().attributes, [](const auto& value) {
            return value.key == "recode.event_store.read.frame_checksum_cache_hit";
        });
        if (attribute == captured.front().attributes.end()) {
            ADD_FAILURE() << "The event read span did not capture the frame checksum cache attribute";
            return std::nullopt;
        }
        if (!std::holds_alternative<bool>(attribute->value)) {
            ADD_FAILURE() << "Expected boolean cache attribute, got variant index " << attribute->value.index();
            return std::nullopt;
        }
        return std::get<bool>(attribute->value);
    };

    ASSERT_EQ(captured_cache_hit(first_id), std::optional<bool>{false});
    ASSERT_EQ(captured_cache_hit(second_id), std::optional<bool>{true});

    core::events::EventDraft appended_draft(project, "history", "cache-entity-after-append",
                                            "HistoryRecordChanged", 1U, correlation, std::nullopt,
                                            "runtime-test", "cache-key-after-append", "value=after-append;");
    const auto appended_after_cache = (*opened)->append(project, std::span{&appended_draft, 1U});
    ASSERT_TRUE(appended_after_cache);
    const auto appended_event_id = appended_after_cache->batch.events.front().event_id;
    // This store knows the write was append-only, so earlier immutable frames remain verified across its own append.
    ASSERT_EQ(captured_cache_hit(first_id), std::optional<bool>{true});

    std::vector<std::future<bool>> readers;
    readers.reserve(8U);
    for (std::size_t worker{}; worker < 8U; ++worker) {
        const auto event_id = appended->batch.events[worker % appended->batch.events.size()].event_id;
        readers.push_back(std::async(std::launch::async, [store = *opened, project, event_id] {
            const auto result = store->read_event(project, event_id);
            return result && *result && (**result).event_id == event_id;
        }));
    }
    for (auto& reader : readers)
        EXPECT_TRUE(reader.get());

    {
        std::fstream bytes(path, std::ios::binary | std::ios::in | std::ios::out);
        ASSERT_TRUE(bytes);
        bytes.seekg(-1, std::ios::end);
        char last_byte{};
        bytes.get(last_byte);
        ASSERT_TRUE(bytes);
        bytes.seekp(-1, std::ios::end);
        bytes.put(static_cast<char>(last_byte ^ 0x01));
        bytes.close();
        ASSERT_TRUE(bytes);
    }
    std::error_code timestamp_error;
    const auto modified_at = std::filesystem::last_write_time(path, timestamp_error);
    ASSERT_FALSE(timestamp_error);
    std::filesystem::last_write_time(path, modified_at + std::chrono::seconds{2}, timestamp_error);
    ASSERT_FALSE(timestamp_error);

    // The final byte belongs to the newly appended frame, so its payload checksum must be rechecked after the
    // filesystem fingerprint changes even though an older frame was already in the cache.
    const auto corrupted = (*opened)->read_event(project, appended_event_id);
    ASSERT_FALSE(corrupted);
    EXPECT_EQ(corrupted.error().code, core::DiagnosticCode::event_corrupt);

    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies indexed page hydration preserves caller order while bounding frame verification and telemetry to one batch.
TEST(RuntimeInfrastructureTest, EventLogReadsSelectedEventsInOneVerifiedBatch) {
    const auto directory = temporary_project_path("event-id-batch");
    const core::ProjectId project{"event-id-batch-project"};
    const core::CorrelationId correlation{"event-id-batch-correlation"};
    const auto opened = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(opened);

    std::vector<core::events::EventDraft> drafts;
    for (std::size_t index = 0U; index < 3U; ++index) {
        const auto value = std::to_string(index);
        drafts.emplace_back(project, "history", "batch-entity-" + value, "HistoryRecordChanged", 1U, correlation,
                            std::nullopt, "runtime-test", "batch-key-" + value, "value=" + value + ";");
    }
    const auto appended = (*opened)->append(project, drafts);
    ASSERT_TRUE(appended);
    const std::array requested_ids{appended->batch.events[2U].event_id, appended->batch.events[0U].event_id,
                                   appended->batch.events[1U].event_id};

    std::size_t captured_span_count{};
    std::vector<core::events::EventEnvelope> loaded;
    {
        telemetry::SpanCaptureScope captured_spans;
        const auto result = (*opened)->read_events(project, requested_ids);
        ASSERT_TRUE(result);
        loaded = std::move(*result);
        captured_span_count = captured_spans.spans().size();
    }
    ASSERT_EQ(loaded.size(), requested_ids.size());
    EXPECT_EQ(captured_span_count, 1U);
    for (std::size_t index = 0U; index < requested_ids.size(); ++index)
        EXPECT_EQ(loaded[index].event_id, requested_ids[index]);
    EXPECT_EQ(loaded[0U].aggregate_id, "batch-entity-2");
    EXPECT_EQ(loaded[1U].aggregate_id, "batch-entity-0");
    EXPECT_EQ(loaded[2U].aggregate_id, "batch-entity-1");

    const std::vector<core::EventId> oversized(core::contracts::maximum_event_batch_event_count + 1U,
                                               requested_ids.front());
    const auto rejected = (*opened)->read_events(project, oversized);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::invalid_argument);

    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies exact history-prefix identities survive reopen and distinguish divergent content at the same sequence.
TEST(RuntimeInfrastructureTest, EventLogHistoryPositionFingerprintsExactCommittedPrefix) {
    const auto directory = temporary_project_path("history-prefix-identity");
    const auto first_path = directory / "first.log";
    const auto divergent_path = directory / "divergent.log";
    const auto batched_path = directory / "batched.log";
    const core::ProjectId project{"history-prefix-project"};
    const core::CorrelationId correlation{"history-prefix-correlation"};
    // The first event on each physical log uses the same project sequence while changing one canonical field.
    const auto append_one = [&](const std::filesystem::path& path, std::string aggregate, std::string payload) {
        auto opened = event_store::AppendOnlyLog::open(path);
        EXPECT_TRUE(opened);
        if (!opened)
            return std::optional<core::contracts::EventHistoryPosition>{};
        auto draft = core::events::EventDraft{project, "history", std::move(aggregate), "HistoryRecordChanged", 1U,
                                              correlation, std::nullopt, "runtime-test", "history-prefix-key",
                                              std::move(payload)};
        const auto appended = (*opened)->append(project, std::span{&draft, 1U});
        EXPECT_TRUE(appended);
        if (!appended)
            return std::optional<core::contracts::EventHistoryPosition>{};
        auto position = (*opened)->history_position(project, core::Revision{1U});
        EXPECT_TRUE(position);
        if (!position || !*position)
            return std::optional<core::contracts::EventHistoryPosition>{};
        const auto result = **position;
        (*opened)->close();
        return std::optional<core::contracts::EventHistoryPosition>{result};
    };

    const auto original = append_one(first_path, "same-aggregate", "value=original;");
    ASSERT_TRUE(original);
    auto reopened_log = event_store::AppendOnlyLog::open(first_path);
    ASSERT_TRUE(reopened_log);
    const auto reopened = (*reopened_log)->history_position(project, core::Revision{1U});
    ASSERT_TRUE(reopened);
    ASSERT_TRUE(*reopened);
    EXPECT_EQ((**reopened).revision, original->revision);
    EXPECT_EQ((**reopened).last_event_id, original->last_event_id);
    EXPECT_EQ((**reopened).prefix_identity, original->prefix_identity);

    const auto divergent = append_one(divergent_path, "same-aggregate", "value=divergent;");
    ASSERT_TRUE(divergent);
    EXPECT_EQ(divergent->revision, original->revision);
    EXPECT_NE(divergent->prefix_identity, original->prefix_identity);

    auto batched_log = event_store::AppendOnlyLog::open(batched_path);
    ASSERT_TRUE(batched_log);
    auto first_draft = core::events::EventDraft{project, "history", "first", "HistoryRecordChanged", 1U,
                                                correlation, std::nullopt, "runtime-test", "batched-first-key",
                                                "value=first;"};
    auto second_draft = core::events::EventDraft{project, "history", "second", "HistoryRecordChanged", 1U,
                                                 correlation, std::nullopt, "runtime-test", "batched-second-key",
                                                 "value=second;"};
    const std::array batched_drafts{first_draft, second_draft};
    const auto batch = (*batched_log)->append(project, batched_drafts);
    ASSERT_TRUE(batch);
    const auto inside_frame = (*batched_log)->history_position(project, core::Revision{1U});
    ASSERT_TRUE(inside_frame);
    ASSERT_TRUE(*inside_frame);
    EXPECT_EQ((**inside_frame).last_event_id, batch->batch.events.front().event_id);
    const auto frame_end = (*batched_log)->history_position(project, core::Revision{2U});
    ASSERT_TRUE(frame_end);
    ASSERT_TRUE(*frame_end);
    EXPECT_EQ((**frame_end).last_event_id, batch->batch.events.back().event_id);

    auto empty_log = event_store::AppendOnlyLog::open(directory / "empty.log");
    ASSERT_TRUE(empty_log);
    const auto empty_position = (*empty_log)->history_position(project, core::Revision{0U});
    ASSERT_TRUE(empty_position);
    ASSERT_TRUE(*empty_position);
    EXPECT_FALSE((**empty_position).last_event_id);
    EXPECT_EQ((**empty_position).prefix_identity.size(), 64U);
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies positioned batches include unrelated projects in the exact global history prefix.
TEST(RuntimeInfrastructureTest, EventLogStreamsBatchesWithExactHistoryPositions) {
    const auto directory = temporary_project_path("positioned-history-batches");
    const auto project = core::ProjectId{"positioned-history-target"};
    const auto unrelated = core::ProjectId{"positioned-history-unrelated"};
    const auto correlation = core::CorrelationId{"positioned-history-correlation"};
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log);

    // Separate project appends make the target's second position cover an interleaved unrelated event.
    const auto append_one = [&](const core::ProjectId& owner, std::string aggregate, std::string key) {
        auto draft = core::events::EventDraft{owner, "history", std::move(aggregate), "HistoryRecordChanged", 1U,
                                              correlation, std::nullopt, "runtime-test", std::move(key),
                                              "value=position;"};
        return (*log)->append(owner, std::span{&draft, 1U});
    };
    const auto first = append_one(project, "target-first", "position-target-first");
    ASSERT_TRUE(first);
    ASSERT_TRUE(append_one(unrelated, "unrelated-middle", "position-unrelated-middle"));
    const auto last = append_one(project, "target-last", "position-target-last");
    ASSERT_TRUE(last);

    std::vector<core::contracts::EventHistoryPosition> positions;
    std::vector<std::uint64_t> delivered_sequences;
    const auto visited = (*log)->for_each_batch_with_position(
        project, core::Revision{1U}, 1U,
        [&](std::span<const core::events::EventEnvelope> batch,
            const core::contracts::EventHistoryPosition& position) -> core::Result<void> {
            EXPECT_EQ(batch.size(), 1U);
            if (batch.size() == 1U)
                delivered_sequences.push_back(batch.front().global_sequence);
            positions.push_back(position);
            return {};
        });
    ASSERT_TRUE(visited);
    ASSERT_EQ(positions.size(), 2U);
    ASSERT_EQ(delivered_sequences.size(), 2U);
    EXPECT_EQ(delivered_sequences[0], first->committed_revision.value);
    EXPECT_EQ(delivered_sequences[1], last->committed_revision.value);
    for (const auto& position : positions) {
        const auto exact = (*log)->history_position(project, position.revision);
        ASSERT_TRUE(exact);
        ASSERT_TRUE(*exact);
        EXPECT_EQ(position.last_event_id, (**exact).last_event_id);
        EXPECT_EQ(position.prefix_identity, (**exact).prefix_identity);
    }
    EXPECT_NE(positions[0].prefix_identity, positions[1].prefix_identity);
    (*log)->close();
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    EXPECT_FALSE(cleanup_error);
}

/// Verifies independent event-log history traversals can hold the read gate at the same time.
TEST(RuntimeInfrastructureTest, EventLogConcurrentHistoryReadersShareLock) {
    const auto directory = temporary_project_path("concurrent-history-readers");
    const auto project = core::ProjectId{"concurrent-history-project"};
    const core::CorrelationId correlation{"concurrent-history-correlation"};
    auto opened = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(opened);
    const core::events::EventDraft draft{project, "history", "record", "HistoryRecordChanged", 1U, correlation,
                                         std::nullopt, "runtime-test", "concurrent-history-event", "value=reader;"};
    ASSERT_TRUE((*opened)->append(project, std::span{&draft, 1U}));

    std::mutex visitors_mutex;
    std::condition_variable visitors_changed;
    std::size_t visitors_entered{};
    std::atomic_size_t overlapping_visitors{};
    std::atomic_bool visitor_timed_out{};
    const auto read_history = [&] {
        return (*opened)->for_each_batch_with_position(
            project, core::Revision{1U}, 1U,
            [&](std::span<const core::events::EventEnvelope> batch,
                const core::contracts::EventHistoryPosition&) -> core::Result<void> {
                EXPECT_EQ(batch.size(), 1U);
                std::unique_lock lock{visitors_mutex};
                ++visitors_entered;
                visitors_changed.notify_all();
                if (visitors_changed.wait_for(lock, std::chrono::seconds{1}, [&] { return visitors_entered == 2U; }))
                    ++overlapping_visitors;
                else
                    visitor_timed_out = true;
                return {};
            });
    };

    auto first_reader = std::async(std::launch::async, read_history);
    auto second_reader = std::async(std::launch::async, read_history);
    const auto first_result = first_reader.get();
    const auto second_result = second_reader.get();
    EXPECT_TRUE(first_result);
    EXPECT_TRUE(second_result);
    EXPECT_FALSE(visitor_timed_out.load());
    EXPECT_EQ(overlapping_visitors.load(), 2U);

    (*opened)->close();
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    EXPECT_FALSE(cleanup_error);
}

/// Verifies a global-sequence tail read skips older records while retaining only the requested project's suffix.
TEST(RuntimeInfrastructureTest, EventLogTailReadReturnsOnlyTheRequestedProjectSuffix) {
    const auto directory = temporary_project_path("tail-sequence-read");
    const auto path = directory / "events.log";
    const core::ProjectId target{"tail-target-project"};
    const core::ProjectId unrelated{"tail-unrelated-project"};
    const core::CorrelationId correlation{"tail-sequence-correlation"};
    auto opened = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(opened);

    // Interleave project appends to exercise global ordering instead of only a project's local revision history.
    const auto append_one = [&](const core::ProjectId& project, std::string aggregate_id, std::string idempotency_key) {
        const core::events::EventDraft draft{project, std::string{"test"}, std::move(aggregate_id),
                                             std::string{"TestStateChanged"}, 1U, correlation, std::nullopt,
                                             std::string{"runtime-test"}, std::move(idempotency_key),
                                             std::string{"value=tail;"}};
        auto committed = (*opened)->append(project, std::span{&draft, 1U});
        EXPECT_TRUE(committed);
        return committed;
    };

    ASSERT_TRUE(append_one(unrelated, "unrelated-first", "unrelated-first-key"));
    const auto target_first = append_one(target, "target-first", "target-first-key");
    ASSERT_TRUE(target_first);
    ASSERT_TRUE(append_one(unrelated, "unrelated-middle", "unrelated-middle-key"));
    const auto target_last = append_one(target, "target-last", "target-last-key");
    ASSERT_TRUE(target_last);

    const auto target_first_sequence = target_first->batch.events.front().global_sequence;
    const auto target_last_sequence = target_last->batch.events.front().global_sequence;
    const auto full_target_stream = (*opened)->read(target, core::Revision{target_first_sequence});
    ASSERT_TRUE(full_target_stream);
    ASSERT_EQ(full_target_stream->events.size(), 2U);
    EXPECT_EQ(full_target_stream->events.back().aggregate_id, "target-last");

    const auto suffix = (*opened)->read(target, core::Revision{target_last_sequence});
    ASSERT_TRUE(suffix);
    ASSERT_EQ(suffix->events.size(), 1U);
    EXPECT_EQ(suffix->events.front().aggregate_id, "target-last");
    EXPECT_EQ(suffix->events.front().global_sequence, target_last_sequence);

    (*opened)->close();
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies bounded history callbacks and partial bulk retry preserve event order and stable identities.
TEST(RuntimeInfrastructureTest, EventLogStreamsBoundedBatchesAndResumesChunkedCommits) {
    const auto directory = temporary_project_path("bounded-history-chunks");
    const auto path = directory / "events.log";
    const core::ProjectId project{"bounded-history-project"};
    const core::CorrelationId correlation{"bounded-history-correlation"};
    std::atomic_size_t frame_start_count{};
    std::atomic_bool fail_second_frame{true};
    // Count frame starts so the injected pre-flush failure is limited to exactly the second chunk.
    const event_store::EventLogAppendFaultInjector fault_injector = [&](event_store::EventLogAppendFaultPoint point) {
        if (point == event_store::EventLogAppendFaultPoint::after_frame_header)
            ++frame_start_count;
        if (point == event_store::EventLogAppendFaultPoint::before_commit_flush && frame_start_count.load() == 2U)
            return fail_second_frame.exchange(false);
        return false;
    };
    {
        auto opened = event_store::AppendOnlyLog::open(path, fault_injector);
        ASSERT_TRUE(opened);
        auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
        ASSERT_TRUE(projection_store->open(project));
        auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store);
        auto bus = std::make_shared<event_bus::EventBus>();
        projections::ProjectionCoordinator coordinator{*opened, projection, projection_store, bus};

        constexpr std::size_t draft_count = core::contracts::target_event_chunk_count * 2U + 1U;
        std::vector<core::events::EventDraft> drafts;
        drafts.reserve(draft_count);
        for (std::size_t index{}; index < draft_count; ++index) {
            const auto key = "bounded-event-" + std::to_string(index);
            // The active event registry rejects synthetic test-only event names before chunking begins.
            auto draft = core::events::project_created(project, correlation);
            draft.idempotency_key = key;
            draft.source_service = "runtime-test";
            drafts.push_back(std::move(draft));
        }

        // Fail only the second chunk before its flush; the first visible frame must remain a safe retry prefix.
        const auto partial = coordinator.commit_chunked(project, drafts);
        ASSERT_FALSE(partial);
        EXPECT_EQ(partial.error().code, core::DiagnosticCode::committed_projection_pending);
        EXPECT_NE(partial.error().message.find("prefix of " +
                                                std::to_string(core::contracts::target_event_chunk_count) + " events"),
                  std::string::npos);
        EXPECT_EQ(projection->checkpoint().value, core::contracts::target_event_chunk_count);

        const auto completed = coordinator.commit_chunked(project, drafts);
        ASSERT_TRUE(completed) << completed.error().message;
        EXPECT_EQ(completed->previous_revision.value, core::contracts::target_event_chunk_count);
        EXPECT_EQ(completed->committed_revision.value, draft_count);
        EXPECT_EQ(completed->committed_event_count, draft_count);
        EXPECT_EQ(completed->chunk_count, 3U);
        EXPECT_EQ(projection->checkpoint().value, draft_count);

        std::size_t streamed_count{};
        std::size_t largest_batch{};
        const auto visited = (*opened)->for_each_batch(
            project, core::Revision{1U}, 64U,
            [&](std::span<const core::events::EventEnvelope> events) -> core::Result<void> {
                // The callback's maximum proves the history reader does not return the complete history vector.
                largest_batch = std::max(largest_batch, events.size());
                streamed_count += events.size();
                return {};
            });
        ASSERT_TRUE(visited);
        EXPECT_EQ(streamed_count, draft_count);
        EXPECT_LE(largest_batch, 64U);
        const auto history = (*opened)->read(project, core::Revision{1U});
        ASSERT_TRUE(history);
        ASSERT_EQ(history->events.size(), draft_count);
        for (std::size_t index{}; index < draft_count; ++index) {
            EXPECT_EQ(history->events[index].idempotency_key, "bounded-event-" + std::to_string(index));
            EXPECT_EQ(history->events[index].global_sequence, index + 1U);
        }

        // Retained bodies exercise the independent byte budget even when the requested event-count limit is high.
        const core::ProjectId large_payload_project{"large-payload-project"};
        std::string large_payload(5U * 1024U * 1024U, 'x');
        std::array large_drafts{
            core::events::EventDraft{core::events::project_created(large_payload_project, correlation)},
            core::events::EventDraft{core::events::project_created(large_payload_project, correlation)},
        };
        for (std::size_t index{}; index < large_drafts.size(); ++index) {
            large_drafts[index].idempotency_key = "large-event-key-" + std::to_string(index);
            large_drafts[index].source_service = "runtime-test";
            // Raw event-log payload streaming measures byte budgets; semantic payload decoding belongs to projection.
            large_drafts[index].payload = large_payload;
        }
        ASSERT_TRUE((*opened)->append(large_payload_project, large_drafts));
        std::size_t large_payload_batch_count{};
        std::size_t largest_payload_batch{};
        const auto large_payload_visit = (*opened)->for_each_batch(
            large_payload_project, core::Revision{1U}, 64U,
            [&](std::span<const core::events::EventEnvelope> events) -> core::Result<void> {
                ++large_payload_batch_count;
                largest_payload_batch = std::max(largest_payload_batch, events.size());
                EXPECT_EQ(events.size(), 1U);
                if (!events.empty())
                    EXPECT_EQ(events.front().payload.size(), large_payload.size());
                return {};
            });
        ASSERT_TRUE(large_payload_visit);
        EXPECT_EQ(large_payload_batch_count, 2U);
        EXPECT_EQ(largest_payload_batch, 1U);
        (*opened)->close();
    }
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    EXPECT_FALSE(cleanup_error);
}

/// Verifies a torn event-batch frame recovers as none of its members and reused idempotency keys reject new content.
TEST(RuntimeInfrastructureTest, EventLogTreatsCommitBatchAsOneRecoveryFrame) {
    const auto directory = temporary_project_path("atomic-batch-recovery");
    const auto path = directory / "events.log";
    const core::ProjectId project{"atomic-batch-project"};
    const core::CorrelationId correlation{"atomic-batch-correlation"};
    auto store = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(store);

    const core::events::EventDraft baseline{project,      "test", "baseline",     "TestStateChanged", 1, correlation,
                                            std::nullopt, "test", "baseline-key", "value=baseline;"};
    const auto baseline_commit = (*store)->append(project, std::span{&baseline, 1});
    ASSERT_TRUE(baseline_commit);
    const auto prefix_size = std::filesystem::file_size(path);
    const std::array batch{core::events::EventDraft{project, "test", "first", "TestStateChanged", 1, correlation,
                                                    std::nullopt, "test", "first-key", "value=first;"},
                           core::events::EventDraft{project, "test", "second", "TestStateChanged", 1, correlation,
                                                    std::nullopt, "test", "second-key", "value=second;"}};
    const auto batch_commit = (*store)->append(project, batch);
    ASSERT_TRUE(batch_commit);
    ASSERT_EQ(batch_commit->batch.events.size(), 2U);
    EXPECT_LT(prefix_size, std::filesystem::file_size(path));
    (*store)->close();

    std::ifstream committed_file(path, std::ios::binary);
    ASSERT_TRUE(committed_file);
    const std::vector<char> committed_bytes{std::istreambuf_iterator<char>{committed_file},
                                            std::istreambuf_iterator<char>{}};
    ASSERT_GT(committed_bytes.size(), prefix_size + 1U);

    // Every byte cut inside the final physical frame models one write boundary, including the checksum and batch tail.
    for (std::size_t cut = prefix_size + 1U; cut < committed_bytes.size(); ++cut) {
        SCOPED_TRACE("truncated event frame at byte " + std::to_string(cut));
        std::ofstream torn_file(path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(torn_file);
        torn_file.write(committed_bytes.data(), static_cast<std::streamsize>(cut));
        torn_file.close();
        ASSERT_TRUE(torn_file);

        auto recovered_prefix = event_store::AppendOnlyLog::open(path);
        ASSERT_TRUE(recovered_prefix.has_value())
            << (recovered_prefix ? std::string{} : recovered_prefix.error().message);
        const auto prefix_stream = (*recovered_prefix)->read(project, core::Revision{1});
        ASSERT_TRUE(prefix_stream);
        ASSERT_EQ(prefix_stream->events.size(), 1U);
        EXPECT_EQ(prefix_stream->events.front().aggregate_id, "baseline");
        const auto prefix_revision = (*recovered_prefix)->last_revision(project);
        ASSERT_TRUE(prefix_revision);
        EXPECT_EQ(prefix_revision->value, 1U);
        EXPECT_EQ(std::filesystem::file_size(path), prefix_size);
        (*recovered_prefix)->close();
    }

    auto recovered = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(recovered);
    const auto stream = (*recovered)->read(project, core::Revision{1});
    ASSERT_TRUE(stream);
    ASSERT_EQ(stream->events.size(), 1U);
    EXPECT_EQ(stream->events.front().aggregate_id, "baseline");
    const auto revision = (*recovered)->last_revision(project);
    ASSERT_TRUE(revision);
    EXPECT_EQ(revision->value, 1U);

    const core::events::EventDraft reused_key{project,      "test", "baseline",     "TestStateChanged", 1, correlation,
                                              std::nullopt, "test", "baseline-key", "value=changed;"};
    const auto collision = (*recovered)->append(project, std::span{&reused_key, 1});
    ASSERT_FALSE(collision);
    EXPECT_EQ(collision.error().code, core::DiagnosticCode::conflict);
    const auto unchanged_revision = (*recovered)->last_revision(project);
    ASSERT_TRUE(unchanged_revision);
    EXPECT_EQ(unchanged_revision->value, 1U);

    const auto frame_bytes = committed_bytes.size() - prefix_size;
    const auto incomplete_prefix_count = frame_bytes - 1U;
    std::string report = "# HIST-03: exhaustive torn batch-frame prefixes\n\n";
    report += "## Scenario and contract\n\n";
    report += "A two-event logical commit is encoded as one checksummed physical frame. Every proper non-empty byte "
              "prefix of that frame must recover as none of the batch while preserving the previously committed "
              "history.\n\n";
    report += "## Inputs\n\n";
    report += "- Project: `atomic-batch-project`.\n";
    report += "- Baseline event: `" + baseline_commit->batch.events.front().event_id.value() + "` at revision 1.\n";
    report += "- Appended batch: `" + batch_commit->batch.events[0].event_id.value() + "`, `" +
              batch_commit->batch.events[1].event_id.value() + "` at revisions 2 and 3.\n";
    report += "- Physical frame bytes: " + std::to_string(frame_bytes) + "; fixed header bytes: 24.\n";
    report += "- Tested relative truncation prefixes: 1.." + std::to_string(incomplete_prefix_count) + " (" +
              std::to_string(incomplete_prefix_count) + " recovery attempts).\n\n";
    report += "## Snapshot ledger\n\n";
    report += "| Step | History before | Reopened revision | Reopened events | Recovered log bytes |\n";
    report += "|---|---:|---:|---:|---:|\n";
    report += "| Baseline commit | 0 | 1 | 1 | " + std::to_string(prefix_size) + " |\n";
    report += "| Complete batch commit | 1 | 3 | 3 | " + std::to_string(committed_bytes.size()) + " |\n";
    report += "| Each incomplete frame prefix | 1 | 1 | 1 | " + std::to_string(prefix_size) + " |\n\n";
    report += "## Invariant and oracle results\n\n";
    report += "- **PASS**: all " + std::to_string(incomplete_prefix_count) +
              " incomplete byte prefixes recover exactly the original baseline event and revision.\n";
    report +=
        "- **PASS**: every recovery truncates the partial physical frame to the baseline boundary; no batch member "
        "is exposed.\n";
    report += "- **PASS**: after recovery, reusing the baseline idempotency key with different content returns a "
              "conflict and leaves revision 1 unchanged.\n";

    const auto report_write_error = write_runtime_test_report("event-log-prefix-matrix.md", report);
    ASSERT_FALSE(report_write_error) << report_write_error.value_or("");
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
}

/// Verifies event-log failures at the header, payload, and pre-flush boundaries roll back and replay the same IDs.
TEST(RuntimeInfrastructureTest, EventLogWriteFaultsRollbackAndRetryTheSameBatch) {
    const std::array fault_points{
        std::pair{event_store::EventLogAppendFaultPoint::after_frame_header, std::string_view{"after_frame_header"}},
        std::pair{event_store::EventLogAppendFaultPoint::after_batch_payload_prefix,
                  std::string_view{"after_batch_payload_prefix"}},
        std::pair{event_store::EventLogAppendFaultPoint::before_commit_flush, std::string_view{"before_commit_flush"}},
    };
    const core::ProjectId project{"append-fault-project"};
    const core::CorrelationId correlation{"append-fault-correlation"};
    const core::events::EventDraft baseline{project,      "test", "baseline",     "TestStateChanged", 1, correlation,
                                            std::nullopt, "test", "baseline-key", "value=baseline;"};
    const std::array batch{
        core::events::EventDraft{project, "test", "first", "TestStateChanged", 1, correlation, std::nullopt, "test",
                                 "first-key", "value=first;"},
        core::events::EventDraft{project, "test", "second", "TestStateChanged", 1, correlation, std::nullopt, "test",
                                 "second-key", "value=second;"},
    };
    std::string report = "# HIST-02: append failure rollback and retry\n\n";
    report += "## Scenario and contract\n\n";
    report += "A failed append before the durable flush must leave the existing history and read head unchanged. "
              "Retrying the same immutable batch must commit it once with the event identities that the failed "
              "attempt staged.\n\n";
    report += "## Inputs\n\n";
    report += "- Baseline event: `baseline-key` at revision 1.\n";
    report += "- Logical append: `first-key` and `second-key` in one two-event frame.\n";
    report += "- Faults: one injected I/O failure at each named event-log append boundary.\n\n";
    report += "## Snapshot ledger\n\n";
    report += "| Fault point | Observed write stages | Failed append state | Retry state | Retained event IDs |\n";
    report += "|---|---|---|---|---|\n";

    // A separate physical log per fault point keeps each rollback outcome comparable to the same baseline.
    for (const auto& [fault_point, fault_name] : fault_points) {
        SCOPED_TRACE(fault_name);
        const auto directory = temporary_project_path("append-fault-" + std::string{fault_name});
        const auto path = directory / "events.log";
        auto baseline_store = event_store::AppendOnlyLog::open(path);
        ASSERT_TRUE(baseline_store);
        const auto baseline_commit = (*baseline_store)->append(project, std::span{&baseline, 1});
        ASSERT_TRUE(baseline_commit);
        const auto baseline_bytes = std::filesystem::file_size(path);
        (*baseline_store)->close();

        bool failure_armed = true;
        std::vector<event_store::EventLogAppendFaultPoint> observed_stages;
        event_store::EventLogAppendFaultInjector fault_injector = [&](event_store::EventLogAppendFaultPoint point) {
            observed_stages.push_back(point);
            if (failure_armed && point == fault_point) {
                failure_armed = false;
                return true;
            }
            return false;
        };
        auto faulted_store = event_store::AppendOnlyLog::open(path, std::move(fault_injector));
        ASSERT_TRUE(faulted_store);
        const auto failed_append = (*faulted_store)->append(project, batch);
        ASSERT_FALSE(failed_append);
        EXPECT_EQ(failed_append.error().code, core::DiagnosticCode::io_failure);
        EXPECT_FALSE(failure_armed);
        const auto failed_attempt_stages = observed_stages;
        std::vector<event_store::EventLogAppendFaultPoint> expected_failed_stages;
        for (const auto& [expected_point, _] : fault_points) {
            expected_failed_stages.push_back(expected_point);
            if (expected_point == fault_point)
                break;
        }
        EXPECT_EQ(failed_attempt_stages, expected_failed_stages);

        const auto before_retry = (*faulted_store)->last_revision(project);
        ASSERT_TRUE(before_retry);
        EXPECT_EQ(before_retry->value, 1U);
        const auto visible_before_retry = (*faulted_store)->read(project, core::Revision{1});
        ASSERT_TRUE(visible_before_retry);
        ASSERT_EQ(visible_before_retry->events.size(), 1U);
        EXPECT_EQ(std::filesystem::file_size(path), baseline_bytes);

        // Disarm only one fault so this exact retry proves rollback did not consume identities or idempotency keys.
        const auto retry = (*faulted_store)->append(project, batch);
        ASSERT_TRUE(retry);
        ASSERT_EQ(retry->batch.events.size(), 2U);
        EXPECT_EQ(retry->committed_revision.value, 3U);
        EXPECT_EQ(retry->batch.events[0].event_id.value(), "event-2");
        EXPECT_EQ(retry->batch.events[1].event_id.value(), "event-3");

        const auto committed_bytes = std::filesystem::file_size(path);
        const auto duplicate_retry = (*faulted_store)->append(project, batch);
        ASSERT_TRUE(duplicate_retry);
        ASSERT_EQ(duplicate_retry->batch.events.size(), 2U);
        EXPECT_EQ(duplicate_retry->batch.events[0].event_id, retry->batch.events[0].event_id);
        EXPECT_EQ(duplicate_retry->batch.events[1].event_id, retry->batch.events[1].event_id);
        EXPECT_EQ(std::filesystem::file_size(path), committed_bytes);
        (*faulted_store)->close();

        auto reopened = event_store::AppendOnlyLog::open(path);
        ASSERT_TRUE(reopened);
        const auto durable_stream = (*reopened)->read(project, core::Revision{1});
        ASSERT_TRUE(durable_stream);
        ASSERT_EQ(durable_stream->events.size(), 3U);
        EXPECT_EQ(durable_stream->events[1].event_id, retry->batch.events[0].event_id);
        EXPECT_EQ(durable_stream->events[2].event_id, retry->batch.events[1].event_id);
        const auto durable_revision = (*reopened)->last_revision(project);
        ASSERT_TRUE(durable_revision);
        EXPECT_EQ(durable_revision->value, 3U);
        (*reopened)->close();

        std::string observed_text;
        for (const auto observed_point : failed_attempt_stages) {
            const auto found = std::ranges::find_if(
                fault_points, [observed_point](const auto& candidate) { return candidate.first == observed_point; });
            ASSERT_NE(found, fault_points.end());
            if (!observed_text.empty())
                observed_text += ", ";
            observed_text += found->second;
        }
        report += "| `" + std::string{fault_name} + "` | `" + observed_text + "` | revision 1 / 1 event / " +
                  std::to_string(baseline_bytes) + " bytes | revision 3 / 3 events | `event-2`, `event-3` |\n";
        std::error_code cleanup_error;
        std::filesystem::remove_all(directory, cleanup_error);
        ASSERT_FALSE(cleanup_error);
    }

    report += "\n## Invariant and oracle results\n\n";
    report += "- **PASS**: every failed attempt returns `io_failure` while preserving the full revision-1 baseline.\n";
    report += "- **PASS**: retry with identical idempotency keys commits exactly events 2 and 3; a further duplicate "
              "retry returns the same IDs without growing the log.\n";
    report += "- **PASS**: reopening each log yields the same three-event history as the successful retry outcome.\n";

    const auto report_write_error = write_runtime_test_report("append-fault-retry-matrix.md", report);
    ASSERT_FALSE(report_write_error) << report_write_error.value_or("");
}

#ifdef _WIN32
/// Crashes a real child process at partial and post-flush boundaries and proves recovery accepts only whole batches.
TEST(RuntimeInfrastructureTest, EventLogProcessCrashRecoversTornBatchAndRetriesTheSameCommand) {
    const auto directory = temporary_project_path(
        "process-crash-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto path = directory / "events.log";
    const auto baseline = event_log_crash_baseline();
    const auto batch = event_log_crash_batch();
    const auto project = baseline.project;
    auto baseline_store = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(baseline_store);
    const auto baseline_commit = (*baseline_store)->append(project, std::span{&baseline, 1});
    ASSERT_TRUE(baseline_commit);
    const auto baseline_size = std::filesystem::file_size(path);
    (*baseline_store)->close();

    const auto executable = current_test_executable_path();
    ASSERT_TRUE(executable) << "Unable to resolve the runtime test executable; Win32 error " << executable.error();
    /// Captures the event count and report status recovered after the child tears a commit frame.
    struct CrashObservation final {
        /// Named event-log append boundary reached immediately before the child process terminated.
        std::string fault_point;
        /// Number of bytes from the appended frame that reached the OS file handle before termination.
        std::uintmax_t frame_tail_bytes{};
        /// Event-log revision recovered after the child process terminated.
        std::uint64_t recovered_revision{};
        /// Number of events visible in the recovered event stream.
        std::size_t visible_event_count{};
        /// Recovery classification distinguishes discarded partial bytes from an accepted complete frame.
        std::string recovery_result;
    };
    std::vector<CrashObservation> observations;
    const std::array fault_cases{
        std::pair{std::string_view{"crash-after-frame-header"}, std::string_view{"after_frame_header"}},
        std::pair{std::string_view{"crash-after-batch-payload-prefix"}, std::string_view{"after_batch_payload_prefix"}},
        std::pair{std::string_view{"crash-before-commit-flush"}, std::string_view{"before_commit_flush"}},
        std::pair{std::string_view{"crash-after-commit-flush"}, std::string_view{"after_commit_flush"}},
    };

    // Isolate each crash boundary from prior recoveries so even a complete buffered frame cannot suppress a later hook.
    bool first_crash_case = true;
    for (const auto& [marker_name, fault_name] : fault_cases) {
        SCOPED_TRACE(fault_name);
        if (!first_crash_case) {
            std::error_code reset_error;
            std::filesystem::remove(path, reset_error);
            ASSERT_FALSE(reset_error);
            auto reset_store = event_store::AppendOnlyLog::open(path);
            ASSERT_TRUE(reset_store);
            const auto reset_commit = (*reset_store)->append(project, std::span{&baseline, 1U});
            ASSERT_TRUE(reset_commit);
            EXPECT_EQ(reset_commit->batch.events.front().event_id, baseline_commit->batch.events.front().event_id);
            EXPECT_EQ(std::filesystem::file_size(path), baseline_size);
            (*reset_store)->close();
        }
        first_crash_case = false;
        const auto marker_path = directory / marker_name;
        {
            std::ofstream marker(marker_path, std::ios::binary);
            ASSERT_TRUE(marker) << "Unable to create the named child fault-point marker.";
        }
        const auto child = run_persistence_crash_child(*executable, directory);
        ASSERT_TRUE(child.launched) << "CreateProcessW failed with Win32 error " << child.win32_error;
        ASSERT_FALSE(child.timed_out) << "Child process exceeded its 15-second bound.";
        ASSERT_EQ(child.win32_error, 0U) << "Unable to read the child exit code; Win32 error " << child.win32_error;
        ASSERT_EQ(child.exit_code, 86U) << "The child did not terminate at the requested append boundary.";
        std::error_code marker_error;
        EXPECT_TRUE(std::filesystem::remove(marker_path, marker_error));
        EXPECT_FALSE(marker_error);

        const auto size_before_recovery = std::filesystem::file_size(path);
        ASSERT_GT(size_before_recovery, baseline_size);
        const auto tail_bytes = size_before_recovery - baseline_size;
        if (fault_name == "after_frame_header")
            EXPECT_EQ(tail_bytes, 24U);
        else
            EXPECT_GT(tail_bytes, 24U);

        auto recovered = event_store::AppendOnlyLog::open(path);
        ASSERT_TRUE(recovered) << "A process-terminated final frame should recover as the old history or whole batch.";
        const auto revision = (*recovered)->last_revision(project);
        ASSERT_TRUE(revision);
        const bool complete_frame_flushed = fault_name == "after_commit_flush";
        if (complete_frame_flushed)
            EXPECT_EQ(revision->value, 3U);
        else
            EXPECT_TRUE(revision->value == 1U || revision->value == 3U);
        const bool complete_frame_recovered = revision->value == 3U;
        const auto visible = (*recovered)->read(project, core::Revision{1});
        ASSERT_TRUE(visible);
        EXPECT_EQ(visible->events.size(), complete_frame_recovered ? 3U : 1U);
        EXPECT_EQ(visible->events.front().event_id, baseline_commit->batch.events.front().event_id);
        const auto expected_size_after_recovery = complete_frame_recovered ? size_before_recovery : baseline_size;
        EXPECT_EQ(std::filesystem::file_size(path), expected_size_after_recovery);
        if (complete_frame_recovered) {
            ASSERT_EQ(visible->events.size(), 3U);
            EXPECT_EQ(visible->events[1].event_id.value(), "event-2");
            EXPECT_EQ(visible->events[2].event_id.value(), "event-3");
        }
        (*recovered)->close();
        observations.push_back(
            CrashObservation{std::string{fault_name}, tail_bytes, revision->value, visible->events.size(),
                             complete_frame_recovered ? "complete frame accepted" : "partial frame truncated"});
    }

    auto retry_store = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(retry_store);
    const auto retry = (*retry_store)->append(project, batch);
    ASSERT_TRUE(retry);
    ASSERT_EQ(retry->batch.events.size(), 2U);
    EXPECT_EQ(retry->committed_revision.value, 3U);
    EXPECT_EQ(retry->batch.events[0].event_id.value(), "event-2");
    EXPECT_EQ(retry->batch.events[1].event_id.value(), "event-3");
    const auto committed_size = std::filesystem::file_size(path);
    const auto duplicate_retry = (*retry_store)->append(project, batch);
    ASSERT_TRUE(duplicate_retry);
    ASSERT_EQ(duplicate_retry->batch.events.size(), 2U);
    EXPECT_EQ(duplicate_retry->batch.events[0].event_id, retry->batch.events[0].event_id);
    EXPECT_EQ(duplicate_retry->batch.events[1].event_id, retry->batch.events[1].event_id);
    EXPECT_EQ(std::filesystem::file_size(path), committed_size);
    (*retry_store)->close();

    auto reopened = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(reopened);
    const auto final_stream = (*reopened)->read(project, core::Revision{1});
    ASSERT_TRUE(final_stream);
    ASSERT_EQ(final_stream->events.size(), 3U);
    EXPECT_EQ(final_stream->events[0].event_id, baseline_commit->batch.events.front().event_id);
    EXPECT_EQ(final_stream->events[1].event_id, retry->batch.events[0].event_id);
    EXPECT_EQ(final_stream->events[2].event_id, retry->batch.events[1].event_id);
    const auto final_revision = (*reopened)->last_revision(project);
    ASSERT_TRUE(final_revision);
    EXPECT_EQ(final_revision->value, 3U);
    (*reopened)->close();

    std::string report = "# HIST-02: event-log recovery after child-process termination\n\n";
    report += "## Scenario and contract\n\n";
    report +=
        "The test process is terminated after the event-log header, a partial payload flush, the complete payload "
        "has been accepted by the output stream before its commit flush, or the complete frame stream flush. "
        "Reopening must "
        "expose either the prior complete history or the entire two-event commit, never a prefix; retrying the same "
        "keys must return the recorded event identities. This terminates one process; it does not simulate loss of "
        "the operating-system page cache or device power.\n\n";
    report += "## Inputs\n\n";
    report += "- Project: `event-log-process-crash-project`.\n";
    report += "- Preserved event: `baseline-key` at revision 1.\n";
    report += "- Retried command: `first-key` and `second-key` as one logical frame.\n";
    report += "- Child exit code: 86, raised from a named append-boundary callback without stack unwinding.\n";
    report += "- Named crash points: after the frame header, after a payload prefix, before commit flush, and after "
              "commit flush before append-result return.\n\n";
    report += "## Snapshot ledger\n\n";
    report +=
        "| Child fault point | Frame bytes before recovery | Recovered revision | Visible events | Recovery result |\n";
    report += "|---|---:|---:|---:|---|\n";
    for (const auto& observation : observations)
        report += "| " + observation.fault_point + " | " + std::to_string(observation.frame_tail_bytes) + " | " +
                  std::to_string(observation.recovered_revision) + " | " +
                  std::to_string(observation.visible_event_count) + " | " + observation.recovery_result + " |\n";
    report +=
        "| Same-key retry after all crashes | 0 new bytes | 3 | baseline, event-2, event-3 (3) | same IDs returned ";
    report += "without a second frame |\n\n";
    report += "## Invariant and oracle results\n\n";
    report +=
        "- **PASS**: termination after the header or partial payload recovers to revision 1 and truncates to the "
        "prior frame boundary.\n";
    report += "- **PASS**: termination before the final flush exposes either the prior history or the entire "
              "checksummed frame, never one member of the two-event commit.\n";
    report += "- **PASS**: termination after the complete stream flush recovers both batch members at revision 3; no "
              "partial logical commit is exposed.\n";
    report += "- **PASS**: retry preserves event IDs 2 and 3, duplicate retry does not grow the log, and fresh replay "
              "returns exactly three events at revision 3.\n";
    report += "- **LIMIT**: process termination leaves the OS cache available; this is not a power-loss or physical "
              "storage durability guarantee.\n";

    const auto report_write_error = write_runtime_test_report("event-log-process-crash.md", report);
    ASSERT_FALSE(report_write_error) << report_write_error.value_or("");

    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    ASSERT_FALSE(cleanup_error);
}

/// Reports a pending outcome after a complete frame flush and proves the same IDs are returned on retry and reopen.
TEST(RuntimeInfrastructureTest, EventLogPostFlushAcknowledgementLossPreservesTheCommittedBatch) {
    const auto directory = temporary_project_path(
        "post-flush-ack-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto path = directory / "events.log";
    const auto baseline = event_log_crash_baseline();
    const auto batch = event_log_crash_batch();
    const auto project = baseline.project;
    auto baseline_store = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(baseline_store);
    const auto baseline_commit = (*baseline_store)->append(project, std::span{&baseline, 1});
    ASSERT_TRUE(baseline_commit);
    const auto baseline_size = std::filesystem::file_size(path);
    (*baseline_store)->close();

    bool acknowledgement_armed = true;
    std::vector<event_store::EventLogAppendFaultPoint> observed_stages;
    auto store = event_store::AppendOnlyLog::open(path, [&](event_store::EventLogAppendFaultPoint point) {
        observed_stages.push_back(point);
        if (acknowledgement_armed && point == event_store::EventLogAppendFaultPoint::after_commit_flush) {
            acknowledgement_armed = false;
            return true;
        }
        return false;
    });
    ASSERT_TRUE(store);
    const auto lost_acknowledgement = (*store)->append(project, batch);
    ASSERT_FALSE(lost_acknowledgement);
    EXPECT_EQ(lost_acknowledgement.error().code, core::DiagnosticCode::committed_projection_pending);
    EXPECT_FALSE(acknowledgement_armed);
    ASSERT_FALSE(observed_stages.empty());
    EXPECT_EQ(observed_stages.back(), event_store::EventLogAppendFaultPoint::after_commit_flush);

    const auto committed_size = std::filesystem::file_size(path);
    EXPECT_GT(committed_size, baseline_size);
    const auto committed_revision = (*store)->last_revision(project);
    ASSERT_TRUE(committed_revision);
    EXPECT_EQ(committed_revision->value, 3U);
    const auto committed_stream = (*store)->read(project, core::Revision{1});
    ASSERT_TRUE(committed_stream);
    ASSERT_EQ(committed_stream->events.size(), 3U);
    EXPECT_EQ(committed_stream->events[0].event_id, baseline_commit->batch.events.front().event_id);
    EXPECT_EQ(committed_stream->events[1].event_id.value(), "event-2");
    EXPECT_EQ(committed_stream->events[2].event_id.value(), "event-3");

    const auto retry = (*store)->append(project, batch);
    ASSERT_TRUE(retry);
    ASSERT_EQ(retry->batch.events.size(), 2U);
    EXPECT_EQ(retry->previous_revision.value, 3U);
    EXPECT_EQ(retry->committed_revision.value, 3U);
    EXPECT_EQ(retry->batch.events[0].event_id.value(), "event-2");
    EXPECT_EQ(retry->batch.events[1].event_id.value(), "event-3");
    EXPECT_EQ(std::filesystem::file_size(path), committed_size);
    (*store)->close();

    auto reopened = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(reopened);
    const auto replayed = (*reopened)->read(project, core::Revision{1});
    ASSERT_TRUE(replayed);
    ASSERT_EQ(replayed->events.size(), 3U);
    EXPECT_EQ(replayed->events[1].event_id, retry->batch.events[0].event_id);
    EXPECT_EQ(replayed->events[2].event_id, retry->batch.events[1].event_id);
    const auto replayed_revision = (*reopened)->last_revision(project);
    ASSERT_TRUE(replayed_revision);
    EXPECT_EQ(replayed_revision->value, 3U);
    (*reopened)->close();

    std::string report = "# HIST-02: lost append acknowledgement after full frame flush\n\n";
    report += "## Scenario and contract\n\n";
    report += "The complete logical frame reaches the stream flush boundary, then the caller receives an explicit "
              "pending result before its append acknowledgement. The committed batch must remain intact, and retrying "
              "the exact command must return its recorded EventIds without writing a second frame.\n\n";
    report += "## Snapshot ledger\n\n";
    report += "| Step | History revision | Visible events | Append result | Event IDs | Physical log growth |\n";
    report += "|---|---:|---:|---|---|---:|\n";
    report += "| Baseline | 1 | 1 | acknowledged | event-1 | 0 |\n";
    report +=
        "| Full frame flushed; acknowledgement lost | 3 | 3 | committed_projection_pending | event-2, event-3 | " +
        std::to_string(committed_size - baseline_size) + " |\n";
    report += "| Same-key retry | 3 | 3 | acknowledged | event-2, event-3 | 0 |\n";
    report += "| Fresh replay | 3 | 3 | exact history restored | event-1, event-2, event-3 | 0 |\n\n";
    report += "## Invariant and oracle results\n\n";
    report += "- **PASS**: a post-flush lost acknowledgement preserves the complete two-event frame at revision 3.\n";
    report +=
        "- **PASS**: the typed result directs the caller to same-key retry instead of claiming the history rolled "
        "back.\n";
    report += "- **PASS**: retry returns event-2 and event-3 with no file growth; fresh replay retains exactly those "
              "three events.\n";
    report += "- **LIMIT**: stream flush and process reopen do not simulate device power loss or prove filesystem "
              "durability barriers.\n";

    const auto report_write_error = write_runtime_test_report("append-postflush-ack-retry.md", report);
    ASSERT_FALSE(report_write_error) << report_write_error.value_or("");

    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    ASSERT_FALSE(cleanup_error);
}

/// Executes only inside the parent-selected child process and terminates at a named log or blob boundary.
TEST(RuntimePersistenceCrash, ChildTerminatesAtInjectedBoundary) {
    const auto working_directory = std::filesystem::current_path();
    const std::array marker_names{
        std::string_view{"crash-after-frame-header"},        std::string_view{"crash-after-batch-payload-prefix"},
        std::string_view{"crash-before-commit-flush"},       std::string_view{"crash-after-commit-flush"},
        std::string_view{"crash-blob-after-temp-flush"},
        std::string_view{"crash-blob-before-atomic-rename"}, std::string_view{"crash-blob-after-atomic-rename"}};
    std::optional<std::string_view> selected_marker;
    std::error_code marker_error;
    unsigned matching_markers{};
    for (const auto marker_name : marker_names) {
        const bool present = std::filesystem::exists(working_directory / marker_name, marker_error);
        ASSERT_FALSE(marker_error) << "Unable to inspect the child working directory for its selected fault point.";
        if (present) {
            selected_marker = marker_name;
            ++matching_markers;
        }
    }
    if (matching_markers == 0U)
        GTEST_SKIP() << "This case runs only as a bounded child process launched by its owning recovery test.";
    ASSERT_EQ(matching_markers, 1U) << "The child working directory must select exactly one persistence fault point.";

    const auto path = working_directory / "events.log";
    if (selected_marker->starts_with("crash-blob-")) {
        const auto target_point = *selected_marker == "crash-blob-after-temp-flush"
                                      ? storage::RetainedBlobFaultPoint::after_temp_flush
                                  : *selected_marker == "crash-blob-before-atomic-rename"
                                      ? storage::RetainedBlobFaultPoint::before_atomic_rename
                                      : storage::RetainedBlobFaultPoint::after_atomic_rename;
        event_store::AppendOnlyLogOptions options;
        options.inline_payload_limit_bytes = 32U;
        options.retained_blob_fault_injector = [target_point](storage::RetainedBlobFaultPoint point) {
            if (point == target_point) {
                // Abrupt termination bypasses staging cleanup to expose exactly what survived in the project folder.
                static_cast<void>(TerminateProcess(GetCurrentProcess(), 86U));
                return true;
            }
            return false;
        };
        auto store = event_store::AppendOnlyLog::open(path, std::move(options));
        ASSERT_TRUE(store) << (store ? "" : store.error().message);
        const auto draft = retained_blob_process_crash_draft();
        const auto result = (*store)->append(draft.project, std::span{&draft, 1});
        FAIL() << "The child append returned instead of terminating at its named blob boundary: "
               << (result ? "unexpected successful commit" : result.error().message);
    } else {
        const auto target_point = *selected_marker == "crash-after-frame-header"
                                      ? event_store::EventLogAppendFaultPoint::after_frame_header
                                  : *selected_marker == "crash-after-batch-payload-prefix"
                                      ? event_store::EventLogAppendFaultPoint::after_batch_payload_prefix
                                  : *selected_marker == "crash-before-commit-flush"
                                      ? event_store::EventLogAppendFaultPoint::before_commit_flush
                                      : event_store::EventLogAppendFaultPoint::after_commit_flush;
        auto store =
            event_store::AppendOnlyLog::open(path, [target_point](event_store::EventLogAppendFaultPoint point) {
                if (point == target_point) {
                    // TerminateProcess skips rollback/destructors so the parent sees only the bytes already written.
                    static_cast<void>(TerminateProcess(GetCurrentProcess(), 86U));
                    return true;
                }
                return false;
            });
        ASSERT_TRUE(store) << (store ? "" : store.error().message);
        const auto batch = event_log_crash_batch();
        const auto result = (*store)->append(batch.front().project, batch);
        FAIL() << "The child append returned instead of terminating at its named event-log boundary: "
               << (result ? "unexpected successful commit" : result.error().message);
    }
}
#else
/// Marks the process-termination recovery case unsupported on platforms without the Win32 child-process harness.
TEST(RuntimeInfrastructureTest, EventLogProcessCrashRecoversTornBatchAndRetriesTheSameCommand) {
    GTEST_SKIP() << "The child-process crash fixture currently requires Win32 process APIs.";
}
#endif

/// Verifies a mixed idempotent retry reports the highest committed sequence even when an old event is listed last.
TEST(RuntimeInfrastructureTest, EventLogRetryPreservesTheCurrentCommitRevision) {
    const auto directory = temporary_project_path("retry-revision");
    const core::ProjectId project{"retry-revision-project"};
    const core::CorrelationId correlation{"retry-revision-correlation"};
    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    const core::events::EventDraft baseline{project,      "test", "baseline",     "TestStateChanged", 1, correlation,
                                            std::nullopt, "test", "baseline-key", "value=baseline;"};
    ASSERT_TRUE((*store)->append(project, std::span{&baseline, 1}));
    const core::events::EventDraft added{project,     "test",       "added", "TestStateChanged", 1,
                                         correlation, std::nullopt, "test",  "added-key",        "value=added;"};
    const std::array retry_and_append{added, baseline};
    const auto appended = (*store)->append(project, retry_and_append);
    ASSERT_TRUE(appended);
    ASSERT_EQ(appended->batch.events.size(), 2U);
    EXPECT_EQ(appended->batch.events.front().global_sequence, 2U);
    EXPECT_EQ(appended->batch.events.back().global_sequence, 1U);
    EXPECT_EQ(appended->committed_revision.value, 2U);
    const auto revision = (*store)->last_revision(project);
    ASSERT_TRUE(revision);
    EXPECT_EQ(revision->value, 2U);
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
}

/// Verifies exact duplicates in one batch and later commits keep the first event despite source-service variation.
TEST(RuntimeInfrastructureTest, EventLogIndexedDedupPreservesProjectAndSourceIdentitySemantics) {
    const auto directory = temporary_project_path("indexed-dedup-semantics");
    const auto path = directory / "events.log";
    const core::ProjectId project{"indexed-dedup-project"};
    const core::ProjectId other_project{"indexed-dedup-other-project"};
    const core::CorrelationId correlation{"indexed-dedup-correlation"};
    auto store = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(store);

    core::events::EventDraft first{project, "test", "same-aggregate", "TestStateChanged", 1, correlation,
                                   std::nullopt, "service-one", "shared-key", "value=same;"};
    auto source_variant = first;
    source_variant.source_service = "service-two";
    const std::array duplicate_batch{first, source_variant};
    const auto duplicate_commit = (*store)->append(project, duplicate_batch);
    ASSERT_TRUE(duplicate_commit);
    ASSERT_EQ(duplicate_commit->batch.events.size(), 2U);
    EXPECT_EQ(duplicate_commit->batch.events[0].event_id, duplicate_commit->batch.events[1].event_id);
    EXPECT_EQ(duplicate_commit->batch.events[0].source_service, "service-one");
    EXPECT_EQ(duplicate_commit->batch.events[1].source_service, "service-one");
    EXPECT_EQ(duplicate_commit->committed_revision.value, 1U);
    const auto committed_size = std::filesystem::file_size(path);

    const auto retry = (*store)->append(project, std::span{&source_variant, 1U});
    ASSERT_TRUE(retry);
    ASSERT_EQ(retry->batch.events.size(), 1U);
    EXPECT_EQ(retry->batch.events.front().event_id, duplicate_commit->batch.events.front().event_id);
    EXPECT_EQ(std::filesystem::file_size(path), committed_size);

    // A project is part of key scope, so a second project may use the same producer key for distinct content.
    auto other_project_event = first;
    other_project_event.project = other_project;
    other_project_event.aggregate_id = "other-project-aggregate";
    other_project_event.payload = "value=other-project;";
    const auto separate_project_commit = (*store)->append(other_project, std::span{&other_project_event, 1U});
    ASSERT_TRUE(separate_project_commit);
    ASSERT_EQ(separate_project_commit->batch.events.size(), 1U);
    EXPECT_NE(separate_project_commit->batch.events.front().event_id, duplicate_commit->batch.events.front().event_id);
    EXPECT_EQ(separate_project_commit->committed_revision.value, 2U);

    auto changed_payload = first;
    changed_payload.payload = "value=changed;";
    const auto conflict = (*store)->append(project, std::span{&changed_payload, 1U});
    ASSERT_FALSE(conflict);
    EXPECT_EQ(conflict.error().code, core::DiagnosticCode::conflict);

    const auto size_before_conflicting_batch = std::filesystem::file_size(path);
    auto first_staged = first;
    first_staged.idempotency_key = "batch-conflict-key";
    auto second_staged = first_staged;
    second_staged.payload = "value=conflicting-batch;";
    const std::array conflicting_batch{first_staged, second_staged};
    const auto batch_conflict = (*store)->append(project, conflicting_batch);
    ASSERT_FALSE(batch_conflict);
    EXPECT_EQ(batch_conflict.error().code, core::DiagnosticCode::conflict);
    EXPECT_EQ(std::filesystem::file_size(path), size_before_conflicting_batch);

    (*store)->close();
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    EXPECT_FALSE(cleanup_error);
}

/// Verifies hash collisions never alias full keys before or after authoritative log recovery.
TEST(RuntimeInfrastructureTest, EventLogIndexedDedupChecksFullKeysAfterHashCollision) {
    const auto directory = temporary_project_path("indexed-dedup-hash-collision");
    const auto path = directory / "events.log";
    const core::ProjectId project{"indexed-collision-project"};
    const core::CorrelationId correlation{"indexed-collision-correlation"};
    event_store::AppendOnlyLogOptions options;
    options.idempotency_hash_override_for_testing = [](std::string_view, std::string_view) { return 17U; };
    auto store = event_store::AppendOnlyLog::open(path, std::move(options));
    ASSERT_TRUE(store);

    const std::array distinct_events{
        core::events::EventDraft{project, "test", "first", "TestStateChanged", 1, correlation, std::nullopt,
                                 "test", "collision-key-one", "value=first;"},
        core::events::EventDraft{project, "test", "second", "TestStateChanged", 1, correlation, std::nullopt,
                                 "test", "collision-key-two", "value=second;"},
    };
    const auto committed = (*store)->append(project, distinct_events);
    ASSERT_TRUE(committed);
    ASSERT_EQ(committed->batch.events.size(), 2U);
    EXPECT_NE(committed->batch.events[0].event_id, committed->batch.events[1].event_id);
    const auto committed_size = std::filesystem::file_size(path);
    (*store)->close();

    event_store::AppendOnlyLogOptions recovery_options;
    recovery_options.idempotency_hash_override_for_testing =
        [](std::string_view, std::string_view) { return 17U; };
    auto recovered = event_store::AppendOnlyLog::open(path, std::move(recovery_options));
    ASSERT_TRUE(recovered);
    const auto duplicate = (*recovered)->append(project, std::span{&distinct_events[0], 1U});
    ASSERT_TRUE(duplicate);
    EXPECT_EQ(duplicate->batch.events.front().event_id, committed->batch.events.front().event_id);
    EXPECT_EQ(std::filesystem::file_size(path), committed_size);

    auto changed_payload = distinct_events[1];
    changed_payload.payload = "value=changed;";
    const auto conflict = (*recovered)->append(project, std::span{&changed_payload, 1U});
    ASSERT_FALSE(conflict);
    EXPECT_EQ(conflict.error().code, core::DiagnosticCode::conflict);
    (*recovered)->close();

    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    EXPECT_FALSE(cleanup_error);
}

/// Verifies simultaneous same-command commits serialize to one durable event and return its identical event ID.
TEST(RuntimeInfrastructureTest, EventLogConcurrentSameKeyCommitsShareOneEvent) {
    const auto directory = temporary_project_path("indexed-dedup-concurrent");
    const auto path = directory / "events.log";
    const core::ProjectId project{"indexed-concurrent-project"};
    const core::CorrelationId correlation{"indexed-concurrent-correlation"};
    auto store = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(store);
    const core::events::EventDraft draft{project, "test", "concurrent", "TestStateChanged", 1, correlation,
                                         std::nullopt, "test", "concurrent-key", "value=stable;"};
    std::array<std::optional<core::Result<core::contracts::AppendResult>>, 2> results;
    std::barrier start{3};
    // Release both writers together so the event-store mutex, rather than test ordering, chooses the winner.
    const auto append_from_thread = [&](std::size_t index) {
        start.arrive_and_wait();
        results[index].emplace((*store)->append(project, std::span{&draft, 1U}));
    };
    std::thread first{append_from_thread, 0U};
    std::thread second{append_from_thread, 1U};
    start.arrive_and_wait();
    first.join();
    second.join();

    ASSERT_TRUE(results[0]);
    ASSERT_TRUE(results[1]);
    ASSERT_TRUE(*results[0]);
    ASSERT_TRUE(*results[1]);
    ASSERT_EQ((**results[0]).batch.events.size(), 1U);
    ASSERT_EQ((**results[1]).batch.events.size(), 1U);
    EXPECT_EQ((**results[0]).batch.events.front().event_id, (**results[1]).batch.events.front().event_id);
    EXPECT_EQ((**results[0]).committed_revision.value, 1U);
    EXPECT_EQ((**results[1]).committed_revision.value, 1U);
    const auto history = (*store)->read(project, core::Revision{1U});
    ASSERT_TRUE(history);
    EXPECT_EQ(history->events.size(), 1U);
    (*store)->close();

    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    EXPECT_FALSE(cleanup_error);
}

/// Verifies a version-one single-event frame is rejected because the runtime reads only the active batch format.
TEST(RuntimeInfrastructureTest, EventLogRejectsSupersededSingleEventFrameVersion) {
    const auto directory = temporary_project_path("legacy-event-frame");
    const auto path = directory / "events.log";
    const core::ProjectId project{"legacy-frame-project"};
    core::events::EventEnvelope event;
    event.event_id = core::EventId{"legacy-event-1"};
    event.global_sequence = 1;
    event.project = project;
    event.aggregate_kind = "test";
    event.aggregate_id = "legacy-aggregate";
    event.event_type = "LegacyTestEvent";
    event.schema_version = 1;
    event.created_at = 17;
    event.correlation = core::CorrelationId{"legacy-correlation"};
    event.source_service = "legacy-test";
    event.idempotency_key = "legacy-key";
    event.payload = "value=preserved;";
    event.payload_length = event.payload.size();
    const auto encoded = event_store::EventCodec::encode(event);

    std::ofstream output(path, std::ios::binary);
    ASSERT_TRUE(output);
    // Preserve a superseded physical frame so recovery must reject it instead of translating it.
    output.write("NGHEVT01", 8);
    // Encode fixed-width frame fields using the event log's little-endian wire representation.
    const auto write_u32 = [&](std::uint32_t value) {
        for (std::size_t index = 0; index < sizeof(value); ++index)
            output.put(static_cast<char>((value >> (index * 8U)) & 0xffU));
    };
    const auto write_u64 = [&](std::uint64_t value) {
        for (std::size_t index = 0; index < sizeof(value); ++index)
            output.put(static_cast<char>((value >> (index * 8U)) & 0xffU));
    };
    write_u32(1U);
    write_u64(encoded.size());
    write_u32(core::events::checksum(encoded));
    output.write(encoded.data(), static_cast<std::streamsize>(encoded.size()));
    output.close();
    ASSERT_TRUE(output);

    const auto rejected = event_store::AppendOnlyLog::open(path);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::unsupported);
    EXPECT_NE(rejected.error().message.find("unsupported frame version"), std::string::npos);
    EXPECT_NE(rejected.error().remediation.find("primary inputs"), std::string::npos);
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
}

/// Verifies an oversized declared frame length is rejected before recovery attempts payload allocation or scanning.
TEST(RuntimeInfrastructureTest, EventLogRejectsOversizedFrameHeader) {
    const auto directory = temporary_project_path("oversized-frame-header");
    const auto path = directory / "events.log";
    std::ofstream output(path, std::ios::binary);
    ASSERT_TRUE(output);
    output.write("NGHEVT01", 8);
    // Encode the fixed-width header fields explicitly in the event-log's little-endian representation.
    const auto write_u32 = [&](std::uint32_t value) {
        for (std::size_t index{}; index < sizeof(value); ++index)
            output.put(static_cast<char>((value >> (index * 8U)) & 0xffU));
    };
    const auto write_u64 = [&](std::uint64_t value) {
        for (std::size_t index{}; index < sizeof(value); ++index)
            output.put(static_cast<char>((value >> (index * 8U)) & 0xffU));
    };
    write_u32(2U);
    write_u64((1ULL << 40U) + 1U);
    write_u32(0U);
    output.close();
    ASSERT_TRUE(output);

    const auto rejected = event_store::AppendOnlyLog::open(path);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::event_corrupt);
    EXPECT_NE(rejected.error().message.find("larger than the supported limit"), std::string::npos);
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    EXPECT_FALSE(cleanup_error);
}

/// Verifies that a near-overflow sequence without its required predecessor is rejected as corrupt history.
TEST(RuntimeInfrastructureTest, EventLogRejectsDiscontinuousSequenceNearOverflow) {
    const auto directory = temporary_project_path("sequence-overflow");
    const auto path = directory / "events.log";
    const core::ProjectId project{"sequence-overflow-project"};
    const core::CorrelationId correlation{"sequence-overflow-correlation"};
    core::events::EventEnvelope last_event;
    last_event.event_id = core::EventId{"maximum-sequence-event"};
    last_event.global_sequence = std::numeric_limits<std::uint64_t>::max();
    last_event.project = project;
    last_event.aggregate_kind = "test";
    last_event.aggregate_id = "maximum-sequence";
    last_event.event_type = "TestStateChanged";
    last_event.schema_version = 1U;
    last_event.created_at = 1U;
    last_event.correlation = correlation;
    last_event.source_service = "runtime-test";
    last_event.idempotency_key = "maximum-sequence-key";
    last_event.payload = "value=maximum;";
    last_event.payload_length = last_event.payload.size();
    const auto encoded = event_store::EventCodec::encode(last_event);
    std::string batch_payload;
    const auto append_batch_u64 = [&](std::uint64_t value) {
        for (std::size_t index{}; index < sizeof(value); ++index)
            batch_payload.push_back(static_cast<char>((value >> (index * 8U)) & 0xffU));
    };
    append_batch_u64(1U);
    append_batch_u64(encoded.size());
    batch_payload.append(encoded);

    std::ofstream output(path, std::ios::binary);
    ASSERT_TRUE(output);
    output.write("NGHEVT01", 8);
    // The active batch frame isolates the near-overflow gap without billions of preceding records.
    // Keep these local writers aligned with the on-disk little-endian integer encoding.
    const auto write_u32 = [&](std::uint32_t value) {
        for (std::size_t index{}; index < sizeof(value); ++index)
            output.put(static_cast<char>((value >> (index * 8U)) & 0xffU));
    };
    const auto write_u64 = [&](std::uint64_t value) {
        for (std::size_t index{}; index < sizeof(value); ++index)
            output.put(static_cast<char>((value >> (index * 8U)) & 0xffU));
    };
    write_u32(2U);
    write_u64(batch_payload.size());
    write_u32(core::events::checksum(batch_payload));
    output.write(batch_payload.data(), static_cast<std::streamsize>(batch_payload.size()));
    output.close();
    ASSERT_TRUE(output);

    // A valid log must begin at sequence one and remain contiguous, so the isolated maximum cannot be recovered.
    const auto rejected = event_store::AppendOnlyLog::open(path);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::event_corrupt);
    EXPECT_NE(rejected.error().message.find("discontinuous"), std::string::npos);
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    EXPECT_FALSE(cleanup_error);
}

/// Verifies that a complete frame checksum failure is rejected rather than silently projected.
TEST(RuntimeInfrastructureTest, EventLogRejectsChecksumFailure) {
    const auto directory = temporary_project_path("checksum-failure");
    const core::ProjectId project{"checksum-project"};
    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    const auto draft = core::events::project_created(project, core::CorrelationId{"checksum-correlation"});
    ASSERT_TRUE((*store)->append(project, std::span{&draft, 1}));
    (*store)->close();
    std::fstream bytes(directory / "events.log", std::ios::binary | std::ios::in | std::ios::out);
    ASSERT_TRUE(bytes);
    bytes.seekp(-1, std::ios::end);
    char last{};
    bytes.read(&last, 1);
    bytes.seekp(-1, std::ios::end);
    last ^= 0x01;
    bytes.write(&last, 1);
    bytes.close();
    const auto corrupted = event_store::AppendOnlyLog::open(directory / "events.log");
    EXPECT_FALSE(corrupted);
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

} // namespace
} // namespace recode::runtime::tests
