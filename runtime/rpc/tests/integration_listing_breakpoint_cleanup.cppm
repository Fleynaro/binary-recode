// Module purpose: Removes persisted listing breakpoints during cleanup so failed mapping scenarios do not leak state.
// The declarations here are test-only collaborators imported by focused RPC integration scenarios.
module;

export module recode.runtime.rpc.backend_service.integration_listing_breakpoint_cleanup;

import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.json;
import std;

export namespace recode::runtime::rpc::tests {
/// Removes one persisted listing marker when a live mapping integration test exits early.
class ListingBreakpointCleanup final {
public:
    /// Retains the service and static breakpoint identity that must be disabled during cleanup.
    /// @param service Service instance whose lifecycle or state is being observed.
    /// @param entry_id Stable listing entry identity associated with the breakpoint.
    /// @param address Target address text used to create and later remove the breakpoint.
    ListingBreakpointCleanup(BackendService& service, std::string entry_id, std::string address)
        : service_{service}, entry_id_{std::move(entry_id)}, address_{std::move(address)} {}

    /// Disables the retained listing marker without masking the test's original failure.
    ~ListingBreakpointCleanup() {
        try {
            static_cast<void>(service_.handle(
                "listing/breakpoint/set", object({{"entryId", entry_id_}, {"address", address_}, {"enabled", false}})));
        } catch (...) {
        }
    }

private:
    /// Backend service used to disable the test breakpoint during cleanup.
    BackendService& service_;
    /// Text representing the entry ID in this listing breakpoint cleanup.
    std::string entry_id_;
    /// Program address associated with this value.
    std::string address_;
};
} // namespace recode::runtime::rpc::tests
