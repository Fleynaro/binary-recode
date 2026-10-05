// Module purpose: This module captures an immutable, revision-stamped project view for analyzers, ensuring each run
// reasons over consistent input while writes remain deferred.
export module recode.runtime.analysis.snapshot;

export import recode.core.contracts.analyzer;

export namespace recode::runtime::analysis {

/// Names the runtime-owned snapshot builder result without duplicating core state.
using AnalysisSnapshot = recode::core::contracts::AnalysisSnapshot;

} // namespace recode::runtime::analysis
