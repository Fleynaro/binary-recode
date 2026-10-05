// Module purpose: This module declares the recorded-trace analysis service boundary. It keeps shared callers
// independent of runtime infrastructure so implementations can be composed or replaced without changing the core
// interface.
export module recode.core.contracts.trace_analysis;

import std;
import recode.core.trace_analysis;
import recode.core.contracts.operation;
import recode.core.diagnostics;

export namespace recode::core::contracts {

namespace trace_analysis = recode::core;

/// Performs one offline bulk pass over a replayable execution trace.
class ITraceAnalyzer {
public:
    /// Releases the analyzer and any implementation-owned replay resources.
    virtual ~ITraceAnalyzer() = default;

    /// Computes function-entry statistics without mutating an interactive replay session.
    /// @param request Typed request containing the caller's inputs for this operation.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    [[nodiscard]] virtual Task<Result<trace_analysis::FunctionCallStatistics>>
    analyze(trace_analysis::TraceAnalysisRequest request, OperationContext context) = 0;
};

} // namespace recode::core::contracts
