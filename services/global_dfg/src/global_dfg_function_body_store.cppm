// Module purpose: This module provides immutable, bounded storage for canonical per-function Low P-code records.
// It separates reloadable source inputs from resident Global DFG graphs and from any Program Semantic Model snapshot,
// while leaving semantic decoding and checksum verification to the snapshot codec at the service boundary.
export module recode.service.global_dfg.function_body_store;

import std;
import recode.core.contracts.global_dfg;
import recode.core.diagnostics;
import recode.observability.telemetry;

export namespace recode::services::global_dfg {

/// Persists one immutable checksummed function-input record per content-addressed locator.
/// The caller owns locator derivation and graph-revision checks; this class owns filesystem-safe path resolution,
/// bounded binary I/O, idempotent writes, and structured operation outcomes.
class FileGlobalDfgFunctionBodyStore final : public recode::core::contracts::IGlobalDfgFunctionBodyStore {
public:
    /// Creates a store rooted at the caller-selected directory without creating it until the first write.
    /// @param root_directory Directory dedicated to Global DFG function-body records; it may be relative or absolute.
    /// @pre The caller must supply a directory it owns and may retain independently of a service generation.
    explicit FileGlobalDfgFunctionBodyStore(std::filesystem::path root_directory)
        : root_directory_(std::move(root_directory)) {}

    /// Writes one bounded canonical record using an immutable locator and an atomic same-directory rename.
    /// @param locator Stable 64-character lowercase hexadecimal body locator.
    /// @param encoded_record Checksummed canonical record returned by the Global DFG snapshot codec.
    /// @return Success when the exact bytes are present or were already present under this locator.
    /// @errors Returns invalid_argument for malformed locators or oversized/empty records, unavailable for I/O
    ///         failures, and conflict when a locator is reused for different bytes.
    [[nodiscard]] recode::core::Result<void> write_function_body_record(
        std::string_view locator, std::string_view encoded_record, bool aggregate_telemetry = false) override {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        constexpr std::size_t maximum_record_bytes = 128U * 1024U * 1024U;
        recode::observability::telemetry::Span span{"global_dfg.body_store.write", recode::observability::telemetry::current_operation_id(),
                                              recode::observability::telemetry::SpanKind::internal, "global_dfg", nullptr,
                                              !aggregate_telemetry};
        span.attribute("recode.global_dfg.body_record.locator_valid", is_valid_locator(locator));
        span.attribute("recode.global_dfg.body_record.size_bytes", static_cast<std::int64_t>(
                                                                         std::min<std::size_t>(
                                                                             encoded_record.size(),
                                                                             static_cast<std::size_t>(
                                                                                 std::numeric_limits<std::int64_t>::max()))));
        if (!is_valid_locator(locator) || encoded_record.empty() || encoded_record.size() > maximum_record_bytes) {
            auto error = Error::make(DiagnosticCode::invalid_argument,
                                     "Global DFG function-body record is invalid",
                                     "Use a 64-digit lowercase hexadecimal locator and a nonempty record no larger than 128 MiB.");
            span.fail(error, "invalid_record");
            return std::unexpected(std::move(error));
        }

        std::error_code filesystem_error;
        std::filesystem::create_directories(root_directory_, filesystem_error);
        if (filesystem_error) {
            auto error = storage_error("Global DFG function-body directory could not be created");
            span.fail(error, "create_directory");
            recode::observability::telemetry::log_diagnostic(recode::observability::telemetry::Severity::warning,
                                                       "global_dfg", "body_store_write", error);
            return std::unexpected(std::move(error));
        }

        const auto destination = record_path(locator);
        const bool destination_exists = std::filesystem::exists(destination, filesystem_error);
        if (filesystem_error) {
            auto error = storage_error("Global DFG function-body record could not be inspected");
            span.fail(error, "inspect_existing_record");
            return std::unexpected(std::move(error));
        }
        if (destination_exists) {
            auto existing = read_bounded_file(destination, maximum_record_bytes);
            if (!existing) {
                span.fail(existing.error(), "read_existing_record");
                return std::unexpected(existing.error());
            }
            // A locator denotes immutable content so retrying an interrupted publication cannot replace an earlier
            // source revision with different Low P-code.
            if (*existing != encoded_record) {
                auto error = Error::make(DiagnosticCode::conflict,
                                         "Global DFG body locator already names different content",
                                         "Allocate a new revision-qualified locator instead of overwriting an immutable body record.");
                span.fail(error, "locator_content_conflict");
                return std::unexpected(std::move(error));
            }
            span.attribute("recode.global_dfg.body_record.reused", true);
            span.result("ok");
            return {};
        }

        const auto sequence = next_temporary_file_.fetch_add(1U, std::memory_order_relaxed);
        const auto temporary = root_directory_ / (std::string{locator} + ".pending." +
                                                   std::to_string(process_temporary_nonce()) + "." +
                                                   std::to_string(sequence));
        {
            std::ofstream output{temporary, std::ios::binary | std::ios::out | std::ios::trunc};
            if (!output) {
                auto error = storage_error("Global DFG temporary body record could not be opened");
                span.fail(error, "open_temporary_record");
                return std::unexpected(std::move(error));
            }
            output.write(encoded_record.data(), static_cast<std::streamsize>(encoded_record.size()));
            output.flush();
            if (!output) {
                // Never rename a truncated temporary file into the canonical locator after a failed flush.
                output.close();
                std::filesystem::remove(temporary, filesystem_error);
                auto error = storage_error("Global DFG temporary body record could not be flushed");
                span.fail(error, "flush_temporary_record");
                return std::unexpected(std::move(error));
            }
        }

        // The temporary file shares the destination directory so rename provides one atomic visibility point.
        std::filesystem::rename(temporary, destination, filesystem_error);
        if (filesystem_error) {
            // Another writer may have won the immutable locator race; accept only a byte-identical record.
            auto existing = read_bounded_file(destination, maximum_record_bytes);
            std::filesystem::remove(temporary, filesystem_error);
            if (existing && *existing == encoded_record) {
                span.attribute("recode.global_dfg.body_record.reused", true);
                span.result("ok");
                return {};
            }
            if (existing) {
                auto error = Error::make(DiagnosticCode::conflict,
                                         "Global DFG body locator already names different content",
                                         "Allocate a new revision-qualified locator instead of overwriting an immutable body record.");
                span.fail(error, "locator_content_conflict");
                return std::unexpected(std::move(error));
            }
            auto error = storage_error("Global DFG function-body record could not be published atomically");
            span.fail(error, "publish_record");
            recode::observability::telemetry::log_diagnostic(recode::observability::telemetry::Severity::warning,
                                                       "global_dfg", "body_store_write", error);
            return std::unexpected(std::move(error));
        }
        span.attribute("recode.global_dfg.body_record.reused", false);
        span.result("ok");
        return {};
    }

    /// Reads one bounded record so the owning service can validate its checksum and body revision.
    /// @param locator Stable locator previously accepted by write_function_body_record.
    /// @return Encoded canonical input record.
    /// @errors Returns invalid_argument for malformed locators or an oversized file and unavailable for a missing
    ///         record or filesystem read failure.
    [[nodiscard]] recode::core::Result<std::string> read_function_body_record(
        std::string_view locator, bool aggregate_telemetry = false) const override {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        constexpr std::size_t maximum_record_bytes = 128U * 1024U * 1024U;
        recode::observability::telemetry::Span span{"global_dfg.body_store.read", recode::observability::telemetry::current_operation_id(),
                                              recode::observability::telemetry::SpanKind::internal, "global_dfg", nullptr,
                                              !aggregate_telemetry};
        span.attribute("recode.global_dfg.body_record.locator_valid", is_valid_locator(locator));
        if (!is_valid_locator(locator)) {
            auto error = Error::make(DiagnosticCode::invalid_argument,
                                     "Global DFG function-body locator is invalid",
                                     "Use the 64-digit lowercase hexadecimal locator created for this function revision.");
            span.fail(error, "invalid_locator");
            return std::unexpected(std::move(error));
        }

        const auto path = record_path(locator);
        auto encoded = read_bounded_file(path, maximum_record_bytes);
        if (!encoded) {
            span.fail(encoded.error(), "read_record");
            recode::observability::telemetry::log_diagnostic(recode::observability::telemetry::Severity::warning,
                                                       "global_dfg", "body_store_read", encoded.error());
            return std::unexpected(encoded.error());
        }
        span.attribute("recode.global_dfg.body_record.size_bytes", static_cast<std::int64_t>(encoded->size()));
        span.result("ok");
        return encoded;
    }

    /// Removes one stored record without changing Global DFG's function catalog or call indexes.
    /// @param locator Stable locator of the body record; deleting an absent record is idempotent.
    /// @return Success when the addressed record is absent.
    /// @errors Returns invalid_argument for malformed locators and unavailable for filesystem deletion failures.
    [[nodiscard]] recode::core::Result<void> erase_function_body_record(std::string_view locator) override {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        recode::observability::telemetry::Span span{"global_dfg.body_store.erase", recode::observability::telemetry::current_operation_id(),
                                              recode::observability::telemetry::SpanKind::internal, "global_dfg"};
        span.attribute("recode.global_dfg.body_record.locator_valid", is_valid_locator(locator));
        if (!is_valid_locator(locator)) {
            auto error = Error::make(DiagnosticCode::invalid_argument,
                                     "Global DFG function-body locator is invalid",
                                     "Use the 64-digit lowercase hexadecimal locator created for this function revision.");
            span.fail(error, "invalid_locator");
            return std::unexpected(std::move(error));
        }
        std::error_code filesystem_error;
        std::filesystem::remove(record_path(locator), filesystem_error);
        if (filesystem_error) {
            auto error = storage_error("Global DFG function-body record could not be removed");
            span.fail(error, "erase_record");
            recode::observability::telemetry::log_diagnostic(recode::observability::telemetry::Severity::warning,
                                                       "global_dfg", "body_store_erase", error);
            return std::unexpected(std::move(error));
        }
        span.result("ok");
        return {};
    }

private:
    /// Checks that a locator cannot escape the configured repository directory.
    /// @param locator Untrusted caller-supplied record key.
    /// @return True only for exactly 64 lowercase hexadecimal characters.
    [[nodiscard]] static bool is_valid_locator(std::string_view locator) {
        return locator.size() == 64U && std::ranges::all_of(locator, [](char digit) {
                   return (digit >= '0' && digit <= '9') || (digit >= 'a' && digit <= 'f');
               });
    }

    /// Produces one process-specific random component so separate writers do not share pending filenames.
    /// @return A bounded 64-bit nonce; a monotonic/thread-derived fallback keeps storage usable if entropy fails.
    [[nodiscard]] static std::uint64_t process_temporary_nonce() noexcept {
        static const std::uint64_t nonce = [] {
            try {
                std::random_device entropy;
                return (static_cast<std::uint64_t>(entropy()) << 32U) ^
                       static_cast<std::uint64_t>(entropy());
            } catch (const std::exception&) {
                const auto ticks = static_cast<std::uint64_t>(
                    std::chrono::steady_clock::now().time_since_epoch().count());
                const auto thread = static_cast<std::uint64_t>(std::hash<std::thread::id>{}(std::this_thread::get_id()));
                return ticks ^ (thread + 0x9e3779b97f4a7c15ULL + (ticks << 6U) + (ticks >> 2U));
            }
        }();
        return nonce;
    }

    /// Creates the record path only after locator validation has excluded separators and parent components.
    /// @param locator Validated content locator.
    /// @return One immutable record path below root_directory_.
    [[nodiscard]] std::filesystem::path record_path(std::string_view locator) const {
        return root_directory_ / (std::string{locator} + ".gdfbody");
    }

    /// Reads a file only after checking its size against the repository record cap.
    /// @param path Previously validated path within root_directory_.
    /// @param maximum_bytes Maximum accepted file length.
    /// @return Complete file contents or a sanitized storage diagnostic.
    /// @sideeffects Opens and reads one bounded file; it does not modify the repository.
    [[nodiscard]] static recode::core::Result<std::string> read_bounded_file(const std::filesystem::path& path,
                                                                              std::size_t maximum_bytes) {
        using recode::core::DiagnosticCode;
        using recode::core::Error;
        std::error_code filesystem_error;
        if (!std::filesystem::exists(path, filesystem_error) || filesystem_error) {
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Global DFG function-body record is unavailable",
                                               "Rebuild the function body or restore its repository artifact."));
        }
        const auto size = std::filesystem::file_size(path, filesystem_error);
        if (filesystem_error)
            return std::unexpected(storage_error("Global DFG function-body record size could not be read"));
        if (size == 0U || size > maximum_bytes)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Global DFG function-body record size is invalid",
                                               "Restore a nonempty record no larger than 128 MiB."));

        std::ifstream input{path, std::ios::binary | std::ios::in};
        if (!input)
            return std::unexpected(storage_error("Global DFG function-body record could not be opened"));
        std::string contents(static_cast<std::size_t>(size), '\0');
        input.read(contents.data(), static_cast<std::streamsize>(contents.size()));
        // The extra-byte probe detects a concurrent append after file_size was captured instead of returning a prefix.
        if (!input || static_cast<std::size_t>(input.gcount()) != contents.size() ||
            input.peek() != std::char_traits<char>::eof())
            return std::unexpected(storage_error("Global DFG function-body record could not be read completely"));
        return contents;
    }

    /// Creates a bounded diagnostic without leaking local paths or record payloads into telemetry.
    /// @param message Safe operation-level explanation for callers.
    /// @return Resource-unavailable error with a general storage remediation.
    [[nodiscard]] static recode::core::Error storage_error(std::string message) {
        return recode::core::Error::make(recode::core::DiagnosticCode::resource_unavailable,
                                         std::move(message),
                                         "Check that the configured body-store directory is writable and has free space.");
    }

    /// Caller-selected persistent root; it is never inferred from environment variables or process working directory.
    std::filesystem::path root_directory_;
    /// Unique suffix for concurrent same-process temporary writes under one immutable locator.
    inline static std::atomic_uint64_t next_temporary_file_{1U};
};

} // namespace recode::services::global_dfg
