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
import recode.core.hypothesis;
import recode.runtime.telemetry;
import recode.service.class_recovery.snapshot_quota_ledger;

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
        : root_directory_(std::move(root_directory)), limits_(limits), quota_ledger_(root_directory_) {}

    /// Writes a bounded snapshot into a staging directory and atomically publishes its immutable locator directory.
    /// @param encoded_snapshot Versioned bytes previously returned by IClassRecoveryService::encode_snapshot.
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
    /// Excludes in-process writers while allowing readers to share access to one immutable repository generation.
    inline static std::shared_mutex repository_mutex_;
};

} // namespace recode::services::class_recovery
