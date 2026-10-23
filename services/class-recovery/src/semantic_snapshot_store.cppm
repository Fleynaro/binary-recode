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
#error "FileSemanticSnapshotStore currently requires the Windows LockFileEx repository lock."
#endif

export module recode.service.class_recovery.snapshot_store;

import std;
import recode.core.contracts.class_recovery;
import recode.core.diagnostics;
import recode.core.hypothesis;
import recode.runtime.telemetry;

export namespace recode::services::class_recovery {

namespace telemetry = recode::runtime::telemetry;

/// Persists immutable encoded PSM snapshots under content-addressed generation directories.
/// The codec remains authoritative for semantic schema validation; this class enforces byte limits, stable artifact
/// identity, atomic visibility, bounded disk usage, and corruption detection without retaining graph bodies.
class FileSemanticSnapshotStore final : public recode::core::contracts::ISemanticSnapshotStore {
public:
    /// Creates a filesystem-backed snapshot repository rooted at the caller-selected directory.
    /// @param root_directory Dedicated repository directory that the caller owns and may retain independently of PSMs.
    /// @param limits Maximum encoded record and aggregate committed/staging bytes; both limits must be nonzero.
    /// @pre The root must be writable for publication; operations sharing this root are coordinated across processes.
    /// @post No directory is created until the first successful publication attempt.
    explicit FileSemanticSnapshotStore(std::filesystem::path root_directory,
                                       recode::core::contracts::SemanticSnapshotStoreLimits limits = {})
        : root_directory_(std::move(root_directory)), limits_(limits) {}

    /// Writes a bounded snapshot into a staging directory and atomically publishes its immutable locator directory.
    /// @param encoded_snapshot Versioned bytes previously returned by IClassRecoveryService::encode_snapshot.
    /// @param is_cancelled Optional nonblocking probe checked before mutation, during quota enumeration, and before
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
        span.attribute("class_recovery.snapshot_store.repository_lock_exclusive", true);
        auto locked_cancellation = check_cancellation("cancelled_after_repository_lock");
        if (!locked_cancellation) {
            span.attribute("class_recovery.snapshot_store.cancellation_probe_calls",
                           byte_attribute(cancellation_probe_calls));
            return std::unexpected(locked_cancellation.error());
        }

        const auto destination = generation_directory(locator);
        const bool destination_exists = std::filesystem::exists(destination, filesystem_error);
        if (filesystem_error) {
            auto error = storage_error("Semantic snapshot generation could not be inspected");
            span.fail(error, "inspect_generation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                      error);
            return std::unexpected(std::move(error));
        }
        if (destination_exists) {
            auto existing = read_snapshot_file(destination / snapshot_file_name, limits_.maximum_snapshot_bytes);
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

        auto repository_bytes = measure_repository_bytes(cancellation_probe);
        if (!repository_bytes) {
            const bool cancelled = repository_bytes.error().code == DiagnosticCode::cancelled;
            const auto stage = cancelled ? "cancelled_during_repository_measurement" : "measure_repository";
            span.fail(repository_bytes.error(), stage);
            span.attribute("class_recovery.snapshot_store.cancellation_probe_calls",
                           byte_attribute(cancellation_probe_calls));
            telemetry::log_diagnostic(cancelled ? telemetry::Severity::info : telemetry::Severity::warning,
                                      "class_recovery", "snapshot_store_publish", repository_bytes.error());
            return std::unexpected(repository_bytes.error());
        }
        span.attribute("class_recovery.snapshot_store.repository_bytes_before", byte_attribute(*repository_bytes));
        span.attribute("class_recovery.snapshot_store.repository_byte_limit",
                       byte_attribute(limits_.maximum_store_bytes));
        if (*repository_bytes > limits_.maximum_store_bytes ||
            encoded_snapshot.size() > limits_.maximum_store_bytes - *repository_bytes) {
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Semantic snapshot repository exceeds its configured disk budget",
                                     "Increase the repository limit or erase obsolete immutable snapshot generations.");
            span.fail(error, "repository_budget_exceeded");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                      error);
            return std::unexpected(std::move(error));
        }

        auto budget_cancellation = check_cancellation("cancelled_after_repository_measurement");
        if (!budget_cancellation) {
            span.attribute("class_recovery.snapshot_store.cancellation_probe_calls",
                           byte_attribute(cancellation_probe_calls));
            return std::unexpected(budget_cancellation.error());
        }

        auto staging = create_staging_directory(locator);
        if (!staging) {
            span.fail(staging.error(), "create_staging_generation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                      staging.error());
            return std::unexpected(staging.error());
        }
        const auto staging_file = *staging / snapshot_file_name;
        {
            std::ofstream output{staging_file, std::ios::binary | std::ios::out | std::ios::trunc};
            if (!output) {
                discard_staging_directory(*staging);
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
                discard_staging_directory(*staging);
                auto error = storage_error("Semantic snapshot staging file could not be flushed");
                span.fail(error, "flush_staging_snapshot");
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                          error);
                return std::unexpected(std::move(error));
            }
            output.close();
            if (!output) {
                discard_staging_directory(*staging);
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
            const bool staging_discarded = discard_staging_directory(*staging);
            span.attribute("class_recovery.snapshot_store.staging_discarded", staging_discarded);
            if (!staging_discarded) {
                span.attribute("class_recovery.snapshot_store.staging_cleanup_failed", true);
                const auto cleanup_error = storage_error(
                    "Cancelled semantic snapshot staging directory could not be removed");
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery",
                                          "snapshot_store_cancel_cleanup", cleanup_error);
            }
            span.attribute("class_recovery.snapshot_store.cancellation_probe_calls",
                           byte_attribute(cancellation_probe_calls));
            return std::unexpected(precommit_cancellation.error());
        }

        // The generation directory appears only after its complete snapshot file has been closed successfully.
        std::filesystem::rename(*staging, destination, filesystem_error);
        if (filesystem_error) {
            const bool raced_generation_exists = std::filesystem::exists(destination, filesystem_error);
            if (raced_generation_exists && !filesystem_error) {
                auto existing = read_snapshot_file(destination / snapshot_file_name,
                                                   limits_.maximum_snapshot_bytes);
                discard_staging_directory(*staging);
                if (existing && *existing == encoded_snapshot) {
                    span.attribute("class_recovery.snapshot_store.generation_reused", true);
                    span.result("ok");
                    return locator;
                }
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
            discard_staging_directory(*staging);
            auto error = storage_error("Semantic snapshot generation could not be published atomically");
            span.fail(error, "publish_generation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_publish",
                                      error);
            return std::unexpected(std::move(error));
        }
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

        std::shared_lock lock{repository_mutex_};
        std::error_code root_error;
        const bool root_exists = std::filesystem::exists(root_directory_, root_error);
        if (root_error) {
            auto error = storage_error("Semantic snapshot repository could not be inspected");
            span.fail(error, "inspect_repository");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_load", error);
            return std::unexpected(std::move(error));
        }
        if (root_exists) {
            const auto process_lock_started = std::chrono::steady_clock::now();
            auto process_lock = CrossProcessRepositoryLock::acquire(
                root_directory_ / repository_lock_file_name, false, {});
            if (!process_lock) {
                span.fail(process_lock.error(), "acquire_repository_lock");
                span.attribute("class_recovery.snapshot_store.repository_lock_wait_ms",
                               elapsed_milliseconds(process_lock_started));
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_load",
                                          process_lock.error());
                return std::unexpected(process_lock.error());
            }
            span.attribute("class_recovery.snapshot_store.repository_lock_wait_ms",
                           static_cast<std::int64_t>(process_lock->wait_milliseconds()));
            span.attribute("class_recovery.snapshot_store.repository_lock_attempts",
                           static_cast<std::int64_t>(process_lock->attempts()));
            span.attribute("class_recovery.snapshot_store.cross_process_lock_acquired", true);
            span.attribute("class_recovery.snapshot_store.repository_lock_exclusive", false);
            auto encoded = read_snapshot_file(generation_directory(locator) / snapshot_file_name,
                                              limits_.maximum_snapshot_bytes);
            if (!encoded) {
                span.fail(encoded.error(), "read_snapshot");
                telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_load",
                                          encoded.error());
                return std::unexpected(encoded.error());
            }
            if (make_snapshot_locator(*encoded) != locator) {
                auto error = Error::make(DiagnosticCode::parse_failure,
                                         "Stored semantic snapshot bytes do not match their content locator",
                                         "Restore the immutable artifact from a verified snapshot backup.");
                span.fail(error, "snapshot_digest_mismatch");
                telemetry::log_diagnostic(telemetry::Severity::error, "class_recovery", "snapshot_store_load", error);
                return std::unexpected(std::move(error));
            }
            span.attribute("class_recovery.snapshot_store.snapshot_bytes", byte_attribute(encoded->size()));
            span.result("ok");
            telemetry::log(telemetry::Severity::debug, "class_recovery", "Loaded semantic snapshot generation",
                           std::array{telemetry::Field{"snapshot_bytes", byte_attribute(encoded->size())},
                                      telemetry::Field{"integrity_verified", true}});
            return encoded;
        }
        auto encoded = read_snapshot_file(generation_directory(locator) / snapshot_file_name,
                                          limits_.maximum_snapshot_bytes);
        if (!encoded) {
            span.fail(encoded.error(), "read_snapshot");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_load",
                                      encoded.error());
            return std::unexpected(encoded.error());
        }
        if (make_snapshot_locator(*encoded) != locator) {
            auto error = Error::make(DiagnosticCode::parse_failure,
                                     "Stored semantic snapshot bytes do not match their content locator",
                                     "Restore the immutable artifact from a verified snapshot backup.");
            span.fail(error, "snapshot_digest_mismatch");
            telemetry::log_diagnostic(telemetry::Severity::error, "class_recovery", "snapshot_store_load", error);
            return std::unexpected(std::move(error));
        }
        span.attribute("class_recovery.snapshot_store.snapshot_bytes", byte_attribute(encoded->size()));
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
        std::optional<CrossProcessRepositoryLock> process_lock;
        if (root_exists) {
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
            process_lock.emplace(std::move(*acquired_lock));
            span.attribute("class_recovery.snapshot_store.repository_lock_wait_ms",
                           static_cast<std::int64_t>(process_lock->wait_milliseconds()));
            span.attribute("class_recovery.snapshot_store.repository_lock_attempts",
                           static_cast<std::int64_t>(process_lock->attempts()));
            span.attribute("class_recovery.snapshot_store.cross_process_lock_acquired", true);
            span.attribute("class_recovery.snapshot_store.repository_lock_exclusive", true);
        }
        std::error_code filesystem_error;
        std::filesystem::remove_all(generation_directory(locator), filesystem_error);
        if (filesystem_error) {
            auto error = storage_error("Semantic snapshot generation could not be removed");
            span.fail(error, "erase_generation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "snapshot_store_erase", error);
            return std::unexpected(std::move(error));
        }
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "class_recovery", "Removed immutable semantic snapshot generation",
                       std::array{telemetry::Field{"locator_scheme", std::string{"sha256-v1"}}});
        return {};
    }

private:
    /// Names the canonical payload file that is visible only inside a committed generation directory.
    static constexpr std::string_view snapshot_file_name{"snapshot.psm"};
    /// Keeps the configured artifact limit no larger than the codec's current portable JSON bound.
    static constexpr std::size_t maximum_supported_snapshot_bytes{256U * 1024U * 1024U};
    /// A zero-length lock file gives Windows a stable byte range for kernel-managed cross-process exclusion.
    static constexpr std::string_view repository_lock_file_name{".semantic-snapshot-store.lock"};
    /// Waits are bounded so a terminated or wedged peer cannot stall repository callers forever.
    static constexpr std::chrono::milliseconds maximum_repository_lock_wait{30000};
    /// Retry spacing bounds cancellation latency while avoiding a hot poll loop under process contention.
    static constexpr std::chrono::milliseconds repository_lock_retry_interval{5};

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
    /// The process releases this byte-range lock automatically if it exits unexpectedly, avoiding stale lock files.
    class CrossProcessRepositoryLock final {
    public:
        /// Releases the operating-system lock and handle after the repository operation leaves its critical section.
        ~CrossProcessRepositoryLock() {
            if (handle_ == INVALID_HANDLE_VALUE)
                return;
            if (locked_)
                UnlockFileEx(handle_, 0U, 1U, 0U, &overlapped_);
            CloseHandle(handle_);
        }

        /// Disallows a second owner for the same native byte-range lock.
        CrossProcessRepositoryLock(const CrossProcessRepositoryLock&) = delete;
        /// Disallows copy assignment because it could unlock a repository region twice.
        CrossProcessRepositoryLock& operator=(const CrossProcessRepositoryLock&) = delete;

        /// Transfers ownership of the already acquired kernel lock into a Result value.
        /// @param other Lock guard whose native handle and measured wait must move to the new owner.
        CrossProcessRepositoryLock(CrossProcessRepositoryLock&& other) noexcept
            : handle_(std::exchange(other.handle_, INVALID_HANDLE_VALUE)), overlapped_(other.overlapped_),
              locked_(std::exchange(other.locked_, false)), attempts_(other.attempts_),
              wait_milliseconds_(other.wait_milliseconds_) {}

        /// Transfers a lock guard after releasing any repository lock already owned by this instance.
        /// @param other Lock guard whose native handle and measured wait become owned by this instance.
        /// @return This lock guard after the transfer.
        CrossProcessRepositoryLock& operator=(CrossProcessRepositoryLock&& other) noexcept {
            if (this == &other)
                return *this;
            release();
            handle_ = std::exchange(other.handle_, INVALID_HANDLE_VALUE);
            overlapped_ = other.overlapped_;
            locked_ = std::exchange(other.locked_, false);
            attempts_ = other.attempts_;
            wait_milliseconds_ = other.wait_milliseconds_;
            return *this;
        }

        /// Acquires shared or exclusive access to one repository lock file with cancellation and a bounded wait.
        /// @param path Lock file below an already-created repository root; its contents are never interpreted.
        /// @param exclusive True for publish/erase; false lets independent process readers share the byte range.
        /// @param cancellation_probe Optional nonblocking probe used only while another process owns the byte range.
        /// @return A movable guard that keeps the lock until destruction, with wait and retry measurements.
        /// @errors Returns cancelled for requested cancellation, invalid_argument for a throwing probe, and
        ///         resource_unavailable for native file/lock failures or the 30-second wait ceiling.
        [[nodiscard]] static recode::core::Result<CrossProcessRepositoryLock> acquire(
            const std::filesystem::path& path, bool exclusive,
            const std::function<recode::core::Result<bool>()>& cancellation_probe) {
            using recode::core::DiagnosticCode;
            using recode::core::Error;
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

            const auto started = std::chrono::steady_clock::now();
            std::uint64_t attempts{};
            OVERLAPPED overlapped{};
            while (true) {
                if (attempts != std::numeric_limits<std::uint64_t>::max())
                    ++attempts;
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

                if (cancellation_probe) {
                    const auto cancelled = cancellation_probe();
                    if (!cancelled) {
                        CloseHandle(handle);
                        return std::unexpected(cancelled.error());
                    }
                    if (*cancelled) {
                        CloseHandle(handle);
                        return std::unexpected(Error::make(
                            DiagnosticCode::cancelled,
                            "Semantic snapshot operation was cancelled while waiting for the repository lock"));
                    }
                }
                if (std::chrono::steady_clock::now() - started >= maximum_repository_lock_wait) {
                    CloseHandle(handle);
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
        /// Creates a guard only after LockFileEx has acquired the requested byte range.
        /// @param handle Valid open handle to the lock file.
        /// @param overlapped Byte range state accepted by the successful LockFileEx call.
        /// @param attempts Number of acquisition attempts including the successful attempt.
        /// @param wait_milliseconds Whole-millisecond acquisition duration.
        CrossProcessRepositoryLock(HANDLE handle, OVERLAPPED overlapped, std::uint64_t attempts,
                                  std::int64_t wait_milliseconds) noexcept
            : handle_(handle), overlapped_(overlapped), locked_(true), attempts_(attempts),
              wait_milliseconds_(wait_milliseconds) {}

        /// Releases native state during move assignment before another process-local owner is transferred in.
        void release() noexcept {
            if (handle_ == INVALID_HANDLE_VALUE)
                return;
            if (locked_)
                UnlockFileEx(handle_, 0U, 1U, 0U, &overlapped_);
            CloseHandle(handle_);
            handle_ = INVALID_HANDLE_VALUE;
            locked_ = false;
        }

        /// Open kernel handle retained for the lifetime of the critical section.
        HANDLE handle_{INVALID_HANDLE_VALUE};
        /// Native byte-range descriptor paired with handle_ for lock and unlock.
        OVERLAPPED overlapped_{};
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
               limits_.maximum_store_bytes > 0U;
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
        return "psm-snapshot-sha256-v1-" + recode::core::hypothesis_digest_hex(encoded_snapshot);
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

    /// Creates a unique staging directory beside its final generation so rename stays on one filesystem.
    /// @param locator Valid locator that distinguishes simultaneous staging attempts for different contents.
    /// @return A created staging directory, or a typed storage error after bounded collision retries.
    /// @errors Returns resource_unavailable when the repository cannot create a staging directory.
    [[nodiscard]] recode::core::Result<std::filesystem::path> create_staging_directory(
        std::string_view locator) const {
        using recode::core::Error;
        constexpr std::size_t maximum_attempts = 8U;
        for (std::size_t attempt = 0U; attempt < maximum_attempts; ++attempt) {
            const auto sequence = next_temporary_file_.fetch_add(1U, std::memory_order_relaxed);
            const auto ticks = static_cast<std::uint64_t>(
                std::chrono::steady_clock::now().time_since_epoch().count());
            const auto name = ".pending-" + std::string{locator} + "-" + std::to_string(process_nonce()) + "-" +
                              std::to_string(ticks) + "-" + std::to_string(sequence);
            const auto staging = root_directory_ / name;
            std::error_code filesystem_error;
            if (std::filesystem::create_directory(staging, filesystem_error))
                return staging;
            if (filesystem_error)
                return std::unexpected(storage_error("Semantic snapshot staging directory could not be created"));
        }
        return std::unexpected(Error::make(recode::core::DiagnosticCode::resource_unavailable,
                                           "Semantic snapshot staging directory names repeatedly collided"));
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

    /// Measures all regular bytes in the dedicated repository, including leftover staging data after interruption.
    /// @param cancellation_probe Nonblocking wrapper that also counts checks for the publication span.
    /// @return Checked aggregate file size used to enforce maximum_store_bytes before staging another generation.
    /// @errors Returns cancelled when requested, invalid_argument for callback failure or symbolic links, and
    ///         resource_unavailable when enumeration fails or the byte total overflows.
    [[nodiscard]] recode::core::Result<std::uint64_t> measure_repository_bytes(
        const std::function<recode::core::Result<bool>()>& cancellation_probe) const {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        constexpr std::uint64_t cancellation_poll_interval = 256U;
        std::error_code filesystem_error;
        if (!std::filesystem::exists(root_directory_, filesystem_error)) {
            if (filesystem_error)
                return std::unexpected(storage_error("Semantic snapshot repository could not be inspected"));
            return 0U;
        }

        std::uint64_t total{};
        std::uint64_t entries_visited{};
        std::filesystem::recursive_directory_iterator entry{
            root_directory_, std::filesystem::directory_options::none, filesystem_error};
        const std::filesystem::recursive_directory_iterator end;
        if (filesystem_error)
            return std::unexpected(storage_error("Semantic snapshot repository could not be enumerated"));
        while (entry != end) {
            if (entries_visited % cancellation_poll_interval == 0U) {
                const auto cancelled = cancellation_probe();
                if (!cancelled)
                    return std::unexpected(cancelled.error());
                if (*cancelled)
                    return std::unexpected(Error::make(
                        DiagnosticCode::cancelled,
                        "Semantic snapshot publication was cancelled during repository budget measurement"));
            }
            const auto status = entry->symlink_status(filesystem_error);
            if (filesystem_error)
                return std::unexpected(storage_error("Semantic snapshot repository entry could not be inspected"));
            if (std::filesystem::is_symlink(status))
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Semantic snapshot repository cannot contain symbolic links"));
            if (std::filesystem::is_regular_file(status)) {
                const auto size = entry->file_size(filesystem_error);
                if (filesystem_error || size > std::numeric_limits<std::uint64_t>::max() - total)
                    return std::unexpected(storage_error("Semantic snapshot repository byte total is unavailable"));
                total += static_cast<std::uint64_t>(size);
            }
            entry.increment(filesystem_error);
            if (filesystem_error)
                return std::unexpected(storage_error("Semantic snapshot repository enumeration was interrupted"));
            if (entries_visited != std::numeric_limits<std::uint64_t>::max())
                ++entries_visited;
        }
        return total;
    }

    /// Provides a process nonce for staging names without putting machine paths or snapshot bytes into telemetry.
    /// @return Stable random nonce for this process; a monotonic fallback keeps storage available if entropy fails.
    [[nodiscard]] static std::uint64_t process_nonce() noexcept {
        static const std::uint64_t nonce = [] {
            try {
                std::random_device entropy;
                return (static_cast<std::uint64_t>(entropy()) << 32U) ^
                       static_cast<std::uint64_t>(entropy());
            } catch (const std::exception&) {
                const auto ticks = static_cast<std::uint64_t>(
                    std::chrono::steady_clock::now().time_since_epoch().count());
                return ticks ^ 0x9e3779b97f4a7c15ULL;
            }
        }();
        return nonce;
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
    /// Excludes in-process writers while allowing readers to share access to one immutable repository generation.
    inline static std::shared_mutex repository_mutex_;
    /// Supplies unique staging sequence components when concurrent publications target one repository.
    inline static std::atomic_uint64_t next_temporary_file_{1U};
};

} // namespace recode::services::class_recovery
