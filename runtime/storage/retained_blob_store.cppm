// Module purpose: This module stores large immutable event payloads by SHA-256 identity so the event log can retain a
// compact durable reference while replay still verifies and restores the exact bytes.
export module recode.runtime.storage.retained_blob_store;

import std;
import recode.core;
import recode.observability.telemetry;

export namespace recode::runtime::storage {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;

/// Names deterministic interruption points in the prepare-and-publish sequence for one retained payload.
enum class RetainedBlobFaultPoint : std::uint8_t {
    /// Runs after the temporary file has been created and before payload bytes are written.
    after_temp_created,
    /// Runs after payload bytes have been written to the temporary stream and before its stream flush.
    after_temp_written,
    /// Runs after the temporary stream flush and close have both succeeded.
    after_temp_flush,
    /// Runs after the temporary file has been reread and its digest verified.
    after_digest_verified,
    /// Runs after validation and immediately before the atomic rename publishes the content address.
    before_atomic_rename,
    /// Runs after the atomic rename; an injected failure deliberately leaves an unreferenced immutable blob.
    after_atomic_rename,
};

/// Test callback that requests a deterministic failure at one retained-payload boundary.
using RetainedBlobFaultInjector = std::function<bool(RetainedBlobFaultPoint)>;

/// Bounds one payload read so a corrupt reference cannot trigger an unbounded allocation during replay.
inline constexpr std::uint64_t maximum_retained_payload_bytes{64U * 1024U * 1024U};

/// Provides immutable content-addressed storage for event payloads that exceed the event-frame inline limit.
class RetainedBlobStore final {
public:
    /// Opens or creates the content-addressed payload directory.
    /// @param root Directory that owns digest-sharded immutable payload files.
    /// @param fault_injector Optional deterministic test hook for blob publication boundaries.
    /// @return Shared store owner, or a diagnostic if the storage root cannot be prepared.
    [[nodiscard]] static core::Result<std::shared_ptr<RetainedBlobStore>>
    open(std::filesystem::path root, RetainedBlobFaultInjector fault_injector = {}) {
        if (root.empty())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "A retained-payload directory is required"));
        std::error_code error;
        std::filesystem::create_directories(root, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to create the retained-payload directory",
                                                     "Check project storage permissions and available disk space."));
        return std::shared_ptr<RetainedBlobStore>(new RetainedBlobStore(std::move(root), std::move(fault_injector)));
    }

    /// Writes one immutable payload once and verifies an existing same-digest file before reusing it.
    /// @param bytes Complete serialized event payload to retain; empty payloads are represented inline.
    /// @return Content digest and exact byte length, or an I/O/integrity diagnostic on failure.
    [[nodiscard]] core::Result<core::events::RetainedPayloadRef> put(std::string_view bytes) {
        telemetry::Span span{"storage.retained_payload.put", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.retained_payload.expected_bytes", static_cast<std::int64_t>(bytes.size()));
        std::string_view phase{"validate_input"};
        const auto set_phase = [&span, &phase](std::string_view value) {
            phase = value;
            span.attribute("recode.storage.retained_payload.phase", phase);
        };
        const auto fail_at_phase = [&span, &phase](core::Error error) {
            return fail(span, "put", phase, std::move(error));
        };
        set_phase("validate_input");
        if (bytes.empty())
            return std::unexpected(fail_at_phase(core::Error::make(
                core::DiagnosticCode::invalid_argument, "An empty event payload must remain inline")));
        if (bytes.size() > maximum_retained_payload_bytes)
            return std::unexpected(fail_at_phase(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "A retained event payload exceeds the supported size limit",
                "Split the event or reduce its serialized payload size.")));

        set_phase("compute_digest");
        const auto digest = payload_digest(bytes);
        if (!digest)
            return std::unexpected(fail_at_phase(digest.error()));
        const core::events::RetainedPayloadRef reference{*digest, static_cast<std::uint64_t>(bytes.size())};
        std::scoped_lock lock(mutex_);
        const auto destination = blob_path(reference);
        set_phase("inspect_existing_address");
        std::error_code exists_error;
        const bool already_published = std::filesystem::exists(destination, exists_error);
        if (exists_error)
            return std::unexpected(fail_at_phase(
                core::Error::make(core::DiagnosticCode::io_failure, "Unable to inspect the retained-payload address")));
        if (already_published) {
            set_phase("verify_existing_address");
            const auto existing = read_bytes(destination, reference.byte_length, core::DiagnosticCode::event_corrupt,
                                             "A retained payload already stored at this digest is unreadable",
                                             "Restore the retained payload from a verified project backup.");
            if (!existing)
                return std::unexpected(fail_at_phase(existing.error()));
            const auto existing_digest = payload_digest(*existing);
            if (!existing_digest || *existing_digest != reference.sha256 || *existing != bytes)
                return std::unexpected(fail_at_phase(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A retained-payload digest is already bound to different bytes",
                    "Quarantine the payload directory and restore a verified copy.")));
            span.attribute("recode.storage.retained_payload.reused", true);
            span.result("reused");
            return reference;
        }

        set_phase("create_shard_directory");
        std::error_code directory_error;
        std::filesystem::create_directories(destination.parent_path(), directory_error);
        if (directory_error)
            return std::unexpected(fail_at_phase(core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to prepare the retained-payload shard directory",
                "Check project storage permissions and available disk space.")));
        const auto temporary = make_temporary_path(destination);
        set_phase("create_staging_file");
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output)
            return std::unexpected(fail_at_phase(core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to create a retained-payload staging file",
                "Check project storage permissions and available disk space.")));
        if (should_inject(RetainedBlobFaultPoint::after_temp_created)) {
            output.close();
            remove_temporary(temporary);
            return std::unexpected(fail_at_phase(injected_failure("temporary file creation")));
        }

        set_phase("write_staging_file");
        output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        if (!output) {
            output.close();
            remove_temporary(temporary);
            return std::unexpected(fail_at_phase(core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to write the retained-payload staging file",
                "Check project storage permissions and available disk space.")));
        }
        if (should_inject(RetainedBlobFaultPoint::after_temp_written)) {
            output.close();
            remove_temporary(temporary);
            return std::unexpected(fail_at_phase(injected_failure("temporary payload write")));
        }
        set_phase("flush_staging_file");
        output.flush();
        if (!output) {
            output.close();
            remove_temporary(temporary);
            return std::unexpected(fail_at_phase(core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to flush the retained-payload staging file",
                "Check project storage permissions and available disk space.")));
        }
        set_phase("close_staging_file");
        output.close();
        if (!output) {
            remove_temporary(temporary);
            return std::unexpected(fail_at_phase(core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to close the retained-payload staging file")));
        }
        if (should_inject(RetainedBlobFaultPoint::after_temp_flush)) {
            remove_temporary(temporary);
            return std::unexpected(fail_at_phase(injected_failure("temporary payload flush")));
        }

        set_phase("verify_staging_file");
        const auto staged_bytes = read_bytes(temporary, reference.byte_length, core::DiagnosticCode::io_failure,
                                             "The retained-payload staging file could not be verified",
                                             "Retry the write after checking project storage health.");
        if (!staged_bytes) {
            remove_temporary(temporary);
            return std::unexpected(fail_at_phase(staged_bytes.error()));
        }
        const auto staged_digest = payload_digest(*staged_bytes);
        if (!staged_digest || *staged_digest != reference.sha256) {
            remove_temporary(temporary);
            return std::unexpected(fail_at_phase(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "The retained-payload staging digest does not match its content address")));
        }
        if (should_inject(RetainedBlobFaultPoint::after_digest_verified)) {
            remove_temporary(temporary);
            return std::unexpected(fail_at_phase(injected_failure("payload digest verification")));
        }
        if (should_inject(RetainedBlobFaultPoint::before_atomic_rename)) {
            remove_temporary(temporary);
            return std::unexpected(fail_at_phase(injected_failure("atomic payload publication")));
        }

        // The digest path becomes visible only after a complete staged file has been flushed and verified.
        set_phase("atomic_publish");
        std::error_code rename_error;
        std::filesystem::rename(temporary, destination, rename_error);
        if (rename_error) {
            // A second store instance may have published the same address; reuse it only after byte verification.
            std::error_code destination_error;
            const bool concurrent_publish = std::filesystem::exists(destination, destination_error);
            if (!destination_error && concurrent_publish) {
                const auto winner = read_bytes(destination, reference.byte_length, core::DiagnosticCode::event_corrupt,
                                               "A concurrently published retained payload is unreadable",
                                               "Restore the retained payload from a verified project backup.");
                if (winner) {
                    const auto winner_digest = payload_digest(*winner);
                    if (*winner == bytes && winner_digest && *winner_digest == reference.sha256) {
                        remove_temporary(temporary);
                        span.attribute("recode.storage.retained_payload.reused", true);
                        span.result("reused");
                        return reference;
                    }
                }
            }
            remove_temporary(temporary);
            return std::unexpected(fail_at_phase(core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to atomically publish the retained payload",
                "Check project storage permissions and whether another writer is repairing this project.")));
        }
        set_phase("post_rename_acknowledgement");
        if (should_inject(RetainedBlobFaultPoint::after_atomic_rename))
            return std::unexpected(fail_at_phase(injected_failure("post-rename acknowledgement")));

        span.result("published");
        telemetry::log(
            telemetry::Severity::debug, "storage", "Retained an immutable event payload",
            std::array{
                telemetry::Field{"recode.storage.retained_payload.bytes", static_cast<std::int64_t>(bytes.size())},
                telemetry::Field{"recode.storage.retained_payload.outcome", std::string{"published"}}});
        return reference;
    }

    /// Reads one referenced payload and rejects missing, truncated, oversized, or digest-mismatched files.
    /// @param reference Content digest and expected byte count recorded in the event frame.
    /// @return Verified payload bytes, or an integrity diagnostic for an incomplete committed closure.
    [[nodiscard]] core::Result<std::string> read(const core::events::RetainedPayloadRef& reference) const {
        return read(reference, telemetry::current_operation_id());
    }

    /// Reads one immutable payload while preserving the caller's operation correlation across worker threads.
    /// @param reference Content digest and expected byte count recorded in the event frame.
    /// @param operation_id Active operation identity captured by the caller before dispatching background work.
    /// @return Verified payload bytes, or an integrity/I/O diagnostic for an incomplete committed closure.
    [[nodiscard]] core::Result<std::string> read(const core::events::RetainedPayloadRef& reference,
                                                  const core::OperationId& operation_id) const {
        telemetry::Span span{"storage.retained_payload.read", operation_id,
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.retained_payload.expected_bytes", static_cast<std::int64_t>(reference.byte_length));
        std::string_view phase{"validate_reference"};
        const auto set_phase = [&span, &phase](std::string_view value) {
            phase = value;
            span.attribute("recode.storage.retained_payload.phase", phase);
        };
        const auto fail_at_phase = [&span, &phase](core::Error error) {
            return fail(span, "read", phase, std::move(error));
        };
        set_phase("validate_reference");
        if (!valid_reference(reference))
            return std::unexpected(fail_at_phase(core::Error::make(
                core::DiagnosticCode::event_corrupt, "An event contains a malformed retained-payload reference")));
        // Published payloads are immutable and each call owns its file handle and buffers. Read-only verification
        // therefore remains safe concurrently with other reads and does not serialize event-store recovery.
        const auto path = blob_path(reference);
        std::error_code size_error;
        const auto observed_bytes = std::filesystem::file_size(path, size_error);
        if (!size_error)
            span.attribute("recode.storage.retained_payload.observed_bytes",
                           static_cast<std::int64_t>(observed_bytes));
        set_phase("read_payload");
        auto bytes = read_bytes(path, reference.byte_length, core::DiagnosticCode::event_corrupt,
                                "A committed retained event payload is missing or unreadable",
                                "Restore the referenced payload from a verified project backup.");
        if (!bytes)
            return std::unexpected(fail_at_phase(bytes.error()));
        span.attribute("recode.storage.retained_payload.observed_bytes", static_cast<std::int64_t>(bytes->size()));
        set_phase("verify_digest");
        const auto digest = payload_digest(*bytes);
        if (!digest || *digest != reference.sha256)
            return std::unexpected(fail_at_phase(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "A committed retained event payload failed its SHA-256 check",
                "Restore the referenced payload from a verified project backup.")));
        span.result("verified");
        return std::move(*bytes);
    }

    /// Returns the deterministic digest-sharded path used for a valid retained-payload reference.
    /// @param reference Content digest and exact length associated with one immutable payload.
    /// @return Project-local path for the addressed payload; callers should validate external references with read().
    [[nodiscard]] std::filesystem::path blob_path(const core::events::RetainedPayloadRef& reference) const {
        return root_ / reference.sha256.substr(0U, 2U) / reference.sha256.substr(2U, 2U) / (reference.sha256 + ".blob");
    }

private:
    /// Creates the store while retaining the owning root and its optional fault observer.
    /// @param root Directory that contains the content-addressed payload shards.
    /// @param fault_injector Callback used only by deterministic storage tests.
    RetainedBlobStore(std::filesystem::path root, RetainedBlobFaultInjector fault_injector)
        : root_(std::move(root)), fault_injector_(std::move(fault_injector)) {}

    /// Checks the digest vocabulary and nonzero bounded length before any path construction or allocation.
    /// @param reference Candidate retained-payload reference supplied by a durable event.
    /// @return True when the digest is canonical SHA-256 hex and its length is supported.
    [[nodiscard]] static bool valid_reference(const core::events::RetainedPayloadRef& reference) noexcept {
        if (reference.sha256.size() != 64U || reference.byte_length == 0U ||
            reference.byte_length > maximum_retained_payload_bytes)
            return false;
        return std::ranges::all_of(reference.sha256, [](char character) {
            return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
        });
    }

    /// Reads one bounded file whose size must match the retained reference or the staged write length.
    /// @param path Staged or content-addressed file to read.
    /// @param expected_length Exact byte count expected from the file.
    /// @param code Diagnostic category appropriate to a temporary write or committed payload.
    /// @param message Sanitized diagnostic used if open, size, or read fails.
    /// @param remediation User-facing recovery guidance for the failing storage state.
    /// @return Complete bytes only when the file has the expected bounded length.
    [[nodiscard]] static core::Result<std::string> read_bytes(const std::filesystem::path& path,
                                                              std::uint64_t expected_length, core::DiagnosticCode code,
                                                              std::string_view message, std::string_view remediation) {
        std::error_code size_error;
        const auto actual_length = std::filesystem::file_size(path, size_error);
        if (size_error || actual_length != expected_length || actual_length > maximum_retained_payload_bytes ||
            actual_length > std::numeric_limits<std::size_t>::max())
            return std::unexpected(core::Error::make(code, std::string{message}, std::string{remediation}));
        std::ifstream input(path, std::ios::binary);
        if (!input)
            return std::unexpected(core::Error::make(code, std::string{message}, std::string{remediation}));
        std::string bytes(static_cast<std::size_t>(actual_length), '\0');
        input.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        if (input.gcount() != static_cast<std::streamsize>(bytes.size()))
            return std::unexpected(core::Error::make(code, std::string{message}, std::string{remediation}));
        return std::move(bytes);
    }

    /// Computes the portable SHA-256 address and converts cryptographic provider errors to storage diagnostics.
    /// @param bytes Exact payload bytes whose immutable address is being computed.
    /// @return Lowercase SHA-256 hex or a sanitized provider failure.
    [[nodiscard]] static core::Result<std::string> payload_digest(std::string_view bytes) {
        try {
            return core::sha256_digest_hex(bytes);
        } catch (const std::exception&) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to compute the retained-payload SHA-256 digest"));
        }
    }

    /// Creates a unique sibling staging path so rename stays within the destination filesystem.
    /// @param destination Final content-addressed file path.
    /// @return Temporary path whose suffix has no semantic or durable identity.
    [[nodiscard]] static std::filesystem::path make_temporary_path(const std::filesystem::path& destination) {
        static std::atomic_uint64_t sequence{};
        const auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
        const auto suffix = std::to_string(tick) + "-" + std::to_string(sequence.fetch_add(1U));
        return destination.parent_path() / (destination.filename().string() + ".tmp-" + suffix);
    }

    /// Invokes the optional fault callback and converts callback exceptions into deterministic failures.
    /// @param point Exact storage boundary reached by the writer.
    /// @return True if a test requests failure at this boundary.
    [[nodiscard]] bool should_inject(RetainedBlobFaultPoint point) const noexcept {
        if (!fault_injector_)
            return false;
        try {
            return fault_injector_(point);
        } catch (...) {
            return true;
        }
    }

    /// Builds a sanitized storage error for one injected boundary.
    /// @param boundary Bounded human-readable storage stage name.
    /// @return I/O diagnostic directing callers to retry the same immutable payload.
    [[nodiscard]] static core::Error injected_failure(std::string_view boundary) {
        return core::Error::make(core::DiagnosticCode::io_failure,
                                 "Injected retained-payload failure at " + std::string{boundary},
                                 "Retry the same event batch; any published but unreferenced blob is safe to retain.");
    }

    /// Emits a correlated failure outcome without logging the digest, path, or payload bytes.
    /// @param span Active retained-payload operation span.
    /// @param operation Bounded operation kind, either put or read.
    /// @param error Sanitized storage diagnostic returned to the caller.
    /// @return The same diagnostic for propagation through the event-store boundary.
    [[nodiscard]] static core::Error fail(telemetry::Span& span, std::string_view operation, std::string_view stage,
                                          core::Error error) {
        span.attribute("recode.storage.retained_payload.operation", operation);
        span.attribute("recode.storage.retained_payload.failure_stage", stage);
        span.fail(error, stage);
        telemetry::log(telemetry::Severity::error, "storage", "Retained event payload storage failed",
                       std::array{telemetry::Field{"recode.storage.retained_payload.operation", std::string{operation}},
                                  telemetry::Field{"recode.storage.retained_payload.failure_stage", std::string{stage}},
                                  telemetry::Field{"recode.error.code",
                                                   std::string{core::diagnostic_code_name(error.code)}},
                                  telemetry::Field{"recode.error.message", error.message},
                                  telemetry::Field{"recode.error.remediation", error.remediation}});
        return error;
    }

    /// Removes an unpublished staging file without throwing during an already-failing write path.
    /// @param path Temporary file that was never named by a committed event.
    static void remove_temporary(const std::filesystem::path& path) noexcept {
        std::error_code error;
        std::filesystem::remove(path, error);
        if (error)
            telemetry::log(
                telemetry::Severity::warning, "storage", "Unpublished retained-payload cleanup failed",
                std::array{telemetry::Field{"recode.storage.retained_payload.cleanup_stage",
                                            std::string{"remove_staging_file"}},
                           telemetry::Field{"recode.storage.retained_payload.cleanup_outcome",
                                            std::string{"pending"}},
                           telemetry::Field{"recode.storage.retained_payload.cleanup_system_error_code",
                                            static_cast<std::int64_t>(error.value())},
                           telemetry::Field{"recode.error.code",
                                            std::string{core::diagnostic_code_name(core::DiagnosticCode::io_failure)}}});
    }

    /// Project-local directory containing immutable content-addressed payload files.
    std::filesystem::path root_;
    /// Optional deterministic write-boundary observer used by the focused runtime tests.
    RetainedBlobFaultInjector fault_injector_;
    /// Serializes file publication and verification within this store instance.
    mutable std::mutex mutex_;
};

} // namespace recode::runtime::storage
