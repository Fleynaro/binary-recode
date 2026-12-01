// Module purpose: This module defines project paths, load options, artifacts, and resources before a session acquires
// them.
export module recode.runtime.project.config;

import std;
import recode.core;

export namespace recode::runtime::project {

/// Stores project-open options and the primary input identity.
struct ProjectConfig {
    /// Stable identity of the project represented by this value.
    core::ProjectId id;
    /// Filesystem directory that owns this project's durable data.
    std::filesystem::path directory;
    /// Zstandard level for newly published immutable objects; migration projects may choose a faster bounded codec pass.
    int object_store_zstd_compression_level{3};
    /// Optional page size requested before creating the disposable SQLite projection database.
    std::optional<std::uint32_t> sqlite_page_size_bytes;
    /// Retains WAL reader concurrency after project open; bulk migration temporarily uses DELETE and restores this mode.
    bool sqlite_projection_uses_wal{true};
    /// Binary artifact selected as the project's primary input.
    core::BinaryArtifact primary_artifact;
    /// Whether the primary source is a PE file that the compatibility analyzer context can load.
    /// Ghidra migrations without saved file bytes still have project memory and model rows, but no PE input file.
    bool has_pe_input_artifact{true};
    /// Compiler specification captured from a migration provider when no native image loader runs.
    std::string compiler_spec_hint;
    /// Project-local verified materialization used to read the pinned input during this session.
    std::filesystem::path primary_artifact_content_location;
    /// Options used to map and materialize the primary binary.
    core::contracts::LoadOptions load_options;
    /// Filesystem path to the Sleigh language specification.
    std::filesystem::path sleigh_specification;
    /// Filesystem path to the Function ID database.
    std::filesystem::path function_id_database;
    /// Whether opening the project restores state after an interrupted session.
    bool auto_recover{true};
    /// Whether matching project commits schedule native delta analysis before the user starts a full profile.
    bool automatic_analysis_enabled{true};
    /// Defers backfill admission and recovered-task dispatch until composition and initial analysis are ready.
    bool defer_task_dispatch_until_callbacks_registered{};
    /// Reads a signature already stored in project metadata/artifacts without triggering source generation.
    std::function<std::optional<core::FunctionSignature>(
        const core::FunctionSnapshot&, std::shared_ptr<const core::contracts::IProjectQuery>, std::uint64_t)>
        recover_existing_function_signature;
    // Promotes the compatibility analyzer context into canonical runtime
    // events for consumers that require durable post-analysis projections.
    bool promote_legacy_analysis{false};
    /// Retains persisted instruction chunks when a project is reopened through the native loader. The loader's
    /// bounded entry/export seed pass is not a complete replacement for the existing project listing.
    bool preserve_existing_listing_scopes{};

    /// Resolves the verified current-session input path, falling back to the caller's locator before first load.
    /// @return Project-local captured bytes after loading, or the configured original path before capture.
    [[nodiscard]] std::filesystem::path primary_input_content_path() const {
        return primary_artifact_content_location.empty() ? std::filesystem::path{primary_artifact.locator}
                                                         : primary_artifact_content_location;
    }
};

/// Identifies the project resource set captured by one load operation.
struct ProjectResources {
    /// Stable identity used to locate this project's resources and event history.
    core::ResourceSetIdentity identity;
    /// Processor language identity used to select decoding rules.
    std::string language_id;
    /// Compiler specification identity used to select ABI rules.
    std::string compiler_spec_id;
};

} // namespace recode::runtime::project
