// Module purpose: This module defines project lifecycle states and operation results so callers can distinguish
// successful transitions from load and initialization failures.
export module recode.runtime.project.state;

import std;
import recode.core;

export namespace recode::runtime::project {

/// Represents the externally visible project lifecycle state.
enum class ProjectStatus : std::uint8_t {
    unopened,
    opening,
    open,
    loading,
    ready,
    analyzing,
    closing,
    closed,
    recovery_required,
    failed,
};

/// Returns a stable readable name for one project lifecycle state.
/// @param status Current project state value to expose in diagnostics and telemetry.
/// @return The lowercase state label retained in logs and spans.
[[nodiscard]] constexpr std::string_view project_status_name(ProjectStatus status) noexcept {
    switch (status) {
        case ProjectStatus::unopened:
            return "unopened";
        case ProjectStatus::opening:
            return "opening";
        case ProjectStatus::open:
            return "open";
        case ProjectStatus::loading:
            return "loading";
        case ProjectStatus::ready:
            return "ready";
        case ProjectStatus::analyzing:
            return "analyzing";
        case ProjectStatus::closing:
            return "closing";
        case ProjectStatus::closed:
            return "closed";
        case ProjectStatus::recovery_required:
            return "recovery_required";
        case ProjectStatus::failed:
            return "failed";
    }
    return "unknown";
}

/// Stores lifecycle status and revision without borrowing runtime objects.
struct ProjectState {
    /// Current lifecycle or completion state.
    ProjectStatus status{ProjectStatus::unopened};
    /// Project revision associated with this snapshot.
    core::Revision revision;
    /// Diagnostic associated with the result or failure.
    std::string diagnostic;
};

/// Describes the result of materializing a primary input.
struct LoadSummary {
    /// Project revision associated with this snapshot.
    core::Revision revision;
    /// Mapped memory regions in the target process.
    std::size_t memory_regions{};
    /// Preferred PE image base used to translate ASLR-loaded runtime addresses to static image VAs.
    std::uint64_t preferred_image_base{};
    /// Decoded instructions recorded for this load summary.
    std::size_t decoded_instructions{};
    /// Function selected as the binary entry point.
    std::optional<core::FunctionKey> entry_function;
    /// Warnings and errors produced by this operation.
    std::vector<core::Diagnostic> diagnostics;
};

/// Describes the result of an analysis scheduler run.
struct AnalysisSummary {
    /// Analysis run identity selected for execution.
    core::AnalysisRunId run;
    /// Project revision captured for consistent read-only work.
    core::Revision read_revision;
    /// Project revision produced by the successful commit.
    core::Revision committed_revision;
    /// Analyzer identifiers included in this summary.
    std::vector<std::string> analyzers;
    /// Warnings and errors produced by this operation.
    std::vector<core::Diagnostic> diagnostics;
};

} // namespace recode::runtime::project
