// Module purpose: Separates provider-neutral trace statistics from trace-format access. An analysis service consumes
// bounded batches from an instruction provider and owns all function/basic-block mapping and aggregation policy.
export module recode.core.contracts.trace_analysis;

import std;
import recode.core.trace_analysis;
import recode.core.contracts.operation;
import recode.core.diagnostics;

export namespace recode::core::contracts {

namespace trace_analysis = recode::core;

/// Describes an absolute, half-open virtual-address range to inspect in the selected trace.
struct TraceInstructionRange {
    /// First virtual address included in the executable range.
    std::uint64_t start_address{};
    /// First virtual address after the executable range.
    std::uint64_t end_address{};

    /// Compares provider filters by their exact bounds.
    friend bool operator==(const TraceInstructionRange&, const TraceInstructionRange&) = default;
};

/// Requests an instruction-address stream from one trace provider.
struct TraceInstructionScanRequest {
    /// Trace artifact interpreted by the provider.
    std::filesystem::path trace;
    /// Normalized executable address ranges to include in the scan.
    std::vector<TraceInstructionRange> ranges;
    /// Maximum number of instruction addresses in a delivered batch.
    std::uint32_t maximum_batch_instructions{16'384U};
};

/// Reports provider-side work for one instruction enumeration.
struct TraceInstructionScanSummary {
    /// Number of executed instruction addresses delivered to the sink.
    std::uint64_t executed_instructions{};
    /// Number of completed replay segments that contained at least one instruction event.
    std::uint64_t analyzed_segments{};
    /// Elapsed time spent opening the trace.
    std::chrono::nanoseconds trace_open{};
    /// Elapsed time spent replaying and synchronously delivering instruction batches.
    std::chrono::nanoseconds replay{};
};

/// Identifies the analyzed image so a trace provider can resolve its trace-specific load base.
struct TraceImageResolutionRequest {
    /// Trace artifact whose recorded module map is inspected.
    std::filesystem::path trace;
    /// Original binary path or stable image locator used to match a loaded module.
    std::filesystem::path image_path;
    /// Preferred static base recorded by the project loader.
    std::uint64_t preferred_image_base{};
};

/// Consumes bounded batches of raw instruction addresses from a provider.
class ITraceInstructionBatchSink {
public:
    /// Releases the sink contract.
    virtual ~ITraceInstructionBatchSink() = default;

    /// Receives executed instruction start addresses. Providers may call this method concurrently and out of trace
    /// order; they must not retain the span after returning. A failed result requests that enumeration stop.
    /// @param instruction_addresses Raw absolute virtual addresses, one per dynamic instruction execution.
    /// @return Success to continue enumeration, or a diagnostic that the provider must return from its scan.
    [[nodiscard]] virtual Result<void>
    on_batch(std::span<const std::uint64_t> instruction_addresses) = 0;
};

/// Provides trace-format-specific access to executed instruction addresses without owning analysis policy.
class ITraceInstructionProvider {
public:
    /// Releases the provider and its native trace resources.
    virtual ~ITraceInstructionProvider() = default;

    /// Resolves the analyzed image's actual load base before the RVA catalog is matched to trace events.
    /// @param request Trace path, stable image locator, and preferred image base.
    /// @param context Stable operation identity and cancellation observation.
    /// @return Trace-specific module base or an explicit missing/ambiguous-image diagnostic.
    [[nodiscard]] virtual Result<std::uint64_t>
    resolve_image_base(const TraceImageResolutionRequest& request, OperationContext context) = 0;

    /// Streams executed instruction addresses from the requested ranges in bounded batches.
    /// @param request Trace path, absolute executable ranges, and batch limit.
    /// @param context Stable operation identity and cancellation observation.
    /// @param sink Concurrent batch consumer owned by the independent analysis service.
    /// @return Provider timings and event counts, or a structured trace, cancellation, or sink error.
    [[nodiscard]] virtual Result<TraceInstructionScanSummary>
    enumerate(TraceInstructionScanRequest request, OperationContext context, ITraceInstructionBatchSink& sink) = 0;
};

/// Performs one offline pass over a replayable execution trace and returns both supported granularities.
class ITraceAnalyzer {
public:
    /// Releases the analyzer and any implementation-owned resources.
    virtual ~ITraceAnalyzer() = default;

    /// Computes function-entry and basic-block-entry statistics without mutating an interactive replay session.
    /// @param request Trace path, image identity/base, executable ranges, and analyzed entry catalogs.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    [[nodiscard]] virtual Result<trace_analysis::TraceAnalysisResult>
    analyze(trace_analysis::TraceAnalysisRequest request, OperationContext context) = 0;
};

} // namespace recode::core::contracts
