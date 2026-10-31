// Module purpose: This module defines the durable project bookmark value shared by migration, analyzers, RPC, and
// SQLite projection code.
export module recode.core.listing_bookmark;

import std;
import recode.core.address;

export namespace recode::core {

/// Represents one project bookmark independently of the source that produced it.
struct ListingBookmark final {
    /// Stable project-local bookmark identity.
    std::string id;
    /// Listing entry identity used by the frontend when the bookmark was created.
    std::string entry_id;
    /// Address associated with this marker.
    Address address;
    /// Presentation color token understood by the listing frontend.
    std::string color{"blue"};
    /// User-visible explanation attached to the bookmark.
    std::string comment;
    /// Optional searchable display name.
    std::string name;
    /// Source category, such as a Ghidra marker type or analyzer name.
    std::string category;
    /// Last-modified timestamp in Unix milliseconds.
    std::uint64_t last_modified{};
    /// Stable producer class (`user`, `ghidra`, or `analysis`).
    std::string source{"user"};

    /// Compares complete bookmark state for deterministic event and test behavior.
    friend bool operator==(const ListingBookmark&, const ListingBookmark&) = default;
};

/// Carries one stable keyset page without counting or materializing unrelated bookmark rows.
struct ListingBookmarkPage final {
    /// At most the caller's explicitly bounded page size of current bookmark snapshots.
    std::vector<ListingBookmark> items;
    /// Whether another row follows the returned page in recent-first order.
    bool has_more{};
    /// Exclusive continuation key for the next page, absent when the current page is final.
    std::optional<std::pair<std::uint64_t, std::string>> next_cursor;
};

/// Carries a bounded bookmark search page and the exact number of literal matches before paging.
struct ListingBookmarkSearchPage final {
    /// Number of project bookmark rows matching the query before cursor/limit application.
    std::uint64_t total_count{};
    /// At most the caller's explicitly bounded page size of matching bookmarks.
    std::vector<ListingBookmark> items;
};

} // namespace recode::core
