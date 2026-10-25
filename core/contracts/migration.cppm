// Module purpose: This module defines provider-neutral source migration contracts so individual importers can accept
// files or directories, validate their own format, and stream common project entities without coupling callers to a
// source application's storage model.
export module recode.core.contracts.migration;

import std;
import recode.core.diagnostics;

export namespace recode::core::contracts {

/// Identifies whether a migration source resolves to one file or a directory tree.
enum class MigrationSourceKind : std::uint8_t {
    /// A single file such as a packed database or archive.
    file,
    /// A directory tree such as an unpacked project folder.
    directory
};

/// Names one user-selected source location without imposing a format-specific extension or container rule.
struct MigrationSource final {
    /// Absolute or caller-relative path to the file or directory being inspected.
    std::filesystem::path path;
};

/// Describes a format offered by one registered migration provider.
struct MigrationFormat final {
    /// Stable lowercase identity used in configuration and RPC requests.
    std::string id;
    /// Human-readable program and format label shown to the user.
    std::string display_name;
    /// Source kinds accepted by this format implementation.
    std::vector<MigrationSourceKind> source_kinds;
    /// Optional filename suffix hints for file pickers; validation remains content-aware.
    std::vector<std::string> extension_hints;
};

/// Reports the result of checking that a chosen path belongs to a selected migration format.
struct MigrationSourceInspection final {
    /// Format descriptor that accepted or rejected the selected source.
    MigrationFormat format;
    /// Canonical source path after filesystem validation.
    std::filesystem::path path;
    /// Detected file or directory kind.
    MigrationSourceKind source_kind{MigrationSourceKind::file};
    /// Display-safe source name used in project metadata and progress messages.
    std::string source_name;
    /// Physical source size when the source is one file; zero for a directory or unavailable size.
    std::uint64_t source_size_bytes{};
    /// Provider-neutral JSON object containing format-specific metadata that downstream import can retain.
    std::string metadata_json{"{}"};
};

/// Represents one normalized entity extracted from any supported migration source.
struct MigrationEntity final {
    /// Stable entity family such as `function`, `symbol`, `memory_block`, or `bookmark`.
    std::string kind;
    /// Stable source identity scoped to the original source snapshot.
    std::string source_id;
    /// Versioned common entity record encoded by the provider as one valid UTF-8 JSON object.
    std::string payload_json;
};

/// Holds one bounded page from a project's most recently imported normalized source snapshot.
struct MigrationEntityPage final {
    /// Event identity of the import that owns the selected source snapshot.
    std::string import_id;
    /// Provider-neutral format identity recorded for this import.
    std::string format_id;
    /// Normalized entity family selected by the caller.
    std::string kind;
    /// Zero-based offset in stable source-identity order.
    std::size_t offset{};
    /// Exact number of entities in this family for the selected import.
    std::size_t total_count{};
    /// Bounded entity records returned from the immutable normalized snapshot projection.
    std::vector<MigrationEntity> entities;
};

/// Holds one bounded keyset page from a migration snapshot without assigning an artificial row offset.
struct MigrationEntityKeysetPage final {
    /// Event identity of the import that owns the selected source snapshot.
    std::string import_id;
    /// Provider-neutral format identity recorded for this import.
    std::string format_id;
    /// Normalized entity family selected by the caller.
    std::string kind;
    /// Exact number of entities in this family for the selected import.
    std::size_t total_count{};
    /// Exclusive source identity supplied as the cursor; empty starts at the first row.
    std::string after_source_id;
    /// Bounded entity records in ascending source-identity order after the cursor.
    std::vector<MigrationEntity> entities;
};

/// Describes one entity family and its source-side cardinality for a migration result or progress view.
struct MigrationEntityProgress final {
    /// Stable normalized entity family emitted by the migration provider.
    std::string kind;
    /// Human-readable entity family shown in the progress view.
    std::string display_name;
    /// Number of entities already extracted or committed for this family.
    std::uint64_t completed{};
    /// Total number of entities expected for this family when known.
    std::uint64_t total{};
    /// Whether this family is currently running or has reached a terminal state.
    bool complete{};
};

/// Carries a bounded migration progress snapshot suitable for local RPC notification delivery.
struct MigrationProgressSnapshot final {
    /// Stable phase identifier such as validation, extraction, persistence, or projection.
    std::string phase;
    /// Short user-facing explanation of the current migration step.
    std::string message;
    /// Normalized entity family currently being processed, or empty between families.
    std::string active_kind;
    /// Completed work units across all phases used to derive an overall percentage.
    std::uint64_t completed_work{};
    /// Total work units across all phases; a zero total means the percentage is indeterminate.
    std::uint64_t total_work{};
    /// Current count and completion status for every family already discovered.
    std::vector<MigrationEntityProgress> entities;
};

/// Holds the final source identity and entity counts reported by a migration provider.
struct MigrationManifest final {
    /// Stable format identity that produced this snapshot.
    std::string format_id;
    /// Normalized source location reported by the provider.
    std::filesystem::path source_path;
    /// Digest or provider identity for the exact source snapshot when available.
    std::string source_snapshot_id;
    /// Provider-neutral JSON object containing program identity and supported metadata.
    std::string metadata_json{"{}"};
    /// Count of each normalized entity family emitted by the provider.
    std::vector<MigrationEntityProgress> entities;
};

/// Consumes one extracted record and returns a project-layer diagnostic when it cannot be retained.
using MigrationEntityHandler = std::function<Result<void>(MigrationEntity)>;

/// Receives bounded progress snapshots while format inspection, extraction, and migration work proceeds.
using MigrationProgressHandler = std::function<void(const MigrationProgressSnapshot&)>;

/// Defines the reusable boundary implemented by every source-application migration provider.
class IProjectMigrator {
public:
    /// Releases a provider through its implementation-defined lifetime boundary.
    virtual ~IProjectMigrator() = default;

    /// Returns the stable format identity and source-selection hints exposed by this provider.
    /// @return Format metadata safe for a catalog or selector; no source file contents are included.
    [[nodiscard]] virtual MigrationFormat format() const = 0;

    /// Validates a file or folder against this provider's source format before extraction begins.
    /// @param source User-selected filesystem path; the provider must reject missing paths and wrong formats.
    /// @return Canonical source metadata or a structured diagnostic that explains the mismatch.
    [[nodiscard]] virtual Result<MigrationSourceInspection> validate(const MigrationSource& source) const = 0;

    /// Extracts a consistent source snapshot into the common entity envelope without owning project persistence.
    /// @param source Validated source location to inspect and extract.
    /// @param accept Called once for each normalized entity; returning an error stops extraction.
    /// @param report Receives bounded progress updates; a missing callback disables progress delivery.
    /// @return Snapshot identity and entity counts, or the first format, extraction, cancellation, or sink error.
    [[nodiscard]] virtual Result<MigrationManifest>
    extract(const MigrationSource& source, const MigrationEntityHandler& accept,
            const MigrationProgressHandler& report = {}) const = 0;

    /// Extracts a source whose format and filesystem identity were already validated by this provider.
    /// @param inspection Canonical source metadata returned by validate for this provider's format.
    /// @param accept Called once per normalized entity; returning an error stops extraction.
    /// @param report Receives bounded stage and entity-family updates during extraction.
    /// @return Snapshot identity and exact entity totals, or the first extraction or sink error. Providers may override
    /// this overload to reuse expensive validation metadata; the default preserves compatibility by validating again.
    [[nodiscard]] virtual Result<MigrationManifest>
    extract(const MigrationSourceInspection& inspection, const MigrationEntityHandler& accept,
            const MigrationProgressHandler& report = {}) const {
        return extract(MigrationSource{inspection.path}, accept, report);
    }
};

} // namespace recode::core::contracts
