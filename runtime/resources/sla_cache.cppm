// Module purpose: This module caches compiled SLEIGH specifications so decoder services can share loaded language
// resources safely.
export module recode.runtime.resources.sla_cache;

import std;
import recode.core;

export namespace recode::runtime::resources {

/// Caches the validated location/identity of one compiled SLA resource.
class SlaCache final {
public:
    /// Records the SLA resource identity after project validation.
    /// @param identity Resource identity used to select or validate the required resource.
    void set(core::ResourceIdentity identity) {
        identity_ = std::move(identity);
    }

    /// Returns the currently leased SLA identity.
    [[nodiscard]] std::optional<core::ResourceIdentity> identity() const {
        return identity_;
    }

private:
    /// Resource-set identity associated with the cached Sleigh specification.
    std::optional<core::ResourceIdentity> identity_;
};

} // namespace recode::runtime::resources
