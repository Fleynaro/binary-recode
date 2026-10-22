// Module purpose: This suite verifies immutable, content-addressed PSM snapshot persistence independently of graph
// construction. It covers atomic generation reuse, byte and repository budgets, reload integrity, safe locators,
// concurrent publication, and storage telemetry without retaining or rebuilding any Global DFG graph bodies.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.snapshot_store_tests;

import std;
import recode.core.contracts.class_recovery;
import recode.core.diagnostics;
import recode.core.hypothesis;
import recode.runtime.telemetry;
import recode.service.class_recovery.snapshot_store;

namespace recode::services::class_recovery::snapshot_store_tests {

using recode::core::DiagnosticCode;
using recode::core::contracts::SemanticSnapshotStoreLimits;
namespace telemetry = recode::runtime::telemetry;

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
        "psm-snapshot-sha256-v1-" + recode::core::hypothesis_digest_hex(second_snapshot));
    ASSERT_FALSE(absent_new_generation);
    EXPECT_EQ(absent_new_generation.error().code, DiagnosticCode::resource_unavailable);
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

/// Stops a large repository quota scan at its first bounded polling point rather than waiting for enumeration to end.
/// Seeded zero-byte files exercise scan cancellation without consuming the test repository's configured byte budget.
TEST(ClassRecoverySnapshotStore, CancelsDuringRepositoryBudgetMeasurement) {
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
                          *std::get_if<std::string>(&field.value) == "cancelled_during_repository_measurement";
               });
    })) << "The trace should identify cancellation during aggregate quota enumeration.";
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
        directory.path() / ("psm-snapshot-sha256-v1-" + recode::core::hypothesis_digest_hex(cancelled_snapshot))));
    const auto cancelled_reload = store.load_snapshot(
        "psm-snapshot-sha256-v1-" + recode::core::hypothesis_digest_hex(cancelled_snapshot));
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

/// Proves concurrent same-byte callers converge on one immutable locator and a single readable generation.
/// The store's publication lock protects quota measurement and prevents an in-process reader from seeing staging data.
TEST(ClassRecoverySnapshotStore, ConcurrentIdenticalPublicationsConverge) {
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
}

} // namespace recode::services::class_recovery::snapshot_store_tests
