// Module purpose: This module represents a scoped lease on a shared runtime resource, making acquisition and release
// follow explicit ownership.
export module recode.runtime.resources.lease;

import std;
import recode.core;

export namespace recode::runtime::resources {

/// Keeps an immutable resource identity alive for one operation lifetime.
class ResourceLease final {
public:
    /// Captures a resource identity value without opening mutable handles.
    /// @param identity Resource identity used to select or validate the required resource.
    explicit ResourceLease(core::ResourceSetIdentity identity) : identity_(std::move(identity)) {}

    /// Returns the immutable identity used by the operation.
    [[nodiscard]] const core::ResourceSetIdentity& identity() const noexcept {
        return identity_;
    }

private:
    /// Resource-set identity whose resources remain leased for this value's lifetime.
    core::ResourceSetIdentity identity_;
};

} // namespace recode::runtime::resources
