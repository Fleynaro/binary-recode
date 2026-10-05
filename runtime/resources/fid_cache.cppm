// Module purpose: This module caches function-identification data so repeated matching operations can reuse loaded
// databases safely.
export module recode.runtime.resources.fid_cache;

import std;
import recode.core;

export namespace recode::runtime::resources {

/// Caches the exact Function ID database identity used by one project.
class FidCache final {
public:
    /// Records the validated packed database identity.
    /// @param identity Resource identity used to select or validate the required resource.
    void set(core::ResourceIdentity identity) {
        identity_ = std::move(identity);
    }

    /// Returns the current Function ID resource identity.
    [[nodiscard]] std::optional<core::ResourceIdentity> identity() const {
        return identity_;
    }

private:
    /// Resource-set identity associated with the cached Function ID database.
    std::optional<core::ResourceIdentity> identity_;
};

} // namespace recode::runtime::resources
