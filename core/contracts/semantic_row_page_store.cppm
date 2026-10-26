// Module purpose: This module defines the service-neutral boundary for reading immutable semantic-table pages under
// an explicit resident-page budget. A lease keeps exactly one provider-owned page alive while a caller examines its
// bytes; service implementations own eviction, file I/O, telemetry, and the concrete bounded cache policy.
export module recode.core.contracts.semantic_row_page_store;

import std;
import recode.core.diagnostics;

export namespace recode::core::contracts {

/// Reports bounded page-cache residency without exposing implementation-specific cache state.
struct SemanticRowPageStoreStatistics final {
    /// Number of payload bytes in each full page, except for a possible shorter final page.
    std::size_t page_size_bytes{};
    /// Hard maximum number of simultaneously resident page frames owned by this store.
    std::size_t maximum_resident_pages{};
    /// Current number of page frames retained or pinned by the store.
    std::size_t resident_pages{};
    /// Highest observed resident-page count since store creation.
    std::size_t peak_resident_pages{};
    /// Number of successful page loads from the backing source.
    std::uint64_t page_loads{};
    /// Number of unpinned cached frames evicted to admit a different page.
    std::uint64_t page_evictions{};
    /// Number of page requests rejected because every bounded frame was pinned.
    std::uint64_t rejected_pins{};
};

/// Provides immutable page reads for semantic-table segments with bounded, observable residency.
/// Implementations must not exceed `maximum_resident_pages`; if all frames are pinned, `pin_page` returns a bounded
/// resource error instead of allocating another frame. A lease pins one frame and its byte span remains valid only
/// while at least one copy of that lease remains alive.
class ISemanticRowPageStore {
public:
    /// Owns one page frame while its immutable byte span is in use.
    class PageLease final {
    public:
        /// Returns the immutable bytes for the pinned page.
        /// @return Page payload; its address is valid only while this lease remains alive.
        [[nodiscard]] std::span<const std::byte> bytes() const noexcept { return bytes_; }

        /// Returns the zero-based page ordinal represented by this lease.
        /// @return Stable page ordinal within the backing store.
        [[nodiscard]] std::size_t page_index() const noexcept { return page_index_; }

    private:
        /// Pins one provider-owned frame and its immutable span.
        /// @param page_index Zero-based page ordinal in the backing source.
        /// @param owner Shared page-frame owner that keeps the span alive.
        /// @param bytes Immutable bytes belonging to the selected page.
        PageLease(std::size_t page_index, std::shared_ptr<const void> owner,
                  std::span<const std::byte> bytes)
            : page_index_{page_index}, owner_{std::move(owner)}, bytes_{bytes} {}

        /// Page ordinal used to validate requests made through typed row views.
        std::size_t page_index_{};
        /// Page frame whose lifetime is coupled to the byte view.
        std::shared_ptr<const void> owner_;
        /// Non-owning bytes protected by owner_.
        std::span<const std::byte> bytes_;

        friend class ISemanticRowPageStore;
    };

    /// Releases the provider interface after all typed row views and leases release it.
    virtual ~ISemanticRowPageStore() = default;

    /// Returns the exact logical byte length of the immutable backing source.
    /// @return Source length in bytes.
    [[nodiscard]] virtual std::size_t size_bytes() const noexcept = 0;

    /// Returns the configured page-frame payload size.
    /// @return Full page size in bytes; the final source page may be shorter.
    [[nodiscard]] virtual std::size_t page_size_bytes() const noexcept = 0;

    /// Returns the maximum number of resident frames allowed by this store.
    /// @return Hard page-frame capacity, which is never exceeded by a conforming implementation.
    [[nodiscard]] virtual std::size_t maximum_resident_pages() const noexcept = 0;

    /// Pins one immutable page for the duration of the returned lease.
    /// @param page_index Zero-based page ordinal requested by the caller.
    /// @return A lease for the page, or a diagnostic when the ordinal is invalid or every frame is pinned.
    /// @errors Returns invalid_argument for an out-of-range page and resource_unavailable when bounded residency
    ///         cannot admit another page without invalidating an outstanding lease.
    [[nodiscard]] virtual recode::core::Result<PageLease> pin_page(std::size_t page_index) const = 0;

    /// Reports current bounded residency and cumulative cache events.
    /// @return A snapshot whose resident count must not exceed the configured frame capacity.
    [[nodiscard]] virtual SemanticRowPageStoreStatistics statistics() const noexcept = 0;

protected:
    /// Creates a lease for a provider-owned page frame after the implementation has enforced its residency budget.
    /// @param page_index Zero-based page ordinal represented by the frame.
    /// @param owner Shared owner that pins the frame until the final lease copy is destroyed.
    /// @param bytes Immutable page bytes kept alive by owner.
    /// @return A lease that callers may copy without allocating another page frame.
    [[nodiscard]] static PageLease make_lease(std::size_t page_index, std::shared_ptr<const void> owner,
                                              std::span<const std::byte> bytes) {
        if (!owner || (bytes.data() == nullptr && !bytes.empty()))
            throw std::invalid_argument{"A semantic page lease requires a live owner and valid bytes"};
        return PageLease{page_index, std::move(owner), bytes};
    }
};

} // namespace recode::core::contracts
