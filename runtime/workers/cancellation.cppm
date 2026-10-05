// Module purpose: This module provides cooperative cancellation state for long-running operations, allowing workers to
// stop promptly without owning operation lifecycle.
export module recode.runtime.workers.cancellation;

export import recode.core.contracts.operation;

export namespace recode::runtime::workers {

/// Provides the runtime name for the core cooperative cancellation token.
using CancellationToken = recode::core::contracts::CancellationToken;

} // namespace recode::runtime::workers
