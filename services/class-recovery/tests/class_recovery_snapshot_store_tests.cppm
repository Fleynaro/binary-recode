// Module purpose: This suite verifies immutable, content-addressed PSM snapshot persistence independently of graph
// construction. It covers atomic generation reuse, byte and repository budgets, reload integrity, safe locators,
// concurrent publication across threads and processes, and storage telemetry without retaining or rebuilding any
// Global DFG graph bodies.
module;

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#endif

#include <gtest/gtest.h>
#include <sqlite3.h>

export module recode.service.class_recovery.snapshot_store_tests;

import std;
import recode.core.contracts.class_recovery;
import recode.core.diagnostics;
import recode.core.digest;
import recode.observability.telemetry;
import recode.service.class_recovery.snapshot_quota_ledger;
import recode.service.class_recovery.snapshot_store;

namespace recode::services::class_recovery::snapshot_store_tests {

using recode::core::DiagnosticCode;
using recode::core::contracts::SemanticSnapshotStoreLimits;
namespace telemetry = recode::observability::telemetry;

/// Owns one unique test repository and removes its artifacts even when a GoogleTest assertion returns early.
class ScopedSnapshotStoreDirectory final {
public:
    /// Creates a uniquely named temporary directory for one independent persistence scenario.
    /// @param test_name Short test-specific suffix used only to make the temporary directory easier to inspect.
    /// @post The root is unique to this test process and no preexisting directory is intentionally reused.
    explicit ScopedSnapshotStoreDirectory(std::string_view test_name)
        : root_(std::filesystem::temp_directory_path() /
                ("recode-psm-snapshot-store-" + std::string{test_name} + "-" +
                 std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))) {}

    /// Removes the test repository after its store objects have been destroyed.
    /// @sideeffects Recursively removes only the unique temporary path created by this helper.
    ~ScopedSnapshotStoreDirectory() {
        std::error_code ignored_error;
        std::filesystem::remove_all(root_, ignored_error);
    }

    /// Returns the owned repository path used to construct file-store instances.
    /// @return Stable path for the lifetime of this helper.
    [[nodiscard]] const std::filesystem::path& path() const noexcept { return root_; }

private:
    /// Unique temporary directory owned by this test helper.
    std::filesystem::path root_;
};

/// Holds a real SQLite read transaction so the publisher's rollback-journal COMMIT deterministically returns BUSY.
/// The connection is established only after a generation has been reserved, keeping the test at the post-rename
/// finalization boundary instead of simulating a ledger failure inside production code.
class ScopedSnapshotQuotaReadTransaction final {
public:
    /// Opens the per-repository quota database without starting a transaction yet.
    explicit ScopedSnapshotQuotaReadTransaction(const std::filesystem::path& repository)
        : database_path_(repository / ".semantic-snapshot-index.sqlite3") {}

    /// Rolls back and closes the held read connection even when a test assertion returns early.
    ~ScopedSnapshotQuotaReadTransaction() {
        if (database_)
            sqlite3_close_v2(database_);
    }

    /// Acquires a shared database lock by reading one initialized ledger row inside an explicit transaction.
    /// @return SQLite status from open, begin, query, or statement finalization.
    [[nodiscard]] int begin_and_read() {
        const auto database_path_utf8 = database_path_.u8string();
        const std::string database_path_text{reinterpret_cast<const char*>(database_path_utf8.data()),
                                              database_path_utf8.size()};
        const int open_result = sqlite3_open_v2(database_path_text.c_str(), &database_,
                                                SQLITE_OPEN_READONLY | SQLITE_OPEN_FULLMUTEX, nullptr);
        if (open_result != SQLITE_OK)
            return open_result;
        const int begin_result = sqlite3_exec(database_, "BEGIN", nullptr, nullptr, nullptr);
        if (begin_result != SQLITE_OK)
            return begin_result;
        sqlite3_stmt* statement{};
        const int prepare_result = sqlite3_prepare_v2(
            database_, "SELECT total_bytes FROM semantic_snapshot_store_state WHERE singleton=1", -1,
            &statement, nullptr);
        if (prepare_result != SQLITE_OK)
            return prepare_result;
        const int step_result = sqlite3_step(statement);
        const int finalize_result = sqlite3_finalize(statement);
        return step_result == SQLITE_ROW ? finalize_result : step_result;
    }

    /// Releases the reader so journal recovery can acquire SQLite's exclusive commit lock.
    [[nodiscard]] int release() {
        if (!database_)
            return SQLITE_MISUSE;
        const int rollback_result = sqlite3_exec(database_, "ROLLBACK", nullptr, nullptr, nullptr);
        const int close_result = sqlite3_close_v2(database_);
        database_ = nullptr;
        return rollback_result == SQLITE_OK ? close_result : rollback_result;
    }

private:
    /// Repository-local SQLite quota index held by this test reader.
    std::filesystem::path database_path_;
    /// Open connection retaining a shared lock until explicit rollback or cleanup.
    sqlite3* database_{};
};

#if defined(_WIN32)
/// Owns one test cleanup action so early GoogleTest assertion returns still release child processes and environment.
/// The helper is deliberately local to these process tests; no application lifetime is coupled to test coordination.
class ScopedWorkerCleanup final {
public:
    /// Stores one cleanup callback whose effects must run on every exit path from a process integration test.
    /// @param cleanup Callback that releases wait gates, closes process handles, or clears private test variables.
    explicit ScopedWorkerCleanup(std::function<void()> cleanup) : cleanup_(std::move(cleanup)) {}

    /// Runs the owned cleanup action once at scope exit.
    ~ScopedWorkerCleanup() {
        if (cleanup_)
            cleanup_();
    }

    /// Disallows duplicating the owned cleanup action, which would release process resources twice.
    ScopedWorkerCleanup(const ScopedWorkerCleanup&) = delete;
    /// Disallows replacing a cleanup action after a test has established its lifetime boundary.
    ScopedWorkerCleanup& operator=(const ScopedWorkerCleanup&) = delete;

private:
    /// Cleanup action moved into the guard and invoked by its destructor.
    std::function<void()> cleanup_;
};
#endif

#if defined(_WIN32)
/// Reads one optional process environment value used to configure a filtered child test invocation.
/// @param key Wide environment-variable name that is private to the snapshot-store test protocol.
/// @return The complete value when set and representable in the bounded Windows environment buffer.
[[nodiscard]] std::optional<std::wstring> worker_environment_value(std::wstring_view key) {
    std::array<wchar_t, 32768U> buffer{};
    const std::wstring owned_key{key};
    const DWORD length = GetEnvironmentVariableW(owned_key.c_str(), buffer.data(),
                                                 static_cast<DWORD>(buffer.size()));
    if (length == 0U || length >= buffer.size())
        return std::nullopt;
    return std::wstring{buffer.data(), length};
}

/// Publishes a zero-byte marker so the parent can coordinate child processes without touching repository state.
/// @param path Marker path inside the isolated coordination directory.
/// @return True when the marker file was created and closed successfully.
[[nodiscard]] bool write_worker_marker(const std::filesystem::path& path) {
    std::ofstream marker{path, std::ios::binary | std::ios::out | std::ios::trunc};
    if (!marker)
        return false;
    marker.close();
    return static_cast<bool>(marker);
}
#endif

/// Writes one exact test payload and verifies close errors before a fixture is treated as durable input.
/// @param path Destination file within a uniquely owned temporary repository.
/// @param bytes Exact contents used by the quota ledger or recovery scenario.
/// @return True only when the file opened, flushed, and closed successfully.
[[nodiscard]] bool write_fixture_file(const std::filesystem::path& path, std::string_view bytes) {
    std::ofstream output{path, std::ios::binary | std::ios::out | std::ios::trunc};
    if (!output)
        return false;
    output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    output.close();
    return static_cast<bool>(output);
}

/// Constructs the stable locator grammar from fixture bytes using the production digest implementation.
/// @param bytes Exact payload whose address is needed for a legacy or crash-recovery directory.
/// @return Canonical SHA-256-v1 snapshot locator accepted by the store and quota ledger.
[[nodiscard]] std::string fixture_snapshot_locator(std::string_view bytes) {
    return "psm-snapshot-sha256-v1-" + recode::core::sha256_digest_hex(bytes);
}

/// Finds one signed integer telemetry field without depending on vector position or attribute ordering.
/// @param span Captured lifecycle record inspected by a test assertion.
/// @param key Stable attribute key emitted by the snapshot-store contract.
/// @return The integer value when the field exists and has the expected bounded scalar type.
[[nodiscard]] std::optional<std::int64_t> integer_span_attribute(
    const telemetry::CapturedSpanRecord& span, std::string_view key) {
    const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
    if (attribute == span.attributes.end())
        return std::nullopt;
    const auto* value = std::get_if<std::int64_t>(&attribute->value);
    return value ? std::optional<std::int64_t>{*value} : std::nullopt;
}

/// Finds one string telemetry field used to identify the ledger's bounded recovery action.
/// @param span Captured lifecycle record inspected by a test assertion.
/// @param key Stable attribute key emitted by the snapshot-store contract.
/// @return String value when the field exists with the expected type, otherwise no value.
[[nodiscard]] std::optional<std::string> string_span_attribute(
    const telemetry::CapturedSpanRecord& span, std::string_view key) {
    const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
    if (attribute == span.attributes.end())
        return std::nullopt;
    const auto* value = std::get_if<std::string>(&attribute->value);
    return value ? std::optional<std::string>{*value} : std::nullopt;
}

/// Finds one Boolean telemetry field without depending on attribute ordering.
[[nodiscard]] std::optional<bool> bool_span_attribute(const telemetry::CapturedSpanRecord& span,
                                                      std::string_view key) {
    const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
    if (attribute == span.attributes.end())
        return std::nullopt;
    const auto* value = std::get_if<bool>(&attribute->value);
    return value ? std::optional<bool>{*value} : std::nullopt;
}

#if defined(_WIN32)
/// Waits for one child-process marker without polling indefinitely if the worker failed before reaching a gate.
/// @param path Marker path expected from a particular point in the worker lifecycle.
/// @param timeout Maximum time the parent test waits before reporting a failed handoff.
/// @return True when the marker appears before the bounded timeout.
[[nodiscard]] bool wait_for_worker_marker(const std::filesystem::path& path,
                                          std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        std::error_code filesystem_error;
        if (std::filesystem::exists(path, filesystem_error) && !filesystem_error)
            return true;
        std::this_thread::sleep_for(std::chrono::milliseconds{5});
    }
    return false;
}

/// Starts this GoogleTest executable again with only the deterministic quota worker case selected.
/// @return Native process and thread handles, or no value if Windows could not start the child.
[[nodiscard]] std::optional<PROCESS_INFORMATION> launch_snapshot_store_worker() {
    std::array<wchar_t, 32768U> executable_buffer{};
    const DWORD executable_length = GetModuleFileNameW(nullptr, executable_buffer.data(),
                                                       static_cast<DWORD>(executable_buffer.size()));
    if (executable_length == 0U || executable_length >= executable_buffer.size())
        return std::nullopt;
    const std::wstring executable{executable_buffer.data(), executable_length};
    std::wstring command_line = L"\"" + executable +
                                L"\" --gtest_filter=ClassRecoverySnapshotStore.ProcessQuotaWorker --gtest_color=no";
    STARTUPINFOW startup_info{};
    startup_info.cb = sizeof(startup_info);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(executable.c_str(), command_line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                        nullptr, nullptr, &startup_info, &process))
        return std::nullopt;
    return process;
}

/// Reads the bounded single-word result written by one quota worker before its process exits.
/// @param path Worker-owned result path in the isolated coordination directory.
/// @return Result token, or no value when the worker did not publish a complete status.
[[nodiscard]] std::optional<std::string> read_worker_result(const std::filesystem::path& path) {
    std::ifstream input{path, std::ios::binary | std::ios::in};
    if (!input)
        return std::nullopt;
    std::string result;
    input >> result;
    return input ? std::optional<std::string>{std::move(result)} : std::nullopt;
}
#endif

/// Publishes, reloads, and reuses exact bytes across store recreation to prove snapshots are disk-backed artifacts.
/// The stable content locator is independent of semantic model IDs, so build-provenance variants can coexist.
TEST(ClassRecoverySnapshotStore, PublishesAndReloadsImmutableContentAddressedGeneration) {
    telemetry::SpanCaptureScope spans;
    ScopedSnapshotStoreDirectory directory{"roundtrip"};
    const std::string encoded_snapshot{"{\"schema\":45,\"model_id\":\"psm-model-sha256-v25-example\"}"};
    std::string locator;

    {
        FileSemanticSnapshotStore store{directory.path()};
        const auto published = store.publish_snapshot(encoded_snapshot);
        ASSERT_TRUE(published) << published.error().message;
        locator = *published;
        EXPECT_TRUE(locator.starts_with("psm-snapshot-sha256-v1-"));

        const auto loaded = store.load_snapshot(locator);
        ASSERT_TRUE(loaded) << loaded.error().message;
        EXPECT_EQ(*loaded, encoded_snapshot);

        const auto repeated = store.publish_snapshot(encoded_snapshot);
        ASSERT_TRUE(repeated) << repeated.error().message;
        EXPECT_EQ(*repeated, locator);
    }

    // A fresh object must load the bytes from the immutable artifact instead of an in-memory cache.
    {
        FileSemanticSnapshotStore restored_store{directory.path()};
        const auto restored = restored_store.load_snapshot(locator);
        ASSERT_TRUE(restored) << restored.error().message;
        EXPECT_EQ(*restored, encoded_snapshot);
    }

    const auto captured = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.snapshot_store.publish" && span.outcome == "ok" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "class_recovery.snapshot_store.generation_reused" &&
                          std::get_if<bool>(&field.value) && !*std::get_if<bool>(&field.value);
               });
    })) << "A first publication should expose one bounded successful lifecycle span.";
    EXPECT_TRUE(std::ranges::any_of(captured, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.snapshot_store.publish" && span.outcome == "ok" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "class_recovery.snapshot_store.generation_reused" &&
                          std::get_if<bool>(&field.value) && *std::get_if<bool>(&field.value);
               });
    })) << "Idempotent immutable publication should be distinguishable from a new generation.";
    EXPECT_TRUE(std::ranges::any_of(captured, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.snapshot_store.load" && span.outcome == "ok";
    })) << "Disk-backed generation reloads should appear in the trace without logging artifact bytes.";
    EXPECT_TRUE(std::ranges::any_of(captured, [](const telemetry::CapturedSpanRecord& span) {
        if ((span.name != "class_recovery.snapshot_store.publish" &&
             span.name != "class_recovery.snapshot_store.load") || span.outcome != "ok")
            return false;
        const auto acquired = std::ranges::find(span.attributes,
                                                "class_recovery.snapshot_store.cross_process_lock_acquired",
                                                &telemetry::Field::key);
        const auto attempts = std::ranges::find(span.attributes,
                                                "class_recovery.snapshot_store.repository_lock_attempts",
                                                &telemetry::Field::key);
        const auto wait = std::ranges::find(span.attributes,
                                            "class_recovery.snapshot_store.repository_lock_wait_ms",
                                            &telemetry::Field::key);
        const auto exclusive = std::ranges::find(span.attributes,
                                                 "class_recovery.snapshot_store.repository_lock_exclusive",
                                                 &telemetry::Field::key);
        const auto* acquired_value = acquired == span.attributes.end()
                                         ? nullptr : std::get_if<bool>(&acquired->value);
        const auto* attempt_value = attempts == span.attributes.end()
                                        ? nullptr : std::get_if<std::int64_t>(&attempts->value);
        const auto* wait_value = wait == span.attributes.end()
                                     ? nullptr : std::get_if<std::int64_t>(&wait->value);
        const auto* exclusive_value = exclusive == span.attributes.end()
                                          ? nullptr : std::get_if<bool>(&exclusive->value);
        return acquired_value && *acquired_value && attempt_value && *attempt_value >= 1 &&
               wait_value && *wait_value >= 0 && exclusive_value &&
               *exclusive_value == (span.name == "class_recovery.snapshot_store.publish");
    })) << "Repository spans should expose bounded cross-process lock acquisition measurements.";
}

/// Rejects path-like locators and detects tampering before corrupted bytes reach the semantic snapshot decoder.
/// Erasure is idempotent so a retired generation cannot consume quota after a repeated cleanup request.
TEST(ClassRecoverySnapshotStore, RejectsUnsafeLocatorsAndDetectsStoredCorruption) {
    ScopedSnapshotStoreDirectory directory{"integrity"};
    FileSemanticSnapshotStore store{directory.path()};
    const std::string encoded_snapshot{"{\"schema\":45,\"payload\":\"integrity-check\"}"};
    const auto published = store.publish_snapshot(encoded_snapshot);
    ASSERT_TRUE(published) << published.error().message;

    const auto traversal = store.load_snapshot("../escape");
    ASSERT_FALSE(traversal);
    EXPECT_EQ(traversal.error().code, DiagnosticCode::invalid_argument);

    const auto stored_path = directory.path() / *published / "snapshot.psm";
    {
        std::ofstream damaged{stored_path, std::ios::binary | std::ios::out | std::ios::trunc};
        ASSERT_TRUE(damaged);
        damaged << "tampered";
        damaged.close();
        ASSERT_TRUE(damaged);
    }
    const auto corrupt = store.load_snapshot(*published);
    ASSERT_FALSE(corrupt);
    EXPECT_EQ(corrupt.error().code, DiagnosticCode::parse_failure);

    const auto erased = store.erase_snapshot(*published);
    ASSERT_TRUE(erased);
    EXPECT_TRUE(store.erase_snapshot(*published));
    const auto missing = store.load_snapshot(*published);
    ASSERT_FALSE(missing);
    EXPECT_EQ(missing.error().code, DiagnosticCode::resource_unavailable);
}

/// Confirms a disk-budget failure leaves every previously published immutable generation readable.
/// The failed new generation is never renamed into the repository, so no partial artifact can shadow older content.
TEST(ClassRecoverySnapshotStore, DiskBudgetFailurePreservesPriorGeneration) {
    ScopedSnapshotStoreDirectory directory{"disk-budget"};
    const SemanticSnapshotStoreLimits limits{128U, 64U};
    FileSemanticSnapshotStore store{directory.path(), limits};
    const std::string first_snapshot(40U, 'a');
    const std::string second_snapshot(40U, 'b');

    const auto first_locator = store.publish_snapshot(first_snapshot);
    ASSERT_TRUE(first_locator) << first_locator.error().message;
    const auto second_locator = store.publish_snapshot(second_snapshot);
    ASSERT_FALSE(second_locator);
    EXPECT_EQ(second_locator.error().code, DiagnosticCode::resource_unavailable);

    const auto prior_generation = store.load_snapshot(*first_locator);
    ASSERT_TRUE(prior_generation) << prior_generation.error().message;
    EXPECT_EQ(*prior_generation, first_snapshot);

    const auto absent_new_generation = store.load_snapshot(
        "psm-snapshot-sha256-v1-" + recode::core::sha256_digest_hex(second_snapshot));
    ASSERT_FALSE(absent_new_generation);
    EXPECT_EQ(absent_new_generation.error().code, DiagnosticCode::resource_unavailable);
}

/// Injects disk-full failures from scratch-file completion through final publication and preserves the old generation.
/// The test seam returns ENOSPC at real publication boundaries, so production cleanup and quota paths run.
TEST(ClassRecoverySnapshotStore, DiskIoFailuresRollbackStagingAndPreservePriorGeneration) {
    telemetry::SpanCaptureScope spans;
    struct FailureScenario final {
        FileSemanticSnapshotStore::TestFaultPoint fault_point;
        std::string_view name;
        std::string_view expected_stage;
    };
    constexpr std::array scenarios{
        FailureScenario{FileSemanticSnapshotStore::TestFaultPoint::stream_scratch_flush,
                        "scratch-flush", "flush_stream_scratch"},
        FailureScenario{FileSemanticSnapshotStore::TestFaultPoint::stream_scratch_close,
                        "scratch-close", "close_stream_scratch"},
        FailureScenario{FileSemanticSnapshotStore::TestFaultPoint::staging_directory_creation,
                        "staging-create", "create_staging_generation"},
        FailureScenario{FileSemanticSnapshotStore::TestFaultPoint::stream_scratch_promotion,
                        "staging-promote", "move_stream_scratch_to_generation"},
        FailureScenario{FileSemanticSnapshotStore::TestFaultPoint::generation_publication,
                        "generation-rename", "publish_generation"},
    };

    for (const auto& scenario : scenarios) {
        SCOPED_TRACE(scenario.name);
        ScopedSnapshotStoreDirectory directory{scenario.name};
        constexpr SemanticSnapshotStoreLimits limits{4096U, 8192U};
        const std::string prior_snapshot = "previous-generation-" + std::string{scenario.name};
        const std::string failed_snapshot = "new-generation-after-enospc-" + std::string{scenario.name};
        FileSemanticSnapshotStore stable_store{directory.path(), limits};
        const auto prior_locator = stable_store.publish_snapshot(prior_snapshot);
        ASSERT_TRUE(prior_locator) << prior_locator.error().message;

        FileSemanticSnapshotStore failing_store{directory.path(), limits, scenario.fault_point};
        const auto failed_publish = failing_store.publish_snapshot_stream([&](auto& output) {
            return output.append(failed_snapshot);
        });
        ASSERT_FALSE(failed_publish);
        EXPECT_EQ(failed_publish.error().code, DiagnosticCode::resource_unavailable);

        const auto prior_reload = stable_store.load_snapshot(*prior_locator);
        ASSERT_TRUE(prior_reload) << prior_reload.error().message;
        EXPECT_EQ(*prior_reload, prior_snapshot);

        const auto failed_locator = fixture_snapshot_locator(failed_snapshot);
        const auto absent_failed_generation = stable_store.load_snapshot(failed_locator);
        ASSERT_FALSE(absent_failed_generation);
        EXPECT_EQ(absent_failed_generation.error().code, DiagnosticCode::resource_unavailable);

        SemanticSnapshotQuotaLedger ledger{directory.path()};
        const auto accounted_bytes = ledger.total_bytes();
        ASSERT_TRUE(accounted_bytes) << accounted_bytes.error().message;
        EXPECT_EQ(*accounted_bytes, prior_snapshot.size())
            << "A failed disk operation must refund the reserved generation bytes.";
        EXPECT_FALSE(std::filesystem::exists(directory.path() / ".semantic-snapshot-stream.tmp"));
        EXPECT_FALSE(std::ranges::any_of(std::filesystem::directory_iterator{directory.path()},
                                         [](const std::filesystem::directory_entry& entry) {
                                             return entry.path().filename().string().starts_with(".pending-");
                                         })) << "Failed publication must leave no partial generation directory.";

        const auto captured = spans.spans();
        EXPECT_TRUE(std::ranges::any_of(captured, [&](const telemetry::CapturedSpanRecord& span) {
            return span.name == "class_recovery.snapshot_store.publish_stream" && span.outcome == "error" &&
                   string_span_attribute(span, "recode.error.stage") == scenario.expected_stage &&
                   string_span_attribute(span, "recode.error.code") == "resource_unavailable";
        })) << "The failed storage boundary should be visible in the correlated operation span.";

        FileSemanticSnapshotStore retry_store{directory.path(), limits};
        const auto retry = retry_store.publish_snapshot_stream([&](auto& output) {
            return output.append(failed_snapshot);
        });
        ASSERT_TRUE(retry) << retry.error().message;
        EXPECT_EQ(*retry, failed_locator);
        const auto retry_reload = retry_store.load_snapshot(*retry);
        ASSERT_TRUE(retry_reload) << retry_reload.error().message;
        EXPECT_EQ(*retry_reload, failed_snapshot);
    }
}

/// Confirms an already-requested cancellation and a throwing probe produce typed outcomes without creating a repository.
/// These preflight cases ensure user callbacks cannot accidentally leave even an empty staging directory behind.
TEST(ClassRecoverySnapshotStore, RejectsPreflightCancellationAndProbeExceptions) {
    telemetry::SpanCaptureScope spans;
    ScopedSnapshotStoreDirectory directory{"cancel-before-start"};
    FileSemanticSnapshotStore store{directory.path()};

    const auto cancelled = store.publish_snapshot("cancelled snapshot", [] { return true; });
    ASSERT_FALSE(cancelled);
    EXPECT_EQ(cancelled.error().code, DiagnosticCode::cancelled);
    EXPECT_FALSE(std::filesystem::exists(directory.path()));

    const auto callback_error = store.publish_snapshot("throwing probe", []() -> bool {
        throw std::runtime_error{"test-only cancellation probe failure"};
    });
    ASSERT_FALSE(callback_error);
    EXPECT_EQ(callback_error.error().code, DiagnosticCode::invalid_argument);
    EXPECT_FALSE(std::filesystem::exists(directory.path()));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.snapshot_store.publish" && span.outcome == "error" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.error.code" &&
                          std::get_if<std::string>(&field.value) &&
                          *std::get_if<std::string>(&field.value) == "cancelled";
               });
    })) << "Cancellation should remain a typed operation outcome at the snapshot publication span.";
}

/// Keeps the streamed publish API atomic when the producer fails or cancellation arrives after its bytes were written.
/// The repository-local scratch file is private to an operation and must be removed before either failure returns.
TEST(ClassRecoverySnapshotStore, StreamProducerFailureAndCancellationRemoveScratchArtifact) {
    telemetry::SpanCaptureScope spans;
    ScopedSnapshotStoreDirectory directory{"stream-failure-cleanup"};
    FileSemanticSnapshotStore store{directory.path()};
    const auto scratch_path = directory.path() / ".semantic-snapshot-stream.tmp";
    const std::string prior_bytes{"previous committed generation"};
    const auto prior_locator = store.publish_snapshot(prior_bytes);
    ASSERT_TRUE(prior_locator) << prior_locator.error().message;

    const auto producer_failure = store.publish_snapshot_stream([](auto& output) {
        const auto appended = output.append("partial but unpublished bytes");
        if (!appended)
            return appended;
        return recode::core::Result<void>{std::unexpected(recode::core::Error::make(
            DiagnosticCode::invalid_argument, "Fixture stream producer intentionally failed"))};
    });
    ASSERT_FALSE(producer_failure);
    EXPECT_EQ(producer_failure.error().code, DiagnosticCode::invalid_argument);
    EXPECT_FALSE(std::filesystem::exists(scratch_path));

    constexpr std::string_view cancelled_bytes{"stream cancelled before atomic commit"};
    std::size_t cancellation_probe_calls{};
    const auto cancelled = store.publish_snapshot_stream(
        [&](auto& output) {
            auto appended = output.append(cancelled_bytes);
            if (!appended)
                return appended;
            return recode::core::Result<void>{};
        },
        [&] { return ++cancellation_probe_calls >= 6U; });
    ASSERT_FALSE(cancelled);
    EXPECT_EQ(cancelled.error().code, DiagnosticCode::cancelled);
    EXPECT_FALSE(std::filesystem::exists(scratch_path));
    EXPECT_EQ(cancellation_probe_calls, 6U);
    const auto prior_reload = store.load_snapshot(*prior_locator);
    ASSERT_TRUE(prior_reload) << prior_reload.error().message;
    EXPECT_EQ(*prior_reload, prior_bytes);
    const auto cancelled_locator = fixture_snapshot_locator(cancelled_bytes);
    const auto cancelled_reload = store.load_snapshot(cancelled_locator);
    ASSERT_FALSE(cancelled_reload);
    EXPECT_EQ(cancelled_reload.error().code, DiagnosticCode::resource_unavailable);
    EXPECT_FALSE(std::ranges::any_of(std::filesystem::directory_iterator{directory.path()},
                                     [](const std::filesystem::directory_entry& entry) {
                                         const auto name = entry.path().filename().string();
                                         return name.starts_with(".pending-");
                                     }));

    const auto captured = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.snapshot_store.publish_stream" && span.outcome == "error" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "class_recovery.snapshot_store.cancelled_stage" &&
                          std::get_if<std::string>(&field.value) &&
                          *std::get_if<std::string>(&field.value) == "cancelled_before_atomic_publish";
               });
    })) << "The store trace should identify cancellation after staging and before atomic publication.";
}

/// Cancels the one-time legacy quota-index migration at a bounded polling point without creating a new generation.
/// Seeded zero-byte files exercise migration cancellation without consuming the repository's payload byte budget.
TEST(ClassRecoverySnapshotStore, CancelsDuringLegacyQuotaIndexMigration) {
    telemetry::SpanCaptureScope spans;
    ScopedSnapshotStoreDirectory directory{"cancel-during-scan"};
    std::filesystem::create_directories(directory.path());
    for (std::size_t index = 0U; index < 256U; ++index) {
        std::ofstream seed{directory.path() / ("entry-" + std::to_string(index) + ".dat"),
                          std::ios::binary | std::ios::out};
        ASSERT_TRUE(seed) << "The quota-scan fixture must create every seed entry.";
    }
    FileSemanticSnapshotStore store{directory.path()};
    std::size_t probe_calls{};
    const auto cancellation_probe = [&] { return ++probe_calls >= 3U; };
    const auto cancelled = store.publish_snapshot("cancel while measuring repository", cancellation_probe);
    ASSERT_FALSE(cancelled);
    EXPECT_EQ(cancelled.error().code, DiagnosticCode::cancelled);
    EXPECT_EQ(probe_calls, 3U);
    EXPECT_FALSE(std::ranges::any_of(std::filesystem::directory_iterator{directory.path()},
                                     [](const std::filesystem::directory_entry& entry) {
                                         return entry.path().filename().string().starts_with(".pending-") ||
                                                entry.path().filename().string().starts_with("psm-snapshot-");
                                     }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.snapshot_store.publish" && span.outcome == "error" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.error.stage" && std::get_if<std::string>(&field.value) &&
                          *std::get_if<std::string>(&field.value) == "cancelled_during_quota_migration";
               });
    })) << "The trace should identify cancellation during the one-time quota-index migration.";
}

/// Imports old generations and untracked bytes once, then checks that later budget decisions use indexed totals.
/// The first load triggers migration; failed and successful publications both report zero subsequent directory scans.
TEST(ClassRecoverySnapshotStore, MigratesLegacyQuotaOnceAndUsesIndexedBudgetTotals) {
    telemetry::SpanCaptureScope spans;
    ScopedSnapshotStoreDirectory directory{"legacy-quota-migration"};
    std::filesystem::create_directories(directory.path());
    const std::string legacy_snapshot{"legacy snapshot payload"};
    const std::string legacy_sidecar{"legacy sidecar"};
    const auto legacy_locator = fixture_snapshot_locator(legacy_snapshot);
    const auto legacy_directory = directory.path() / legacy_locator;
    std::filesystem::create_directories(legacy_directory);
    ASSERT_TRUE(write_fixture_file(legacy_directory / "snapshot.psm", legacy_snapshot));
    ASSERT_TRUE(write_fixture_file(directory.path() / "legacy-note.bin", legacy_sidecar));

    const std::uint64_t legacy_bytes = legacy_snapshot.size() + legacy_sidecar.size();
    const std::string over_budget_snapshot{"new"};
    {
        FileSemanticSnapshotStore constrained_store{
            directory.path(), SemanticSnapshotStoreLimits{128U, legacy_bytes + over_budget_snapshot.size() - 1U}};
        const auto loaded = constrained_store.load_snapshot(legacy_locator);
        ASSERT_TRUE(loaded) << loaded.error().message;
        EXPECT_EQ(*loaded, legacy_snapshot);
        const auto rejected = constrained_store.publish_snapshot(over_budget_snapshot);
        ASSERT_FALSE(rejected);
        EXPECT_EQ(rejected.error().code, DiagnosticCode::resource_unavailable);
    }

    const auto captured = spans.spans();
    const auto migrated_load = std::ranges::find_if(captured, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.snapshot_store.load" && span.outcome == "ok" &&
               string_span_attribute(span, "class_recovery.snapshot_store.recovery_action") == std::nullopt;
    });
    ASSERT_NE(migrated_load, captured.end());
    EXPECT_GE(integer_span_attribute(*migrated_load,
                                     "class_recovery.snapshot_store.quota_index_entries_scanned").value_or(0),
              3);
    EXPECT_EQ(integer_span_attribute(*migrated_load,
                                     "class_recovery.snapshot_store.quota_index_generations_indexed").value_or(0),
              1);
    EXPECT_EQ(integer_span_attribute(*migrated_load,
                                     "class_recovery.snapshot_store.quota_index_legacy_untracked_bytes").value_or(0),
              static_cast<std::int64_t>(legacy_sidecar.size()));
    const auto rejected_publish = std::ranges::find_if(captured, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.snapshot_store.publish" && span.outcome == "error" &&
               integer_span_attribute(span, "class_recovery.snapshot_store.quota_index_entries_scanned") == 0;
    });
    ASSERT_NE(rejected_publish, captured.end())
        << "A repeated quota decision should read the indexed aggregate without re-enumerating the file tree.";

    const std::string accepted_snapshot{"a later generation"};
    {
        FileSemanticSnapshotStore expanded_store{
            directory.path(), SemanticSnapshotStoreLimits{128U, legacy_bytes + accepted_snapshot.size() + 32U}};
        const auto published = expanded_store.publish_snapshot(accepted_snapshot);
        ASSERT_TRUE(published) << published.error().message;
    }
    const auto after_migration = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(after_migration, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.snapshot_store.publish" && span.outcome == "ok" &&
               integer_span_attribute(span, "class_recovery.snapshot_store.quota_index_entries_scanned") == 0 &&
               integer_span_attribute(span, "class_recovery.snapshot_store.repository_bytes_after").has_value();
    })) << "Successful quota accounting should use O(1) indexed totals after the migration boundary.";
}

/// Rolls back an interrupted publish when its atomic rename never made the final generation visible.
/// The next repository mutation removes the recorded staging path, refunds its reservation, and then continues.
TEST(ClassRecoverySnapshotStore, RecoversAbandonedPublishReservationAndStagingDirectory) {
    telemetry::SpanCaptureScope spans;
    ScopedSnapshotStoreDirectory directory{"recover-abandoned-publish"};
    std::filesystem::create_directories(directory.path());
    SemanticSnapshotQuotaLedger ledger{directory.path()};
    ASSERT_TRUE(ledger.initialize_if_needed());

    const std::string interrupted_snapshot{"interrupted publish bytes"};
    const auto interrupted_locator = fixture_snapshot_locator(interrupted_snapshot);
    const auto staging_name = ".pending-" + interrupted_locator;
    ASSERT_TRUE(ledger.reserve_publish(interrupted_locator, interrupted_snapshot.size(), 4096U, staging_name));
    const auto staging_directory = directory.path() / staging_name;
    std::filesystem::create_directories(staging_directory);
    ASSERT_TRUE(write_fixture_file(staging_directory / "snapshot.psm", interrupted_snapshot));

    FileSemanticSnapshotStore store{directory.path()};
    const std::string next_snapshot{"next generation"};
    const auto next_locator = store.publish_snapshot(next_snapshot);
    ASSERT_TRUE(next_locator) << next_locator.error().message;
    EXPECT_FALSE(std::filesystem::exists(staging_directory));
    auto interrupted_generation = ledger.find_generation(interrupted_locator);
    ASSERT_TRUE(interrupted_generation);
    EXPECT_FALSE(*interrupted_generation);
    const auto accounted_bytes = ledger.total_bytes();
    ASSERT_TRUE(accounted_bytes);
    EXPECT_EQ(*accounted_bytes, next_snapshot.size());
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.snapshot_store.publish" && span.outcome == "ok" &&
               string_span_attribute(span, "class_recovery.snapshot_store.recovery_action") ==
                   "rollback_unpublished_generation";
    })) << "Recovery telemetry should distinguish refunding a reservation from completing a visible generation.";
}

/// Completes the index transition when a process exited after atomic rename but before SQLite marked the row committed.
/// The existing final file is accepted only when its byte length matches the durable reservation and its digest matches.
TEST(ClassRecoverySnapshotStore, RecoversRenamedPublishAndCommitsItsQuotaRow) {
    telemetry::SpanCaptureScope spans;
    ScopedSnapshotStoreDirectory directory{"recover-renamed-publish"};
    std::filesystem::create_directories(directory.path());
    SemanticSnapshotQuotaLedger ledger{directory.path()};
    ASSERT_TRUE(ledger.initialize_if_needed());

    const std::string committed_snapshot{"renamed before crash"};
    const auto locator = fixture_snapshot_locator(committed_snapshot);
    const auto staging_name = ".pending-" + locator;
    ASSERT_TRUE(ledger.reserve_publish(locator, committed_snapshot.size(), 4096U, staging_name));
    const auto generation_directory = directory.path() / locator;
    std::filesystem::create_directories(generation_directory);
    ASSERT_TRUE(write_fixture_file(generation_directory / "snapshot.psm", committed_snapshot));

    FileSemanticSnapshotStore store{directory.path()};
    const auto loaded = store.load_snapshot(locator);
    ASSERT_TRUE(loaded) << loaded.error().message;
    EXPECT_EQ(*loaded, committed_snapshot);
    auto indexed = ledger.find_generation(locator);
    ASSERT_TRUE(indexed);
    ASSERT_TRUE(*indexed);
    EXPECT_EQ((**indexed).state, SnapshotQuotaGenerationState::committed);
    const auto accounted_bytes = ledger.total_bytes();
    ASSERT_TRUE(accounted_bytes);
    EXPECT_EQ(*accounted_bytes, committed_snapshot.size());
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.snapshot_store.load" && span.outcome == "ok" &&
               string_span_attribute(span, "class_recovery.snapshot_store.recovery_action") ==
                   "complete_published_generation";
    })) << "A renamed generation should become a committed ledger row before load returns.";
}

/// Exercises a real SQLITE_BUSY failure at transaction COMMIT after the generation directory is already visible.
/// The returned locator stays usable, the durable journal completes on the next operation, and reserved bytes are not
/// charged a second time when recovery commits the generation.
TEST(ClassRecoverySnapshotStore, RecoversAfterQuotaCommitFailureFollowingAtomicRename) {
    telemetry::SpanCaptureScope spans;
    ScopedSnapshotStoreDirectory directory{"post-rename-quota-commit-failure"};
    constexpr SemanticSnapshotStoreLimits limits{4096U, 8192U};
    const std::string prior_snapshot{"generation committed before injected ledger failure"};
    const std::string pending_snapshot{"generation visible before its quota row commits"};
    FileSemanticSnapshotStore stable_store{directory.path(), limits};
    const auto prior_locator = stable_store.publish_snapshot(prior_snapshot);
    ASSERT_TRUE(prior_locator) << prior_locator.error().message;

    const auto pending_locator = fixture_snapshot_locator(pending_snapshot);
    const auto staging_directory = directory.path() / (".pending-" + pending_locator);
    bool reader_start_attempted{};
    ScopedSnapshotQuotaReadTransaction reader{directory.path()};
    int reader_start_result{SQLITE_MISUSE};
    FileSemanticSnapshotStore publishing_store{directory.path(), limits};
    const auto published = publishing_store.publish_snapshot_stream(
        [&](auto& output) { return output.append(pending_snapshot); }, [&] {
            std::error_code filesystem_error;
            const bool staged_payload_exists =
                std::filesystem::exists(staging_directory / "snapshot.psm", filesystem_error);
            if (!reader_start_attempted && staged_payload_exists && !filesystem_error) {
                reader_start_attempted = true;
                reader_start_result = reader.begin_and_read();
            }
            // The reader is acquired after quota reservation and payload staging. A setup failure cancels safely;
            // otherwise the real directory rename proceeds and SQLite's COMMIT is blocked by this shared lock.
            return reader_start_attempted && reader_start_result != SQLITE_OK;
        });
    ASSERT_TRUE(published) << published.error().message;
    EXPECT_EQ(*published, pending_locator);
    ASSERT_TRUE(reader_start_attempted) << "The SQLite reader must start after quota reservation and staging.";
    ASSERT_EQ(reader_start_result, SQLITE_OK);
    EXPECT_TRUE(std::filesystem::exists(directory.path() / pending_locator / "snapshot.psm"));

    SemanticSnapshotQuotaLedger ledger{directory.path()};
    const auto reserved_generation = ledger.find_generation(pending_locator);
    ASSERT_TRUE(reserved_generation) << reserved_generation.error().message;
    ASSERT_TRUE(*reserved_generation);
    EXPECT_EQ((**reserved_generation).state, SnapshotQuotaGenerationState::reserved);
    const auto pending_operation = ledger.pending_operation();
    ASSERT_TRUE(pending_operation) << pending_operation.error().message;
    ASSERT_TRUE(*pending_operation);
    EXPECT_EQ((**pending_operation).operation, SnapshotQuotaJournalEntry::Operation::publish);
    EXPECT_EQ((**pending_operation).locator, pending_locator);
    const auto reserved_total = ledger.total_bytes();
    ASSERT_TRUE(reserved_total) << reserved_total.error().message;
    EXPECT_EQ(*reserved_total, prior_snapshot.size() + pending_snapshot.size());

    ASSERT_EQ(reader.release(), SQLITE_OK)
        << "The blocking read transaction must be released before the recovery operation.";
    FileSemanticSnapshotStore recovery_store{directory.path(), limits};
    const auto recovered_snapshot = recovery_store.load_snapshot(pending_locator);
    ASSERT_TRUE(recovered_snapshot) << recovered_snapshot.error().message;
    EXPECT_EQ(*recovered_snapshot, pending_snapshot);

    const auto committed_generation = ledger.find_generation(pending_locator);
    ASSERT_TRUE(committed_generation) << committed_generation.error().message;
    ASSERT_TRUE(*committed_generation);
    EXPECT_EQ((**committed_generation).state, SnapshotQuotaGenerationState::committed);
    const auto cleared_operation = ledger.pending_operation();
    ASSERT_TRUE(cleared_operation) << cleared_operation.error().message;
    EXPECT_FALSE(*cleared_operation);

    const auto prior_reload = recovery_store.load_snapshot(*prior_locator);
    ASSERT_TRUE(prior_reload) << prior_reload.error().message;
    EXPECT_EQ(*prior_reload, prior_snapshot);
    const auto repeated_reload = recovery_store.load_snapshot(pending_locator);
    ASSERT_TRUE(repeated_reload) << repeated_reload.error().message;
    EXPECT_EQ(*repeated_reload, pending_snapshot);
    const auto final_total = ledger.total_bytes();
    ASSERT_TRUE(final_total) << final_total.error().message;
    EXPECT_EQ(*final_total, prior_snapshot.size() + pending_snapshot.size())
        << "Recovery commits the existing reservation and must not add the payload bytes again.";

    const auto captured = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.snapshot_store.publish_stream" && span.outcome == "ok" &&
               bool_span_attribute(span, "class_recovery.snapshot_store.ledger_finalization_deferred") == true;
    })) << "The successful publication span should report that SQLite finalization was deferred.";
    EXPECT_TRUE(std::ranges::any_of(captured, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.snapshot_store.load" && span.outcome == "ok" &&
               string_span_attribute(span, "class_recovery.snapshot_store.recovery_action") ==
                   "complete_published_generation";
    })) << "The recovery load should record completion of the renamed generation.";
}

/// Finishes a journaled erasure after a process already removed the generation directory but not its ledger row.
/// The idempotent recovery subtracts the payload exactly once and makes a repeated erase harmless.
TEST(ClassRecoverySnapshotStore, RecoversInterruptedEraseWithoutDoubleSubtractingQuota) {
    telemetry::SpanCaptureScope spans;
    ScopedSnapshotStoreDirectory directory{"recover-interrupted-erase"};
    FileSemanticSnapshotStore store{directory.path()};
    const std::string snapshot{"generation selected for crash-safe erase"};
    const auto locator = store.publish_snapshot(snapshot);
    ASSERT_TRUE(locator) << locator.error().message;

    SemanticSnapshotQuotaLedger ledger{directory.path()};
    ASSERT_TRUE(ledger.initialize_if_needed());
    const auto erase_intent = ledger.begin_erase(*locator);
    ASSERT_TRUE(erase_intent);
    ASSERT_TRUE(*erase_intent);
    EXPECT_EQ(**erase_intent, snapshot.size());
    std::error_code filesystem_error;
    std::filesystem::remove_all(directory.path() / *locator, filesystem_error);
    ASSERT_FALSE(filesystem_error);

    ASSERT_TRUE(store.erase_snapshot(*locator));
    auto accounted_bytes = ledger.total_bytes();
    ASSERT_TRUE(accounted_bytes);
    EXPECT_EQ(*accounted_bytes, 0U);
    auto absent_generation = ledger.find_generation(*locator);
    ASSERT_TRUE(absent_generation);
    EXPECT_FALSE(*absent_generation);
    EXPECT_TRUE(store.erase_snapshot(*locator));
    accounted_bytes = ledger.total_bytes();
    ASSERT_TRUE(accounted_bytes);
    EXPECT_EQ(*accounted_bytes, 0U);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.snapshot_store.erase" && span.outcome == "ok" &&
               string_span_attribute(span, "class_recovery.snapshot_store.recovery_action") ==
                   "complete_generation_erasure";
    })) << "Recovery must release bytes once even when directory unlink already happened before the crash.";
}

/// Finishes a journaled erasure when a process exited before it began removing the generation directory.
/// The recovery path must remove the still-present directory and release the committed payload count once.
TEST(ClassRecoverySnapshotStore, RecoversInterruptedEraseBeforeDirectoryRemoval) {
    telemetry::SpanCaptureScope spans;
    ScopedSnapshotStoreDirectory directory{"recover-erase-before-unlink"};
    FileSemanticSnapshotStore store{directory.path()};
    const std::string snapshot{"generation left behind before unlink"};
    const auto locator = store.publish_snapshot(snapshot);
    ASSERT_TRUE(locator) << locator.error().message;

    SemanticSnapshotQuotaLedger ledger{directory.path()};
    ASSERT_TRUE(ledger.initialize_if_needed());
    const auto erase_intent = ledger.begin_erase(*locator);
    ASSERT_TRUE(erase_intent);
    ASSERT_TRUE(*erase_intent);
    EXPECT_TRUE(std::filesystem::exists(directory.path() / *locator));
    auto accounted_bytes = ledger.total_bytes();
    ASSERT_TRUE(accounted_bytes);
    EXPECT_EQ(*accounted_bytes, snapshot.size());

    ASSERT_TRUE(store.erase_snapshot(*locator));
    EXPECT_FALSE(std::filesystem::exists(directory.path() / *locator));
    accounted_bytes = ledger.total_bytes();
    ASSERT_TRUE(accounted_bytes);
    EXPECT_EQ(*accounted_bytes, 0U);
    auto absent_generation = ledger.find_generation(*locator);
    ASSERT_TRUE(absent_generation);
    EXPECT_FALSE(*absent_generation);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.snapshot_store.erase" && span.outcome == "ok" &&
               string_span_attribute(span, "class_recovery.snapshot_store.recovery_action") ==
                   "complete_generation_erasure";
    })) << "An interrupted erasure must remove the generation before returning successfully.";
}

/// Cancels after the new snapshot file is fully staged but before directory rename makes its locator visible.
/// The cancellation probe observes the staging path, and the test then proves that cleanup removed it while the prior
/// committed generation remains reloadable and the cancelled content locator is unavailable.
TEST(ClassRecoverySnapshotStore, CancellationBeforeAtomicPublishDiscardsStagingAndKeepsPriorGeneration) {
    telemetry::SpanCaptureScope spans;
    ScopedSnapshotStoreDirectory directory{"cancel-before-rename"};
    FileSemanticSnapshotStore store{directory.path()};
    const std::string prior_snapshot{"previous immutable generation"};
    const std::string cancelled_snapshot{"generation cancelled after staging"};
    const auto prior_locator = store.publish_snapshot(prior_snapshot);
    ASSERT_TRUE(prior_locator) << prior_locator.error().message;
    bool saw_staged_payload{};
    const auto cancellation_probe = [&] {
        std::error_code filesystem_error;
        std::filesystem::recursive_directory_iterator entry{directory.path(), filesystem_error};
        const std::filesystem::recursive_directory_iterator end;
        while (!filesystem_error && entry != end) {
            if (entry->path().parent_path().filename().string().starts_with(".pending-") &&
                entry->path().filename() == "snapshot.psm") {
                saw_staged_payload = true;
                return true;
            }
            entry.increment(filesystem_error);
        }
        return false;
    };

    const auto cancelled = store.publish_snapshot(cancelled_snapshot, cancellation_probe);
    ASSERT_FALSE(cancelled);
    EXPECT_EQ(cancelled.error().code, DiagnosticCode::cancelled);
    EXPECT_TRUE(saw_staged_payload)
        << "The test must cancel at the publication boundary after the complete temporary snapshot was written.";
    EXPECT_FALSE(std::filesystem::exists(
        directory.path() / ("psm-snapshot-sha256-v1-" + recode::core::sha256_digest_hex(cancelled_snapshot))));
    const auto cancelled_reload = store.load_snapshot(
        "psm-snapshot-sha256-v1-" + recode::core::sha256_digest_hex(cancelled_snapshot));
    ASSERT_FALSE(cancelled_reload);
    EXPECT_EQ(cancelled_reload.error().code, DiagnosticCode::resource_unavailable);
    const auto prior_reload = store.load_snapshot(*prior_locator);
    ASSERT_TRUE(prior_reload) << prior_reload.error().message;
    EXPECT_EQ(*prior_reload, prior_snapshot);
    EXPECT_FALSE(std::ranges::any_of(std::filesystem::directory_iterator{directory.path()},
                                     [](const std::filesystem::directory_entry& entry) {
                                         return entry.path().filename().string().starts_with(".pending-");
                                     })) << "Cancellation must remove the staging directory before returning.";

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "class_recovery.snapshot_store.publish" || span.outcome != "error")
            return false;
        const auto cancelled_stage = std::ranges::find_if(span.attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.snapshot_store.cancelled_stage";
        });
        const auto staging_discarded = std::ranges::find_if(span.attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.snapshot_store.staging_discarded";
        });
        return cancelled_stage != span.attributes.end() &&
               std::get_if<std::string>(&cancelled_stage->value) &&
               *std::get_if<std::string>(&cancelled_stage->value) == "cancelled_before_atomic_publish" &&
               staging_discarded != span.attributes.end() && std::get_if<bool>(&staging_discarded->value) &&
               *std::get_if<bool>(&staging_discarded->value);
    })) << "The trace should identify the exact cancellation boundary and staging cleanup outcome.";
}

/// Checks independent per-record and repository bounds before any generation becomes visible.
/// Invalid configuration and empty input are caller errors; valid requests rejected by the byte cap are resource limits.
TEST(ClassRecoverySnapshotStore, EnforcesRecordLimitsAndRejectsInvalidConfiguration) {
    ScopedSnapshotStoreDirectory directory{"record-budget"};
    FileSemanticSnapshotStore small_store{directory.path(), SemanticSnapshotStoreLimits{8U, 32U}};
    const auto oversized = small_store.publish_snapshot("123456789");
    ASSERT_FALSE(oversized);
    EXPECT_EQ(oversized.error().code, DiagnosticCode::resource_unavailable);
    const auto empty = small_store.publish_snapshot("");
    ASSERT_FALSE(empty);
    EXPECT_EQ(empty.error().code, DiagnosticCode::invalid_argument);

    FileSemanticSnapshotStore invalid_store{
        directory.path(), SemanticSnapshotStoreLimits{256U * 1024U * 1024U + 1U, 1024U}};
    const auto invalid_limits = invalid_store.publish_snapshot("small");
    ASSERT_FALSE(invalid_limits);
    EXPECT_EQ(invalid_limits.error().code, DiagnosticCode::invalid_argument);
}

/// Proves the runtime can keyset-scan snapshot metadata without reading encoded snapshot payloads.
TEST(ClassRecoverySnapshotStore, SnapshotGenerationPagesAreOrderedAndBounded) {
    ScopedSnapshotStoreDirectory directory{"generation-page"};
    FileSemanticSnapshotStore store{directory.path()};
    const auto empty_probe = store.has_indexed_snapshots_without_migration();
    ASSERT_TRUE(empty_probe) << (empty_probe ? "" : empty_probe.error().message);
    EXPECT_FALSE(*empty_probe);
    const auto first = store.publish_snapshot("first snapshot payload");
    const auto second = store.publish_snapshot("second snapshot payload");
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    ASSERT_TRUE(second) << (second ? "" : second.error().message);
    ASSERT_NE(*first, *second);
    const auto populated_probe = store.has_indexed_snapshots_without_migration();
    ASSERT_TRUE(populated_probe) << (populated_probe ? "" : populated_probe.error().message);
    EXPECT_TRUE(*populated_probe);

    const auto first_page = store.snapshot_generation_page({}, 1U);
    ASSERT_TRUE(first_page) << (first_page ? "" : first_page.error().message);
    ASSERT_EQ(first_page->entries.size(), 1U);
    EXPECT_TRUE(first_page->has_more);
    EXPECT_EQ(first_page->entries.front().second.state, SnapshotQuotaGenerationState::committed);
    const auto next_page = store.snapshot_generation_page(first_page->entries.front().first, 1U);
    ASSERT_TRUE(next_page) << (next_page ? "" : next_page.error().message);
    ASSERT_EQ(next_page->entries.size(), 1U);
    EXPECT_FALSE(next_page->has_more);
    EXPECT_GT(next_page->entries.front().first, first_page->entries.front().first);
    const auto finished = store.snapshot_generation_page(next_page->entries.front().first, 1U);
    ASSERT_TRUE(finished) << (finished ? "" : finished.error().message);
    EXPECT_TRUE(finished->entries.empty());
    EXPECT_FALSE(finished->has_more);
}

/// Proves concurrent same-byte callers converge on one immutable locator and a single readable generation.
/// The repository lock protects quota measurement and prevents readers from racing publication within one process.
TEST(ClassRecoverySnapshotStore, ConcurrentIdenticalPublicationsConverge) {
    telemetry::SpanCaptureScope spans;
    ScopedSnapshotStoreDirectory directory{"concurrent"};
    FileSemanticSnapshotStore store{directory.path()};
    const std::string encoded_snapshot{"{\"schema\":45,\"payload\":\"shared\"}"};
    std::vector<std::future<recode::core::Result<std::string>>> writers;
    for (std::size_t writer = 0U; writer < 4U; ++writer) {
        writers.push_back(std::async(std::launch::async, [&store, &encoded_snapshot] {
            return store.publish_snapshot(encoded_snapshot);
        }));
    }

    std::optional<std::string> common_locator;
    for (auto& writer : writers) {
        const auto published = writer.get();
        ASSERT_TRUE(published) << published.error().message;
        if (!common_locator)
            common_locator = *published;
        EXPECT_EQ(*published, *common_locator);
    }
    const auto reloaded = store.load_snapshot(*common_locator);
    ASSERT_TRUE(reloaded) << reloaded.error().message;
    EXPECT_EQ(*reloaded, encoded_snapshot);
    const auto sequential_reuse = store.publish_snapshot(encoded_snapshot);
    ASSERT_TRUE(sequential_reuse) << sequential_reuse.error().message;
    EXPECT_EQ(*sequential_reuse, *common_locator);

    const auto captured_spans = spans.spans();
    const auto published_span = std::ranges::find_if(captured_spans, [](const auto& span) {
        return span.name == "class_recovery.snapshot_store.publish" && span.outcome == "ok";
    });
    ASSERT_NE(published_span, captured_spans.end());
    const auto lock_backend = string_span_attribute(
        *published_span, "class_recovery.snapshot_store.repository_lock_backend");
    ASSERT_TRUE(lock_backend);
#if defined(_WIN32)
    EXPECT_EQ(*lock_backend, "windows_lockfileex");
#else
    EXPECT_EQ(*lock_backend, "posix_flock");
#endif
}

#if defined(_WIN32)
/// Runs the filtered child-process half of the cross-process quota test.
/// @post Writes a start marker, pauses the first process after lock acquisition, and records whether each publication
///       committed or was rejected by the shared aggregate byte limit.
TEST(ClassRecoverySnapshotStore, ProcessQuotaWorker) {
    constexpr std::wstring_view root_key{L"RECODE_PSM_SNAPSHOT_WORKER_ROOT"};
    constexpr std::wstring_view role_key{L"RECODE_PSM_SNAPSHOT_WORKER_ROLE"};
    constexpr std::wstring_view gate_key{L"RECODE_PSM_SNAPSHOT_WORKER_GATE"};
    constexpr std::wstring_view release_key{L"RECODE_PSM_SNAPSHOT_WORKER_RELEASE"};
    const auto root = worker_environment_value(root_key);
    const auto role = worker_environment_value(role_key);
    const auto gate = worker_environment_value(gate_key);
    const auto release = worker_environment_value(release_key);
    if (!root || !role || !gate || !release)
        GTEST_SKIP() << "This filtered case is only active in the parent-controlled process test.";
    ASSERT_TRUE(*role == L"first" || *role == L"second");

    const auto gate_directory = std::filesystem::path{*gate};
    const auto role_name = *role == L"first" ? std::string{"first"} : std::string{"second"};
    ASSERT_TRUE(write_worker_marker(gate_directory / (role_name + ".started")));

    constexpr std::size_t payload_size = 64U * 1024U;
    const std::string payload(payload_size, *role == L"first" ? 'A' : 'B');
    FileSemanticSnapshotStore store{std::filesystem::path{*root},
                                    SemanticSnapshotStoreLimits{payload_size, payload_size}};
    std::size_t cancellation_probe_calls{};
    bool gate_timed_out{};
    const auto cancellation_probe = [&] {
        ++cancellation_probe_calls;
        if (cancellation_probe_calls == 2U) {
            if (*role == L"first") {
                if (!write_worker_marker(gate_directory / "first.locked"))
                    return true;
                const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{10};
                const auto release_path = std::filesystem::path{*release};
                while (std::chrono::steady_clock::now() < deadline) {
                    std::error_code filesystem_error;
                    if (std::filesystem::exists(release_path, filesystem_error) && !filesystem_error)
                        return false;
                    std::this_thread::sleep_for(std::chrono::milliseconds{5});
                }
                gate_timed_out = true;
                return true;
            }
            if (!write_worker_marker(gate_directory / "second.waiting"))
                return true;
        }
        return false;
    };

    const auto published = store.publish_snapshot(payload, cancellation_probe);
    EXPECT_FALSE(gate_timed_out) << "The parent process should release the first writer's deterministic lock gate.";
    std::string outcome{"unexpected"};
    if (published)
        outcome = "published";
    else if (published.error().code == DiagnosticCode::resource_unavailable)
        outcome = "quota";
    {
        std::ofstream status{gate_directory / (role_name + ".result"),
                             std::ios::binary | std::ios::out | std::ios::trunc};
        ASSERT_TRUE(status);
        status << outcome;
        status.close();
        ASSERT_TRUE(status);
    }
    EXPECT_NE(outcome, "unexpected") << "The worker must either publish or observe the aggregate quota limit.";
}

/// Forces two distinct processes to contend at the quota boundary and proves one shared store budget is enforced.
/// The first process pauses after acquiring the native repository lock but before measuring bytes. The second process
/// signals that it has reached the lock wait and must remain blocked until the first commits, after which its 64 KiB
/// publication is rejected.
TEST(ClassRecoverySnapshotStore, ConcurrentProcessesRespectAggregateQuota) {
    ScopedSnapshotStoreDirectory repository{"cross-process-quota"};
    ScopedSnapshotStoreDirectory gates{"cross-process-quota-gates"};
    std::filesystem::create_directories(gates.path());

    constexpr std::wstring_view root_key{L"RECODE_PSM_SNAPSHOT_WORKER_ROOT"};
    constexpr std::wstring_view role_key{L"RECODE_PSM_SNAPSHOT_WORKER_ROLE"};
    constexpr std::wstring_view gate_key{L"RECODE_PSM_SNAPSHOT_WORKER_GATE"};
    constexpr std::wstring_view release_key{L"RECODE_PSM_SNAPSHOT_WORKER_RELEASE"};
    const std::array<std::wstring_view, 4U> worker_keys{root_key, role_key, gate_key, release_key};
    ScopedWorkerCleanup clear_worker_environment{[&] {
        for (const auto key : worker_keys) {
            const std::wstring owned_key{key};
            SetEnvironmentVariableW(owned_key.c_str(), nullptr);
        }
    }};
    const auto set_environment = [](std::wstring_view key, const std::filesystem::path& value) {
        const std::wstring owned_key{key};
        const auto owned_value = value.native();
        return SetEnvironmentVariableW(owned_key.c_str(), owned_value.c_str()) != 0;
    };
    ASSERT_TRUE(set_environment(root_key, repository.path()));
    ASSERT_TRUE(set_environment(gate_key, gates.path()));
    ASSERT_TRUE(set_environment(release_key, gates.path() / "release-first"));
    ASSERT_TRUE(SetEnvironmentVariableW(std::wstring{role_key}.c_str(), L"first"));

    auto first_process = launch_snapshot_store_worker();
    ASSERT_TRUE(first_process) << "The test must start its first isolated process.";
    ScopedWorkerCleanup release_and_close_first{[&] {
        static_cast<void>(write_worker_marker(gates.path() / "release-first"));
        if (WaitForSingleObject(first_process->hProcess, 10000U) == WAIT_TIMEOUT)
            TerminateProcess(first_process->hProcess, 1U);
        CloseHandle(first_process->hThread);
        CloseHandle(first_process->hProcess);
    }};
    ASSERT_TRUE(wait_for_worker_marker(gates.path() / "first.started", std::chrono::seconds{5}));
    ASSERT_TRUE(wait_for_worker_marker(gates.path() / "first.locked", std::chrono::seconds{5}));

    ASSERT_TRUE(SetEnvironmentVariableW(std::wstring{role_key}.c_str(), L"second"));
    auto second_process = launch_snapshot_store_worker();
    ASSERT_TRUE(second_process) << "The test must start its second isolated process.";
    ScopedWorkerCleanup close_second{[&] {
        static_cast<void>(write_worker_marker(gates.path() / "release-first"));
        if (WaitForSingleObject(second_process->hProcess, 10000U) == WAIT_TIMEOUT)
            TerminateProcess(second_process->hProcess, 1U);
        CloseHandle(second_process->hThread);
        CloseHandle(second_process->hProcess);
    }};
    ASSERT_TRUE(wait_for_worker_marker(gates.path() / "second.started", std::chrono::seconds{5}));
    ASSERT_TRUE(wait_for_worker_marker(gates.path() / "second.waiting", std::chrono::seconds{5}));

    const DWORD second_while_first_holds_lock = WaitForSingleObject(second_process->hProcess, 500U);
    EXPECT_EQ(second_while_first_holds_lock, WAIT_TIMEOUT)
        << "A second process must not finish its quota decision while the first owns the repository lock.";
    EXPECT_FALSE(std::filesystem::exists(gates.path() / "second.result"))
        << "The second writer must not publish or finish quota rejection before the first leaves its critical section.";

    ASSERT_TRUE(write_worker_marker(gates.path() / "release-first"));
    EXPECT_EQ(WaitForSingleObject(first_process->hProcess, 10000U), WAIT_OBJECT_0);
    EXPECT_EQ(WaitForSingleObject(second_process->hProcess, 10000U), WAIT_OBJECT_0);
    DWORD first_exit_code{1U};
    DWORD second_exit_code{1U};
    EXPECT_TRUE(GetExitCodeProcess(first_process->hProcess, &first_exit_code));
    EXPECT_TRUE(GetExitCodeProcess(second_process->hProcess, &second_exit_code));
    EXPECT_EQ(first_exit_code, 0U);
    EXPECT_EQ(second_exit_code, 0U);
    EXPECT_EQ(read_worker_result(gates.path() / "first.result"), "published");
    EXPECT_EQ(read_worker_result(gates.path() / "second.result"), "quota");

    FileSemanticSnapshotStore observer{repository.path(), SemanticSnapshotStoreLimits{64U * 1024U, 64U * 1024U}};
    std::size_t visible_generations{};
    for (const auto& entry : std::filesystem::directory_iterator{repository.path()}) {
        if (entry.is_directory() && entry.path().filename().string().starts_with("psm-snapshot-sha256-v1-"))
            ++visible_generations;
    }
    EXPECT_EQ(visible_generations, 1U);
    const auto second_payload_result = observer.publish_snapshot(std::string(64U * 1024U, 'B'));
    ASSERT_FALSE(second_payload_result);
    EXPECT_EQ(second_payload_result.error().code, DiagnosticCode::resource_unavailable);
}
#endif

} // namespace recode::services::class_recovery::snapshot_store_tests
