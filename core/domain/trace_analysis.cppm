// Module purpose: This module defines analysis results derived from recorded execution traces. Keeping this vocabulary
// in core lets services and persistence exchange the same meaning without coupling values to project lifecycle or
// native implementations.
export module recode.core.trace_analysis;

import std;

export namespace recode::core {

/// Identifies a function by loaded module name and module-relative entry address.
/// The identity remains stable when the recorded process uses ASLR.
struct TraceFunction {
    /// Text representing the module in this trace function.
    std::string module;
    /// Relative entry recorded for this trace function.
    std::uint64_t relative_entry{};
    /// Human-readable name shown for this value.
    std::string display_name;

    /// Compares function identities by their stable module-relative location and label.
    friend bool operator==(const TraceFunction&, const TraceFunction&) = default;
};

/// Carries one aggregate function invocation count.
struct FunctionCallCount {
    /// Function identity or snapshot to which this value applies.
    TraceFunction function;
    /// Call count recorded for this function call count.
    std::uint64_t call_count{};
};

/// Separates recorder/open/replay/merge costs for an offline analysis run.
struct TraceAnalysisTimings {
    /// Elapsed time spent opening the trace.
    std::chrono::nanoseconds trace_open{};
    /// Elapsed time spent replaying trace events.
    std::chrono::nanoseconds replay{};
    /// Elapsed time spent aggregating analysis results.
    std::chrono::nanoseconds aggregation{};
};

/// Contains one complete function-entry mining result.
struct FunctionCallStatistics {
    /// Projected function records owned or indexed by this value.
    std::vector<FunctionCallCount> functions;
    /// Number of executed function entries that could not be resolved.
    std::uint64_t unresolved_entries{};
    /// Number of instructions executed in the measured trace range.
    std::uint64_t executed_instructions{};
    /// Number of trace segments included in the statistics.
    std::uint64_t analyzed_segments{};
    /// Stage durations measured during the operation.
    TraceAnalysisTimings timings;
};

/// Selects one trace and the stable function catalog to mine.
struct TraceAnalysisRequest {
    /// Trace file or replay data associated with the session.
    std::filesystem::path trace;
    /// Projected function records owned or indexed by this value.
    std::vector<TraceFunction> functions;
};

} // namespace recode::core
