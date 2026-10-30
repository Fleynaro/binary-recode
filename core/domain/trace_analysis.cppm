// Module purpose: Provider-neutral value types for dynamic function-entry and basic-block-entry statistics. Durable
// addresses are module-relative so a stored result remains comparable across process runs with different load bases.
export module recode.core.trace_analysis;

import std;

export namespace recode::core {

/// Represents one image-relative executable range using a half-open RVA interval.
struct TraceImageRange {
    /// First RVA included in this executable range.
    std::uint64_t start_rva{};
    /// First RVA after this executable range.
    std::uint64_t end_rva{};

    /// Compares executable ranges by their exact half-open bounds.
    friend bool operator==(const TraceImageRange&, const TraceImageRange&) = default;
};

/// Carries one address/count pair in a canonical sparse trace statistic.
struct TraceInvocationCount {
    /// Module-relative address of the function entry or basic-block leader.
    std::uint64_t address{};
    /// Number of dynamic executions observed at this entry; canonical rows are nonzero.
    alignas(std::atomic_ref<std::uint64_t>::required_alignment) std::uint64_t call_count{};

    /// Compares durable statistic rows by address and observed count.
    friend bool operator==(const TraceInvocationCount& left, const TraceInvocationCount& right) noexcept {
        return left.address == right.address && left.call_count == right.call_count;
    }
};

/// Contains sorted invocation counts for one image. Function and BB statistics deliberately share this exact address
/// set type so cross-granularity set operations have no artificial compatibility barrier.
struct TraceInvocationStatistics {
    /// Lowercase SHA-256 identity of the analyzed binary image.
    std::string image_sha256;
    /// Strictly address-ordered unique entries with positive counts.
    std::vector<TraceInvocationCount> entries;

    /// Compares the complete sparse statistics value.
    friend bool operator==(const TraceInvocationStatistics&, const TraceInvocationStatistics&) = default;
};

/// Holds the two durable invocation-statistics collections produced for one binary image.
struct TraceAnalysisStatistics {
    /// Dynamic function-entry hit counts.
    TraceInvocationStatistics functions;
    /// Dynamic basic-block-leader hit counts.
    TraceInvocationStatistics basic_blocks;

    /// Compares both granularities and their shared image identity.
    friend bool operator==(const TraceAnalysisStatistics&, const TraceAnalysisStatistics&) = default;
};

/// Separates trace opening, replay, and generic address-to-statistic work.
struct TraceAnalysisTimings {
    /// Elapsed time spent opening the trace in the provider.
    std::chrono::nanoseconds trace_open{};
    /// Elapsed time spent replaying the requested trace ranges, including synchronous batch delivery.
    std::chrono::nanoseconds replay{};
    /// Accumulated elapsed time spent preparing catalogs and mapping/counting streamed instruction batches. Parallel
    /// batch work can make this worker-time value exceed wall-clock replay time.
    std::chrono::nanoseconds aggregation{};
};

/// Summarizes the amount of provider data consumed by one analysis pass.
struct TraceAnalysisSummary {
    /// Number of executed instruction addresses delivered by the provider.
    std::uint64_t executed_instructions{};
    /// Number of replay segments that contributed instruction events.
    std::uint64_t analyzed_segments{};
    /// Stage durations measured by the provider and generic service.
    TraceAnalysisTimings timings;
};

/// Combines durable statistics with transient details about the pass that produced them.
struct TraceAnalysisResult {
    /// Durable function and basic-block invocation counts.
    TraceAnalysisStatistics statistics;
    /// Event totals and timings for this analysis run.
    TraceAnalysisSummary summary;
};

/// Supplies the analyzed code catalog and trace-specific address mapping for one binary image.
struct TraceAnalysisRequest {
    /// Finalized trace path opened by the selected provider.
    std::filesystem::path trace;
    /// Host path or stable image locator used by the provider to match this image in the trace.
    std::filesystem::path image_path;
    /// Lowercase SHA-256 identity used to compare persisted statistics across runs.
    std::string image_sha256;
    /// Preferred static image base from which the provider resolves the trace-specific load base.
    std::uint64_t preferred_image_base{};
    /// Executable image-relative ranges monitored by the provider.
    std::vector<TraceImageRange> executable_ranges;
    /// Image-relative function entry addresses from the analyzed binary catalog.
    std::vector<std::uint64_t> function_entry_rvas;
    /// Image-relative basic-block leader addresses from the analyzed binary catalog.
    std::vector<std::uint64_t> basic_block_entry_rvas;
};

} // namespace recode::core
