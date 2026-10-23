// Module purpose: This module moves the rebuildable fixed-layout postings of a Program Semantic Model into one
// temporary file-backed mapping after their deterministic sort. The model retains random-access row views while the
// operating system pages mapped data on demand; the temporary file is owned by the model and disappears on release.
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

export module recode.service.class_recovery.query_index_spill;

import std;
import recode.core.contracts.class_recovery;
import recode.core.diagnostics;
import recode.runtime.telemetry;

namespace recode::services::class_recovery {

using recode::core::DiagnosticCode;
using recode::core::Error;
using recode::core::Result;
using namespace recode::core::contracts;
namespace telemetry = recode::runtime::telemetry;

/// Defines the physical budget for fixed-layout semantic rows without changing their canonical values.
/// Rebuildable postings and authoritative type-use/role/deferred-work rows remain immutable while backed; fact rows
/// are still serialized from their canonical sequences and are rebound after snapshot decoding.
export struct SemanticQueryIndexSpillOptions final {
    /// Maximum combined ordinary vector-capacity bytes retained before fixed-layout semantic rows are mapped.
    std::uint64_t maximum_resident_bytes{64ULL * 1024ULL * 1024ULL};
    /// Maximum aligned row payload bytes allowed in one temporary mapping.
    std::uint64_t maximum_spill_bytes{2ULL * 1024ULL * 1024ULL * 1024ULL};
    /// Optional directory for temporary mapped files; an empty path uses the operating-system temp directory.
    std::filesystem::path temporary_directory;
};

namespace detail {

/// Caps all live query-index mappings owned by this process, including simultaneously retained model generations.
inline constexpr std::uint64_t query_index_process_spill_byte_limit{4ULL * 1024ULL * 1024ULL * 1024ULL};

/// Tracks mapped bytes across independent analyzer instances so per-model limits cannot multiply without bound.
inline std::atomic<std::uint64_t> active_query_index_spill_bytes{};

/// Owns one temporary file and its shared writable mapping for the model's derived query postings.
/// @invariants The mapping size is fixed before any row span is attached, and cleanup is tied to the last shared owner.
class TemporaryMappedIndexFile final {
public:
    /// Creates an auto-cleaned mapping of the requested fixed byte size.
    /// @param requested_directory Caller-selected temporary directory, or an empty path for the OS temp directory.
    /// @param byte_count Nonzero mapping length that must fit the host's addressable size type.
    /// @return Shared file owner with one mapped writable view.
    /// @errors Returns resource_unavailable when a temporary file or mapping cannot be created.
    [[nodiscard]] static Result<std::shared_ptr<TemporaryMappedIndexFile>> create(
        const std::filesystem::path& requested_directory, std::size_t byte_count) {
        if (byte_count == 0U)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Semantic query-index spill requires a nonempty mapping"));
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
        file->process_budget_reservation_held_ = true;
        budget_lease.release();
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
        if (ftruncate(descriptor, static_cast<off_t>(byte_count)) != 0)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "The temporary query-index spill file cannot be prepared"));
        file->view_ = mmap(nullptr, byte_count, PROT_READ | PROT_WRITE, MAP_SHARED, descriptor, 0);
        if (file->view_ == MAP_FAILED) {
            file->view_ = nullptr;
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "The temporary query-index spill view cannot be mapped"));
        }
#endif
        return file;
    }

    /// Releases the mapping and closes the auto-deleted temporary backing file.
    ~TemporaryMappedIndexFile() {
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
    /// @return Mapped storage base address.
    [[nodiscard]] std::byte* writable_bytes() noexcept { return static_cast<std::byte*>(view_); }

    /// Returns the immutable byte view retained by published SemanticRowTable objects.
    /// @return Mapped storage base address.
    [[nodiscard]] const std::byte* bytes() const noexcept { return static_cast<const std::byte*>(view_); }

    /// Returns the exact allocated mapping length.
    /// @return Mapping bytes, excluding filesystem metadata.
    [[nodiscard]] std::size_t size_bytes() const noexcept { return byte_count_; }

private:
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
};

/// Returns a safe signed integer representation for bounded telemetry values.
/// @param value Unsigned counter or byte count.
/// @return Value saturated at the maximum signed 64-bit telemetry range.
[[nodiscard]] std::int64_t telemetry_count(std::uint64_t value) noexcept {
    return static_cast<std::int64_t>(std::min<std::uint64_t>(
        value, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())));
}

} // namespace detail

/// Moves sorted postings and authoritative fixed-layout type-use/role/exact-group/semantic-domain/points-to/escape/
/// deferred-work facts into one temporary map when their combined capacity exceeds the resident budget. Fact rows are
/// not rebuildable accelerators.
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
/// @return Aligned mapped bytes, or zero when all table families are within the resident threshold.
/// @errors Returns invalid_argument for invalid limits or a throwing probe, cancelled on request, and
///         resource_unavailable when spill size or temporary storage cannot satisfy the configured limits.
/// @sideeffects On success, posting, type-use, use-role, exact-group and semantic-domain membership/policy,
///              points-to membership/provenance, escape, pending-dependency, field, relation, memory-state, and context
///              tables become immutable backed row tables and resident capacities are freed. Snapshot encoding is storage-independent.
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
    SemanticContextFactTable* contexts = nullptr) {
    telemetry::Span span{"class_recovery.query_index.spill", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "class_recovery"};
    span.attribute("class_recovery.query_index_spill.resident_threshold_bytes",
                   detail::telemetry_count(options.maximum_resident_bytes));
    span.attribute("class_recovery.query_index_spill.maximum_spill_bytes",
                   detail::telemetry_count(options.maximum_spill_bytes));
    span.attribute("class_recovery.query_index_spill.process_spill_limit_bytes",
                   detail::telemetry_count(detail::query_index_process_spill_byte_limit));
    span.attribute("class_recovery.query_index_spill.scope",
                   "query_postings_type_use_roles_exact_groups_semantic_domains_points_to_provenance_escape_facts_resume_cursors_field_relation_provenance_bundles_and_memory_state_facts");
    span.attribute("class_recovery.query_index_spill.authoritative_type_evidence_backed_before",
                   type_evidence.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_use_observations_backed_before",
                   use_observations.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_exact_value_groups_backed_before",
                   exact_value_groups.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_exact_value_group_members_backed_before",
                   exact_value_group_members.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_semantic_domains_backed_before",
                   semantic_domains.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_semantic_domain_members_backed_before",
                   semantic_domain_members.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_semantic_domain_rules_backed_before",
                   semantic_domain_rules.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_points_to_facts_backed_before",
                   points_to_facts.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_points_to_supports_backed_before",
                   points_to_support_occurrences.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_escape_facts_backed_before",
                   escape_facts.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_pending_dependencies_backed_before",
                   pending_dependencies.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_field_facts_backed_before",
                   fields && fields->is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_relation_facts_backed_before",
                   relations && relations->is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_memory_state_facts_backed_before",
                   memory_state_facts && memory_state_facts->is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_context_facts_backed_before",
                   contexts && contexts->is_backed());
    span.attribute("class_recovery.query_index_spill.cancellation_probe_present", static_cast<bool>(is_cancelled));
    const auto fail = [&](const Error& error, std::string_view stage) -> Result<std::uint64_t> {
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

    std::uint64_t resident_capacity_bytes{};
    std::uint64_t logical_row_bytes{};
    std::uint64_t total_aligned_bytes{};
    std::uint64_t total_rows{};
    std::array<std::size_t, 45U> table_offsets{};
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
    include_table(0U, index.relations_by_occurrence);
    include_table(1U, index.call_bindings_by_context);
    include_table(2U, index.fields_by_occurrence);
    include_table(3U, index.fields_by_owner_group);
    include_table(4U, index.memory_state_facts_by_occurrence);
    include_table(5U, index.points_to_facts_by_occurrence);
    include_table(6U, index.escape_facts_by_occurrence);
    include_table(7U, index.type_evidence_by_occurrence);
    include_table(8U, index.use_observations_by_occurrence);
    include_table(9U, index.frontiers_by_occurrence);
    include_table(10U, index.object_groups_by_root);
    include_table(11U, index.machine_data_reads_by_occurrence);
    include_table(12U, index.indirect_call_targets_by_occurrence);
    include_table(13U, index.virtual_table_metadata_by_occurrence);
    include_table(14U, index.stable_node_index_rows);
    include_table(15U, index.stable_cfg_edge_index_rows);
    include_table(16U, index.stable_global_storage_index_rows);
    // A previously backed canonical table keeps its original owner across model generations; copying it into a new
    // posting mapping would double transient disk and mapping reservations during resume or hypothesis projection.
    const bool type_evidence_needs_backing = !type_evidence.is_backed();
    if (type_evidence_needs_backing)
        include_table(17U, type_evidence);
    const bool use_observations_need_backing = !use_observations.is_backed();
    if (use_observations_need_backing)
        include_table(18U, use_observations);
    const bool pending_dependencies_need_backing = !pending_dependencies.is_backed();
    if (pending_dependencies_need_backing)
        include_table(19U, pending_dependencies);
    const bool escape_facts_need_backing = !escape_facts.is_backed();
    if (escape_facts_need_backing)
        include_table(20U, escape_facts);
    const bool points_to_facts_need_backing = !points_to_facts.is_backed();
    if (points_to_facts_need_backing)
        include_table(21U, points_to_facts);
    const bool points_to_supports_need_backing = !points_to_support_occurrences.is_backed();
    if (points_to_supports_need_backing)
        include_table(22U, points_to_support_occurrences);
    const bool exact_groups_need_backing = !exact_value_groups.is_backed();
    if (exact_groups_need_backing)
        include_table(23U, exact_value_groups);
    const bool exact_group_members_need_backing = !exact_value_group_members.is_backed();
    if (exact_group_members_need_backing)
        include_table(24U, exact_value_group_members);
    const bool semantic_domains_need_backing = !semantic_domains.is_backed();
    if (semantic_domains_need_backing)
        include_table(25U, semantic_domains);
    const bool semantic_domain_members_need_backing = !semantic_domain_members.is_backed();
    if (semantic_domain_members_need_backing)
        include_table(26U, semantic_domain_members);
    const bool semantic_domain_rules_need_backing = !semantic_domain_rules.is_backed();
    if (semantic_domain_rules_need_backing)
        include_table(27U, semantic_domain_rules);
    const bool field_facts_need_backing = fields && !fields->is_backed();
    if (field_facts_need_backing) {
        include_table(28U, fields->row_segment());
        include_table(29U, fields->bit_mapping_segment());
        include_table(30U, fields->address_term_segment());
        include_table(31U, fields->text_segment());
    }
    const bool relation_facts_need_backing = relations && !relations->is_backed();
    if (relation_facts_need_backing) {
        include_table(32U, relations->row_segment());
        include_table(33U, relations->support_segment());
        include_table(34U, relations->support_bundle_segment());
        include_table(35U, relations->support_bundle_occurrence_segment());
        include_table(36U, relations->text_segment());
    }
    const bool memory_state_facts_need_backing = memory_state_facts && !memory_state_facts->is_backed();
    if (memory_state_facts_need_backing) {
        include_table(37U, memory_state_facts->row_segment());
        include_table(38U, memory_state_facts->payload_segment());
    }
    const bool contexts_need_backing = contexts && !contexts->is_backed();
    if (contexts_need_backing) {
        include_table(39U, contexts->row_segment());
        include_table(40U, contexts->predicate_text_segment());
        include_table(41U, contexts->alternative_context_segment());
        include_table(42U, contexts->typed_predicate_segment());
        include_table(43U, contexts->guard_alternative_segment());
        include_table(44U, contexts->guard_predicate_segment());
    }
    span.attribute("class_recovery.query_index_spill.table_count", std::int64_t{45});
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
    span.attribute("class_recovery.query_index_spill.authoritative_context_typed_predicate_count",
                   detail::telemetry_count(contexts ? contexts->typed_predicate_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_context_guard_route_count",
                   detail::telemetry_count(contexts ? contexts->guard_alternative_segment().size() : 0U));
    span.attribute("class_recovery.query_index_spill.authoritative_context_route_predicate_count",
                   detail::telemetry_count(contexts ? contexts->guard_predicate_segment().size() : 0U));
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
        span.attribute("class_recovery.query_index_spill.spilled", false);
        span.attribute("class_recovery.query_index_spill.backing", "empty_index_released");
        span.result("empty_index_released");
        return std::uint64_t{};
    }
    if (total_aligned_bytes > options.maximum_spill_bytes ||
        total_aligned_bytes > std::numeric_limits<std::size_t>::max())
        return fail(Error::make(DiagnosticCode::resource_unavailable,
                                "Semantic query-index rows exceed the configured spill byte budget",
                                "Raise the query-index spill limit or lower the model fact and occurrence budgets."),
                    "spill_budget_exceeded");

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
    auto file = detail::TemporaryMappedIndexFile::create(options.temporary_directory,
                                                          static_cast<std::size_t>(total_aligned_bytes));
    if (!file)
        return fail(file.error(), "temporary_mapping_create");

    std::uint64_t copied_bytes{};
    std::optional<Error> copy_error;
    const auto copy_table = [&]<typename Table>(std::size_t slot, const Table& table) -> bool {
        using Row = typename Table::value_type;
        const auto byte_count = table.size() * sizeof(Row);
        if (byte_count == 0U)
            return true;
        const auto* source = reinterpret_cast<const std::byte*>(table.data());
        auto* destination = file.value()->writable_bytes() + table_offsets[slot];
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
    const bool copy_completed = copy_table(0U, index.relations_by_occurrence) &&
        copy_table(1U, index.call_bindings_by_context) && copy_table(2U, index.fields_by_occurrence) &&
        copy_table(3U, index.fields_by_owner_group) && copy_table(4U, index.memory_state_facts_by_occurrence) &&
        copy_table(5U, index.points_to_facts_by_occurrence) && copy_table(6U, index.escape_facts_by_occurrence) &&
        copy_table(7U, index.type_evidence_by_occurrence) && copy_table(8U, index.use_observations_by_occurrence) &&
        copy_table(9U, index.frontiers_by_occurrence) && copy_table(10U, index.object_groups_by_root) &&
        copy_table(11U, index.machine_data_reads_by_occurrence) &&
        copy_table(12U, index.indirect_call_targets_by_occurrence) &&
        copy_table(13U, index.virtual_table_metadata_by_occurrence) &&
        copy_table(14U, index.stable_node_index_rows) && copy_table(15U, index.stable_cfg_edge_index_rows) &&
        copy_table(16U, index.stable_global_storage_index_rows) &&
        (!type_evidence_needs_backing || copy_table(17U, type_evidence)) &&
        (!use_observations_need_backing || copy_table(18U, use_observations)) &&
        (!pending_dependencies_need_backing || copy_table(19U, pending_dependencies)) &&
        (!escape_facts_need_backing || copy_table(20U, escape_facts)) &&
        (!points_to_facts_need_backing || copy_table(21U, points_to_facts)) &&
        (!points_to_supports_need_backing || copy_table(22U, points_to_support_occurrences)) &&
        (!exact_groups_need_backing || copy_table(23U, exact_value_groups)) &&
        (!exact_group_members_need_backing || copy_table(24U, exact_value_group_members)) &&
        (!semantic_domains_need_backing || copy_table(25U, semantic_domains)) &&
        (!semantic_domain_members_need_backing || copy_table(26U, semantic_domain_members)) &&
        (!semantic_domain_rules_need_backing || copy_table(27U, semantic_domain_rules)) &&
        (!field_facts_need_backing || copy_table(28U, fields->row_segment())) &&
        (!field_facts_need_backing || copy_table(29U, fields->bit_mapping_segment())) &&
        (!field_facts_need_backing || copy_table(30U, fields->address_term_segment())) &&
        (!field_facts_need_backing || copy_table(31U, fields->text_segment())) &&
        (!relation_facts_need_backing || copy_table(32U, relations->row_segment())) &&
        (!relation_facts_need_backing || copy_table(33U, relations->support_segment())) &&
        (!relation_facts_need_backing || copy_table(34U, relations->support_bundle_segment())) &&
        (!relation_facts_need_backing || copy_table(35U, relations->support_bundle_occurrence_segment())) &&
        (!relation_facts_need_backing || copy_table(36U, relations->text_segment())) &&
        (!memory_state_facts_need_backing || copy_table(37U, memory_state_facts->row_segment())) &&
        (!memory_state_facts_need_backing || copy_table(38U, memory_state_facts->payload_segment())) &&
        (!contexts_need_backing || copy_table(39U, contexts->row_segment())) &&
        (!contexts_need_backing || copy_table(40U, contexts->predicate_text_segment())) &&
        (!contexts_need_backing || copy_table(41U, contexts->alternative_context_segment())) &&
        (!contexts_need_backing || copy_table(42U, contexts->typed_predicate_segment())) &&
        (!contexts_need_backing || copy_table(43U, contexts->guard_alternative_segment())) &&
        (!contexts_need_backing || copy_table(44U, contexts->guard_predicate_segment()));
    if (!copy_completed) {
        const auto error = copy_error.value_or(
            Error::make(DiagnosticCode::resource_unavailable,
                        "Semantic query-index rows could not be copied to backing"));
        return fail(error, error.code == DiagnosticCode::cancelled ? "cancelled_during_copy" : "spill_copy_failed");
    }

    const auto bind_table = [&]<typename Table>(std::size_t slot, Table& table) {
        using Row = typename Table::value_type;
        if (table.empty()) {
            table.release_empty_resident_capacity();
            return;
        }
        const auto* rows = reinterpret_cast<const Row*>(file.value()->bytes() + table_offsets[slot]);
        table.attach_backing(file.value(), rows, table.size());
    };
    bind_table(0U, index.relations_by_occurrence);
    bind_table(1U, index.call_bindings_by_context);
    bind_table(2U, index.fields_by_occurrence);
    bind_table(3U, index.fields_by_owner_group);
    bind_table(4U, index.memory_state_facts_by_occurrence);
    bind_table(5U, index.points_to_facts_by_occurrence);
    bind_table(6U, index.escape_facts_by_occurrence);
    bind_table(7U, index.type_evidence_by_occurrence);
    bind_table(8U, index.use_observations_by_occurrence);
    bind_table(9U, index.frontiers_by_occurrence);
    bind_table(10U, index.object_groups_by_root);
    bind_table(11U, index.machine_data_reads_by_occurrence);
    bind_table(12U, index.indirect_call_targets_by_occurrence);
    bind_table(13U, index.virtual_table_metadata_by_occurrence);
    bind_table(14U, index.stable_node_index_rows);
    bind_table(15U, index.stable_cfg_edge_index_rows);
    bind_table(16U, index.stable_global_storage_index_rows);
    if (type_evidence_needs_backing)
        bind_table(17U, type_evidence);
    if (use_observations_need_backing)
        bind_table(18U, use_observations);
    if (pending_dependencies_need_backing)
        bind_table(19U, pending_dependencies);
    if (escape_facts_need_backing)
        bind_table(20U, escape_facts);
    if (points_to_facts_need_backing)
        bind_table(21U, points_to_facts);
    if (points_to_supports_need_backing)
        bind_table(22U, points_to_support_occurrences);
    if (exact_groups_need_backing)
        bind_table(23U, exact_value_groups);
    if (exact_group_members_need_backing)
        bind_table(24U, exact_value_group_members);
    if (semantic_domains_need_backing)
        bind_table(25U, semantic_domains);
    if (semantic_domain_members_need_backing)
        bind_table(26U, semantic_domain_members);
    if (semantic_domain_rules_need_backing)
        bind_table(27U, semantic_domain_rules);
    if (field_facts_need_backing) {
        bind_table(28U, fields->row_segment());
        bind_table(29U, fields->bit_mapping_segment());
        bind_table(30U, fields->address_term_segment());
        bind_table(31U, fields->text_segment());
    }
    if (relation_facts_need_backing) {
        bind_table(32U, relations->row_segment());
        bind_table(33U, relations->support_segment());
        bind_table(34U, relations->support_bundle_segment());
        bind_table(35U, relations->support_bundle_occurrence_segment());
        bind_table(36U, relations->text_segment());
    }
    if (memory_state_facts_need_backing) {
        bind_table(37U, memory_state_facts->row_segment());
        bind_table(38U, memory_state_facts->payload_segment());
    }
    if (contexts_need_backing) {
        bind_table(39U, contexts->row_segment());
        bind_table(40U, contexts->predicate_text_segment());
        bind_table(41U, contexts->alternative_context_segment());
        bind_table(42U, contexts->typed_predicate_segment());
        bind_table(43U, contexts->guard_alternative_segment());
        bind_table(44U, contexts->guard_predicate_segment());
    }

    span.attribute("class_recovery.query_index_spill.spilled", true);
    span.attribute("class_recovery.query_index_spill.backing", "temporary_file_mapping_os_paged");
    span.attribute("class_recovery.query_index_spill.authoritative_type_evidence_backed",
                   type_evidence.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_use_observations_backed",
                   use_observations.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_pending_dependencies_backed",
                   pending_dependencies.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_escape_facts_backed",
                   escape_facts.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_points_to_facts_backed",
                   points_to_facts.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_points_to_supports_backed",
                   points_to_support_occurrences.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_exact_value_groups_backed",
                   exact_value_groups.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_exact_value_group_members_backed",
                   exact_value_group_members.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_semantic_domains_backed",
                   semantic_domains.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_semantic_domain_members_backed",
                   semantic_domain_members.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_semantic_domain_rules_backed",
                   semantic_domain_rules.is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_field_facts_backed",
                   fields && fields->is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_relation_facts_backed",
                   relations && relations->is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_memory_state_facts_backed",
                   memory_state_facts && memory_state_facts->is_backed());
    span.attribute("class_recovery.query_index_spill.authoritative_context_facts_backed",
                   contexts && contexts->is_backed());
    span.attribute("class_recovery.query_index_spill.mapped_bytes",
                   detail::telemetry_count(file.value()->size_bytes()));
    span.attribute("class_recovery.query_index_spill.copied_bytes", detail::telemetry_count(copied_bytes));
    span.attribute("class_recovery.query_index_spill.resident_vector_capacity_after_bytes", std::int64_t{0});
    span.attribute("class_recovery.query_index_spill.working_set_policy", "os_managed_file_mapping_not_hard_rss_cap");
    telemetry::log(telemetry::Severity::info, "class_recovery",
                   "Moved fixed-layout semantic rows to a temporary file-backed mapping",
                   std::array{telemetry::Field{"row_count", detail::telemetry_count(total_rows)},
                              telemetry::Field{"resident_capacity_bytes_before",
                                               detail::telemetry_count(resident_capacity_bytes)},
                              telemetry::Field{"mapped_bytes", detail::telemetry_count(file.value()->size_bytes())},
                              telemetry::Field{"backing", "temporary_file_mapping_os_paged"}});
    span.result("spilled");
    return static_cast<std::uint64_t>(file.value()->size_bytes());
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

} // namespace recode::services::class_recovery

