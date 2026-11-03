// Module purpose: This module coordinates estimated resident, compressed, and mapped bytes retained by runtime caches.
// Cache owners keep their own eviction policy, while shared leases enforce process-wide limits and keep accounting alive
// for immutable cache blocks that remain pinned by an in-flight query after their LRU entry is removed.
export module recode.runtime.storage.cache_budget;

import std;

export namespace recode::runtime::storage {

/// Names one retained runtime-cache pool so independent providers share a single process budget.
/// The values are internal accounting categories and are not persisted or exposed on the RPC protocol.
enum class CacheCategory : std::size_t {
    /// Immutable instruction chunk groups and digest-verified plaintext retained by listing/decompiler readers.
    listing_chunks,
    /// Revision-pinned semantic Listing scopes reused while the user scrolls within an address window.
    listing_view_rows,
    /// Decoded listing instructions and backend instruction P-code responses retained in memory.
    decoded_instructions,
    /// Generated function source, high-Pcode DTOs, CFG DTOs, and navigation mappings.
    generated_artifacts,
    /// Derived global-symbol maps retained while generated source views are queried.
    generated_global_symbols,
    /// Future bounded caches that retain source-file bytes in heap memory or mapped pages.
    source_file_bytes,
    /// Future compact function-summary caches; authoritative SQLite rows are not charged here.
    function_summaries,
    /// Future reusable reference-page caches; transient RPC result pages are not charged here.
    reference_pages,
    /// Future graph caches retained independently from generated function artifacts.
    graph_artifacts,
    /// Generated function artifacts held only by active callers when the retained artifact cache is full.
    transient_generated_artifacts,
    /// Sentinel equal to the number of categories; it is not a reservable cache pool.
    count
};

/// Distinguishes interactive reads from one-off scans when deciding whether to admit cached bytes.
enum class CacheAccessPattern : std::uint8_t {
    /// Retained interactive caches leave the bounded transient-read reserve available.
    interactive,
    /// One-shot bounded reads may use the reserved resident share but are never retained in an LRU.
    bounded_transient,
    /// Sequential scans leave their larger reserved portion of total resident budget available for interaction.
    sequential_scan
};

/// Reports one cache allocation's estimated retained bytes by memory representation.
/// Estimates are accounting units for cache-owned data and are not a measurement of process RSS.
struct CacheFootprint final {
    /// Estimated heap or native resident bytes owned by the cache entry.
    std::uint64_t resident_bytes{};
    /// Compressed bytes retained in memory, excluding compressed objects stored only on disk.
    std::uint64_t compressed_bytes{};
    /// File-backed bytes deliberately retained through mapped views; mappings still consume system memory.
    std::uint64_t mapped_bytes{};
};

/// Configures total and per-category limits for estimated cache-owned memory.
struct CacheBudgetLimits final {
    /// Maximum estimated resident bytes across all cache categories.
    std::uint64_t total_resident_bytes{};
    /// Maximum compressed bytes retained in memory across all cache categories.
    std::uint64_t total_compressed_bytes{};
    /// Maximum file-mapped bytes retained across all cache categories.
    std::uint64_t total_mapped_bytes{};
    /// Resident capacity withheld from sequential scans for interactive admissions.
    std::uint64_t interactive_reserve_bytes{};
    /// Resident capacity withheld from retained interactive caches for bounded one-shot reads.
    std::uint64_t bounded_transient_reserve_bytes{};
    /// Maximum resident/compressed/mapped footprint for each category, indexed by `CacheCategory`.
    std::array<CacheFootprint, static_cast<std::size_t>(CacheCategory::count)> category_limits{};

    /// Creates the default process budget used by listing and generated-source caches.
    CacheBudgetLimits();
};

/// Captures a consistent snapshot of aggregate and per-category cache reservations.
/// The counters include both cached entries and live leases held by active callers.
struct CacheBudgetSnapshot final {
    /// Current process-wide reserved bytes in each representation.
    CacheFootprint total;
    /// Current per-category reserved bytes, indexed by `CacheCategory`.
    std::array<CacheFootprint, static_cast<std::size_t>(CacheCategory::count)> by_category{};
};

/// Owns immutable cache limits and synchronized aggregate reservation counters shared by cache leases.
/// The ledger outlives its manager while any returned lease still pins accounted data.
class CacheBudgetLedger final {
public:
    /// Creates an accounting ledger with immutable per-category and process-wide limits.
    /// @param limits Byte budgets applied to every reservation made through the owning manager.
    explicit CacheBudgetLedger(CacheBudgetLimits limits);

private:
    /// Allows cache managers to create leases against this ledger and read immutable limits.
    friend class CacheBudgetManager;
    /// Allows leases to atomically grow reservations and release their charges.
    friend class CacheBudgetLease;

    /// Synchronizes aggregate and category counters across concurrent cache owners.
    mutable std::mutex mutex_;
    /// Immutable resident, compressed, mapped, and scan-reserve limits.
    CacheBudgetLimits limits_;
    /// Mutable aggregate and per-category reservations protected by `mutex_`.
    CacheBudgetSnapshot usage_;
};

/// RAII reservation whose lifetime tracks cached or in-flight ownership of estimated memory.
/// Cache values should store the lease beside the immutable block so eviction releases accounting only after all pins end.
class CacheBudgetLease final {
public:
    /// Creates an empty lease that does not reserve bytes until moved into a cache owner.
    CacheBudgetLease() = default;

    /// Releases reserved counters when the final owner of this lease is destroyed.
    ~CacheBudgetLease();

    /// Transfers the reservation and ledger ownership without changing aggregate accounting.
    /// @param other Lease whose reservation becomes owned by the new value.
    CacheBudgetLease(CacheBudgetLease&& other) noexcept;

    /// Releases this reservation, then takes ownership of another lease's counters.
    /// @param other Lease whose reservation becomes owned by this value.
    /// @return This lease after transfer.
    CacheBudgetLease& operator=(CacheBudgetLease&& other) noexcept;

    /// Prevents two independent owners from releasing the same reserved bytes.
    CacheBudgetLease(const CacheBudgetLease&) = delete;

    /// Prevents copy assignment from duplicating a single accounting reservation.
    CacheBudgetLease& operator=(const CacheBudgetLease&) = delete;

    /// Reserves additional bytes atomically without exceeding the shared limits.
    /// @param additional Estimated bytes added to this lease and its aggregate category.
    /// @param access Whether the caller is interactive or a sequential scan.
    /// @return True when the incremental reservation fits all category and process limits.
    [[nodiscard]] bool grow(CacheFootprint additional, CacheAccessPattern access);

    /// Returns the estimated bytes currently owned by this lease.
    /// @return Resident, compressed, and mapped byte charges held until reset or destruction.
    [[nodiscard]] CacheFootprint footprint() const noexcept;

    /// Releases this lease's complete reservation immediately and leaves it empty.
    void reset() noexcept;

private:
    /// Restricts lease creation to the manager that first accounts the reservation.
    friend class CacheBudgetManager;

    /// Creates an empty lease bound to the selected shared ledger and category.
    /// @param ledger Process-shared counters that this lease will grow and release.
    /// @param category Category whose independent limit applies to this reservation.
    /// @param initial Initial footprint, normally empty before the first `grow` call.
    CacheBudgetLease(std::shared_ptr<CacheBudgetLedger> ledger, CacheCategory category, CacheFootprint initial);

    /// Shared ledger retained so accounting remains valid after the manager itself is destroyed.
    std::shared_ptr<CacheBudgetLedger> ledger_;
    /// Category whose counters receive every byte held by this lease.
    CacheCategory category_{CacheCategory::listing_chunks};
    /// Complete charge removed from the ledger by `reset` or destruction.
    CacheFootprint footprint_;
};

/// Coordinates process-wide cache reservations while leaving cache-specific eviction to each owner.
/// A denied admission lets the cache evict its own unpinned LRU entries or skip caching the new value.
class CacheBudgetManager final {
public:
    /// Creates a manager with the default RAM-conscious runtime limits.
    CacheBudgetManager();

    /// Creates a manager with explicit limits, primarily for small deterministic cache-policy tests.
    /// @param limits Total and per-category byte limits applied by future leases.
    explicit CacheBudgetManager(CacheBudgetLimits limits);

    /// Atomically reserves an initial footprint when its category and process limits permit it.
    /// @param category Cache pool that retains the represented bytes.
    /// @param footprint Estimated resident, compressed, and mapped bytes to reserve.
    /// @param access Admission class that preserves either the transient-read or interactive reserve.
    /// @return A move-only lease, or empty when any configured limit would be exceeded.
    [[nodiscard]] std::optional<CacheBudgetLease> try_reserve(CacheCategory category, CacheFootprint footprint,
                                                              CacheAccessPattern access) const;

    /// Returns the immutable limits supplied when this manager was created.
    /// @return Copy of the complete process and per-category limits.
    [[nodiscard]] CacheBudgetLimits limits() const;

    /// Returns aggregate and category reservations from one synchronized instant.
    /// @return Consistent byte counters for diagnostics and focused tests.
    [[nodiscard]] CacheBudgetSnapshot snapshot() const;

private:
    /// Shared ledger used by leases so accounting survives manager teardown while handles remain pinned.
    std::shared_ptr<CacheBudgetLedger> ledger_;
};

/// Returns the process-wide budget shared by default-created project and RPC cache owners.
/// @return Shared manager with standard limits; tests can inject an isolated manager with smaller limits.
[[nodiscard]] std::shared_ptr<CacheBudgetManager> shared_runtime_cache_budget();

namespace cache_budget_detail {

/// Tests whether a current byte total can safely add a charge without crossing a configured limit.
/// @param current Current aggregate or category byte count.
/// @param additional New charge requested by a cache owner.
/// @param maximum Configured upper bound for the same byte representation.
/// @return True only when addition cannot overflow and remains within the limit.
[[nodiscard]] bool fits(std::uint64_t current, std::uint64_t additional, std::uint64_t maximum) noexcept {
    return current <= maximum && additional <= maximum - current;
}

/// Adds a byte footprint after `fits` has established that each component remains representable.
/// @param current Byte counters receiving the charge.
/// @param additional New resident, compressed, and mapped bytes.
void add(CacheFootprint& current, CacheFootprint additional) noexcept {
    current.resident_bytes += additional.resident_bytes;
    current.compressed_bytes += additional.compressed_bytes;
    current.mapped_bytes += additional.mapped_bytes;
}

/// Removes a released footprint defensively so teardown cannot wrap an accounting counter.
/// @param current Byte counters losing the charge.
/// @param released Resident, compressed, and mapped bytes held by the completed lease.
void subtract(CacheFootprint& current, CacheFootprint released) noexcept {
    current.resident_bytes = released.resident_bytes > current.resident_bytes ? 0U
                                                                               : current.resident_bytes - released.resident_bytes;
    current.compressed_bytes = released.compressed_bytes > current.compressed_bytes
                                   ? 0U
                                   : current.compressed_bytes - released.compressed_bytes;
    current.mapped_bytes = released.mapped_bytes > current.mapped_bytes ? 0U : current.mapped_bytes - released.mapped_bytes;
}

/// Converts a cache category to its fixed per-category counter index.
/// @param category Category selected by the cache owner.
/// @return A valid index, or empty for an out-of-range enum value supplied by a malformed caller.
[[nodiscard]] std::optional<std::size_t> index(CacheCategory category) noexcept {
    const auto value = static_cast<std::size_t>(category);
    if (value >= static_cast<std::size_t>(CacheCategory::count))
        return std::nullopt;
    return value;
}

} // namespace cache_budget_detail

/// Creates the standard category caps with a bounded total for the backend process.
CacheBudgetLimits::CacheBudgetLimits()
    : total_resident_bytes(512ULL * 1024ULL * 1024ULL), total_compressed_bytes(128ULL * 1024ULL * 1024ULL),
      total_mapped_bytes(512ULL * 1024ULL * 1024ULL), interactive_reserve_bytes(64ULL * 1024ULL * 1024ULL),
      bounded_transient_reserve_bytes(32ULL * 1024ULL * 1024ULL),
      category_limits{{{512ULL * 1024ULL * 1024ULL, 128ULL * 1024ULL * 1024ULL, 0U},
                       {16ULL * 1024ULL * 1024ULL, 0U, 0U},
                       {16ULL * 1024ULL * 1024ULL, 0U, 0U},
                       {96ULL * 1024ULL * 1024ULL, 0U, 0U},
                       {64ULL * 1024ULL * 1024ULL, 0U, 0U}, // generated_global_symbols
                       {64ULL * 1024ULL * 1024ULL, 0U, 512ULL * 1024ULL * 1024ULL},
                       {32ULL * 1024ULL * 1024ULL, 0U, 0U},
                       {16ULL * 1024ULL * 1024ULL, 0U, 0U},
                       {64ULL * 1024ULL * 1024ULL, 0U, 0U},
                       // A single large generated function may exceed the retained-artifact cap. Keep it transient,
                       // with an aggregate 128 MiB ceiling and the unchanged 512 MiB process-wide resident limit.
                       {128ULL * 1024ULL * 1024ULL, 0U, 0U}}} {}

/// Creates an accounting ledger with the configured immutable limits.
/// @param limits Total and per-category budgets applied to reservations.
CacheBudgetLedger::CacheBudgetLedger(CacheBudgetLimits limits) : limits_(std::move(limits)) {}

/// Creates an empty lease bound to its initial manager and accounting category.
/// @param ledger Shared aggregate counters retained for the lifetime of the lease.
/// @param category Cache pool that owns the reservation.
/// @param initial Initial footprint already represented in the ledger.
CacheBudgetLease::CacheBudgetLease(std::shared_ptr<CacheBudgetLedger> ledger, CacheCategory category,
                                   CacheFootprint initial)
    : ledger_(std::move(ledger)), category_(category), footprint_(initial) {}

/// Releases any remaining reservation as the lease leaves scope.
CacheBudgetLease::~CacheBudgetLease() {
    reset();
}

/// Transfers ledger and byte ownership without changing the recorded usage.
/// @param other Lease whose byte charge becomes owned by the destination.
CacheBudgetLease::CacheBudgetLease(CacheBudgetLease&& other) noexcept
    : ledger_(std::move(other.ledger_)), category_(other.category_), footprint_(std::exchange(other.footprint_, {})) {}

/// Releases the destination's current charge and then takes the source lease.
/// @param other Lease whose byte charge becomes owned by the destination.
/// @return This lease after its previous charge has been replaced.
CacheBudgetLease& CacheBudgetLease::operator=(CacheBudgetLease&& other) noexcept {
    if (this == &other)
        return *this;
    reset();
    ledger_ = std::move(other.ledger_);
    category_ = other.category_;
    footprint_ = std::exchange(other.footprint_, {});
    return *this;
}

/// Adds bytes only when both aggregate and selected-category limits still permit them.
/// @param additional New estimated bytes to attach to this pinned owner.
/// @param access Admission class controlling the retained-cache, transient-read, or scan reserve.
/// @return True when every resident/compressed/mapped counter was updated atomically.
bool CacheBudgetLease::grow(CacheFootprint additional, CacheAccessPattern access) {
    if (!ledger_)
        return false;
    const auto position = cache_budget_detail::index(category_);
    if (!position)
        return false;
    std::scoped_lock lock(ledger_->mutex_);
    const auto& limits = ledger_->limits_;
    const auto& current = ledger_->usage_.by_category[*position];
    auto maximum_resident = limits.total_resident_bytes;
    if (access == CacheAccessPattern::interactive)
        maximum_resident = limits.bounded_transient_reserve_bytes >= maximum_resident
                               ? 0U
                               : maximum_resident - limits.bounded_transient_reserve_bytes;
    else if (access == CacheAccessPattern::sequential_scan)
        maximum_resident = limits.interactive_reserve_bytes >= maximum_resident
                               ? 0U
                               : maximum_resident - limits.interactive_reserve_bytes;
    const auto& category_limit = limits.category_limits[*position];
    if (!cache_budget_detail::fits(ledger_->usage_.total.resident_bytes, additional.resident_bytes,
                                  maximum_resident) ||
        !cache_budget_detail::fits(ledger_->usage_.total.compressed_bytes, additional.compressed_bytes,
                                  limits.total_compressed_bytes) ||
        !cache_budget_detail::fits(ledger_->usage_.total.mapped_bytes, additional.mapped_bytes,
                                  limits.total_mapped_bytes) ||
        !cache_budget_detail::fits(current.resident_bytes, additional.resident_bytes, category_limit.resident_bytes) ||
        !cache_budget_detail::fits(current.compressed_bytes, additional.compressed_bytes,
                                  category_limit.compressed_bytes) ||
        !cache_budget_detail::fits(current.mapped_bytes, additional.mapped_bytes, category_limit.mapped_bytes))
        return false;
    cache_budget_detail::add(ledger_->usage_.total, additional);
    cache_budget_detail::add(ledger_->usage_.by_category[*position], additional);
    cache_budget_detail::add(footprint_, additional);
    return true;
}

/// Reads the lease-local charge without acquiring the shared ledger lock.
/// @return The bytes retained by this lease; concurrent mutation of one lease is not supported.
CacheFootprint CacheBudgetLease::footprint() const noexcept {
    return footprint_;
}

/// Removes this lease's charge once, then drops its shared ledger reference.
void CacheBudgetLease::reset() noexcept {
    if (!ledger_)
        return;
    if (const auto position = cache_budget_detail::index(category_)) {
        std::scoped_lock lock(ledger_->mutex_);
        cache_budget_detail::subtract(ledger_->usage_.total, footprint_);
        cache_budget_detail::subtract(ledger_->usage_.by_category[*position], footprint_);
    }
    footprint_ = {};
    ledger_.reset();
}

/// Creates a shared ledger with the standard runtime cache limits.
CacheBudgetManager::CacheBudgetManager() : CacheBudgetManager(CacheBudgetLimits{}) {}

/// Creates a shared ledger with explicitly supplied total and category limits.
/// @param limits Per-cache and aggregate bounds that remain immutable for this manager's lifetime.
CacheBudgetManager::CacheBudgetManager(CacheBudgetLimits limits)
    : ledger_(std::make_shared<CacheBudgetLedger>(std::move(limits))) {}

/// Reserves bytes through the shared ledger or declines admission without mutating counters.
/// @param category Cache pool that owns the new lease.
/// @param footprint Estimated retained bytes for the cache value or temporary pinned block.
/// @param access Retained interactive, bounded transient, or sequential scan admission priority.
/// @return A lease that must be stored beside the represented allocation, or empty on pressure.
std::optional<CacheBudgetLease> CacheBudgetManager::try_reserve(CacheCategory category, CacheFootprint footprint,
                                                                CacheAccessPattern access) const {
    const auto position = cache_budget_detail::index(category);
    if (!position)
        return std::nullopt;
    CacheBudgetLease lease{ledger_, category, {}};
    if (!lease.grow(footprint, access))
        return std::nullopt;
    return lease;
}

/// Returns the immutable budget configuration for this process manager.
/// @return A value copy safe for diagnostics and focused policy tests.
CacheBudgetLimits CacheBudgetManager::limits() const {
    return ledger_->limits_;
}

/// Copies aggregate counters while holding the ledger mutex for a consistent view.
/// @return Resident, compressed, and mapped reservations by category and in total.
CacheBudgetSnapshot CacheBudgetManager::snapshot() const {
    std::scoped_lock lock(ledger_->mutex_);
    return ledger_->usage_;
}

/// Creates the process-wide manager shared by default project readers and RPC source caches.
/// @return One stable shared manager with standard backend cache limits.
std::shared_ptr<CacheBudgetManager> shared_runtime_cache_budget() {
    static const auto manager = std::make_shared<CacheBudgetManager>();
    return manager;
}

} // namespace recode::runtime::storage
