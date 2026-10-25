// Module purpose: This module creates typed event drafts for analyzer run lifecycle changes, allowing persisted history
// to rebuild analysis status.
export module recode.core.events.analysis;

import std;
import recode.core.events.event;
import recode.core.events.schema_registry;
import recode.core.identifiers;

export namespace recode::core::events {

/// Active event schema for analysis run lifecycle transitions.
inline constexpr std::uint32_t analysis_run_event_schema_version{event_schema_versions::analysis_run_state_changed};

/// Creates an analysis-run lifecycle event; progress ticks remain transient.
/// @param project Project identity that scopes this operation.
/// @param run Analysis run identity selected for execution.
/// @param status Operation status to publish to task observers.
/// @param correlation Correlation identity used to associate this request with its result.
[[nodiscard]] inline EventDraft analysis_run_state_changed(const ProjectId& project, const AnalysisRunId& run,
                                                           std::string status, const CorrelationId& correlation) {
    return EventDraft{project,
                      "analysis_run",
                      run.value(),
                      "AnalysisRunStateChanged",
                      analysis_run_event_schema_version,
                      correlation,
                      std::nullopt,
                      "runtime.analysis",
                      "analysis-run-" + run.value() + "-" + status,
                      encode_fields({{"run", run.value()}, {"status", std::move(status)}})};
}

} // namespace recode::core::events
