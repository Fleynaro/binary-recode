// Module purpose: This module defines project paths, load options, artifacts, and resources before a session acquires
// them.
export module recode.runtime.project.config;

import std;
import recode.core;

export namespace recode::runtime::project {

/// Carries one imported initialized-memory slice from a provider-neutral migration entity into native services.
/// The address is a virtual `ram` address and the byte vector owns its immutable contents for the session lifetime.
struct ProjectMemoryOverlaySegment final {
    /// Preferred virtual address where the imported bytes begin; the `ram` space is required.
    core::Address start;
    /// Exact initialized bytes from the provider-neutral migration memory entity.
    std::vector<core::Byte> bytes;
};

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
    /// Retains WAL reader concurrency for ordinary projects; large imported snapshots use DELETE to avoid a huge WAL.
    bool sqlite_projection_uses_wal{true};
    /// Binary artifact selected as the project's primary input.
    core::BinaryArtifact primary_artifact;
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
    /// Makes every backend-owned decompilation task publish its generated function files before queue completion.
    bool publish_decompilation_source_files{};
    /// Maximum project function count for automatic startup decompilation; zero disables whole-project queue admission.
    /// The dependency registry still indexes every function and selected-function requests remain available.
    std::size_t automatic_decompilation_function_limit{};
    // Promotes the compatibility analyzer context into canonical runtime
    // events for consumers that require durable post-analysis projections.
    bool promote_legacy_analysis{false};

    /// Resolves the verified current-session input path, falling back to the caller's locator before first load.
    /// @return Project-local captured bytes after loading, or the configured original path before capture.
    [[nodiscard]] std::filesystem::path primary_input_content_path() const {
        return primary_artifact_content_location.empty() ? std::filesystem::path{primary_artifact.locator}
                                                         : primary_artifact_content_location;
    }
};

/// Returns whether startup may admit the project-wide decompilation pass for the current function count.
/// @param function_count Number of function identities in the initial project inventory.
/// @param automatic_limit Configured maximum for automatic startup decompilation; zero disables bulk admission.
/// @return True only when a nonzero configured limit covers the complete project inventory.
[[nodiscard]] inline constexpr bool should_queue_initial_decompilation(std::size_t function_count,
                                                                       std::size_t automatic_limit) noexcept {
    return automatic_limit != 0U && function_count <= automatic_limit;
}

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
