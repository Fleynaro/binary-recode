// Module purpose: This module declares the bounded binary-memory read boundary. It keeps shared callers independent of
// runtime infrastructure so implementations can be composed or replaced without changing the core interface.
export module recode.core.contracts.memory_provider;

import std;
import recode.core.address;
import recode.core.address_range;
import recode.core.bytes;
import recode.core.memory_region;
import recode.core.diagnostics;

export namespace recode::core::contracts {

/// Supplies immutable bytes and mapped-region metadata to services.
class IMemoryProvider {
public:
    /// Releases a provider through its contract.
    virtual ~IMemoryProvider() = default;

    /// Returns a stable fingerprint for the exact immutable bytes and mapped-memory view supplied by this provider.
    /// @return Versioned content fingerprint, or `unsupported` when the provider cannot identify its read view.
    [[nodiscard]] virtual Result<std::string> content_fingerprint() const {
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "Memory provider does not expose a stable content fingerprint",
            "Provide a fingerprint for the exact immutable memory view before declaring artifact input currentness."));
    }

    /// Reads exactly `size` bytes at an address or returns a checked error.
    /// @param address Starting address of the requested memory read.
    /// @param size Number of bytes to read.
    [[nodiscard]] virtual Result<Bytes> read(Address address, std::size_t size) const = 0;

    /// Finds the region containing an address, if one is mapped.
    /// @param address Address whose mapped memory region is requested.
    [[nodiscard]] virtual std::optional<MemoryRegion> region_at(Address address) const = 0;

    /// Returns immutable mapped-region snapshots.
    [[nodiscard]] virtual std::vector<MemoryRegion> regions() const = 0;

    /// Returns ranges whose reads may have externally observable side effects.
    /// Providers without volatile memory may return an empty set.
    [[nodiscard]] virtual std::vector<AddressRange> volatile_ranges() const {
        return {};
    }
};

} // namespace recode::core::contracts
