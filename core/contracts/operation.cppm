// Module purpose: This module carries stable operation identity into synchronous domain services. Cancellation is
// observed through a read-only query backed by runtime-owned state; scheduling, futures, and lifecycle controls stay
// outside the core contract.
export module recode.core.contracts.operation;

import std;
import recode.core.identifiers;

export namespace recode::core::contracts {

/// Exposes a read-only cancellation check without transferring ownership of runtime scheduling state.
class CancellationQuery final {
public:
    /// Constructs a query that never reports cancellation.
    CancellationQuery() = default;

    /// Retains a lightweight read-only callback into runtime-owned cancellation state.
    /// @param query Callback that returns true after the runtime requests cancellation; it should not block.
    explicit CancellationQuery(std::function<bool()> query) : query_(std::move(query)) {}

    /// Reports whether the runtime has requested cancellation.
    /// @return True when cancellation is requested or the runtime query fails, otherwise false.
    [[nodiscard]] bool stop_requested() const noexcept {
        if (!query_)
            return false;
        try {
            return query_();
        } catch (...) {
            // A broken cancellation observer must not let work continue under an unknown lifecycle state.
            return true;
        }
    }

private:
    /// Runtime-backed observation function; it owns no scheduler or mutable cancellation state itself.
    std::function<bool()> query_;
};

/// Carries stable project and trace identity into one synchronous service invocation.
struct OperationContext {
    /// Project identity that scopes this value or operation.
    ProjectId project;
    /// Project revision captured for consistent read-only work.
    Revision read_revision;
    /// Read-only view of the runtime cancellation request for this operation.
    CancellationQuery cancellation;
    /// Logical identity for distributed tracing; it is not a trace or JSON-RPC request ID.
    OperationId operation_id;
};

} // namespace recode::core::contracts
