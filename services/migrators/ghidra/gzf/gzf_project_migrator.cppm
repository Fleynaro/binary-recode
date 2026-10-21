// Module purpose: This module implements the provider-neutral migration contract for Ghidra GZF Program archives.
// It validates and expands the native Ghidra buffer file, then hands its table records to the C++ entity extractor
// so production migration does not launch Ghidra, Java, or an external snapshot script.
module;

#include <nlohmann/json.hpp>

export module recode.services.migrators.ghidra.gzf.project_migrator;

import std;
import recode.core;
import recode.core.contracts.migration;
import recode.services.migrators.ghidra.gzf.archive_reader;
import recode.services.migrators.ghidra.gzf.entity_extractor;
import recode.services.migrators.ghidra.gzf.packed_item_reader;

export namespace recode::services::migrators::ghidra::gzf {

namespace core = recode::core;
namespace contracts = recode::core::contracts;
using contracts::MigrationEntityHandler;
using contracts::MigrationFormat;
using contracts::MigrationManifest;
using contracts::MigrationProgressHandler;
using contracts::MigrationProgressSnapshot;
using contracts::MigrationSource;
using contracts::MigrationSourceInspection;
using contracts::MigrationSourceKind;

/// Implements native validation and entity extraction for Ghidra's packed Program database format.
/// The only owned transient is the expanded `.gbf`; source archive data remains read-only and the common migration
/// sink receives typed entities directly from the C++ DBHandle table reader.
class GzfProjectMigrator final : public contracts::IProjectMigrator {
public:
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
        return MigrationSourceInspection{
            .format = format(),
            .path = canonical_path,
            .source_kind = MigrationSourceKind::file,
            .source_name = packed_item->item_name,
            .source_size_bytes = packed_item->source_size_bytes,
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
        publish_stage(report, "validation", "Ghidra GZF Program archive validated", 0U, 1U, {});

        const auto database_path = create_database_path();
        if (!database_path)
            return std::unexpected(database_path.error());
        TemporaryDatabaseFile database_image{*database_path};
        const auto database_metadata = GzfPackedItemReader::extract_database_file(
            inspection->path, database_image.path());
        if (!database_metadata)
            return std::unexpected(database_metadata.error());
        const auto database_parameters = GzfPackedItemReader::read_database_parameters(database_image.path());
        if (!database_parameters)
            return std::unexpected(database_parameters.error());
        if (database_parameters->master_table_root_buffer_id < 0)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "The GZF Program database contains no saved MasterTable root",
                "Open the archive in Ghidra and verify that it contains a saved Program."));

        publish_stage(report, "database", "Native Ghidra database ready", 1U, 1U, {});
        auto manifest = GzfEntityExtractor::extract(database_image.path(), *inspection, accept, report);
        if (!manifest) {
            publish_stage(report, "failed", manifest.error().message, 0U, 0U, {});
            return std::unexpected(manifest.error());
        }
        return manifest;
    }

private:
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
