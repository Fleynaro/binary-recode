// Module purpose: This module implements the provider-neutral migration contract for Ghidra GZF Program archives.
// It validates and expands the native Ghidra buffer file, then hands its table records to the C++ entity extractor
// so production migration does not launch Ghidra, Java, or an external snapshot script.
module;

#include <nlohmann/json.hpp>

export module recode.services.migrators.ghidra.gzf.project_migrator;

import std;
import recode.core;
import recode.core.contracts.migration;
import recode.observability.telemetry;
import recode.services.migrators.ghidra.gzf.archive_reader;
import recode.services.migrators.ghidra.gzf.entity_extractor;
import recode.services.migrators.ghidra.gzf.packed_item_reader;

export namespace recode::services::migrators::ghidra::gzf {

namespace core = recode::core;
namespace contracts = recode::core::contracts;
namespace telemetry = recode::observability::telemetry;
using contracts::MigrationEntityHandler;
using contracts::MigrationFormat;
using contracts::MigrationManifest;
using contracts::MigrationProgressHandler;
using contracts::MigrationProgressSnapshot;
using contracts::MigrationSource;
using contracts::MigrationSourceInspection;
using contracts::MigrationSourceKind;

/// Selects whether the importer retains Ghidra's memory-dependent datatype descriptors as dynamic ReCode types.
/// The default converts each saved instance into an ordinary fixed-layout datatype during migration.
struct GzfProjectMigrationOptions final {
    /// Keep provider identity on the shared descriptor and defer layout resolution to Listing when true.
    bool preserve_dynamic_data_types{};
};

/// Implements native validation and entity extraction for Ghidra's packed Program database format.
/// The only owned transient is the expanded `.gbf`; source archive data remains read-only and the common migration
/// sink receives typed entities directly from the C++ DBHandle table reader.
class GzfProjectMigrator final : public contracts::IProjectMigrator {
public:
    /// Keeps the migration policy explicit while preserving the default ordinary-type conversion.
    explicit GzfProjectMigrator(GzfProjectMigrationOptions options = {}) : options_(options) {}

    /// Returns stable provider identity and file-picker metadata for Ghidra packed Program archives.
    /// @return Format descriptor for one `.gzf` file source.
    [[nodiscard]] MigrationFormat format() const override {
        return MigrationFormat{
            .id = "ghidra.gzf",
            .display_name = "Ghidra (GZF)",
            .source_kinds = {MigrationSourceKind::file},
            .extension_hints = {".gzf"},
        };
    }

    /// Validates the ObjectStream, ZIP entry, and canonical source path before any database extraction begins.
    /// @param source User-selected path that must identify a saved Ghidra GZF Program archive.
    /// @return Canonical source identity and bounded packed-item metadata, or a format/path diagnostic.
    [[nodiscard]] core::Result<MigrationSourceInspection> validate(const MigrationSource& source) const override {
        const auto packed_item = GzfArchiveReader::inspect(source.path);
        if (!packed_item)
            return std::unexpected(packed_item.error());
        std::error_code error;
        const auto canonical_path = std::filesystem::canonical(source.path, error);
        if (error)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure,
                "The GZF source path could not be resolved to a readable file",
                "Check the selected path and its access permissions, then try again."));

        const nlohmann::json metadata{
            {"itemName", packed_item->item_name},
            {"contentType", packed_item->content_type},
            {"fileType", packed_item->file_type},
            {"uncompressedSizeBytes", packed_item->uncompressed_size_bytes},
            {"zipOffset", packed_item->zip_offset},
        };
        const auto modified = std::filesystem::last_write_time(canonical_path, error);
        const auto timestamp = error ? 0LL : static_cast<long long>(modified.time_since_epoch().count());
        return MigrationSourceInspection{
            .format = format(),
            .path = canonical_path,
            .source_kind = MigrationSourceKind::file,
            .source_name = packed_item->item_name,
            .source_size_bytes = packed_item->source_size_bytes,
            .source_snapshot_id = "file:" + std::to_string(packed_item->source_size_bytes) + ":" +
                                  std::to_string(timestamp),
            .metadata_json = metadata.dump(),
        };
    }

    /// Expands the packed database and streams native ProgramDB entities into the generic migration sink.
    /// @param source File path to validate and migrate without invoking an installed Ghidra runtime.
    /// @param accept Callback that stages one normalized entity; its first error stops table traversal.
    /// @param report Optional callback for aggregate stage and entity-family progress.
    /// @return Exact source manifest and entity totals, or the first validation, storage, extraction, or sink error.
    [[nodiscard]] core::Result<MigrationManifest>
    extract(const MigrationSource& source, const MigrationEntityHandler& accept,
            const MigrationProgressHandler& report = {}) const override {
        if (!accept)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "A GZF migration requires an entity receiver",
                "Provide a callback that accepts normalized entities before starting extraction."));
        const auto inspection = validate(source);
        if (!inspection)
            return std::unexpected(inspection.error());
        return extract(*inspection, accept, report);
    }

    /// Expands a previously validated archive and extracts entities without repeating format inspection.
    /// @param inspection Canonical GZF metadata previously returned by validate for this provider.
    /// @param accept Callback that stages one normalized entity; its first error stops table traversal.
    /// @param report Optional callback for aggregate stage and entity-family progress.
    /// @return Exact source manifest and entity totals, or the first source, storage, extraction, or sink error.
    [[nodiscard]] core::Result<MigrationManifest>
    extract(const MigrationSourceInspection& inspection, const MigrationEntityHandler& accept,
            const MigrationProgressHandler& report = {}) const override {
        if (!accept)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "A GZF migration requires an entity receiver",
                "Provide a callback that accepts normalized entities before starting extraction."));
        if (inspection.format.id != "ghidra.gzf" || inspection.source_kind != MigrationSourceKind::file ||
            inspection.path.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "The validated migration inspection does not belong to the Ghidra GZF provider",
                "Validate the selected archive with the matching migration format before extracting it."));
        publish_stage(report, "validation", "Ghidra GZF Program archive validated", 0U, 1U, {});

        const auto database_path = create_database_path();
        if (!database_path)
            return std::unexpected(database_path.error());
        TemporaryDatabaseFile database_image{*database_path};
        {
            telemetry::Span unpack_span{"migration.ghidra.gzf.unpack", telemetry::current_operation_id(),
                                        telemetry::SpanKind::internal, "project"};
            unpack_span.attribute("recode.migration.format_id", inspection.format.id);
            unpack_span.attribute("recode.migration.source_bytes", static_cast<std::int64_t>(std::min<std::uint64_t>(
                inspection.source_size_bytes,
                static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            const auto unpack_started = std::chrono::steady_clock::now();
            auto last_unpack_progress = unpack_started;
            telemetry::log_required(
                telemetry::Severity::info, "project", "GZF archive expansion started",
                std::array{telemetry::Field{"recode.migration.phase", std::string{"unpack"}},
                           telemetry::Field{"recode.migration.source_bytes", static_cast<std::int64_t>(std::min<
                               std::uint64_t>(inspection.source_size_bytes,
                                              static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))}});
            const auto database_metadata = GzfPackedItemReader::extract_database_file(
                inspection.path, database_image.path(), [&](std::uint64_t expanded_bytes, std::uint64_t expected_bytes) {
                    const auto now = std::chrono::steady_clock::now();
                    if (expanded_bytes == 0U || expanded_bytes >= expected_bytes ||
                        now - last_unpack_progress < std::chrono::seconds{3})
                        return;
                    const auto percent = expected_bytes == 0U ? 0.0 : std::min(
                        100.0, static_cast<double>(expanded_bytes) * 100.0 / static_cast<double>(expected_bytes));
                    telemetry::log_required(
                        telemetry::Severity::info, "project", "GZF archive expansion progress",
                        std::array{telemetry::Field{"recode.migration.phase", std::string{"unpack"}},
                                   telemetry::Field{"recode.migration.expanded_bytes_completed",
                                                    static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                        expanded_bytes, static_cast<std::uint64_t>(
                                                            std::numeric_limits<std::int64_t>::max())))},
                                   telemetry::Field{"recode.migration.expanded_bytes_total",
                                                    static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                        expected_bytes, static_cast<std::uint64_t>(
                                                            std::numeric_limits<std::int64_t>::max())))},
                                   telemetry::Field{"recode.migration.progress_percent", percent},
                                   telemetry::Field{"recode.migration.elapsed_ms",
                                                    std::chrono::duration<double, std::milli>(
                                                        now - unpack_started).count()}});
                    last_unpack_progress = now;
                });
            if (!database_metadata) {
                unpack_span.fail(database_metadata.error(), "expand_gzf_database");
                return std::unexpected(database_metadata.error());
            }
            std::error_code size_error;
            const auto expanded_database_bytes = std::filesystem::file_size(database_image.path(), size_error);
            if (size_error) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::io_failure, "Unable to measure the expanded GZF database image");
                unpack_span.fail(error, "measure_expanded_database");
                return std::unexpected(error);
            }
            unpack_span.attribute("recode.migration.expanded_database_bytes",
                                  static_cast<std::int64_t>(std::min<std::uint64_t>(
                                      expanded_database_bytes,
                                      static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            unpack_span.attribute("recode.migration.duration_ms", std::chrono::duration<double, std::milli>(
                                      std::chrono::steady_clock::now() - unpack_started).count());
            unpack_span.result("completed");
            telemetry::log_required(
                telemetry::Severity::info, "project", "GZF archive expanded to a disk-backed database image",
                std::array{telemetry::Field{"recode.migration.phase", std::string{"unpack"}},
                           telemetry::Field{"recode.migration.source_bytes",
                                            static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                inspection.source_size_bytes,
                                                static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                           telemetry::Field{"recode.migration.expanded_database_bytes",
                                            static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                expanded_database_bytes,
                                                static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                           telemetry::Field{"recode.migration.duration_ms",
                                            std::chrono::duration<double, std::milli>(
                                                std::chrono::steady_clock::now() - unpack_started).count()}});
        }
        const auto database_parameters = GzfPackedItemReader::read_database_parameters(database_image.path());
        if (!database_parameters)
            return std::unexpected(database_parameters.error());
        if (database_parameters->master_table_root_buffer_id < 0)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "The GZF Program database contains no saved MasterTable root",
                "Open the archive in Ghidra and verify that it contains a saved Program."));

        publish_stage(report, "database", "Native Ghidra database ready", 1U, 1U, {});
        auto manifest = GzfEntityExtractor::extract(database_image.path(), inspection, accept, report,
                                                    options_.preserve_dynamic_data_types);
        if (!manifest) {
            publish_stage(report, "failed", manifest.error().message, 0U, 0U, {});
            return std::unexpected(manifest.error());
        }
        return manifest;
    }

private:
    GzfProjectMigrationOptions options_;

    /// Owns the transient `.gbf` image so migrations never leave expanded database payloads in the temp folder.
    class TemporaryDatabaseFile final {
    public:
        /// Retains one fresh temporary path until native extraction and entity traversal finish.
        /// @param path Unique `.gbf` path allocated for the current migration request.
        explicit TemporaryDatabaseFile(std::filesystem::path path) : path_(std::move(path)) {}

        /// Removes the owned transient database without masking a migration result if cleanup fails.
        ~TemporaryDatabaseFile() {
            std::error_code error;
            std::filesystem::remove(path_, error);
        }

        /// Returns the owned expanded database path passed between the native readers.
        /// @return Unique `.gbf` path owned by this extraction scope.
        [[nodiscard]] const std::filesystem::path& path() const noexcept {
            return path_;
        }

    private:
        /// Unique temporary `.gbf` path removed when the migration leaves scope.
        std::filesystem::path path_;
    };

    /// Creates one collision-resistant output path in the operating-system temporary directory.
    /// @return Fresh `.gbf` path or an actionable temporary-storage diagnostic.
    [[nodiscard]] static core::Result<std::filesystem::path> create_database_path() {
        std::error_code error;
        const auto temp = std::filesystem::temp_directory_path(error);
        if (error)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure,
                "Unable to resolve the system temporary directory for native GZF extraction",
                "Check temporary-directory configuration and available disk space."));
        std::random_device entropy;
        const auto token = (static_cast<std::uint64_t>(entropy()) << 32U) ^ entropy() ^
                           static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
        const auto path = temp / ("recode-ghidra-gzf-" + std::to_string(token) + ".gbf");
        if (std::filesystem::exists(path, error) || error)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure,
                "Unable to reserve a unique temporary database path for GZF extraction",
                "Check temporary-directory permissions and retry the migration."));
        return path;
    }

    /// Publishes a bounded stage transition while retaining the already accepted family list.
    /// @param report Optional caller callback that receives immutable progress snapshots.
    /// @param phase Stable migration stage identifier.
    /// @param message Short user-facing stage status without archive payload data.
    /// @param completed Completed stage work units when known.
    /// @param total Total stage work units, or zero when the phase is indeterminate.
    /// @param entities Family progress already visible to the caller.
    static void publish_stage(const MigrationProgressHandler& report, std::string phase, std::string message,
                              std::uint64_t completed, std::uint64_t total,
                              std::vector<contracts::MigrationEntityProgress> entities) {
        if (report)
            report(MigrationProgressSnapshot{std::move(phase), std::move(message), {}, completed, total,
                                             std::move(entities)});
    }
};

} // namespace recode::services::migrators::ghidra::gzf
