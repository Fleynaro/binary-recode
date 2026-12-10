// Module purpose: This module stores encoded Program Semantic Model generations independently of resident Global DFG
// graph bodies. It gives each exact byte sequence a stable SHA-256 locator, bounds record and repository growth, and
// publishes complete immutable generation directories through one same-filesystem rename boundary.
module;

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

export module recode.service.class_recovery.snapshot_store;

import std;
import recode.core.contracts.class_recovery;
import recode.core.diagnostics;
import recode.core.digest;
import recode.observability.telemetry;
import recode.service.class_recovery.snapshot_quota_ledger;

export namespace recode::services::class_recovery {

namespace telemetry = recode::observability::telemetry;

/// Adapts one store-owned seekable file to the append-and-header-patch snapshot codec contract.
class FileSemanticSnapshotOutput final : public recode::core::contracts::ISemanticSnapshotOutput {
public:
    /// Opens one bounded unpublished artifact for sequential codec writes.
    /// @param path Store-owned scratch path protected by the repository publication lock.
    /// @param maximum_bytes Maximum allowed artifact size for this output transaction.
    FileSemanticSnapshotOutput(const std::filesystem::path& path, std::uint64_t maximum_bytes)
        : file_(path, std::ios::binary | std::ios::in | std::ios::out | std::ios::trunc),
          maximum_bytes_(maximum_bytes) {}

#if defined(RECODE_CLASS_RECOVERY_TESTING)
    /// Adds deterministic flush/close failures to an otherwise real scratch-file stream in focused tests.
    /// @param path Store-owned scratch path protected by the repository publication lock.
    /// @param maximum_bytes Maximum allowed artifact size for this output transaction.
    /// @param fail_flush True to report ENOSPC at the flush boundary after bytes have been written.
    /// @param fail_close True to report ENOSPC after the native close operation succeeds.
    FileSemanticSnapshotOutput(const std::filesystem::path& path, std::uint64_t maximum_bytes,
                               bool fail_flush, bool fail_close)
        : FileSemanticSnapshotOutput(path, maximum_bytes) {
        fail_flush_for_test_ = fail_flush;
        fail_close_for_test_ = fail_close;
    }
#endif

    /// Reports whether the file handle was opened successfully.
    /// @return True while the scratch artifact is writable.
    [[nodiscard]] bool is_open() const noexcept { return file_.is_open(); }

    /// Flushes and closes the complete encoded artifact before it is hashed or moved to a generation directory.
    /// @return Success when the complete file content reached the operating-system file stream.
    /// @errors Returns resource_unavailable when flush or close fails.
    [[nodiscard]] recode::core::Result<void> finish() {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        file_.flush();
#if defined(RECODE_CLASS_RECOVERY_TESTING)
        if (fail_flush_for_test_)
            file_.setstate(std::ios::badbit);
#endif
        if (!file_)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic snapshot scratch file could not be flushed"));
        file_.close();
        finish_failed_on_close_ = file_.fail();
#if defined(RECODE_CLASS_RECOVERY_TESTING)
        if (fail_close_for_test_) {
            file_.setstate(std::ios::failbit);
            finish_failed_on_close_ = true;
        }
#endif
        if (finish_failed_on_close_)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic snapshot scratch file could not be closed cleanly"));
        return {};
    }

    /// Distinguishes a native or injected close error from a flush error for precise operation-stage telemetry.
    [[nodiscard]] bool finish_failed_on_close() const noexcept { return finish_failed_on_close_; }

    /// Appends exact encoded bytes while enforcing the per-snapshot disk bound.
    /// @param bytes Next canonical byte range emitted by the codec.
    /// @return Success after the complete range has been written.
    /// @errors Returns resource_unavailable for a size-limit or I/O failure.
    [[nodiscard]] recode::core::Result<void> append(std::string_view bytes) override {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        if (!file_.is_open())
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic snapshot output file is not open"));
        if (bytes.size() > maximum_bytes_ - std::min(maximum_bytes_, bytes_written_))
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic snapshot exceeds the configured per-generation byte limit"));
        if (bytes.empty())
            return {};
        file_.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        if (!file_)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic snapshot scratch file rejected an output chunk"));
        bytes_written_ += static_cast<std::uint64_t>(bytes.size());
        return {};
    }

    /// Patches previously emitted header bytes without changing the output high-water mark.
    /// @param offset Zero-based byte position of the first fixed-header byte to replace.
    /// @param bytes Replacement bytes, which must stay inside the emitted artifact.
    /// @return Success after the exact range is overwritten and the write position restored.
    /// @errors Returns invalid_argument for an out-of-range patch and resource_unavailable for seek/write failures.
    [[nodiscard]] recode::core::Result<void> patch(std::uint64_t offset,
                                                   std::string_view bytes) override {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        if (!file_.is_open())
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic snapshot output file is not open"));
        if (offset > bytes_written_ || bytes.size() > bytes_written_ - offset)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic snapshot header patch exceeds emitted bytes"));
        if (bytes.empty())
            return {};
        file_.flush();
        if (!file_)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic snapshot output could not flush before a header patch"));
        file_.clear();
        file_.seekp(static_cast<std::streamoff>(offset), std::ios::beg);
        if (!file_)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic snapshot output could not seek to its reserved header"));
        file_.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        if (!file_)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic snapshot output could not patch its reserved header"));
        file_.clear();
        file_.seekp(static_cast<std::streamoff>(bytes_written_), std::ios::beg);
        if (!file_)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic snapshot output could not restore its append position"));
        return {};
    }

    /// Returns the exact sequential output length, unaffected by header rewrites.
    /// @return Number of bytes appended to the artifact.
    [[nodiscard]] std::uint64_t bytes_written() const noexcept override { return bytes_written_; }

private:
    /// Binary scratch file that becomes the immutable generation payload after reservation.
    std::fstream file_;
    /// Hard size limit enforced before every append.
    std::uint64_t maximum_bytes_{};
    /// Append-only high-water mark used by the codec and quota ledger.
    std::uint64_t bytes_written_{};
    /// Identifies whether the last finish failure came from close rather than flush.
    bool finish_failed_on_close_{};
#if defined(RECODE_CLASS_RECOVERY_TESTING)
    /// Test-only error switches; neither state nor constructor exists in production builds.
    bool fail_flush_for_test_{};
    bool fail_close_for_test_{};
#endif
};

/// Removes one scratch artifact at scope exit so producer errors cannot leave a partial snapshot behind.
class ScopedSnapshotScratchFile final {
public:
    /// Associates cleanup with the fixed repository scratch path for one serialized writer.
    /// @param path Exact file owned by the active store operation.
    explicit ScopedSnapshotScratchFile(std::filesystem::path path) : path_(std::move(path)) {}

    /// Best-effort removal is the final safety net after explicit success/error handling.
    ~ScopedSnapshotScratchFile() {
        std::error_code filesystem_error;
        std::filesystem::remove(path_, filesystem_error);
        if (filesystem_error)
            telemetry::log(telemetry::Severity::warning, "class_recovery",
                           "Semantic snapshot scratch cleanup failed",
                           std::array{telemetry::Field{"cleanup_failed", true}});
    }

    /// Removes a stale artifact left by a prior process before quota initialization scans the repository.
    /// @param path Reserved scratch file path under the dedicated snapshot repository root.
    /// @return Success when absent or removed.
    /// @errors Returns invalid_argument if the reserved path is not a regular file and resource_unavailable on I/O.
    [[nodiscard]] static recode::core::Result<void> remove_stale(const std::filesystem::path& path) {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        std::error_code filesystem_error;
        const auto status = std::filesystem::symlink_status(path, filesystem_error);
        if (filesystem_error == std::errc::no_such_file_or_directory)
            return {};
        if (filesystem_error)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Prior semantic snapshot scratch state could not be inspected"));
        if (!std::filesystem::exists(status))
            return {};
        if (!std::filesystem::is_regular_file(status))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Reserved semantic snapshot scratch path is not a regular file"));
        if (!std::filesystem::remove(path, filesystem_error) || filesystem_error)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Prior semantic snapshot scratch state could not be removed"));
        return {};
    }

private:
    /// One repository-local scratch path, serialized by the cross-process publication lock.
    std::filesystem::path path_;
};

/// Persists immutable encoded PSM snapshots under content-addressed generation directories.
/// The codec remains authoritative for semantic schema validation; this class enforces byte limits, stable artifact
/// identity, atomic visibility, bounded disk usage, and corruption detection without retaining graph bodies.
class FileSemanticSnapshotStore final : public recode::core::contracts::ISemanticSnapshotStore {
public:
#if defined(RECODE_CLASS_RECOVERY_TESTING)
    /// Test-only callback for child-process termination at the rename-to-ledger crash boundary.
    using TestAfterAtomicPublishHook = std::function<void()>;

    /// Selects one deterministic ENOSPC failure for exercising publication rollback in storage tests.
    enum class TestFaultPoint : std::uint8_t {
        none,
        stream_scratch_flush,
        stream_scratch_close,
        staging_directory_creation,
        stream_scratch_promotion,
        generation_publication,
    };
#endif

    /// Creates a filesystem-backed snapshot repository rooted at the caller-selected directory.
    /// @param root_directory Dedicated repository directory that the caller owns and may retain independently of PSMs.
    /// @param limits Maximum encoded record and aggregate committed/staging bytes; both limits must be nonzero.
    /// @pre The root must be writable for publication; operations sharing this root are coordinated across processes.
    /// @post No directory is created until the first successful publication attempt.
    explicit FileSemanticSnapshotStore(std::filesystem::path root_directory,
                                       recode::core::contracts::SemanticSnapshotStoreLimits limits = {})
        : root_directory_(std::move(root_directory)), limits_(limits), quota_ledger_(root_directory_) {}

#if defined(RECODE_CLASS_RECOVERY_TESTING)
    /// Creates a store whose selected publication boundary deterministically reports ENOSPC.
    /// @param root_directory Dedicated test repository owned by the caller.
    /// @param limits Per-generation and aggregate payload limits.
    /// @param test_fault_point One storage boundary at which to inject an ENOSPC result.
    FileSemanticSnapshotStore(std::filesystem::path root_directory,
                              recode::core::contracts::SemanticSnapshotStoreLimits limits,
                              TestFaultPoint test_fault_point)
        : root_directory_(std::move(root_directory)), limits_(limits), quota_ledger_(root_directory_),
          test_fault_point_(test_fault_point) {}

    /// Creates a store that calls a test hook after a real immutable-generation rename.
    /// @param root_directory Dedicated test repository owned by the caller.
    /// @param limits Per-generation and aggregate payload limits.
    /// @param after_atomic_publish_hook Called after the final directory rename and before quota-ledger commit;
    ///                                  crash tests must terminate the child process from this callback.
    FileSemanticSnapshotStore(std::filesystem::path root_directory,
                              recode::core::contracts::SemanticSnapshotStoreLimits limits,
                              TestAfterAtomicPublishHook after_atomic_publish_hook)
        : root_directory_(std::move(root_directory)), limits_(limits), quota_ledger_(root_directory_),
          test_after_atomic_publish_hook_(std::move(after_atomic_publish_hook)) {}
#endif

    /// Writes a bounded snapshot into a staging directory and atomically publishes its immutable locator directory.
    /// @param encoded_snapshot Versioned diagnostic JSON or compact CBOR table bytes returned by IClassRecoveryService.
    /// @param is_cancelled Optional nonblocking probe checked before mutation, during first-use quota migration, and before
    ///                     rename; it must not reenter this store because publication owns the repository lock.
    /// @return Stable `psm-snapshot-sha256-v1-...` locator for this exact encoded byte sequence.
    /// @errors Returns invalid_argument for empty bytes, invalid limits, or a throwing cancellation probe; cancelled
    ///         for requested cancellation, resource_unavailable for size/disk/I/O failures, and conflict if a
    ///         SHA-256 locator already contains different bytes.
    /// @sideeffects Creates at most one immutable generation directory; failure or cancellation removes its staging tree.
    [[nodiscard]] recode::core::Result<std::string> publish_snapshot(
        std::string_view encoded_snapshot, const std::function<bool()>& is_cancelled = {}) override {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        telemetry::Span span{"class_recovery.snapshot_store.publish", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        span.attribute("class_recovery.snapshot_store.snapshot_bytes", byte_attribute(encoded_snapshot.size()));
        span.attribute("class_recovery.snapshot_store.limits_valid", limits_are_valid());
        span.attribute("class_recovery.snapshot_store.cancellation_probe_present", static_cast<bool>(is_cancelled));
        std::uint64_t cancellation_probe_calls{};
        const std::function<recode::core::Result<bool>()> cancellation_probe = [&]() {
            if (cancellation_probe_calls != std::numeric_limits<std::uint64_t>::max())
                ++cancellation_probe_calls;
            return query_cancellation(is_cancelled);
        };
        const auto check_cancellation = [&](std::string_view stage) -> recode::core::Result<void> {
            auto requested = cancellation_probe();
            if (!requested) {
                span.fail(requested.error(), stage);
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                          requested.error());
                return std::unexpected(requested.error());
            }
            if (!*requested)
                return {};
            auto error = Error::make(DiagnosticCode::cancelled,
                                     "Semantic snapshot publication was cancelled before generation commit");
            span.attribute("class_recovery.snapshot_store.cancelled_stage", stage);
            span.fail(error, stage);
            telemetry::log_diagnostic(telemetry::Severity::info, "class_recovery", "snapshot_store_publish", error);
            return std::unexpected(std::move(error));
        };
        if (!limits_are_valid()) {
            auto error = Error::make(DiagnosticCode::invalid_argument,
                                     "Semantic snapshot-store limits are invalid",
                                     "Choose a nonzero per-snapshot limit no larger than the codec limit and a nonzero repository limit.");
            span.fail(error, "invalid_limits");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                      error);
            return std::unexpected(std::move(error));
        }
        if (encoded_snapshot.empty()) {
            auto error = Error::make(DiagnosticCode::invalid_argument,
                                     "An empty semantic snapshot cannot be published");
            span.fail(error, "empty_snapshot");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                      error);
            return std::unexpected(std::move(error));
        }
        if (encoded_snapshot.size() > limits_.maximum_snapshot_bytes) {
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Semantic snapshot exceeds the configured per-generation byte limit",
                                     "Raise the store's per-snapshot limit or rebuild a smaller semantic generation.");
            span.fail(error, "snapshot_budget_exceeded");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                      error);
            return std::unexpected(std::move(error));
        }

        // Cancellation before acquiring the repository lock avoids creating a root or temporary artifact for work
        // that the owning operation has already abandoned.
        auto initial_cancellation = check_cancellation("cancelled_before_staging");
        if (!initial_cancellation) {
            span.attribute("class_recovery.snapshot_store.cancellation_probe_calls",
                           byte_attribute(cancellation_probe_calls));
            return std::unexpected(initial_cancellation.error());
        }

        const auto locator = make_snapshot_locator(encoded_snapshot);
        span.attribute("class_recovery.snapshot_store.locator_valid", is_valid_locator(locator));
        std::unique_lock lock{repository_mutex_};
        std::error_code filesystem_error;
        std::filesystem::create_directories(root_directory_, filesystem_error);
        if (filesystem_error) {
            auto error = storage_error("Semantic snapshot repository directory could not be created");
            span.fail(error, "create_repository");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                      error);
            return std::unexpected(std::move(error));
        }

        const auto process_lock_started = std::chrono::steady_clock::now();
        const auto lock_cancellation_probe = is_cancelled ? cancellation_probe
                                                          : std::function<recode::core::Result<bool>()>{};
        auto process_lock = CrossProcessRepositoryLock::acquire(
            root_directory_ / repository_lock_file_name, true, lock_cancellation_probe);
        if (!process_lock) {
            const bool cancelled = process_lock.error().code == DiagnosticCode::cancelled;
            span.fail(process_lock.error(), cancelled ? "cancelled_waiting_for_repository_lock"
                                                      : "acquire_repository_lock");
            span.attribute("class_recovery.snapshot_store.repository_lock_wait_ms",
                           elapsed_milliseconds(process_lock_started));
            span.attribute("class_recovery.snapshot_store.cancellation_probe_calls",
                           byte_attribute(cancellation_probe_calls));
            telemetry::log_diagnostic(cancelled ? telemetry::Severity::info : telemetry::Severity::warning,
                                      "class_recovery", "snapshot_store_publish", process_lock.error());
            return std::unexpected(process_lock.error());
        }
        span.attribute("class_recovery.snapshot_store.repository_lock_wait_ms",
                       static_cast<std::int64_t>(process_lock->wait_milliseconds()));
        span.attribute("class_recovery.snapshot_store.repository_lock_attempts",
                       static_cast<std::int64_t>(process_lock->attempts()));
        span.attribute("class_recovery.snapshot_store.cross_process_lock_acquired", true);
        span.attribute("class_recovery.snapshot_store.repository_lock_backend",
                       std::string{repository_lock_backend});
        span.attribute("class_recovery.snapshot_store.repository_lock_exclusive", true);
        auto locked_cancellation = check_cancellation("cancelled_after_repository_lock");
        if (!locked_cancellation) {
            span.attribute("class_recovery.snapshot_store.cancellation_probe_calls",
                           byte_attribute(cancellation_probe_calls));
            return std::unexpected(locked_cancellation.error());
        }

        auto initialized = initialize_and_recover_locked(cancellation_probe, span);
        if (!initialized) {
            const bool cancelled = initialized.error().code == DiagnosticCode::cancelled;
            span.fail(initialized.error(), cancelled ? "cancelled_during_quota_migration" : "initialize_quota_index");
            span.attribute("class_recovery.snapshot_store.cancellation_probe_calls",
                           byte_attribute(cancellation_probe_calls));
            telemetry::log_diagnostic(cancelled ? telemetry::Severity::info : telemetry::Severity::warning,
                                      "class_recovery", "snapshot_store_publish", initialized.error());
            return std::unexpected(initialized.error());
        }
        span.attribute("class_recovery.snapshot_store.quota_index_initialized", true);
        span.attribute("class_recovery.snapshot_store.quota_index_legacy_migrated",
                       initialized->migrated_legacy_repository);
        span.attribute("class_recovery.snapshot_store.quota_index_entries_scanned",
                       byte_attribute(initialized->entries_scanned));
        span.attribute("class_recovery.snapshot_store.quota_index_generations_indexed",
                       byte_attribute(initialized->generations_indexed));
        span.attribute("class_recovery.snapshot_store.quota_index_legacy_untracked_bytes",
                       byte_attribute(initialized->legacy_untracked_bytes));
        span.attribute("class_recovery.snapshot_store.repository_bytes_before",
                       byte_attribute(initialized->total_bytes));

        const auto destination = generation_directory(locator);
        auto indexed_generation = quota_ledger_.find_generation(locator);
        if (!indexed_generation) {
            span.fail(indexed_generation.error(), "lookup_generation_index");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                      indexed_generation.error());
            return std::unexpected(indexed_generation.error());
        }
        const bool destination_exists = std::filesystem::exists(destination, filesystem_error);
        if (filesystem_error) {
            auto error = storage_error("Semantic snapshot generation could not be inspected");
            span.fail(error, "inspect_generation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                      error);
            return std::unexpected(std::move(error));
        }
        if (destination_exists) {
            if (!*indexed_generation ||
                (**indexed_generation).state != SnapshotQuotaGenerationState::committed) {
                auto error = storage_error("Existing semantic snapshot directory is absent from the committed quota index");
                span.fail(error, "unindexed_generation_directory");
                telemetry::log_diagnostic(telemetry::Severity::error, "class_recovery", "snapshot_store_publish",
                                          error);
                return std::unexpected(std::move(error));
            }
            auto existing = read_verified_snapshot_file(locator);
            if (!existing) {
                span.fail(existing.error(), "read_existing_generation");
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                          existing.error());
                return std::unexpected(existing.error());
            }
            if (*existing != encoded_snapshot) {
                auto error = Error::make(DiagnosticCode::conflict,
                                         "A semantic snapshot locator already names different bytes",
                                         "Retain the returned content locator and investigate a SHA-256 collision before retrying.");
                span.fail(error, "content_locator_conflict");
                telemetry::log_diagnostic(telemetry::Severity::error, "class_recovery", "snapshot_store_publish",
                                          error);
                return std::unexpected(std::move(error));
            }
            span.attribute("class_recovery.snapshot_store.generation_reused", true);
            span.result("ok");
            return locator;
        }
        if (*indexed_generation) {
            auto error = storage_error("Committed semantic snapshot quota row has no generation directory");
            span.fail(error, "missing_indexed_generation_directory");
            telemetry::log_diagnostic(telemetry::Severity::error, "class_recovery", "snapshot_store_publish",
                                      error);
            return std::unexpected(std::move(error));
        }

        span.attribute("class_recovery.snapshot_store.repository_byte_limit",
                       byte_attribute(limits_.maximum_store_bytes));
        auto budget_cancellation = check_cancellation("cancelled_after_quota_index");
        if (!budget_cancellation) {
            span.attribute("class_recovery.snapshot_store.cancellation_probe_calls",
                           byte_attribute(cancellation_probe_calls));
            return std::unexpected(budget_cancellation.error());
        }

        const auto staging_name = staging_directory_name(locator);
        auto reservation = quota_ledger_.reserve_publish(
            locator, static_cast<std::uint64_t>(encoded_snapshot.size()), limits_.maximum_store_bytes, staging_name);
        if (!reservation) {
            span.fail(reservation.error(), reservation.error().code == DiagnosticCode::resource_unavailable
                                               ? "repository_budget_or_reservation_failure"
                                               : "reserve_generation_quota");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                      reservation.error());
            return std::unexpected(reservation.error());
        }

        auto staging = create_staging_directory(locator);
        if (!staging) {
            (void)cancel_reserved_publish(locator, std::nullopt, span);
            span.fail(staging.error(), "create_staging_generation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                      staging.error());
            return std::unexpected(staging.error());
        }
        const auto staging_file = *staging / snapshot_file_name;
        {
            std::ofstream output{staging_file, std::ios::binary | std::ios::out | std::ios::trunc};
            if (!output) {
                (void)cancel_reserved_publish(locator, *staging, span);
                auto error = storage_error("Semantic snapshot staging file could not be opened");
                span.fail(error, "open_staging_snapshot");
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                          error);
                return std::unexpected(std::move(error));
            }
            output.write(encoded_snapshot.data(), static_cast<std::streamsize>(encoded_snapshot.size()));
            output.flush();
            if (!output) {
                output.close();
                (void)cancel_reserved_publish(locator, *staging, span);
                auto error = storage_error("Semantic snapshot staging file could not be flushed");
                span.fail(error, "flush_staging_snapshot");
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                          error);
                return std::unexpected(std::move(error));
            }
            output.close();
            if (!output) {
                (void)cancel_reserved_publish(locator, *staging, span);
                auto error = storage_error("Semantic snapshot staging file could not be closed cleanly");
                span.fail(error, "close_staging_snapshot");
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                          error);
                return std::unexpected(std::move(error));
            }
        }

        // The final cooperative cancellation point precedes the rename that makes a generation addressable. A late
        // request after this check observes a committed immutable generation rather than a partial directory.
        auto precommit_cancellation = check_cancellation("cancelled_before_atomic_publish");
        if (!precommit_cancellation) {
            span.attribute("class_recovery.snapshot_store.staged_snapshot_bytes",
                           byte_attribute(encoded_snapshot.size()));
            (void)cancel_reserved_publish(locator, *staging, span);
            span.attribute("class_recovery.snapshot_store.cancellation_probe_calls",
                           byte_attribute(cancellation_probe_calls));
            return std::unexpected(precommit_cancellation.error());
        }

        // The generation directory appears only after its complete snapshot file has been closed successfully.
        std::filesystem::rename(*staging, destination, filesystem_error);
        if (filesystem_error) {
            const bool raced_generation_exists = std::filesystem::exists(destination, filesystem_error);
            if (raced_generation_exists && !filesystem_error) {
                auto existing = read_verified_snapshot_file(locator);
                const bool staging_removed = discard_staging_directory(*staging);
                if (existing && *existing == encoded_snapshot) {
                    if (!staging_removed) {
                        span.attribute("class_recovery.snapshot_store.ledger_finalization_deferred", true);
                        span.attribute("class_recovery.snapshot_store.staging_cleanup_failed", true);
                    } else {
                        auto finalized = quota_ledger_.commit_publish(locator);
                        if (!finalized) {
                            span.attribute("class_recovery.snapshot_store.ledger_finalization_deferred", true);
                            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                                      "snapshot_store_publish_finalize", finalized.error());
                        }
                    }
                    span.attribute("class_recovery.snapshot_store.generation_reused", true);
                    span.result("ok");
                    return locator;
                }
                (void)cancel_reserved_publish(locator, std::nullopt, span);
                if (existing) {
                    auto error = Error::make(DiagnosticCode::conflict,
                                             "A semantic snapshot locator already names different bytes",
                                             "Retain the returned content locator and investigate a SHA-256 collision before retrying.");
                    span.fail(error, "concurrent_locator_conflict");
                    telemetry::log_diagnostic(telemetry::Severity::error, "class_recovery",
                                              "snapshot_store_publish", error);
                    return std::unexpected(std::move(error));
                }
                span.fail(existing.error(), "read_concurrent_generation");
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                          existing.error());
                return std::unexpected(existing.error());
            }
            (void)cancel_reserved_publish(locator, *staging, span);
            auto error = storage_error("Semantic snapshot generation could not be published atomically");
            span.fail(error, "publish_generation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                      error);
            return std::unexpected(std::move(error));
        }
#if defined(RECODE_CLASS_RECOVERY_TESTING)
        // The final directory is visible now, while the durable publish intent is still pending for next-open repair.
        if (test_after_atomic_publish_hook_)
            test_after_atomic_publish_hook_();
#endif
        auto finalized = quota_ledger_.commit_publish(locator);
        if (!finalized) {
            // Atomic directory rename is the visibility point, so retain the journal for the next operation to finish.
            span.attribute("class_recovery.snapshot_store.ledger_finalization_deferred", true);
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "snapshot_store_publish_finalize", finalized.error());
        } else {
            span.attribute("class_recovery.snapshot_store.ledger_finalization_deferred", false);
        }
        auto total_bytes = quota_ledger_.total_bytes();
        if (total_bytes)
            span.attribute("class_recovery.snapshot_store.repository_bytes_after", byte_attribute(*total_bytes));
        span.attribute("class_recovery.snapshot_store.generation_reused", false);
        span.attribute("class_recovery.snapshot_store.cancellation_probe_calls",
                       byte_attribute(cancellation_probe_calls));
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "class_recovery",
                       "Published immutable semantic snapshot generation",
                       std::array{telemetry::Field{"snapshot_bytes", byte_attribute(encoded_snapshot.size())},
                                  telemetry::Field{"locator_scheme", std::string{"sha256-v1"}}});
        return locator;
    }

    /// Reads one bounded artifact and recomputes its content address before returning bytes to the codec.
    /// @param locator Content-addressed generation locator returned by publish_snapshot.
    /// @return Encoded snapshot bytes after a complete read and SHA-256 integrity check.
    /// @errors Returns invalid_argument for malformed locators or invalid limits, resource_unavailable when missing or
    ///         unreadable, and parse_failure when the stored bytes do not match their stable locator.
    /// Publishes encoded bytes directly into a bounded scratch file and never constructs a whole-snapshot string.
    /// @param produce Synchronous codec callback invoked once with the store-owned append/patch output.
    /// @param is_cancelled Optional nonblocking cancellation probe checked while acquiring locks and hashing output.
    /// @return Content-addressed locator for the exact encoded snapshot bytes.
    /// @errors Returns typed producer, cancellation, quota, collision, or filesystem diagnostics.
    /// @sideeffects Uses at most one repository-local scratch artifact bounded by maximum_snapshot_bytes, reserves the
    ///              exact committed size, and exposes the complete generation only through an atomic directory rename.
    [[nodiscard]] recode::core::Result<std::string> publish_snapshot_stream(
        const std::function<recode::core::Result<void>(recode::core::contracts::ISemanticSnapshotOutput&)>& produce,
        const std::function<bool()>& is_cancelled = {}) override {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        using recode::core::Result;
        telemetry::Span span{"class_recovery.snapshot_store.publish_stream", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        span.attribute("class_recovery.snapshot_store.output_mode", std::string_view{"store_scratch_file"});
        span.attribute("class_recovery.snapshot_store.limits_valid", limits_are_valid());
        span.attribute("class_recovery.snapshot_store.cancellation_probe_present", static_cast<bool>(is_cancelled));
        std::uint64_t cancellation_probe_calls{};
        const std::function<Result<bool>()> cancellation_probe = [&]() {
            if (cancellation_probe_calls != std::numeric_limits<std::uint64_t>::max())
                ++cancellation_probe_calls;
            return query_cancellation(is_cancelled);
        };
        const auto check_cancellation = [&](std::string_view stage) -> Result<void> {
            auto requested = cancellation_probe();
            if (!requested) {
                span.fail(requested.error(), stage);
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                          "snapshot_store_publish_stream", requested.error());
                return std::unexpected(requested.error());
            }
            if (!*requested)
                return {};
            auto error = Error::make(DiagnosticCode::cancelled,
                                     "Semantic snapshot streaming publication was cancelled before commit");
            span.attribute("class_recovery.snapshot_store.cancelled_stage", stage);
            span.fail(error, stage);
            telemetry::log_diagnostic(telemetry::Severity::info, "class_recovery",
                                      "snapshot_store_publish_stream", error);
            return std::unexpected(std::move(error));
        };
        if (!limits_are_valid() || !produce) {
            auto error = Error::make(DiagnosticCode::invalid_argument,
                                     "Semantic snapshot stream producer or store limits are invalid");
            span.fail(error, "invalid_producer_or_limits");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "snapshot_store_publish_stream", error);
            return std::unexpected(std::move(error));
        }
        auto initial_cancellation = check_cancellation("cancelled_before_staging");
        if (!initial_cancellation) {
            span.attribute("class_recovery.snapshot_store.cancellation_probe_calls",
                           byte_attribute(cancellation_probe_calls));
            return std::unexpected(initial_cancellation.error());
        }

        std::error_code filesystem_error;
        std::filesystem::create_directories(root_directory_, filesystem_error);
        if (filesystem_error) {
            auto error = storage_error("Semantic snapshot repository directory could not be created");
            span.fail(error, "create_repository");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "snapshot_store_publish_stream", error);
            return std::unexpected(std::move(error));
        }
        std::unique_lock local_lock{repository_mutex_};
        const auto lock_cancellation_probe = is_cancelled ? cancellation_probe
                                                          : std::function<Result<bool>()>{};
        const auto lock_started = std::chrono::steady_clock::now();
        auto process_lock = CrossProcessRepositoryLock::acquire(
            root_directory_ / repository_lock_file_name, true, lock_cancellation_probe);
        if (!process_lock) {
            const bool cancelled = process_lock.error().code == DiagnosticCode::cancelled;
            span.fail(process_lock.error(), cancelled ? "cancelled_waiting_for_repository_lock"
                                                      : "acquire_repository_lock");
            span.attribute("class_recovery.snapshot_store.repository_lock_wait_ms",
                           elapsed_milliseconds(lock_started));
            span.attribute("class_recovery.snapshot_store.cancellation_probe_calls",
                           byte_attribute(cancellation_probe_calls));
            telemetry::log_diagnostic(cancelled ? telemetry::Severity::info : telemetry::Severity::warning,
                                      "class_recovery", "snapshot_store_publish_stream", process_lock.error());
            return std::unexpected(process_lock.error());
        }
        span.attribute("class_recovery.snapshot_store.repository_lock_wait_ms",
                       static_cast<std::int64_t>(process_lock->wait_milliseconds()));
        span.attribute("class_recovery.snapshot_store.repository_lock_attempts",
                       static_cast<std::int64_t>(process_lock->attempts()));
        span.attribute("class_recovery.snapshot_store.cross_process_lock_acquired", true);
        span.attribute("class_recovery.snapshot_store.repository_lock_backend",
                       std::string{repository_lock_backend});
        span.attribute("class_recovery.snapshot_store.repository_lock_exclusive", true);
        auto locked_cancellation = check_cancellation("cancelled_after_repository_lock");
        if (!locked_cancellation)
            return std::unexpected(locked_cancellation.error());

        const auto scratch_path = root_directory_ / streaming_scratch_file_name;
        auto stale_scratch_removed = ScopedSnapshotScratchFile::remove_stale(scratch_path);
        if (!stale_scratch_removed) {
            span.fail(stale_scratch_removed.error(), "remove_stale_stream_scratch");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "snapshot_store_publish_stream", stale_scratch_removed.error());
            return std::unexpected(stale_scratch_removed.error());
        }
        auto initialized = initialize_and_recover_locked(cancellation_probe, span);
        if (!initialized) {
            const bool cancelled = initialized.error().code == DiagnosticCode::cancelled;
            span.fail(initialized.error(), cancelled ? "cancelled_during_quota_migration" : "initialize_quota_index");
            telemetry::log_diagnostic(cancelled ? telemetry::Severity::info : telemetry::Severity::warning,
                                      "class_recovery", "snapshot_store_publish_stream", initialized.error());
            return std::unexpected(initialized.error());
        }
        span.attribute("class_recovery.snapshot_store.repository_bytes_before",
                       byte_attribute(initialized->total_bytes));
        span.attribute("class_recovery.snapshot_store.transient_scratch_limit_bytes",
                       byte_attribute(limits_.maximum_snapshot_bytes));

        ScopedSnapshotScratchFile scratch_cleanup{scratch_path};
#if defined(RECODE_CLASS_RECOVERY_TESTING)
        FileSemanticSnapshotOutput output{
            scratch_path, limits_.maximum_snapshot_bytes,
            test_fault_point_ == TestFaultPoint::stream_scratch_flush,
            test_fault_point_ == TestFaultPoint::stream_scratch_close};
#else
        FileSemanticSnapshotOutput output{scratch_path, limits_.maximum_snapshot_bytes};
#endif
        if (!output.is_open()) {
            auto error = storage_error("Semantic snapshot scratch file could not be opened");
            span.fail(error, "open_stream_scratch");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "snapshot_store_publish_stream", error);
            return std::unexpected(std::move(error));
        }
        Result<void> produced;
        try {
            produced = produce(output);
        } catch (const std::exception&) {
            produced = std::unexpected(Error::make(
                DiagnosticCode::invalid_argument, "Semantic snapshot stream producer threw an exception"));
        } catch (...) {
            produced = std::unexpected(Error::make(
                DiagnosticCode::invalid_argument, "Semantic snapshot stream producer failed unexpectedly"));
        }
        if (!produced) {
            span.fail(produced.error(), produced.error().code == DiagnosticCode::cancelled
                                            ? "cancelled_during_stream_encoding" : "stream_producer_failure");
            telemetry::log_diagnostic(produced.error().code == DiagnosticCode::cancelled
                                          ? telemetry::Severity::info : telemetry::Severity::warning,
                                      "class_recovery", "snapshot_store_publish_stream", produced.error());
            return std::unexpected(produced.error());
        }
        auto output_finished = output.finish();
        if (!output_finished) {
            span.fail(output_finished.error(), output.finish_failed_on_close()
                                                  ? "close_stream_scratch" : "flush_stream_scratch");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "snapshot_store_publish_stream", output_finished.error());
            return std::unexpected(output_finished.error());
        }
        const auto snapshot_bytes = output.bytes_written();
        if (snapshot_bytes == 0U || snapshot_bytes > limits_.maximum_snapshot_bytes) {
            auto error = Error::make(snapshot_bytes == 0U ? DiagnosticCode::invalid_argument
                                                          : DiagnosticCode::resource_unavailable,
                                     snapshot_bytes == 0U ? "An empty semantic snapshot cannot be published"
                                                          : "Semantic snapshot exceeds the configured per-generation byte limit");
            span.fail(error, "stream_snapshot_size_invalid");
            return std::unexpected(std::move(error));
        }
        const auto measured_file_bytes = std::filesystem::file_size(scratch_path, filesystem_error);
        if (filesystem_error || measured_file_bytes != snapshot_bytes) {
            auto error = storage_error("Semantic snapshot scratch file length does not match streamed output bytes");
            span.fail(error, "stream_scratch_length_mismatch");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "snapshot_store_publish_stream", error);
            return std::unexpected(std::move(error));
        }
        span.attribute("class_recovery.snapshot_store.snapshot_bytes", byte_attribute(snapshot_bytes));
        auto hash_cancellation = check_cancellation("cancelled_before_stream_hash");
        if (!hash_cancellation)
            return std::unexpected(hash_cancellation.error());
        const auto hash_started = std::chrono::steady_clock::now();
        auto locator = make_snapshot_locator_from_file(scratch_path, snapshot_bytes, cancellation_probe);
        if (!locator) {
            span.fail(locator.error(), locator.error().code == DiagnosticCode::cancelled
                                          ? "cancelled_during_stream_hash" : "hash_stream_scratch");
            telemetry::log_diagnostic(locator.error().code == DiagnosticCode::cancelled
                                          ? telemetry::Severity::info : telemetry::Severity::warning,
                                      "class_recovery", "snapshot_store_publish_stream", locator.error());
            return std::unexpected(locator.error());
        }
        span.attribute("class_recovery.snapshot_store.hash_duration_ms", elapsed_milliseconds(hash_started));
        span.attribute("class_recovery.snapshot_store.locator_valid", is_valid_locator(*locator));

        auto indexed_generation = quota_ledger_.find_generation(*locator);
        if (!indexed_generation) {
            span.fail(indexed_generation.error(), "lookup_generation_index");
            return std::unexpected(indexed_generation.error());
        }
        const auto destination = generation_directory(*locator);
        const bool destination_exists = std::filesystem::exists(destination, filesystem_error);
        if (filesystem_error) {
            auto error = storage_error("Semantic snapshot generation could not be inspected");
            span.fail(error, "inspect_generation");
            return std::unexpected(std::move(error));
        }
        if (destination_exists) {
            if (!*indexed_generation ||
                (**indexed_generation).state != SnapshotQuotaGenerationState::committed) {
                auto error = storage_error("Existing semantic snapshot directory is absent from the committed quota index");
                span.fail(error, "unindexed_generation_directory");
                return std::unexpected(std::move(error));
            }
            const auto existing_file = destination / snapshot_file_name;
            const auto status = std::filesystem::symlink_status(existing_file, filesystem_error);
            if (filesystem_error || !std::filesystem::is_regular_file(status)) {
                auto error = storage_error("Existing semantic snapshot payload is not a regular file");
                span.fail(error, "validate_existing_generation");
                return std::unexpected(std::move(error));
            }
            const auto existing_size = std::filesystem::file_size(existing_file, filesystem_error);
            if (filesystem_error || existing_size > limits_.maximum_snapshot_bytes) {
                auto error = storage_error("Existing semantic snapshot payload has an invalid length");
                span.fail(error, "validate_existing_generation_size");
                return std::unexpected(std::move(error));
            }
            auto existing_locator = make_snapshot_locator_from_file(existing_file, existing_size, cancellation_probe);
            if (!existing_locator) {
                span.fail(existing_locator.error(), "verify_existing_generation_digest");
                return std::unexpected(existing_locator.error());
            }
            if (*existing_locator != *locator) {
                auto error = Error::make(DiagnosticCode::parse_failure,
                                         "Stored semantic snapshot bytes do not match their content locator");
                span.fail(error, "existing_generation_digest_mismatch");
                return std::unexpected(std::move(error));
            }
            auto same_bytes = snapshot_files_equal(existing_file, scratch_path, existing_size,
                                                   snapshot_bytes, cancellation_probe);
            if (!same_bytes) {
                span.fail(same_bytes.error(), "compare_existing_generation");
                return std::unexpected(same_bytes.error());
            }
            if (!*same_bytes) {
                auto error = Error::make(DiagnosticCode::conflict,
                                         "A semantic snapshot locator already names different bytes",
                                         "Retain the returned content locator and investigate a SHA-256 collision before retrying.");
                span.fail(error, "content_locator_conflict");
                return std::unexpected(std::move(error));
            }
            span.attribute("class_recovery.snapshot_store.generation_reused", true);
            span.attribute("class_recovery.snapshot_store.cancellation_probe_calls",
                           byte_attribute(cancellation_probe_calls));
            span.result("ok");
            return *locator;
        }
        if (*indexed_generation) {
            auto error = storage_error("Committed semantic snapshot quota row has no generation directory");
            span.fail(error, "missing_indexed_generation_directory");
            return std::unexpected(std::move(error));
        }
        auto budget_cancellation = check_cancellation("cancelled_after_quota_index");
        if (!budget_cancellation)
            return std::unexpected(budget_cancellation.error());
        const auto staging_name = staging_directory_name(*locator);
        auto reservation = quota_ledger_.reserve_publish(
            *locator, snapshot_bytes, limits_.maximum_store_bytes, staging_name);
        if (!reservation) {
            span.fail(reservation.error(), reservation.error().code == DiagnosticCode::resource_unavailable
                                               ? "repository_budget_or_reservation_failure"
                                               : "reserve_generation_quota");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "snapshot_store_publish_stream", reservation.error());
            return std::unexpected(reservation.error());
        }
        auto staging = create_staging_directory(*locator);
        if (!staging) {
            (void)cancel_reserved_publish(*locator, std::nullopt, span);
            span.fail(staging.error(), "create_staging_generation");
            return std::unexpected(staging.error());
        }
        const auto staging_file = *staging / snapshot_file_name;
#if defined(RECODE_CLASS_RECOVERY_TESTING)
        // This deterministic ENOSPC seam exercises the same cleanup branch as a native failed promotion.
        if (test_fault_point_ == TestFaultPoint::stream_scratch_promotion)
            filesystem_error = std::make_error_code(std::errc::no_space_on_device);
        else
            std::filesystem::rename(scratch_path, staging_file, filesystem_error);
#else
        std::filesystem::rename(scratch_path, staging_file, filesystem_error);
#endif
        if (filesystem_error) {
            (void)cancel_reserved_publish(*locator, *staging, span);
            auto error = storage_error("Streamed semantic snapshot could not enter its reserved staging generation");
            span.fail(error, "move_stream_scratch_to_generation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "snapshot_store_publish_stream", error);
            return std::unexpected(std::move(error));
        }
        auto precommit_cancellation = check_cancellation("cancelled_before_atomic_publish");
        if (!precommit_cancellation) {
            (void)cancel_reserved_publish(*locator, *staging, span);
            span.attribute("class_recovery.snapshot_store.staged_snapshot_bytes", byte_attribute(snapshot_bytes));
            span.attribute("class_recovery.snapshot_store.cancellation_probe_calls",
                           byte_attribute(cancellation_probe_calls));
            return std::unexpected(precommit_cancellation.error());
        }
#if defined(RECODE_CLASS_RECOVERY_TESTING)
        // Preserve the real same-filesystem rename boundary while allowing tests to fail it deterministically.
        if (test_fault_point_ == TestFaultPoint::generation_publication)
            filesystem_error = std::make_error_code(std::errc::no_space_on_device);
        else
            std::filesystem::rename(*staging, destination, filesystem_error);
#else
        std::filesystem::rename(*staging, destination, filesystem_error);
#endif
        if (filesystem_error) {
            (void)cancel_reserved_publish(*locator, *staging, span);
            auto error = storage_error("Semantic snapshot generation could not be published atomically");
            span.fail(error, "publish_generation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "snapshot_store_publish_stream", error);
            return std::unexpected(std::move(error));
        }
#if defined(RECODE_CLASS_RECOVERY_TESTING)
        // The runtime uses this streamed path; keep its crash boundary equivalent to the buffered compatibility API.
        if (test_after_atomic_publish_hook_)
            test_after_atomic_publish_hook_();
#endif
        auto finalized = quota_ledger_.commit_publish(*locator);
        if (!finalized) {
            span.attribute("class_recovery.snapshot_store.ledger_finalization_deferred", true);
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "snapshot_store_publish_stream_finalize", finalized.error());
        } else {
            span.attribute("class_recovery.snapshot_store.ledger_finalization_deferred", false);
        }
        auto total_bytes = quota_ledger_.total_bytes();
        if (total_bytes)
            span.attribute("class_recovery.snapshot_store.repository_bytes_after", byte_attribute(*total_bytes));
        span.attribute("class_recovery.snapshot_store.generation_reused", false);
        span.attribute("class_recovery.snapshot_store.cancellation_probe_calls",
                       byte_attribute(cancellation_probe_calls));
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "class_recovery",
                       "Streamed and published immutable semantic snapshot generation",
                       std::array{telemetry::Field{"snapshot_bytes", byte_attribute(snapshot_bytes)},
                                  telemetry::Field{"locator_scheme", std::string{"sha256-v1"}}});
        return *locator;
    }

    [[nodiscard]] recode::core::Result<std::string> load_snapshot(std::string_view locator) const override {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        telemetry::Span span{"class_recovery.snapshot_store.load", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        const bool locator_valid = is_valid_locator(locator);
        span.attribute("class_recovery.snapshot_store.locator_valid", locator_valid);
        if (!limits_are_valid() || !locator_valid) {
            auto error = Error::make(DiagnosticCode::invalid_argument,
                                     "Semantic snapshot locator or store limits are invalid",
                                     "Use a content-addressed locator returned by a valid snapshot store.");
            span.fail(error, "invalid_locator_or_limits");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_load", error);
            return std::unexpected(std::move(error));
        }

        std::shared_lock local_lock{repository_mutex_};
        std::error_code root_error;
        const bool root_exists = std::filesystem::exists(root_directory_, root_error);
        if (root_error) {
            auto error = storage_error("Semantic snapshot repository could not be inspected");
            span.fail(error, "inspect_repository");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_load", error);
            return std::unexpected(std::move(error));
        }
        if (!root_exists) {
            auto error = storage_error("Semantic snapshot generation is unavailable");
            span.fail(error, "missing_repository");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_load", error);
            return std::unexpected(std::move(error));
        }

        const auto shared_lock_started = std::chrono::steady_clock::now();
        std::optional<CrossProcessRepositoryLock> process_lock;
        auto acquired_shared = CrossProcessRepositoryLock::acquire(
            root_directory_ / repository_lock_file_name, false, {});
        if (!acquired_shared) {
            span.fail(acquired_shared.error(), "acquire_repository_lock");
            span.attribute("class_recovery.snapshot_store.repository_lock_wait_ms",
                           elapsed_milliseconds(shared_lock_started));
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_load",
                                      acquired_shared.error());
            return std::unexpected(acquired_shared.error());
        }
        process_lock.emplace(std::move(*acquired_shared));
        span.attribute("class_recovery.snapshot_store.repository_lock_wait_ms",
                       static_cast<std::int64_t>(process_lock->wait_milliseconds()));
        span.attribute("class_recovery.snapshot_store.repository_lock_attempts",
                       static_cast<std::int64_t>(process_lock->attempts()));
        span.attribute("class_recovery.snapshot_store.cross_process_lock_acquired", true);
        span.attribute("class_recovery.snapshot_store.repository_lock_backend",
                       std::string{repository_lock_backend});
        span.attribute("class_recovery.snapshot_store.repository_lock_exclusive", false);

        auto recovery_required = quota_ledger_.needs_initialization_or_recovery();
        if (!recovery_required) {
            span.fail(recovery_required.error(), "inspect_quota_index");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_load",
                                      recovery_required.error());
            return std::unexpected(recovery_required.error());
        }
        recode::core::Result<std::string> encoded = std::unexpected(
            storage_error("Semantic snapshot generation could not be loaded"));
        if (!*recovery_required) {
            span.attribute("class_recovery.snapshot_store.quota_index_recovery_performed", false);
            encoded = read_indexed_snapshot(locator);
        } else {
            // Release both shared locks before acquiring exclusive ownership for migration or journal repair.
            process_lock.reset();
            local_lock.unlock();
            std::unique_lock exclusive_local_lock{repository_mutex_};
            const auto exclusive_lock_started = std::chrono::steady_clock::now();
            auto acquired_exclusive = CrossProcessRepositoryLock::acquire(
                root_directory_ / repository_lock_file_name, true, {});
            if (!acquired_exclusive) {
                span.fail(acquired_exclusive.error(), "acquire_exclusive_repository_lock");
                span.attribute("class_recovery.snapshot_store.repository_lock_wait_ms",
                               elapsed_milliseconds(exclusive_lock_started));
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_load",
                                          acquired_exclusive.error());
                return std::unexpected(acquired_exclusive.error());
            }
            process_lock.emplace(std::move(*acquired_exclusive));
            span.attribute("class_recovery.snapshot_store.repository_lock_wait_ms",
                           static_cast<std::int64_t>(process_lock->wait_milliseconds()));
            span.attribute("class_recovery.snapshot_store.repository_lock_attempts",
                           static_cast<std::int64_t>(process_lock->attempts()));
            span.attribute("class_recovery.snapshot_store.cross_process_lock_acquired", true);
            span.attribute("class_recovery.snapshot_store.repository_lock_backend",
                           std::string{repository_lock_backend});
            span.attribute("class_recovery.snapshot_store.repository_lock_exclusive", true);
            auto initialized = initialize_and_recover_locked({}, span);
            if (!initialized) {
                span.fail(initialized.error(), "initialize_or_recover_quota_index");
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_load",
                                          initialized.error());
                return std::unexpected(initialized.error());
            }
            encoded = read_indexed_snapshot(locator);
        }
        if (!encoded) {
            const auto stage = encoded.error().code == DiagnosticCode::parse_failure
                                   ? "snapshot_digest_mismatch" : "read_snapshot";
            span.fail(encoded.error(), stage);
            telemetry::log_diagnostic(encoded.error().code == DiagnosticCode::parse_failure
                                          ? telemetry::Severity::error : telemetry::Severity::warning,
                                      "class_recovery", "snapshot_store_load", encoded.error());
            return std::unexpected(encoded.error());
        }
        span.attribute("class_recovery.snapshot_store.snapshot_bytes", byte_attribute(encoded->size()));
        span.attribute("class_recovery.snapshot_store.snapshot_integrity_verified", true);
        span.result("ok");
        telemetry::log(telemetry::Severity::debug, "class_recovery", "Loaded semantic snapshot generation",
                       std::array{telemetry::Field{"snapshot_bytes", byte_attribute(encoded->size())},
                                  telemetry::Field{"integrity_verified", true}});
        return encoded;
    }

    /// Deletes one complete immutable generation and thereby releases its repository byte budget.
    /// @param locator Content-addressed generation locator returned by publish_snapshot.
    /// @return Success when the generation no longer exists; an absent generation is already retired.
    /// @errors Returns invalid_argument for malformed locators or invalid limits and resource_unavailable on I/O error.
    /// @sideeffects Removes the addressed generation directory and its snapshot payload, never a neighboring artifact.
    [[nodiscard]] recode::core::Result<void> erase_snapshot(std::string_view locator) override {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        telemetry::Span span{"class_recovery.snapshot_store.erase", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        const bool locator_valid = is_valid_locator(locator);
        span.attribute("class_recovery.snapshot_store.locator_valid", locator_valid);
        if (!limits_are_valid() || !locator_valid) {
            auto error = Error::make(DiagnosticCode::invalid_argument,
                                     "Semantic snapshot locator or store limits are invalid",
                                     "Use a content-addressed locator returned by a valid snapshot store.");
            span.fail(error, "invalid_locator_or_limits");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_erase", error);
            return std::unexpected(std::move(error));
        }

        std::unique_lock lock{repository_mutex_};
        std::error_code root_error;
        const bool root_exists = std::filesystem::exists(root_directory_, root_error);
        if (root_error) {
            auto error = storage_error("Semantic snapshot repository could not be inspected");
            span.fail(error, "inspect_repository");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_erase", error);
            return std::unexpected(std::move(error));
        }
        if (!root_exists) {
            span.attribute("class_recovery.snapshot_store.generation_present", false);
            span.result("ok");
            return {};
        }
        const auto process_lock_started = std::chrono::steady_clock::now();
        auto acquired_lock = CrossProcessRepositoryLock::acquire(
            root_directory_ / repository_lock_file_name, true, {});
        if (!acquired_lock) {
            span.fail(acquired_lock.error(), "acquire_repository_lock");
            span.attribute("class_recovery.snapshot_store.repository_lock_wait_ms",
                           elapsed_milliseconds(process_lock_started));
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_erase",
                                      acquired_lock.error());
            return std::unexpected(acquired_lock.error());
        }
        span.attribute("class_recovery.snapshot_store.repository_lock_wait_ms",
                       static_cast<std::int64_t>(acquired_lock->wait_milliseconds()));
        span.attribute("class_recovery.snapshot_store.repository_lock_attempts",
                       static_cast<std::int64_t>(acquired_lock->attempts()));
        span.attribute("class_recovery.snapshot_store.cross_process_lock_acquired", true);
        span.attribute("class_recovery.snapshot_store.repository_lock_backend",
                       std::string{repository_lock_backend});
        span.attribute("class_recovery.snapshot_store.repository_lock_exclusive", true);

        auto initialized = initialize_and_recover_locked({}, span);
        if (!initialized) {
            span.fail(initialized.error(), "initialize_or_recover_quota_index");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_erase",
                                      initialized.error());
            return std::unexpected(initialized.error());
        }
        auto erase_started = quota_ledger_.begin_erase(locator);
        if (!erase_started) {
            span.fail(erase_started.error(), "begin_generation_erasure");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_erase",
                                      erase_started.error());
            return std::unexpected(erase_started.error());
        }
        if (!*erase_started) {
            std::error_code orphan_error;
            const bool orphan_exists = std::filesystem::exists(generation_directory(locator), orphan_error);
            if (orphan_error || orphan_exists) {
                auto error = storage_error("Unindexed semantic snapshot directory cannot be safely erased");
                span.fail(error, "unindexed_generation_directory");
                telemetry::log_diagnostic(telemetry::Severity::error, "class_recovery", "snapshot_store_erase",
                                          error);
                return std::unexpected(std::move(error));
            }
            span.attribute("class_recovery.snapshot_store.generation_present", false);
            span.result("ok");
            return {};
        }
        span.attribute("class_recovery.snapshot_store.generation_present", true);
        span.attribute("class_recovery.snapshot_store.erased_snapshot_bytes", byte_attribute(**erase_started));
        std::error_code filesystem_error;
        std::filesystem::remove_all(generation_directory(locator), filesystem_error);
        if (filesystem_error) {
            auto error = storage_error("Semantic snapshot generation could not be removed");
            span.fail(error, "erase_generation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_erase", error);
            return std::unexpected(std::move(error));
        }
        auto finalized = quota_ledger_.commit_erase(locator);
        if (!finalized) {
            span.attribute("class_recovery.snapshot_store.ledger_finalization_deferred", true);
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "snapshot_store_erase_finalize", finalized.error());
        } else {
            span.attribute("class_recovery.snapshot_store.ledger_finalization_deferred", false);
        }
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "class_recovery", "Removed immutable semantic snapshot generation",
                       std::array{telemetry::Field{"locator_scheme", std::string{"sha256-v1"}}});
        return {};
    }

    /// Checks whether an already-initialized quota index has any snapshot rows without migrating the repository.
    /// This O(1) startup probe lets Runtime schedule orphan collection without a directory walk on project open.
    [[nodiscard]] recode::core::Result<bool> has_indexed_snapshots_without_migration() const {
        telemetry::Span span{"class_recovery.snapshot_store.has_indexed_snapshots",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "class_recovery"};
        auto result = quota_ledger_.has_indexed_generations_if_initialized();
        if (!result) {
            span.fail(result.error(), "probe_indexed_snapshots");
            return std::unexpected(result.error());
        }
        span.attribute("class_recovery.snapshot_store.indexed_snapshots_present", *result);
        span.attribute("class_recovery.snapshot_store.migration_triggered", false);
        span.result(*result ? "present" : "absent");
        return *result;
    }

    /// Returns a bounded metadata page used by the runtime's background orphan sweep.
    /// The repository lock also completes any interrupted quota-ledger mutation before exposing candidates.
    /// @param after_locator Exclusive lexical cursor; empty begins at the first indexed generation.
    /// @param limit Maximum locator rows returned, capped by the quota-ledger API.
    /// @return Locator, byte size, and publication state without reading snapshot payloads.
    [[nodiscard]] recode::core::Result<SnapshotQuotaGenerationPage> snapshot_generation_page(
        std::string_view after_locator, std::uint32_t limit = 64U) const {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        telemetry::Span span{"class_recovery.snapshot_store.generation_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "class_recovery"};
        const bool cursor_valid = after_locator.empty() || is_valid_locator(after_locator);
        if (!limits_are_valid() || !cursor_valid || limit == 0U || limit > 256U) {
            auto error = Error::make(DiagnosticCode::invalid_argument,
                                     "Semantic snapshot generation page is outside its bounds");
            span.fail(error, "validate_generation_page");
            return std::unexpected(std::move(error));
        }

        std::unique_lock local_lock{repository_mutex_};
        std::error_code root_error;
        const bool root_exists = std::filesystem::exists(root_directory_, root_error);
        if (root_error) {
            auto error = storage_error("Semantic snapshot repository could not be inspected");
            span.fail(error, "inspect_repository");
            return std::unexpected(std::move(error));
        }
        if (!root_exists) {
            span.attribute("class_recovery.snapshot_store.generation_count", static_cast<std::int64_t>(0));
            span.attribute("class_recovery.snapshot_store.has_more", false);
            span.result("empty_repository");
            return SnapshotQuotaGenerationPage{};
        }

        auto process_lock = CrossProcessRepositoryLock::acquire(
            root_directory_ / repository_lock_file_name, true, {});
        if (!process_lock) {
            span.fail(process_lock.error(), "acquire_repository_lock");
            return std::unexpected(process_lock.error());
        }
        auto initialized = initialize_and_recover_locked({}, span);
        if (!initialized) {
            span.fail(initialized.error(), "initialize_or_recover_quota_index");
            return std::unexpected(initialized.error());
        }
        auto page = quota_ledger_.generation_page(after_locator, limit);
        if (!page) {
            span.fail(page.error(), "query_generation_page");
            return std::unexpected(page.error());
        }
        span.attribute("class_recovery.snapshot_store.generation_count",
                       static_cast<std::int64_t>(page->entries.size()));
        span.attribute("class_recovery.snapshot_store.has_more", page->has_more);
        span.attribute("class_recovery.snapshot_store.page_limit", static_cast<std::int64_t>(limit));
        span.result("ok");
        return page;
    }

private:
    /// Initializes legacy quota metadata once, then reconciles the journal while the caller owns the exclusive lock.
    /// @param cancellation_probe Nonblocking cancellation check used during the bounded-memory legacy scan.
    /// @param span Active lifecycle span that receives migration and recovery counters.
    /// @return One-time migration details, or current indexed totals when no migration is needed.
    /// @errors Returns the ledger or filesystem failure without clearing an incomplete recovery intent.
    [[nodiscard]] recode::core::Result<SnapshotQuotaInitialization> initialize_and_recover_locked(
        const std::function<recode::core::Result<bool>()>& cancellation_probe, telemetry::Span& span) const {
        telemetry::Span index_span{"class_recovery.snapshot_store.quota_index.initialize",
                                   telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                   "class_recovery"};
        auto initialized = quota_ledger_.initialize_if_needed(cancellation_probe);
        if (!initialized) {
            index_span.attribute("class_recovery.snapshot_store.quota_index.initialization_failed", true);
            index_span.fail(initialized.error(), initialized.error().code == recode::core::DiagnosticCode::cancelled
                                                    ? "cancelled" : "initialize");
            return std::unexpected(initialized.error());
        }
        index_span.attribute("class_recovery.snapshot_store.quota_index.legacy_migrated",
                             initialized->migrated_legacy_repository);
        index_span.attribute("class_recovery.snapshot_store.quota_index.entries_scanned",
                             byte_attribute(initialized->entries_scanned));
        index_span.attribute("class_recovery.snapshot_store.quota_index.generations_indexed",
                             byte_attribute(initialized->generations_indexed));
        index_span.attribute("class_recovery.snapshot_store.quota_index.total_bytes",
                             byte_attribute(initialized->total_bytes));
        index_span.attribute("class_recovery.snapshot_store.quota_index.legacy_untracked_bytes",
                             byte_attribute(initialized->legacy_untracked_bytes));
        span.attribute("class_recovery.snapshot_store.quota_index_legacy_migrated",
                       initialized->migrated_legacy_repository);
        span.attribute("class_recovery.snapshot_store.quota_index_entries_scanned",
                       byte_attribute(initialized->entries_scanned));
        span.attribute("class_recovery.snapshot_store.quota_index_generations_indexed",
                       byte_attribute(initialized->generations_indexed));
        span.attribute("class_recovery.snapshot_store.quota_index_total_bytes",
                       byte_attribute(initialized->total_bytes));
        span.attribute("class_recovery.snapshot_store.quota_index_legacy_untracked_bytes",
                       byte_attribute(initialized->legacy_untracked_bytes));
        if (initialized->migrated_legacy_repository) {
            telemetry::log(telemetry::Severity::info, "class_recovery",
                           "Migrated semantic snapshot repository quota metadata",
                           std::array{telemetry::Field{"entries_scanned", byte_attribute(initialized->entries_scanned)},
                                      telemetry::Field{"generations_indexed", byte_attribute(initialized->generations_indexed)},
                                      telemetry::Field{"total_bytes", byte_attribute(initialized->total_bytes)}});
        }
        auto recovered = recover_pending_operation(span);
        if (!recovered) {
            index_span.fail(recovered.error(), "recover_pending_operation");
            return std::unexpected(recovered.error());
        }
        auto current_total = quota_ledger_.total_bytes();
        if (!current_total) {
            index_span.fail(current_total.error(), "read_indexed_total");
            return std::unexpected(current_total.error());
        }
        initialized->total_bytes = *current_total;
        span.attribute("class_recovery.snapshot_store.quota_index_recovery_performed", *recovered);
        index_span.attribute("class_recovery.snapshot_store.quota_index.recovery_performed", *recovered);
        index_span.attribute("class_recovery.snapshot_store.quota_index.final_total_bytes",
                             byte_attribute(*current_total));
        index_span.result("ok");
        return initialized;
    }

    /// Completes or rolls back the single journaled filesystem transition after a process interruption.
    /// @param span Active publish/load/erase span that receives one bounded recovery action label.
    /// @return True when a pending operation was successfully reconciled; false when the repository was settled.
    /// @errors Returns a storage error and preserves the journal if filesystem state is ambiguous or inaccessible.
    [[nodiscard]] recode::core::Result<bool> recover_pending_operation(telemetry::Span& span) const {
        using recode::core::Error;
        telemetry::Span recovery_span{"class_recovery.snapshot_store.quota_index.recover",
                                      telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                      "class_recovery"};
        const auto fail = [&](const Error& error, std::string_view stage) -> recode::core::Result<bool> {
            recovery_span.fail(error, stage);
            return std::unexpected(error);
        };
        auto pending = quota_ledger_.pending_operation();
        if (!pending)
            return fail(pending.error(), "read_journal");
        if (!*pending) {
            recovery_span.attribute("class_recovery.snapshot_store.quota_index.pending_operation", false);
            recovery_span.result("no_pending_operation");
            return false;
        }

        const auto& operation = **pending;
        recovery_span.attribute("class_recovery.snapshot_store.quota_index.pending_operation", true);
        recovery_span.attribute("class_recovery.snapshot_store.quota_index.operation",
                                operation.operation == SnapshotQuotaJournalEntry::Operation::publish ? "publish" : "erase");
        recovery_span.attribute("class_recovery.snapshot_store.quota_index.pending_snapshot_bytes",
                                byte_attribute(operation.snapshot_bytes));
        if (!is_valid_locator(operation.locator))
            return fail(storage_error("Semantic snapshot recovery journal contains an invalid locator"),
                        "invalid_locator");
        std::error_code filesystem_error;
        if (operation.operation == SnapshotQuotaJournalEntry::Operation::publish) {
            if (operation.staging_directory_name != staging_directory_name(operation.locator))
                return fail(storage_error("Semantic snapshot recovery journal contains an unsafe staging name"),
                            "invalid_staging_name");
            const auto destination = generation_directory(operation.locator);
            const auto staging = root_directory_ / operation.staging_directory_name;
            const bool destination_exists = std::filesystem::exists(destination, filesystem_error);
            if (filesystem_error)
                return fail(storage_error("Semantic snapshot recovery destination could not be inspected"),
                            "inspect_publish_destination");
            if (destination_exists) {
                const auto destination_status = std::filesystem::symlink_status(destination, filesystem_error);
                if (filesystem_error || !std::filesystem::is_directory(destination_status))
                    return fail(storage_error("Published snapshot recovery destination is not a directory"),
                                "validate_publish_directory");
                const auto snapshot_path = destination / snapshot_file_name;
                const auto snapshot_status = std::filesystem::symlink_status(snapshot_path, filesystem_error);
                if (filesystem_error || !std::filesystem::is_regular_file(snapshot_status))
                    return fail(storage_error("Published snapshot recovery payload is unavailable"),
                                "validate_publish_payload");
                const auto snapshot_bytes = std::filesystem::file_size(snapshot_path, filesystem_error);
                if (filesystem_error || snapshot_bytes != operation.snapshot_bytes)
                    return fail(storage_error("Published snapshot recovery payload size is inconsistent"),
                                "validate_publish_size");
                std::filesystem::remove_all(staging, filesystem_error);
                if (filesystem_error)
                    return fail(storage_error("Stale semantic snapshot staging directory could not be removed"),
                                "remove_stale_staging");
                auto committed = quota_ledger_.commit_publish(operation.locator);
                if (!committed)
                    return fail(committed.error(), "commit_publish_journal");
                span.attribute("class_recovery.snapshot_store.recovery_action", "complete_published_generation");
                recovery_span.attribute("class_recovery.snapshot_store.quota_index.recovery_action",
                                        "complete_published_generation");
            } else {
                std::filesystem::remove_all(staging, filesystem_error);
                if (filesystem_error)
                    return fail(storage_error("Abandoned semantic snapshot staging directory could not be removed"),
                                "remove_abandoned_staging");
                auto cancelled = quota_ledger_.cancel_publish(operation.locator);
                if (!cancelled)
                    return fail(cancelled.error(), "rollback_publish_reservation");
                span.attribute("class_recovery.snapshot_store.recovery_action", "rollback_unpublished_generation");
                recovery_span.attribute("class_recovery.snapshot_store.quota_index.recovery_action",
                                        "rollback_unpublished_generation");
            }
        } else {
            std::filesystem::remove_all(generation_directory(operation.locator), filesystem_error);
            if (filesystem_error)
                return fail(storage_error("Interrupted semantic snapshot erasure could not be completed"),
                            "remove_interrupted_generation");
            auto erased = quota_ledger_.commit_erase(operation.locator);
            if (!erased)
                return fail(erased.error(), "commit_erase_journal");
            span.attribute("class_recovery.snapshot_store.recovery_action", "complete_generation_erasure");
            recovery_span.attribute("class_recovery.snapshot_store.quota_index.recovery_action",
                                    "complete_generation_erasure");
        }
        span.attribute("class_recovery.snapshot_store.recovery_performed", true);
        recovery_span.attribute("class_recovery.snapshot_store.quota_index.recovered_snapshot_bytes",
                                byte_attribute(operation.snapshot_bytes));
        recovery_span.result("recovered");
        telemetry::log(telemetry::Severity::info, "class_recovery",
                       "Recovered interrupted semantic snapshot repository mutation",
                       std::array{telemetry::Field{"operation", std::string{
                           operation.operation == SnapshotQuotaJournalEntry::Operation::publish ? "publish" : "erase"}}});
        return true;
    }

    /// Reads an indexed committed generation and checks the content address before returning bytes to a caller.
    /// @param locator Stable validated content locator selected from the ledger's primary key.
    /// @return Exact encoded payload after file bounds and SHA-256 validation.
    /// @errors Returns resource_unavailable for an absent/noncommitted row and the underlying safe read diagnostic.
    [[nodiscard]] recode::core::Result<std::string> read_indexed_snapshot(std::string_view locator) const {
        auto generation = quota_ledger_.find_generation(locator);
        if (!generation)
            return std::unexpected(generation.error());
        if (!*generation || (**generation).state != SnapshotQuotaGenerationState::committed)
            return std::unexpected(storage_error("Semantic snapshot locator is not a committed indexed generation"));
        return read_verified_snapshot_file(locator);
    }

    /// Reads one generation payload and verifies its stable locator independently of ledger state.
    /// @param locator Valid content locator used to resolve the generation directory.
    /// @return Encoded bytes whose SHA-256-derived locator matches the requested identifier.
    /// @errors Returns read/size failures or parse_failure when bytes do not match the locator.
    [[nodiscard]] recode::core::Result<std::string> read_verified_snapshot_file(std::string_view locator) const {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        auto encoded = read_snapshot_file(generation_directory(locator) / snapshot_file_name,
                                          limits_.maximum_snapshot_bytes);
        if (!encoded)
            return std::unexpected(encoded.error());
        if (make_snapshot_locator(*encoded) != locator)
            return std::unexpected(Error::make(DiagnosticCode::parse_failure,
                                               "Stored semantic snapshot bytes do not match their content locator",
                                               "Restore the immutable artifact from a verified snapshot backup."));
        return encoded;
    }

    /// Removes a failed staging directory and refunds its reservation only after disk cleanup is confirmed.
    /// @param locator Stable key of the pending publication row and journal intent.
    /// @param staging_directory Optional staging path; absent when directory creation itself failed.
    /// @param span Active operation span receiving staging-cleanup outcome attributes.
    /// @return True after both cleanup and ledger rollback succeed; false leaves journal recovery responsible.
    [[nodiscard]] bool cancel_reserved_publish(std::string_view locator,
                                               const std::optional<std::filesystem::path>& staging_directory,
                                               telemetry::Span& span) const {
        bool staging_discarded = true;
        if (staging_directory)
            staging_discarded = discard_staging_directory(*staging_directory);
        span.attribute("class_recovery.snapshot_store.staging_discarded", staging_discarded);
        if (!staging_discarded) {
            span.attribute("class_recovery.snapshot_store.staging_cleanup_failed", true);
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "snapshot_store_publish_cleanup",
                                      storage_error("Semantic snapshot staging directory could not be removed"));
            return false;
        }
        auto cancelled = quota_ledger_.cancel_publish(locator);
        if (!cancelled) {
            span.attribute("class_recovery.snapshot_store.ledger_rollback_deferred", true);
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                      "snapshot_store_publish_rollback", cancelled.error());
            return false;
        }
        span.attribute("class_recovery.snapshot_store.ledger_rollback_deferred", false);
        return true;
    }

    /// Names the canonical payload file that is visible only inside a committed generation directory.
    static constexpr std::string_view snapshot_file_name{"snapshot.psm"};
    /// One repository-local unpublished file bounds stream staging to a single snapshot per locked repository.
    static constexpr std::string_view streaming_scratch_file_name{".semantic-snapshot-stream.tmp"};
    /// Keeps the configured artifact limit no larger than the codec's current portable JSON bound.
    static constexpr std::size_t maximum_supported_snapshot_bytes{256U * 1024U * 1024U};
    /// One stable repository file anchors the platform's kernel-managed shared/exclusive process lock.
    static constexpr std::string_view repository_lock_file_name{".semantic-snapshot-store.lock"};
    /// Waits are bounded so a terminated or wedged peer cannot stall repository callers forever.
    static constexpr std::chrono::milliseconds maximum_repository_lock_wait{30000};
    /// Retry spacing bounds cancellation latency while avoiding a hot poll loop under process contention.
    static constexpr std::chrono::milliseconds repository_lock_retry_interval{5};
#if defined(_WIN32)
    /// Bounded backend category used to distinguish the native locking primitive in lifecycle telemetry.
    static constexpr std::string_view repository_lock_backend{"windows_lockfileex"};
#else
    /// Bounded backend category used to distinguish the native locking primitive in lifecycle telemetry.
    static constexpr std::string_view repository_lock_backend{"posix_flock"};
#endif

    /// Converts a monotonic elapsed duration to the bounded signed representation used by telemetry.
    /// @param started Time point captured immediately before the measured repository stage.
    /// @return Nonnegative whole milliseconds, saturated at the largest signed 64-bit value.
    [[nodiscard]] static std::int64_t elapsed_milliseconds(
        std::chrono::steady_clock::time_point started) noexcept {
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - started).count();
        return static_cast<std::int64_t>(std::clamp<std::int64_t>(
            static_cast<std::int64_t>(elapsed), 0, std::numeric_limits<std::int64_t>::max()));
    }

    /// Owns the kernel lock for one repository operation so every process sees a serialized quota/file transition.
    /// Windows releases the byte-range lock and POSIX releases flock ownership automatically after process exit.
    class CrossProcessRepositoryLock final {
    public:
        /// Releases the operating-system lock and handle after the repository operation leaves its critical section.
        ~CrossProcessRepositoryLock() {
            release();
        }

        /// Disallows a second owner for the same native byte-range lock.
        CrossProcessRepositoryLock(const CrossProcessRepositoryLock&) = delete;
        /// Disallows copy assignment because it could unlock a repository region twice.
        CrossProcessRepositoryLock& operator=(const CrossProcessRepositoryLock&) = delete;

        /// Transfers ownership of the already acquired kernel lock into a Result value.
        /// @param other Lock guard whose native handle and measured wait must move to the new owner.
        CrossProcessRepositoryLock(CrossProcessRepositoryLock&& other) noexcept
            : attempts_(other.attempts_), wait_milliseconds_(other.wait_milliseconds_) {
#if defined(_WIN32)
            handle_ = std::exchange(other.handle_, INVALID_HANDLE_VALUE);
            overlapped_ = other.overlapped_;
#else
            descriptor_ = std::exchange(other.descriptor_, -1);
#endif
            locked_ = std::exchange(other.locked_, false);
        }

        /// Transfers a lock guard after releasing any repository lock already owned by this instance.
        /// @param other Lock guard whose native handle and measured wait become owned by this instance.
        /// @return This lock guard after the transfer.
        CrossProcessRepositoryLock& operator=(CrossProcessRepositoryLock&& other) noexcept {
            if (this == &other)
                return *this;
            release();
#if defined(_WIN32)
            handle_ = std::exchange(other.handle_, INVALID_HANDLE_VALUE);
            overlapped_ = other.overlapped_;
#else
            descriptor_ = std::exchange(other.descriptor_, -1);
#endif
            locked_ = std::exchange(other.locked_, false);
            attempts_ = other.attempts_;
            wait_milliseconds_ = other.wait_milliseconds_;
            return *this;
        }

        /// Acquires shared or exclusive access to one repository lock file with cancellation and a bounded wait.
        /// @param path Lock file below an already-created repository root; its contents are never interpreted.
        /// @param exclusive True for publish/erase; false lets independent process readers share the native lock.
        /// @param cancellation_probe Optional nonblocking probe used only while another process owns the native lock.
        /// @return A movable guard that keeps the lock until destruction, with wait and retry measurements.
        /// @errors Returns cancelled for requested cancellation, invalid_argument for a throwing probe, and
        ///         resource_unavailable for native file/lock failures or the 30-second wait ceiling.
        [[nodiscard]] static recode::core::Result<CrossProcessRepositoryLock> acquire(
            const std::filesystem::path& path, bool exclusive,
            const std::function<recode::core::Result<bool>()>& cancellation_probe) {
            using recode::core::DiagnosticCode;
            using recode::core::Error;
#if defined(_WIN32)
            HANDLE handle = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE,
                                        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                                        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
            if (handle == INVALID_HANDLE_VALUE)
                return std::unexpected(storage_error("Semantic snapshot repository lock file could not be opened"));

            FILE_ATTRIBUTE_TAG_INFO file_information{};
            if (!GetFileInformationByHandleEx(handle, FileAttributeTagInfo, &file_information,
                                              sizeof(file_information)) ||
                (file_information.FileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0U) {
                CloseHandle(handle);
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument,
                    "Semantic snapshot repository lock path is not a regular file"));
            }
#else
            int open_flags = O_CREAT | O_RDWR;
#ifdef O_CLOEXEC
            open_flags |= O_CLOEXEC;
#endif
#ifdef O_NOFOLLOW
            open_flags |= O_NOFOLLOW;
#endif
            const int descriptor = ::open(path.c_str(), open_flags, S_IRUSR | S_IWUSR);
            if (descriptor < 0)
                return std::unexpected(storage_error("Semantic snapshot repository lock file could not be opened"));

            struct stat file_information {};
            struct stat path_information {};
            if (::fstat(descriptor, &file_information) != 0 || !S_ISREG(file_information.st_mode) ||
                ::lstat(path.c_str(), &path_information) != 0 || !S_ISREG(path_information.st_mode) ||
                file_information.st_dev != path_information.st_dev ||
                file_information.st_ino != path_information.st_ino) {
                ::close(descriptor);
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument,
                    "Semantic snapshot repository lock path is not a regular file"));
            }
#endif

            const auto started = std::chrono::steady_clock::now();
            std::uint64_t attempts{};
#if defined(_WIN32)
            OVERLAPPED overlapped{};
#endif
            while (true) {
                if (attempts != std::numeric_limits<std::uint64_t>::max())
                    ++attempts;
#if defined(_WIN32)
                const DWORD lock_flags = LOCKFILE_FAIL_IMMEDIATELY |
                                         (exclusive ? LOCKFILE_EXCLUSIVE_LOCK : 0U);
                if (LockFileEx(handle, lock_flags, 0U, 1U, 0U, &overlapped)) {
                    return CrossProcessRepositoryLock{handle, overlapped, attempts,
                                                       elapsed_milliseconds(started)};
                }
                const DWORD lock_error = GetLastError();
                if (lock_error != ERROR_LOCK_VIOLATION) {
                    CloseHandle(handle);
                    return std::unexpected(storage_error(
                        "Semantic snapshot repository cross-process lock could not be acquired"));
                }
#else
                const int lock_operation = (exclusive ? LOCK_EX : LOCK_SH) | LOCK_NB;
                if (::flock(descriptor, lock_operation) == 0)
                    return CrossProcessRepositoryLock{descriptor, attempts, elapsed_milliseconds(started)};
                const int lock_error = errno;
                const bool lock_is_busy = lock_error == EWOULDBLOCK || lock_error == EAGAIN || lock_error == EINTR;
                if (!lock_is_busy) {
                    ::close(descriptor);
                    return std::unexpected(storage_error(
                        "Semantic snapshot repository cross-process lock could not be acquired"));
                }
#endif

                if (cancellation_probe) {
                    const auto cancelled = cancellation_probe();
                    if (!cancelled) {
#if defined(_WIN32)
                        CloseHandle(handle);
#else
                        ::close(descriptor);
#endif
                        return std::unexpected(cancelled.error());
                    }
                    if (*cancelled) {
#if defined(_WIN32)
                        CloseHandle(handle);
#else
                        ::close(descriptor);
#endif
                        return std::unexpected(Error::make(
                            DiagnosticCode::cancelled,
                            "Semantic snapshot operation was cancelled while waiting for the repository lock"));
                    }
                }
                if (std::chrono::steady_clock::now() - started >= maximum_repository_lock_wait) {
#if defined(_WIN32)
                    CloseHandle(handle);
#else
                    ::close(descriptor);
#endif
                    return std::unexpected(Error::make(
                        DiagnosticCode::resource_unavailable,
                        "Semantic snapshot repository lock wait exceeded its bounded deadline",
                        "Retry after other snapshot-store operations finish or move the repository to responsive local storage."));
                }
                std::this_thread::sleep_for(repository_lock_retry_interval);
            }
        }

        /// Returns the number of nonblocking native lock attempts made before acquisition.
        /// @return Bounded unsigned attempt counter for telemetry.
        [[nodiscard]] std::uint64_t attempts() const noexcept { return attempts_; }

        /// Returns the whole-millisecond delay spent waiting for another process to leave the repository.
        /// @return Nonnegative wait duration bounded by the repository-lock timeout.
        [[nodiscard]] std::int64_t wait_milliseconds() const noexcept { return wait_milliseconds_; }

    private:
        /// Creates a Windows guard only after LockFileEx has acquired the requested byte range.
        /// @param handle Valid open handle to the lock file.
        /// @param overlapped Byte range state accepted by the successful LockFileEx call.
        /// @param attempts Number of acquisition attempts including the successful attempt.
        /// @param wait_milliseconds Whole-millisecond acquisition duration.
#if defined(_WIN32)
        CrossProcessRepositoryLock(HANDLE handle, OVERLAPPED overlapped, std::uint64_t attempts,
                                  std::int64_t wait_milliseconds) noexcept
            : handle_(handle), overlapped_(overlapped), locked_(true), attempts_(attempts),
              wait_milliseconds_(wait_milliseconds) {}
#else
        /// Creates a POSIX guard only after flock has acquired the lock file's shared or exclusive lock.
        /// @param descriptor Valid open descriptor whose flock ownership is retained by this guard.
        /// @param attempts Number of nonblocking acquisition attempts including the successful attempt.
        /// @param wait_milliseconds Whole-millisecond acquisition duration.
        CrossProcessRepositoryLock(int descriptor, std::uint64_t attempts,
                                  std::int64_t wait_milliseconds) noexcept
            : descriptor_(descriptor), locked_(true), attempts_(attempts),
              wait_milliseconds_(wait_milliseconds) {}
#endif

        /// Releases native state during move assignment before another process-local owner is transferred in.
        void release() noexcept {
#if defined(_WIN32)
            if (handle_ == INVALID_HANDLE_VALUE)
                return;
            if (locked_)
                UnlockFileEx(handle_, 0U, 1U, 0U, &overlapped_);
            CloseHandle(handle_);
            handle_ = INVALID_HANDLE_VALUE;
#else
            if (descriptor_ < 0)
                return;
            if (locked_)
                static_cast<void>(::flock(descriptor_, LOCK_UN));
            static_cast<void>(::close(descriptor_));
            descriptor_ = -1;
#endif
            locked_ = false;
        }

        /// Open kernel handle retained for the lifetime of the critical section.
#if defined(_WIN32)
        HANDLE handle_{INVALID_HANDLE_VALUE};
        /// Native byte-range descriptor paired with handle_ for lock and unlock.
        OVERLAPPED overlapped_{};
#else
        /// Open descriptor retained for the lifetime of the POSIX flock critical section.
        int descriptor_{-1};
#endif
        /// Distinguishes a successfully locked guard from a handle opened during an error path.
        bool locked_{};
        /// Number of acquisition attempts recorded for bounded telemetry.
        std::uint64_t attempts_{};
        /// Whole milliseconds spent waiting for the operating-system byte range.
        std::int64_t wait_milliseconds_{};
    };

    /// Checks that configured limits preserve the codec's bounded snapshot contract.
    /// @return True when the per-generation limit is within the codec maximum and both configured budgets are nonzero.
    [[nodiscard]] bool limits_are_valid() const noexcept {
        return limits_.maximum_snapshot_bytes > 0U &&
               limits_.maximum_snapshot_bytes <= maximum_supported_snapshot_bytes &&
               limits_.maximum_store_bytes > 0U &&
               limits_.maximum_store_bytes <=
                   static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
    }

    /// Validates the fixed locator grammar before using caller data in any filesystem path.
    /// @param locator Untrusted artifact identifier supplied to load or erase.
    /// @return True only for the versioned prefix followed by exactly 64 lowercase hexadecimal digits.
    [[nodiscard]] static bool is_valid_locator(std::string_view locator) noexcept {
        constexpr std::string_view prefix{"psm-snapshot-sha256-v1-"};
        if (!locator.starts_with(prefix) || locator.size() != prefix.size() + 64U)
            return false;
        return std::ranges::all_of(locator.substr(prefix.size()), [](char character) {
            return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
        });
    }

    /// Derives a process-independent locator from the complete encoded bytes rather than semantic model ID alone.
    /// @param encoded_snapshot Exact portable bytes being published or just read.
    /// @return Versioned lower-case SHA-256 identity for this immutable byte sequence.
    [[nodiscard]] static std::string make_snapshot_locator(std::string_view encoded_snapshot) {
        return "psm-snapshot-sha256-v1-" + recode::core::sha256_digest_hex(encoded_snapshot);
    }

    /// Hashes one bounded scratch file incrementally so store publication does not rematerialize the encoded artifact.
    /// @param path Regular repository-owned file whose exact bytes define the locator.
    /// @param expected_bytes File length measured while the exclusive repository lock is held.
    /// @param cancellation_probe Optional checked probe used between fixed-size reads.
    /// @return Versioned content locator for exactly expected_bytes bytes.
    /// @errors Returns cancelled when requested, invalid_argument when the probe throws, and resource_unavailable for
    ///         open/read/length/digest failures.
    [[nodiscard]] static recode::core::Result<std::string> make_snapshot_locator_from_file(
        const std::filesystem::path& path, std::uint64_t expected_bytes,
        const std::function<recode::core::Result<bool>()>& cancellation_probe) {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        using recode::core::Result;
        constexpr std::size_t chunk_bytes = 64U * 1024U;
        if (expected_bytes == 0U)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "An empty semantic snapshot cannot be hashed"));
        std::ifstream input{path, std::ios::binary};
        if (!input)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic snapshot file could not be opened for hashing"));
        try {
            recode::core::Sha256DigestBuilder digest;
            std::array<char, chunk_bytes> chunk{};
            std::uint64_t remaining = expected_bytes;
            while (remaining != 0U) {
                if (cancellation_probe) {
                    auto cancelled = cancellation_probe();
                    if (!cancelled)
                        return std::unexpected(cancelled.error());
                    if (*cancelled)
                        return std::unexpected(Error::make(DiagnosticCode::cancelled,
                                                           "Semantic snapshot hashing was cancelled"));
                }
                const auto requested = static_cast<std::streamsize>(
                    std::min<std::uint64_t>(remaining, static_cast<std::uint64_t>(chunk.size())));
                input.read(chunk.data(), requested);
                const auto received = input.gcount();
                if (received != requested || input.bad())
                    return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                       "Semantic snapshot file changed or failed during hashing"));
                digest.update(std::string_view{chunk.data(), static_cast<std::size_t>(received)});
                remaining -= static_cast<std::uint64_t>(received);
            }
            if (input.peek() != std::char_traits<char>::eof() || input.bad())
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "Semantic snapshot file length changed during hashing"));
            return "psm-snapshot-sha256-v1-" + digest.finish();
        } catch (const std::exception&) {
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic snapshot digest could not be computed"));
        } catch (...) {
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic snapshot digest failed unexpectedly"));
        }
    }

    /// Compares two already hashed artifacts without reading either complete snapshot into memory.
    /// @param left_path First repository-owned artifact.
    /// @param right_path Second repository-owned artifact.
    /// @param left_bytes Measured first artifact size.
    /// @param right_bytes Measured second artifact size.
    /// @param cancellation_probe Optional checked probe used between fixed-size reads.
    /// @return True only when both exact byte sequences have equal lengths and contents.
    /// @errors Returns cancelled when requested, invalid_argument when the probe throws, and resource_unavailable for
    ///         open/read/length failures.
    [[nodiscard]] static recode::core::Result<bool> snapshot_files_equal(
        const std::filesystem::path& left_path, const std::filesystem::path& right_path,
        std::uint64_t left_bytes, std::uint64_t right_bytes,
        const std::function<recode::core::Result<bool>()>& cancellation_probe) {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        using recode::core::Result;
        constexpr std::size_t chunk_bytes = 64U * 1024U;
        if (left_bytes != right_bytes)
            return false;
        std::ifstream left{left_path, std::ios::binary};
        std::ifstream right{right_path, std::ios::binary};
        if (!left || !right)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic snapshot file could not be opened for collision comparison"));
        std::array<char, chunk_bytes> left_chunk{};
        std::array<char, chunk_bytes> right_chunk{};
        std::uint64_t remaining = left_bytes;
        while (remaining != 0U) {
            if (cancellation_probe) {
                auto cancelled = cancellation_probe();
                if (!cancelled)
                    return std::unexpected(cancelled.error());
                if (*cancelled)
                    return std::unexpected(Error::make(DiagnosticCode::cancelled,
                                                       "Semantic snapshot collision comparison was cancelled"));
            }
            const auto requested = static_cast<std::streamsize>(
                std::min<std::uint64_t>(remaining, static_cast<std::uint64_t>(left_chunk.size())));
            left.read(left_chunk.data(), requested);
            right.read(right_chunk.data(), requested);
            if (left.gcount() != requested || right.gcount() != requested || left.bad() || right.bad())
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "Semantic snapshot file changed during collision comparison"));
            if (!std::equal(left_chunk.begin(), left_chunk.begin() + requested, right_chunk.begin()))
                return false;
            remaining -= static_cast<std::uint64_t>(requested);
        }
        if (left.peek() != std::char_traits<char>::eof() || right.peek() != std::char_traits<char>::eof() ||
            left.bad() || right.bad())
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic snapshot file length changed during collision comparison"));
        return true;
    }

    /// Invokes one nonblocking cancellation probe and translates callback exceptions into a typed caller error.
    /// @param probe Optional caller-owned cancellation function; an empty function means publication may continue.
    /// @return True when cancellation was requested, false when absent or not requested.
    /// @errors Returns invalid_argument when the supplied callback throws, without exposing exception text.
    [[nodiscard]] static recode::core::Result<bool> query_cancellation(
        const std::function<bool()>& probe) {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        if (!probe)
            return false;
        try {
            return probe();
        } catch (const std::exception&) {
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic snapshot cancellation probe threw an exception"));
        } catch (...) {
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic snapshot cancellation probe failed unexpectedly"));
        }
    }

    /// Resolves one already validated locator beneath the repository root.
    /// @param locator Locator checked by is_valid_locator before this helper is called.
    /// @return The generation directory whose existence is the atomic publication marker.
    [[nodiscard]] std::filesystem::path generation_directory(std::string_view locator) const {
        return root_directory_ / std::string{locator};
    }

    /// Derives a safe, deterministic staging basename that is also persisted in the crash journal.
    /// @param locator Validated content locator used as the unique operation key under the exclusive store lock.
    /// @return Repository-relative `.pending-<locator>` directory name with no caller-controlled path separators.
    [[nodiscard]] static std::string staging_directory_name(std::string_view locator) {
        return ".pending-" + std::string{locator};
    }

    /// Creates the journal-named staging directory beside its final generation so recovery can find it after a crash.
    /// @param locator Valid locator whose repository lock makes its deterministic temporary name exclusive.
    /// @return A created staging directory or a typed storage error when the path already exists or cannot be created.
    /// @errors Returns resource_unavailable when the repository cannot create its recorded staging directory.
    [[nodiscard]] recode::core::Result<std::filesystem::path> create_staging_directory(
        std::string_view locator) const {
#if defined(RECODE_CLASS_RECOVERY_TESTING)
        if (test_fault_point_ == TestFaultPoint::staging_directory_creation)
            return std::unexpected(storage_error("Injected semantic snapshot staging-directory ENOSPC failure"));
#endif
        const auto staging = root_directory_ / staging_directory_name(locator);
        std::error_code filesystem_error;
        if (std::filesystem::create_directory(staging, filesystem_error))
            return staging;
        return std::unexpected(storage_error(filesystem_error
                                                 ? "Semantic snapshot staging directory could not be created"
                                                 : "Journal-named semantic snapshot staging directory already exists"));
    }

    /// Removes a failed staging tree without replacing the primary publication diagnostic.
    /// @param staging_directory Temporary directory owned by the current publish operation.
    /// @return True when the staging path is absent after cleanup; false when storage left residue behind.
    bool discard_staging_directory(const std::filesystem::path& staging_directory) const noexcept {
        std::error_code filesystem_error;
        std::filesystem::remove_all(staging_directory, filesystem_error);
        if (filesystem_error)
            return false;
        return !std::filesystem::exists(staging_directory, filesystem_error) && !filesystem_error;
    }

    /// Reads a regular snapshot file only after rejecting links, empty artifacts, and oversized content.
    /// @param path Snapshot path beneath a previously validated generation directory.
    /// @param maximum_bytes Per-generation cap selected by the caller.
    /// @return Complete encoded bytes or a sanitized storage/size diagnostic.
    /// @errors Returns resource_unavailable for a missing or unreadable artifact and invalid_argument for invalid
    ///         stored size or file type.
    [[nodiscard]] static recode::core::Result<std::string> read_snapshot_file(
        const std::filesystem::path& path, std::size_t maximum_bytes) {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        std::error_code filesystem_error;
        const auto status = std::filesystem::symlink_status(path, filesystem_error);
        if (filesystem_error || !std::filesystem::exists(status))
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic snapshot generation is unavailable",
                                               "Restore the selected immutable snapshot artifact or rebuild its generation."));
        if (!std::filesystem::is_regular_file(status))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic snapshot artifact is not a regular file"));
        const auto size = std::filesystem::file_size(path, filesystem_error);
        if (filesystem_error)
            return std::unexpected(storage_error("Semantic snapshot artifact size could not be read"));
        if (size == 0U || size > maximum_bytes)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic snapshot artifact has an invalid byte length"));

        std::ifstream input{path, std::ios::binary | std::ios::in};
        if (!input)
            return std::unexpected(storage_error("Semantic snapshot artifact could not be opened"));
        std::string encoded(static_cast<std::size_t>(size), '\0');
        input.read(encoded.data(), static_cast<std::streamsize>(encoded.size()));
        if (!input || static_cast<std::size_t>(input.gcount()) != encoded.size() ||
            input.peek() != std::char_traits<char>::eof())
            return std::unexpected(storage_error("Semantic snapshot artifact could not be read completely"));
        return encoded;
    }

    /// Bounds unsigned byte counts before attaching them to OpenTelemetry's signed integer attributes.
    /// @param bytes Exact byte count from a capped file, configured budget, or request.
    /// @return The same count when representable as int64, otherwise the largest nonnegative int64 value.
    [[nodiscard]] static std::int64_t byte_attribute(std::uint64_t bytes) noexcept {
        return static_cast<std::int64_t>(std::min<std::uint64_t>(
            bytes, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())));
    }

    /// Creates a sanitized storage failure that avoids exposing local filesystem paths in API or telemetry output.
    /// @param message Bounded operation-level description safe for callers and diagnostic logs.
    /// @return Resource-unavailable diagnostic with remediation guidance.
    [[nodiscard]] static recode::core::Error storage_error(std::string message) {
        return recode::core::Error::make(recode::core::DiagnosticCode::resource_unavailable,
                                         std::move(message),
                                         "Check that the configured semantic snapshot directory is writable and has sufficient free space.");
    }

    /// Caller-selected storage location; it is never inferred from environment variables or the process directory.
    std::filesystem::path root_directory_;
    /// Immutable byte bounds enforced on every repository operation.
    recode::core::contracts::SemanticSnapshotStoreLimits limits_;
    /// O(1) persistent quota/accounting and a crash journal for transitions in the generation tree.
    SemanticSnapshotQuotaLedger quota_ledger_;
#if defined(RECODE_CLASS_RECOVERY_TESTING)
    /// Narrow deterministic fault seam for rollback tests; disabled in all default/production constructions.
    TestFaultPoint test_fault_point_{TestFaultPoint::none};
    /// Optional test-only callback placed after an atomic rename and before the quota ledger is finalized.
    TestAfterAtomicPublishHook test_after_atomic_publish_hook_;
#endif
    /// Excludes in-process writers while allowing readers to share access to one immutable repository generation.
    inline static std::shared_mutex repository_mutex_;
};

} // namespace recode::services::class_recovery
