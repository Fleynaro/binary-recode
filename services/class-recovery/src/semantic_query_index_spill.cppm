// Module purpose: This module owns spill policy for a Program Semantic Model's deterministic query postings and
// canonical fact rows and payload arenas. Ordinary rows use bounded model mappings; explicitly selected fact families
// share a separate temporary page file with one per-model/process LRU payload budget. Fact pages are written with bounded
// file I/O rather than a writable whole-file mapping, and typed reads copy values while page leases are pinned. Model-
// owned files disappear on release.
module;
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
#include <zlib.h>

export module recode.service.class_recovery.query_index_spill;

import std;
import recode.core.contracts.class_recovery;
import recode.core.contracts.semantic_paged_row_view;
import recode.core.contracts.semantic_row_page_store;
import recode.core.diagnostics;
import recode.observability.telemetry;

namespace recode::services::class_recovery {

using recode::core::DiagnosticCode;
using recode::core::Error;
using recode::core::Result;
using namespace recode::core::contracts;
namespace telemetry = recode::observability::telemetry;

/// Defines the physical budget for fixed-layout semantic rows without changing their canonical values.
/// Rebuildable postings and selected authoritative fixed-layout rows remain immutable while backed; fact rows are
/// serialized from canonical sequences and rebound after decoding.
export struct SemanticQueryIndexSpillOptions final {
    /// Maximum combined ordinary vector-capacity bytes retained before fixed-layout semantic rows are mapped.
    std::uint64_t maximum_resident_bytes{64ULL * 1024ULL * 1024ULL};
    /// Maximum aligned row payload bytes allowed in one temporary mapping.
    std::uint64_t maximum_spill_bytes{2ULL * 1024ULL * 1024ULL * 1024ULL};
    /// Optional directory for temporary mapped files; an empty path uses the operating-system temp directory.
    std::filesystem::path temporary_directory;
    /// Enables bounded page backing for derived query postings after spill.
    /// This keeps occurrence/context-to-row indexes inside the same model/process page-cache limits as facts.
    bool page_back_query_postings{true};
    /// Enables bounded page backing for type evidence after spill.
    /// This policy defaults to true and can be disabled independently.
    bool page_back_type_evidence{true};
    /// Enables bounded page backing for operation, boundary, and value-use roles after spill.
    /// This policy defaults to true and can be disabled independently.
    bool page_back_use_observations{true};
    /// Enables bounded page backing for resumable pointer-transfer cursors after spill.
    /// This policy defaults to true and can be disabled independently.
    bool page_back_pending_dependencies{true};
    /// Enables bounded page backing for pointer-to-region memberships after spill.
    /// This policy defaults to true and can be disabled independently.
    bool page_back_points_to_facts{true};
    /// Enables bounded page backing for exact-value groups, semantic quantity domains, and their flat membership and
    /// points-to support arenas as one related value-relation family. This policy defaults to true.
    bool page_back_value_relation_indexes{true};
    /// Enables bounded page backing for region-lifetime escape facts after spill.
    /// This policy defaults to true and can be disabled independently.
    bool page_back_escape_facts{true};
    /// Enables bounded page backing for field rows, numeric packed-bit/affine payloads, and selected field text.
    /// Page-backed views copy selected strings so eviction cannot invalidate them; this defaults to true.
    bool page_back_field_observations{true};
    /// Enables bounded page backing for relation rows, numeric support/proof payloads, and selected relation text.
    /// Page-backed views copy selected strings so eviction cannot invalidate them; this defaults to true.
    bool page_back_relation_facts{true};
    /// Enables bounded page backing for durable node-identity rows, occurrence permutation, and identity text.
    /// Page-backed reads copy only one entry's text so views do not pin evictable pages; this defaults to true.
    bool page_back_node_identities{true};
    /// Enables bounded page backing for memory-state fact headers and their encoded nested payload bytes.
    /// Owning facts are reconstructed by checked copy-out reads; this defaults to true.
    bool page_back_memory_state_facts{true};
    /// Enables bounded page backing for fixed context descriptors. This policy defaults to true and is independent
    /// from `page_back_context_payloads` so storage policy can be measured separately for rows and nested evidence.
    bool page_back_context_rows{true};
    /// Enables bounded page backing for predicate text, caller alternatives, typed guards, route descriptors, and
    /// route predicates. Views copy out only one selected context payload so cache eviction cannot invalidate spans.
    /// This policy defaults to true and can be disabled independently.
    bool page_back_context_payloads{true};
    /// Enables bounded page backing for machine-image read descriptors and their address-space/digest text.
    /// Page-backed views copy out only the selected strings; this policy defaults to true and can be disabled alone.
    bool page_back_machine_data_read_rows{true};
    /// Enables bounded page backing for unresolved-frontier rows and their reason/explanation text after spill.
    /// This policy defaults to true and can be disabled independently.
    bool page_back_frontiers{true};
    /// Enables bounded page backing for indirect-call facts, proof edges, candidate ranges, and address-space text.
    /// Page-backed views copy only the candidate names needed by the selected fact. This defaults to true.
    bool page_back_indirect_call_targets{true};
    /// Enables bounded page backing for exact-source function/range rows and address-space/module/digest text.
    /// Page-backed range views copy only the selected text bundle so cache eviction cannot invalidate a view.
    bool page_back_source_body_ranges{true};
    /// Enables bounded page backing for abstract-region rows, address-space descriptors, and identity text.
    /// Page-backed views copy selected strings so eviction cannot invalidate them.
    bool page_back_abstract_regions{true};
    /// Enables bounded page backing for global-storage identity rows, interned label descriptors, identity text,
    /// and access handles. Returned views copy only the selected text ranges so page eviction cannot invalidate them.
    bool page_back_global_storage_identities{true};
    /// Enables bounded page backing for durable CFG edge identity rows and stable/canonical identity text.
    /// Page-backed views copy both selected strings so cache eviction cannot invalidate them.
    bool page_back_cfg_edge_identities{true};
    /// Enables bounded page backing for symbolic function-entry inputs without a local Global DFG value node.
    bool page_back_implicit_entry_ports{true};
    /// Enables bounded page backing for fixed function-manifest rows and their flat identity-text arena.
    /// ABI/effect profile values are deduplicated byte ranges in that paged arena.
    bool page_back_function_manifests{true};
    /// Enables bounded page backing for source-image region, relocation, module-coverage rows, and text arenas.
    bool page_back_program_data_manifest{true};
    /// Enables bounded page backing for semantic tag assignments, interned-name descriptors, and label text.
    /// Page-backed views copy the selected label so cache eviction cannot invalidate it.
    bool page_back_semantic_tag_assignments{true};
    /// Enables bounded page backing for observed-layout shape headers.
    bool page_back_observed_layout_shape_rows{true};
    /// Enables bounded page backing for observed-layout field rows, memberships, packed-bit mappings, array strides,
    /// and value-kind rows. Internal fact views retain lazy row ranges instead of pinning page frames.
    bool page_back_observed_layout_shape_payloads{true};
    /// Enables bounded page backing for compact object-group headers; memberships and origin text have independent
    /// page policies so callers can tune those payloads separately.
    bool page_back_object_group_rows{true};
    /// Enables bounded page backing for object-group root, field, related-group, and memory-state memberships.
    /// Checked range views stay lazy and copy one selected membership row at a time; this defaults to true.
    bool page_back_object_group_memberships{true};
    /// Enables bounded page backing for interned object-group origin address-space descriptors and text.
    /// Returned origins own their selected address-space name, so page eviction cannot invalidate the view.
    bool page_back_object_group_origin_text{true};
    /// Enables bounded page backing for ABI virtual-table fact/support/read rows.
    bool page_back_virtual_table_metadata{true};
    /// Enables bounded page backing for virtual-table ABI labels, explanations, address-space names, and digests.
    /// Returned facts own copied text so page eviction cannot invalidate their strings.
    bool page_back_virtual_table_metadata_text{true};
    /// Enables bounded page backing for external lifetime and no-write contract rows and their compact text.
    bool page_back_external_effect_contracts{true};
    /// Payload size of one immutable page loaded from a fact spill file.
    std::size_t page_size_bytes{64U * 1024U};
    /// Hard per-model payload budget for cached fact pages; allocator metadata is additional bounded overhead.
    std::size_t maximum_page_cache_bytes{4U * 1024U * 1024U};
};

namespace detail {

/// Caps all live semantic spill files owned by this process, including simultaneously retained model generations.
/// Sixteen GiB admits the measured L7 query index and the projected dense L11 fact pages while bounding concurrent
/// model generations; the per-model option and free-space preflight impose their own, usually lower limits.
inline constexpr std::uint64_t query_index_process_spill_byte_limit{16ULL * 1024ULL * 1024ULL * 1024ULL};

/// Caps page-frame payloads retained across concurrently live semantic-index spill providers.
inline constexpr std::uint64_t query_index_process_page_cache_byte_limit{64ULL * 1024ULL * 1024ULL};

/// Reports whether any semantic table family requests the configured immutable fact-page cache.
/// @param options Independent row/payload policies for every derived and authoritative spill family.
/// @return True when the shared spill file must be created with the configured page and cache limits.
[[nodiscard]] constexpr bool any_page_backing_enabled(const SemanticQueryIndexSpillOptions& options) noexcept {
    return options.page_back_query_postings || options.page_back_type_evidence || options.page_back_use_observations ||
        options.page_back_pending_dependencies || options.page_back_points_to_facts ||
        options.page_back_value_relation_indexes || options.page_back_escape_facts ||
        options.page_back_field_observations || options.page_back_relation_facts || options.page_back_node_identities ||
        options.page_back_memory_state_facts || options.page_back_context_rows || options.page_back_context_payloads ||
        options.page_back_machine_data_read_rows || options.page_back_frontiers ||
        options.page_back_indirect_call_targets || options.page_back_source_body_ranges ||
        options.page_back_abstract_regions || options.page_back_global_storage_identities ||
        options.page_back_cfg_edge_identities || options.page_back_implicit_entry_ports ||
        options.page_back_function_manifests || options.page_back_program_data_manifest ||
        options.page_back_semantic_tag_assignments || options.page_back_observed_layout_shape_rows ||
        options.page_back_observed_layout_shape_payloads || options.page_back_object_group_rows ||
        options.page_back_object_group_memberships || options.page_back_object_group_origin_text ||
        options.page_back_virtual_table_metadata || options.page_back_virtual_table_metadata_text ||
        options.page_back_external_effect_contracts;
}

/// Tracks mapped bytes across independent analyzer instances so per-model limits cannot multiply without bound.
inline std::atomic<std::uint64_t> active_query_index_spill_bytes{};

/// Tracks page payload reservations across independent model generations.
inline std::atomic<std::uint64_t> active_query_index_page_bytes{};

/// Describes one live spill provider that can return unpinned page frames to the shared process budget.
/// Retains a provider identity and a weak-owner callback for cross-model page reclamation.
struct ProcessPageCacheEvictionProvider final {
    /// Monotonic provider identity used to avoid re-entering the requesting provider's page lock.
    std::uint64_t id{};
    /// Attempts to free at least the requested page payload bytes and reports the bytes actually released.
    std::function<std::size_t(std::size_t)> evict_unpinned_bytes;
};

/// Coordinates fair cross-provider reclamation without holding the registry mutex while invoking providers.
/// Provider callbacks use try-locks, so concurrent misses cannot form a cycle of page-cache mutex waits.
class ProcessPageCacheEvictionRegistry final {
public:
    /// Registers one page store as a possible source of evictable cache frames.
    /// @param callback Weak-owner callback that returns unpinned frame bytes to the global budget.
    /// @return Nonzero registration identity used for exclusion and removal.
    /// @errors Throws when identity space is exhausted or the callback cannot be retained.
    [[nodiscard]] std::uint64_t register_provider(
        std::function<std::size_t(std::size_t)> callback) {
        std::lock_guard lock{mutex_};
        if (next_provider_id_ == 0U || next_provider_id_ == std::numeric_limits<std::uint64_t>::max())
            throw std::overflow_error{"Semantic page-cache provider identity space is exhausted"};
        const auto id = next_provider_id_++;
        providers_.push_back(ProcessPageCacheEvictionProvider{id, std::move(callback)});
        return id;
    }

    /// Removes a provider after its owning spill file begins destruction.
    /// @param provider_id Registration identity returned by `register_provider`.
    /// @post A future reclamation snapshot will not call this provider.
    void unregister_provider(std::uint64_t provider_id) noexcept {
        try {
            std::lock_guard lock{mutex_};
            const auto previous_size = providers_.size();
            std::erase_if(providers_, [provider_id](const ProcessPageCacheEvictionProvider& provider) {
                return provider.id == provider_id;
            });
            if (providers_.empty())
                next_start_ = 0U;
            else if (previous_size != providers_.size())
                next_start_ %= providers_.size();
        } catch (...) {
            // Provider callbacks are weak-owner guarded, so a stale registry entry cannot keep a mapping alive.
        }
    }

    /// Returns callbacks in a rotating order while excluding the provider already locked by the requester.
    /// @param excluded_provider_id Provider whose page mutex is held by the requesting page fault.
    /// @return Independent callback snapshot; no registry lock is held while callbacks execute.
    [[nodiscard]] std::vector<ProcessPageCacheEvictionProvider> snapshot_except(
        std::uint64_t excluded_provider_id) {
        std::lock_guard lock{mutex_};
        std::vector<ProcessPageCacheEvictionProvider> result;
        if (providers_.empty())
            return result;
        result.reserve(providers_.size());
        const auto start = next_start_ % providers_.size();
        for (std::size_t distance = 0U; distance < providers_.size(); ++distance) {
            const auto& provider = providers_[(start + distance) % providers_.size()];
            if (provider.id != excluded_provider_id)
                result.push_back(provider);
        }
        next_start_ = (start + 1U) % providers_.size();
        return result;
    }

private:
    /// Serializes provider registration and round-robin start-position updates.
    std::mutex mutex_;
    /// Live providers in registration order; callback captures are required to hold only weak owners.
    std::vector<ProcessPageCacheEvictionProvider> providers_;
    /// Next snapshot's starting ordinal, rotated to avoid favoring the first registered model forever.
    std::size_t next_start_{};
    /// Next nonzero identity assigned to a registered spill provider.
    std::uint64_t next_provider_id_{1U};
};

/// Returns the process-wide registry shared by all live semantic spill mappings.
/// @return Function-local singleton whose lifetime spans every page-store provider.
[[nodiscard]] inline ProcessPageCacheEvictionRegistry& process_page_cache_eviction_registry() {
    static ProcessPageCacheEvictionRegistry registry;
    return registry;
}

/// Saturates page-cache counters into the signed integer representation accepted by telemetry fields.
/// @param value Unsigned byte or event count emitted by the bounded storage layer.
/// @return Signed count saturated at the maximum representable 64-bit telemetry value.
[[nodiscard]] std::int64_t telemetry_count(std::uint64_t value) noexcept;

/// Owns one temporary file and its shared writable mapping for the model's derived query postings.
/// @invariants The mapping size is fixed before any row span is attached, and cleanup is tied to the last shared owner.
class TemporaryMappedIndexFile final : public ISemanticRowPageStore {
public:
    /// Creates an auto-cleaned mapping of the requested fixed byte size.
    /// @param requested_directory Caller-selected temporary directory, or an empty path for the OS temp directory.
    /// @param byte_count Nonzero mapping length that must fit the host's addressable size type.
    /// @param participates_in_page_cache True only for mappings published as bounded immutable page stores.
    /// @return Shared file owner; page-store mode writes by bounded file I/O and does not map the full fact file.
    /// @errors Returns resource_unavailable when a temporary file or mapping cannot be created.
    [[nodiscard]] static Result<std::shared_ptr<TemporaryMappedIndexFile>> create(
        const std::filesystem::path& requested_directory, std::size_t byte_count,
        std::size_t page_size_bytes, std::size_t maximum_page_cache_bytes,
        bool participates_in_page_cache = false) {
        if (byte_count == 0U)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic query-index spill requires a nonempty mapping"));
        if (page_size_bytes == 0U || maximum_page_cache_bytes < page_size_bytes)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic fact-page cache must hold at least one full page"));
        if (byte_count > query_index_process_spill_byte_limit)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic query-index mapping exceeds the process-wide spill limit"));
        auto active_bytes = active_query_index_spill_bytes.load(std::memory_order_relaxed);
        while (active_bytes <= query_index_process_spill_byte_limit &&
               byte_count <= query_index_process_spill_byte_limit - active_bytes) {
            if (active_query_index_spill_bytes.compare_exchange_weak(
                    active_bytes, active_bytes + byte_count, std::memory_order_acq_rel,
                    std::memory_order_relaxed))
                break;
        }
        if (active_bytes > query_index_process_spill_byte_limit ||
            byte_count > query_index_process_spill_byte_limit - active_bytes)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Concurrent query-index mappings exceed the process-wide spill limit"));
        const auto release_process_reservation = [byte_count](void*) noexcept {
            active_query_index_spill_bytes.fetch_sub(byte_count, std::memory_order_acq_rel);
        };
        std::unique_ptr<void, decltype(release_process_reservation)> budget_lease{
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(1U)), release_process_reservation};
        std::error_code filesystem_error;
        const auto directory = requested_directory.empty() ? std::filesystem::temp_directory_path(filesystem_error)
                                                           : requested_directory;
        if (filesystem_error) {
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "The operating-system temporary directory is unavailable"));
        }
        std::filesystem::create_directories(directory, filesystem_error);
        if (filesystem_error) {
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "The semantic query-index spill directory cannot be created"));
        }

        auto file = std::shared_ptr<TemporaryMappedIndexFile>{new TemporaryMappedIndexFile{}};
        file->byte_count_ = byte_count;
        file->page_size_bytes_ = page_size_bytes;
        file->maximum_resident_pages_ = maximum_page_cache_bytes / page_size_bytes;
        file->streamed_fact_page_store_ = participates_in_page_cache;
        file->process_budget_reservation_held_ = true;
        budget_lease.release();
        if (participates_in_page_cache) {
            try {
                constexpr std::size_t maximum_compressed_extent_bytes = 64U * 1024U;
                const auto compression_input_bytes = std::min(byte_count, maximum_compressed_extent_bytes);
                file->page_compression_buffer_.resize(
                    static_cast<std::size_t>(compressBound(static_cast<uLong>(compression_input_bytes))));
            } catch (const std::exception&) {
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "The semantic fact-page compression buffers cannot be allocated"));
            }
        }
#if defined(_WIN32)
        static std::atomic<std::uint64_t> next_file_ordinal{};
        for (std::uint32_t attempt = 0U; attempt < 32U; ++attempt) {
            const auto ordinal = next_file_ordinal.fetch_add(1U, std::memory_order_relaxed);
            const auto name = L"recode-semantic-query-index-" + std::to_wstring(GetCurrentProcessId()) + L"-" +
                              std::to_wstring(ordinal) + L".tmp";
            const auto path = directory / name;
            const auto handle = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE,
                                            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                                            CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
            if (handle == INVALID_HANDLE_VALUE) {
                if (GetLastError() == ERROR_FILE_EXISTS || GetLastError() == ERROR_ALREADY_EXISTS)
                    continue;
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "The temporary query-index spill file cannot be opened"));
            }
            file->file_handle_ = handle;
            break;
        }
        if (file->file_handle_ == INVALID_HANDLE_VALUE)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "A unique temporary query-index spill file cannot be allocated"));
        if (!participates_in_page_cache) {
            LARGE_INTEGER length{};
            length.QuadPart = static_cast<LONGLONG>(byte_count);
            if (!SetFilePointerEx(static_cast<HANDLE>(file->file_handle_), length, nullptr, FILE_BEGIN) ||
                !SetEndOfFile(static_cast<HANDLE>(file->file_handle_)))
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "The temporary query-index spill file cannot be sized"));
            const auto mapping = CreateFileMappingW(static_cast<HANDLE>(file->file_handle_), nullptr, PAGE_READWRITE,
                                                    static_cast<DWORD>(static_cast<std::uint64_t>(byte_count) >> 32U),
                                                    static_cast<DWORD>(byte_count), nullptr);
            if (!mapping)
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "The temporary query-index spill mapping cannot be created"));
            file->mapping_handle_ = mapping;
            file->view_ = MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS, 0U, 0U, byte_count);
            if (!file->view_)
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "The temporary query-index spill view cannot be mapped"));
        }
#else
        static std::atomic<std::uint64_t> next_file_ordinal{};
        const auto pattern = directory / ("recode-semantic-query-index-" +
                                          std::to_string(next_file_ordinal.fetch_add(1U,
                                                                                    std::memory_order_relaxed)) +
                                          "-XXXXXX");
        auto native_path = pattern.string();
        std::vector<char> mutable_path(native_path.begin(), native_path.end());
        mutable_path.push_back('\0');
        const int descriptor = mkstemp(mutable_path.data());
        if (descriptor < 0)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "The temporary query-index spill file cannot be created"));
        file->file_descriptor_ = descriptor;
        if (unlink(mutable_path.data()) != 0) {
            // Keep the generated path so the owner can retry cleanup after closing the descriptor.
            file->temporary_path_ = mutable_path.data();
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "The temporary query-index spill file cannot be prepared"));
        }
        if (!participates_in_page_cache) {
            if (ftruncate(descriptor, static_cast<off_t>(byte_count)) != 0)
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "The temporary query-index spill file cannot be prepared"));
            file->view_ = mmap(nullptr, byte_count, PROT_READ | PROT_WRITE, MAP_SHARED, descriptor, 0);
            if (file->view_ == MAP_FAILED) {
                file->view_ = nullptr;
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "The temporary query-index spill view cannot be mapped"));
            }
        }
#endif
        if (participates_in_page_cache) {
            try {
                const std::weak_ptr<TemporaryMappedIndexFile> weak_file{file};
                file->page_cache_provider_id_ = process_page_cache_eviction_registry().register_provider(
                    [weak_file](std::size_t requested_bytes) {
                        const auto owner = weak_file.lock();
                        return owner ? owner->evict_unpinned_pages_for_process_budget(requested_bytes) : 0U;
                    });
            } catch (const std::exception&) {
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "The semantic fact page provider cannot join the process cache"));
            }
        }
        return file;
    }

    /// Releases the mapping and closes the auto-deleted temporary backing file.
    ~TemporaryMappedIndexFile() {
        if (page_cache_provider_id_ != 0U)
            process_page_cache_eviction_registry().unregister_provider(page_cache_provider_id_);
#if defined(_WIN32)
        if (view_)
            UnmapViewOfFile(view_);
        if (mapping_handle_)
            CloseHandle(static_cast<HANDLE>(mapping_handle_));
        if (file_handle_ != INVALID_HANDLE_VALUE)
            CloseHandle(static_cast<HANDLE>(file_handle_));
#else
        if (view_)
            munmap(view_, byte_count_);
        if (file_descriptor_ >= 0)
            close(file_descriptor_);
        if (!temporary_path_.empty()) {
            std::error_code cleanup_error;
            std::filesystem::remove(temporary_path_, cleanup_error);
        }
#endif
        if (process_budget_reservation_held_)
            active_query_index_spill_bytes.fetch_sub(byte_count_, std::memory_order_acq_rel);
    }

    /// Returns the writable byte view used only while copying canonical query rows.
    /// @return Mapped storage base address, or null for streamed page-store files.
    [[nodiscard]] std::byte* writable_bytes() noexcept { return static_cast<std::byte*>(view_); }

    /// Returns the immutable byte view retained by published SemanticRowTable objects.
    /// @return Mapped storage base address, or null for streamed page-store files.
    [[nodiscard]] const std::byte* bytes() const noexcept { return static_cast<const std::byte*>(view_); }

    /// Reports the writable view bytes still mapped by this file owner.
    /// @return Full mapping length for contiguous backing or zero for streamed fact-page files.
    [[nodiscard]] std::size_t writable_mapping_bytes() const noexcept { return view_ ? byte_count_ : 0U; }

    /// Reports the physical bytes written by the compressed page store, excluding the in-memory page directory.
    /// @return On-disk page payload bytes, or zero for a mapped non-page file.
    [[nodiscard]] std::size_t physical_page_payload_bytes() const noexcept {
        return streamed_fact_page_store_ ? physical_page_payload_bytes_ : 0U;
    }

    /// Reports the directory's bounded in-memory footprint for compressed logical extents.
    /// @return Number of bytes retained by the page-to-file offset directory.
    [[nodiscard]] std::size_t compressed_page_directory_bytes() const noexcept {
        return compressed_page_extents_.capacity() * sizeof(CompressedPageExtent);
    }

    /// Reports pages whose serialized payload is smaller than the original logical page.
    /// @return Number of losslessly compressed pages.
    [[nodiscard]] std::size_t compressed_extent_count() const noexcept { return compressed_extent_count_; }

    /// Reports pages stored verbatim because compression would not reduce their size.
    /// @return Number of raw fallback pages.
    [[nodiscard]] std::size_t raw_extent_count() const noexcept { return raw_extent_count_; }

    /// Writes one bounded chunk into the temporary file without mapping its complete page-store payload.
    /// Page-store writers call this serially before sealing; immutable page reads begin only after sealing.
    /// @param byte_offset First destination byte in this file.
    /// @param source Immutable source bytes from a canonical table or bounded row chunk.
    /// @return No value after the entire chunk is written.
    /// @errors Returns invalid_argument for an escaping range and resource_unavailable for file-I/O failures.
    [[nodiscard]] Result<void> write_file_bytes(std::size_t byte_offset, std::span<const std::byte> source) {
        if (!streamed_fact_page_store_ || sealed_for_page_reads_ || byte_offset > byte_count_ ||
            source.size() > byte_count_ - byte_offset)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "The semantic fact page write range is invalid"));
        if (source.empty())
            return {};
        return append_page_store_bytes(byte_offset, source);
    }

    /// Returns the exact allocated mapping length.
    /// @return Mapping bytes, excluding filesystem metadata.
    [[nodiscard]] std::size_t size_bytes() const noexcept override { return byte_count_; }

    /// Reports the configured payload size of one page frame.
    /// @return Full page size in bytes; the final page can be shorter.
    [[nodiscard]] std::size_t page_size_bytes() const noexcept override { return page_size_bytes_; }

    /// Reports the strict page-frame count derived from the per-model byte budget.
    /// @return Maximum cached page count.
    [[nodiscard]] std::size_t maximum_resident_pages() const noexcept override {
        return maximum_resident_pages_;
    }

    /// Flushes writer changes and releases any mapping before immutable file-page reads begin.
    /// @return No value when file changes are synchronized and any writable view is released.
    /// @errors Returns resource_unavailable when the operating system cannot flush or release the mapping.
    [[nodiscard]] Result<void> seal_for_page_reads() {
        if (sealed_for_page_reads_)
            return {};
        if (streamed_fact_page_store_) {
            std::ranges::sort(compressed_page_extents_, {}, &CompressedPageExtent::logical_offset);
            std::uint64_t previous_logical_end{};
            for (const auto& extent : compressed_page_extents_) {
                const auto logical_limit = static_cast<std::uint64_t>(byte_count_);
                if (extent.logical_offset > logical_limit ||
                    extent.logical_size_bytes > logical_limit - extent.logical_offset ||
                    extent.logical_offset < previous_logical_end)
                    return std::unexpected(Error::make(
                        DiagnosticCode::invalid_argument,
                        "Semantic fact-page extents overlap or escape their logical backing range"));
                if (extent.stored_size_bytes == 0U || extent.logical_size_bytes == 0U ||
                    extent.physical_offset > physical_page_payload_bytes_ ||
                    extent.stored_size_bytes > physical_page_payload_bytes_ - extent.physical_offset ||
                    (extent.is_compressed() && extent.stored_size_bytes >= extent.logical_size_bytes) ||
                    (!extent.is_compressed() && extent.stored_size_bytes != extent.logical_size_bytes))
                    return std::unexpected(Error::make(
                        DiagnosticCode::invalid_argument,
                        "A semantic fact-page extent has an invalid physical encoding"));
                previous_logical_end = extent.logical_offset + extent.logical_size_bytes;
            }
        }
#if defined(_WIN32)
        if ((view_ && !FlushViewOfFile(view_, byte_count_)) ||
            !FlushFileBuffers(static_cast<HANDLE>(file_handle_)))
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "The semantic fact spill file could not be flushed"));
        if (view_ && !UnmapViewOfFile(view_))
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "The semantic fact spill writer mapping could not be released"));
        view_ = nullptr;
        if (mapping_handle_ && !CloseHandle(static_cast<HANDLE>(mapping_handle_)))
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "The semantic fact spill mapping handle could not be closed"));
        mapping_handle_ = nullptr;
#else
        if (view_ && msync(view_, byte_count_, MS_SYNC) != 0)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "The semantic fact spill file could not be flushed"));
        if (view_ && munmap(view_, byte_count_) != 0)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "The semantic fact spill writer mapping could not be released"));
        view_ = nullptr;
        if (file_descriptor_ >= 0 && fsync(file_descriptor_) != 0)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "The semantic fact spill file could not be synchronized"));
#endif
        sealed_for_page_reads_ = true;
        return {};
    }

    /// Pins one page through a bounded LRU and never exposes the writer mapping.
    /// @param page_index Zero-based page ordinal requested by a typed row view.
    /// @return A lease for immutable page bytes or a bounded storage diagnostic.
    /// @errors Returns invalid_argument for an invalid page and resource_unavailable when frames are pinned,
    ///         the process-wide limit is exhausted, or file I/O fails.
    [[nodiscard]] Result<PageLease> pin_page(std::size_t page_index) const override {
        std::lock_guard lock{page_mutex_};
        if (!sealed_for_page_reads_)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Semantic fact pages cannot be read before the writer is sealed"));
        const auto page_count = byte_count_ / page_size_bytes_ + (byte_count_ % page_size_bytes_ != 0U);
        if (page_index >= page_count)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic fact page ordinal is outside its backing file"));

        auto cached = page_frames_.find(page_index);
        if (cached != page_frames_.end()) {
            cached->second.last_use = ++page_use_clock_;
            return make_page_lease(page_index, cached->second.frame);
        }
        while (page_frames_.size() >= maximum_resident_pages_) {
            if (!evict_one_unpinned_page()) {
                ++page_statistics_.rejected_pins;
                const auto error = Error::make(
                    DiagnosticCode::resource_unavailable,
                    "Every semantic fact page frame is pinned by a live row read");
                log_page_store_failure("semantic_page_cache_capacity", error);
                return std::unexpected(error);
            }
        }

        const auto page_start = page_index * page_size_bytes_;
        const auto page_bytes = std::min(page_size_bytes_, byte_count_ - page_start);
        auto frame = load_page(page_index, page_start, page_bytes);
        if (!frame) {
            ++page_statistics_.rejected_pins;
            log_page_store_failure("semantic_page_cache_load", frame.error());
            return std::unexpected(frame.error());
        }
        try {
            cached = page_frames_.emplace(page_index, CachedPage{std::move(*frame), ++page_use_clock_}).first;
        } catch (const std::exception&) {
            const auto error = Error::make(DiagnosticCode::resource_unavailable,
                                           "A semantic fact page could not be admitted to the bounded cache");
            log_page_store_failure("semantic_page_cache_admission", error);
            return std::unexpected(error);
        }
        ++page_statistics_.page_loads;
        page_statistics_.peak_resident_pages = std::max(page_statistics_.peak_resident_pages, page_frames_.size());
        return make_page_lease(page_index, cached->second.frame);
    }

    /// Reports current frame residency and lifetime cache counters.
    /// @return Snapshot whose resident-page count never exceeds the configured per-model frame cap.
    [[nodiscard]] SemanticRowPageStoreStatistics statistics() const noexcept override {
        std::lock_guard lock{page_mutex_};
        auto result = page_statistics_;
        result.page_size_bytes = page_size_bytes_;
        result.maximum_resident_pages = maximum_resident_pages_;
        result.resident_pages = page_frames_.size();
        return result;
    }

private:
    /// Emits one structured warning for page failures without adding a span to every hot row access.
    /// @param stage Bounded failure category for cache admission or file loading.
    /// @param error Sanitized diagnostic without page contents or request payload data.
    void log_page_store_failure(std::string_view stage, const Error& error) const {
        telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", stage, error);
    }

    /// Owns one page payload and returns its byte reservation after every cache and lease owner releases it.
    struct PageFrame final {
        /// Immutable file bytes loaded into this page frame.
        std::vector<std::byte> bytes;
        /// Payload bytes reserved against the process-wide page-cache bound.
        std::size_t reserved_bytes{};
        /// Distinguishes a completed reservation from an allocation that failed midway.
        bool owns_reservation{};

        /// Releases the process-wide payload reservation after the final page lease disappears.
        ~PageFrame() {
            if (owns_reservation)
                active_query_index_page_bytes.fetch_sub(reserved_bytes, std::memory_order_acq_rel);
        }
    };

    /// Stores the last use ordinal alongside one page frame for deterministic LRU eviction.
    struct CachedPage final {
        /// Shared owner; an extra owner means a PageLease prevents eviction.
        std::shared_ptr<PageFrame> frame;
        /// Monotonic access ordinal used to find the least-recently-used unpinned frame.
        std::uint64_t last_use{};
    };

    /// Atomically reserves page payload bytes when the process-wide cache has enough free capacity.
    /// @param byte_count Exact bytes for the requested full or final page.
    /// @return True when this store owns the reservation.
    [[nodiscard]] static bool try_reserve_process_page_bytes(std::size_t byte_count) noexcept {
        auto active_bytes = active_query_index_page_bytes.load(std::memory_order_relaxed);
        while (active_bytes <= query_index_process_page_cache_byte_limit &&
               byte_count <= query_index_process_page_cache_byte_limit - active_bytes) {
            if (active_query_index_page_bytes.compare_exchange_weak(
                    active_bytes, active_bytes + byte_count, std::memory_order_acq_rel,
                    std::memory_order_relaxed))
                return true;
        }
        return false;
    }

    /// Reclaims unpinned frames across live providers before refusing a process-budget reservation.
    /// @param byte_count Exact bytes for the requested page payload.
    /// @return True when the process-wide reservation is acquired after local or cross-provider eviction.
    [[nodiscard]] bool reserve_process_page_bytes(std::size_t byte_count) const noexcept {
        if (byte_count > query_index_process_page_cache_byte_limit)
            return false;
        if (try_reserve_process_page_bytes(byte_count))
            return true;
        try {
            auto candidates = process_page_cache_eviction_registry().snapshot_except(page_cache_provider_id_);
            for (const auto& candidate : candidates) {
                const auto active_bytes = active_query_index_page_bytes.load(std::memory_order_acquire);
                const auto available_bytes = active_bytes >= query_index_process_page_cache_byte_limit
                    ? 0U
                    : query_index_process_page_cache_byte_limit - active_bytes;
                const auto needed_bytes = byte_count > available_bytes ? byte_count - available_bytes : 0U;
                if (needed_bytes != 0U) {
                    try {
                        static_cast<void>(candidate.evict_unpinned_bytes(needed_bytes));
                    } catch (...) {
                        // A busy or concurrently closing provider is skipped; other providers remain candidates.
                    }
                }
                if (try_reserve_process_page_bytes(byte_count))
                    return true;
            }
        } catch (...) {
            // The local LRU fallback below remains safe if a callback snapshot cannot be allocated.
        }
        return try_reserve_process_page_bytes(byte_count);
    }

    /// Removes the least-recently-used cached frame only if no outstanding lease pins it.
    /// @return True when one unpinned frame has been removed.
    bool evict_one_unpinned_page() const {
        auto victim = page_frames_.end();
        for (auto candidate = page_frames_.begin(); candidate != page_frames_.end(); ++candidate) {
            if (candidate->second.frame.use_count() != 1L)
                continue;
            if (victim == page_frames_.end() || candidate->second.last_use < victim->second.last_use)
                victim = candidate;
        }
        if (victim == page_frames_.end())
            return false;
        page_frames_.erase(victim);
        ++page_statistics_.page_evictions;
        return true;
    }

    /// Evicts this provider's least-recently-used unpinned frames under a nonblocking provider lock.
    /// @param requested_bytes Minimum page payload bytes to release for another provider.
    /// @return Bytes released, or zero if this store is busy or all frames are pinned.
    [[nodiscard]] std::size_t evict_unpinned_pages_for_process_budget(std::size_t requested_bytes) const {
        std::unique_lock lock{page_mutex_, std::try_to_lock};
        if (!lock.owns_lock() || requested_bytes == 0U)
            return 0U;
        std::size_t released_bytes{};
        std::size_t released_pages{};
        while (released_bytes < requested_bytes) {
            auto victim = page_frames_.end();
            for (auto candidate = page_frames_.begin(); candidate != page_frames_.end(); ++candidate) {
                if (candidate->second.frame.use_count() != 1L)
                    continue;
                if (victim == page_frames_.end() || candidate->second.last_use < victim->second.last_use)
                    victim = candidate;
            }
            if (victim == page_frames_.end())
                break;
            released_bytes += victim->second.frame->reserved_bytes;
            page_frames_.erase(victim);
            ++page_statistics_.page_evictions;
            ++released_pages;
        }
        lock.unlock();
        if (released_pages != 0U) {
            telemetry::log(telemetry::Severity::debug, "class_recovery",
                           "Reclaimed unpinned semantic fact pages for process-wide cache admission",
                           std::array{telemetry::Field{"requested_page_bytes", telemetry_count(requested_bytes)},
                                      telemetry::Field{"released_page_bytes", telemetry_count(released_bytes)},
                                      telemetry::Field{"released_page_count", telemetry_count(released_pages)}});
        }
        return released_bytes;
    }

    /// Maps one bounded logical write extent to its lossless physical encoding.
    struct CompressedPageExtent final {
        /// First logical byte covered by this extent.
        std::uint64_t logical_offset{};
        /// Physical file offset of the raw or compressed extent bytes.
        std::uint64_t physical_offset{};
        /// Number of bytes stored in the temporary file.
        std::uint32_t stored_size_bytes{};
        /// Number of logical bytes reconstructed by the extent.
        std::uint32_t logical_size_bytes{};

        /// True when stored bytes must be inflated before they are copied into a logical page frame.
        [[nodiscard]] bool is_compressed() const noexcept { return stored_size_bytes < logical_size_bytes; }
    };
    static_assert(sizeof(CompressedPageExtent) == 24U);

    /// Compresses an arbitrary logical range into bounded independent extents appended to the physical file.
    /// @param byte_offset First logical destination byte; writes may arrive in any order.
    /// @param source Canonical immutable bytes to preserve.
    /// @return No value after each extent and its logical-to-physical descriptor are retained.
    [[nodiscard]] Result<void> append_page_store_bytes(std::size_t byte_offset,
                                                       std::span<const std::byte> source) {
        if (byte_offset > byte_count_ || source.size() > byte_count_ - byte_offset)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "The semantic fact-page extent escapes its logical backing range"));
        constexpr std::size_t maximum_extent_bytes = 64U * 1024U;
        std::size_t copied{};
        while (copied < source.size()) {
            const auto extent_bytes = std::min(source.size() - copied, maximum_extent_bytes);
            const auto logical = source.subspan(copied, extent_bytes);
            uLongf compressed_size = static_cast<uLongf>(page_compression_buffer_.size());
            const auto compression_status = compress2(
                reinterpret_cast<Bytef*>(page_compression_buffer_.data()), &compressed_size,
                reinterpret_cast<const Bytef*>(logical.data()), static_cast<uLong>(logical.size()), Z_BEST_SPEED);
            if (compression_status != Z_OK)
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "A semantic fact extent could not be compressed"));
            const bool use_compressed = compressed_size < logical.size();
            const auto stored = use_compressed
                ? std::span<const std::byte>{
                      page_compression_buffer_.data(), static_cast<std::size_t>(compressed_size)}
                : logical;
            if (physical_page_payload_bytes_ > byte_count_ ||
                stored.size() > byte_count_ - physical_page_payload_bytes_)
                return std::unexpected(Error::make(
                    DiagnosticCode::resource_unavailable,
                    "Repeated semantic fact-page writes exceed the reserved logical spill-byte budget"));
            auto written = write_physical_file_bytes(physical_page_payload_bytes_, stored);
            if (!written)
                return written;
            try {
                compressed_page_extents_.push_back(CompressedPageExtent{
                    static_cast<std::uint64_t>(byte_offset + copied),
                    static_cast<std::uint64_t>(physical_page_payload_bytes_),
                    static_cast<std::uint32_t>(stored.size()),
                    static_cast<std::uint32_t>(logical.size())});
            } catch (const std::exception&) {
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "The semantic fact-page extent index cannot grow"));
            }
            physical_page_payload_bytes_ += stored.size();
            if (use_compressed)
                ++compressed_extent_count_;
            else
                ++raw_extent_count_;
            copied += extent_bytes;
        }
        return {};
    }

    /// Writes one encoded page payload at its append-only physical offset.
    /// @param byte_offset Destination offset within the compressed backing file.
    /// @param source Raw fallback or zlib-compressed page bytes.
    /// @return No value when the full payload has been written.
    [[nodiscard]] Result<void> write_physical_file_bytes(std::size_t byte_offset,
                                                         std::span<const std::byte> source) {
        if (byte_offset > static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()) ||
            source.size() > static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()) - byte_offset)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "The compressed semantic fact file offset is not representable"));
#if defined(_WIN32)
        LARGE_INTEGER position{};
        position.QuadPart = static_cast<LONGLONG>(byte_offset);
        if (!SetFilePointerEx(static_cast<HANDLE>(file_handle_), position, nullptr, FILE_BEGIN))
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "The compressed semantic fact file position cannot be selected"));
        std::size_t copied{};
        while (copied < source.size()) {
            const auto chunk = static_cast<DWORD>(std::min<std::size_t>(
                source.size() - copied, std::numeric_limits<DWORD>::max()));
            DWORD bytes_written{};
            if (!WriteFile(static_cast<HANDLE>(file_handle_), source.data() + copied, chunk, &bytes_written, nullptr) ||
                bytes_written == 0U)
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "A compressed semantic fact page cannot be written"));
            copied += bytes_written;
        }
#else
        std::size_t copied{};
        while (copied < source.size()) {
            const auto bytes_written = pwrite(file_descriptor_, source.data() + copied, source.size() - copied,
                                              static_cast<off_t>(byte_offset + copied));
            if (bytes_written < 0 && errno == EINTR)
                continue;
            if (bytes_written <= 0)
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "A compressed semantic fact page cannot be written"));
            copied += static_cast<std::size_t>(bytes_written);
        }
#endif
        return {};
    }

    /// Loads a page after obtaining process-wide capacity; failures return reservations without leaking memory.
    /// @param byte_offset First file byte represented by the page.
    /// @param byte_count Exact number of bytes in the page payload.
    /// @return Shared frame owner or a storage diagnostic.
    [[nodiscard]] Result<std::shared_ptr<PageFrame>> load_page(std::size_t page_index,
                                                               std::size_t byte_offset,
                                                               std::size_t byte_count) const {
        while (!reserve_process_page_bytes(byte_count)) {
            if (!evict_one_unpinned_page())
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "The process-wide semantic page-cache limit is exhausted"));
        }
        std::shared_ptr<PageFrame> frame;
        try {
            frame = std::make_shared<PageFrame>();
            frame->bytes.resize(byte_count);
            frame->reserved_bytes = byte_count;
            frame->owns_reservation = true;
        } catch (const std::exception&) {
            if (frame && frame->owns_reservation)
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "A semantic fact page frame could not be allocated"));
            active_query_index_page_bytes.fetch_sub(byte_count, std::memory_order_acq_rel);
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "A semantic fact page frame could not be allocated"));
        }
        if (streamed_fact_page_store_) {
            std::vector<std::byte> stored_bytes;
            std::vector<std::byte> decoded_extent;
            const auto logical_page_start = static_cast<std::uint64_t>(page_index * page_size_bytes_);
            const auto logical_page_end = logical_page_start + byte_count;
            try {
                stored_bytes.reserve(64U * 1024U);
                decoded_extent.reserve(64U * 1024U);
            } catch (const std::exception&) {
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "Compressed semantic fact extents cannot be read into bounded scratch"));
            }
            const auto first_extent = std::ranges::lower_bound(
                compressed_page_extents_, logical_page_start, {}, &CompressedPageExtent::logical_offset);
            auto extent = first_extent;
            if (extent != compressed_page_extents_.begin()) {
                const auto& previous = *std::prev(extent);
                if (previous.logical_offset + previous.logical_size_bytes > logical_page_start)
                    --extent;
            }
            for (; extent != compressed_page_extents_.end() && extent->logical_offset < logical_page_end; ++extent) {
                const auto extent_end = extent->logical_offset + extent->logical_size_bytes;
                if (extent_end <= logical_page_start)
                    continue;
                const auto intersection_begin = std::max(extent->logical_offset, logical_page_start);
                const auto intersection_end = std::min(extent_end, logical_page_end);
                stored_bytes.resize(extent->stored_size_bytes);
                if (!read_file_bytes(static_cast<std::size_t>(extent->physical_offset), stored_bytes))
                    return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                       "A semantic fact extent could not be read from its spill file"));
                const std::byte* logical_extent = stored_bytes.data();
                if (extent->is_compressed()) {
                    decoded_extent.resize(extent->logical_size_bytes);
                    uLongf output_size = static_cast<uLongf>(decoded_extent.size());
                    const auto status = uncompress(
                        reinterpret_cast<Bytef*>(decoded_extent.data()), &output_size,
                        reinterpret_cast<const Bytef*>(stored_bytes.data()),
                        static_cast<uLong>(stored_bytes.size()));
                    if (status != Z_OK || output_size != decoded_extent.size())
                        return std::unexpected(Error::make(
                            DiagnosticCode::resource_unavailable,
                            "A compressed semantic fact extent failed checked decompression"));
                    logical_extent = decoded_extent.data();
                } else if (stored_bytes.size() != extent->logical_size_bytes) {
                    return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                       "A raw semantic fact extent has an invalid stored size"));
                }
                const auto source_offset = static_cast<std::size_t>(intersection_begin - extent->logical_offset);
                const auto destination_offset = static_cast<std::size_t>(intersection_begin - logical_page_start);
                const auto copy_bytes = static_cast<std::size_t>(intersection_end - intersection_begin);
                std::memcpy(frame->bytes.data() + destination_offset, logical_extent + source_offset, copy_bytes);
            }
        } else if (!read_file_bytes(byte_offset, frame->bytes)) {
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "A semantic fact page could not be read from its spill file"));
        }
        return frame;
    }

    /// Reads a complete page using positional file I/O while the page-cache mutex serializes access.
    /// @param byte_offset First file byte to read.
    /// @param destination Pre-sized payload receiving the requested bytes.
    /// @return True when the entire page extent has been read.
    [[nodiscard]] bool read_file_bytes(std::size_t byte_offset, std::span<std::byte> destination) const {
#if defined(_WIN32)
        LARGE_INTEGER position{};
        position.QuadPart = static_cast<LONGLONG>(byte_offset);
        if (!SetFilePointerEx(static_cast<HANDLE>(file_handle_), position, nullptr, FILE_BEGIN))
            return false;
        std::size_t copied{};
        while (copied < destination.size()) {
            const auto chunk = static_cast<DWORD>(std::min<std::size_t>(
                destination.size() - copied, std::numeric_limits<DWORD>::max()));
            DWORD bytes_read{};
            if (!ReadFile(static_cast<HANDLE>(file_handle_), destination.data() + copied, chunk, &bytes_read, nullptr) ||
                bytes_read == 0U)
                return false;
            copied += bytes_read;
        }
        return true;
#else
        std::size_t copied{};
        while (copied < destination.size()) {
            const auto bytes_read = pread(file_descriptor_, destination.data() + copied,
                                          destination.size() - copied,
                                          static_cast<off_t>(byte_offset + copied));
            if (bytes_read < 0 && errno == EINTR)
                continue;
            if (bytes_read <= 0)
                return false;
            copied += static_cast<std::size_t>(bytes_read);
        }
        return true;
#endif
    }

    /// Creates an immutable contract lease tied to one cached frame's shared lifetime.
    /// @param page_index Stable page ordinal represented by the frame.
    /// @param frame Page owner that keeps the bytes valid until the final lease is released.
    /// @return A bounded lease over this frame's bytes.
    [[nodiscard]] static PageLease make_page_lease(std::size_t page_index,
                                                   const std::shared_ptr<PageFrame>& frame) {
        const auto owner = std::static_pointer_cast<const void>(frame);
        return ISemanticRowPageStore::make_lease(
            page_index, owner, std::span<const std::byte>{frame->bytes.data(), frame->bytes.size()});
    }

    /// Creates a blank owner before platform resources are attached by create().
    TemporaryMappedIndexFile() = default;

    /// Prevents copying native handles, mapped views, or the process-budget lease.
    /// @param other Owner whose OS resources remain exclusively managed by its existing shared pointer.
    TemporaryMappedIndexFile(const TemporaryMappedIndexFile& other) = delete;

    /// Prevents assigning native handles, mapped views, or the process-budget lease.
    /// @param other Owner whose OS resources remain exclusively managed by its existing shared pointer.
    /// @return No value; assignment of a live mapping owner is unsupported.
    TemporaryMappedIndexFile& operator=(const TemporaryMappedIndexFile& other) = delete;

    /// Exact fixed view length used to unmap the entire temporary allocation.
    std::size_t byte_count_{};
    /// Full payload size of all but the final page.
    std::size_t page_size_bytes_{64U * 1024U};
    /// Hard page-frame capacity derived from the per-model byte budget.
    std::size_t maximum_resident_pages_{64U};
    /// Serializes LRU membership, cache metrics, and Windows file-position reads.
    mutable std::mutex page_mutex_;
    /// Resident pages retained for this spill file.
    mutable std::map<std::size_t, CachedPage> page_frames_;
    /// Monotonic ordinal used for deterministic LRU victim selection.
    mutable std::uint64_t page_use_clock_{};
    /// Bounded page-cache metrics surfaced to tests and span attributes.
    mutable SemanticRowPageStoreStatistics page_statistics_;
    /// True after mapped writes are synchronized and the mapping is released.
    bool sealed_for_page_reads_{};
    /// True when this owner deliberately keeps the complete fact-page file unmapped and streams writes to disk.
    bool streamed_fact_page_store_{};
    /// Logical-to-physical offsets for disjoint independently compressed write extents.
    std::vector<CompressedPageExtent> compressed_page_extents_;
    /// One zlib output buffer reused for every logical page.
    std::vector<std::byte> page_compression_buffer_;
    /// Physical bytes appended to the temporary page file.
    std::size_t physical_page_payload_bytes_{};
    /// Number of logical extents stored in compressed form.
    std::size_t compressed_extent_count_{};
    /// Number of logical extents stored verbatim after an unprofitable compression attempt.
    std::size_t raw_extent_count_{};
    /// Windows file handle; the final close deletes the temporary path.
    void* file_handle_{
#if defined(_WIN32)
        INVALID_HANDLE_VALUE
#else
        nullptr
#endif
    };
    /// Windows mapping handle, retained until the view is released.
    void* mapping_handle_{};
    /// POSIX descriptor for the unlinked temporary file.
    int file_descriptor_{-1};
#if !defined(_WIN32)
    /// Fallback path removed by the destructor if the initial unlink attempt fails.
    std::filesystem::path temporary_path_;
#endif
    /// Platform mapping base address.
    void* view_{};
    /// True after this file's payload bytes have been reserved from the process-wide live-mapping budget.
    bool process_budget_reservation_held_{};
    /// Process registry identity used to find other providers with reclaimable unpinned page frames.
    std::uint64_t page_cache_provider_id_{};
};

/// Returns a safe signed integer representation for bounded telemetry values.
/// @param value Unsigned counter or byte count.
/// @return Value saturated at the maximum signed 64-bit telemetry range.
[[nodiscard]] std::int64_t telemetry_count(std::uint64_t value) noexcept {
    return static_cast<std::int64_t>(std::min<std::uint64_t>(
        value, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())));
}

} // namespace detail

/// Provides bounded monotonic scratch allocations from temporary file-backed mappings.
///
/// This arena is intended for build-local projections whose lifetime spans several analysis passes. It avoids placing
/// every retained byte in the process heap while keeping allocator behavior compatible with `std::pmr::vector`. The
/// operating system may page mapped data in and out; callers must still measure total working-set behavior and keep
/// the configured byte cap finite. Deallocation is intentionally a no-op, so the owner must be scoped to one build.
export class SemanticMappedScratchArena final : public std::pmr::memory_resource {
public:
    /// Creates a lazy, file-backed monotonic arena with a strict aggregate mapping cap.
    /// @param temporary_directory Directory for auto-deleted scratch extents; empty selects the OS temp directory.
    /// @param maximum_bytes Maximum total bytes that may be mapped by this arena.
    /// @param extent_bytes Preferred size of a new mapping extent; the final extent may be smaller.
    /// @return A shared arena; no file or mapping is created until its first allocation.
    /// @errors Returns invalid_argument for zero limits or resource_unavailable when parameters cannot be represented.
    [[nodiscard]] static Result<std::shared_ptr<SemanticMappedScratchArena>> create(
        std::filesystem::path temporary_directory, std::size_t maximum_bytes,
        std::size_t extent_bytes = 64U * 1024U * 1024U) {
        if (maximum_bytes == 0U || extent_bytes == 0U)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Mapped semantic scratch requires nonzero extent and byte limits"));
        if (maximum_bytes > detail::query_index_process_spill_byte_limit ||
            extent_bytes > detail::query_index_process_spill_byte_limit)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Mapped semantic scratch exceeds the process spill limit"));
        try {
            return std::shared_ptr<SemanticMappedScratchArena>{
                new SemanticMappedScratchArena{std::move(temporary_directory), maximum_bytes, extent_bytes}};
        } catch (const std::bad_alloc&) {
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Mapped semantic scratch arena metadata cannot be allocated"));
        }
    }

    /// Reports the strict arena limit.
    [[nodiscard]] std::size_t maximum_bytes() const noexcept { return maximum_bytes_; }

    /// Reports the cumulative payload bytes handed to clients, excluding alignment padding.
    [[nodiscard]] std::size_t allocated_bytes() const noexcept {
        std::lock_guard lock{mutex_};
        return allocated_bytes_;
    }

    /// Reports the total virtual file-backed extent size currently owned by the arena.
    [[nodiscard]] std::size_t mapped_bytes() const noexcept {
        std::lock_guard lock{mutex_};
        return mapped_bytes_;
    }

    /// Reports the number of file-backed extents created so far.
    [[nodiscard]] std::size_t extent_count() const noexcept {
        std::lock_guard lock{mutex_};
        return extents_.size();
    }

    /// Returns the last typed mapping/cap failure observed by a PMR allocation.
    /// @return Allocation failure diagnostic, or no value after the most recent successful request.
    [[nodiscard]] std::optional<Error> last_allocation_error() const {
        std::lock_guard lock{mutex_};
        return last_allocation_error_;
    }

private:
    /// Owns one mmap-backed file extent and the next unused offset within it.
    struct Extent final {
        std::shared_ptr<detail::TemporaryMappedIndexFile> file;
        std::size_t cursor{};
    };

    SemanticMappedScratchArena(std::filesystem::path temporary_directory, std::size_t maximum_bytes,
                               std::size_t extent_bytes)
        : temporary_directory_{std::move(temporary_directory)}, maximum_bytes_{maximum_bytes},
          preferred_extent_bytes_{extent_bytes} {}

    /// Reserves one suitably aligned monotonic region from the current or next file mapping.
    /// @param bytes Requested payload size.
    /// @param alignment Required power-of-two alignment from the standard allocator contract.
    /// @return Pointer into a stable file mapping, or throws `std::bad_alloc` on cap/I/O failure.
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        if (alignment == 0U || (alignment & (alignment - 1U)) != 0U) {
            std::lock_guard lock{mutex_};
            last_allocation_error_ = Error::make(DiagnosticCode::invalid_argument,
                                                 "Mapped semantic scratch received invalid alignment");
            throw std::bad_alloc{};
        }
        bytes = std::max<std::size_t>(bytes, 1U);
        if (bytes > std::numeric_limits<std::size_t>::max() - (alignment - 1U)) {
            std::lock_guard lock{mutex_};
            last_allocation_error_ = Error::make(DiagnosticCode::resource_limit_exceeded,
                                                 "Mapped semantic scratch allocation size overflows address space");
            throw std::bad_alloc{};
        }

        std::lock_guard lock{mutex_};
        if (!extents_.empty()) {
            if (void* allocation = try_allocate_from(extents_.back(), bytes, alignment)) {
                allocated_bytes_ = saturating_add(allocated_bytes_, bytes);
                last_allocation_error_.reset();
                return allocation;
            }
        }

        const auto required_extent = bytes + alignment - 1U;
        if (mapped_bytes_ > maximum_bytes_ || required_extent > maximum_bytes_ - mapped_bytes_) {
            last_allocation_error_ = Error::make(DiagnosticCode::resource_limit_exceeded,
                                                 "Mapped semantic scratch exceeded its configured byte cap");
            throw std::bad_alloc{};
        }
        const auto remaining = maximum_bytes_ - mapped_bytes_;
        // Keep tiny semantic builds from reserving a full large-corpus extent. Once the first 64 KiB scratch
        // window fills, subsequent windows use the larger configured preference to reduce mapping/file overhead.
        constexpr std::size_t initial_extent_bytes = 64U * 1024U;
        const auto extent_preference = extents_.empty()
                                           ? std::min(preferred_extent_bytes_, initial_extent_bytes)
                                           : preferred_extent_bytes_;
        const auto extent_size = std::min(remaining, std::max(extent_preference, required_extent));
        if (extent_size == 0U) {
            last_allocation_error_ = Error::make(DiagnosticCode::resource_limit_exceeded,
                                                 "Mapped semantic scratch has no remaining extent capacity");
            throw std::bad_alloc{};
        }

        auto file = detail::TemporaryMappedIndexFile::create(
            temporary_directory_, extent_size, 64U * 1024U, 64U * 1024U, false);
        if (!file) {
            last_allocation_error_ = file.error();
            throw std::bad_alloc{};
        }
        if (!(*file)->writable_bytes()) {
            last_allocation_error_ = Error::make(DiagnosticCode::resource_unavailable,
                                                 "Mapped semantic scratch extent has no writable view");
            throw std::bad_alloc{};
        }
        Extent extent{std::move(*file), 0U};
        auto* allocation = try_allocate_from(extent, bytes, alignment);
        if (!allocation) {
            last_allocation_error_ = Error::make(DiagnosticCode::resource_limit_exceeded,
                                                 "Mapped semantic scratch extent cannot satisfy aligned allocation");
            throw std::bad_alloc{};
        }
        try {
            extents_.push_back(std::move(extent));
        } catch (const std::bad_alloc&) {
            last_allocation_error_ = Error::make(DiagnosticCode::resource_unavailable,
                                                 "Mapped semantic scratch extent directory cannot grow");
            throw;
        }
        mapped_bytes_ += extent_size;
        allocated_bytes_ = saturating_add(allocated_bytes_, bytes);
        last_allocation_error_.reset();
        return allocation;
    }

    /// Monotonic scratch allocations are reclaimed together when the owning arena is destroyed.
    void do_deallocate(void*, std::size_t, std::size_t) override {}

    /// Uses arena identity, matching the lifetime and allocation domain of `std::pmr` containers.
    [[nodiscard]] bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == std::addressof(other);
    }

    /// Finds aligned space in one stable mapping without changing state on failure.
    [[nodiscard]] static void* try_allocate_from(Extent& extent, std::size_t bytes, std::size_t alignment) noexcept {
        const auto capacity = extent.file->writable_mapping_bytes();
        const auto base = reinterpret_cast<std::uintptr_t>(extent.file->writable_bytes());
        if (extent.cursor > std::numeric_limits<std::uintptr_t>::max() - base)
            return nullptr;
        const auto current = base + extent.cursor;
        if (current > std::numeric_limits<std::uintptr_t>::max() - (alignment - 1U))
            return nullptr;
        const auto aligned_address = (current + alignment - 1U) &
                                     ~static_cast<std::uintptr_t>(alignment - 1U);
        const auto aligned_cursor = aligned_address - base;
        if (aligned_cursor > capacity || bytes > capacity - aligned_cursor)
            return nullptr;
        extent.cursor = aligned_cursor + bytes;
        return extent.file->writable_bytes() + aligned_cursor;
    }

    /// Adds a payload count without allowing telemetry accounting to wrap.
    [[nodiscard]] static std::size_t saturating_add(std::size_t left, std::size_t right) noexcept {
        return right > std::numeric_limits<std::size_t>::max() - left
            ? std::numeric_limits<std::size_t>::max()
            : left + right;
    }

    /// Directory used for auto-deleted scratch extents.
    std::filesystem::path temporary_directory_;
    /// Hard aggregate mapped-byte cap for this one build-local arena.
    std::size_t maximum_bytes_{};
    /// Preferred extent size; allocations larger than it receive a dedicated larger extent.
    std::size_t preferred_extent_bytes_{};
    /// Serializes allocation and metric updates across PMR containers sharing this arena.
    mutable std::mutex mutex_;
    /// Stable mappings that own all returned addresses until the arena is destroyed.
    std::vector<Extent> extents_;
    /// Total mapped bytes, including unused tails in allocated extents.
    std::size_t mapped_bytes_{};
    /// Requested payload bytes handed to containers, excluding alignment padding.
    std::size_t allocated_bytes_{};
    /// Typed reason for a failed allocation, consumed by the owning model builder.
    std::optional<Error> last_allocation_error_;
};

/// Moves sorted postings and authoritative fixed-layout type-use/role/exact-group/semantic-domain/points-to/escape/
/// deferred-work, frontier, dispatch, image-read, abstract-region, and external-effect facts into one temporary map
/// when their combined capacity exceeds the resident budget. Opted-in fact rows and payloads share a bounded page
/// file and cache; other fact rows remain in the temporary mapping. Fact rows are not rebuildable accelerators.
/// @param index Query postings already sorted by their canonical keys.
/// @param type_evidence Canonical scalar, pointer, vector, and aggregate use facts in model row order.
/// @param use_observations Canonical operation, memory, control-flow, and boundary-role facts in model row order.
/// @param exact_value_groups Fixed-layout full-width identity groups in model row order.
/// @param exact_value_group_members Flat sorted occurrence handles referenced by exact-value group rows.
/// @param semantic_domains Fixed-layout semantic quantity domains in model row order.
/// @param semantic_domain_members Flat sorted value occurrence handles referenced by semantic-domain rows.
/// @param semantic_domain_rules Flat policy rule codes referenced by semantic-domain rows.
/// @param points_to_facts Fixed-layout possible-region memberships in model row order.
/// @param points_to_support_occurrences Flat local provenance handles referenced by points-to fact rows.
/// @param escape_facts Canonical lifetime-publication routes in model row order.
/// @param pending_dependencies Canonical pointer-transfer cursor facts used to resume bounded fixed-point work.
/// @param options Resident and spill byte limits plus an optional temporary directory.
/// @param is_cancelled Optional nonblocking probe checked before allocation and between bounded copy chunks.
/// @param fields Optional canonical field facts and their flat mapping/index/text arenas.
/// @param relations Optional canonical interprocedural facts and their support, producer-bundle, and text arenas.
/// @param memory_state_facts Optional current-memory facts with their compact nested-payload segment.
/// @param contexts Optional interned path/caller contexts with their flat guard and predicate arenas.
/// @param occurrences Optional canonical occurrence identity/fact directory and shared digest/preimage arena.
/// @param machine_data_reads Optional digest-only machine-image reads and their compact text arena.
/// @param frontiers Optional authoritative unresolved-frontier facts and their shared diagnostic text arena.
/// @param indirect_call_targets Optional target bundles and their flat provenance arenas.
/// @param abstract_regions Optional region facts and their shared identity/address-space arenas.
/// @param global_storage_identities Optional stable static-range facts and their flat string/access arenas.
/// @param cfg_edge_identities Optional durable CFG edge identities and their shared text arena.
/// @param tag_assignments Optional semantic-tag assignments and their interned label/text arenas.
/// @param observed_layout_shapes Optional authoritative observed-layout shapes and their flat slot/payload segments.
/// @param object_groups Optional authoritative candidate object views and their flat membership/origin segments.
/// @param source_body_ranges Optional exact-byte function provenance in fixed range rows and a shared text arena.
/// @param virtual_table_metadata Optional ABI table[-1] facts with flat call/read/text provenance segments.
/// @param implicit_entry_ports Optional symbolic entry-input rows with exact storage ranges.
/// @param external_lifetime_contracts Optional trusted lifetime effects with fixed rows and compact text.
/// @param external_no_write_contracts Optional trusted exact-target no-write contracts with fixed rows and compact text.
/// @return Aligned mapped bytes, or zero when all table families are within the resident threshold.
/// @errors Returns invalid_argument for invalid limits or a throwing probe, cancelled on request, and
///         resource_unavailable when spill size or temporary storage cannot satisfy the configured limits.
///         A supplied object-group table must already be compacted so the transaction sees its complete row family.
/// @sideeffects On success, posting, type-use, use-role, exact-group and semantic-domain membership/policy,
///              points-to membership/provenance, escape, pending-dependency, field, relation, memory-state, context, and
///              occurrence-identity/fact, machine-image-read, frontier, indirect-call target, and abstract-region rows and their flat
///              provenance segments, plus CFG-edge identity and semantic-tag rows with their shared text/dictionary
///              segments, observed-layout rows plus flat memberships/bit/stride/type-kind segments, and virtual-table
///              metadata rows plus their call/read/text segments, implicit-entry-port rows, and external-effect contract
///              rows plus their text arenas become immutable
///              backed segments and resident
///              capacities are freed. Snapshot encoding is
///              storage-independent.
export [[nodiscard]] Result<std::uint64_t> spill_semantic_model_tables(
    SemanticModelQueryIndex& index, SemanticRowTable<SemanticTypeEvidence>& type_evidence,
    SemanticRowTable<SemanticUseObservation>& use_observations,
    SemanticRowTable<SemanticExactValueGroupRow>& exact_value_groups,
    SemanticRowTable<std::uint32_t>& exact_value_group_members,
    SemanticRowTable<SemanticDomainRow>& semantic_domains,
    SemanticRowTable<std::uint32_t>& semantic_domain_members,
    SemanticRowTable<SemanticDomainRuleKind>& semantic_domain_rules,
    SemanticRowTable<SemanticPointsToFactRow>& points_to_facts,
    SemanticRowTable<std::uint32_t>& points_to_support_occurrences,
    SemanticRowTable<SemanticEscapeFact>& escape_facts,
    SemanticRowTable<SemanticPendingDependency>& pending_dependencies,
    const SemanticQueryIndexSpillOptions& options,
    const std::function<bool()>& is_cancelled = {}, SemanticFieldObservationTable* fields = nullptr,
    SemanticRelationFactTable* relations = nullptr, SemanticMemoryStateFactTable* memory_state_facts = nullptr,
    SemanticContextFactTable* contexts = nullptr, SemanticNodeIndexTable* occurrences = nullptr,
    SemanticMachineDataReadFactTable* machine_data_reads = nullptr, SemanticFrontierTable* frontiers = nullptr,
    SemanticIndirectCallTargetFactTable* indirect_call_targets = nullptr,
    SemanticAbstractRegionTable* abstract_regions = nullptr,
    SemanticGlobalStorageIdentityTable* global_storage_identities = nullptr,
    SemanticCfgEdgeIdentityTable* cfg_edge_identities = nullptr,
    SemanticTagAssignmentTable* tag_assignments = nullptr,
    SemanticObservedLayoutShapeTable* observed_layout_shapes = nullptr,
    SemanticObjectGroupTable* object_groups = nullptr,
     SemanticSourceBodyRangeTable* source_body_ranges = nullptr,
     SemanticVirtualTableMetadataFactTable* virtual_table_metadata = nullptr,
    SemanticRowTable<SemanticImplicitEntryPortFact>* implicit_entry_ports = nullptr,
    SemanticFunctionManifestTable* function_manifests = nullptr,
    SemanticProgramDataManifest* program_data_manifest = nullptr,
    SemanticImplicitEntryPortAddressSpaceTable* implicit_entry_port_address_spaces = nullptr,
    SemanticExternalEffectContractTable<SemanticExternalLifetimeEffectContract>* external_lifetime_contracts = nullptr,
    SemanticExternalEffectContractTable<SemanticExternalMemoryNoWriteContract>* external_no_write_contracts = nullptr) {
    telemetry::Span span{"class_recovery.query_index.spill", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "class_recovery"};
    // Reserve the bounded family summary before any per-family attributes consume the test capture budget.
    span.attribute("class_recovery.query_index_spill.page_backed_additional_fact_families", "");
    span.attribute("class_recovery.query_index_spill.resident_threshold_bytes",
                   detail::telemetry_count(options.maximum_resident_bytes));
    span.attribute("class_recovery.query_index_spill.maximum_spill_bytes",
                   detail::telemetry_count(options.maximum_spill_bytes));
    span.attribute("class_recovery.query_index_spill.process_spill_limit_bytes",
                   detail::telemetry_count(detail::query_index_process_spill_byte_limit));
    span.attribute("class_recovery.query_index_spill.spilled", false);
    // Reserve these cache-policy keys early in the bounded test-capture buffer; the final page-backed state below
    // overwrites the initial false marker after the paged table is attached successfully.
    span.attribute("class_recovery.query_index_spill.page_backed_type_evidence", false);
    span.attribute("class_recovery.query_index_spill.page_backed_type_evidence_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_use_observations", false);
    span.attribute("class_recovery.query_index_spill.page_backed_use_observations_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_query_postings", false);
    span.attribute("class_recovery.query_index_spill.page_backed_fact_file_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_function_manifests", false);
    span.attribute("class_recovery.query_index_spill.page_backed_function_manifest_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_program_data_manifest", false);
    span.attribute("class_recovery.query_index_spill.function_manifest_profile_index_bytes_released",
                   std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_context_route_predicate_count",
                   std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_relation_support_bundle_count", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_relation_support_bundle_occurrence_count",
                   std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_pending_dependencies", false);
    span.attribute("class_recovery.query_index_spill.page_backed_pending_dependencies_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_points_to_facts", false);
    span.attribute("class_recovery.query_index_spill.page_backed_points_to_facts_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_value_relation_indexes", false);
    span.attribute("class_recovery.query_index_spill.page_backed_value_relation_index_bytes", std::int64_t{0});
    // Reserve the compact virtual-table metadata summary before broad row telemetry reaches the capture cap.
    span.attribute("class_recovery.query_index_spill.authoritative_virtual_table_metadata_count", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_virtual_table_metadata_payload_bytes",
                   std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_virtual_table_metadata_backed_bytes",
                   std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_virtual_table_metadata_backed_after", false);
    span.attribute("class_recovery.query_index_spill.page_backed_escape_facts", false);
    span.attribute("class_recovery.query_index_spill.page_backed_escape_facts_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_field_observations", false);
    span.attribute("class_recovery.query_index_spill.page_backed_field_observation_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_field_numeric_payload_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_relation_facts", false);
    span.attribute("class_recovery.query_index_spill.page_backed_relation_fact_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_relation_proof_payload_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_node_identities", false);
    span.attribute("class_recovery.query_index_spill.page_backed_node_identity_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_memory_state_facts", false);
    span.attribute("class_recovery.query_index_spill.page_backed_memory_state_fact_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_memory_state_fact_row_count", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_memory_state_payload_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_context_fact_row_count", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_context_predicate_text_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_context_caller_alternative_count",
                   std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_context_conjunctive_reference_count",
                   std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_context_typed_predicate_count", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_context_guard_route_count", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_context_route_predicate_count",
                   std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_context_rows", false);
    span.attribute("class_recovery.query_index_spill.page_backed_context_row_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_context_payloads", false);
    span.attribute("class_recovery.query_index_spill.page_backed_context_payload_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_machine_data_read_rows", false);
    span.attribute("class_recovery.query_index_spill.page_backed_machine_data_read_row_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_machine_data_read_text", false);
    span.attribute("class_recovery.query_index_spill.page_backed_machine_data_read_text_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_machine_data_read_count", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.authoritative_machine_data_read_text_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_frontiers", false);
    span.attribute("class_recovery.query_index_spill.page_backed_frontier_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_source_body_range_rows", false);
    span.attribute("class_recovery.query_index_spill.page_backed_source_body_range_row_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_indirect_call_targets", false);
    span.attribute("class_recovery.query_index_spill.page_backed_indirect_call_target_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_implicit_entry_ports", false);
    span.attribute("class_recovery.query_index_spill.page_backed_implicit_entry_port_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_external_lifetime_contracts", false);
    span.attribute("class_recovery.query_index_spill.page_backed_external_lifetime_contract_bytes",
                   std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.page_backed_external_no_write_contracts", false);
    span.attribute("class_recovery.query_index_spill.page_backed_external_no_write_contract_bytes",
                   std::int64_t{0});
    // Reserve the bounded aggregate category early; late attributes may not fit in the test capture's fixed budget.
    span.attribute("class_recovery.query_index_spill.backing", "temporary_file_mapping_os_paged");
    span.attribute("class_recovery.query_index_spill.page_size_bytes",
                   detail::telemetry_count(options.page_size_bytes));
    span.attribute("class_recovery.query_index_spill.maximum_page_cache_bytes",
                   detail::telemetry_count(options.maximum_page_cache_bytes));
    span.attribute("class_recovery.query_index_spill.process_page_cache_limit_bytes",
                   detail::telemetry_count(detail::query_index_process_page_cache_byte_limit));
    span.attribute("class_recovery.query_index_spill.cross_provider_page_eviction_enabled",
                   detail::any_page_backing_enabled(options));
    span.attribute("class_recovery.query_index_spill.scope",
                    "query_postings_type_use_roles_exact_groups_semantic_domains_points_to_provenance_escape_facts_resume_cursors_field_relation_provenance_bundles_memory_state_context_node_identity_occurrence_machine_image_read_unresolved_frontier_indirect_call_target_abstract_region_global_storage_cfg_edge_identity_semantic_tag_observed_layout_shape_headers_and_payloads_object_group_source_body_range_virtual_table_metadata_rows_and_text_implicit_entry_function_and_program_data_manifest_tables");
    span.attribute("class_recovery.query_index_spill.authoritative_object_groups_compacted",
                   object_groups && object_groups->is_compacted());
    span.attribute("class_recovery.query_index_spill.cancellation_probe_present", static_cast<bool>(is_cancelled));
    telemetry::Span* active_fact_page_copy_span{};
    const auto fail = [&](const Error& error, std::string_view stage) -> Result<std::uint64_t> {
        if (active_fact_page_copy_span)
            active_fact_page_copy_span->fail(error, stage);
        span.fail(error, stage);
        telemetry::log_diagnostic(error.code == DiagnosticCode::cancelled ? telemetry::Severity::info
                                                                          : telemetry::Severity::warning,
                                  "class_recovery", "query_index_spill", error);
        return std::unexpected(error);
    };
    if (options.maximum_spill_bytes == 0U)
        return fail(Error::make(DiagnosticCode::invalid_argument,
                                "Semantic query-index spill limit must be nonzero"),
                    "invalid_spill_limit");
    if (detail::any_page_backing_enabled(options) &&
        (options.page_size_bytes == 0U || options.maximum_page_cache_bytes < options.page_size_bytes ||
         options.maximum_page_cache_bytes > detail::query_index_process_page_cache_byte_limit))
        return fail(Error::make(DiagnosticCode::invalid_argument,
                                "Semantic fact-page cache settings must fit the bounded process cache"),
                    "invalid_page_cache_limits");
    if (object_groups && !object_groups->is_compacted())
        return fail(Error::make(DiagnosticCode::invalid_argument,
                                "Object-group rows must be compacted before query-index spill"),
                    "object_group_table_not_compacted");

    std::uint64_t resident_capacity_bytes{};
    std::uint64_t logical_row_bytes{};
    std::uint64_t total_aligned_bytes{};
    std::uint64_t total_rows{};
    std::uint64_t page_backed_fact_file_bytes{};
    std::uint64_t type_evidence_page_row_bytes{};
    std::uint64_t use_observations_page_row_bytes{};
    std::uint64_t pending_dependencies_page_row_bytes{};
    std::uint64_t points_to_facts_page_row_bytes{};
    std::uint64_t escape_facts_page_row_bytes{};
    std::uint64_t field_observation_page_row_bytes{};
    std::uint64_t field_observation_numeric_page_bytes{};
    std::uint64_t field_observation_text_page_bytes{};
    std::uint64_t relation_fact_page_row_bytes{};
    std::uint64_t relation_proof_page_bytes{};
    std::uint64_t relation_fact_text_page_bytes{};
    std::uint64_t node_identity_page_row_bytes{};
    std::uint64_t node_identity_page_text_bytes{};
    std::uint64_t node_identity_page_bytes{};
    std::size_t type_evidence_page_file_offset{};
    std::size_t use_observations_page_file_offset{};
    std::size_t pending_dependencies_page_file_offset{};
    std::size_t points_to_facts_page_file_offset{};
    std::array<std::size_t, 6U> value_relation_page_file_offsets{};
    std::size_t escape_facts_page_file_offset{};
    std::size_t field_observation_page_file_offset{};
    std::size_t field_bit_mapping_page_file_offset{};
    std::size_t field_address_term_page_file_offset{};
    std::size_t field_text_page_file_offset{};
    std::size_t relation_fact_page_file_offset{};
    std::size_t relation_support_page_file_offset{};
    std::size_t relation_support_bundle_page_file_offset{};
    std::size_t relation_support_bundle_occurrence_page_file_offset{};
    std::size_t relation_text_page_file_offset{};
    std::size_t node_identity_page_file_offset{};
    std::size_t node_identity_text_page_file_offset{};
    std::size_t occurrence_index_page_file_offset{};
    std::size_t memory_state_rows_page_file_offset{};
    std::size_t memory_state_payload_page_file_offset{};
    std::size_t context_rows_page_file_offset{};
    std::array<std::size_t, 6U> context_payload_page_file_offsets{};
    std::size_t machine_data_read_rows_page_file_offset{};
    std::size_t machine_data_read_text_page_file_offset{};
    std::array<std::size_t, 2U> frontier_page_file_offsets{};
    std::array<std::size_t, 3U> source_body_range_page_file_offsets{};
    std::array<std::size_t, 7U> indirect_call_target_page_file_offsets{};
    std::array<std::size_t, 3U> abstract_region_page_file_offsets{};
    std::array<std::size_t, 4U> global_storage_identity_page_file_offsets{};
    std::array<std::size_t, 2U> cfg_edge_identity_page_file_offsets{};
    std::array<std::size_t, 3U> semantic_tag_assignment_page_file_offsets{};
    std::array<std::size_t, 7U> observed_layout_shape_page_file_offsets{};
    std::array<std::size_t, 7U> object_group_page_file_offsets{};
    std::array<std::size_t, 4U> virtual_table_metadata_page_file_offsets{};
    std::array<std::size_t, 2U> function_manifest_page_file_offsets{};
    std::array<std::size_t, 6U> program_data_manifest_page_file_offsets{};
    std::array<std::size_t, 2U> external_lifetime_contract_page_file_offsets{};
    std::array<std::size_t, 2U> external_no_write_contract_page_file_offsets{};
    std::array<std::size_t, 17U> query_posting_page_file_offsets{};
    std::array<std::size_t, 107U> table_offsets{};
    bool size_overflow{};
    const auto include_table = [&]<typename Table>(std::size_t slot, const Table& table) {
        using Row = typename Table::value_type;
        static_assert(std::is_trivially_copyable_v<Row>,
                      "Spilled semantic query-index rows must have a stable fixed-layout representation");
        const auto size = static_cast<std::uint64_t>(table.size());
        const auto capacity = static_cast<std::uint64_t>(table.capacity());
        if (size > std::numeric_limits<std::uint64_t>::max() / sizeof(Row) ||
            capacity > std::numeric_limits<std::uint64_t>::max() / sizeof(Row) ||
            size > std::numeric_limits<std::uint64_t>::max() - total_rows) {
            size_overflow = true;
            return;
        }
        const auto rows_bytes = size * sizeof(Row);
        const auto capacity_bytes = capacity * sizeof(Row);
        if (capacity_bytes > std::numeric_limits<std::uint64_t>::max() - resident_capacity_bytes ||
            rows_bytes > std::numeric_limits<std::uint64_t>::max() - logical_row_bytes) {
            size_overflow = true;
            return;
        }
        resident_capacity_bytes += capacity_bytes;
        logical_row_bytes += rows_bytes;
        total_rows += size;
        const auto alignment = static_cast<std::uint64_t>(alignof(Row));
        const auto aligned_offset = (total_aligned_bytes + alignment - 1U) & ~(alignment - 1U);
        if (aligned_offset < total_aligned_bytes ||
            rows_bytes > std::numeric_limits<std::uint64_t>::max() - aligned_offset ||
            aligned_offset > std::numeric_limits<std::size_t>::max()) {
            size_overflow = true;
            return;
        }
        table_offsets[slot] = static_cast<std::size_t>(aligned_offset);
        total_aligned_bytes = aligned_offset + rows_bytes;
    };
    const bool type_evidence_needs_backing = !type_evidence.is_backed();
    const bool type_evidence_uses_page_file = type_evidence_needs_backing && options.page_back_type_evidence;
    const bool use_observations_need_backing = !use_observations.is_backed();
    const bool use_observations_use_page_file = use_observations_need_backing && options.page_back_use_observations;
    const bool pending_dependencies_need_backing = !pending_dependencies.is_backed();
    const bool pending_dependencies_use_page_file =
        pending_dependencies_need_backing && options.page_back_pending_dependencies;
    const bool points_to_facts_need_backing = !points_to_facts.is_backed();
    const bool points_to_facts_use_page_file = points_to_facts_need_backing && options.page_back_points_to_facts;
    const bool escape_facts_need_backing = !escape_facts.is_backed();
    const bool escape_facts_use_page_file = escape_facts_need_backing && options.page_back_escape_facts;
    const bool field_facts_need_backing = fields && !fields->is_backed();
    const bool field_observations_use_page_file =
        field_facts_need_backing && options.page_back_field_observations;
    const bool relation_facts_need_backing = relations && !relations->is_backed();
    const bool relation_fact_rows_use_page_file =
        relation_facts_need_backing && options.page_back_relation_facts;
    const bool occurrences_need_backing = occurrences && !occurrences->is_backed();
    const bool node_identity_rows_use_page_file =
        occurrences_need_backing && options.page_back_node_identities &&
        (!occurrences->row_segment().empty() || !occurrences->occurrence_index_segment().empty());
    const bool node_identity_text_use_page_file = occurrences_need_backing && options.page_back_node_identities &&
        !occurrences->text_segment().empty() && !occurrences->text_segment().is_paged_backed();
    const bool implicit_entry_port_address_space_rows_need_backing = implicit_entry_port_address_spaces &&
        !implicit_entry_port_address_spaces->row_segment().is_backed();
    const bool implicit_entry_port_address_space_text_need_backing = implicit_entry_port_address_spaces &&
        !implicit_entry_port_address_spaces->text_segment().is_backed();
    const bool implicit_entry_port_address_space_rows_use_page_file = implicit_entry_port_address_spaces &&
        options.page_back_implicit_entry_ports &&
        !implicit_entry_port_address_spaces->row_segment().empty() &&
        !implicit_entry_port_address_spaces->row_segment().is_paged_backed();
    const bool implicit_entry_port_address_space_text_use_page_file = implicit_entry_port_address_spaces &&
        options.page_back_implicit_entry_ports &&
        !implicit_entry_port_address_spaces->text_segment().empty() &&
        !implicit_entry_port_address_spaces->text_segment().is_paged_backed();
    const bool implicit_entry_port_address_spaces_use_page_file =
        implicit_entry_port_address_space_rows_use_page_file ||
        implicit_entry_port_address_space_text_use_page_file;
    const bool implicit_entry_port_address_spaces_need_backing = implicit_entry_port_address_spaces &&
        (implicit_entry_port_address_space_rows_need_backing ||
         implicit_entry_port_address_space_text_need_backing ||
         implicit_entry_port_address_space_rows_use_page_file ||
         implicit_entry_port_address_space_text_use_page_file);
    const bool implicit_entry_ports_use_page_file = implicit_entry_ports &&
        options.page_back_implicit_entry_ports && !implicit_entry_ports->empty() &&
        !implicit_entry_ports->is_paged_backed();
    const bool implicit_entry_ports_need_backing =
        (implicit_entry_ports && (!implicit_entry_ports->is_backed() || implicit_entry_ports_use_page_file)) ||
        implicit_entry_port_address_spaces_need_backing;
    std::size_t implicit_entry_ports_page_file_offset{};
    std::array<std::size_t, 2U> implicit_entry_port_address_space_page_file_offsets{};
    const bool function_manifests_use_page_file = function_manifests && !function_manifests->empty() &&
        options.page_back_function_manifests && !function_manifests->is_paged_backed();
    const bool function_manifest_rows_use_page_file = function_manifests_use_page_file;
    const bool function_manifest_text_use_page_file = function_manifests_use_page_file;
    const bool function_manifests_need_backing = function_manifests &&
        (!function_manifests->is_backed() || function_manifest_rows_use_page_file ||
         function_manifest_text_use_page_file);
    const bool program_data_manifest_use_page_file = program_data_manifest &&
        options.page_back_program_data_manifest && !program_data_manifest->is_paged_backed();
    const bool program_data_manifest_need_backing = program_data_manifest &&
        (!program_data_manifest->regions.is_backed() || !program_data_manifest->relocations.is_backed() ||
         !program_data_manifest->modules.is_backed() || program_data_manifest_use_page_file);
    const auto contract_segment_needs_backing = [](const auto& table) {
        return !table.empty() && !table.is_backed();
    };
    const auto contract_segment_uses_page_file = [&](const auto& table) {
        return options.page_back_external_effect_contracts && !table.empty() && !table.is_paged_backed();
    };
    const bool external_lifetime_contracts_need_backing = external_lifetime_contracts &&
        (contract_segment_needs_backing(external_lifetime_contracts->row_segment()) ||
         contract_segment_needs_backing(external_lifetime_contracts->text_segment()) ||
         contract_segment_uses_page_file(external_lifetime_contracts->row_segment()) ||
         contract_segment_uses_page_file(external_lifetime_contracts->text_segment()));
    const bool external_no_write_contracts_need_backing = external_no_write_contracts &&
        (contract_segment_needs_backing(external_no_write_contracts->row_segment()) ||
         contract_segment_needs_backing(external_no_write_contracts->text_segment()) ||
         contract_segment_uses_page_file(external_no_write_contracts->row_segment()) ||
         contract_segment_uses_page_file(external_no_write_contracts->text_segment()));
    const bool external_lifetime_contract_rows_use_page_file = external_lifetime_contracts &&
        contract_segment_uses_page_file(external_lifetime_contracts->row_segment());
    const bool external_lifetime_contract_text_use_page_file = external_lifetime_contracts &&
        contract_segment_uses_page_file(external_lifetime_contracts->text_segment());
    const bool external_no_write_contract_rows_use_page_file = external_no_write_contracts &&
        contract_segment_uses_page_file(external_no_write_contracts->row_segment());
    const bool external_no_write_contract_text_use_page_file = external_no_write_contracts &&
        contract_segment_uses_page_file(external_no_write_contracts->text_segment());
    const auto function_manifest_profile_index_bytes_released = function_manifests
        ? function_manifests->profile_interning_index_bytes() : 0U;
    if (function_manifests)
        function_manifests->release_profile_interning_indexes();
    if (implicit_entry_port_address_spaces)
        implicit_entry_port_address_spaces->release_interning_index();
    span.attribute("class_recovery.query_index_spill.function_manifest_profile_index_bytes_released",
                   detail::telemetry_count(function_manifest_profile_index_bytes_released));
    const bool memory_state_facts_need_backing = memory_state_facts &&
        (!memory_state_facts->row_segment().is_backed() || !memory_state_facts->payload_segment().is_backed());
    const bool memory_state_facts_use_page_file =
        memory_state_facts_need_backing && options.page_back_memory_state_facts;
    const bool contexts_need_backing = contexts && !contexts->is_backed();
    const bool context_rows_use_page_file = contexts_need_backing && options.page_back_context_rows;
    const bool context_payloads_use_page_file = contexts_need_backing && options.page_back_context_payloads;
    const bool machine_data_read_rows_need_backing = machine_data_reads &&
        !machine_data_reads->row_segment().empty() && !machine_data_reads->row_segment().is_backed();
    const bool machine_data_read_text_need_backing = machine_data_reads &&
        !machine_data_reads->text_segment().empty() && !machine_data_reads->text_segment().is_backed();
    const bool machine_data_reads_need_backing =
        machine_data_read_rows_need_backing || machine_data_read_text_need_backing;
    const bool machine_data_reads_use_page_file =
        machine_data_reads_need_backing && options.page_back_machine_data_read_rows;
    const bool indirect_call_targets_need_backing =
        indirect_call_targets && !indirect_call_targets->is_backed();
    const bool indirect_call_targets_use_page_file =
        indirect_call_targets_need_backing && options.page_back_indirect_call_targets;
    const bool points_to_supports_need_backing = !points_to_support_occurrences.is_backed();
    const bool exact_groups_need_backing = !exact_value_groups.is_backed();
    const bool exact_group_members_need_backing = !exact_value_group_members.is_backed();
    const bool semantic_domains_need_backing = !semantic_domains.is_backed();
    const bool semantic_domain_members_need_backing = !semantic_domain_members.is_backed();
    const bool semantic_domain_rules_need_backing = !semantic_domain_rules.is_backed();
    const bool value_relation_indexes_need_backing = points_to_supports_need_backing || exact_groups_need_backing ||
        exact_group_members_need_backing || semantic_domains_need_backing || semantic_domain_members_need_backing ||
        semantic_domain_rules_need_backing;
    const bool value_relation_indexes_use_page_file =
        value_relation_indexes_need_backing && options.page_back_value_relation_indexes;
    const auto needs_query_posting_page = [](const auto& table) {
        return !table.empty() && !table.is_paged_backed();
    };
    const bool query_postings_need_page_backing =
        needs_query_posting_page(index.relations_by_occurrence) ||
        needs_query_posting_page(index.call_bindings_by_context) ||
        needs_query_posting_page(index.fields_by_occurrence) ||
        needs_query_posting_page(index.fields_by_owner_group) ||
        needs_query_posting_page(index.memory_state_facts_by_occurrence) ||
        needs_query_posting_page(index.points_to_facts_by_occurrence) ||
        needs_query_posting_page(index.escape_facts_by_occurrence) ||
        needs_query_posting_page(index.type_evidence_by_occurrence) ||
        needs_query_posting_page(index.use_observations_by_occurrence) ||
        needs_query_posting_page(index.frontiers_by_occurrence) ||
        needs_query_posting_page(index.object_groups_by_root) ||
        needs_query_posting_page(index.machine_data_reads_by_occurrence) ||
        needs_query_posting_page(index.indirect_call_targets_by_occurrence) ||
        needs_query_posting_page(index.virtual_table_metadata_by_occurrence) ||
        needs_query_posting_page(index.stable_node_index_rows) ||
        needs_query_posting_page(index.stable_cfg_edge_index_rows) ||
        needs_query_posting_page(index.stable_global_storage_index_rows);
    const bool query_postings_use_page_file = options.page_back_query_postings && query_postings_need_page_backing;
    std::uint64_t indirect_call_target_page_payload_bytes{};
    const auto include_page_backed_fact_metrics = [&]<typename Table>(const Table& table,
                                                                      std::size_t& page_file_offset) {
        using Row = typename Table::value_type;
        static_assert(std::is_trivially_copyable_v<Row>);
        const auto size = static_cast<std::uint64_t>(table.size());
        const auto capacity = static_cast<std::uint64_t>(table.capacity());
        if (size > std::numeric_limits<std::uint64_t>::max() / sizeof(Row) ||
            capacity > std::numeric_limits<std::uint64_t>::max() / sizeof(Row) ||
            size > std::numeric_limits<std::uint64_t>::max() - total_rows) {
            size_overflow = true;
            return;
        }
        const auto rows_bytes = size * sizeof(Row);
        const auto capacity_bytes = capacity * sizeof(Row);
        const auto alignment = static_cast<std::uint64_t>(alignof(Row));
        if (page_backed_fact_file_bytes >
            std::numeric_limits<std::uint64_t>::max() - (alignment - 1U)) {
            size_overflow = true;
            return;
        }
        const auto aligned_offset = (page_backed_fact_file_bytes + alignment - 1U) & ~(alignment - 1U);
        if (capacity_bytes > std::numeric_limits<std::uint64_t>::max() - resident_capacity_bytes ||
            rows_bytes > std::numeric_limits<std::uint64_t>::max() - logical_row_bytes ||
            aligned_offset < page_backed_fact_file_bytes ||
            rows_bytes > std::numeric_limits<std::uint64_t>::max() - aligned_offset ||
            aligned_offset > std::numeric_limits<std::size_t>::max()) {
            size_overflow = true;
            return;
        }
        page_file_offset = static_cast<std::size_t>(aligned_offset);
        page_backed_fact_file_bytes = aligned_offset + rows_bytes;
        resident_capacity_bytes += capacity_bytes;
        logical_row_bytes += rows_bytes;
        total_rows += size;
    };
    const auto include_query_posting_table = [&]<typename Table>(std::size_t slot, const Table& table) {
        if (query_postings_use_page_file) {
            if (!table.is_paged_backed())
                include_page_backed_fact_metrics(table, query_posting_page_file_offsets[slot]);
        } else if (!table.is_paged_backed()) {
            include_table(slot, table);
        }
    };
    include_query_posting_table(0U, index.relations_by_occurrence);
    include_query_posting_table(1U, index.call_bindings_by_context);
    include_query_posting_table(2U, index.fields_by_occurrence);
    include_query_posting_table(3U, index.fields_by_owner_group);
    include_query_posting_table(4U, index.memory_state_facts_by_occurrence);
    include_query_posting_table(5U, index.points_to_facts_by_occurrence);
    include_query_posting_table(6U, index.escape_facts_by_occurrence);
    include_query_posting_table(7U, index.type_evidence_by_occurrence);
    include_query_posting_table(8U, index.use_observations_by_occurrence);
    include_query_posting_table(9U, index.frontiers_by_occurrence);
    include_query_posting_table(10U, index.object_groups_by_root);
    include_query_posting_table(11U, index.machine_data_reads_by_occurrence);
    include_query_posting_table(12U, index.indirect_call_targets_by_occurrence);
    include_query_posting_table(13U, index.virtual_table_metadata_by_occurrence);
    include_query_posting_table(14U, index.stable_node_index_rows);
    include_query_posting_table(15U, index.stable_cfg_edge_index_rows);
    include_query_posting_table(16U, index.stable_global_storage_index_rows);
    if (implicit_entry_ports_use_page_file) {
        include_page_backed_fact_metrics(*implicit_entry_ports, implicit_entry_ports_page_file_offset);
    } else if (implicit_entry_ports_need_backing) {
        if (implicit_entry_ports && !implicit_entry_ports->is_backed())
            include_table(92U, *implicit_entry_ports);
    }
    if (implicit_entry_port_address_spaces_need_backing) {
        const auto& address_space_rows = implicit_entry_port_address_spaces->row_segment();
        const auto& address_space_text = implicit_entry_port_address_spaces->text_segment();
        if (implicit_entry_port_address_space_rows_use_page_file)
            include_page_backed_fact_metrics(address_space_rows,
                                             implicit_entry_port_address_space_page_file_offsets[0U]);
        else if (implicit_entry_port_address_space_rows_need_backing)
            include_table(101U, address_space_rows);
        if (implicit_entry_port_address_space_text_use_page_file)
            include_page_backed_fact_metrics(address_space_text,
                                             implicit_entry_port_address_space_page_file_offsets[1U]);
        else if (implicit_entry_port_address_space_text_need_backing)
            include_table(102U, address_space_text);
    }
    if (function_manifests_need_backing) {
        if (function_manifest_rows_use_page_file)
            include_page_backed_fact_metrics(function_manifests->row_segment(),
                                             function_manifest_page_file_offsets[0U]);
        else if (!function_manifests->row_segment().is_backed())
            include_table(93U, function_manifests->row_segment());
        if (function_manifest_text_use_page_file)
            include_page_backed_fact_metrics(function_manifests->text_segment(),
                                             function_manifest_page_file_offsets[1U]);
        else if (!function_manifests->text_segment().is_backed())
            include_table(94U, function_manifests->text_segment());
    }
    if (program_data_manifest) {
        program_data_manifest->release_interning_indexes();
        if (program_data_manifest_need_backing) {
            auto& regions = program_data_manifest->regions;
            auto& relocations = program_data_manifest->relocations;
            auto& modules = program_data_manifest->modules;
            if (program_data_manifest_use_page_file) {
                include_page_backed_fact_metrics(regions.row_segment(),
                                                 program_data_manifest_page_file_offsets[0U]);
                include_page_backed_fact_metrics(regions.text_segment(),
                                                 program_data_manifest_page_file_offsets[1U]);
                include_page_backed_fact_metrics(relocations.row_segment(),
                                                 program_data_manifest_page_file_offsets[2U]);
                include_page_backed_fact_metrics(relocations.text_segment(),
                                                 program_data_manifest_page_file_offsets[3U]);
                include_page_backed_fact_metrics(modules.row_segment(),
                                                 program_data_manifest_page_file_offsets[4U]);
                include_page_backed_fact_metrics(modules.text_segment(),
                                                 program_data_manifest_page_file_offsets[5U]);
            } else {
                if (!regions.row_segment().is_backed()) include_table(95U, regions.row_segment());
                if (!regions.text_segment().is_backed()) include_table(96U, regions.text_segment());
                if (!relocations.row_segment().is_backed()) include_table(97U, relocations.row_segment());
                if (!relocations.text_segment().is_backed()) include_table(98U, relocations.text_segment());
                if (!modules.row_segment().is_backed()) include_table(99U, modules.row_segment());
                if (!modules.text_segment().is_backed()) include_table(100U, modules.text_segment());
            }
        }
    }
    if (external_lifetime_contracts_need_backing) {
        const auto& rows = external_lifetime_contracts->row_segment();
        const auto& text = external_lifetime_contracts->text_segment();
        if (external_lifetime_contract_rows_use_page_file)
            include_page_backed_fact_metrics(rows, external_lifetime_contract_page_file_offsets[0U]);
        else if (!rows.is_backed())
            include_table(103U, rows);
        if (external_lifetime_contract_text_use_page_file)
            include_page_backed_fact_metrics(text, external_lifetime_contract_page_file_offsets[1U]);
        else if (!text.is_backed())
            include_table(104U, text);
    }
    if (external_no_write_contracts_need_backing) {
        const auto& rows = external_no_write_contracts->row_segment();
        const auto& text = external_no_write_contracts->text_segment();
        if (external_no_write_contract_rows_use_page_file)
            include_page_backed_fact_metrics(rows, external_no_write_contract_page_file_offsets[0U]);
        else if (!rows.is_backed())
            include_table(105U, rows);
        if (external_no_write_contract_text_use_page_file)
            include_page_backed_fact_metrics(text, external_no_write_contract_page_file_offsets[1U]);
        else if (!text.is_backed())
            include_table(106U, text);
    }
    if (function_manifests) {
        const auto profile_bytes = function_manifests->profile_resident_bytes();
        if (profile_bytes > std::numeric_limits<std::uint64_t>::max() - resident_capacity_bytes)
            size_overflow = true;
        else
            resident_capacity_bytes += profile_bytes;
    }
    // A previously backed canonical table keeps its original owner across model generations; copying it into a new
    // posting mapping would double transient disk and mapping reservations during resume or hypothesis projection.
    if (type_evidence_uses_page_file)
        include_page_backed_fact_metrics(type_evidence, type_evidence_page_file_offset);
    else if (type_evidence_needs_backing)
        include_table(17U, type_evidence);
    if (use_observations_use_page_file)
        include_page_backed_fact_metrics(use_observations, use_observations_page_file_offset);
    else if (use_observations_need_backing)
        include_table(18U, use_observations);
    if (pending_dependencies_use_page_file)
        include_page_backed_fact_metrics(pending_dependencies, pending_dependencies_page_file_offset);
    else if (pending_dependencies_need_backing)
        include_table(19U, pending_dependencies);
    if (type_evidence_uses_page_file)
        type_evidence_page_row_bytes = static_cast<std::uint64_t>(type_evidence.size()) *
                                       sizeof(SemanticTypeEvidence);
    if (use_observations_use_page_file)
        use_observations_page_row_bytes = static_cast<std::uint64_t>(use_observations.size()) *
                                          sizeof(SemanticUseObservation);
    if (pending_dependencies_use_page_file)
        pending_dependencies_page_row_bytes = static_cast<std::uint64_t>(pending_dependencies.size()) *
                                              sizeof(SemanticPendingDependency);
    if (points_to_facts_use_page_file)
        points_to_facts_page_row_bytes = static_cast<std::uint64_t>(points_to_facts.size()) *
                                        sizeof(SemanticPointsToFactRow);
    if (value_relation_indexes_need_backing && value_relation_indexes_use_page_file) {
        if (points_to_supports_need_backing)
            include_page_backed_fact_metrics(points_to_support_occurrences, value_relation_page_file_offsets[0U]);
        if (exact_groups_need_backing)
            include_page_backed_fact_metrics(exact_value_groups, value_relation_page_file_offsets[1U]);
        if (exact_group_members_need_backing)
            include_page_backed_fact_metrics(exact_value_group_members, value_relation_page_file_offsets[2U]);
        if (semantic_domains_need_backing)
            include_page_backed_fact_metrics(semantic_domains, value_relation_page_file_offsets[3U]);
        if (semantic_domain_members_need_backing)
            include_page_backed_fact_metrics(semantic_domain_members, value_relation_page_file_offsets[4U]);
        if (semantic_domain_rules_need_backing)
            include_page_backed_fact_metrics(semantic_domain_rules, value_relation_page_file_offsets[5U]);
    }
    if (escape_facts_use_page_file)
        escape_facts_page_row_bytes = static_cast<std::uint64_t>(escape_facts.size()) *
                                      sizeof(SemanticEscapeFact);
    if (field_observations_use_page_file) {
        field_observation_page_row_bytes = static_cast<std::uint64_t>(fields->size()) *
                                           sizeof(SemanticFieldObservationRow);
        field_observation_numeric_page_bytes =
            static_cast<std::uint64_t>(fields->bit_mapping_segment().size()) * sizeof(SemanticBitRangeMapping) +
            static_cast<std::uint64_t>(fields->address_term_segment().size()) * sizeof(SemanticAddressIndexTerm);
        field_observation_text_page_bytes = static_cast<std::uint64_t>(fields->text_segment().size());
    }
    if (relation_fact_rows_use_page_file) {
        relation_fact_page_row_bytes = static_cast<std::uint64_t>(relations->size()) *
                                       sizeof(SemanticRelationFactRow);
        relation_proof_page_bytes =
            static_cast<std::uint64_t>(relations->support_segment().size()) * sizeof(std::uint32_t) +
            static_cast<std::uint64_t>(relations->support_bundle_segment().size()) *
                sizeof(SemanticRelationSupportBundleRow) +
            static_cast<std::uint64_t>(relations->support_bundle_occurrence_segment().size()) * sizeof(std::uint32_t);
        relation_fact_text_page_bytes = static_cast<std::uint64_t>(relations->text_segment().size());
    }
    if (node_identity_rows_use_page_file) {
        node_identity_page_row_bytes = static_cast<std::uint64_t>(occurrences->row_segment().size()) *
                                           sizeof(SemanticNodeIndexRow) +
                                       static_cast<std::uint64_t>(occurrences->occurrence_index_segment().size()) *
                                           sizeof(std::uint32_t);
    }
    if (node_identity_text_use_page_file)
        node_identity_page_text_bytes = static_cast<std::uint64_t>(occurrences->text_segment().size());
    if (node_identity_page_text_bytes > std::numeric_limits<std::uint64_t>::max() -
                                            node_identity_page_row_bytes) {
        size_overflow = true;
    } else {
        node_identity_page_bytes = node_identity_page_row_bytes + node_identity_page_text_bytes;
    }
    if (escape_facts_use_page_file)
        include_page_backed_fact_metrics(escape_facts, escape_facts_page_file_offset);
    else if (escape_facts_need_backing)
        include_table(20U, escape_facts);
    if (points_to_facts_use_page_file)
        include_page_backed_fact_metrics(points_to_facts, points_to_facts_page_file_offset);
    else if (points_to_facts_need_backing)
        include_table(21U, points_to_facts);
    if (value_relation_indexes_need_backing && !value_relation_indexes_use_page_file) {
        if (points_to_supports_need_backing)
            include_table(22U, points_to_support_occurrences);
        if (exact_groups_need_backing)
            include_table(23U, exact_value_groups);
        if (exact_group_members_need_backing)
            include_table(24U, exact_value_group_members);
        if (semantic_domains_need_backing)
            include_table(25U, semantic_domains);
        if (semantic_domain_members_need_backing)
            include_table(26U, semantic_domain_members);
        if (semantic_domain_rules_need_backing)
            include_table(27U, semantic_domain_rules);
    }
    if (field_facts_need_backing) {
        if (field_observations_use_page_file) {
            include_page_backed_fact_metrics(fields->row_segment(), field_observation_page_file_offset);
            include_page_backed_fact_metrics(fields->bit_mapping_segment(), field_bit_mapping_page_file_offset);
            include_page_backed_fact_metrics(fields->address_term_segment(), field_address_term_page_file_offset);
            include_page_backed_fact_metrics(fields->text_segment(), field_text_page_file_offset);
        } else {
            include_table(28U, fields->row_segment());
            include_table(29U, fields->bit_mapping_segment());
            include_table(30U, fields->address_term_segment());
            include_table(31U, fields->text_segment());
        }
    }
    if (relation_facts_need_backing) {
        if (relation_fact_rows_use_page_file) {
            include_page_backed_fact_metrics(relations->row_segment(), relation_fact_page_file_offset);
            include_page_backed_fact_metrics(relations->support_segment(), relation_support_page_file_offset);
            include_page_backed_fact_metrics(relations->support_bundle_segment(),
                                             relation_support_bundle_page_file_offset);
            include_page_backed_fact_metrics(relations->support_bundle_occurrence_segment(),
                                             relation_support_bundle_occurrence_page_file_offset);
            include_page_backed_fact_metrics(relations->text_segment(), relation_text_page_file_offset);
        } else {
            include_table(32U, relations->row_segment());
            include_table(33U, relations->support_segment());
            include_table(34U, relations->support_bundle_segment());
            include_table(35U, relations->support_bundle_occurrence_segment());
            include_table(36U, relations->text_segment());
        }
    }
    if (memory_state_facts_need_backing) {
        if (memory_state_facts_use_page_file) {
            include_page_backed_fact_metrics(memory_state_facts->row_segment(), memory_state_rows_page_file_offset);
            include_page_backed_fact_metrics(memory_state_facts->payload_segment(),
                                             memory_state_payload_page_file_offset);
        } else {
            include_table(37U, memory_state_facts->row_segment());
            include_table(38U, memory_state_facts->payload_segment());
        }
    }
    if (contexts_need_backing) {
        if (context_rows_use_page_file)
            include_page_backed_fact_metrics(contexts->row_segment(), context_rows_page_file_offset);
        else
            include_table(39U, contexts->row_segment());
        if (context_payloads_use_page_file) {
            include_page_backed_fact_metrics(contexts->predicate_text_segment(), context_payload_page_file_offsets[0U]);
            include_page_backed_fact_metrics(contexts->alternative_context_segment(), context_payload_page_file_offsets[1U]);
            include_page_backed_fact_metrics(contexts->conjunctive_context_segment(),
                                             context_payload_page_file_offsets[2U]);
            include_page_backed_fact_metrics(contexts->typed_predicate_segment(), context_payload_page_file_offsets[3U]);
            include_page_backed_fact_metrics(contexts->guard_alternative_segment(), context_payload_page_file_offsets[4U]);
            include_page_backed_fact_metrics(contexts->guard_predicate_segment(), context_payload_page_file_offsets[5U]);
        } else {
            include_table(40U, contexts->predicate_text_segment());
            include_table(41U, contexts->alternative_context_segment());
            include_table(107U, contexts->conjunctive_context_segment());
            include_table(42U, contexts->typed_predicate_segment());
            include_table(43U, contexts->guard_alternative_segment());
            include_table(44U, contexts->guard_predicate_segment());
        }
    }
    if (occurrences_need_backing) {
        if (node_identity_rows_use_page_file) {
            include_page_backed_fact_metrics(occurrences->row_segment(), node_identity_page_file_offset);
            include_page_backed_fact_metrics(occurrences->occurrence_index_segment(),
                                             occurrence_index_page_file_offset);
        } else {
            include_table(45U, occurrences->row_segment());
            include_table(47U, occurrences->occurrence_index_segment());
        }
        if (node_identity_text_use_page_file)
            include_page_backed_fact_metrics(occurrences->text_segment(), node_identity_text_page_file_offset);
        else
            include_table(46U, occurrences->text_segment());
    }
    if (machine_data_reads_need_backing) {
        if (machine_data_read_rows_need_backing && machine_data_reads_use_page_file)
            include_page_backed_fact_metrics(machine_data_reads->row_segment(), machine_data_read_rows_page_file_offset);
        else if (machine_data_read_rows_need_backing)
            include_table(48U, machine_data_reads->row_segment());
        if (machine_data_read_text_need_backing && machine_data_reads_use_page_file)
            include_page_backed_fact_metrics(machine_data_reads->text_segment(), machine_data_read_text_page_file_offset);
        else if (machine_data_read_text_need_backing)
            include_table(49U, machine_data_reads->text_segment());
    }
    const bool frontier_has_payload = frontiers &&
        (!frontiers->row_segment().empty() || !frontiers->text_segment().empty());
    const bool frontiers_use_page_file = frontier_has_payload && options.page_back_frontiers &&
        (!frontiers->row_segment().is_paged_backed() ||
         (!frontiers->text_segment().empty() && !frontiers->text_segment().is_paged_backed()));
    const bool frontiers_need_backing = frontiers && (!frontiers->is_backed() || frontiers_use_page_file);
    const bool source_body_function_rows_use_page_file = source_body_ranges &&
        !source_body_ranges->function_segment().empty() && options.page_back_source_body_ranges &&
        !source_body_ranges->function_segment().is_paged_backed();
    const bool source_body_range_rows_use_page_file = source_body_ranges &&
        !source_body_ranges->range_segment().empty() && options.page_back_source_body_ranges &&
        !source_body_ranges->range_segment().is_paged_backed();
    const bool source_body_text_use_page_file = source_body_ranges &&
        !source_body_ranges->text_segment().empty() && options.page_back_source_body_ranges &&
        !source_body_ranges->text_segment().is_paged_backed();
    const bool source_body_function_rows_need_backing = source_body_ranges &&
        !source_body_ranges->function_segment().empty() &&
        (!source_body_ranges->function_segment().is_backed() || source_body_function_rows_use_page_file);
    const bool source_body_range_rows_need_backing = source_body_ranges &&
        !source_body_ranges->range_segment().empty() &&
        (!source_body_ranges->range_segment().is_backed() || source_body_range_rows_use_page_file);
    const bool source_body_text_need_backing = source_body_ranges &&
        !source_body_ranges->text_segment().empty() &&
        (!source_body_ranges->text_segment().is_backed() || source_body_text_use_page_file);
    const bool source_body_ranges_need_backing = source_body_function_rows_need_backing ||
        source_body_range_rows_need_backing || source_body_text_need_backing;
    const bool abstract_region_rows_use_page_file = abstract_regions &&
        !abstract_regions->row_segment().empty() && options.page_back_abstract_regions &&
        !abstract_regions->row_segment().is_paged_backed();
    const bool abstract_region_address_spaces_use_page_file = abstract_regions &&
        !abstract_regions->address_space_segment().empty() && options.page_back_abstract_regions &&
        !abstract_regions->address_space_segment().is_paged_backed();
    const bool abstract_region_text_use_page_file = abstract_regions &&
        !abstract_regions->text_segment().empty() && options.page_back_abstract_regions &&
        !abstract_regions->text_segment().is_paged_backed();
    const bool abstract_regions_need_backing = abstract_regions &&
        (!abstract_regions->is_backed() || abstract_region_rows_use_page_file ||
         abstract_region_address_spaces_use_page_file || abstract_region_text_use_page_file);
    const bool global_storage_rows_use_page_file = global_storage_identities &&
        !global_storage_identities->row_segment().empty() && options.page_back_global_storage_identities &&
        !global_storage_identities->row_segment().is_paged_backed();
    const bool global_storage_string_rows_use_page_file = global_storage_identities &&
        !global_storage_identities->string_segment().empty() && options.page_back_global_storage_identities &&
        !global_storage_identities->string_segment().is_paged_backed();
    const bool global_storage_access_rows_use_page_file = global_storage_identities &&
        !global_storage_identities->access_segment().empty() && options.page_back_global_storage_identities &&
        !global_storage_identities->access_segment().is_paged_backed();
    const bool global_storage_text_use_page_file = global_storage_identities &&
        !global_storage_identities->text_segment().empty() && options.page_back_global_storage_identities &&
        !global_storage_identities->text_segment().is_paged_backed();
    const bool global_storage_needs_backing = global_storage_identities &&
        (!global_storage_identities->is_backed() || global_storage_rows_use_page_file ||
         global_storage_string_rows_use_page_file || global_storage_access_rows_use_page_file ||
         global_storage_text_use_page_file);
    const bool cfg_edge_identity_rows_use_page_file = cfg_edge_identities &&
        !cfg_edge_identities->row_segment().empty() && options.page_back_cfg_edge_identities &&
        !cfg_edge_identities->row_segment().is_paged_backed();
    const bool cfg_edge_identity_text_use_page_file = cfg_edge_identities &&
        !cfg_edge_identities->text_segment().empty() && options.page_back_cfg_edge_identities &&
        !cfg_edge_identities->text_segment().is_paged_backed();
    const bool cfg_edge_identities_need_backing = cfg_edge_identities &&
        (!cfg_edge_identities->is_backed() || cfg_edge_identity_rows_use_page_file ||
         cfg_edge_identity_text_use_page_file);
    const bool tag_assignment_rows_use_page_file = tag_assignments &&
        !tag_assignments->row_segment().empty() && options.page_back_semantic_tag_assignments &&
        !tag_assignments->row_segment().is_paged_backed();
    const bool tag_name_rows_use_page_file = tag_assignments &&
        !tag_assignments->name_segment().empty() && options.page_back_semantic_tag_assignments &&
        !tag_assignments->name_segment().is_paged_backed();
    const bool tag_text_use_page_file = tag_assignments &&
        !tag_assignments->text_segment().empty() && options.page_back_semantic_tag_assignments &&
        !tag_assignments->text_segment().is_paged_backed();
    const bool tag_assignments_need_backing = tag_assignments &&
        (!tag_assignments->is_backed() || tag_assignment_rows_use_page_file || tag_name_rows_use_page_file ||
         tag_text_use_page_file);
    const bool observed_layout_shape_rows_use_page_file = observed_layout_shapes &&
        !observed_layout_shapes->row_segment().empty() && options.page_back_observed_layout_shape_rows &&
        !observed_layout_shapes->row_segment().is_paged_backed();
    const bool observed_layout_shape_fields_use_page_file = observed_layout_shapes &&
        !observed_layout_shapes->field_segment().empty() && options.page_back_observed_layout_shape_payloads &&
        !observed_layout_shapes->field_segment().is_paged_backed();
    const bool observed_layout_shape_objects_use_page_file = observed_layout_shapes &&
        !observed_layout_shapes->object_group_segment().empty() &&
        options.page_back_observed_layout_shape_payloads &&
        !observed_layout_shapes->object_group_segment().is_paged_backed();
    const bool observed_layout_shape_support_fields_use_page_file = observed_layout_shapes &&
        !observed_layout_shapes->support_field_segment().empty() &&
        options.page_back_observed_layout_shape_payloads &&
        !observed_layout_shapes->support_field_segment().is_paged_backed();
    const bool observed_layout_shape_bit_mappings_use_page_file = observed_layout_shapes &&
        !observed_layout_shapes->bit_mapping_segment().empty() &&
        options.page_back_observed_layout_shape_payloads &&
        !observed_layout_shapes->bit_mapping_segment().is_paged_backed();
    const bool observed_layout_shape_strides_use_page_file = observed_layout_shapes &&
        !observed_layout_shapes->index_stride_segment().empty() &&
        options.page_back_observed_layout_shape_payloads &&
        !observed_layout_shapes->index_stride_segment().is_paged_backed();
    const bool observed_layout_shape_value_kinds_use_page_file = observed_layout_shapes &&
        !observed_layout_shapes->value_kind_segment().empty() &&
        options.page_back_observed_layout_shape_payloads &&
        !observed_layout_shapes->value_kind_segment().is_paged_backed();
    const bool observed_layout_shapes_need_backing = observed_layout_shapes &&
        (!observed_layout_shapes->is_backed() || observed_layout_shape_rows_use_page_file ||
         observed_layout_shape_fields_use_page_file || observed_layout_shape_objects_use_page_file ||
         observed_layout_shape_support_fields_use_page_file || observed_layout_shape_bit_mappings_use_page_file ||
         observed_layout_shape_strides_use_page_file || observed_layout_shape_value_kinds_use_page_file);
    const bool object_group_rows_use_page_file = object_groups &&
        !object_groups->row_segment().empty() && options.page_back_object_group_rows &&
        !object_groups->row_segment().is_paged_backed();
    const bool object_group_roots_use_page_file = object_groups &&
        !object_groups->root_segment().empty() && options.page_back_object_group_memberships &&
        !object_groups->root_segment().is_paged_backed();
    const bool object_group_fields_use_page_file = object_groups &&
        !object_groups->field_segment().empty() && options.page_back_object_group_memberships &&
        !object_groups->field_segment().is_paged_backed();
    const bool object_group_related_use_page_file = object_groups &&
        !object_groups->related_group_segment().empty() && options.page_back_object_group_memberships &&
        !object_groups->related_group_segment().is_paged_backed();
    const bool object_group_memory_state_use_page_file = object_groups &&
        !object_groups->memory_state_segment().empty() && options.page_back_object_group_memberships &&
        !object_groups->memory_state_segment().is_paged_backed();
    const bool object_group_address_spaces_use_page_file = object_groups &&
        !object_groups->address_space_segment().empty() && options.page_back_object_group_origin_text &&
        !object_groups->address_space_segment().is_paged_backed();
    const bool object_group_text_use_page_file = object_groups &&
        !object_groups->text_segment().empty() && options.page_back_object_group_origin_text &&
        !object_groups->text_segment().is_paged_backed();
    const bool object_groups_need_backing = object_groups &&
        (!object_groups->is_backed() || object_group_rows_use_page_file || object_group_roots_use_page_file ||
         object_group_fields_use_page_file || object_group_related_use_page_file ||
         object_group_memory_state_use_page_file || object_group_address_spaces_use_page_file ||
         object_group_text_use_page_file);
    const bool virtual_table_metadata_fact_rows_use_page_file = virtual_table_metadata &&
        !virtual_table_metadata->fact_rows_segment().empty() && options.page_back_virtual_table_metadata &&
        !virtual_table_metadata->fact_rows_segment().is_paged_backed();
    const bool virtual_table_metadata_call_rows_use_page_file = virtual_table_metadata &&
        !virtual_table_metadata->call_occurrences_segment().empty() && options.page_back_virtual_table_metadata &&
        !virtual_table_metadata->call_occurrences_segment().is_paged_backed();
    const bool virtual_table_metadata_read_rows_use_page_file = virtual_table_metadata &&
        !virtual_table_metadata->reads_segment().empty() && options.page_back_virtual_table_metadata &&
        !virtual_table_metadata->reads_segment().is_paged_backed();
    const bool virtual_table_metadata_text_use_page_file = virtual_table_metadata &&
        !virtual_table_metadata->text_segment().empty() && options.page_back_virtual_table_metadata_text &&
        !virtual_table_metadata->text_segment().is_paged_backed();
    const bool virtual_table_metadata_needs_backing = virtual_table_metadata &&
        (!virtual_table_metadata->is_backed() || virtual_table_metadata_fact_rows_use_page_file ||
         virtual_table_metadata_call_rows_use_page_file || virtual_table_metadata_read_rows_use_page_file ||
         virtual_table_metadata_text_use_page_file);
    if (frontiers_need_backing) {
        if (frontiers_use_page_file) {
            include_page_backed_fact_metrics(frontiers->row_segment(), frontier_page_file_offsets[0U]);
            include_page_backed_fact_metrics(frontiers->text_segment(), frontier_page_file_offsets[1U]);
        } else {
            include_table(50U, frontiers->row_segment());
            include_table(51U, frontiers->text_segment());
        }
    }
    if (source_body_function_rows_need_backing) {
        if (source_body_function_rows_use_page_file)
            include_page_backed_fact_metrics(source_body_ranges->function_segment(),
                                             source_body_range_page_file_offsets[0U]);
        else
            include_table(85U, source_body_ranges->function_segment());
    }
    if (source_body_range_rows_need_backing) {
        if (source_body_range_rows_use_page_file)
            include_page_backed_fact_metrics(source_body_ranges->range_segment(),
                                             source_body_range_page_file_offsets[1U]);
        else
            include_table(86U, source_body_ranges->range_segment());
    }
    if (source_body_text_need_backing) {
        if (source_body_text_use_page_file)
            include_page_backed_fact_metrics(source_body_ranges->text_segment(),
                                             source_body_range_page_file_offsets[2U]);
        else
            include_table(87U, source_body_ranges->text_segment());
    }
    if (indirect_call_targets_need_backing) {
        if (indirect_call_targets_use_page_file) {
            const auto page_bytes_before = page_backed_fact_file_bytes;
            include_page_backed_fact_metrics(indirect_call_targets->row_segment(),
                                             indirect_call_target_page_file_offsets[0U]);
            include_page_backed_fact_metrics(indirect_call_targets->image_read_index_segment(),
                                             indirect_call_target_page_file_offsets[1U]);
            include_page_backed_fact_metrics(indirect_call_targets->value_flow_edge_segment(),
                                             indirect_call_target_page_file_offsets[2U]);
            include_page_backed_fact_metrics(indirect_call_targets->candidate_function_segment(),
                                             indirect_call_target_page_file_offsets[3U]);
            include_page_backed_fact_metrics(indirect_call_targets->candidate_entry_segment(),
                                             indirect_call_target_page_file_offsets[4U]);
            include_page_backed_fact_metrics(indirect_call_targets->address_space_segment(),
                                             indirect_call_target_page_file_offsets[5U]);
            include_page_backed_fact_metrics(indirect_call_targets->text_segment(),
                                             indirect_call_target_page_file_offsets[6U]);
            if (page_backed_fact_file_bytes >= page_bytes_before)
                indirect_call_target_page_payload_bytes = page_backed_fact_file_bytes - page_bytes_before;
            else
                size_overflow = true;
        } else {
            include_table(52U, indirect_call_targets->row_segment());
            include_table(53U, indirect_call_targets->image_read_index_segment());
            include_table(54U, indirect_call_targets->value_flow_edge_segment());
            include_table(55U, indirect_call_targets->candidate_function_segment());
            include_table(56U, indirect_call_targets->candidate_entry_segment());
            include_table(57U, indirect_call_targets->address_space_segment());
        }
        if (!indirect_call_targets_use_page_file)
            include_table(58U, indirect_call_targets->text_segment());
    }
    if (abstract_regions_need_backing) {
        if (abstract_region_rows_use_page_file)
            include_page_backed_fact_metrics(abstract_regions->row_segment(),
                                             abstract_region_page_file_offsets[0U]);
        else if (!abstract_regions->row_segment().is_backed())
            include_table(59U, abstract_regions->row_segment());
        if (abstract_region_address_spaces_use_page_file)
            include_page_backed_fact_metrics(abstract_regions->address_space_segment(),
                                             abstract_region_page_file_offsets[1U]);
        else if (!abstract_regions->address_space_segment().is_backed())
            include_table(60U, abstract_regions->address_space_segment());
        if (abstract_region_text_use_page_file)
            include_page_backed_fact_metrics(abstract_regions->text_segment(),
                                             abstract_region_page_file_offsets[2U]);
        else if (!abstract_regions->text_segment().is_backed())
            include_table(61U, abstract_regions->text_segment());
    }
    if (global_storage_needs_backing) {
        if (global_storage_rows_use_page_file)
            include_page_backed_fact_metrics(global_storage_identities->row_segment(),
                                             global_storage_identity_page_file_offsets[0U]);
        else if (!global_storage_identities->row_segment().is_backed())
            include_table(62U, global_storage_identities->row_segment());
        if (global_storage_string_rows_use_page_file)
            include_page_backed_fact_metrics(global_storage_identities->string_segment(),
                                             global_storage_identity_page_file_offsets[1U]);
        else if (!global_storage_identities->string_segment().is_backed())
            include_table(63U, global_storage_identities->string_segment());
        if (global_storage_text_use_page_file)
            include_page_backed_fact_metrics(global_storage_identities->text_segment(),
                                             global_storage_identity_page_file_offsets[3U]);
        else if (!global_storage_identities->text_segment().is_backed())
            include_table(64U, global_storage_identities->text_segment());
        if (global_storage_access_rows_use_page_file)
            include_page_backed_fact_metrics(global_storage_identities->access_segment(),
                                             global_storage_identity_page_file_offsets[2U]);
        else if (!global_storage_identities->access_segment().is_backed())
            include_table(65U, global_storage_identities->access_segment());
    }
    if (cfg_edge_identities_need_backing) {
        if (cfg_edge_identity_rows_use_page_file)
            include_page_backed_fact_metrics(cfg_edge_identities->row_segment(),
                                             cfg_edge_identity_page_file_offsets[0U]);
        else if (!cfg_edge_identities->row_segment().is_backed())
            include_table(66U, cfg_edge_identities->row_segment());
        if (cfg_edge_identity_text_use_page_file)
            include_page_backed_fact_metrics(cfg_edge_identities->text_segment(),
                                             cfg_edge_identity_page_file_offsets[1U]);
        else if (!cfg_edge_identities->text_segment().is_backed())
            include_table(67U, cfg_edge_identities->text_segment());
    }
    if (tag_assignments_need_backing) {
        if (tag_assignment_rows_use_page_file)
            include_page_backed_fact_metrics(tag_assignments->row_segment(),
                                             semantic_tag_assignment_page_file_offsets[0U]);
        else if (!tag_assignments->row_segment().is_backed())
            include_table(68U, tag_assignments->row_segment());
        if (tag_name_rows_use_page_file)
            include_page_backed_fact_metrics(tag_assignments->name_segment(),
                                             semantic_tag_assignment_page_file_offsets[1U]);
        else if (!tag_assignments->name_segment().is_backed())
            include_table(69U, tag_assignments->name_segment());
        if (tag_text_use_page_file)
            include_page_backed_fact_metrics(tag_assignments->text_segment(),
                                             semantic_tag_assignment_page_file_offsets[2U]);
        else if (!tag_assignments->text_segment().is_backed())
            include_table(70U, tag_assignments->text_segment());
    }
    if (observed_layout_shapes_need_backing) {
        if (observed_layout_shape_rows_use_page_file)
            include_page_backed_fact_metrics(observed_layout_shapes->row_segment(),
                                             observed_layout_shape_page_file_offsets[0U]);
        else if (!observed_layout_shapes->row_segment().is_backed())
            include_table(71U, observed_layout_shapes->row_segment());
        if (observed_layout_shape_fields_use_page_file)
            include_page_backed_fact_metrics(observed_layout_shapes->field_segment(),
                                             observed_layout_shape_page_file_offsets[1U]);
        else if (!observed_layout_shapes->field_segment().is_backed())
            include_table(72U, observed_layout_shapes->field_segment());
        if (observed_layout_shape_objects_use_page_file)
            include_page_backed_fact_metrics(observed_layout_shapes->object_group_segment(),
                                             observed_layout_shape_page_file_offsets[2U]);
        else if (!observed_layout_shapes->object_group_segment().is_backed())
            include_table(73U, observed_layout_shapes->object_group_segment());
        if (observed_layout_shape_support_fields_use_page_file)
            include_page_backed_fact_metrics(observed_layout_shapes->support_field_segment(),
                                             observed_layout_shape_page_file_offsets[3U]);
        else if (!observed_layout_shapes->support_field_segment().is_backed())
            include_table(74U, observed_layout_shapes->support_field_segment());
        if (observed_layout_shape_bit_mappings_use_page_file)
            include_page_backed_fact_metrics(observed_layout_shapes->bit_mapping_segment(),
                                             observed_layout_shape_page_file_offsets[4U]);
        else if (!observed_layout_shapes->bit_mapping_segment().is_backed())
            include_table(75U, observed_layout_shapes->bit_mapping_segment());
        if (observed_layout_shape_strides_use_page_file)
            include_page_backed_fact_metrics(observed_layout_shapes->index_stride_segment(),
                                             observed_layout_shape_page_file_offsets[5U]);
        else if (!observed_layout_shapes->index_stride_segment().is_backed())
            include_table(76U, observed_layout_shapes->index_stride_segment());
        if (observed_layout_shape_value_kinds_use_page_file)
            include_page_backed_fact_metrics(observed_layout_shapes->value_kind_segment(),
                                             observed_layout_shape_page_file_offsets[6U]);
        else if (!observed_layout_shapes->value_kind_segment().is_backed())
            include_table(77U, observed_layout_shapes->value_kind_segment());
    }
    if (object_groups_need_backing) {
        if (object_group_rows_use_page_file)
            include_page_backed_fact_metrics(object_groups->row_segment(), object_group_page_file_offsets[0U]);
        else if (!object_groups->row_segment().is_backed())
            include_table(78U, object_groups->row_segment());
        if (object_group_roots_use_page_file)
            include_page_backed_fact_metrics(object_groups->root_segment(), object_group_page_file_offsets[1U]);
        else if (!object_groups->root_segment().is_backed())
            include_table(79U, object_groups->root_segment());
        if (object_group_fields_use_page_file)
            include_page_backed_fact_metrics(object_groups->field_segment(), object_group_page_file_offsets[2U]);
        else if (!object_groups->field_segment().is_backed())
            include_table(80U, object_groups->field_segment());
        if (object_group_related_use_page_file)
            include_page_backed_fact_metrics(object_groups->related_group_segment(), object_group_page_file_offsets[3U]);
        else if (!object_groups->related_group_segment().is_backed())
            include_table(81U, object_groups->related_group_segment());
        if (object_group_memory_state_use_page_file)
            include_page_backed_fact_metrics(object_groups->memory_state_segment(), object_group_page_file_offsets[4U]);
        else if (!object_groups->memory_state_segment().is_backed())
            include_table(82U, object_groups->memory_state_segment());
        if (object_group_address_spaces_use_page_file)
            include_page_backed_fact_metrics(object_groups->address_space_segment(), object_group_page_file_offsets[5U]);
        else if (!object_groups->address_space_segment().is_backed())
            include_table(83U, object_groups->address_space_segment());
        if (object_group_text_use_page_file)
            include_page_backed_fact_metrics(object_groups->text_segment(), object_group_page_file_offsets[6U]);
        else if (!object_groups->text_segment().is_backed())
            include_table(84U, object_groups->text_segment());
    }
    if (virtual_table_metadata_needs_backing) {
        if (virtual_table_metadata_fact_rows_use_page_file)
            include_page_backed_fact_metrics(virtual_table_metadata->fact_rows_segment(),
                                             virtual_table_metadata_page_file_offsets[0U]);
        else if (!virtual_table_metadata->fact_rows_segment().is_backed())
            include_table(88U, virtual_table_metadata->fact_rows_segment());
        if (virtual_table_metadata_call_rows_use_page_file)
            include_page_backed_fact_metrics(virtual_table_metadata->call_occurrences_segment(),
                                             virtual_table_metadata_page_file_offsets[1U]);
        else if (!virtual_table_metadata->call_occurrences_segment().is_backed())
            include_table(89U, virtual_table_metadata->call_occurrences_segment());
        if (virtual_table_metadata_read_rows_use_page_file)
            include_page_backed_fact_metrics(virtual_table_metadata->reads_segment(),
                                             virtual_table_metadata_page_file_offsets[2U]);
        else if (!virtual_table_metadata->reads_segment().is_backed())
            include_table(90U, virtual_table_metadata->reads_segment());
        if (virtual_table_metadata_text_use_page_file)
            include_page_backed_fact_metrics(virtual_table_metadata->text_segment(),
                                             virtual_table_metadata_page_file_offsets[3U]);
        else if (!virtual_table_metadata->text_segment().is_backed())
            include_table(91U, virtual_table_metadata->text_segment());
    }
    span.attribute("class_recovery.query_index_spill.authoritative_occurrence_count",
                   detail::telemetry_count(occurrences ? occurrences->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_occurrence_row_bytes",
                   static_cast<std::int64_t>(sizeof(SemanticNodeIndexRow)));
    span.attribute("class_recovery.query_index_spill.authoritative_occurrence_index_row_bytes",
                   static_cast<std::int64_t>(sizeof(std::uint32_t)));
    span.attribute("class_recovery.query_index_spill.authoritative_occurrence_index_entry_count",
                   detail::telemetry_count(occurrences ? occurrences->occurrence_index_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_occurrence_index_bytes",
                   detail::telemetry_count(occurrences
                       ? occurrences->occurrence_index_segment().size() * sizeof(std::uint32_t)
                       : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_machine_data_read_count",
                   detail::telemetry_count(machine_data_reads ? machine_data_reads->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_machine_data_read_text_bytes",
                   detail::telemetry_count(machine_data_reads ? machine_data_reads->text_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_frontier_count",
                   detail::telemetry_count(frontiers ? frontiers->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_frontier_text_bytes",
                   detail::telemetry_count(frontiers ? frontiers->text_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_indirect_call_target_count",
                   detail::telemetry_count(indirect_call_targets ? indirect_call_targets->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_indirect_call_image_read_index_count",
                   detail::telemetry_count(indirect_call_targets
                       ? indirect_call_targets->image_read_index_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_indirect_call_flow_edge_count",
                   detail::telemetry_count(indirect_call_targets
                       ? indirect_call_targets->value_flow_edge_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_indirect_call_candidate_function_count",
                   detail::telemetry_count(indirect_call_targets
                       ? indirect_call_targets->candidate_function_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_indirect_call_candidate_entry_count",
                   detail::telemetry_count(indirect_call_targets
                       ? indirect_call_targets->candidate_entry_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_indirect_call_address_space_count",
                   detail::telemetry_count(indirect_call_targets
                       ? indirect_call_targets->address_space_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_indirect_call_address_text_bytes",
                   detail::telemetry_count(indirect_call_targets
                       ? indirect_call_targets->text_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_abstract_region_count",
                   detail::telemetry_count(abstract_regions ? abstract_regions->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_abstract_region_address_space_count",
                   detail::telemetry_count(abstract_regions
                       ? abstract_regions->address_space_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_abstract_region_text_bytes",
                   detail::telemetry_count(abstract_regions ? abstract_regions->text_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_global_storage_count",
                   detail::telemetry_count(global_storage_identities ? global_storage_identities->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_global_storage_label_count",
                   detail::telemetry_count(global_storage_identities
                       ? global_storage_identities->string_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_global_storage_payload_bytes",
                   detail::telemetry_count(global_storage_identities
                       ? global_storage_identities->payload_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_cfg_edge_identity_count",
                   detail::telemetry_count(cfg_edge_identities ? cfg_edge_identities->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_cfg_edge_identity_payload_bytes",
                   detail::telemetry_count(cfg_edge_identities ? cfg_edge_identities->payload_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_tag_assignment_count",
                   detail::telemetry_count(tag_assignments ? tag_assignments->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_tag_assignment_label_count",
                   detail::telemetry_count(tag_assignments ? tag_assignments->name_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_tag_assignment_payload_bytes",
                   detail::telemetry_count(tag_assignments ? tag_assignments->payload_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_observed_layout_shape_count",
                   detail::telemetry_count(observed_layout_shapes ? observed_layout_shapes->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_observed_layout_field_count",
                   detail::telemetry_count(observed_layout_shapes
                       ? observed_layout_shapes->field_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_observed_layout_object_membership_count",
                   detail::telemetry_count(observed_layout_shapes
                       ? observed_layout_shapes->object_group_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_observed_layout_support_membership_count",
                   detail::telemetry_count(observed_layout_shapes
                       ? observed_layout_shapes->support_field_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_observed_layout_bit_mapping_count",
                   detail::telemetry_count(observed_layout_shapes
                       ? observed_layout_shapes->bit_mapping_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_observed_layout_stride_count",
                   detail::telemetry_count(observed_layout_shapes
                       ? observed_layout_shapes->index_stride_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_observed_layout_value_kind_count",
                   detail::telemetry_count(observed_layout_shapes
                       ? observed_layout_shapes->value_kind_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_observed_layout_payload_bytes",
                   detail::telemetry_count(observed_layout_shapes ? observed_layout_shapes->payload_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_object_group_count",
                   detail::telemetry_count(object_groups ? object_groups->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_object_group_root_count",
                   detail::telemetry_count(object_groups ? object_groups->root_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_object_group_field_count",
                   detail::telemetry_count(object_groups ? object_groups->field_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_object_group_relation_count",
                   detail::telemetry_count(object_groups ? object_groups->related_group_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_object_group_memory_state_count",
                   detail::telemetry_count(object_groups ? object_groups->memory_state_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_object_group_address_space_count",
                   detail::telemetry_count(object_groups ? object_groups->address_space_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_object_group_text_bytes",
                   detail::telemetry_count(object_groups ? object_groups->text_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_object_group_payload_bytes",
                   detail::telemetry_count(object_groups ? object_groups->payload_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_source_body_function_count",
                   detail::telemetry_count(source_body_ranges ? source_body_ranges->function_count() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_source_body_range_count",
                   detail::telemetry_count(source_body_ranges ? source_body_ranges->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_source_body_payload_bytes",
                   detail::telemetry_count(source_body_ranges ? source_body_ranges->payload_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_source_body_text_bytes",
                   detail::telemetry_count(source_body_ranges ? source_body_ranges->text_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_virtual_table_metadata_count",
                   detail::telemetry_count(virtual_table_metadata ? virtual_table_metadata->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_virtual_table_metadata_payload_bytes",
                   detail::telemetry_count(virtual_table_metadata ? virtual_table_metadata->payload_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.table_count", std::int64_t{95});
    span.attribute("class_recovery.query_index_spill.authoritative_type_evidence_row_count",
                   detail::telemetry_count(type_evidence.size()));
    span.attribute("class_recovery.query_index_spill.authoritative_use_observation_row_count",
                   detail::telemetry_count(use_observations.size()));
    span.attribute("class_recovery.query_index_spill.authoritative_exact_value_group_row_count",
                   detail::telemetry_count(exact_value_groups.size()));
    span.attribute("class_recovery.query_index_spill.authoritative_exact_value_group_member_count",
                   detail::telemetry_count(exact_value_group_members.size()));
    span.attribute("class_recovery.query_index_spill.authoritative_semantic_domain_row_count",
                   detail::telemetry_count(semantic_domains.size()));
    span.attribute("class_recovery.query_index_spill.authoritative_semantic_domain_member_count",
                   detail::telemetry_count(semantic_domain_members.size()));
    span.attribute("class_recovery.query_index_spill.authoritative_semantic_domain_rule_count",
                   detail::telemetry_count(semantic_domain_rules.size()));
    span.attribute("class_recovery.query_index_spill.authoritative_pending_dependency_row_count",
                   detail::telemetry_count(pending_dependencies.size()));
    span.attribute("class_recovery.query_index_spill.authoritative_escape_fact_row_count",
                   detail::telemetry_count(escape_facts.size()));
    span.attribute("class_recovery.query_index_spill.authoritative_points_to_fact_row_count",
                   detail::telemetry_count(points_to_facts.size()));
    span.attribute("class_recovery.query_index_spill.authoritative_points_to_support_occurrence_count",
                   detail::telemetry_count(points_to_support_occurrences.size()));
    span.attribute("class_recovery.query_index_spill.authoritative_field_fact_row_count",
                   detail::telemetry_count(fields ? fields->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_field_bit_mapping_count",
                   detail::telemetry_count(fields ? fields->bit_mapping_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_field_address_term_count",
                   detail::telemetry_count(fields ? fields->address_term_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_field_text_bytes",
                   detail::telemetry_count(fields ? fields->text_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_relation_fact_row_count",
                   detail::telemetry_count(relations ? relations->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_relation_support_occurrence_count",
                   detail::telemetry_count(relations ? relations->support_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_relation_support_bundle_count",
                   detail::telemetry_count(relations ? relations->support_bundle_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_relation_support_bundle_occurrence_count",
                   detail::telemetry_count(relations ? relations->support_bundle_occurrence_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_relation_text_bytes",
                   detail::telemetry_count(relations ? relations->text_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_memory_state_fact_row_count",
                   detail::telemetry_count(memory_state_facts ? memory_state_facts->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_memory_state_payload_bytes",
                   detail::telemetry_count(memory_state_facts ? memory_state_facts->payload_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_context_fact_row_count",
                   detail::telemetry_count(contexts ? contexts->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_context_predicate_text_bytes",
                   detail::telemetry_count(contexts ? contexts->predicate_text_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_context_caller_alternative_count",
                   detail::telemetry_count(contexts ? contexts->alternative_context_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_context_conjunctive_reference_count",
                   detail::telemetry_count(contexts ? contexts->conjunctive_context_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_context_typed_predicate_count",
                   detail::telemetry_count(contexts ? contexts->typed_predicate_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_context_guard_route_count",
                   detail::telemetry_count(contexts ? contexts->guard_alternative_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_context_route_predicate_count",
                   detail::telemetry_count(contexts ? contexts->guard_predicate_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_function_manifest_count",
                   detail::telemetry_count(function_manifests ? function_manifests->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_function_manifest_payload_bytes",
                   detail::telemetry_count(function_manifests ? function_manifests->payload_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_external_lifetime_contract_count",
                   detail::telemetry_count(external_lifetime_contracts ? external_lifetime_contracts->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_external_lifetime_contract_payload_bytes",
                   detail::telemetry_count(external_lifetime_contracts ? external_lifetime_contracts->payload_bytes()
                                                                       : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_external_no_write_contract_count",
                   detail::telemetry_count(external_no_write_contracts ? external_no_write_contracts->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_external_no_write_contract_payload_bytes",
                   detail::telemetry_count(external_no_write_contracts ? external_no_write_contracts->payload_bytes()
                                                                       : 0U));
    span.attribute("class_recovery.query_index_spill.function_manifest_profile_resident_bytes",
                   detail::telemetry_count(function_manifests ? function_manifests->profile_resident_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_context_payload_bytes",
                   detail::telemetry_count(contexts
                       ? contexts->predicate_text_segment().size() * sizeof(char) +
                         contexts->alternative_context_segment().size() * sizeof(std::uint32_t) +
                         contexts->conjunctive_context_segment().size() * sizeof(std::uint32_t) +
                         contexts->typed_predicate_segment().size() * sizeof(SemanticGuardPredicate) +
                         contexts->guard_alternative_segment().size() * sizeof(SemanticGuardAlternativeRow) +
                         contexts->guard_predicate_segment().size() * sizeof(SemanticGuardPredicate)
                       : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_occurrence_row_count",
                   detail::telemetry_count(occurrences ? occurrences->size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_occurrence_identity_text_bytes",
                   detail::telemetry_count(occurrences ? occurrences->text_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.row_count", detail::telemetry_count(total_rows));
    span.attribute("class_recovery.query_index_spill.resident_capacity_bytes",
                   detail::telemetry_count(resident_capacity_bytes));
    span.attribute("class_recovery.query_index_spill.logical_row_bytes", detail::telemetry_count(logical_row_bytes));
    if (size_overflow)
        return fail(Error::make(DiagnosticCode::resource_unavailable,
                                "Semantic query-index storage size exceeds the supported address space"),
                    "spill_size_overflow");
    if (resident_capacity_bytes <= options.maximum_resident_bytes) {
        span.attribute("class_recovery.query_index_spill.spilled", false);
        span.attribute("class_recovery.query_index_spill.backing", "resident_vectors");
        span.result("resident_within_threshold");
        return std::uint64_t{};
    }
    if (logical_row_bytes == 0U) {
        index.relations_by_occurrence.release_empty_resident_capacity();
        index.call_bindings_by_context.release_empty_resident_capacity();
        index.fields_by_occurrence.release_empty_resident_capacity();
        index.fields_by_owner_group.release_empty_resident_capacity();
        index.memory_state_facts_by_occurrence.release_empty_resident_capacity();
        index.points_to_facts_by_occurrence.release_empty_resident_capacity();
        index.escape_facts_by_occurrence.release_empty_resident_capacity();
        index.type_evidence_by_occurrence.release_empty_resident_capacity();
        index.use_observations_by_occurrence.release_empty_resident_capacity();
        index.frontiers_by_occurrence.release_empty_resident_capacity();
        index.object_groups_by_root.release_empty_resident_capacity();
        index.machine_data_reads_by_occurrence.release_empty_resident_capacity();
        index.indirect_call_targets_by_occurrence.release_empty_resident_capacity();
        index.virtual_table_metadata_by_occurrence.release_empty_resident_capacity();
        index.stable_node_index_rows.release_empty_resident_capacity();
        index.stable_cfg_edge_index_rows.release_empty_resident_capacity();
        index.stable_global_storage_index_rows.release_empty_resident_capacity();
        if (implicit_entry_ports_need_backing)
            implicit_entry_ports->release_empty_resident_capacity();
        if (function_manifests_need_backing)
            function_manifests->release_empty_resident_capacity();
        if (program_data_manifest_need_backing) {
            program_data_manifest->regions.row_segment().release_empty_resident_capacity();
            program_data_manifest->regions.text_segment().release_empty_resident_capacity();
            program_data_manifest->relocations.row_segment().release_empty_resident_capacity();
            program_data_manifest->relocations.text_segment().release_empty_resident_capacity();
            program_data_manifest->modules.row_segment().release_empty_resident_capacity();
            program_data_manifest->modules.text_segment().release_empty_resident_capacity();
        }
        type_evidence.release_empty_resident_capacity();
        use_observations.release_empty_resident_capacity();
        escape_facts.release_empty_resident_capacity();
        pending_dependencies.release_empty_resident_capacity();
        points_to_facts.release_empty_resident_capacity();
        points_to_support_occurrences.release_empty_resident_capacity();
        exact_value_groups.release_empty_resident_capacity();
        exact_value_group_members.release_empty_resident_capacity();
        semantic_domains.release_empty_resident_capacity();
        semantic_domain_members.release_empty_resident_capacity();
        semantic_domain_rules.release_empty_resident_capacity();
        if (fields && field_facts_need_backing) {
            fields->row_segment().release_empty_resident_capacity();
            fields->bit_mapping_segment().release_empty_resident_capacity();
            fields->address_term_segment().release_empty_resident_capacity();
            fields->text_segment().release_empty_resident_capacity();
        }
        if (relations && relation_facts_need_backing) {
            relations->row_segment().release_empty_resident_capacity();
            relations->support_segment().release_empty_resident_capacity();
            relations->support_bundle_segment().release_empty_resident_capacity();
            relations->support_bundle_occurrence_segment().release_empty_resident_capacity();
            relations->text_segment().release_empty_resident_capacity();
        }
        if (memory_state_facts && memory_state_facts_need_backing) {
            memory_state_facts->row_segment().release_empty_resident_capacity();
            memory_state_facts->payload_segment().release_empty_resident_capacity();
        }
        if (contexts && contexts_need_backing) {
            contexts->row_segment().release_empty_resident_capacity();
            contexts->predicate_text_segment().release_empty_resident_capacity();
            contexts->alternative_context_segment().release_empty_resident_capacity();
            contexts->typed_predicate_segment().release_empty_resident_capacity();
            contexts->guard_alternative_segment().release_empty_resident_capacity();
            contexts->guard_predicate_segment().release_empty_resident_capacity();
        }
        if (occurrences && occurrences_need_backing) {
            occurrences->row_segment().release_empty_resident_capacity();
            occurrences->text_segment().release_empty_resident_capacity();
            occurrences->occurrence_index_segment().release_empty_resident_capacity();
        }
        if (machine_data_reads && machine_data_reads_need_backing) {
            machine_data_reads->row_segment().release_empty_resident_capacity();
            machine_data_reads->text_segment().release_empty_resident_capacity();
        }
        if (frontiers && frontiers_need_backing) {
            frontiers->row_segment().release_empty_resident_capacity();
            frontiers->text_segment().release_empty_resident_capacity();
        }
        if (indirect_call_targets && indirect_call_targets_need_backing)
            indirect_call_targets->release_empty_resident_capacity();
        if (abstract_regions && abstract_regions_need_backing)
            abstract_regions->release_empty_resident_capacity();
        if (global_storage_identities && global_storage_needs_backing)
            global_storage_identities->release_empty_resident_capacity();
        if (cfg_edge_identities && cfg_edge_identities_need_backing)
            cfg_edge_identities->release_empty_resident_capacity();
        if (tag_assignments && tag_assignments_need_backing)
            tag_assignments->release_empty_resident_capacity();
        if (observed_layout_shapes && observed_layout_shapes_need_backing)
            observed_layout_shapes->release_empty_resident_capacity();
        if (object_groups && object_groups_need_backing)
            object_groups->release_empty_resident_capacity();
        span.attribute("class_recovery.query_index_spill.spilled", false);
        span.attribute("class_recovery.query_index_spill.backing", "empty_index_released");
        span.result("empty_index_released");
        return std::uint64_t{};
    }
    if (page_backed_fact_file_bytes > std::numeric_limits<std::uint64_t>::max() - total_aligned_bytes)
        return fail(Error::make(DiagnosticCode::resource_unavailable,
                                "Semantic query-index spill size exceeds the host addressable range"),
                    "spill_size_overflow");
    const auto total_spill_bytes = total_aligned_bytes + page_backed_fact_file_bytes;
    if (total_spill_bytes > options.maximum_spill_bytes ||
        total_spill_bytes > std::numeric_limits<std::size_t>::max()) {
        span.attribute("class_recovery.query_index_spill.required_spill_bytes",
                       detail::telemetry_count(total_spill_bytes));
        span.attribute("class_recovery.query_index_spill.spill_budget_exceeded_by_bytes",
                       detail::telemetry_count(total_spill_bytes > options.maximum_spill_bytes
                                                   ? total_spill_bytes - options.maximum_spill_bytes
                                                   : 0U));
        return fail(Error::make(DiagnosticCode::resource_unavailable,
                                std::format("Semantic query-index rows require {} bytes, exceeding the configured "
                                            "spill limit of {} bytes",
                                            total_spill_bytes, options.maximum_spill_bytes),
                                "Raise the query-index spill limit or lower the model fact and occurrence budgets."),
                    "spill_budget_exceeded");
    }

    const auto check_cancellation = [&](std::string_view stage) -> std::optional<Error> {
        span.attribute("class_recovery.query_index_spill.cancellation_stage", stage);
        if (!is_cancelled)
            return std::nullopt;
        try {
            if (!is_cancelled())
                return std::nullopt;
            return Error::make(DiagnosticCode::cancelled,
                               "Semantic query-index spill was cancelled before model publication");
        } catch (...) {
            return Error::make(DiagnosticCode::invalid_argument,
                               "Semantic query-index cancellation callback failed",
                               "Use a nonthrowing, nonblocking cancellation probe and retry the build.");
        }
    };
    if (const auto cancelled = check_cancellation("preflight"))
        return fail(*cancelled, "cancelled_before_mapping");
    std::shared_ptr<detail::TemporaryMappedIndexFile> file;
    if (total_aligned_bytes != 0U) {
        auto created_file = detail::TemporaryMappedIndexFile::create(
            options.temporary_directory, static_cast<std::size_t>(total_aligned_bytes),
            detail::any_page_backing_enabled(options) ? options.page_size_bytes : 64U * 1024U,
            detail::any_page_backing_enabled(options) ? options.maximum_page_cache_bytes : 4U * 1024U * 1024U);
        if (!created_file)
            return fail(created_file.error(), "temporary_mapping_create");
        file = std::move(*created_file);
    }

    std::uint64_t copied_bytes{};
    std::optional<Error> copy_error;
    const auto copy_table = [&]<typename Table>(std::size_t slot, const Table& table) -> bool {
        using Row = typename Table::value_type;
        const auto byte_count = table.size() * sizeof(Row);
        if (byte_count == 0U)
            return true;
        if (!file) {
            copy_error = Error::make(DiagnosticCode::resource_unavailable,
                                     "A nonempty semantic row table has no primary spill mapping");
            return false;
        }
        const auto* source = reinterpret_cast<const std::byte*>(table.data());
        auto* destination = file->writable_bytes() + table_offsets[slot];
        constexpr std::size_t copy_chunk_bytes = 1024U * 1024U;
        for (std::size_t offset = 0U; offset < byte_count;) {
            const auto chunk = std::min(copy_chunk_bytes, byte_count - offset);
            std::memcpy(destination + offset, source + offset, chunk);
            offset += chunk;
            copied_bytes += chunk;
            if ((offset % copy_chunk_bytes) == 0U) {
                if (const auto cancelled = check_cancellation("copy_rows")) {
                    copy_error = *cancelled;
                    return false;
                }
            }
        }
        if (const auto cancelled = check_cancellation("copy_rows")) {
            copy_error = *cancelled;
            return false;
        }
        return true;
    };
    const auto copy_query_posting_table = [&]<typename Table>(std::size_t slot, const Table& table) {
        return query_postings_use_page_file || table.is_paged_backed() || copy_table(slot, table);
    };
    const bool copy_completed = copy_query_posting_table(0U, index.relations_by_occurrence) &&
        copy_query_posting_table(1U, index.call_bindings_by_context) &&
        copy_query_posting_table(2U, index.fields_by_occurrence) &&
        copy_query_posting_table(3U, index.fields_by_owner_group) &&
        copy_query_posting_table(4U, index.memory_state_facts_by_occurrence) &&
        copy_query_posting_table(5U, index.points_to_facts_by_occurrence) &&
        copy_query_posting_table(6U, index.escape_facts_by_occurrence) &&
        copy_query_posting_table(7U, index.type_evidence_by_occurrence) &&
        copy_query_posting_table(8U, index.use_observations_by_occurrence) &&
        copy_query_posting_table(9U, index.frontiers_by_occurrence) &&
        copy_query_posting_table(10U, index.object_groups_by_root) &&
        copy_query_posting_table(11U, index.machine_data_reads_by_occurrence) &&
        copy_query_posting_table(12U, index.indirect_call_targets_by_occurrence) &&
        copy_query_posting_table(13U, index.virtual_table_metadata_by_occurrence) &&
        copy_query_posting_table(14U, index.stable_node_index_rows) &&
        copy_query_posting_table(15U, index.stable_cfg_edge_index_rows) &&
        copy_query_posting_table(16U, index.stable_global_storage_index_rows) &&
        (!implicit_entry_ports || implicit_entry_ports->is_backed() || implicit_entry_ports_use_page_file ||
         copy_table(92U, *implicit_entry_ports)) &&
        (!implicit_entry_port_address_spaces ||
         implicit_entry_port_address_spaces->row_segment().is_backed() ||
         implicit_entry_port_address_space_rows_use_page_file ||
         copy_table(101U, implicit_entry_port_address_spaces->row_segment())) &&
        (!implicit_entry_port_address_spaces ||
         implicit_entry_port_address_spaces->text_segment().is_backed() ||
         implicit_entry_port_address_space_text_use_page_file ||
         copy_table(102U, implicit_entry_port_address_spaces->text_segment())) &&
        (!function_manifests_need_backing || function_manifest_rows_use_page_file ||
         function_manifests->row_segment().is_backed() || copy_table(93U, function_manifests->row_segment())) &&
        (!function_manifests_need_backing || function_manifest_text_use_page_file ||
         function_manifests->text_segment().is_backed() || copy_table(94U, function_manifests->text_segment())) &&
        (!program_data_manifest_need_backing || program_data_manifest_use_page_file ||
         program_data_manifest->regions.row_segment().is_backed() ||
         copy_table(95U, program_data_manifest->regions.row_segment())) &&
        (!program_data_manifest_need_backing || program_data_manifest_use_page_file ||
         program_data_manifest->regions.text_segment().is_backed() ||
         copy_table(96U, program_data_manifest->regions.text_segment())) &&
        (!program_data_manifest_need_backing || program_data_manifest_use_page_file ||
         program_data_manifest->relocations.row_segment().is_backed() ||
         copy_table(97U, program_data_manifest->relocations.row_segment())) &&
        (!program_data_manifest_need_backing || program_data_manifest_use_page_file ||
         program_data_manifest->relocations.text_segment().is_backed() ||
         copy_table(98U, program_data_manifest->relocations.text_segment())) &&
        (!program_data_manifest_need_backing || program_data_manifest_use_page_file ||
         program_data_manifest->modules.row_segment().is_backed() ||
         copy_table(99U, program_data_manifest->modules.row_segment())) &&
        (!program_data_manifest_need_backing || program_data_manifest_use_page_file ||
         program_data_manifest->modules.text_segment().is_backed() ||
         copy_table(100U, program_data_manifest->modules.text_segment())) &&
        (!external_lifetime_contracts_need_backing || external_lifetime_contract_rows_use_page_file ||
         external_lifetime_contracts->row_segment().is_backed() ||
         copy_table(103U, external_lifetime_contracts->row_segment())) &&
        (!external_lifetime_contracts_need_backing || external_lifetime_contract_text_use_page_file ||
         external_lifetime_contracts->text_segment().is_backed() ||
         copy_table(104U, external_lifetime_contracts->text_segment())) &&
        (!external_no_write_contracts_need_backing || external_no_write_contract_rows_use_page_file ||
         external_no_write_contracts->row_segment().is_backed() ||
         copy_table(105U, external_no_write_contracts->row_segment())) &&
        (!external_no_write_contracts_need_backing || external_no_write_contract_text_use_page_file ||
         external_no_write_contracts->text_segment().is_backed() ||
         copy_table(106U, external_no_write_contracts->text_segment())) &&
        (!type_evidence_needs_backing || type_evidence_uses_page_file || copy_table(17U, type_evidence)) &&
        (!use_observations_need_backing || use_observations_use_page_file ||
         copy_table(18U, use_observations)) &&
        (!pending_dependencies_need_backing || pending_dependencies_use_page_file ||
         copy_table(19U, pending_dependencies)) &&
        (!escape_facts_need_backing || escape_facts_use_page_file || copy_table(20U, escape_facts)) &&
        (!points_to_facts_need_backing || points_to_facts_use_page_file ||
         copy_table(21U, points_to_facts)) &&
        (!points_to_supports_need_backing || value_relation_indexes_use_page_file ||
         copy_table(22U, points_to_support_occurrences)) &&
        (!exact_groups_need_backing || value_relation_indexes_use_page_file ||
         copy_table(23U, exact_value_groups)) &&
        (!exact_group_members_need_backing || value_relation_indexes_use_page_file ||
         copy_table(24U, exact_value_group_members)) &&
        (!semantic_domains_need_backing || value_relation_indexes_use_page_file ||
         copy_table(25U, semantic_domains)) &&
        (!semantic_domain_members_need_backing || value_relation_indexes_use_page_file ||
         copy_table(26U, semantic_domain_members)) &&
        (!semantic_domain_rules_need_backing || value_relation_indexes_use_page_file ||
         copy_table(27U, semantic_domain_rules)) &&
        (!field_facts_need_backing || field_observations_use_page_file ||
         copy_table(28U, fields->row_segment())) &&
        (!field_facts_need_backing || field_observations_use_page_file ||
         copy_table(29U, fields->bit_mapping_segment())) &&
        (!field_facts_need_backing || field_observations_use_page_file ||
         copy_table(30U, fields->address_term_segment())) &&
        (!field_facts_need_backing || field_observations_use_page_file ||
         copy_table(31U, fields->text_segment())) &&
        (!relation_facts_need_backing || relation_fact_rows_use_page_file ||
         copy_table(32U, relations->row_segment())) &&
        (!relation_facts_need_backing || relation_fact_rows_use_page_file ||
         copy_table(33U, relations->support_segment())) &&
        (!relation_facts_need_backing || relation_fact_rows_use_page_file ||
         copy_table(34U, relations->support_bundle_segment())) &&
        (!relation_facts_need_backing || relation_fact_rows_use_page_file ||
         copy_table(35U, relations->support_bundle_occurrence_segment())) &&
        (!relation_facts_need_backing || relation_fact_rows_use_page_file ||
         copy_table(36U, relations->text_segment())) &&
        (!memory_state_facts_need_backing || memory_state_facts_use_page_file ||
         copy_table(37U, memory_state_facts->row_segment())) &&
        (!memory_state_facts_need_backing || memory_state_facts_use_page_file ||
         copy_table(38U, memory_state_facts->payload_segment())) &&
        (!contexts_need_backing || context_rows_use_page_file || copy_table(39U, contexts->row_segment())) &&
        (!contexts_need_backing || context_payloads_use_page_file ||
         (copy_table(40U, contexts->predicate_text_segment()) &&
          copy_table(41U, contexts->alternative_context_segment()) &&
          copy_table(107U, contexts->conjunctive_context_segment()) &&
          copy_table(42U, contexts->typed_predicate_segment()) &&
          copy_table(43U, contexts->guard_alternative_segment()) &&
          copy_table(44U, contexts->guard_predicate_segment()))) &&
        (!occurrences_need_backing || node_identity_rows_use_page_file ||
         copy_table(45U, occurrences->row_segment())) &&
        (!occurrences_need_backing || node_identity_text_use_page_file ||
         copy_table(46U, occurrences->text_segment())) &&
        (!occurrences_need_backing || node_identity_rows_use_page_file ||
         copy_table(47U, occurrences->occurrence_index_segment())) &&
        (!machine_data_read_rows_need_backing || machine_data_reads_use_page_file ||
         copy_table(48U, machine_data_reads->row_segment())) &&
        (!machine_data_read_text_need_backing || machine_data_reads_use_page_file ||
         copy_table(49U, machine_data_reads->text_segment())) &&
        (!frontiers_need_backing || frontiers_use_page_file ||
         (copy_table(50U, frontiers->row_segment()) && copy_table(51U, frontiers->text_segment()))) &&
        (!indirect_call_targets_need_backing || indirect_call_targets_use_page_file ||
         copy_table(52U, indirect_call_targets->row_segment())) &&
        (!indirect_call_targets_need_backing || indirect_call_targets_use_page_file ||
         copy_table(53U, indirect_call_targets->image_read_index_segment())) &&
        (!indirect_call_targets_need_backing || indirect_call_targets_use_page_file ||
         copy_table(54U, indirect_call_targets->value_flow_edge_segment())) &&
        (!indirect_call_targets_need_backing || indirect_call_targets_use_page_file ||
         copy_table(55U, indirect_call_targets->candidate_function_segment())) &&
        (!indirect_call_targets_need_backing || indirect_call_targets_use_page_file ||
         copy_table(56U, indirect_call_targets->candidate_entry_segment())) &&
        (!indirect_call_targets_need_backing || indirect_call_targets_use_page_file ||
         copy_table(57U, indirect_call_targets->address_space_segment())) &&
        (!indirect_call_targets_need_backing || indirect_call_targets_use_page_file ||
         copy_table(58U, indirect_call_targets->text_segment())) &&
        (!abstract_regions_need_backing || abstract_region_rows_use_page_file ||
         abstract_regions->row_segment().is_backed() ||
         copy_table(59U, abstract_regions->row_segment())) &&
        (!abstract_regions_need_backing || abstract_region_address_spaces_use_page_file ||
         abstract_regions->address_space_segment().is_backed() ||
         copy_table(60U, abstract_regions->address_space_segment())) &&
        (!abstract_regions_need_backing || abstract_region_text_use_page_file ||
         abstract_regions->text_segment().is_backed() ||
         copy_table(61U, abstract_regions->text_segment())) &&
        (!global_storage_needs_backing || global_storage_rows_use_page_file ||
         global_storage_identities->row_segment().is_backed() ||
         copy_table(62U, global_storage_identities->row_segment())) &&
        (!global_storage_needs_backing || global_storage_string_rows_use_page_file ||
         global_storage_identities->string_segment().is_backed() ||
         copy_table(63U, global_storage_identities->string_segment())) &&
        (!global_storage_needs_backing || global_storage_text_use_page_file ||
         global_storage_identities->text_segment().is_backed() ||
         copy_table(64U, global_storage_identities->text_segment())) &&
        (!global_storage_needs_backing || global_storage_access_rows_use_page_file ||
         global_storage_identities->access_segment().is_backed() ||
         copy_table(65U, global_storage_identities->access_segment())) &&
        (!cfg_edge_identities_need_backing || cfg_edge_identity_rows_use_page_file ||
         cfg_edge_identities->row_segment().is_backed() ||
         copy_table(66U, cfg_edge_identities->row_segment())) &&
        (!cfg_edge_identities_need_backing || cfg_edge_identity_text_use_page_file ||
         cfg_edge_identities->text_segment().is_backed() ||
         copy_table(67U, cfg_edge_identities->text_segment())) &&
        (!tag_assignments_need_backing || tag_assignment_rows_use_page_file ||
         tag_assignments->row_segment().is_backed() ||
         copy_table(68U, tag_assignments->row_segment())) &&
        (!tag_assignments_need_backing || tag_name_rows_use_page_file ||
         tag_assignments->name_segment().is_backed() ||
         copy_table(69U, tag_assignments->name_segment())) &&
        (!tag_assignments_need_backing || tag_text_use_page_file || tag_assignments->text_segment().is_backed() ||
         copy_table(70U, tag_assignments->text_segment())) &&
        (!observed_layout_shapes_need_backing || observed_layout_shape_rows_use_page_file ||
         observed_layout_shapes->row_segment().is_backed() ||
         copy_table(71U, observed_layout_shapes->row_segment())) &&
        (!observed_layout_shapes_need_backing || observed_layout_shape_fields_use_page_file ||
         observed_layout_shapes->field_segment().is_backed() ||
         copy_table(72U, observed_layout_shapes->field_segment())) &&
        (!observed_layout_shapes_need_backing || observed_layout_shape_objects_use_page_file ||
         observed_layout_shapes->object_group_segment().is_backed() ||
         copy_table(73U, observed_layout_shapes->object_group_segment())) &&
        (!observed_layout_shapes_need_backing || observed_layout_shape_support_fields_use_page_file ||
         observed_layout_shapes->support_field_segment().is_backed() ||
         copy_table(74U, observed_layout_shapes->support_field_segment())) &&
        (!observed_layout_shapes_need_backing || observed_layout_shape_bit_mappings_use_page_file ||
         observed_layout_shapes->bit_mapping_segment().is_backed() ||
         copy_table(75U, observed_layout_shapes->bit_mapping_segment())) &&
        (!observed_layout_shapes_need_backing || observed_layout_shape_strides_use_page_file ||
         observed_layout_shapes->index_stride_segment().is_backed() ||
         copy_table(76U, observed_layout_shapes->index_stride_segment())) &&
        (!observed_layout_shapes_need_backing || observed_layout_shape_value_kinds_use_page_file ||
         observed_layout_shapes->value_kind_segment().is_backed() ||
         copy_table(77U, observed_layout_shapes->value_kind_segment())) &&
        (!object_groups_need_backing || object_group_rows_use_page_file || object_groups->row_segment().is_backed() ||
         copy_table(78U, object_groups->row_segment())) &&
        (!object_groups_need_backing || object_group_roots_use_page_file ||
         object_groups->root_segment().is_backed() ||
         copy_table(79U, object_groups->root_segment())) &&
        (!object_groups_need_backing || object_group_fields_use_page_file ||
         object_groups->field_segment().is_backed() ||
         copy_table(80U, object_groups->field_segment())) &&
        (!object_groups_need_backing || object_group_related_use_page_file ||
         object_groups->related_group_segment().is_backed() ||
         copy_table(81U, object_groups->related_group_segment())) &&
        (!object_groups_need_backing || object_group_memory_state_use_page_file ||
         object_groups->memory_state_segment().is_backed() ||
         copy_table(82U, object_groups->memory_state_segment())) &&
        (!object_groups_need_backing || object_group_address_spaces_use_page_file ||
         object_groups->address_space_segment().is_backed() ||
         copy_table(83U, object_groups->address_space_segment())) &&
        (!object_groups_need_backing || object_group_text_use_page_file ||
         object_groups->text_segment().is_backed() ||
         copy_table(84U, object_groups->text_segment())) &&
        (!source_body_function_rows_need_backing || source_body_function_rows_use_page_file ||
         copy_table(85U, source_body_ranges->function_segment())) &&
        (!source_body_range_rows_need_backing || source_body_range_rows_use_page_file ||
         copy_table(86U, source_body_ranges->range_segment())) &&
        (!source_body_text_need_backing || source_body_text_use_page_file ||
         copy_table(87U, source_body_ranges->text_segment())) &&
        (!virtual_table_metadata_needs_backing || virtual_table_metadata_fact_rows_use_page_file ||
         virtual_table_metadata->fact_rows_segment().is_backed() ||
         copy_table(88U, virtual_table_metadata->fact_rows_segment())) &&
        (!virtual_table_metadata_needs_backing || virtual_table_metadata_call_rows_use_page_file ||
         virtual_table_metadata->call_occurrences_segment().is_backed() ||
         copy_table(89U, virtual_table_metadata->call_occurrences_segment())) &&
        (!virtual_table_metadata_needs_backing || virtual_table_metadata_read_rows_use_page_file ||
         virtual_table_metadata->reads_segment().is_backed() ||
         copy_table(90U, virtual_table_metadata->reads_segment())) &&
        (!virtual_table_metadata_needs_backing || virtual_table_metadata_text_use_page_file ||
         virtual_table_metadata->text_segment().is_backed() ||
         copy_table(91U, virtual_table_metadata->text_segment()));
    if (!copy_completed) {
        const auto error = copy_error.value_or(
            Error::make(DiagnosticCode::resource_unavailable,
                        "Semantic query-index rows could not be copied to backing"));
        return fail(error, error.code == DiagnosticCode::cancelled ? "cancelled_during_copy" : "spill_copy_failed");
    }

    std::shared_ptr<detail::TemporaryMappedIndexFile> fact_page_file;
    std::array<std::optional<SemanticPagedRowView<SemanticOccurrencePosting>>, 12U>
        paged_query_occurrence_postings;
    std::optional<SemanticPagedRowView<SemanticContextRelationPosting>> paged_query_call_bindings;
    std::optional<SemanticPagedRowView<SemanticGroupPosting>> paged_query_owner_fields;
    std::array<std::optional<SemanticPagedRowView<std::uint32_t>>, 3U> paged_query_identity_postings;
    std::optional<SemanticPagedRowView<SemanticTypeEvidence>> paged_type_evidence_view;
    std::optional<SemanticPagedRowView<SemanticImplicitEntryPortFact>> paged_implicit_entry_ports_view;
    std::optional<SemanticPagedRowView<SemanticImplicitEntryPortAddressSpaceTable::storage_row_type>>
        paged_implicit_entry_port_address_space_rows_view;
    std::optional<SemanticPagedRowView<char>> paged_implicit_entry_port_address_space_text_view;
    std::optional<SemanticPagedRowView<SemanticFunctionManifestTable::storage_row_type>>
        paged_function_manifest_rows_view;
    std::optional<SemanticPagedRowView<char>> paged_function_manifest_text_view;
    std::optional<SemanticPagedRowView<SemanticProgramDataManifest::RegionRow>>
        paged_program_data_region_rows_view;
    std::optional<SemanticPagedRowView<char>> paged_program_data_region_text_view;
    std::optional<SemanticPagedRowView<SemanticProgramDataManifest::RelocationRow>>
        paged_program_data_relocation_rows_view;
    std::optional<SemanticPagedRowView<char>> paged_program_data_relocation_text_view;
    std::optional<SemanticPagedRowView<SemanticProgramDataManifest::ModuleRow>>
        paged_program_data_module_rows_view;
    std::optional<SemanticPagedRowView<char>> paged_program_data_module_text_view;
    std::optional<SemanticPagedRowView<SemanticUseObservation>> paged_use_observations_view;
    std::optional<SemanticPagedRowView<SemanticPendingDependency>> paged_pending_dependencies_view;
    std::optional<SemanticPagedRowView<SemanticPointsToFactRow>> paged_points_to_facts_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_points_to_supports_view;
    std::optional<SemanticPagedRowView<SemanticExactValueGroupRow>> paged_exact_value_groups_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_exact_value_group_members_view;
    std::optional<SemanticPagedRowView<SemanticDomainRow>> paged_semantic_domains_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_semantic_domain_members_view;
    std::optional<SemanticPagedRowView<SemanticDomainRuleKind>> paged_semantic_domain_rules_view;
    std::optional<SemanticPagedRowView<SemanticEscapeFact>> paged_escape_facts_view;
    std::optional<SemanticPagedRowView<SemanticFieldObservationRow>> paged_field_observations_view;
    std::optional<SemanticPagedRowView<SemanticBitRangeMapping>> paged_field_bit_mappings_view;
    std::optional<SemanticPagedRowView<SemanticAddressIndexTerm>> paged_field_address_terms_view;
    std::optional<SemanticPagedRowView<char>> paged_field_text_view;
    std::optional<SemanticPagedRowView<SemanticRelationFactRow>> paged_relation_facts_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_relation_support_view;
    std::optional<SemanticPagedRowView<SemanticRelationSupportBundleRow>> paged_relation_support_bundles_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_relation_support_bundle_occurrences_view;
    std::optional<SemanticPagedRowView<char>> paged_relation_text_view;
    std::optional<SemanticPagedRowView<SemanticNodeIndexRow>> paged_node_identity_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_occurrence_index_view;
    std::optional<SemanticPagedRowView<char>> paged_node_identity_text_view;
    std::optional<SemanticPagedRowView<SemanticMemoryStateFactRow>> paged_memory_state_rows_view;
    std::optional<SemanticPagedRowView<char>> paged_memory_state_payload_view;
    std::optional<SemanticPagedRowView<SemanticContextFactRow>> paged_context_rows_view;
    std::optional<SemanticPagedRowView<char>> paged_context_predicate_text_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_context_alternative_contexts_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_context_conjunctive_contexts_view;
    std::optional<SemanticPagedRowView<SemanticGuardPredicate>> paged_context_typed_predicates_view;
    std::optional<SemanticPagedRowView<SemanticGuardAlternativeRow>> paged_context_guard_alternatives_view;
    std::optional<SemanticPagedRowView<SemanticGuardPredicate>> paged_context_guard_predicates_view;
    std::optional<SemanticPagedRowView<SemanticMachineDataReadFactRow>> paged_machine_data_read_rows_view;
    std::optional<SemanticPagedRowView<char>> paged_machine_data_read_text_view;
    std::optional<SemanticPagedRowView<SemanticFrontierRow>> paged_frontier_rows_view;
    std::optional<SemanticPagedRowView<char>> paged_frontier_text_view;
    using SourceBodyFunctionRow = typename std::remove_cvref_t<
        decltype(std::declval<SemanticSourceBodyRangeTable&>().function_segment())>::value_type;
    using SourceBodyRangeRow = typename std::remove_cvref_t<
        decltype(std::declval<SemanticSourceBodyRangeTable&>().range_segment())>::value_type;
    std::optional<SemanticPagedRowView<SourceBodyFunctionRow>> paged_source_body_function_rows_view;
    std::optional<SemanticPagedRowView<SourceBodyRangeRow>> paged_source_body_range_rows_view;
    std::optional<SemanticPagedRowView<char>> paged_source_body_text_view;
    std::optional<SemanticPagedRowView<SemanticAbstractRegionRow>> paged_abstract_region_rows_view;
    std::optional<SemanticPagedRowView<SemanticAbstractRegionAddressSpaceRow>>
        paged_abstract_region_address_spaces_view;
    std::optional<SemanticPagedRowView<char>> paged_abstract_region_text_view;
    std::optional<SemanticPagedRowView<SemanticGlobalStorageIdentityRow>> paged_global_storage_rows_view;
    std::optional<SemanticPagedRowView<SemanticGlobalStorageStringRow>> paged_global_storage_strings_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_global_storage_accesses_view;
    std::optional<SemanticPagedRowView<char>> paged_global_storage_text_view;
    std::optional<SemanticPagedRowView<SemanticCfgEdgeIdentityRow>> paged_cfg_edge_identity_rows_view;
    std::optional<SemanticPagedRowView<char>> paged_cfg_edge_identity_text_view;
    std::optional<SemanticPagedRowView<SemanticTagAssignmentRow>> paged_tag_assignment_rows_view;
    std::optional<SemanticPagedRowView<SemanticTagNameRow>> paged_tag_name_rows_view;
    std::optional<SemanticPagedRowView<char>> paged_tag_text_view;
    std::optional<SemanticPagedRowView<SemanticObservedLayoutShapeRow>> paged_observed_layout_shape_rows_view;
    std::optional<SemanticPagedRowView<SemanticObservedLayoutFieldRow>> paged_observed_layout_shape_fields_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_observed_layout_shape_objects_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_observed_layout_shape_support_fields_view;
    std::optional<SemanticPagedRowView<SemanticBitRangeMapping>> paged_observed_layout_shape_bit_mappings_view;
    std::optional<SemanticPagedRowView<std::int64_t>> paged_observed_layout_shape_strides_view;
    std::optional<SemanticPagedRowView<SemanticTypeKind>> paged_observed_layout_shape_value_kinds_view;
    std::optional<SemanticPagedRowView<SemanticObjectGroupRow>> paged_object_group_rows_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_object_group_roots_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_object_group_fields_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_object_group_related_groups_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_object_group_memory_state_view;
    using ObjectGroupAddressSpaceRow = typename std::remove_cvref_t<
        decltype(std::declval<SemanticObjectGroupTable&>().address_space_segment())>::value_type;
    std::optional<SemanticPagedRowView<ObjectGroupAddressSpaceRow>> paged_object_group_address_spaces_view;
    std::optional<SemanticPagedRowView<char>> paged_object_group_text_view;
    using VirtualTableMetadataFactRow = typename std::remove_cvref_t<
        decltype(std::declval<SemanticVirtualTableMetadataFactTable&>().fact_rows_segment())>::value_type;
    using VirtualTableMetadataReadRow = typename std::remove_cvref_t<
        decltype(std::declval<SemanticVirtualTableMetadataFactTable&>().reads_segment())>::value_type;
    std::optional<SemanticPagedRowView<VirtualTableMetadataFactRow>> paged_virtual_table_metadata_fact_rows_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_virtual_table_metadata_call_rows_view;
    std::optional<SemanticPagedRowView<VirtualTableMetadataReadRow>> paged_virtual_table_metadata_read_rows_view;
    std::optional<SemanticPagedRowView<char>> paged_virtual_table_metadata_text_view;
    std::optional<SemanticPagedRowView<SemanticIndirectCallTargetFactRow>> paged_indirect_call_target_rows_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_indirect_call_image_reads_view;
    std::optional<SemanticPagedRowView<SemanticIndirectCallFlowEdge>> paged_indirect_call_flow_edges_view;
    std::optional<SemanticPagedRowView<std::uint32_t>> paged_indirect_call_candidate_functions_view;
    std::optional<SemanticPagedRowView<SemanticIndirectCallAddressRow>> paged_indirect_call_candidate_entries_view;
    std::optional<SemanticPagedRowView<SemanticIndirectCallAddressSpaceRow>>
        paged_indirect_call_address_spaces_view;
    std::optional<SemanticPagedRowView<char>> paged_indirect_call_address_space_text_view;
    std::optional<SemanticPagedRowView<SemanticExternalEffectContractRow>>
        paged_external_lifetime_contract_rows_view;
    std::optional<SemanticPagedRowView<char>> paged_external_lifetime_contract_text_view;
    std::optional<SemanticPagedRowView<SemanticExternalEffectContractRow>>
        paged_external_no_write_contract_rows_view;
    std::optional<SemanticPagedRowView<char>> paged_external_no_write_contract_text_view;
    if (page_backed_fact_file_bytes != 0U) {
        auto created_page_file = detail::TemporaryMappedIndexFile::create(
            options.temporary_directory, static_cast<std::size_t>(page_backed_fact_file_bytes),
            options.page_size_bytes, options.maximum_page_cache_bytes, true);
        if (!created_page_file)
            return fail(created_page_file.error(), "fact_page_file_create");
        fact_page_file = std::move(*created_page_file);

        constexpr std::size_t page_file_copy_chunk_bytes = 1024U * 1024U;
        std::uint64_t page_file_copied_bytes{};
        std::uint64_t page_file_copy_peak_buffer_bytes{};
        telemetry::Span page_file_copy_span{"class_recovery.query_index.spill.fact_page_file_copy",
                                            telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                            "class_recovery"};
        active_fact_page_copy_span = &page_file_copy_span;
        page_file_copy_span.attribute("class_recovery.query_index_spill.fact_page_file.required_bytes",
                                      detail::telemetry_count(page_backed_fact_file_bytes));
        page_file_copy_span.attribute("class_recovery.query_index_spill.fact_page_file.writer_mapping_bytes",
                                      detail::telemetry_count(fact_page_file->writable_mapping_bytes()));
        page_file_copy_span.attribute("class_recovery.query_index_spill.fact_page_file.copy_chunk_limit_bytes",
                                      detail::telemetry_count(page_file_copy_chunk_bytes));
        const auto copy_paged_fact = [&]<typename Table>(const Table& table, std::size_t byte_offset,
                                                         std::string_view cancellation_stage) -> Result<void> {
            using Row = typename Table::value_type;
            static_assert(sizeof(Row) <= page_file_copy_chunk_bytes,
                          "One fixed semantic row must fit inside the bounded fact-page copy chunk");
            const auto row_bytes = table.size() * sizeof(Row);
            if (row_bytes == 0U)
                return {};
            if (table.is_paged_backed()) {
                const auto rows_per_chunk = std::max<std::size_t>(1U, page_file_copy_chunk_bytes / sizeof(Row));
                for (std::size_t first_row = 0U; first_row < table.size();) {
                    const auto row_count = std::min(rows_per_chunk, table.size() - first_row);
                    auto rows = table.read_range(first_row, row_count);
                    if (!rows)
                        return std::unexpected(rows.error());
                    const auto offset = first_row * sizeof(Row);
                    const auto chunk = row_count * sizeof(Row);
                    page_file_copy_peak_buffer_bytes = std::max<std::uint64_t>(
                        page_file_copy_peak_buffer_bytes,
                        detail::telemetry_count(rows->capacity() * sizeof(Row)));
                    const auto written = fact_page_file->write_file_bytes(
                        byte_offset + offset,
                        std::span<const std::byte>{reinterpret_cast<const std::byte*>(rows->data()), chunk});
                    if (!written)
                        return std::unexpected(written.error());
                    first_row += row_count;
                    copied_bytes += chunk;
                    page_file_copied_bytes += chunk;
                    if (const auto cancelled = check_cancellation(cancellation_stage))
                        return std::unexpected(*cancelled);
                }
            } else {
                const auto* source = reinterpret_cast<const std::byte*>(table.data());
                for (std::size_t offset = 0U; offset < row_bytes;) {
                    const auto chunk = std::min(page_file_copy_chunk_bytes, row_bytes - offset);
                    const auto written = fact_page_file->write_file_bytes(
                        byte_offset + offset, std::span<const std::byte>{source + offset, chunk});
                    if (!written)
                        return std::unexpected(written.error());
                    offset += chunk;
                    copied_bytes += chunk;
                    page_file_copied_bytes += chunk;
                    if ((offset % page_file_copy_chunk_bytes) == 0U) {
                        if (const auto cancelled = check_cancellation(cancellation_stage))
                            return std::unexpected(*cancelled);
                    }
                }
                if (const auto cancelled = check_cancellation(cancellation_stage))
                    return std::unexpected(*cancelled);
            }
            return {};
        };
        const auto copy_query_posting_table_to_pages = [&]<typename Table>(std::size_t slot,
                                                                           const Table& table,
                                                                           std::string_view stage) -> Result<void> {
            if (!query_postings_use_page_file || table.empty() || table.is_paged_backed())
                return {};
            return copy_paged_fact(table, query_posting_page_file_offsets[slot], stage);
        };
        const auto copy_query_postings_to_pages = [&]() -> Result<void> {
            Result<void> copied;
            copied = copy_query_posting_table_to_pages(0U, index.relations_by_occurrence,
                                                       "copy_query_relation_postings");
            if (!copied) return copied;
            copied = copy_query_posting_table_to_pages(1U, index.call_bindings_by_context,
                                                       "copy_query_call_binding_postings");
            if (!copied) return copied;
            copied = copy_query_posting_table_to_pages(2U, index.fields_by_occurrence,
                                                       "copy_query_field_postings");
            if (!copied) return copied;
            copied = copy_query_posting_table_to_pages(3U, index.fields_by_owner_group,
                                                       "copy_query_owner_field_postings");
            if (!copied) return copied;
            copied = copy_query_posting_table_to_pages(4U, index.memory_state_facts_by_occurrence,
                                                       "copy_query_memory_state_postings");
            if (!copied) return copied;
            copied = copy_query_posting_table_to_pages(5U, index.points_to_facts_by_occurrence,
                                                       "copy_query_points_to_postings");
            if (!copied) return copied;
            copied = copy_query_posting_table_to_pages(6U, index.escape_facts_by_occurrence,
                                                       "copy_query_escape_postings");
            if (!copied) return copied;
            copied = copy_query_posting_table_to_pages(7U, index.type_evidence_by_occurrence,
                                                       "copy_query_type_evidence_postings");
            if (!copied) return copied;
            copied = copy_query_posting_table_to_pages(8U, index.use_observations_by_occurrence,
                                                       "copy_query_use_observation_postings");
            if (!copied) return copied;
            copied = copy_query_posting_table_to_pages(9U, index.frontiers_by_occurrence,
                                                       "copy_query_frontier_postings");
            if (!copied) return copied;
            copied = copy_query_posting_table_to_pages(10U, index.object_groups_by_root,
                                                       "copy_query_object_group_postings");
            if (!copied) return copied;
            copied = copy_query_posting_table_to_pages(11U, index.machine_data_reads_by_occurrence,
                                                       "copy_query_machine_data_read_postings");
            if (!copied) return copied;
            copied = copy_query_posting_table_to_pages(12U, index.indirect_call_targets_by_occurrence,
                                                       "copy_query_indirect_target_postings");
            if (!copied) return copied;
            copied = copy_query_posting_table_to_pages(13U, index.virtual_table_metadata_by_occurrence,
                                                       "copy_query_virtual_table_postings");
            if (!copied) return copied;
            copied = copy_query_posting_table_to_pages(14U, index.stable_node_index_rows,
                                                       "copy_query_stable_node_postings");
            if (!copied) return copied;
            copied = copy_query_posting_table_to_pages(15U, index.stable_cfg_edge_index_rows,
                                                       "copy_query_stable_cfg_postings");
            if (!copied) return copied;
            return copy_query_posting_table_to_pages(16U, index.stable_global_storage_index_rows,
                                                     "copy_query_global_storage_postings");
        };
        if (auto copied = copy_query_postings_to_pages(); !copied)
            return fail(copied.error(), "cancelled_or_failed_query_posting_page_copy");
        if (type_evidence_uses_page_file) {
            auto copied = copy_paged_fact(type_evidence, type_evidence_page_file_offset,
                                          "copy_type_evidence_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_type_evidence_page_copy");
        }
        if (use_observations_use_page_file) {
            auto copied = copy_paged_fact(use_observations, use_observations_page_file_offset,
                                          "copy_use_observation_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_use_observation_page_copy");
        }
        if (pending_dependencies_use_page_file) {
            auto copied = copy_paged_fact(pending_dependencies, pending_dependencies_page_file_offset,
                                          "copy_pending_dependency_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_pending_dependency_page_copy");
        }
        if (points_to_facts_use_page_file) {
            auto copied = copy_paged_fact(points_to_facts, points_to_facts_page_file_offset,
                                          "copy_points_to_fact_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_points_to_fact_page_copy");
        }
        if (value_relation_indexes_use_page_file) {
            Result<void> copied;
            if (points_to_supports_need_backing) {
                copied = copy_paged_fact(points_to_support_occurrences, value_relation_page_file_offsets[0U],
                                         "copy_points_to_supports");
                if (!copied)
                    return fail(copied.error(), "cancelled_or_failed_points_to_support_page_copy");
            }
            if (exact_groups_need_backing) {
                copied = copy_paged_fact(exact_value_groups, value_relation_page_file_offsets[1U],
                                         "copy_exact_value_groups");
                if (!copied)
                    return fail(copied.error(), "cancelled_or_failed_exact_value_group_page_copy");
            }
            if (exact_group_members_need_backing) {
                copied = copy_paged_fact(exact_value_group_members, value_relation_page_file_offsets[2U],
                                         "copy_exact_value_group_members");
                if (!copied)
                    return fail(copied.error(), "cancelled_or_failed_exact_value_member_page_copy");
            }
            if (semantic_domains_need_backing) {
                copied = copy_paged_fact(semantic_domains, value_relation_page_file_offsets[3U],
                                         "copy_semantic_domains");
                if (!copied)
                    return fail(copied.error(), "cancelled_or_failed_semantic_domain_page_copy");
            }
            if (semantic_domain_members_need_backing) {
                copied = copy_paged_fact(semantic_domain_members, value_relation_page_file_offsets[4U],
                                         "copy_semantic_domain_members");
                if (!copied)
                    return fail(copied.error(), "cancelled_or_failed_semantic_domain_member_page_copy");
            }
            if (semantic_domain_rules_need_backing) {
                copied = copy_paged_fact(semantic_domain_rules, value_relation_page_file_offsets[5U],
                                         "copy_semantic_domain_rules");
                if (!copied)
                    return fail(copied.error(), "cancelled_or_failed_semantic_domain_rule_page_copy");
            }
        }
        if (escape_facts_use_page_file) {
            auto copied = copy_paged_fact(escape_facts, escape_facts_page_file_offset,
                                          "copy_escape_fact_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_escape_fact_page_copy");
        }
        if (field_observations_use_page_file) {
            auto copied = copy_paged_fact(fields->row_segment(), field_observation_page_file_offset,
                                          "copy_field_observation_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_field_observation_page_copy");
            copied = copy_paged_fact(fields->bit_mapping_segment(), field_bit_mapping_page_file_offset,
                                     "copy_field_bit_mapping_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_field_bit_mapping_page_copy");
            copied = copy_paged_fact(fields->address_term_segment(), field_address_term_page_file_offset,
                                     "copy_field_address_term_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_field_address_term_page_copy");
            copied = copy_paged_fact(fields->text_segment(), field_text_page_file_offset,
                                     "copy_field_text_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_field_text_page_copy");
        }
        if (relation_fact_rows_use_page_file) {
            auto copied = copy_paged_fact(relations->row_segment(), relation_fact_page_file_offset,
                                          "copy_relation_fact_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_relation_fact_page_copy");
            copied = copy_paged_fact(relations->support_segment(), relation_support_page_file_offset,
                                     "copy_relation_support_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_relation_support_page_copy");
            copied = copy_paged_fact(relations->support_bundle_segment(),
                                     relation_support_bundle_page_file_offset,
                                     "copy_relation_support_bundle_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_relation_support_bundle_page_copy");
            copied = copy_paged_fact(relations->support_bundle_occurrence_segment(),
                                     relation_support_bundle_occurrence_page_file_offset,
                                     "copy_relation_support_bundle_occurrence_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_relation_support_bundle_occurrence_page_copy");
            copied = copy_paged_fact(relations->text_segment(), relation_text_page_file_offset,
                                     "copy_relation_text_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_relation_text_page_copy");
        }
        if (node_identity_rows_use_page_file) {
            auto copied = copy_paged_fact(occurrences->row_segment(), node_identity_page_file_offset,
                                          "copy_node_identity_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_node_identity_page_copy");
            copied = copy_paged_fact(occurrences->occurrence_index_segment(), occurrence_index_page_file_offset,
                                     "copy_occurrence_index_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_occurrence_index_page_copy");
        }
        if (node_identity_text_use_page_file) {
            const auto copied = copy_paged_fact(occurrences->text_segment(), node_identity_text_page_file_offset,
                                                "copy_node_identity_text_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_node_identity_text_page_copy");
        }
        if (memory_state_facts_use_page_file) {
            auto copied = copy_paged_fact(memory_state_facts->row_segment(), memory_state_rows_page_file_offset,
                                          "copy_memory_state_fact_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_memory_state_row_page_copy");
            copied = copy_paged_fact(memory_state_facts->payload_segment(), memory_state_payload_page_file_offset,
                                     "copy_memory_state_fact_payload");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_memory_state_payload_page_copy");
        }
        if (context_rows_use_page_file) {
            auto copied = copy_paged_fact(contexts->row_segment(), context_rows_page_file_offset,
                                          "copy_context_fact_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_context_row_page_copy");
        }
        if (context_payloads_use_page_file) {
            auto copied = copy_paged_fact(contexts->predicate_text_segment(), context_payload_page_file_offsets[0U],
                                          "copy_context_predicate_text_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_context_predicate_text_page_copy");
            copied = copy_paged_fact(contexts->alternative_context_segment(), context_payload_page_file_offsets[1U],
                                     "copy_context_caller_alternative_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_context_alternative_page_copy");
            copied = copy_paged_fact(contexts->conjunctive_context_segment(), context_payload_page_file_offsets[2U],
                                     "copy_context_conjunctive_reference_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_context_conjunction_page_copy");
            copied = copy_paged_fact(contexts->typed_predicate_segment(), context_payload_page_file_offsets[3U],
                                     "copy_context_typed_predicate_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_context_typed_predicate_page_copy");
            copied = copy_paged_fact(contexts->guard_alternative_segment(), context_payload_page_file_offsets[4U],
                                     "copy_context_guard_route_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_context_guard_route_page_copy");
            copied = copy_paged_fact(contexts->guard_predicate_segment(), context_payload_page_file_offsets[5U],
                                     "copy_context_guard_predicate_pages");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_context_guard_predicate_page_copy");
        }
        if (machine_data_reads_use_page_file) {
            if (machine_data_read_rows_need_backing) {
                auto copied = copy_paged_fact(machine_data_reads->row_segment(), machine_data_read_rows_page_file_offset,
                                              "copy_machine_data_read_rows");
                if (!copied)
                    return fail(copied.error(), "cancelled_or_failed_machine_data_read_row_page_copy");
            }
            if (machine_data_read_text_need_backing) {
                auto copied = copy_paged_fact(machine_data_reads->text_segment(), machine_data_read_text_page_file_offset,
                                              "copy_machine_data_read_text");
                if (!copied)
                    return fail(copied.error(), "cancelled_or_failed_machine_data_read_text_page_copy");
            }
        }
        if (implicit_entry_ports_use_page_file) {
            auto copied = copy_paged_fact(*implicit_entry_ports, implicit_entry_ports_page_file_offset,
                                          "copy_implicit_entry_ports");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_implicit_entry_port_page_copy");
        }
        if (implicit_entry_port_address_space_rows_use_page_file) {
            auto copied = copy_paged_fact(implicit_entry_port_address_spaces->row_segment(),
                                          implicit_entry_port_address_space_page_file_offsets[0U],
                                          "copy_implicit_entry_port_address_space_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_implicit_entry_port_address_space_row_page_copy");
        }
        if (implicit_entry_port_address_space_text_use_page_file) {
            auto copied = copy_paged_fact(implicit_entry_port_address_spaces->text_segment(),
                                          implicit_entry_port_address_space_page_file_offsets[1U],
                                          "copy_implicit_entry_port_address_space_text");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_implicit_entry_port_address_space_text_page_copy");
        }
        if (function_manifest_rows_use_page_file) {
            auto copied = copy_paged_fact(function_manifests->row_segment(),
                                          function_manifest_page_file_offsets[0U],
                                          "copy_function_manifest_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_function_manifest_row_page_copy");
        }
        if (function_manifest_text_use_page_file) {
            auto copied = copy_paged_fact(function_manifests->text_segment(),
                                          function_manifest_page_file_offsets[1U],
                                          "copy_function_manifest_text");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_function_manifest_text_page_copy");
        }
        if (program_data_manifest_use_page_file) {
            auto copied = copy_paged_fact(program_data_manifest->regions.row_segment(),
                                          program_data_manifest_page_file_offsets[0U],
                                          "copy_program_data_region_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_program_data_region_row_page_copy");
            copied = copy_paged_fact(program_data_manifest->regions.text_segment(),
                                     program_data_manifest_page_file_offsets[1U],
                                     "copy_program_data_region_text");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_program_data_region_text_page_copy");
            copied = copy_paged_fact(program_data_manifest->relocations.row_segment(),
                                     program_data_manifest_page_file_offsets[2U],
                                     "copy_program_data_relocation_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_program_data_relocation_row_page_copy");
            copied = copy_paged_fact(program_data_manifest->relocations.text_segment(),
                                     program_data_manifest_page_file_offsets[3U],
                                     "copy_program_data_relocation_text");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_program_data_relocation_text_page_copy");
            copied = copy_paged_fact(program_data_manifest->modules.row_segment(),
                                     program_data_manifest_page_file_offsets[4U],
                                     "copy_program_data_module_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_program_data_module_row_page_copy");
            copied = copy_paged_fact(program_data_manifest->modules.text_segment(),
                                     program_data_manifest_page_file_offsets[5U],
                                     "copy_program_data_module_text");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_program_data_module_text_page_copy");
        }
        if (external_lifetime_contract_rows_use_page_file) {
            auto copied = copy_paged_fact(external_lifetime_contracts->row_segment(),
                                          external_lifetime_contract_page_file_offsets[0U],
                                          "copy_external_lifetime_contract_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_external_lifetime_contract_row_copy");
        }
        if (external_lifetime_contract_text_use_page_file) {
            auto copied = copy_paged_fact(external_lifetime_contracts->text_segment(),
                                          external_lifetime_contract_page_file_offsets[1U],
                                          "copy_external_lifetime_contract_text");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_external_lifetime_contract_text_copy");
        }
        if (external_no_write_contract_rows_use_page_file) {
            auto copied = copy_paged_fact(external_no_write_contracts->row_segment(),
                                          external_no_write_contract_page_file_offsets[0U],
                                          "copy_external_no_write_contract_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_external_no_write_contract_row_copy");
        }
        if (external_no_write_contract_text_use_page_file) {
            auto copied = copy_paged_fact(external_no_write_contracts->text_segment(),
                                          external_no_write_contract_page_file_offsets[1U],
                                          "copy_external_no_write_contract_text");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_external_no_write_contract_text_copy");
        }
        if (frontiers_use_page_file) {
            auto copied = copy_paged_fact(frontiers->row_segment(), frontier_page_file_offsets[0U],
                                          "copy_frontier_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_frontier_row_page_copy");
            copied = copy_paged_fact(frontiers->text_segment(), frontier_page_file_offsets[1U],
                                     "copy_frontier_diagnostic_text");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_frontier_text_page_copy");
        }
        if (source_body_function_rows_use_page_file) {
            auto copied = copy_paged_fact(source_body_ranges->function_segment(),
                                          source_body_range_page_file_offsets[0U],
                                          "copy_source_body_function_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_source_body_function_row_page_copy");
        }
        if (source_body_range_rows_use_page_file) {
            auto copied = copy_paged_fact(source_body_ranges->range_segment(),
                                          source_body_range_page_file_offsets[1U],
                                          "copy_source_body_range_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_source_body_range_row_page_copy");
        }
        if (source_body_text_use_page_file) {
            auto copied = copy_paged_fact(source_body_ranges->text_segment(),
                                          source_body_range_page_file_offsets[2U],
                                          "copy_source_body_range_text");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_source_body_text_page_copy");
        }
        if (abstract_region_rows_use_page_file) {
            auto copied = copy_paged_fact(abstract_regions->row_segment(),
                                          abstract_region_page_file_offsets[0U],
                                          "copy_abstract_region_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_abstract_region_row_page_copy");
        }
        if (abstract_region_address_spaces_use_page_file) {
            auto copied = copy_paged_fact(abstract_regions->address_space_segment(),
                                          abstract_region_page_file_offsets[1U],
                                          "copy_abstract_region_address_spaces");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_abstract_region_address_space_page_copy");
        }
        if (abstract_region_text_use_page_file) {
            auto copied = copy_paged_fact(abstract_regions->text_segment(),
                                          abstract_region_page_file_offsets[2U],
                                          "copy_abstract_region_identity_text");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_abstract_region_text_page_copy");
        }
        if (global_storage_rows_use_page_file) {
            auto copied = copy_paged_fact(global_storage_identities->row_segment(),
                                          global_storage_identity_page_file_offsets[0U],
                                          "copy_global_storage_identity_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_global_storage_identity_row_page_copy");
        }
        if (global_storage_string_rows_use_page_file) {
            auto copied = copy_paged_fact(global_storage_identities->string_segment(),
                                          global_storage_identity_page_file_offsets[1U],
                                          "copy_global_storage_string_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_global_storage_string_row_page_copy");
        }
        if (global_storage_access_rows_use_page_file) {
            auto copied = copy_paged_fact(global_storage_identities->access_segment(),
                                          global_storage_identity_page_file_offsets[2U],
                                          "copy_global_storage_access_occurrences");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_global_storage_access_page_copy");
        }
        if (global_storage_text_use_page_file) {
            auto copied = copy_paged_fact(global_storage_identities->text_segment(),
                                          global_storage_identity_page_file_offsets[3U],
                                          "copy_global_storage_identity_text");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_global_storage_identity_text_page_copy");
        }
        if (cfg_edge_identity_rows_use_page_file) {
            auto copied = copy_paged_fact(cfg_edge_identities->row_segment(),
                                          cfg_edge_identity_page_file_offsets[0U],
                                          "copy_cfg_edge_identity_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_cfg_edge_identity_row_page_copy");
        }
        if (cfg_edge_identity_text_use_page_file) {
            auto copied = copy_paged_fact(cfg_edge_identities->text_segment(),
                                          cfg_edge_identity_page_file_offsets[1U],
                                          "copy_cfg_edge_identity_text");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_cfg_edge_identity_text_page_copy");
        }
        if (tag_assignment_rows_use_page_file) {
            auto copied = copy_paged_fact(tag_assignments->row_segment(),
                                          semantic_tag_assignment_page_file_offsets[0U],
                                          "copy_semantic_tag_assignment_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_semantic_tag_assignment_row_page_copy");
        }
        if (tag_name_rows_use_page_file) {
            auto copied = copy_paged_fact(tag_assignments->name_segment(),
                                          semantic_tag_assignment_page_file_offsets[1U],
                                          "copy_semantic_tag_name_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_semantic_tag_name_row_page_copy");
        }
        if (tag_text_use_page_file) {
            auto copied = copy_paged_fact(tag_assignments->text_segment(),
                                          semantic_tag_assignment_page_file_offsets[2U],
                                          "copy_semantic_tag_text");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_semantic_tag_text_page_copy");
        }
        if (observed_layout_shape_rows_use_page_file) {
            auto copied = copy_paged_fact(observed_layout_shapes->row_segment(),
                                          observed_layout_shape_page_file_offsets[0U],
                                          "copy_observed_layout_shape_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_observed_layout_shape_row_page_copy");
        }
        if (observed_layout_shape_fields_use_page_file) {
            auto copied = copy_paged_fact(observed_layout_shapes->field_segment(),
                                          observed_layout_shape_page_file_offsets[1U],
                                          "copy_observed_layout_shape_fields");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_observed_layout_shape_field_page_copy");
        }
        if (observed_layout_shape_objects_use_page_file) {
            auto copied = copy_paged_fact(observed_layout_shapes->object_group_segment(),
                                          observed_layout_shape_page_file_offsets[2U],
                                          "copy_observed_layout_shape_object_groups");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_observed_layout_shape_object_page_copy");
        }
        if (observed_layout_shape_support_fields_use_page_file) {
            auto copied = copy_paged_fact(observed_layout_shapes->support_field_segment(),
                                          observed_layout_shape_page_file_offsets[3U],
                                          "copy_observed_layout_shape_support_fields");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_observed_layout_shape_support_page_copy");
        }
        if (observed_layout_shape_bit_mappings_use_page_file) {
            auto copied = copy_paged_fact(observed_layout_shapes->bit_mapping_segment(),
                                          observed_layout_shape_page_file_offsets[4U],
                                          "copy_observed_layout_shape_bit_mappings");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_observed_layout_shape_bit_mapping_page_copy");
        }
        if (observed_layout_shape_strides_use_page_file) {
            auto copied = copy_paged_fact(observed_layout_shapes->index_stride_segment(),
                                          observed_layout_shape_page_file_offsets[5U],
                                          "copy_observed_layout_shape_index_strides");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_observed_layout_shape_stride_page_copy");
        }
        if (observed_layout_shape_value_kinds_use_page_file) {
            auto copied = copy_paged_fact(observed_layout_shapes->value_kind_segment(),
                                          observed_layout_shape_page_file_offsets[6U],
                                          "copy_observed_layout_shape_value_kinds");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_observed_layout_shape_value_kind_page_copy");
        }
        if (object_group_rows_use_page_file) {
            auto copied = copy_paged_fact(object_groups->row_segment(), object_group_page_file_offsets[0U],
                                          "copy_object_group_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_object_group_row_page_copy");
        }
        if (object_group_roots_use_page_file) {
            auto copied = copy_paged_fact(object_groups->root_segment(), object_group_page_file_offsets[1U],
                                          "copy_object_group_root_memberships");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_object_group_root_membership_copy");
        }
        if (object_group_fields_use_page_file) {
            auto copied = copy_paged_fact(object_groups->field_segment(), object_group_page_file_offsets[2U],
                                          "copy_object_group_field_memberships");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_object_group_field_membership_copy");
        }
        if (object_group_related_use_page_file) {
            auto copied = copy_paged_fact(object_groups->related_group_segment(),
                                          object_group_page_file_offsets[3U],
                                          "copy_object_group_related_memberships");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_object_group_related_membership_copy");
        }
        if (object_group_memory_state_use_page_file) {
            auto copied = copy_paged_fact(object_groups->memory_state_segment(),
                                          object_group_page_file_offsets[4U],
                                          "copy_object_group_memory_state_memberships");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_object_group_memory_state_membership_copy");
        }
        if (object_group_address_spaces_use_page_file) {
            auto copied = copy_paged_fact(object_groups->address_space_segment(),
                                          object_group_page_file_offsets[5U],
                                          "copy_object_group_origin_address_spaces");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_object_group_origin_address_space_copy");
        }
        if (object_group_text_use_page_file) {
            auto copied = copy_paged_fact(object_groups->text_segment(), object_group_page_file_offsets[6U],
                                          "copy_object_group_origin_text");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_object_group_origin_text_copy");
        }
        if (virtual_table_metadata_fact_rows_use_page_file) {
            auto copied = copy_paged_fact(virtual_table_metadata->fact_rows_segment(),
                                          virtual_table_metadata_page_file_offsets[0U],
                                          "copy_virtual_table_metadata_fact_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_virtual_table_metadata_fact_row_copy");
        }
        if (virtual_table_metadata_call_rows_use_page_file) {
            auto copied = copy_paged_fact(virtual_table_metadata->call_occurrences_segment(),
                                          virtual_table_metadata_page_file_offsets[1U],
                                          "copy_virtual_table_metadata_call_support_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_virtual_table_metadata_call_row_copy");
        }
        if (virtual_table_metadata_read_rows_use_page_file) {
            auto copied = copy_paged_fact(virtual_table_metadata->reads_segment(),
                                          virtual_table_metadata_page_file_offsets[2U],
                                          "copy_virtual_table_metadata_read_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_virtual_table_metadata_read_row_copy");
        }
        if (virtual_table_metadata_text_use_page_file) {
            auto copied = copy_paged_fact(virtual_table_metadata->text_segment(),
                                          virtual_table_metadata_page_file_offsets[3U],
                                          "copy_virtual_table_metadata_text");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_virtual_table_metadata_text_copy");
        }
        if (indirect_call_targets_use_page_file) {
            auto copied = copy_paged_fact(indirect_call_targets->row_segment(),
                                          indirect_call_target_page_file_offsets[0U],
                                          "copy_indirect_call_target_rows");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_indirect_call_target_row_page_copy");
            copied = copy_paged_fact(indirect_call_targets->image_read_index_segment(),
                                     indirect_call_target_page_file_offsets[1U],
                                     "copy_indirect_call_image_read_indexes");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_indirect_call_image_read_page_copy");
            copied = copy_paged_fact(indirect_call_targets->value_flow_edge_segment(),
                                     indirect_call_target_page_file_offsets[2U],
                                     "copy_indirect_call_value_flow_proofs");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_indirect_call_proof_page_copy");
            copied = copy_paged_fact(indirect_call_targets->candidate_function_segment(),
                                     indirect_call_target_page_file_offsets[3U],
                                     "copy_indirect_call_candidate_functions");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_indirect_call_candidate_function_page_copy");
            copied = copy_paged_fact(indirect_call_targets->candidate_entry_segment(),
                                     indirect_call_target_page_file_offsets[4U],
                                     "copy_indirect_call_candidate_addresses");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_indirect_call_candidate_address_page_copy");
            copied = copy_paged_fact(indirect_call_targets->address_space_segment(),
                                     indirect_call_target_page_file_offsets[5U],
                                     "copy_indirect_call_address_spaces");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_indirect_call_address_space_page_copy");
            copied = copy_paged_fact(indirect_call_targets->text_segment(),
                                     indirect_call_target_page_file_offsets[6U],
                                     "copy_indirect_call_address_space_text");
            if (!copied)
                return fail(copied.error(), "cancelled_or_failed_indirect_call_address_space_text_page_copy");
        }

        auto sealed = fact_page_file->seal_for_page_reads();
        if (!sealed)
            return fail(sealed.error(), "fact_page_file_seal");
        page_file_copy_span.attribute("class_recovery.query_index_spill.fact_page_file.copied_bytes",
                                      detail::telemetry_count(page_file_copied_bytes));
        page_file_copy_span.attribute("class_recovery.query_index_spill.fact_page_file.explicit_buffer_peak_bytes",
                                      detail::telemetry_count(page_file_copy_peak_buffer_bytes));
        const auto logical_page_payload_bytes = fact_page_file->size_bytes();
        const auto physical_page_payload_bytes = fact_page_file->physical_page_payload_bytes();
        page_file_copy_span.attribute("class_recovery.query_index_spill.fact_page_file.logical_payload_bytes",
                                      detail::telemetry_count(logical_page_payload_bytes));
        page_file_copy_span.attribute("class_recovery.query_index_spill.fact_page_file.physical_payload_bytes",
                                      detail::telemetry_count(physical_page_payload_bytes));
        page_file_copy_span.attribute("class_recovery.query_index_spill.fact_page_file.bytes_saved",
                                      detail::telemetry_count(
                                          logical_page_payload_bytes > physical_page_payload_bytes
                                              ? logical_page_payload_bytes - physical_page_payload_bytes
                                              : 0U));
        page_file_copy_span.attribute("class_recovery.query_index_spill.fact_page_file.compressed_extent_count",
                                      detail::telemetry_count(fact_page_file->compressed_extent_count()));
        page_file_copy_span.attribute("class_recovery.query_index_spill.fact_page_file.raw_extent_count",
                                      detail::telemetry_count(fact_page_file->raw_extent_count()));
        page_file_copy_span.attribute("class_recovery.query_index_spill.fact_page_file.directory_bytes",
                                      detail::telemetry_count(
                                          fact_page_file->compressed_page_directory_bytes()));
        page_file_copy_span.result("complete");
        active_fact_page_copy_span = nullptr;
        const auto page_store = std::static_pointer_cast<const ISemanticRowPageStore>(fact_page_file);
        const auto create_query_posting_view = [&]<typename Table>(
            const Table& table, std::size_t slot,
            std::optional<SemanticPagedRowView<typename Table::value_type>>& destination,
            std::string_view stage) -> Result<void> {
            if (!query_postings_use_page_file || table.empty() || table.is_paged_backed())
                return {};
            using Row = typename Table::value_type;
            auto view = SemanticPagedRowView<Row>::create(page_store, query_posting_page_file_offsets[slot],
                                                          table.size());
            if (!view)
                return std::unexpected(Error::make(view.error().code, std::string{stage} + ": " +
                                                                   view.error().message));
            destination = std::move(*view);
            return {};
        };
        const auto create_query_posting_views = [&]() -> Result<void> {
            Result<void> created;
            std::size_t occurrence_view{};
            created = create_query_posting_view(index.relations_by_occurrence, 0U,
                                                paged_query_occurrence_postings[occurrence_view++],
                                                "relation postings");
            if (!created) return created;
            created = create_query_posting_view(index.call_bindings_by_context, 1U, paged_query_call_bindings,
                                                "call-binding postings");
            if (!created) return created;
            created = create_query_posting_view(index.fields_by_occurrence, 2U,
                                                paged_query_occurrence_postings[occurrence_view++],
                                                "field postings");
            if (!created) return created;
            created = create_query_posting_view(index.fields_by_owner_group, 3U, paged_query_owner_fields,
                                                "owner-field postings");
            if (!created) return created;
            created = create_query_posting_view(index.memory_state_facts_by_occurrence, 4U,
                                                paged_query_occurrence_postings[occurrence_view++],
                                                "memory-state postings");
            if (!created) return created;
            created = create_query_posting_view(index.points_to_facts_by_occurrence, 5U,
                                                paged_query_occurrence_postings[occurrence_view++],
                                                "points-to postings");
            if (!created) return created;
            created = create_query_posting_view(index.escape_facts_by_occurrence, 6U,
                                                paged_query_occurrence_postings[occurrence_view++],
                                                "escape postings");
            if (!created) return created;
            created = create_query_posting_view(index.type_evidence_by_occurrence, 7U,
                                                paged_query_occurrence_postings[occurrence_view++],
                                                "type-evidence postings");
            if (!created) return created;
            created = create_query_posting_view(index.use_observations_by_occurrence, 8U,
                                                paged_query_occurrence_postings[occurrence_view++],
                                                "use-observation postings");
            if (!created) return created;
            created = create_query_posting_view(index.frontiers_by_occurrence, 9U,
                                                paged_query_occurrence_postings[occurrence_view++],
                                                "frontier postings");
            if (!created) return created;
            created = create_query_posting_view(index.object_groups_by_root, 10U,
                                                paged_query_occurrence_postings[occurrence_view++],
                                                "object-group postings");
            if (!created) return created;
            created = create_query_posting_view(index.machine_data_reads_by_occurrence, 11U,
                                                paged_query_occurrence_postings[occurrence_view++],
                                                "machine-data-read postings");
            if (!created) return created;
            created = create_query_posting_view(index.indirect_call_targets_by_occurrence, 12U,
                                                paged_query_occurrence_postings[occurrence_view++],
                                                "indirect-target postings");
            if (!created) return created;
            created = create_query_posting_view(index.virtual_table_metadata_by_occurrence, 13U,
                                                paged_query_occurrence_postings[occurrence_view++],
                                                "virtual-table postings");
            if (!created) return created;
            created = create_query_posting_view(index.stable_node_index_rows, 14U,
                                                paged_query_identity_postings[0U], "stable-node postings");
            if (!created) return created;
            created = create_query_posting_view(index.stable_cfg_edge_index_rows, 15U,
                                                paged_query_identity_postings[1U], "stable-CFG postings");
            if (!created) return created;
            return create_query_posting_view(index.stable_global_storage_index_rows, 16U,
                                             paged_query_identity_postings[2U], "global-storage postings");
        };
        if (auto created = create_query_posting_views(); !created)
            return fail(created.error(), "query_posting_page_view_create");
        if (type_evidence_uses_page_file) {
            auto view = SemanticPagedRowView<SemanticTypeEvidence>::create(
                page_store, type_evidence_page_file_offset, type_evidence.size());
            if (!view)
                return fail(view.error(), "type_evidence_page_view_create");
            paged_type_evidence_view = std::move(*view);
        }
        if (implicit_entry_ports_use_page_file) {
            auto view = SemanticPagedRowView<SemanticImplicitEntryPortFact>::create(
                page_store, implicit_entry_ports_page_file_offset, implicit_entry_ports->size());
            if (!view)
                return fail(view.error(), "implicit_entry_port_page_view_create");
            paged_implicit_entry_ports_view = std::move(*view);
        }
        if (implicit_entry_port_address_spaces_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticImplicitEntryPortAddressSpaceTable::storage_row_type>::create(
                page_store, implicit_entry_port_address_space_page_file_offsets[0U],
                implicit_entry_port_address_spaces->row_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "implicit_entry_port_address_space_row_page_view_create");
            paged_implicit_entry_port_address_space_rows_view = std::move(*rows_view);
            auto text_view = SemanticPagedRowView<char>::create(
                page_store, implicit_entry_port_address_space_page_file_offsets[1U],
                implicit_entry_port_address_spaces->text_segment().size());
            if (!text_view)
                return fail(text_view.error(), "implicit_entry_port_address_space_text_page_view_create");
            paged_implicit_entry_port_address_space_text_view = std::move(*text_view);
        }
        if (function_manifest_rows_use_page_file) {
            auto view = SemanticPagedRowView<SemanticFunctionManifestTable::storage_row_type>::create(
                page_store, function_manifest_page_file_offsets[0U], function_manifests->row_segment().size());
            if (!view)
                return fail(view.error(), "function_manifest_row_page_view_create");
            paged_function_manifest_rows_view = std::move(*view);
        }
        if (function_manifest_text_use_page_file) {
            auto view = SemanticPagedRowView<char>::create(
                page_store, function_manifest_page_file_offsets[1U], function_manifests->text_segment().size());
            if (!view)
                return fail(view.error(), "function_manifest_text_page_view_create");
            paged_function_manifest_text_view = std::move(*view);
        }
        if (program_data_manifest_use_page_file) {
            auto region_rows = SemanticPagedRowView<SemanticProgramDataManifest::RegionRow>::create(
                page_store, program_data_manifest_page_file_offsets[0U],
                program_data_manifest->regions.row_segment().size());
            if (!region_rows)
                return fail(region_rows.error(), "program_data_region_row_page_view_create");
            paged_program_data_region_rows_view = std::move(*region_rows);
            auto region_text = SemanticPagedRowView<char>::create(
                page_store, program_data_manifest_page_file_offsets[1U],
                program_data_manifest->regions.text_segment().size());
            if (!region_text)
                return fail(region_text.error(), "program_data_region_text_page_view_create");
            paged_program_data_region_text_view = std::move(*region_text);
            auto relocation_rows = SemanticPagedRowView<SemanticProgramDataManifest::RelocationRow>::create(
                page_store, program_data_manifest_page_file_offsets[2U],
                program_data_manifest->relocations.row_segment().size());
            if (!relocation_rows)
                return fail(relocation_rows.error(), "program_data_relocation_row_page_view_create");
            paged_program_data_relocation_rows_view = std::move(*relocation_rows);
            auto relocation_text = SemanticPagedRowView<char>::create(
                page_store, program_data_manifest_page_file_offsets[3U],
                program_data_manifest->relocations.text_segment().size());
            if (!relocation_text)
                return fail(relocation_text.error(), "program_data_relocation_text_page_view_create");
            paged_program_data_relocation_text_view = std::move(*relocation_text);
            auto module_rows = SemanticPagedRowView<SemanticProgramDataManifest::ModuleRow>::create(
                page_store, program_data_manifest_page_file_offsets[4U],
                program_data_manifest->modules.row_segment().size());
            if (!module_rows)
                return fail(module_rows.error(), "program_data_module_row_page_view_create");
            paged_program_data_module_rows_view = std::move(*module_rows);
            auto module_text = SemanticPagedRowView<char>::create(
                page_store, program_data_manifest_page_file_offsets[5U],
                program_data_manifest->modules.text_segment().size());
            if (!module_text)
                return fail(module_text.error(), "program_data_module_text_page_view_create");
            paged_program_data_module_text_view = std::move(*module_text);
        }
        if (external_lifetime_contract_rows_use_page_file) {
            auto view = SemanticPagedRowView<SemanticExternalEffectContractRow>::create(
                page_store, external_lifetime_contract_page_file_offsets[0U],
                external_lifetime_contracts->row_segment().size());
            if (!view)
                return fail(view.error(), "external_lifetime_contract_row_page_view_create");
            paged_external_lifetime_contract_rows_view = std::move(*view);
        }
        if (external_lifetime_contract_text_use_page_file) {
            auto view = SemanticPagedRowView<char>::create(
                page_store, external_lifetime_contract_page_file_offsets[1U],
                external_lifetime_contracts->text_segment().size());
            if (!view)
                return fail(view.error(), "external_lifetime_contract_text_page_view_create");
            paged_external_lifetime_contract_text_view = std::move(*view);
        }
        if (external_no_write_contract_rows_use_page_file) {
            auto view = SemanticPagedRowView<SemanticExternalEffectContractRow>::create(
                page_store, external_no_write_contract_page_file_offsets[0U],
                external_no_write_contracts->row_segment().size());
            if (!view)
                return fail(view.error(), "external_no_write_contract_row_page_view_create");
            paged_external_no_write_contract_rows_view = std::move(*view);
        }
        if (external_no_write_contract_text_use_page_file) {
            auto view = SemanticPagedRowView<char>::create(
                page_store, external_no_write_contract_page_file_offsets[1U],
                external_no_write_contracts->text_segment().size());
            if (!view)
                return fail(view.error(), "external_no_write_contract_text_page_view_create");
            paged_external_no_write_contract_text_view = std::move(*view);
        }
        if (use_observations_use_page_file) {
            auto view = SemanticPagedRowView<SemanticUseObservation>::create(
                page_store, use_observations_page_file_offset, use_observations.size());
            if (!view)
                return fail(view.error(), "use_observation_page_view_create");
            paged_use_observations_view = std::move(*view);
        }
        if (pending_dependencies_use_page_file) {
            auto view = SemanticPagedRowView<SemanticPendingDependency>::create(
                page_store, pending_dependencies_page_file_offset, pending_dependencies.size());
            if (!view)
                return fail(view.error(), "pending_dependency_page_view_create");
            paged_pending_dependencies_view = std::move(*view);
        }
        if (points_to_facts_use_page_file) {
            auto view = SemanticPagedRowView<SemanticPointsToFactRow>::create(
                page_store, points_to_facts_page_file_offset, points_to_facts.size());
            if (!view)
                return fail(view.error(), "points_to_fact_page_view_create");
            paged_points_to_facts_view = std::move(*view);
        }
        if (value_relation_indexes_use_page_file) {
            if (points_to_supports_need_backing) {
                auto view = SemanticPagedRowView<std::uint32_t>::create(
                    page_store, value_relation_page_file_offsets[0U], points_to_support_occurrences.size());
                if (!view)
                    return fail(view.error(), "points_to_support_page_view_create");
                paged_points_to_supports_view = std::move(*view);
            }
            if (exact_groups_need_backing) {
                auto view = SemanticPagedRowView<SemanticExactValueGroupRow>::create(
                    page_store, value_relation_page_file_offsets[1U], exact_value_groups.size());
                if (!view)
                    return fail(view.error(), "exact_value_group_page_view_create");
                paged_exact_value_groups_view = std::move(*view);
            }
            if (exact_group_members_need_backing) {
                auto view = SemanticPagedRowView<std::uint32_t>::create(
                    page_store, value_relation_page_file_offsets[2U], exact_value_group_members.size());
                if (!view)
                    return fail(view.error(), "exact_value_group_member_page_view_create");
                paged_exact_value_group_members_view = std::move(*view);
            }
            if (semantic_domains_need_backing) {
                auto view = SemanticPagedRowView<SemanticDomainRow>::create(
                    page_store, value_relation_page_file_offsets[3U], semantic_domains.size());
                if (!view)
                    return fail(view.error(), "semantic_domain_page_view_create");
                paged_semantic_domains_view = std::move(*view);
            }
            if (semantic_domain_members_need_backing) {
                auto view = SemanticPagedRowView<std::uint32_t>::create(
                    page_store, value_relation_page_file_offsets[4U], semantic_domain_members.size());
                if (!view)
                    return fail(view.error(), "semantic_domain_member_page_view_create");
                paged_semantic_domain_members_view = std::move(*view);
            }
            if (semantic_domain_rules_need_backing) {
                auto view = SemanticPagedRowView<SemanticDomainRuleKind>::create(
                    page_store, value_relation_page_file_offsets[5U], semantic_domain_rules.size());
                if (!view)
                    return fail(view.error(), "semantic_domain_rule_page_view_create");
                paged_semantic_domain_rules_view = std::move(*view);
            }
        }
        if (escape_facts_use_page_file) {
            auto view = SemanticPagedRowView<SemanticEscapeFact>::create(
                page_store, escape_facts_page_file_offset, escape_facts.size());
            if (!view)
                return fail(view.error(), "escape_fact_page_view_create");
            paged_escape_facts_view = std::move(*view);
        }
        if (field_observations_use_page_file) {
            auto view = SemanticPagedRowView<SemanticFieldObservationRow>::create(
                page_store, field_observation_page_file_offset, fields->row_segment().size());
            if (!view)
                return fail(view.error(), "field_observation_page_view_create");
            paged_field_observations_view = std::move(*view);
            auto mappings_view = SemanticPagedRowView<SemanticBitRangeMapping>::create(
                page_store, field_bit_mapping_page_file_offset, fields->bit_mapping_segment().size());
            if (!mappings_view)
                return fail(mappings_view.error(), "field_bit_mapping_page_view_create");
            paged_field_bit_mappings_view = std::move(*mappings_view);
            auto terms_view = SemanticPagedRowView<SemanticAddressIndexTerm>::create(
                page_store, field_address_term_page_file_offset, fields->address_term_segment().size());
            if (!terms_view)
                return fail(terms_view.error(), "field_address_term_page_view_create");
            paged_field_address_terms_view = std::move(*terms_view);
            auto text_view = SemanticPagedRowView<char>::create(
                page_store, field_text_page_file_offset, fields->text_segment().size());
            if (!text_view)
                return fail(text_view.error(), "field_text_page_view_create");
            paged_field_text_view = std::move(*text_view);
        }
        if (relation_fact_rows_use_page_file) {
            auto view = SemanticPagedRowView<SemanticRelationFactRow>::create(
                page_store, relation_fact_page_file_offset, relations->row_segment().size());
            if (!view)
                return fail(view.error(), "relation_fact_page_view_create");
            paged_relation_facts_view = std::move(*view);
            auto support_view = SemanticPagedRowView<std::uint32_t>::create(
                page_store, relation_support_page_file_offset, relations->support_segment().size());
            if (!support_view)
                return fail(support_view.error(), "relation_support_page_view_create");
            paged_relation_support_view = std::move(*support_view);
            auto bundles_view = SemanticPagedRowView<SemanticRelationSupportBundleRow>::create(
                page_store, relation_support_bundle_page_file_offset, relations->support_bundle_segment().size());
            if (!bundles_view)
                return fail(bundles_view.error(), "relation_support_bundle_page_view_create");
            paged_relation_support_bundles_view = std::move(*bundles_view);
            auto occurrences_view = SemanticPagedRowView<std::uint32_t>::create(
                page_store, relation_support_bundle_occurrence_page_file_offset,
                relations->support_bundle_occurrence_segment().size());
            if (!occurrences_view)
                return fail(occurrences_view.error(), "relation_support_bundle_occurrence_page_view_create");
            paged_relation_support_bundle_occurrences_view = std::move(*occurrences_view);
            auto text_view = SemanticPagedRowView<char>::create(
                page_store, relation_text_page_file_offset, relations->text_segment().size());
            if (!text_view)
                return fail(text_view.error(), "relation_text_page_view_create");
            paged_relation_text_view = std::move(*text_view);
        }
        if (node_identity_rows_use_page_file) {
            auto view = SemanticPagedRowView<SemanticNodeIndexRow>::create(
                page_store, node_identity_page_file_offset, occurrences->row_segment().size());
            if (!view)
                return fail(view.error(), "node_identity_page_view_create");
            paged_node_identity_view = std::move(*view);
            auto occurrence_view = SemanticPagedRowView<std::uint32_t>::create(
                page_store, occurrence_index_page_file_offset, occurrences->occurrence_index_segment().size());
            if (!occurrence_view)
                return fail(occurrence_view.error(), "occurrence_index_page_view_create");
            paged_occurrence_index_view = std::move(*occurrence_view);
        }
        if (node_identity_text_use_page_file) {
            auto view = SemanticPagedRowView<char>::create(
                page_store, node_identity_text_page_file_offset, occurrences->text_segment().size());
            if (!view)
                return fail(view.error(), "node_identity_text_page_view_create");
            paged_node_identity_text_view = std::move(*view);
        }
        if (memory_state_facts_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticMemoryStateFactRow>::create(
                page_store, memory_state_rows_page_file_offset, memory_state_facts->row_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "memory_state_row_page_view_create");
            paged_memory_state_rows_view = std::move(*rows_view);
            auto payload_view = SemanticPagedRowView<char>::create(
                page_store, memory_state_payload_page_file_offset, memory_state_facts->payload_segment().size());
            if (!payload_view)
                return fail(payload_view.error(), "memory_state_payload_page_view_create");
            paged_memory_state_payload_view = std::move(*payload_view);
        }
        if (context_rows_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticContextFactRow>::create(
                page_store, context_rows_page_file_offset, contexts->row_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "context_row_page_view_create");
            paged_context_rows_view = std::move(*rows_view);
        }
        if (context_payloads_use_page_file) {
            auto predicate_text_view = SemanticPagedRowView<char>::create(
                page_store, context_payload_page_file_offsets[0U], contexts->predicate_text_segment().size());
            if (!predicate_text_view)
                return fail(predicate_text_view.error(), "context_predicate_text_page_view_create");
            paged_context_predicate_text_view = std::move(*predicate_text_view);
            auto alternatives_view = SemanticPagedRowView<std::uint32_t>::create(
                page_store, context_payload_page_file_offsets[1U], contexts->alternative_context_segment().size());
            if (!alternatives_view)
                return fail(alternatives_view.error(), "context_alternative_page_view_create");
            paged_context_alternative_contexts_view = std::move(*alternatives_view);
            auto conjunctions_view = SemanticPagedRowView<std::uint32_t>::create(
                page_store, context_payload_page_file_offsets[2U], contexts->conjunctive_context_segment().size());
            if (!conjunctions_view)
                return fail(conjunctions_view.error(), "context_conjunctive_reference_page_view_create");
            paged_context_conjunctive_contexts_view = std::move(*conjunctions_view);
            auto typed_predicates_view = SemanticPagedRowView<SemanticGuardPredicate>::create(
                page_store, context_payload_page_file_offsets[3U], contexts->typed_predicate_segment().size());
            if (!typed_predicates_view)
                return fail(typed_predicates_view.error(), "context_typed_predicate_page_view_create");
            paged_context_typed_predicates_view = std::move(*typed_predicates_view);
            auto guard_routes_view = SemanticPagedRowView<SemanticGuardAlternativeRow>::create(
                page_store, context_payload_page_file_offsets[4U], contexts->guard_alternative_segment().size());
            if (!guard_routes_view)
                return fail(guard_routes_view.error(), "context_guard_route_page_view_create");
            paged_context_guard_alternatives_view = std::move(*guard_routes_view);
            auto guard_predicates_view = SemanticPagedRowView<SemanticGuardPredicate>::create(
                page_store, context_payload_page_file_offsets[5U], contexts->guard_predicate_segment().size());
            if (!guard_predicates_view)
                return fail(guard_predicates_view.error(), "context_guard_predicate_page_view_create");
            paged_context_guard_predicates_view = std::move(*guard_predicates_view);
        }
        if (machine_data_read_rows_need_backing && machine_data_reads_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticMachineDataReadFactRow>::create(
                page_store, machine_data_read_rows_page_file_offset, machine_data_reads->row_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "machine_data_read_row_page_view_create");
            paged_machine_data_read_rows_view = std::move(*rows_view);
        }
        if (machine_data_read_text_need_backing && machine_data_reads_use_page_file) {
            auto text_view = SemanticPagedRowView<char>::create(
                page_store, machine_data_read_text_page_file_offset, machine_data_reads->text_segment().size());
            if (!text_view)
                return fail(text_view.error(), "machine_data_read_text_page_view_create");
            paged_machine_data_read_text_view = std::move(*text_view);
        }
        if (frontiers_use_page_file) {
            if (!frontiers->row_segment().empty()) {
                auto rows_view = SemanticPagedRowView<SemanticFrontierRow>::create(
                    page_store, frontier_page_file_offsets[0U], frontiers->row_segment().size());
                if (!rows_view)
                    return fail(rows_view.error(), "frontier_row_page_view_create");
                paged_frontier_rows_view = std::move(*rows_view);
            }
            if (!frontiers->text_segment().empty()) {
                auto text_view = SemanticPagedRowView<char>::create(
                    page_store, frontier_page_file_offsets[1U], frontiers->text_segment().size());
                if (!text_view)
                    return fail(text_view.error(), "frontier_text_page_view_create");
                paged_frontier_text_view = std::move(*text_view);
            }
        }
        if (source_body_function_rows_use_page_file) {
            auto rows_view = SemanticPagedRowView<SourceBodyFunctionRow>::create(
                page_store, source_body_range_page_file_offsets[0U], source_body_ranges->function_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "source_body_function_row_page_view_create");
            paged_source_body_function_rows_view = std::move(*rows_view);
        }
        if (source_body_range_rows_use_page_file) {
            auto rows_view = SemanticPagedRowView<SourceBodyRangeRow>::create(
                page_store, source_body_range_page_file_offsets[1U], source_body_ranges->range_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "source_body_range_row_page_view_create");
            paged_source_body_range_rows_view = std::move(*rows_view);
        }
        if (source_body_text_use_page_file) {
            auto text_view = SemanticPagedRowView<char>::create(
                page_store, source_body_range_page_file_offsets[2U], source_body_ranges->text_segment().size());
            if (!text_view)
                return fail(text_view.error(), "source_body_text_page_view_create");
            paged_source_body_text_view = std::move(*text_view);
        }
        if (abstract_region_rows_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticAbstractRegionRow>::create(
                page_store, abstract_region_page_file_offsets[0U], abstract_regions->row_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "abstract_region_row_page_view_create");
            paged_abstract_region_rows_view = std::move(*rows_view);
        }
        if (abstract_region_address_spaces_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticAbstractRegionAddressSpaceRow>::create(
                page_store, abstract_region_page_file_offsets[1U],
                abstract_regions->address_space_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "abstract_region_address_space_page_view_create");
            paged_abstract_region_address_spaces_view = std::move(*rows_view);
        }
        if (abstract_region_text_use_page_file) {
            auto text_view = SemanticPagedRowView<char>::create(
                page_store, abstract_region_page_file_offsets[2U], abstract_regions->text_segment().size());
            if (!text_view)
                return fail(text_view.error(), "abstract_region_text_page_view_create");
            paged_abstract_region_text_view = std::move(*text_view);
        }
        if (global_storage_rows_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticGlobalStorageIdentityRow>::create(
                page_store, global_storage_identity_page_file_offsets[0U],
                global_storage_identities->row_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "global_storage_identity_row_page_view_create");
            paged_global_storage_rows_view = std::move(*rows_view);
        }
        if (global_storage_string_rows_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticGlobalStorageStringRow>::create(
                page_store, global_storage_identity_page_file_offsets[1U],
                global_storage_identities->string_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "global_storage_string_row_page_view_create");
            paged_global_storage_strings_view = std::move(*rows_view);
        }
        if (global_storage_access_rows_use_page_file) {
            auto rows_view = SemanticPagedRowView<std::uint32_t>::create(
                page_store, global_storage_identity_page_file_offsets[2U],
                global_storage_identities->access_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "global_storage_access_page_view_create");
            paged_global_storage_accesses_view = std::move(*rows_view);
        }
        if (global_storage_text_use_page_file) {
            auto text_view = SemanticPagedRowView<char>::create(
                page_store, global_storage_identity_page_file_offsets[3U],
                global_storage_identities->text_segment().size());
            if (!text_view)
                return fail(text_view.error(), "global_storage_identity_text_page_view_create");
            paged_global_storage_text_view = std::move(*text_view);
        }
        if (cfg_edge_identity_rows_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticCfgEdgeIdentityRow>::create(
                page_store, cfg_edge_identity_page_file_offsets[0U], cfg_edge_identities->row_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "cfg_edge_identity_row_page_view_create");
            paged_cfg_edge_identity_rows_view = std::move(*rows_view);
        }
        if (cfg_edge_identity_text_use_page_file) {
            auto text_view = SemanticPagedRowView<char>::create(
                page_store, cfg_edge_identity_page_file_offsets[1U], cfg_edge_identities->text_segment().size());
            if (!text_view)
                return fail(text_view.error(), "cfg_edge_identity_text_page_view_create");
            paged_cfg_edge_identity_text_view = std::move(*text_view);
        }
        if (tag_assignment_rows_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticTagAssignmentRow>::create(
                page_store, semantic_tag_assignment_page_file_offsets[0U], tag_assignments->row_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "semantic_tag_assignment_row_page_view_create");
            paged_tag_assignment_rows_view = std::move(*rows_view);
        }
        if (tag_name_rows_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticTagNameRow>::create(
                page_store, semantic_tag_assignment_page_file_offsets[1U], tag_assignments->name_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "semantic_tag_name_row_page_view_create");
            paged_tag_name_rows_view = std::move(*rows_view);
        }
        if (tag_text_use_page_file) {
            auto text_view = SemanticPagedRowView<char>::create(
                page_store, semantic_tag_assignment_page_file_offsets[2U], tag_assignments->text_segment().size());
            if (!text_view)
                return fail(text_view.error(), "semantic_tag_text_page_view_create");
            paged_tag_text_view = std::move(*text_view);
        }
        if (observed_layout_shape_rows_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticObservedLayoutShapeRow>::create(
                page_store, observed_layout_shape_page_file_offsets[0U],
                observed_layout_shapes->row_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "observed_layout_shape_row_page_view_create");
            paged_observed_layout_shape_rows_view = std::move(*rows_view);
        }
        if (observed_layout_shape_fields_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticObservedLayoutFieldRow>::create(
                page_store, observed_layout_shape_page_file_offsets[1U],
                observed_layout_shapes->field_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "observed_layout_shape_field_page_view_create");
            paged_observed_layout_shape_fields_view = std::move(*rows_view);
        }
        if (observed_layout_shape_objects_use_page_file) {
            auto rows_view = SemanticPagedRowView<std::uint32_t>::create(
                page_store, observed_layout_shape_page_file_offsets[2U],
                observed_layout_shapes->object_group_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "observed_layout_shape_object_page_view_create");
            paged_observed_layout_shape_objects_view = std::move(*rows_view);
        }
        if (observed_layout_shape_support_fields_use_page_file) {
            auto rows_view = SemanticPagedRowView<std::uint32_t>::create(
                page_store, observed_layout_shape_page_file_offsets[3U],
                observed_layout_shapes->support_field_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "observed_layout_shape_support_field_page_view_create");
            paged_observed_layout_shape_support_fields_view = std::move(*rows_view);
        }
        if (observed_layout_shape_bit_mappings_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticBitRangeMapping>::create(
                page_store, observed_layout_shape_page_file_offsets[4U],
                observed_layout_shapes->bit_mapping_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "observed_layout_shape_bit_mapping_page_view_create");
            paged_observed_layout_shape_bit_mappings_view = std::move(*rows_view);
        }
        if (observed_layout_shape_strides_use_page_file) {
            auto rows_view = SemanticPagedRowView<std::int64_t>::create(
                page_store, observed_layout_shape_page_file_offsets[5U],
                observed_layout_shapes->index_stride_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "observed_layout_shape_stride_page_view_create");
            paged_observed_layout_shape_strides_view = std::move(*rows_view);
        }
        if (observed_layout_shape_value_kinds_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticTypeKind>::create(
                page_store, observed_layout_shape_page_file_offsets[6U],
                observed_layout_shapes->value_kind_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "observed_layout_shape_value_kind_page_view_create");
            paged_observed_layout_shape_value_kinds_view = std::move(*rows_view);
        }
        if (object_group_rows_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticObjectGroupRow>::create(
                page_store, object_group_page_file_offsets[0U], object_groups->row_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "object_group_row_page_view_create");
            paged_object_group_rows_view = std::move(*rows_view);
        }
        if (object_group_roots_use_page_file) {
            auto rows_view = SemanticPagedRowView<std::uint32_t>::create(
                page_store, object_group_page_file_offsets[1U], object_groups->root_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "object_group_root_membership_page_view_create");
            paged_object_group_roots_view = std::move(*rows_view);
        }
        if (object_group_fields_use_page_file) {
            auto rows_view = SemanticPagedRowView<std::uint32_t>::create(
                page_store, object_group_page_file_offsets[2U], object_groups->field_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "object_group_field_membership_page_view_create");
            paged_object_group_fields_view = std::move(*rows_view);
        }
        if (object_group_related_use_page_file) {
            auto rows_view = SemanticPagedRowView<std::uint32_t>::create(
                page_store, object_group_page_file_offsets[3U], object_groups->related_group_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "object_group_related_membership_page_view_create");
            paged_object_group_related_groups_view = std::move(*rows_view);
        }
        if (object_group_memory_state_use_page_file) {
            auto rows_view = SemanticPagedRowView<std::uint32_t>::create(
                page_store, object_group_page_file_offsets[4U], object_groups->memory_state_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "object_group_memory_state_membership_page_view_create");
            paged_object_group_memory_state_view = std::move(*rows_view);
        }
        if (object_group_address_spaces_use_page_file) {
            auto rows_view = SemanticPagedRowView<ObjectGroupAddressSpaceRow>::create(
                page_store, object_group_page_file_offsets[5U], object_groups->address_space_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "object_group_origin_address_space_page_view_create");
            paged_object_group_address_spaces_view = std::move(*rows_view);
        }
        if (object_group_text_use_page_file) {
            auto rows_view = SemanticPagedRowView<char>::create(
                page_store, object_group_page_file_offsets[6U], object_groups->text_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "object_group_origin_text_page_view_create");
            paged_object_group_text_view = std::move(*rows_view);
        }
        if (virtual_table_metadata_fact_rows_use_page_file) {
            auto rows_view = SemanticPagedRowView<VirtualTableMetadataFactRow>::create(
                page_store, virtual_table_metadata_page_file_offsets[0U],
                virtual_table_metadata->fact_rows_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "virtual_table_metadata_fact_row_page_view_create");
            paged_virtual_table_metadata_fact_rows_view = std::move(*rows_view);
        }
        if (virtual_table_metadata_call_rows_use_page_file) {
            auto rows_view = SemanticPagedRowView<std::uint32_t>::create(
                page_store, virtual_table_metadata_page_file_offsets[1U],
                virtual_table_metadata->call_occurrences_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "virtual_table_metadata_call_row_page_view_create");
            paged_virtual_table_metadata_call_rows_view = std::move(*rows_view);
        }
        if (virtual_table_metadata_read_rows_use_page_file) {
            auto rows_view = SemanticPagedRowView<VirtualTableMetadataReadRow>::create(
                page_store, virtual_table_metadata_page_file_offsets[2U],
                virtual_table_metadata->reads_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "virtual_table_metadata_read_row_page_view_create");
            paged_virtual_table_metadata_read_rows_view = std::move(*rows_view);
        }
        if (virtual_table_metadata_text_use_page_file) {
            auto text_view = SemanticPagedRowView<char>::create(
                page_store, virtual_table_metadata_page_file_offsets[3U],
                virtual_table_metadata->text_segment().size());
            if (!text_view)
                return fail(text_view.error(), "virtual_table_metadata_text_page_view_create");
            paged_virtual_table_metadata_text_view = std::move(*text_view);
        }
        if (indirect_call_targets_use_page_file) {
            auto rows_view = SemanticPagedRowView<SemanticIndirectCallTargetFactRow>::create(
                page_store, indirect_call_target_page_file_offsets[0U],
                indirect_call_targets->row_segment().size());
            if (!rows_view)
                return fail(rows_view.error(), "indirect_call_target_row_page_view_create");
            paged_indirect_call_target_rows_view = std::move(*rows_view);
            auto image_reads_view = SemanticPagedRowView<std::uint32_t>::create(
                page_store, indirect_call_target_page_file_offsets[1U],
                indirect_call_targets->image_read_index_segment().size());
            if (!image_reads_view)
                return fail(image_reads_view.error(), "indirect_call_image_read_page_view_create");
            paged_indirect_call_image_reads_view = std::move(*image_reads_view);
            auto flow_edges_view = SemanticPagedRowView<SemanticIndirectCallFlowEdge>::create(
                page_store, indirect_call_target_page_file_offsets[2U],
                indirect_call_targets->value_flow_edge_segment().size());
            if (!flow_edges_view)
                return fail(flow_edges_view.error(), "indirect_call_value_flow_page_view_create");
            paged_indirect_call_flow_edges_view = std::move(*flow_edges_view);
            auto functions_view = SemanticPagedRowView<std::uint32_t>::create(
                page_store, indirect_call_target_page_file_offsets[3U],
                indirect_call_targets->candidate_function_segment().size());
            if (!functions_view)
                return fail(functions_view.error(), "indirect_call_candidate_function_page_view_create");
            paged_indirect_call_candidate_functions_view = std::move(*functions_view);
            auto entries_view = SemanticPagedRowView<SemanticIndirectCallAddressRow>::create(
                page_store, indirect_call_target_page_file_offsets[4U],
                indirect_call_targets->candidate_entry_segment().size());
            if (!entries_view)
                return fail(entries_view.error(), "indirect_call_candidate_address_page_view_create");
            paged_indirect_call_candidate_entries_view = std::move(*entries_view);
            auto address_spaces_view = SemanticPagedRowView<SemanticIndirectCallAddressSpaceRow>::create(
                page_store, indirect_call_target_page_file_offsets[5U],
                indirect_call_targets->address_space_segment().size());
            if (!address_spaces_view)
                return fail(address_spaces_view.error(), "indirect_call_address_space_page_view_create");
            paged_indirect_call_address_spaces_view = std::move(*address_spaces_view);
            auto address_space_text_view = SemanticPagedRowView<char>::create(
                page_store, indirect_call_target_page_file_offsets[6U],
                indirect_call_targets->text_segment().size());
            if (!address_space_text_view)
                return fail(address_space_text_view.error(), "indirect_call_address_space_text_page_view_create");
            paged_indirect_call_address_space_text_view = std::move(*address_space_text_view);
        }
    }

    const auto bind_table = [&]<typename Table>(std::size_t slot, Table& table) {
        using Row = typename Table::value_type;
        if (table.empty()) {
            table.release_empty_resident_capacity();
            return;
        }
        if (!file)
            throw std::logic_error{"A nonempty semantic row table has no primary spill mapping"};
        const auto* rows = reinterpret_cast<const Row*>(file->bytes() + table_offsets[slot]);
        table.attach_backing(file, rows, table.size());
    };
    const auto bind_query_posting_table = [&]<typename Table>(
        std::size_t slot, Table& table,
        std::optional<SemanticPagedRowView<typename Table::value_type>>& paged_view) -> Result<void> {
        if (table.empty()) {
            table.release_empty_resident_capacity();
            return {};
        }
        if (table.is_paged_backed())
            return {};
        if (query_postings_use_page_file) {
            if (!paged_view)
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "A query posting page view was not created before attachment"));
            table.attach_paged_backing(std::move(*paged_view));
            return {};
        }
        if (!file)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "A nonempty query posting has no spill backing"));
        bind_table(slot, table);
        return {};
    };
    const auto bind_query_postings = [&]() -> Result<void> {
        Result<void> bound;
        std::size_t occurrence_view{};
        bound = bind_query_posting_table(0U, index.relations_by_occurrence,
                                         paged_query_occurrence_postings[occurrence_view++]);
        if (!bound) return bound;
        bound = bind_query_posting_table(1U, index.call_bindings_by_context, paged_query_call_bindings);
        if (!bound) return bound;
        bound = bind_query_posting_table(2U, index.fields_by_occurrence,
                                         paged_query_occurrence_postings[occurrence_view++]);
        if (!bound) return bound;
        bound = bind_query_posting_table(3U, index.fields_by_owner_group, paged_query_owner_fields);
        if (!bound) return bound;
        bound = bind_query_posting_table(4U, index.memory_state_facts_by_occurrence,
                                         paged_query_occurrence_postings[occurrence_view++]);
        if (!bound) return bound;
        bound = bind_query_posting_table(5U, index.points_to_facts_by_occurrence,
                                         paged_query_occurrence_postings[occurrence_view++]);
        if (!bound) return bound;
        bound = bind_query_posting_table(6U, index.escape_facts_by_occurrence,
                                         paged_query_occurrence_postings[occurrence_view++]);
        if (!bound) return bound;
        bound = bind_query_posting_table(7U, index.type_evidence_by_occurrence,
                                         paged_query_occurrence_postings[occurrence_view++]);
        if (!bound) return bound;
        bound = bind_query_posting_table(8U, index.use_observations_by_occurrence,
                                         paged_query_occurrence_postings[occurrence_view++]);
        if (!bound) return bound;
        bound = bind_query_posting_table(9U, index.frontiers_by_occurrence,
                                         paged_query_occurrence_postings[occurrence_view++]);
        if (!bound) return bound;
        bound = bind_query_posting_table(10U, index.object_groups_by_root,
                                         paged_query_occurrence_postings[occurrence_view++]);
        if (!bound) return bound;
        bound = bind_query_posting_table(11U, index.machine_data_reads_by_occurrence,
                                         paged_query_occurrence_postings[occurrence_view++]);
        if (!bound) return bound;
        bound = bind_query_posting_table(12U, index.indirect_call_targets_by_occurrence,
                                         paged_query_occurrence_postings[occurrence_view++]);
        if (!bound) return bound;
        bound = bind_query_posting_table(13U, index.virtual_table_metadata_by_occurrence,
                                         paged_query_occurrence_postings[occurrence_view++]);
        if (!bound) return bound;
        bound = bind_query_posting_table(14U, index.stable_node_index_rows, paged_query_identity_postings[0U]);
        if (!bound) return bound;
        bound = bind_query_posting_table(15U, index.stable_cfg_edge_index_rows, paged_query_identity_postings[1U]);
        if (!bound) return bound;
        return bind_query_posting_table(16U, index.stable_global_storage_index_rows,
                                        paged_query_identity_postings[2U]);
    };
    if (auto bound = bind_query_postings(); !bound)
        return fail(bound.error(), "query_posting_page_attach");
    if (implicit_entry_ports_need_backing) {
        if (implicit_entry_ports_use_page_file && paged_implicit_entry_ports_view)
            implicit_entry_ports->attach_paged_backing(std::move(*paged_implicit_entry_ports_view));
        else if (implicit_entry_ports && !implicit_entry_ports_use_page_file &&
                 !implicit_entry_ports->is_backed())
            bind_table(92U, *implicit_entry_ports);
        else if (implicit_entry_ports && implicit_entry_ports->empty())
            implicit_entry_ports->release_empty_resident_capacity();
    }
    if (implicit_entry_port_address_spaces_need_backing) {
        auto& address_space_rows = implicit_entry_port_address_spaces->row_segment();
        auto& address_space_text = implicit_entry_port_address_spaces->text_segment();
        if (implicit_entry_port_address_space_rows_use_page_file &&
            paged_implicit_entry_port_address_space_rows_view) {
            address_space_rows.attach_paged_backing(
                std::move(*paged_implicit_entry_port_address_space_rows_view));
        } else if (!implicit_entry_port_address_space_rows_use_page_file &&
                   !address_space_rows.is_backed()) {
            bind_table(101U, address_space_rows);
        } else if (address_space_rows.empty()) {
            address_space_rows.release_empty_resident_capacity();
        }
        if (implicit_entry_port_address_space_text_use_page_file &&
            paged_implicit_entry_port_address_space_text_view) {
            address_space_text.attach_paged_backing(
                std::move(*paged_implicit_entry_port_address_space_text_view));
        } else if (!implicit_entry_port_address_space_text_use_page_file &&
                   !address_space_text.is_backed()) {
            bind_table(102U, address_space_text);
        } else if (address_space_text.empty()) {
            address_space_text.release_empty_resident_capacity();
        }
    }
    if (external_lifetime_contracts_need_backing) {
        auto& rows = external_lifetime_contracts->row_segment();
        auto& text = external_lifetime_contracts->text_segment();
        if (external_lifetime_contract_rows_use_page_file && paged_external_lifetime_contract_rows_view)
            rows.attach_paged_backing(std::move(*paged_external_lifetime_contract_rows_view));
        else if (external_lifetime_contract_rows_use_page_file && !rows.empty())
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "External lifetime-contract row page view is missing"),
                        "external_lifetime_contract_row_page_view_missing");
        else if (!rows.empty() && !rows.is_backed())
            bind_table(103U, rows);
        else if (rows.empty())
            rows.release_empty_resident_capacity();
        if (external_lifetime_contract_text_use_page_file && paged_external_lifetime_contract_text_view)
            text.attach_paged_backing(std::move(*paged_external_lifetime_contract_text_view));
        else if (external_lifetime_contract_text_use_page_file && !text.empty())
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "External lifetime-contract text page view is missing"),
                        "external_lifetime_contract_text_page_view_missing");
        else if (!text.empty() && !text.is_backed())
            bind_table(104U, text);
        else if (text.empty())
            text.release_empty_resident_capacity();
    }
    if (external_no_write_contracts_need_backing) {
        auto& rows = external_no_write_contracts->row_segment();
        auto& text = external_no_write_contracts->text_segment();
        if (external_no_write_contract_rows_use_page_file && paged_external_no_write_contract_rows_view)
            rows.attach_paged_backing(std::move(*paged_external_no_write_contract_rows_view));
        else if (external_no_write_contract_rows_use_page_file && !rows.empty())
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "External no-write contract row page view is missing"),
                        "external_no_write_contract_row_page_view_missing");
        else if (!rows.empty() && !rows.is_backed())
            bind_table(105U, rows);
        else if (rows.empty())
            rows.release_empty_resident_capacity();
        if (external_no_write_contract_text_use_page_file && paged_external_no_write_contract_text_view)
            text.attach_paged_backing(std::move(*paged_external_no_write_contract_text_view));
        else if (external_no_write_contract_text_use_page_file && !text.empty())
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "External no-write contract text page view is missing"),
                        "external_no_write_contract_text_page_view_missing");
        else if (!text.empty() && !text.is_backed())
            bind_table(106U, text);
        else if (text.empty())
            text.release_empty_resident_capacity();
    }
    if (function_manifests_need_backing) {
        if (function_manifests_use_page_file && paged_function_manifest_rows_view &&
            paged_function_manifest_text_view) {
            function_manifests->attach_paged_backing(std::move(*paged_function_manifest_rows_view),
                                                     std::move(*paged_function_manifest_text_view));
        } else if (!function_manifests_use_page_file) {
            if (!function_manifests->row_segment().is_backed())
                bind_table(93U, function_manifests->row_segment());
            if (!function_manifests->text_segment().is_backed())
                bind_table(94U, function_manifests->text_segment());
        } else {
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Function-manifest page views could not be attached consistently"),
                        "function_manifest_page_view_missing");
        }
    }
    if (program_data_manifest_need_backing) {
        if (program_data_manifest_use_page_file && paged_program_data_region_rows_view &&
            paged_program_data_region_text_view && paged_program_data_relocation_rows_view &&
            paged_program_data_relocation_text_view && paged_program_data_module_rows_view &&
            paged_program_data_module_text_view) {
            program_data_manifest->regions.attach_paged_backing(
                std::move(*paged_program_data_region_rows_view), std::move(*paged_program_data_region_text_view));
            program_data_manifest->relocations.attach_paged_backing(
                std::move(*paged_program_data_relocation_rows_view),
                std::move(*paged_program_data_relocation_text_view));
            program_data_manifest->modules.attach_paged_backing(
                std::move(*paged_program_data_module_rows_view), std::move(*paged_program_data_module_text_view));
        } else if (!program_data_manifest_use_page_file) {
            if (!program_data_manifest->regions.row_segment().is_backed())
                bind_table(95U, program_data_manifest->regions.row_segment());
            if (!program_data_manifest->regions.text_segment().is_backed())
                bind_table(96U, program_data_manifest->regions.text_segment());
            if (!program_data_manifest->relocations.row_segment().is_backed())
                bind_table(97U, program_data_manifest->relocations.row_segment());
            if (!program_data_manifest->relocations.text_segment().is_backed())
                bind_table(98U, program_data_manifest->relocations.text_segment());
            if (!program_data_manifest->modules.row_segment().is_backed())
                bind_table(99U, program_data_manifest->modules.row_segment());
            if (!program_data_manifest->modules.text_segment().is_backed())
                bind_table(100U, program_data_manifest->modules.text_segment());
        } else {
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Program data-manifest page views could not be attached consistently"),
                        "program_data_manifest_page_view_missing");
        }
    }
    if (type_evidence_needs_backing) {
        if (type_evidence_uses_page_file && paged_type_evidence_view)
            type_evidence.attach_paged_backing(std::move(*paged_type_evidence_view));
        else if (!type_evidence_uses_page_file)
            bind_table(17U, type_evidence);
        else
            type_evidence.release_empty_resident_capacity();
    }
    if (use_observations_need_backing) {
        if (use_observations_use_page_file && paged_use_observations_view)
            use_observations.attach_paged_backing(std::move(*paged_use_observations_view));
        else if (!use_observations_use_page_file)
            bind_table(18U, use_observations);
        else
            use_observations.release_empty_resident_capacity();
    }
    if (pending_dependencies_need_backing) {
        if (pending_dependencies_use_page_file && paged_pending_dependencies_view)
            pending_dependencies.attach_paged_backing(std::move(*paged_pending_dependencies_view));
        else if (!pending_dependencies_use_page_file)
            bind_table(19U, pending_dependencies);
        else
            pending_dependencies.release_empty_resident_capacity();
    }
    if (escape_facts_need_backing) {
        if (escape_facts_use_page_file && paged_escape_facts_view)
            escape_facts.attach_paged_backing(std::move(*paged_escape_facts_view));
        else if (!escape_facts_use_page_file)
            bind_table(20U, escape_facts);
        else
            escape_facts.release_empty_resident_capacity();
    }
    if (points_to_facts_need_backing) {
        if (points_to_facts_use_page_file && paged_points_to_facts_view)
            points_to_facts.attach_paged_backing(std::move(*paged_points_to_facts_view));
        else if (!points_to_facts_use_page_file)
            bind_table(21U, points_to_facts);
        else
            points_to_facts.release_empty_resident_capacity();
    }
    if (value_relation_indexes_need_backing) {
        const auto attach_or_bind = [&]<typename Table, typename View>(
                                        Table& table, std::size_t slot, bool needs_backing,
                                        std::optional<View>& view) {
            if (!needs_backing)
                return;
            if (value_relation_indexes_use_page_file && view)
                table.attach_paged_backing(std::move(*view));
            else if (!value_relation_indexes_use_page_file)
                bind_table(slot, table);
            else
                table.release_empty_resident_capacity();
        };
        attach_or_bind(points_to_support_occurrences, 22U, points_to_supports_need_backing,
                       paged_points_to_supports_view);
        attach_or_bind(exact_value_groups, 23U, exact_groups_need_backing, paged_exact_value_groups_view);
        attach_or_bind(exact_value_group_members, 24U, exact_group_members_need_backing,
                       paged_exact_value_group_members_view);
        attach_or_bind(semantic_domains, 25U, semantic_domains_need_backing, paged_semantic_domains_view);
        attach_or_bind(semantic_domain_members, 26U, semantic_domain_members_need_backing,
                       paged_semantic_domain_members_view);
        attach_or_bind(semantic_domain_rules, 27U, semantic_domain_rules_need_backing,
                       paged_semantic_domain_rules_view);
    }
    if (field_facts_need_backing) {
        if (field_observations_use_page_file && paged_field_observations_view &&
            paged_field_bit_mappings_view && paged_field_address_terms_view && paged_field_text_view) {
            fields->row_segment().attach_paged_backing(std::move(*paged_field_observations_view));
            fields->bit_mapping_segment().attach_paged_backing(std::move(*paged_field_bit_mappings_view));
            fields->address_term_segment().attach_paged_backing(std::move(*paged_field_address_terms_view));
            fields->text_segment().attach_paged_backing(std::move(*paged_field_text_view));
        } else if (!field_observations_use_page_file) {
            bind_table(28U, fields->row_segment());
            bind_table(29U, fields->bit_mapping_segment());
            bind_table(30U, fields->address_term_segment());
            bind_table(31U, fields->text_segment());
        } else {
            fields->row_segment().release_empty_resident_capacity();
            fields->bit_mapping_segment().release_empty_resident_capacity();
            fields->address_term_segment().release_empty_resident_capacity();
            fields->text_segment().release_empty_resident_capacity();
        }
    }
    if (relation_facts_need_backing) {
        if (relation_fact_rows_use_page_file && paged_relation_facts_view && paged_relation_support_view &&
            paged_relation_support_bundles_view && paged_relation_support_bundle_occurrences_view &&
            paged_relation_text_view) {
            relations->row_segment().attach_paged_backing(std::move(*paged_relation_facts_view));
            relations->support_segment().attach_paged_backing(std::move(*paged_relation_support_view));
            relations->support_bundle_segment().attach_paged_backing(
                std::move(*paged_relation_support_bundles_view));
            relations->support_bundle_occurrence_segment().attach_paged_backing(
                std::move(*paged_relation_support_bundle_occurrences_view));
            relations->text_segment().attach_paged_backing(std::move(*paged_relation_text_view));
        } else if (!relation_fact_rows_use_page_file) {
            bind_table(32U, relations->row_segment());
            bind_table(33U, relations->support_segment());
            bind_table(34U, relations->support_bundle_segment());
            bind_table(35U, relations->support_bundle_occurrence_segment());
            bind_table(36U, relations->text_segment());
        } else {
            relations->row_segment().release_empty_resident_capacity();
            relations->support_segment().release_empty_resident_capacity();
            relations->support_bundle_segment().release_empty_resident_capacity();
            relations->support_bundle_occurrence_segment().release_empty_resident_capacity();
            relations->text_segment().release_empty_resident_capacity();
        }
    }
    if (memory_state_facts_need_backing) {
        if (memory_state_facts_use_page_file && paged_memory_state_rows_view &&
            paged_memory_state_payload_view) {
            memory_state_facts->row_segment().attach_paged_backing(std::move(*paged_memory_state_rows_view));
            memory_state_facts->payload_segment().attach_paged_backing(
                std::move(*paged_memory_state_payload_view));
        } else if (!memory_state_facts_use_page_file) {
            bind_table(37U, memory_state_facts->row_segment());
            bind_table(38U, memory_state_facts->payload_segment());
        } else {
            memory_state_facts->row_segment().release_empty_resident_capacity();
            memory_state_facts->payload_segment().release_empty_resident_capacity();
        }
    }
    if (contexts_need_backing) {
        if (context_rows_use_page_file && paged_context_rows_view)
            contexts->row_segment().attach_paged_backing(std::move(*paged_context_rows_view));
        else if (!context_rows_use_page_file)
            bind_table(39U, contexts->row_segment());
        else
            contexts->row_segment().release_empty_resident_capacity();
        if (context_payloads_use_page_file && paged_context_predicate_text_view &&
            paged_context_alternative_contexts_view && paged_context_conjunctive_contexts_view &&
            paged_context_typed_predicates_view &&
            paged_context_guard_alternatives_view && paged_context_guard_predicates_view) {
            contexts->predicate_text_segment().attach_paged_backing(std::move(*paged_context_predicate_text_view));
            contexts->alternative_context_segment().attach_paged_backing(
                std::move(*paged_context_alternative_contexts_view));
            contexts->conjunctive_context_segment().attach_paged_backing(
                std::move(*paged_context_conjunctive_contexts_view));
            contexts->typed_predicate_segment().attach_paged_backing(std::move(*paged_context_typed_predicates_view));
            contexts->guard_alternative_segment().attach_paged_backing(
                std::move(*paged_context_guard_alternatives_view));
            contexts->guard_predicate_segment().attach_paged_backing(
                std::move(*paged_context_guard_predicates_view));
        } else if (!context_payloads_use_page_file) {
            bind_table(40U, contexts->predicate_text_segment());
            bind_table(41U, contexts->alternative_context_segment());
            bind_table(107U, contexts->conjunctive_context_segment());
            bind_table(42U, contexts->typed_predicate_segment());
            bind_table(43U, contexts->guard_alternative_segment());
            bind_table(44U, contexts->guard_predicate_segment());
        } else {
            contexts->predicate_text_segment().release_empty_resident_capacity();
            contexts->alternative_context_segment().release_empty_resident_capacity();
            contexts->conjunctive_context_segment().release_empty_resident_capacity();
            contexts->typed_predicate_segment().release_empty_resident_capacity();
            contexts->guard_alternative_segment().release_empty_resident_capacity();
            contexts->guard_predicate_segment().release_empty_resident_capacity();
        }
    }
    if (occurrences_need_backing) {
        if (node_identity_text_use_page_file && paged_node_identity_text_view)
            occurrences->text_segment().attach_paged_backing(std::move(*paged_node_identity_text_view));
        else
            bind_table(46U, occurrences->text_segment());
        if (node_identity_rows_use_page_file && paged_node_identity_view && paged_occurrence_index_view) {
            occurrences->row_segment().attach_paged_backing(std::move(*paged_node_identity_view));
            occurrences->occurrence_index_segment().attach_paged_backing(std::move(*paged_occurrence_index_view));
        } else {
            bind_table(45U, occurrences->row_segment());
            bind_table(47U, occurrences->occurrence_index_segment());
        }
    }
    if (machine_data_reads_need_backing) {
        if (machine_data_read_rows_need_backing && machine_data_reads_use_page_file &&
            paged_machine_data_read_rows_view)
            machine_data_reads->row_segment().attach_paged_backing(std::move(*paged_machine_data_read_rows_view));
        else if (machine_data_read_rows_need_backing && !machine_data_reads_use_page_file)
            bind_table(48U, machine_data_reads->row_segment());
        if (machine_data_read_text_need_backing && machine_data_reads_use_page_file &&
            paged_machine_data_read_text_view)
            machine_data_reads->text_segment().attach_paged_backing(std::move(*paged_machine_data_read_text_view));
        else if (machine_data_read_text_need_backing && !machine_data_reads_use_page_file)
            bind_table(49U, machine_data_reads->text_segment());
    }
    if (frontiers_need_backing) {
        if (frontiers_use_page_file) {
            if (paged_frontier_rows_view)
                frontiers->row_segment().attach_paged_backing(std::move(*paged_frontier_rows_view));
            else
                frontiers->row_segment().release_empty_resident_capacity();
            if (paged_frontier_text_view)
                frontiers->text_segment().attach_paged_backing(std::move(*paged_frontier_text_view));
            else
                frontiers->text_segment().release_empty_resident_capacity();
        } else {
            bind_table(50U, frontiers->row_segment());
            bind_table(51U, frontiers->text_segment());
        }
    }
    if (indirect_call_targets_need_backing) {
        if (indirect_call_targets_use_page_file && paged_indirect_call_target_rows_view &&
            paged_indirect_call_image_reads_view && paged_indirect_call_flow_edges_view &&
            paged_indirect_call_candidate_functions_view && paged_indirect_call_candidate_entries_view &&
            paged_indirect_call_address_spaces_view && paged_indirect_call_address_space_text_view) {
            indirect_call_targets->row_segment().attach_paged_backing(
                std::move(*paged_indirect_call_target_rows_view));
            indirect_call_targets->image_read_index_segment().attach_paged_backing(
                std::move(*paged_indirect_call_image_reads_view));
            indirect_call_targets->value_flow_edge_segment().attach_paged_backing(
                std::move(*paged_indirect_call_flow_edges_view));
            indirect_call_targets->candidate_function_segment().attach_paged_backing(
                std::move(*paged_indirect_call_candidate_functions_view));
            indirect_call_targets->candidate_entry_segment().attach_paged_backing(
                std::move(*paged_indirect_call_candidate_entries_view));
            indirect_call_targets->address_space_segment().attach_paged_backing(
                std::move(*paged_indirect_call_address_spaces_view));
            indirect_call_targets->text_segment().attach_paged_backing(
                std::move(*paged_indirect_call_address_space_text_view));
        } else if (!indirect_call_targets_use_page_file) {
            bind_table(52U, indirect_call_targets->row_segment());
            bind_table(53U, indirect_call_targets->image_read_index_segment());
            bind_table(54U, indirect_call_targets->value_flow_edge_segment());
            bind_table(55U, indirect_call_targets->candidate_function_segment());
            bind_table(56U, indirect_call_targets->candidate_entry_segment());
            bind_table(57U, indirect_call_targets->address_space_segment());
        } else {
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Indirect-call target page views could not be attached"),
                        "indirect_call_target_page_view_missing");
        }
        if (!indirect_call_targets_use_page_file)
            bind_table(58U, indirect_call_targets->text_segment());
    }
    if (abstract_regions_need_backing) {
        if (abstract_region_rows_use_page_file && paged_abstract_region_rows_view)
            abstract_regions->row_segment().attach_paged_backing(std::move(*paged_abstract_region_rows_view));
        else if (!abstract_region_rows_use_page_file) {
            if (!abstract_regions->row_segment().is_backed())
                bind_table(59U, abstract_regions->row_segment());
        } else
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Abstract-region row page view could not be attached"),
                        "abstract_region_row_page_view_missing");
        if (abstract_region_address_spaces_use_page_file && paged_abstract_region_address_spaces_view)
            abstract_regions->address_space_segment().attach_paged_backing(
                std::move(*paged_abstract_region_address_spaces_view));
        else if (!abstract_region_address_spaces_use_page_file) {
            if (!abstract_regions->address_space_segment().is_backed())
                bind_table(60U, abstract_regions->address_space_segment());
        } else
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Abstract-region address-space page view could not be attached"),
                        "abstract_region_address_space_page_view_missing");
        if (abstract_region_text_use_page_file && paged_abstract_region_text_view)
            abstract_regions->text_segment().attach_paged_backing(std::move(*paged_abstract_region_text_view));
        else if (!abstract_region_text_use_page_file) {
            if (!abstract_regions->text_segment().is_backed())
                bind_table(61U, abstract_regions->text_segment());
        } else
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Abstract-region identity text page view could not be attached"),
                        "abstract_region_text_page_view_missing");
    }
    if (global_storage_needs_backing) {
        if (global_storage_rows_use_page_file && paged_global_storage_rows_view)
            global_storage_identities->row_segment().attach_paged_backing(
                std::move(*paged_global_storage_rows_view));
        else if (!global_storage_rows_use_page_file) {
            if (!global_storage_identities->row_segment().is_backed())
                bind_table(62U, global_storage_identities->row_segment());
        } else
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Global-storage identity row page view could not be attached"),
                        "global_storage_identity_row_page_view_missing");
        if (global_storage_string_rows_use_page_file && paged_global_storage_strings_view)
            global_storage_identities->string_segment().attach_paged_backing(
                std::move(*paged_global_storage_strings_view));
        else if (!global_storage_string_rows_use_page_file) {
            if (!global_storage_identities->string_segment().is_backed())
                bind_table(63U, global_storage_identities->string_segment());
        } else
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Global-storage string row page view could not be attached"),
                        "global_storage_string_row_page_view_missing");
        if (global_storage_text_use_page_file && paged_global_storage_text_view)
            global_storage_identities->text_segment().attach_paged_backing(
                std::move(*paged_global_storage_text_view));
        else if (!global_storage_text_use_page_file) {
            if (!global_storage_identities->text_segment().is_backed())
                bind_table(64U, global_storage_identities->text_segment());
        } else
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Global-storage identity text page view could not be attached"),
                        "global_storage_identity_text_page_view_missing");
        if (global_storage_access_rows_use_page_file && paged_global_storage_accesses_view)
            global_storage_identities->access_segment().attach_paged_backing(
                std::move(*paged_global_storage_accesses_view));
        else if (!global_storage_access_rows_use_page_file) {
            if (!global_storage_identities->access_segment().is_backed())
                bind_table(65U, global_storage_identities->access_segment());
        } else
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Global-storage access page view could not be attached"),
                        "global_storage_access_page_view_missing");
    }
    if (cfg_edge_identities_need_backing) {
        if (cfg_edge_identity_rows_use_page_file && paged_cfg_edge_identity_rows_view)
            cfg_edge_identities->row_segment().attach_paged_backing(std::move(*paged_cfg_edge_identity_rows_view));
        else if (!cfg_edge_identity_rows_use_page_file) {
            if (!cfg_edge_identities->row_segment().is_backed())
                bind_table(66U, cfg_edge_identities->row_segment());
        } else
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "CFG edge identity row page view could not be attached"),
                        "cfg_edge_identity_row_page_view_missing");
        if (cfg_edge_identity_text_use_page_file && paged_cfg_edge_identity_text_view)
            cfg_edge_identities->text_segment().attach_paged_backing(
                std::move(*paged_cfg_edge_identity_text_view));
        else if (!cfg_edge_identity_text_use_page_file) {
            if (!cfg_edge_identities->text_segment().is_backed())
                bind_table(67U, cfg_edge_identities->text_segment());
        } else
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "CFG edge identity text page view could not be attached"),
                        "cfg_edge_identity_text_page_view_missing");
    }
    if (tag_assignments_need_backing) {
        if (tag_assignment_rows_use_page_file && paged_tag_assignment_rows_view)
            tag_assignments->row_segment().attach_paged_backing(std::move(*paged_tag_assignment_rows_view));
        else if (!tag_assignment_rows_use_page_file) {
            if (!tag_assignments->row_segment().is_backed())
                bind_table(68U, tag_assignments->row_segment());
        } else
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Semantic tag assignment row page view could not be attached"),
                        "semantic_tag_assignment_row_page_view_missing");
        if (tag_name_rows_use_page_file && paged_tag_name_rows_view)
            tag_assignments->name_segment().attach_paged_backing(std::move(*paged_tag_name_rows_view));
        else if (!tag_name_rows_use_page_file) {
            if (!tag_assignments->name_segment().is_backed())
                bind_table(69U, tag_assignments->name_segment());
        } else
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Semantic tag-name row page view could not be attached"),
                        "semantic_tag_name_row_page_view_missing");
        if (tag_text_use_page_file && paged_tag_text_view)
            tag_assignments->text_segment().attach_paged_backing(std::move(*paged_tag_text_view));
        else if (!tag_text_use_page_file) {
            if (!tag_assignments->text_segment().is_backed())
                bind_table(70U, tag_assignments->text_segment());
        } else
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Semantic tag text page view could not be attached"),
                        "semantic_tag_text_page_view_missing");
    }
    if (observed_layout_shapes_need_backing) {
        if (observed_layout_shape_rows_use_page_file && paged_observed_layout_shape_rows_view)
            observed_layout_shapes->row_segment().attach_paged_backing(
                std::move(*paged_observed_layout_shape_rows_view));
        else if (!observed_layout_shape_rows_use_page_file &&
                 !observed_layout_shapes->row_segment().is_backed())
            bind_table(71U, observed_layout_shapes->row_segment());
        else if (observed_layout_shape_rows_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Observed-layout shape row page view could not be attached"),
                        "observed_layout_shape_row_page_view_missing");
        if (observed_layout_shape_fields_use_page_file && paged_observed_layout_shape_fields_view)
            observed_layout_shapes->field_segment().attach_paged_backing(
                std::move(*paged_observed_layout_shape_fields_view));
        else if (!observed_layout_shape_fields_use_page_file &&
                 !observed_layout_shapes->field_segment().is_backed())
            bind_table(72U, observed_layout_shapes->field_segment());
        else if (observed_layout_shape_fields_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Observed-layout field page view could not be attached"),
                        "observed_layout_shape_field_page_view_missing");
        if (observed_layout_shape_objects_use_page_file && paged_observed_layout_shape_objects_view)
            observed_layout_shapes->object_group_segment().attach_paged_backing(
                std::move(*paged_observed_layout_shape_objects_view));
        else if (!observed_layout_shape_objects_use_page_file &&
                 !observed_layout_shapes->object_group_segment().is_backed())
            bind_table(73U, observed_layout_shapes->object_group_segment());
        else if (observed_layout_shape_objects_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Observed-layout object-membership page view could not be attached"),
                        "observed_layout_shape_object_page_view_missing");
        if (observed_layout_shape_support_fields_use_page_file && paged_observed_layout_shape_support_fields_view)
            observed_layout_shapes->support_field_segment().attach_paged_backing(
                std::move(*paged_observed_layout_shape_support_fields_view));
        else if (!observed_layout_shape_support_fields_use_page_file &&
                 !observed_layout_shapes->support_field_segment().is_backed())
            bind_table(74U, observed_layout_shapes->support_field_segment());
        else if (observed_layout_shape_support_fields_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Observed-layout support-field page view could not be attached"),
                        "observed_layout_shape_support_field_page_view_missing");
        if (observed_layout_shape_bit_mappings_use_page_file && paged_observed_layout_shape_bit_mappings_view)
            observed_layout_shapes->bit_mapping_segment().attach_paged_backing(
                std::move(*paged_observed_layout_shape_bit_mappings_view));
        else if (!observed_layout_shape_bit_mappings_use_page_file &&
                 !observed_layout_shapes->bit_mapping_segment().is_backed())
            bind_table(75U, observed_layout_shapes->bit_mapping_segment());
        else if (observed_layout_shape_bit_mappings_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Observed-layout bit-mapping page view could not be attached"),
                        "observed_layout_shape_bit_mapping_page_view_missing");
        if (observed_layout_shape_strides_use_page_file && paged_observed_layout_shape_strides_view)
            observed_layout_shapes->index_stride_segment().attach_paged_backing(
                std::move(*paged_observed_layout_shape_strides_view));
        else if (!observed_layout_shape_strides_use_page_file &&
                 !observed_layout_shapes->index_stride_segment().is_backed())
            bind_table(76U, observed_layout_shapes->index_stride_segment());
        else if (observed_layout_shape_strides_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Observed-layout index-stride page view could not be attached"),
                        "observed_layout_shape_stride_page_view_missing");
        if (observed_layout_shape_value_kinds_use_page_file && paged_observed_layout_shape_value_kinds_view)
            observed_layout_shapes->value_kind_segment().attach_paged_backing(
                std::move(*paged_observed_layout_shape_value_kinds_view));
        else if (!observed_layout_shape_value_kinds_use_page_file &&
                 !observed_layout_shapes->value_kind_segment().is_backed())
            bind_table(77U, observed_layout_shapes->value_kind_segment());
        else if (observed_layout_shape_value_kinds_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Observed-layout value-kind page view could not be attached"),
                        "observed_layout_shape_value_kind_page_view_missing");
    }
    if (object_groups_need_backing) {
        if (object_group_rows_use_page_file && paged_object_group_rows_view)
            object_groups->row_segment().attach_paged_backing(std::move(*paged_object_group_rows_view));
        else if (!object_group_rows_use_page_file && !object_groups->row_segment().is_backed())
            bind_table(78U, object_groups->row_segment());
        else if (object_group_rows_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Object-group row page view could not be attached"),
                        "object_group_row_page_view_missing");
        if (object_group_roots_use_page_file && paged_object_group_roots_view)
            object_groups->root_segment().attach_paged_backing(std::move(*paged_object_group_roots_view));
        else if (!object_group_roots_use_page_file && !object_groups->root_segment().is_backed())
            bind_table(79U, object_groups->root_segment());
        else if (object_group_roots_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Object-group root-membership page view could not be attached"),
                        "object_group_root_membership_page_view_missing");
        if (object_group_fields_use_page_file && paged_object_group_fields_view)
            object_groups->field_segment().attach_paged_backing(std::move(*paged_object_group_fields_view));
        else if (!object_group_fields_use_page_file && !object_groups->field_segment().is_backed())
            bind_table(80U, object_groups->field_segment());
        else if (object_group_fields_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Object-group field-membership page view could not be attached"),
                        "object_group_field_membership_page_view_missing");
        if (object_group_related_use_page_file && paged_object_group_related_groups_view)
            object_groups->related_group_segment().attach_paged_backing(
                std::move(*paged_object_group_related_groups_view));
        else if (!object_group_related_use_page_file && !object_groups->related_group_segment().is_backed())
            bind_table(81U, object_groups->related_group_segment());
        else if (object_group_related_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Object-group related-membership page view could not be attached"),
                        "object_group_related_membership_page_view_missing");
        if (object_group_memory_state_use_page_file && paged_object_group_memory_state_view)
            object_groups->memory_state_segment().attach_paged_backing(
                std::move(*paged_object_group_memory_state_view));
        else if (!object_group_memory_state_use_page_file && !object_groups->memory_state_segment().is_backed())
            bind_table(82U, object_groups->memory_state_segment());
        else if (object_group_memory_state_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Object-group memory-state membership page view could not be attached"),
                        "object_group_memory_state_membership_page_view_missing");
        if (object_group_address_spaces_use_page_file && paged_object_group_address_spaces_view)
            object_groups->address_space_segment().attach_paged_backing(
                std::move(*paged_object_group_address_spaces_view));
        else if (!object_group_address_spaces_use_page_file &&
                 !object_groups->address_space_segment().is_backed())
            bind_table(83U, object_groups->address_space_segment());
        else if (object_group_address_spaces_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Object-group origin address-space page view could not be attached"),
                        "object_group_origin_address_space_page_view_missing");
        if (object_group_text_use_page_file && paged_object_group_text_view)
            object_groups->text_segment().attach_paged_backing(std::move(*paged_object_group_text_view));
        else if (!object_group_text_use_page_file && !object_groups->text_segment().is_backed())
            bind_table(84U, object_groups->text_segment());
        else if (object_group_text_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Object-group origin text page view could not be attached"),
                        "object_group_origin_text_page_view_missing");
    }
    if (source_body_ranges_need_backing) {
        if (source_body_function_rows_use_page_file && paged_source_body_function_rows_view)
            source_body_ranges->function_segment().attach_paged_backing(
                std::move(*paged_source_body_function_rows_view));
        else if (source_body_function_rows_need_backing && !source_body_function_rows_use_page_file)
            bind_table(85U, source_body_ranges->function_segment());
        if (source_body_range_rows_use_page_file && paged_source_body_range_rows_view)
            source_body_ranges->range_segment().attach_paged_backing(
                std::move(*paged_source_body_range_rows_view));
        else if (source_body_range_rows_need_backing && !source_body_range_rows_use_page_file)
            bind_table(86U, source_body_ranges->range_segment());
        if (source_body_text_use_page_file && paged_source_body_text_view)
            source_body_ranges->text_segment().attach_paged_backing(std::move(*paged_source_body_text_view));
        else if (source_body_text_need_backing && !source_body_text_use_page_file)
            bind_table(87U, source_body_ranges->text_segment());
    }
    if (virtual_table_metadata_needs_backing) {
        if (virtual_table_metadata_fact_rows_use_page_file && paged_virtual_table_metadata_fact_rows_view)
            virtual_table_metadata->fact_rows_segment().attach_paged_backing(
                std::move(*paged_virtual_table_metadata_fact_rows_view));
        else if (!virtual_table_metadata_fact_rows_use_page_file &&
                 !virtual_table_metadata->fact_rows_segment().is_backed())
            bind_table(88U, virtual_table_metadata->fact_rows_segment());
        else if (virtual_table_metadata_fact_rows_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Virtual-table metadata fact-row page view could not be attached"),
                        "virtual_table_metadata_fact_row_page_view_missing");
        if (virtual_table_metadata_call_rows_use_page_file && paged_virtual_table_metadata_call_rows_view)
            virtual_table_metadata->call_occurrences_segment().attach_paged_backing(
                std::move(*paged_virtual_table_metadata_call_rows_view));
        else if (!virtual_table_metadata_call_rows_use_page_file &&
                 !virtual_table_metadata->call_occurrences_segment().is_backed())
            bind_table(89U, virtual_table_metadata->call_occurrences_segment());
        else if (virtual_table_metadata_call_rows_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Virtual-table metadata call-support page view could not be attached"),
                        "virtual_table_metadata_call_row_page_view_missing");
        if (virtual_table_metadata_read_rows_use_page_file && paged_virtual_table_metadata_read_rows_view)
            virtual_table_metadata->reads_segment().attach_paged_backing(
                std::move(*paged_virtual_table_metadata_read_rows_view));
        else if (!virtual_table_metadata_read_rows_use_page_file &&
                 !virtual_table_metadata->reads_segment().is_backed())
            bind_table(90U, virtual_table_metadata->reads_segment());
        else if (virtual_table_metadata_read_rows_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Virtual-table metadata image-read page view could not be attached"),
                        "virtual_table_metadata_read_row_page_view_missing");
        if (virtual_table_metadata_text_use_page_file && paged_virtual_table_metadata_text_view)
            virtual_table_metadata->text_segment().attach_paged_backing(
                std::move(*paged_virtual_table_metadata_text_view));
        else if (!virtual_table_metadata_text_use_page_file &&
                 !virtual_table_metadata->text_segment().is_backed())
            bind_table(91U, virtual_table_metadata->text_segment());
        else if (virtual_table_metadata_text_use_page_file)
            return fail(Error::make(DiagnosticCode::resource_unavailable,
                                    "Virtual-table metadata text page view could not be attached"),
                        "virtual_table_metadata_text_page_view_missing");
    }

    span.attribute("class_recovery.query_index_spill.spilled", true);
    span.attribute("class_recovery.query_index_spill.backing", "temporary_file_mapping_os_paged");
    span.attribute("class_recovery.query_index_spill.authoritative_virtual_table_metadata_backed_after",
                   virtual_table_metadata && virtual_table_metadata->is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_virtual_table_metadata_backed_bytes",
                   detail::telemetry_count(virtual_table_metadata ? virtual_table_metadata->backed_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_occurrence_backed_bytes",
                   detail::telemetry_count(occurrences ? occurrences->backed_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_machine_data_read_backed_bytes",
                   detail::telemetry_count(machine_data_reads ? machine_data_reads->backed_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_frontier_backed_bytes",
                   detail::telemetry_count(frontiers ? frontiers->backed_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_global_storage_backed_bytes",
                   detail::telemetry_count(global_storage_identities ? global_storage_identities->backed_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.primary_mapped_bytes",
                   detail::telemetry_count(file ? file->size_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.page_backed_type_evidence",
                   type_evidence.is_paged_backed());
    span.attribute("class_recovery.query_index_spill.page_backed_type_evidence_bytes",
                   detail::telemetry_count(type_evidence_page_row_bytes));
    span.attribute("class_recovery.query_index_spill.page_backed_use_observations",
                   use_observations.is_paged_backed());
    span.attribute("class_recovery.query_index_spill.page_backed_use_observations_bytes",
                   detail::telemetry_count(use_observations_page_row_bytes));
    span.attribute("class_recovery.query_index_spill.page_backed_fact_file_bytes",
                   detail::telemetry_count(page_backed_fact_file_bytes));
    const bool external_lifetime_contracts_page_backed = external_lifetime_contracts &&
        !external_lifetime_contracts->empty() &&
        external_lifetime_contracts->row_segment().is_paged_backed() &&
        external_lifetime_contracts->text_segment().is_paged_backed();
    const bool external_no_write_contracts_page_backed = external_no_write_contracts &&
        !external_no_write_contracts->empty() &&
        external_no_write_contracts->row_segment().is_paged_backed() &&
        external_no_write_contracts->text_segment().is_paged_backed();
    const auto external_lifetime_contract_backed_bytes = external_lifetime_contracts
        ? external_lifetime_contracts->row_segment().backed_bytes() +
              external_lifetime_contracts->text_segment().backed_bytes()
        : 0U;
    const auto external_no_write_contract_backed_bytes = external_no_write_contracts
        ? external_no_write_contracts->row_segment().backed_bytes() +
              external_no_write_contracts->text_segment().backed_bytes()
        : 0U;
    span.attribute("class_recovery.query_index_spill.page_backed_external_lifetime_contracts",
                   external_lifetime_contracts_page_backed);
    span.attribute("class_recovery.query_index_spill.page_backed_external_lifetime_contract_bytes",
                   detail::telemetry_count(external_lifetime_contracts_page_backed
                                               ? external_lifetime_contract_backed_bytes : 0U));
    span.attribute("class_recovery.query_index_spill.page_backed_external_no_write_contracts",
                   external_no_write_contracts_page_backed);
    span.attribute("class_recovery.query_index_spill.page_backed_external_no_write_contract_bytes",
                   detail::telemetry_count(external_no_write_contracts_page_backed
                                               ? external_no_write_contract_backed_bytes : 0U));
    span.attribute("class_recovery.query_index_spill.page_backed_function_manifests",
                   function_manifests && function_manifests->is_paged_backed() &&
                       !function_manifests->empty());
    span.attribute("class_recovery.query_index_spill.page_backed_function_manifest_bytes",
                   detail::telemetry_count(function_manifests ? function_manifests->backed_bytes() : 0U));
    const bool program_data_manifest_page_backed = program_data_manifest &&
        program_data_manifest->regions.is_paged_backed() && program_data_manifest->relocations.is_paged_backed() &&
        program_data_manifest->modules.is_paged_backed();
    span.attribute("class_recovery.query_index_spill.page_backed_program_data_manifest",
                   program_data_manifest_page_backed);
    span.attribute("class_recovery.query_index_spill.page_backed_pending_dependencies",
                   pending_dependencies.is_paged_backed());
    span.attribute("class_recovery.query_index_spill.page_backed_pending_dependencies_bytes",
                   detail::telemetry_count(pending_dependencies_page_row_bytes));
    span.attribute("class_recovery.query_index_spill.page_backed_points_to_facts",
                   points_to_facts.is_paged_backed());
    span.attribute("class_recovery.query_index_spill.page_backed_points_to_facts_bytes",
                   detail::telemetry_count(points_to_facts_page_row_bytes));
    const bool value_relation_indexes_page_backed =
        (points_to_support_occurrences.empty() || points_to_support_occurrences.is_paged_backed()) &&
        (exact_value_groups.empty() || exact_value_groups.is_paged_backed()) &&
        (exact_value_group_members.empty() || exact_value_group_members.is_paged_backed()) &&
        (semantic_domains.empty() || semantic_domains.is_paged_backed()) &&
        (semantic_domain_members.empty() || semantic_domain_members.is_paged_backed()) &&
        (semantic_domain_rules.empty() || semantic_domain_rules.is_paged_backed());
    const auto value_relation_index_page_backed_bytes = value_relation_indexes_page_backed
        ? points_to_support_occurrences.backed_bytes() + exact_value_groups.backed_bytes() +
              exact_value_group_members.backed_bytes() + semantic_domains.backed_bytes() +
              semantic_domain_members.backed_bytes() + semantic_domain_rules.backed_bytes()
        : 0U;
    span.attribute("class_recovery.query_index_spill.page_backed_value_relation_indexes",
                   value_relation_indexes_page_backed);
    span.attribute("class_recovery.query_index_spill.page_backed_value_relation_index_bytes",
                   detail::telemetry_count(value_relation_index_page_backed_bytes));
    span.attribute("class_recovery.query_index_spill.page_backed_escape_facts",
                   escape_facts.is_paged_backed());
    span.attribute("class_recovery.query_index_spill.page_backed_escape_facts_bytes",
                   detail::telemetry_count(escape_facts_page_row_bytes));
    const bool field_observations_page_backed = fields && fields->is_paged_backed();
    span.attribute("class_recovery.query_index_spill.page_backed_field_observations",
                   field_observations_page_backed);
    span.attribute("class_recovery.query_index_spill.page_backed_field_observation_bytes",
                   detail::telemetry_count(field_observations_page_backed ? field_observation_page_row_bytes : 0U));
    span.attribute("class_recovery.query_index_spill.page_backed_field_numeric_payload_bytes",
                   detail::telemetry_count(field_observations_page_backed ? field_observation_numeric_page_bytes : 0U));
    const bool relation_facts_page_backed = relations && relations->is_paged_backed();
    span.attribute("class_recovery.query_index_spill.page_backed_relation_facts", relation_facts_page_backed);
    span.attribute("class_recovery.query_index_spill.page_backed_relation_fact_bytes",
                   detail::telemetry_count(relation_facts_page_backed ? relation_fact_page_row_bytes : 0U));
    span.attribute("class_recovery.query_index_spill.page_backed_relation_proof_payload_bytes",
                   detail::telemetry_count(relation_facts_page_backed ? relation_proof_page_bytes : 0U));
    span.attribute("class_recovery.query_index_spill.page_backed_node_identities",
                   occurrences && occurrences->is_paged_backed());
    span.attribute("class_recovery.query_index_spill.page_backed_node_identity_bytes",
                   detail::telemetry_count(node_identity_page_bytes));
    span.attribute("class_recovery.query_index_spill.page_backed_memory_state_facts",
                   memory_state_facts && memory_state_facts->row_segment().is_paged_backed() &&
                       memory_state_facts->payload_segment().is_paged_backed());
    span.attribute("class_recovery.query_index_spill.page_backed_memory_state_fact_bytes",
                   detail::telemetry_count(memory_state_facts ? memory_state_facts->backed_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.page_backed_context_rows",
                   contexts && contexts->row_segment().is_paged_backed());
    span.attribute("class_recovery.query_index_spill.page_backed_context_row_bytes",
                   detail::telemetry_count(contexts ? contexts->row_segment().backed_bytes() : 0U));
    const bool context_payloads_page_backed = contexts &&
        (contexts->predicate_text_segment().empty() || contexts->predicate_text_segment().is_paged_backed()) &&
        (contexts->alternative_context_segment().empty() ||
         contexts->alternative_context_segment().is_paged_backed()) &&
        (contexts->conjunctive_context_segment().empty() ||
         contexts->conjunctive_context_segment().is_paged_backed()) &&
        (contexts->typed_predicate_segment().empty() || contexts->typed_predicate_segment().is_paged_backed()) &&
        (contexts->guard_alternative_segment().empty() ||
         contexts->guard_alternative_segment().is_paged_backed()) &&
        (contexts->guard_predicate_segment().empty() || contexts->guard_predicate_segment().is_paged_backed());
    const auto context_payload_page_bytes = context_payloads_page_backed
        ? contexts->predicate_text_segment().backed_bytes() +
          contexts->alternative_context_segment().backed_bytes() +
          contexts->conjunctive_context_segment().backed_bytes() +
          contexts->typed_predicate_segment().backed_bytes() +
          contexts->guard_alternative_segment().backed_bytes() +
          contexts->guard_predicate_segment().backed_bytes()
        : 0U;
    span.attribute("class_recovery.query_index_spill.page_backed_context_payloads",
                   context_payloads_page_backed);
    span.attribute("class_recovery.query_index_spill.page_backed_context_payload_bytes",
                   detail::telemetry_count(context_payload_page_bytes));
    span.attribute("class_recovery.query_index_spill.page_backed_machine_data_read_rows",
                   machine_data_reads && machine_data_reads->row_segment().is_paged_backed());
    span.attribute("class_recovery.query_index_spill.page_backed_machine_data_read_row_bytes",
                   detail::telemetry_count(machine_data_reads &&
                                                   machine_data_reads->row_segment().is_paged_backed()
                                               ? machine_data_reads->row_segment().backed_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.page_backed_machine_data_read_text",
                   machine_data_reads && machine_data_reads->text_segment().is_paged_backed());
    span.attribute("class_recovery.query_index_spill.page_backed_machine_data_read_text_bytes",
                   detail::telemetry_count(machine_data_reads &&
                                                   machine_data_reads->text_segment().is_paged_backed()
                                               ? machine_data_reads->text_segment().backed_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.page_backed_frontiers",
                   frontiers && frontiers->is_paged_backed());
    span.attribute("class_recovery.query_index_spill.page_backed_frontier_bytes",
                   detail::telemetry_count(frontiers && frontiers->is_paged_backed()
                       ? frontiers->backed_bytes() : 0U));
    const bool source_body_range_rows_page_backed = source_body_ranges &&
        (source_body_ranges->function_segment().empty() || source_body_ranges->function_segment().is_paged_backed()) &&
        (source_body_ranges->range_segment().empty() || source_body_ranges->range_segment().is_paged_backed()) &&
        (!source_body_ranges->function_segment().empty() || !source_body_ranges->range_segment().empty());
    const auto source_body_range_page_row_bytes = source_body_range_rows_page_backed
        ? source_body_ranges->function_segment().backed_bytes() + source_body_ranges->range_segment().backed_bytes()
        : 0U;
    const bool source_body_range_text_page_backed = source_body_ranges &&
        !source_body_ranges->text_segment().empty() && source_body_ranges->text_segment().is_paged_backed();
    const auto source_body_range_text_page_bytes = source_body_range_text_page_backed
        ? source_body_ranges->text_segment().backed_bytes() : 0U;
    span.attribute("class_recovery.query_index_spill.page_backed_source_body_range_rows",
                   source_body_range_rows_page_backed);
    span.attribute("class_recovery.query_index_spill.page_backed_source_body_range_row_bytes",
                   detail::telemetry_count(source_body_range_page_row_bytes));
    const bool abstract_region_rows_page_backed = abstract_regions &&
        (abstract_regions->row_segment().empty() || abstract_regions->row_segment().is_paged_backed()) &&
        (abstract_regions->address_space_segment().empty() ||
         abstract_regions->address_space_segment().is_paged_backed()) &&
        (abstract_regions->text_segment().empty() || abstract_regions->text_segment().is_paged_backed()) &&
        (!abstract_regions->row_segment().empty() || !abstract_regions->address_space_segment().empty() ||
         !abstract_regions->text_segment().empty());
    const auto abstract_region_page_row_bytes = abstract_region_rows_page_backed
        ? abstract_regions->row_segment().backed_bytes() + abstract_regions->address_space_segment().backed_bytes()
        : 0U;
    const bool abstract_region_text_page_backed = abstract_regions &&
        !abstract_regions->text_segment().empty() && abstract_regions->text_segment().is_paged_backed();
    const auto abstract_region_text_page_bytes = abstract_region_text_page_backed
        ? abstract_regions->text_segment().backed_bytes() : 0U;
    const bool cfg_edge_identity_rows_page_backed = cfg_edge_identities &&
        (cfg_edge_identities->row_segment().empty() || cfg_edge_identities->row_segment().is_paged_backed()) &&
        (cfg_edge_identities->text_segment().empty() || cfg_edge_identities->text_segment().is_paged_backed()) &&
        (!cfg_edge_identities->row_segment().empty() || !cfg_edge_identities->text_segment().empty());
    const auto cfg_edge_identity_page_row_bytes = cfg_edge_identity_rows_page_backed
        ? cfg_edge_identities->row_segment().backed_bytes() : 0U;
    const bool cfg_edge_identity_text_page_backed = cfg_edge_identities &&
        !cfg_edge_identities->text_segment().empty() && cfg_edge_identities->text_segment().is_paged_backed();
    const auto cfg_edge_identity_text_page_bytes = cfg_edge_identity_text_page_backed
        ? cfg_edge_identities->text_segment().backed_bytes() : 0U;
    const bool semantic_tag_rows_page_backed = tag_assignments &&
        (tag_assignments->row_segment().empty() || tag_assignments->row_segment().is_paged_backed()) &&
        (tag_assignments->name_segment().empty() || tag_assignments->name_segment().is_paged_backed()) &&
        (!tag_assignments->row_segment().empty() || !tag_assignments->name_segment().empty());
    const auto semantic_tag_page_row_bytes = semantic_tag_rows_page_backed
        ? tag_assignments->row_segment().backed_bytes() + tag_assignments->name_segment().backed_bytes()
        : 0U;
    const bool semantic_tag_text_page_backed = tag_assignments &&
        !tag_assignments->text_segment().empty() && tag_assignments->text_segment().is_paged_backed();
    const auto semantic_tag_text_page_bytes = semantic_tag_text_page_backed
        ? tag_assignments->text_segment().backed_bytes() : 0U;
    const bool semantic_tag_family_page_backed = tag_assignments &&
        (tag_assignments->row_segment().empty() || tag_assignments->row_segment().is_paged_backed()) &&
        (tag_assignments->name_segment().empty() || tag_assignments->name_segment().is_paged_backed()) &&
        (tag_assignments->text_segment().empty() || tag_assignments->text_segment().is_paged_backed()) &&
        (!tag_assignments->row_segment().empty() || !tag_assignments->name_segment().empty() ||
         !tag_assignments->text_segment().empty());
    const bool global_storage_rows_page_backed = global_storage_identities &&
        (global_storage_identities->row_segment().empty() ||
         global_storage_identities->row_segment().is_paged_backed()) &&
        (global_storage_identities->string_segment().empty() ||
         global_storage_identities->string_segment().is_paged_backed()) &&
        (global_storage_identities->access_segment().empty() ||
         global_storage_identities->access_segment().is_paged_backed()) &&
        (global_storage_identities->text_segment().empty() ||
         global_storage_identities->text_segment().is_paged_backed()) &&
        (!global_storage_identities->row_segment().empty() ||
         !global_storage_identities->string_segment().empty() ||
         !global_storage_identities->access_segment().empty() ||
         !global_storage_identities->text_segment().empty());
    const auto global_storage_page_row_bytes = global_storage_rows_page_backed
        ? global_storage_identities->row_segment().backed_bytes() +
              global_storage_identities->string_segment().backed_bytes() +
              global_storage_identities->access_segment().backed_bytes()
        : 0U;
    const bool global_storage_text_page_backed = global_storage_identities &&
        !global_storage_identities->text_segment().empty() &&
        global_storage_identities->text_segment().is_paged_backed();
    const auto global_storage_text_page_bytes = global_storage_text_page_backed
        ? global_storage_identities->text_segment().backed_bytes() : 0U;
    const bool observed_layout_shape_rows_page_backed = observed_layout_shapes &&
        !observed_layout_shapes->row_segment().empty() &&
        observed_layout_shapes->row_segment().is_paged_backed();
    const auto observed_layout_shape_page_row_bytes = observed_layout_shape_rows_page_backed
        ? observed_layout_shapes->row_segment().backed_bytes() : 0U;
    const bool observed_layout_shape_payloads_page_backed = observed_layout_shapes &&
        (observed_layout_shapes->field_segment().empty() ||
         observed_layout_shapes->field_segment().is_paged_backed()) &&
        (observed_layout_shapes->object_group_segment().empty() ||
         observed_layout_shapes->object_group_segment().is_paged_backed()) &&
        (observed_layout_shapes->support_field_segment().empty() ||
         observed_layout_shapes->support_field_segment().is_paged_backed()) &&
        (observed_layout_shapes->bit_mapping_segment().empty() ||
         observed_layout_shapes->bit_mapping_segment().is_paged_backed()) &&
        (observed_layout_shapes->index_stride_segment().empty() ||
         observed_layout_shapes->index_stride_segment().is_paged_backed()) &&
        (observed_layout_shapes->value_kind_segment().empty() ||
         observed_layout_shapes->value_kind_segment().is_paged_backed()) &&
        (!observed_layout_shapes->field_segment().empty() ||
         !observed_layout_shapes->object_group_segment().empty() ||
         !observed_layout_shapes->support_field_segment().empty() ||
         !observed_layout_shapes->bit_mapping_segment().empty() ||
         !observed_layout_shapes->index_stride_segment().empty() ||
         !observed_layout_shapes->value_kind_segment().empty());
    const auto observed_layout_shape_payload_page_bytes = observed_layout_shape_payloads_page_backed
        ? observed_layout_shapes->field_segment().backed_bytes() +
              observed_layout_shapes->object_group_segment().backed_bytes() +
              observed_layout_shapes->support_field_segment().backed_bytes() +
              observed_layout_shapes->bit_mapping_segment().backed_bytes() +
              observed_layout_shapes->index_stride_segment().backed_bytes() +
              observed_layout_shapes->value_kind_segment().backed_bytes()
        : 0U;
    const bool object_group_rows_page_backed = object_groups &&
        (object_groups->row_segment().empty() || object_groups->row_segment().is_paged_backed()) &&
        (object_groups->root_segment().empty() || object_groups->root_segment().is_paged_backed()) &&
        (object_groups->field_segment().empty() || object_groups->field_segment().is_paged_backed()) &&
        (object_groups->related_group_segment().empty() || object_groups->related_group_segment().is_paged_backed()) &&
        (object_groups->memory_state_segment().empty() ||
         object_groups->memory_state_segment().is_paged_backed()) &&
        (!object_groups->row_segment().empty() || !object_groups->root_segment().empty() ||
         !object_groups->field_segment().empty() || !object_groups->related_group_segment().empty() ||
         !object_groups->memory_state_segment().empty());
    const bool object_group_memberships_page_backed = object_groups &&
        (object_groups->root_segment().empty() || object_groups->root_segment().is_paged_backed()) &&
        (object_groups->field_segment().empty() || object_groups->field_segment().is_paged_backed()) &&
        (object_groups->related_group_segment().empty() || object_groups->related_group_segment().is_paged_backed()) &&
        (object_groups->memory_state_segment().empty() ||
         object_groups->memory_state_segment().is_paged_backed()) &&
        (!object_groups->root_segment().empty() || !object_groups->field_segment().empty() ||
         !object_groups->related_group_segment().empty() || !object_groups->memory_state_segment().empty());
    const auto object_group_page_row_bytes = object_groups && object_groups->row_segment().is_paged_backed()
        ? object_groups->row_segment().backed_bytes() : 0U;
    const std::uint64_t object_group_page_membership_bytes = object_groups
        ? static_cast<std::uint64_t>(object_groups->root_segment().is_paged_backed()
              ? object_groups->root_segment().backed_bytes() : 0U) +
              static_cast<std::uint64_t>(object_groups->field_segment().is_paged_backed()
                  ? object_groups->field_segment().backed_bytes() : 0U) +
              static_cast<std::uint64_t>(object_groups->related_group_segment().is_paged_backed()
                  ? object_groups->related_group_segment().backed_bytes() : 0U) +
              static_cast<std::uint64_t>(object_groups->memory_state_segment().is_paged_backed()
                  ? object_groups->memory_state_segment().backed_bytes() : 0U)
        : 0U;
    const bool object_group_origin_text_page_backed = object_groups &&
        (object_groups->address_space_segment().empty() ||
         object_groups->address_space_segment().is_paged_backed()) &&
        (object_groups->text_segment().empty() || object_groups->text_segment().is_paged_backed()) &&
        (!object_groups->address_space_segment().empty() || !object_groups->text_segment().empty());
    const std::uint64_t object_group_origin_text_page_bytes = object_groups
        ? static_cast<std::uint64_t>(object_groups->address_space_segment().is_paged_backed()
              ? object_groups->address_space_segment().backed_bytes() : 0U) +
              static_cast<std::uint64_t>(object_groups->text_segment().is_paged_backed()
                  ? object_groups->text_segment().backed_bytes() : 0U)
        : 0U;
    const bool virtual_table_metadata_rows_page_backed = virtual_table_metadata &&
        (virtual_table_metadata->fact_rows_segment().empty() ||
         virtual_table_metadata->fact_rows_segment().is_paged_backed()) &&
        (virtual_table_metadata->call_occurrences_segment().empty() ||
         virtual_table_metadata->call_occurrences_segment().is_paged_backed()) &&
        (virtual_table_metadata->reads_segment().empty() || virtual_table_metadata->reads_segment().is_paged_backed()) &&
        (!virtual_table_metadata->fact_rows_segment().empty() ||
         !virtual_table_metadata->call_occurrences_segment().empty() ||
         !virtual_table_metadata->reads_segment().empty());
    const auto virtual_table_metadata_page_row_bytes = virtual_table_metadata_rows_page_backed
        ? virtual_table_metadata->fact_rows_segment().backed_bytes() +
              virtual_table_metadata->call_occurrences_segment().backed_bytes() +
              virtual_table_metadata->reads_segment().backed_bytes()
        : 0U;
    const bool virtual_table_metadata_text_page_backed = virtual_table_metadata &&
        !virtual_table_metadata->text_segment().empty() &&
        virtual_table_metadata->text_segment().is_paged_backed();
    const auto virtual_table_metadata_text_page_bytes = virtual_table_metadata_text_page_backed
        ? virtual_table_metadata->text_segment().backed_bytes() : 0U;
    std::string page_backed_additional_fact_families;
    const auto append_page_backed_family = [&](std::string_view family, bool enabled) {
        if (!enabled)
            return;
        if (!page_backed_additional_fact_families.empty())
            page_backed_additional_fact_families.push_back(',');
        page_backed_additional_fact_families.append(family);
    };
    append_page_backed_family("abstract_regions", abstract_region_rows_page_backed);
    append_page_backed_family("global_storage_identities", global_storage_rows_page_backed);
    append_page_backed_family("cfg_edge_identities", cfg_edge_identity_rows_page_backed);
    append_page_backed_family("semantic_tags", semantic_tag_family_page_backed);
    append_page_backed_family("observed_layout_shape_rows", observed_layout_shape_rows_page_backed);
    append_page_backed_family("observed_layout_shape_payloads", observed_layout_shape_payloads_page_backed);
    append_page_backed_family("object_group_rows", object_group_rows_page_backed);
    append_page_backed_family("object_group_memberships", object_group_memberships_page_backed);
    append_page_backed_family("object_group_origin_text", object_group_origin_text_page_backed);
    append_page_backed_family("virtual_table_metadata_rows", virtual_table_metadata_rows_page_backed);
    append_page_backed_family("virtual_table_metadata_text", virtual_table_metadata_text_page_backed);
    const bool function_manifests_page_backed = function_manifests && !function_manifests->empty() &&
        function_manifests->is_paged_backed();
    append_page_backed_family("function_manifests", function_manifests_page_backed);
    append_page_backed_family("program_data_manifest", program_data_manifest_page_backed &&
        program_data_manifest && (!program_data_manifest->regions.empty() || !program_data_manifest->relocations.empty() ||
                                  !program_data_manifest->modules.empty()));
    const bool implicit_entry_ports_page_backed =
        (!implicit_entry_ports || implicit_entry_ports->empty() || implicit_entry_ports->is_paged_backed()) &&
        (!implicit_entry_port_address_spaces || implicit_entry_port_address_spaces->empty() ||
         implicit_entry_port_address_spaces->is_paged_backed());
    const bool has_implicit_entry_port_facts = (implicit_entry_ports && !implicit_entry_ports->empty()) ||
        (implicit_entry_port_address_spaces && !implicit_entry_port_address_spaces->empty());
    append_page_backed_family("implicit_entry_ports", implicit_entry_ports_page_backed &&
        has_implicit_entry_port_facts);
    append_page_backed_family("external_lifetime_contracts", external_lifetime_contracts_page_backed);
    append_page_backed_family("external_no_write_contracts", external_no_write_contracts_page_backed);
    span.attribute("class_recovery.query_index_spill.page_backed_implicit_entry_ports",
                   implicit_entry_ports_page_backed && has_implicit_entry_port_facts);
    const std::uint64_t implicit_entry_port_backed_bytes =
        (implicit_entry_ports ? implicit_entry_ports->backed_bytes() : 0U) +
        (implicit_entry_port_address_spaces ? implicit_entry_port_address_spaces->backed_bytes() : 0U);
    span.attribute("class_recovery.query_index_spill.page_backed_implicit_entry_port_bytes",
                   detail::telemetry_count(implicit_entry_ports_page_backed
                                               ? implicit_entry_port_backed_bytes : 0U));
    span.attribute("class_recovery.query_index_spill.page_backed_additional_fact_families",
                   page_backed_additional_fact_families);
    const bool query_postings_page_backed =
        (index.relations_by_occurrence.empty() || index.relations_by_occurrence.is_paged_backed()) &&
        (index.call_bindings_by_context.empty() || index.call_bindings_by_context.is_paged_backed()) &&
        (index.fields_by_occurrence.empty() || index.fields_by_occurrence.is_paged_backed()) &&
        (index.fields_by_owner_group.empty() || index.fields_by_owner_group.is_paged_backed()) &&
        (index.memory_state_facts_by_occurrence.empty() || index.memory_state_facts_by_occurrence.is_paged_backed()) &&
        (index.points_to_facts_by_occurrence.empty() || index.points_to_facts_by_occurrence.is_paged_backed()) &&
        (index.escape_facts_by_occurrence.empty() || index.escape_facts_by_occurrence.is_paged_backed()) &&
        (index.type_evidence_by_occurrence.empty() || index.type_evidence_by_occurrence.is_paged_backed()) &&
        (index.use_observations_by_occurrence.empty() || index.use_observations_by_occurrence.is_paged_backed()) &&
        (index.frontiers_by_occurrence.empty() || index.frontiers_by_occurrence.is_paged_backed()) &&
        (index.object_groups_by_root.empty() || index.object_groups_by_root.is_paged_backed()) &&
        (index.machine_data_reads_by_occurrence.empty() || index.machine_data_reads_by_occurrence.is_paged_backed()) &&
        (index.indirect_call_targets_by_occurrence.empty() || index.indirect_call_targets_by_occurrence.is_paged_backed()) &&
        (index.virtual_table_metadata_by_occurrence.empty() ||
         index.virtual_table_metadata_by_occurrence.is_paged_backed()) &&
        (index.stable_node_index_rows.empty() || index.stable_node_index_rows.is_paged_backed()) &&
        (index.stable_cfg_edge_index_rows.empty() || index.stable_cfg_edge_index_rows.is_paged_backed()) &&
        (index.stable_global_storage_index_rows.empty() || index.stable_global_storage_index_rows.is_paged_backed());
    const bool any_query_postings =
        !index.relations_by_occurrence.empty() || !index.call_bindings_by_context.empty() ||
        !index.fields_by_occurrence.empty() || !index.fields_by_owner_group.empty() ||
        !index.memory_state_facts_by_occurrence.empty() || !index.points_to_facts_by_occurrence.empty() ||
        !index.escape_facts_by_occurrence.empty() || !index.type_evidence_by_occurrence.empty() ||
        !index.use_observations_by_occurrence.empty() || !index.frontiers_by_occurrence.empty() ||
        !index.object_groups_by_root.empty() || !index.machine_data_reads_by_occurrence.empty() ||
        !index.indirect_call_targets_by_occurrence.empty() || !index.virtual_table_metadata_by_occurrence.empty() ||
        !index.stable_node_index_rows.empty() || !index.stable_cfg_edge_index_rows.empty() ||
        !index.stable_global_storage_index_rows.empty();
    const std::uint64_t query_posting_page_bytes =
        static_cast<std::uint64_t>(index.relations_by_occurrence.is_paged_backed()
                                       ? index.relations_by_occurrence.backed_bytes() : 0U) +
        static_cast<std::uint64_t>(index.call_bindings_by_context.is_paged_backed()
                                       ? index.call_bindings_by_context.backed_bytes() : 0U) +
        static_cast<std::uint64_t>(index.fields_by_occurrence.is_paged_backed()
                                       ? index.fields_by_occurrence.backed_bytes() : 0U) +
        static_cast<std::uint64_t>(index.fields_by_owner_group.is_paged_backed()
                                       ? index.fields_by_owner_group.backed_bytes() : 0U) +
        static_cast<std::uint64_t>(index.memory_state_facts_by_occurrence.is_paged_backed()
                                       ? index.memory_state_facts_by_occurrence.backed_bytes() : 0U) +
        static_cast<std::uint64_t>(index.points_to_facts_by_occurrence.is_paged_backed()
                                       ? index.points_to_facts_by_occurrence.backed_bytes() : 0U) +
        static_cast<std::uint64_t>(index.escape_facts_by_occurrence.is_paged_backed()
                                       ? index.escape_facts_by_occurrence.backed_bytes() : 0U) +
        static_cast<std::uint64_t>(index.type_evidence_by_occurrence.is_paged_backed()
                                       ? index.type_evidence_by_occurrence.backed_bytes() : 0U) +
        static_cast<std::uint64_t>(index.use_observations_by_occurrence.is_paged_backed()
                                       ? index.use_observations_by_occurrence.backed_bytes() : 0U) +
        static_cast<std::uint64_t>(index.frontiers_by_occurrence.is_paged_backed()
                                       ? index.frontiers_by_occurrence.backed_bytes() : 0U) +
        static_cast<std::uint64_t>(index.object_groups_by_root.is_paged_backed()
                                       ? index.object_groups_by_root.backed_bytes() : 0U) +
        static_cast<std::uint64_t>(index.machine_data_reads_by_occurrence.is_paged_backed()
                                       ? index.machine_data_reads_by_occurrence.backed_bytes() : 0U) +
        static_cast<std::uint64_t>(index.indirect_call_targets_by_occurrence.is_paged_backed()
                                       ? index.indirect_call_targets_by_occurrence.backed_bytes() : 0U) +
        static_cast<std::uint64_t>(index.virtual_table_metadata_by_occurrence.is_paged_backed()
                                       ? index.virtual_table_metadata_by_occurrence.backed_bytes() : 0U) +
        static_cast<std::uint64_t>(index.stable_node_index_rows.is_paged_backed()
                                       ? index.stable_node_index_rows.backed_bytes() : 0U) +
        static_cast<std::uint64_t>(index.stable_cfg_edge_index_rows.is_paged_backed()
                                       ? index.stable_cfg_edge_index_rows.backed_bytes() : 0U) +
        static_cast<std::uint64_t>(index.stable_global_storage_index_rows.is_paged_backed()
                                       ? index.stable_global_storage_index_rows.backed_bytes() : 0U);
    span.attribute("class_recovery.query_index_spill.page_backed_query_postings",
                   any_query_postings && query_postings_page_backed);
    const bool indirect_call_targets_page_backed = indirect_call_targets &&
        indirect_call_targets->row_segment().is_paged_backed() &&
        (indirect_call_targets->image_read_index_segment().empty() ||
         indirect_call_targets->image_read_index_segment().is_paged_backed()) &&
        (indirect_call_targets->value_flow_edge_segment().empty() ||
         indirect_call_targets->value_flow_edge_segment().is_paged_backed()) &&
        (indirect_call_targets->candidate_function_segment().empty() ||
         indirect_call_targets->candidate_function_segment().is_paged_backed()) &&
        (indirect_call_targets->candidate_entry_segment().empty() ||
         indirect_call_targets->candidate_entry_segment().is_paged_backed()) &&
        (indirect_call_targets->address_space_segment().empty() ||
         indirect_call_targets->address_space_segment().is_paged_backed()) &&
        (indirect_call_targets->text_segment().empty() || indirect_call_targets->text_segment().is_paged_backed());
    span.attribute("class_recovery.query_index_spill.page_backed_indirect_call_targets",
                   indirect_call_targets_page_backed);
    span.attribute("class_recovery.query_index_spill.page_backed_indirect_call_target_bytes",
                   detail::telemetry_count(indirect_call_targets_page_backed
                                               ? indirect_call_target_page_payload_bytes : 0U));
    span.attribute("class_recovery.query_index_spill.page_size_bytes",
                   detail::telemetry_count(options.page_size_bytes));
    span.attribute("class_recovery.query_index_spill.maximum_page_cache_bytes",
                   detail::telemetry_count(options.maximum_page_cache_bytes));
    span.attribute("class_recovery.query_index_spill.process_page_cache_limit_bytes",
                   detail::telemetry_count(detail::query_index_process_page_cache_byte_limit));
    span.attribute("class_recovery.query_index_spill.backing_file_bytes",
                   detail::telemetry_count(total_spill_bytes));
    span.attribute("class_recovery.query_index_spill.copied_bytes", detail::telemetry_count(copied_bytes));
    span.attribute("class_recovery.query_index_spill.resident_vector_capacity_after_bytes",
                   detail::telemetry_count(function_manifests ? function_manifests->profile_resident_bytes() : 0U));
    span.attribute("class_recovery.query_index_spill.working_set_policy",
                   query_postings_page_backed
                       ? "bounded_query_posting_and_selected_fact_pages_with_os_managed_opt_out_mapping"
                       : "chunked_fact_file_io_plus_os_managed_primary_mapping_not_hard_rss_cap");
    const std::string_view backing_category = query_postings_page_backed || type_evidence.is_paged_backed() ||
                                                      use_observations.is_paged_backed() ||
                                                      pending_dependencies.is_paged_backed() ||
                                                      points_to_facts.is_paged_backed() ||
                                                      value_relation_indexes_page_backed ||
                                                      escape_facts.is_paged_backed() ||
                                                      (fields && fields->is_paged_backed()) ||
                                                      (relations && relations->is_paged_backed()) ||
                                                      (memory_state_facts &&
                                                       memory_state_facts->row_segment().is_paged_backed() &&
                                                       memory_state_facts->payload_segment().is_paged_backed()) ||
                                                      (contexts && contexts->row_segment().is_paged_backed()) ||
                                                      context_payloads_page_backed ||
                                                      (machine_data_reads &&
                                                       machine_data_reads->row_segment().is_paged_backed()) ||
                                                      (frontiers && frontiers->is_paged_backed()) ||
                                                      source_body_range_rows_page_backed ||
                                                      abstract_region_rows_page_backed ||
                                                      global_storage_rows_page_backed ||
                                                      cfg_edge_identity_rows_page_backed ||
                                                      semantic_tag_family_page_backed ||
                                                      observed_layout_shape_rows_page_backed ||
                                                      object_group_rows_page_backed ||
                                                      object_group_origin_text_page_backed ||
                                                      virtual_table_metadata_rows_page_backed ||
                                                       function_manifests_page_backed ||
                                                      (implicit_entry_ports_page_backed &&
                                                       has_implicit_entry_port_facts) ||
                                                      indirect_call_targets_page_backed ||
                                                      virtual_table_metadata_text_page_backed ||
                                                      (occurrences && occurrences->is_paged_backed())
                                                  ? "primary_mapping_plus_bounded_fact_pages"
                                                  : "temporary_file_mapping_os_paged";
    span.attribute("class_recovery.query_index_spill.backing", backing_category);
    telemetry::log(telemetry::Severity::info, "class_recovery",
                   "Moved canonical semantic fact rows and payload arenas to bounded temporary file-backed storage",
                   std::array{telemetry::Field{"row_count", detail::telemetry_count(total_rows)},
                              telemetry::Field{"frontier_count", detail::telemetry_count(frontiers ? frontiers->size() : 0U)},
                              telemetry::Field{"frontier_text_bytes",
                                               detail::telemetry_count(frontiers ? frontiers->text_segment().size() : 0U)},
                              telemetry::Field{"source_body_function_count",
                                               detail::telemetry_count(source_body_ranges
                                                   ? source_body_ranges->function_count() : 0U)},
                              telemetry::Field{"source_body_range_count",
                                               detail::telemetry_count(source_body_ranges
                                                   ? source_body_ranges->size() : 0U)},
                              telemetry::Field{"page_backed_source_body_range_rows",
                                               source_body_range_rows_page_backed},
                              telemetry::Field{"page_backed_source_body_range_row_bytes",
                                               detail::telemetry_count(source_body_range_page_row_bytes)},
                              telemetry::Field{"page_backed_source_body_range_text",
                                               source_body_range_text_page_backed},
                              telemetry::Field{"page_backed_source_body_range_text_bytes",
                                               detail::telemetry_count(source_body_range_text_page_bytes)},
                              telemetry::Field{"page_backed_abstract_region_rows",
                                               abstract_region_rows_page_backed},
                              telemetry::Field{"page_backed_abstract_region_row_bytes",
                                               detail::telemetry_count(abstract_region_page_row_bytes)},
                              telemetry::Field{"page_backed_abstract_region_identity_text",
                                               abstract_region_text_page_backed},
                              telemetry::Field{"page_backed_abstract_region_identity_text_bytes",
                                               detail::telemetry_count(abstract_region_text_page_bytes)},
                              telemetry::Field{"page_backed_global_storage_rows",
                                               global_storage_rows_page_backed},
                              telemetry::Field{"page_backed_global_storage_row_bytes",
                                               detail::telemetry_count(global_storage_page_row_bytes)},
                              telemetry::Field{"page_backed_global_storage_identity_text",
                                               global_storage_text_page_backed},
                              telemetry::Field{"page_backed_global_storage_identity_text_bytes",
                                               detail::telemetry_count(global_storage_text_page_bytes)},
                              telemetry::Field{"page_backed_cfg_edge_identity_rows",
                                               cfg_edge_identity_rows_page_backed},
                              telemetry::Field{"page_backed_cfg_edge_identity_row_bytes",
                                               detail::telemetry_count(cfg_edge_identity_page_row_bytes)},
                              telemetry::Field{"page_backed_cfg_edge_identity_text",
                                               cfg_edge_identity_text_page_backed},
                              telemetry::Field{"page_backed_cfg_edge_identity_text_bytes",
                                               detail::telemetry_count(cfg_edge_identity_text_page_bytes)},
                              telemetry::Field{"page_backed_semantic_tag_rows",
                                               semantic_tag_rows_page_backed},
                              telemetry::Field{"page_backed_semantic_tag_row_bytes",
                                               detail::telemetry_count(semantic_tag_page_row_bytes)},
                              telemetry::Field{"page_backed_semantic_tag_text",
                                               semantic_tag_text_page_backed},
                              telemetry::Field{"page_backed_semantic_tag_text_bytes",
                                               detail::telemetry_count(semantic_tag_text_page_bytes)},
                              telemetry::Field{"page_backed_observed_layout_shape_rows",
                                               observed_layout_shape_rows_page_backed},
                              telemetry::Field{"page_backed_observed_layout_shape_row_bytes",
                                               detail::telemetry_count(observed_layout_shape_page_row_bytes)},
                              telemetry::Field{"page_backed_observed_layout_shape_payloads",
                                               observed_layout_shape_payloads_page_backed},
                              telemetry::Field{"page_backed_observed_layout_shape_payload_bytes",
                                               detail::telemetry_count(observed_layout_shape_payload_page_bytes)},
                              telemetry::Field{"page_backed_object_group_rows", object_group_rows_page_backed},
                              telemetry::Field{"page_backed_object_group_memberships",
                                               object_group_memberships_page_backed},
                              telemetry::Field{"page_backed_object_group_row_bytes",
                                               detail::telemetry_count(object_group_page_row_bytes)},
                              telemetry::Field{"page_backed_object_group_membership_bytes",
                                               detail::telemetry_count(object_group_page_membership_bytes)},
                              telemetry::Field{"page_backed_object_group_origin_text",
                                               object_group_origin_text_page_backed},
                              telemetry::Field{"page_backed_object_group_origin_text_bytes",
                                               detail::telemetry_count(object_group_origin_text_page_bytes)},
                              telemetry::Field{"page_backed_virtual_table_metadata_rows",
                                               virtual_table_metadata_rows_page_backed},
                              telemetry::Field{"page_backed_virtual_table_metadata_row_bytes",
                                               detail::telemetry_count(virtual_table_metadata_page_row_bytes)},
                              telemetry::Field{"page_backed_virtual_table_metadata_text",
                                               virtual_table_metadata_text_page_backed},
                              telemetry::Field{"page_backed_virtual_table_metadata_text_bytes",
                                               detail::telemetry_count(virtual_table_metadata_text_page_bytes)},
                              telemetry::Field{"external_lifetime_contract_count",
                                               detail::telemetry_count(external_lifetime_contracts
                                                   ? external_lifetime_contracts->size() : 0U)},
                              telemetry::Field{"external_lifetime_contract_payload_bytes",
                                               detail::telemetry_count(external_lifetime_contracts
                                                   ? external_lifetime_contracts->payload_bytes() : 0U)},
                              telemetry::Field{"page_backed_external_lifetime_contracts",
                                               external_lifetime_contracts_page_backed},
                              telemetry::Field{"page_backed_external_lifetime_contract_bytes",
                                               detail::telemetry_count(external_lifetime_contracts_page_backed
                                                   ? external_lifetime_contract_backed_bytes : 0U)},
                              telemetry::Field{"external_no_write_contract_count",
                                               detail::telemetry_count(external_no_write_contracts
                                                   ? external_no_write_contracts->size() : 0U)},
                              telemetry::Field{"external_no_write_contract_payload_bytes",
                                               detail::telemetry_count(external_no_write_contracts
                                                   ? external_no_write_contracts->payload_bytes() : 0U)},
                              telemetry::Field{"page_backed_external_no_write_contracts",
                                               external_no_write_contracts_page_backed},
                              telemetry::Field{"page_backed_external_no_write_contract_bytes",
                                               detail::telemetry_count(external_no_write_contracts_page_backed
                                                   ? external_no_write_contract_backed_bytes : 0U)},
                               telemetry::Field{"function_manifest_count",
                                                detail::telemetry_count(function_manifests
                                                    ? function_manifests->size() : 0U)},
                               telemetry::Field{"function_manifest_payload_bytes",
                                                detail::telemetry_count(function_manifests
                                                    ? function_manifests->payload_bytes() : 0U)},
                               telemetry::Field{"function_manifest_profile_resident_bytes",
                                                detail::telemetry_count(function_manifests
                                                    ? function_manifests->profile_resident_bytes() : 0U)},
                               telemetry::Field{"function_manifest_profile_index_bytes_released",
                                                detail::telemetry_count(
                                                    function_manifest_profile_index_bytes_released)},
                               telemetry::Field{"page_backed_function_manifests",
                                                function_manifests_page_backed},
                               telemetry::Field{"page_backed_function_manifest_bytes",
                                                detail::telemetry_count(function_manifests_page_backed
                                                    ? function_manifests->backed_bytes() : 0U)},
                              telemetry::Field{"program_data_region_count",
                                               detail::telemetry_count(program_data_manifest
                                                   ? program_data_manifest->regions.size() : 0U)},
                              telemetry::Field{"program_data_relocation_count",
                                               detail::telemetry_count(program_data_manifest
                                                   ? program_data_manifest->relocations.size() : 0U)},
                              telemetry::Field{"program_data_module_count",
                                               detail::telemetry_count(program_data_manifest
                                                   ? program_data_manifest->modules.size() : 0U)},
                              telemetry::Field{"page_backed_program_data_manifest",
                                               program_data_manifest_page_backed},
                              telemetry::Field{"page_backed_program_data_manifest_bytes",
                                               detail::telemetry_count(program_data_manifest_page_backed &&
                                                   program_data_manifest
                                                   ? program_data_manifest->regions.backed_bytes() +
                                                         program_data_manifest->relocations.backed_bytes() +
                                                         program_data_manifest->modules.backed_bytes()
                                                   : 0U)},
                              telemetry::Field{"page_backed_implicit_entry_ports",
                                               implicit_entry_ports_page_backed &&
                                                   has_implicit_entry_port_facts},
                              telemetry::Field{"page_backed_implicit_entry_port_bytes",
                                               detail::telemetry_count(implicit_entry_ports_page_backed
                                                   ? (implicit_entry_ports ? implicit_entry_ports->backed_bytes() : 0U) +
                                                         (implicit_entry_port_address_spaces
                                                              ? implicit_entry_port_address_spaces->backed_bytes()
                                                              : 0U)
                                                   : 0U)},
                              telemetry::Field{"indirect_call_target_count",
                                               detail::telemetry_count(indirect_call_targets ? indirect_call_targets->size() : 0U)},
                              telemetry::Field{"indirect_call_target_backed_bytes",
                                               detail::telemetry_count(indirect_call_targets ? indirect_call_targets->backed_bytes() : 0U)},
                              telemetry::Field{"abstract_region_count",
                                               detail::telemetry_count(abstract_regions ? abstract_regions->size() : 0U)},
                              telemetry::Field{"abstract_region_backed_bytes",
                                               detail::telemetry_count(abstract_regions ? abstract_regions->backed_bytes() : 0U)},
                              telemetry::Field{"cfg_edge_identity_count",
                                               detail::telemetry_count(cfg_edge_identities ? cfg_edge_identities->size() : 0U)},
                              telemetry::Field{"cfg_edge_identity_backed_bytes",
                                               detail::telemetry_count(cfg_edge_identities ? cfg_edge_identities->backed_bytes() : 0U)},
                              telemetry::Field{"tag_assignment_count",
                                               detail::telemetry_count(tag_assignments ? tag_assignments->size() : 0U)},
                              telemetry::Field{"tag_assignment_backed_bytes",
                                               detail::telemetry_count(tag_assignments ? tag_assignments->backed_bytes() : 0U)},
                              telemetry::Field{"observed_layout_shape_count",
                                               detail::telemetry_count(observed_layout_shapes
                                                   ? observed_layout_shapes->size() : 0U)},
                              telemetry::Field{"observed_layout_shape_backed_bytes",
                                               detail::telemetry_count(observed_layout_shapes
                                                   ? observed_layout_shapes->backed_bytes() : 0U)},
                              telemetry::Field{"object_group_count",
                                               detail::telemetry_count(object_groups ? object_groups->size() : 0U)},
                              telemetry::Field{"object_group_backed_bytes",
                                               detail::telemetry_count(object_groups
                                                   ? object_groups->backed_bytes() : 0U)},
                              telemetry::Field{"object_group_membership_count",
                                               detail::telemetry_count(object_groups
                                                   ? object_groups->root_segment().size() +
                                                     object_groups->field_segment().size() +
                                                     object_groups->related_group_segment().size() +
                                                     object_groups->memory_state_segment().size()
                                                   : 0U)},
                              telemetry::Field{"resident_capacity_bytes_before",
                                               detail::telemetry_count(resident_capacity_bytes)},
                              telemetry::Field{"mapped_bytes", detail::telemetry_count(total_aligned_bytes)},
                              telemetry::Field{"page_backed_type_evidence",
                                               type_evidence.is_paged_backed()},
                              telemetry::Field{"page_backed_type_evidence_bytes",
                                               detail::telemetry_count(type_evidence_page_row_bytes)},
                              telemetry::Field{"page_backed_use_observations",
                                               use_observations.is_paged_backed()},
                              telemetry::Field{"page_backed_use_observations_bytes",
                                               detail::telemetry_count(use_observations_page_row_bytes)},
                              telemetry::Field{"page_backed_query_postings",
                                               any_query_postings && query_postings_page_backed},
                              telemetry::Field{"page_backed_query_postings_bytes",
                                               detail::telemetry_count(query_posting_page_bytes)},
                              telemetry::Field{"page_backed_fact_file_bytes",
                                               detail::telemetry_count(page_backed_fact_file_bytes)},
                              telemetry::Field{"page_backed_pending_dependencies",
                                               pending_dependencies.is_paged_backed()},
                              telemetry::Field{"page_backed_pending_dependencies_bytes",
                                               detail::telemetry_count(pending_dependencies_page_row_bytes)},
                              telemetry::Field{"page_backed_points_to_facts",
                                               points_to_facts.is_paged_backed()},
                              telemetry::Field{"page_backed_points_to_facts_bytes",
                                               detail::telemetry_count(points_to_facts_page_row_bytes)},
                              telemetry::Field{"page_backed_escape_facts",
                                               escape_facts.is_paged_backed()},
                              telemetry::Field{"page_backed_escape_facts_bytes",
                                               detail::telemetry_count(escape_facts_page_row_bytes)},
                              telemetry::Field{"page_backed_field_observations",
                                               field_observations_page_backed},
                              telemetry::Field{"page_backed_field_observation_bytes",
                                               detail::telemetry_count(field_observation_page_row_bytes)},
                              telemetry::Field{"page_backed_field_numeric_payload_bytes",
                                               detail::telemetry_count(field_observation_numeric_page_bytes)},
                              telemetry::Field{"page_backed_field_text_bytes",
                                               detail::telemetry_count(field_observation_text_page_bytes)},
                              telemetry::Field{"page_backed_relation_facts",
                                               relation_facts_page_backed},
                              telemetry::Field{"page_backed_relation_fact_bytes",
                                               detail::telemetry_count(relation_fact_page_row_bytes)},
                              telemetry::Field{"page_backed_relation_proof_payload_bytes",
                                               detail::telemetry_count(relation_proof_page_bytes)},
                              telemetry::Field{"page_backed_relation_text_bytes",
                                               detail::telemetry_count(relation_fact_text_page_bytes)},
                              telemetry::Field{"page_backed_node_identities",
                                               occurrences && occurrences->is_paged_backed()},
                              telemetry::Field{"page_backed_node_identity_bytes",
                                               detail::telemetry_count(node_identity_page_bytes)},
                              telemetry::Field{"page_backed_node_identity_text_bytes",
                                               detail::telemetry_count(occurrences &&
                                                                       occurrences->text_segment().is_paged_backed()
                                                                   ? occurrences->text_segment().backed_bytes()
                                                                   : node_identity_page_text_bytes)},
                              telemetry::Field{"page_backed_memory_state_facts",
                                               memory_state_facts &&
                                                   memory_state_facts->row_segment().is_paged_backed() &&
                                                   memory_state_facts->payload_segment().is_paged_backed()},
                              telemetry::Field{"page_backed_memory_state_fact_bytes",
                                               detail::telemetry_count(memory_state_facts
                                                   ? memory_state_facts->backed_bytes() : 0U)},
                              telemetry::Field{"page_backed_context_rows",
                                               contexts && contexts->row_segment().is_paged_backed()},
                              telemetry::Field{"page_backed_context_row_bytes",
                                               detail::telemetry_count(contexts
                                                   ? contexts->row_segment().backed_bytes() : 0U)},
                              telemetry::Field{"page_backed_context_payloads",
                                               context_payloads_page_backed},
                              telemetry::Field{"page_backed_context_payload_bytes",
                                               detail::telemetry_count(context_payload_page_bytes)},
                              telemetry::Field{"page_backed_machine_data_read_rows",
                                               machine_data_reads &&
                                                   machine_data_reads->row_segment().is_paged_backed()},
                              telemetry::Field{"page_backed_machine_data_read_row_bytes",
                                               detail::telemetry_count(machine_data_reads &&
                                                       machine_data_reads->row_segment().is_paged_backed()
                                                   ? machine_data_reads->row_segment().backed_bytes() : 0U)},
                              telemetry::Field{"page_backed_machine_data_read_text",
                                               machine_data_reads &&
                                                   machine_data_reads->text_segment().is_paged_backed()},
                              telemetry::Field{"page_backed_machine_data_read_text_bytes",
                                               detail::telemetry_count(machine_data_reads &&
                                                       machine_data_reads->text_segment().is_paged_backed()
                                                   ? machine_data_reads->text_segment().backed_bytes() : 0U)},
                              telemetry::Field{"page_backed_source_body_range_rows",
                                               source_body_range_rows_page_backed},
                              telemetry::Field{"page_backed_source_body_range_row_bytes",
                                               detail::telemetry_count(source_body_range_page_row_bytes)},
                              telemetry::Field{"page_backed_source_body_range_text",
                                               source_body_range_text_page_backed},
                              telemetry::Field{"page_backed_source_body_range_text_bytes",
                                               detail::telemetry_count(source_body_range_text_page_bytes)},
                              telemetry::Field{"page_backed_indirect_call_targets",
                                               indirect_call_targets_page_backed},
                              telemetry::Field{"page_backed_indirect_call_target_bytes",
                                               detail::telemetry_count(indirect_call_targets_page_backed
                                                   ? indirect_call_target_page_payload_bytes : 0U)},
                              telemetry::Field{"page_size_bytes",
                                               detail::telemetry_count(options.page_size_bytes)},
                              telemetry::Field{"maximum_page_cache_bytes",
                                               detail::telemetry_count(options.maximum_page_cache_bytes)},
                              telemetry::Field{"class_recovery.query_index_spill.backing",
                                               std::string{backing_category}}});
    span.result("spilled");
    return total_spill_bytes;
}

/// Preserves the focused posting-only helper used by isolated index tests and callers without a semantic model.
/// @param index Rebuildable postings already sorted by their canonical keys.
/// @param options Resident and spill byte limits plus an optional temporary directory.
/// @param is_cancelled Optional nonblocking probe checked before allocation and between bounded copy chunks.
/// @return Aligned mapped bytes, or zero when postings are within the resident threshold.
/// @errors Forwards the resource, limit, cancellation, and filesystem failures from the shared model-table path.
/// @sideeffects On success, posting vectors become immutable backed rows and their resident capacities are freed.
export [[nodiscard]] Result<std::uint64_t> spill_semantic_query_index(
    SemanticModelQueryIndex& index, const SemanticQueryIndexSpillOptions& options,
    const std::function<bool()>& is_cancelled = {}) {
    SemanticRowTable<SemanticTypeEvidence> empty_type_evidence;
    SemanticRowTable<SemanticUseObservation> empty_use_observations;
    SemanticRowTable<SemanticExactValueGroupRow> empty_exact_value_groups;
    SemanticRowTable<std::uint32_t> empty_exact_value_group_members;
    SemanticRowTable<SemanticDomainRow> empty_semantic_domains;
    SemanticRowTable<std::uint32_t> empty_semantic_domain_members;
    SemanticRowTable<SemanticDomainRuleKind> empty_semantic_domain_rules;
    SemanticRowTable<SemanticPointsToFactRow> empty_points_to_facts;
    SemanticRowTable<std::uint32_t> empty_points_to_support_occurrences;
    SemanticRowTable<SemanticEscapeFact> empty_escape_facts;
    SemanticRowTable<SemanticPendingDependency> empty_pending_dependencies;
    return spill_semantic_model_tables(index, empty_type_evidence, empty_use_observations,
                                       empty_exact_value_groups, empty_exact_value_group_members,
                                       empty_semantic_domains, empty_semantic_domain_members,
                                       empty_semantic_domain_rules,
                                       empty_points_to_facts, empty_points_to_support_occurrences,
                                       empty_escape_facts, empty_pending_dependencies, options, is_cancelled);
}

/// Moves a finalized durable-node identity directory to the configured backing store without spilling mutable model
/// facts alongside it. This lets whole-program builds release large identity text arenas as soon as their occurrence
/// permutation is frozen, while later analysis keeps cheap contiguous read views over the file-backed rows.
/// @param identities Canonically sorted identity rows with a rebuilt dense occurrence permutation.
/// @param options Resident and spill limits plus the selected contiguous/page-backed storage policy.
/// @param is_cancelled Optional nonblocking build-cancellation probe.
/// @return Newly backed identity payload bytes, or zero when the selected resident threshold is not exceeded.
/// @errors Forwards all validation, cancellation, row-encoding, and temporary-storage errors from the shared path.
/// @pre The identity directory is immutable for the remainder of the build; appended or modified rows would require
///      materializing the full backed directory and defeat the residency bound.
export [[nodiscard]] Result<std::uint64_t> spill_semantic_node_identity_table(
    SemanticNodeIndexTable& identities, const SemanticQueryIndexSpillOptions& options,
    const std::function<bool()>& is_cancelled = {}) {
    SemanticModelQueryIndex empty_index;
    SemanticRowTable<SemanticTypeEvidence> empty_type_evidence;
    SemanticRowTable<SemanticUseObservation> empty_use_observations;
    SemanticRowTable<SemanticExactValueGroupRow> empty_exact_value_groups;
    SemanticRowTable<std::uint32_t> empty_exact_value_group_members;
    SemanticRowTable<SemanticDomainRow> empty_semantic_domains;
    SemanticRowTable<std::uint32_t> empty_semantic_domain_members;
    SemanticRowTable<SemanticDomainRuleKind> empty_semantic_domain_rules;
    SemanticRowTable<SemanticPointsToFactRow> empty_points_to_facts;
    SemanticRowTable<std::uint32_t> empty_points_to_support_occurrences;
    SemanticRowTable<SemanticEscapeFact> empty_escape_facts;
    SemanticRowTable<SemanticPendingDependency> empty_pending_dependencies;
    return spill_semantic_model_tables(
        empty_index, empty_type_evidence, empty_use_observations, empty_exact_value_groups,
        empty_exact_value_group_members, empty_semantic_domains, empty_semantic_domain_members,
        empty_semantic_domain_rules, empty_points_to_facts, empty_points_to_support_occurrences,
        empty_escape_facts, empty_pending_dependencies, options, is_cancelled,
        nullptr, nullptr, nullptr, nullptr, &identities);
}

/// Moves a finalized type-evidence table to the configured backing store before later whole-model passes.
/// @param type_evidence Canonical scalar, pointer, vector, and aggregate evidence rows that have no later producers.
/// @param options Resident and spill byte limits plus the selected contiguous/page-backed storage policy.
/// @param is_cancelled Optional nonblocking cancellation probe used by the bounded spill copy.
/// @return Newly backed payload bytes, or zero when the table is empty or already within the resident threshold.
/// @errors Forwards validation, cancellation, row-encoding, and temporary-storage failures from the shared path.
/// @sideeffects On success, releases the type-evidence vector capacity while keeping every evidence row queryable.
export [[nodiscard]] Result<std::uint64_t> spill_semantic_type_evidence_table(
    SemanticRowTable<SemanticTypeEvidence>& type_evidence, const SemanticQueryIndexSpillOptions& options,
    const std::function<bool()>& is_cancelled = {}) {
    SemanticModelQueryIndex empty_index;
    SemanticRowTable<SemanticUseObservation> empty_use_observations;
    SemanticRowTable<SemanticExactValueGroupRow> empty_exact_value_groups;
    SemanticRowTable<std::uint32_t> empty_exact_value_group_members;
    SemanticRowTable<SemanticDomainRow> empty_semantic_domains;
    SemanticRowTable<std::uint32_t> empty_semantic_domain_members;
    SemanticRowTable<SemanticDomainRuleKind> empty_semantic_domain_rules;
    SemanticRowTable<SemanticPointsToFactRow> empty_points_to_facts;
    SemanticRowTable<std::uint32_t> empty_points_to_support_occurrences;
    SemanticRowTable<SemanticEscapeFact> empty_escape_facts;
    SemanticRowTable<SemanticPendingDependency> empty_pending_dependencies;
    return spill_semantic_model_tables(
        empty_index, type_evidence, empty_use_observations, empty_exact_value_groups,
        empty_exact_value_group_members, empty_semantic_domains, empty_semantic_domain_members,
        empty_semantic_domain_rules, empty_points_to_facts, empty_points_to_support_occurrences,
        empty_escape_facts, empty_pending_dependencies, options, is_cancelled);
}

} // namespace recode::services::class_recovery

