// Module purpose: This module models one analyzer execution and its outcome, keeping progress, cancellation, and result
// state tied to the operation that produced them.
export module recode.runtime.analysis.run;

import std;
import recode.core;

export namespace recode::runtime::analysis {

/// Stores durable lifecycle values for one analysis run.
struct AnalysisRunState {
    /// Stable identity of this analysis run.
    core::AnalysisRunId id;
    /// Project identity that scopes this value or operation.
    core::ProjectId project;
    /// Project revision captured for consistent read-only work.
    core::Revision read_revision;
    /// Project revision produced by the successful commit.
    core::Revision committed_revision;
    /// Current lifecycle or completion state.
    std::string status;
    /// Analyzer identifiers that completed during this run.
    std::vector<std::string> analyzers;
};

} // namespace recode::runtime::analysis
