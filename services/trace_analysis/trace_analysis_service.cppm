// Module purpose: Provider-independent trace statistics analysis and Boolean set operations. The only trace input is a
// concurrent stream of raw instruction-address batches from the contract; this module owns all mapping and counting.
export module recode.service.trace_analysis;

import std;
import recode.core.trace_analysis;
import recode.core.contracts.operation;
import recode.core.contracts.project_query;
import recode.core.contracts.trace_analysis;
import recode.core.diagnostics;

export namespace recode::services::trace_analysis {

namespace core = recode::core;
namespace contracts = recode::core::contracts;

/// Builds the provider-neutral trace request from bounded pages of one immutable project query.
/// @param trace Finalized trace path selected for analysis.
/// @param image_path Original executable path used by the trace provider for module matching.
/// @param image_sha256 Stable SHA-256 identity of the loaded primary binary.
/// @param preferred_image_base Static image base used to convert project addresses into RVAs.
/// @param query Pinned project model whose function, block, and executable-region rows define the catalogs.
/// @param context Cancellation and operation identity observed between bounded query pages.
/// @return Sorted-independent RVA catalogs and half-open executable ranges, or a query/model diagnostic.
[[nodiscard]] inline core::Result<core::TraceAnalysisRequest> make_trace_analysis_request(
    std::filesystem::path trace, std::filesystem::path image_path, std::string image_sha256,
    std::uint64_t preferred_image_base, const contracts::IProjectQuery& query,
    const contracts::OperationContext& context) {
    const bool valid_digest = image_sha256.size() == 64U && std::ranges::all_of(image_sha256, [](char character) {
        return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
    });
    if (trace.empty() || image_path.empty() || preferred_image_base == 0U || !valid_digest)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Trace catalog preparation requires trace, image, base, and SHA-256 inputs"));

    core::TraceAnalysisRequest request;
    request.trace = std::move(trace);
    request.image_path = std::move(image_path);
    request.image_sha256 = std::move(image_sha256);
    request.preferred_image_base = preferred_image_base;
    const auto page_size = contracts::maximum_project_model_enumeration_page_size;
    const auto collect_regions = [&]() -> core::Result<void> {
        using Kind = contracts::ProjectModelEnumerationKind;
        std::size_t offset{};
        std::optional<std::size_t> total;
        while (!total || offset < *total) {
            if (context.cancellation.stop_requested())
                return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                         "Trace catalog preparation was cancelled between region pages"));
            auto page = query.project_model_enumeration_page({Kind::memory_regions}, offset, page_size);
            if (!page)
                return std::unexpected(page.error());
            if (const auto valid = contracts::validate_project_model_enumeration_page(
                    *page, Kind::memory_regions, offset, page_size, total);
                !valid)
                return std::unexpected(valid.error());
            total = page->total_count;
            const auto* rows = std::get_if<std::vector<core::MemoryRegion>>(&page->rows);
            if (rows == nullptr)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Project query returned the wrong memory-region page family"));
            for (const auto& region : *rows) {
                if (region.provenance != "pe_loader" || !region.permissions.executable ||
                    region.range.start.space.name() != "ram" || region.range.end.space != region.range.start.space)
                    continue;
                if (region.range.start.offset < preferred_image_base ||
                    region.range.end.offset < region.range.start.offset ||
                    region.range.end.offset == std::numeric_limits<std::uint64_t>::max())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                             "Executable image region cannot be represented as an RVA interval"));
                request.executable_ranges.push_back(core::TraceImageRange{
                    region.range.start.offset - preferred_image_base,
                    region.range.end.offset + 1U - preferred_image_base});
            }
            offset += rows->size();
        }
        std::ranges::sort(request.executable_ranges, {}, &core::TraceImageRange::start_rva);
        for (std::size_t index{}; index < request.executable_ranges.size(); ++index)
            if (request.executable_ranges[index].start_rva >= request.executable_ranges[index].end_rva ||
                (index != 0U && request.executable_ranges[index].start_rva <
                                    request.executable_ranges[index - 1U].end_rva))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Executable PE regions overlap or have invalid bounds"));
        if (request.executable_ranges.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "The analyzed project has no executable image regions"));
        return {};
    };
    if (const auto regions = collect_regions(); !regions)
        return std::unexpected(regions.error());

    const auto is_executable_rva = [&request](std::uint64_t rva) {
        const auto found = std::upper_bound(
            request.executable_ranges.begin(), request.executable_ranges.end(), rva,
            [](std::uint64_t address, const core::TraceImageRange& range) { return address < range.start_rva; });
        return found != request.executable_ranges.begin() && rva < std::prev(found)->end_rva;
    };
    using Kind = contracts::ProjectModelEnumerationKind;
    std::size_t offset{};
    std::optional<std::size_t> total;
    while (!total || offset < *total) {
        if (context.cancellation.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Trace catalog preparation was cancelled between function pages"));
        auto page = query.project_model_enumeration_page({Kind::functions}, offset, page_size);
        if (!page)
            return std::unexpected(page.error());
        if (const auto valid = contracts::validate_project_model_enumeration_page(
                *page, Kind::functions, offset, page_size, total);
            !valid)
            return std::unexpected(valid.error());
        total = page->total_count;
        const auto* functions = std::get_if<std::vector<core::FunctionSnapshot>>(&page->rows);
        if (functions == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Project query returned the wrong function page family"));
        for (const auto& function : *functions) {
            const auto& entry = function.key.entry;
            if (function.external || entry.space.name() != "ram" || entry.offset < preferred_image_base)
                continue;
            const auto function_rva = entry.offset - preferred_image_base;
            if (!is_executable_rva(function_rva))
                continue;
            request.function_entry_rvas.push_back(function_rva);
            for (const auto& block : function.blocks) {
                std::optional<std::uint64_t> leader_rva;
                if (!block.instruction_starts.empty()) {
                    const auto first_instruction = block.instruction_starts.front();
                    if (first_instruction >= preferred_image_base)
                        leader_rva = first_instruction - preferred_image_base;
                } else if (!block.ranges.empty()) {
                    const auto& start = block.ranges.ranges().front().start;
                    if (start.space == entry.space && start.offset >= preferred_image_base)
                        leader_rva = start.offset - preferred_image_base;
                }
                if (leader_rva && is_executable_rva(*leader_rva))
                    request.basic_block_entry_rvas.push_back(*leader_rva);
            }
        }
        offset += functions->size();
    }
    return request;
}

namespace detail {

/// Page size used for a compact page-to-entry lookup table.
inline constexpr std::uint64_t trace_page_size = 4096U;
/// Maximum retained memory for the optional page-to-entry lookup table.
inline constexpr std::size_t trace_page_index_budget_bytes = 32U * 1024U * 1024U;
/// Hard batch ceiling accepted by the generic analysis service.
inline constexpr std::uint32_t trace_instruction_batch_limit = 65'536U;
/// Default batch size chosen to bound each provider worker's raw address buffer to 128 KiB.
inline constexpr std::uint32_t trace_instruction_batch_size = 16'384U;

/// Provides output-row ranges for one populated virtual-address page.
struct PageTargetRange {
    /// 4-KiB virtual-address page number.
    std::uint64_t page_number{};
    /// Half-open row range for function-entry targets.
    std::uint32_t function_begin{};
    std::uint32_t function_end{};
    /// Half-open row range for basic-block-entry targets.
    std::uint32_t block_begin{};
    std::uint32_t block_end{};
};
static_assert(sizeof(PageTargetRange) == 24U);

/// A validated executable interval in both the image-relative and trace address spaces.
struct NormalizedRange {
    /// Inclusive image-relative first address.
    std::uint64_t start_rva{};
    /// Exclusive image-relative end address.
    std::uint64_t end_rva{};
    /// Inclusive absolute virtual address in the trace.
    std::uint64_t start_address{};
    /// Exclusive absolute virtual address in the trace.
    std::uint64_t end_address{};
};

/// Validates a lowercase SHA-256 identity for a binary image.
/// @param value Candidate image identity.
/// @return True for exactly 64 lowercase hexadecimal characters.
[[nodiscard]] inline bool is_image_digest(std::string_view value) noexcept {
    return value.size() == 64U && std::ranges::all_of(value, [](char character) {
               return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
           });
}

/// Normalizes image-relative executable ranges and validates their conversion to trace virtual addresses.
/// @param request Analysis request whose image base and range list are validated.
/// @return Sorted, non-overlapping image and runtime ranges.
[[nodiscard]] inline core::Result<std::vector<NormalizedRange>>
normalize_ranges(const core::TraceAnalysisRequest& request, std::uint64_t image_base) {
    std::vector<core::TraceImageRange> ranges = request.executable_ranges;
    for (const auto& range : ranges)
        if (range.start_rva >= range.end_rva)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Executable trace ranges must be non-empty half-open intervals"));
    std::ranges::sort(ranges, {}, &core::TraceImageRange::start_rva);
    std::vector<core::TraceImageRange> merged;
    merged.reserve(ranges.size());
    for (const auto& range : ranges) {
        if (!merged.empty() && range.start_rva <= merged.back().end_rva)
            merged.back().end_rva = std::max(merged.back().end_rva, range.end_rva);
        else
            merged.push_back(range);
    }

    std::vector<NormalizedRange> result;
    result.reserve(merged.size());
    for (const auto& range : merged) {
        if (range.end_rva > std::numeric_limits<std::uint64_t>::max() - image_base)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Executable range overflows the trace image base"));
        result.push_back(NormalizedRange{range.start_rva, range.end_rva, image_base + range.start_rva,
                                         image_base + range.end_rva});
    }
    return result;
}

/// Reports whether an RVA lies in one of the normalized executable ranges.
/// @param rva Image-relative address to validate.
/// @param ranges Sorted, non-overlapping executable ranges.
[[nodiscard]] inline bool contains_rva(std::uint64_t rva, std::span<const NormalizedRange> ranges) noexcept {
    const auto next = std::upper_bound(ranges.begin(), ranges.end(), rva,
                                       [](std::uint64_t address, const NormalizedRange& range) {
                                           return address < range.start_rva;
                                       });
    if (next == ranges.begin())
        return false;
    const auto& range = *std::prev(next);
    return rva < range.end_rva;
}

/// Converts sorted unique RVA catalogs into zero-initialized output rows.
/// @param addresses Sorted image-relative entry addresses.
/// @return One output row per unique address with a count ready for concurrent atomic updates.
[[nodiscard]] inline std::vector<core::TraceInvocationCount>
make_rows(std::span<const std::uint64_t> addresses) {
    std::vector<core::TraceInvocationCount> rows;
    rows.reserve(addresses.size());
    for (const auto address : addresses)
        rows.push_back(core::TraceInvocationCount{address, 0U});
    return rows;
}

/// Returns the trace page for an image-relative target after applying the image load base.
[[nodiscard]] inline std::uint64_t target_page(std::uint64_t image_base, const core::TraceInvocationCount& entry) noexcept {
    return (image_base + entry.address) / trace_page_size;
}

/// Counts populated pages across the two sorted entry catalogs without allocating an index.
[[nodiscard]] inline std::size_t count_populated_pages(std::uint64_t image_base,
                                                        std::span<const core::TraceInvocationCount> functions,
                                                        std::span<const core::TraceInvocationCount> blocks) noexcept {
    std::size_t function_index{};
    std::size_t block_index{};
    std::size_t page_count{};
    while (function_index < functions.size() || block_index < blocks.size()) {
        const auto function_page = function_index < functions.size()
                                       ? target_page(image_base, functions[function_index])
                                       : std::numeric_limits<std::uint64_t>::max();
        const auto block_page = block_index < blocks.size() ? target_page(image_base, blocks[block_index])
                                                             : std::numeric_limits<std::uint64_t>::max();
        const auto page = std::min(function_page, block_page);
        ++page_count;
        while (function_index < functions.size() && target_page(image_base, functions[function_index]) == page)
            ++function_index;
        while (block_index < blocks.size() && target_page(image_base, blocks[block_index]) == page)
            ++block_index;
    }
    return page_count;
}

/// Builds a compact page-to-output-row index when it stays within the documented memory budget.
/// @param image_base Runtime image base shared by the RVA catalogs.
/// @param functions Sorted function-entry rows.
/// @param blocks Sorted BB-entry rows.
/// @return A sorted page index, or an empty index when binary search is the lower-memory choice.
[[nodiscard]] inline std::vector<PageTargetRange> build_page_index(
    std::uint64_t image_base, std::span<const core::TraceInvocationCount> functions,
    std::span<const core::TraceInvocationCount> blocks) {
    if (functions.size() > std::numeric_limits<std::uint32_t>::max() ||
        blocks.size() > std::numeric_limits<std::uint32_t>::max())
        return {};
    const auto page_count = count_populated_pages(image_base, functions, blocks);
    constexpr auto maximum_pages = trace_page_index_budget_bytes / sizeof(PageTargetRange);
    if (page_count == 0U || page_count > maximum_pages)
        return {};

    std::vector<PageTargetRange> index;
    index.reserve(page_count);
    std::size_t function_index{};
    std::size_t block_index{};
    while (function_index < functions.size() || block_index < blocks.size()) {
        const auto function_page = function_index < functions.size()
                                       ? target_page(image_base, functions[function_index])
                                       : std::numeric_limits<std::uint64_t>::max();
        const auto block_page = block_index < blocks.size() ? target_page(image_base, blocks[block_index])
                                                             : std::numeric_limits<std::uint64_t>::max();
        PageTargetRange page;
        page.page_number = std::min(function_page, block_page);
        page.function_begin = static_cast<std::uint32_t>(function_index);
        while (function_index < functions.size() && target_page(image_base, functions[function_index]) == page.page_number)
            ++function_index;
        page.function_end = static_cast<std::uint32_t>(function_index);
        page.block_begin = static_cast<std::uint32_t>(block_index);
        while (block_index < blocks.size() && target_page(image_base, blocks[block_index]) == page.page_number)
            ++block_index;
        page.block_end = static_cast<std::uint32_t>(block_index);
        index.push_back(page);
    }
    return index;
}

/// Finds one catalog row by runtime address and increments its call count atomically.
/// @param entries Mutable output rows sorted by RVA.
/// @param image_base Trace-specific image base.
/// @param address Executed runtime address supplied by the trace provider.
/// @param first Inclusive candidate row index.
/// @param last Exclusive candidate row index.
/// @return True if a row matched and its count did not overflow.
[[nodiscard]] inline bool increment_target(std::vector<core::TraceInvocationCount>& entries,
                                           std::uint64_t image_base, std::uint64_t address,
                                           std::size_t first, std::size_t last) noexcept {
    const auto begin = entries.begin() + static_cast<std::ptrdiff_t>(first);
    const auto end = entries.begin() + static_cast<std::ptrdiff_t>(last);
    const auto found = std::lower_bound(begin, end, address, [image_base](const auto& entry, std::uint64_t value) {
        return image_base + entry.address < value;
    });
    if (found == end || image_base + found->address != address)
        return true;
    std::atomic_ref<std::uint64_t> count(found->call_count);
    return count.fetch_add(1U, std::memory_order_relaxed) != std::numeric_limits<std::uint64_t>::max();
}

/// Finds and atomically increments a function or BB target using the optional page index.
[[nodiscard]] inline bool increment_from_catalog(std::vector<core::TraceInvocationCount>& entries,
                                                  std::uint64_t image_base, std::uint64_t address,
                                                  std::span<const PageTargetRange> page_index,
                                                  bool use_page_index, bool functions) noexcept {
    if (use_page_index) {
        const auto page_number = address / trace_page_size;
        const auto page = std::lower_bound(page_index.begin(), page_index.end(), page_number,
                                           [](const PageTargetRange& range, std::uint64_t value) {
                                               return range.page_number < value;
                                           });
        if (page == page_index.end() || page->page_number != page_number)
            return true;
        const auto first = functions ? page->function_begin : page->block_begin;
        const auto last = functions ? page->function_end : page->block_end;
        return increment_target(entries, image_base, address, first, last);
    }
    return increment_target(entries, image_base, address, 0U, entries.size());
}

/// Validates canonical address/count rows before a linear set operation.
[[nodiscard]] inline core::Result<void> validate_set(const core::TraceInvocationStatistics& statistics) {
    if (!is_image_digest(statistics.image_sha256))
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Invocation sets require a lowercase SHA-256 image identity"));
    std::uint64_t previous{};
    bool has_previous = false;
    for (const auto& entry : statistics.entries) {
        if (entry.call_count == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Invocation sets cannot contain zero-count rows"));
        if (has_previous && entry.address <= previous)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Invocation set addresses must be strictly increasing"));
        previous = entry.address;
        has_previous = true;
    }
    return {};
}

enum class MergeKind : std::uint8_t { difference, intersection, union_set };

/// Merges two canonical address sets while retaining the operation's explicit count semantics.
[[nodiscard]] inline core::Result<core::TraceInvocationStatistics>
merge_sets(const core::TraceInvocationStatistics& left, const core::TraceInvocationStatistics& right,
           MergeKind kind) {
    if (auto valid = validate_set(left); !valid)
        return std::unexpected(valid.error());
    if (auto valid = validate_set(right); !valid)
        return std::unexpected(valid.error());
    if (left.image_sha256 != right.image_sha256)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                 "Invocation sets from different binary images cannot be combined"));

    core::TraceInvocationStatistics result;
    result.image_sha256 = left.image_sha256;
    if (kind == MergeKind::difference)
        result.entries.reserve(left.entries.size());
    else if (kind == MergeKind::intersection)
        result.entries.reserve(std::min(left.entries.size(), right.entries.size()));
    else {
        if (right.entries.size() > result.entries.max_size() - left.entries.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Invocation-set union exceeds the container size limit"));
        result.entries.reserve(left.entries.size() + right.entries.size());
    }

    std::size_t left_index{};
    std::size_t right_index{};
    while (left_index < left.entries.size() || right_index < right.entries.size()) {
        const bool have_left = left_index < left.entries.size();
        const bool have_right = right_index < right.entries.size();
        if (have_left && have_right && left.entries[left_index].address == right.entries[right_index].address) {
            if (kind == MergeKind::intersection)
                result.entries.push_back(left.entries[left_index]);
            else if (kind == MergeKind::union_set) {
                auto entry = left.entries[left_index];
                entry.call_count = std::max(entry.call_count, right.entries[right_index].call_count);
                result.entries.push_back(entry);
            }
            ++left_index;
            ++right_index;
            continue;
        }
        if (have_left && (!have_right || left.entries[left_index].address < right.entries[right_index].address)) {
            if (kind != MergeKind::intersection)
                result.entries.push_back(left.entries[left_index]);
            ++left_index;
            continue;
        }
        if (kind == MergeKind::union_set)
            result.entries.push_back(right.entries[right_index]);
        ++right_index;
    }
    return result;
}

/// Receives provider batches concurrently and updates only matching prebuilt catalog rows.
class AnalysisBatchSink final : public contracts::ITraceInstructionBatchSink {
public:
    AnalysisBatchSink(core::TraceAnalysisStatistics& statistics, std::uint64_t image_base,
                      std::span<const PageTargetRange> page_index, bool use_page_index,
                      const contracts::OperationContext& context)
        : statistics_(statistics), image_base_(image_base), page_index_(page_index), use_page_index_(use_page_index),
          context_(context) {}

    [[nodiscard]] core::Result<void> on_batch(std::span<const std::uint64_t> instruction_addresses) override {
        const auto start = std::chrono::steady_clock::now();
        auto finish = [this, start] {
            const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
                                     std::chrono::steady_clock::now() - start)
                                     .count();
            if (elapsed > 0)
                aggregation_nanoseconds_.fetch_add(static_cast<std::uint64_t>(elapsed), std::memory_order_relaxed);
        };
        if (instruction_addresses.size() > trace_instruction_batch_limit) {
            finish();
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Trace provider exceeded the maximum instruction batch size"));
        }
        if (context_.cancellation.stop_requested()) {
            finish();
            return fail(core::Error::make(core::DiagnosticCode::cancelled,
                                          "Trace analysis was cancelled while consuming instruction events"));
        }
        const auto batch_size = static_cast<std::uint64_t>(instruction_addresses.size());
        const auto old_total = executed_instructions_.fetch_add(batch_size, std::memory_order_relaxed);
        if (old_total > std::numeric_limits<std::uint64_t>::max() - batch_size) {
            finish();
            return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                          "Trace instruction count exceeded uint64 capacity"));
        }
        for (const auto address : instruction_addresses) {
            if (!detail::increment_from_catalog(statistics_.functions.entries, image_base_, address, page_index_,
                                                use_page_index_, true) ||
                !detail::increment_from_catalog(statistics_.basic_blocks.entries, image_base_, address, page_index_,
                                                use_page_index_, false)) {
                finish();
                return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                              "Trace invocation count exceeded uint64 capacity"));
            }
        }
        finish();
        return {};
    }

    /// Returns the number of instruction addresses consumed across all worker batches.
    [[nodiscard]] std::uint64_t executed_instructions() const noexcept {
        return executed_instructions_.load(std::memory_order_relaxed);
    }

    /// Returns accumulated generic aggregation worker time in nanoseconds.
    [[nodiscard]] std::uint64_t aggregation_nanoseconds() const noexcept {
        return aggregation_nanoseconds_.load(std::memory_order_relaxed);
    }

    /// Returns the first batch diagnostic, if a provider ignored the requested early stop.
    [[nodiscard]] std::optional<core::Error> failure() const {
        std::scoped_lock lock{failure_mutex_};
        return failure_;
    }

private:
    /// Saves the first asynchronous batch error and returns it to the provider.
    [[nodiscard]] core::Result<void> fail(core::Error error) {
        std::scoped_lock lock{failure_mutex_};
        if (!failure_)
            failure_ = error;
        return std::unexpected(std::move(error));
    }

    core::TraceAnalysisStatistics& statistics_;
    std::uint64_t image_base_{};
    std::span<const PageTargetRange> page_index_;
    bool use_page_index_{};
    const contracts::OperationContext& context_;
    std::atomic<std::uint64_t> executed_instructions_{};
    std::atomic<std::uint64_t> aggregation_nanoseconds_{};
    mutable std::mutex failure_mutex_;
    std::optional<core::Error> failure_;
};

/// Removes rows that were not observed while retaining the address ordering of the catalog.
inline void remove_zero_rows(std::vector<core::TraceInvocationCount>& entries) {
    const auto first_zero = std::remove_if(entries.begin(), entries.end(), [](const auto& entry) {
        return entry.call_count == 0U;
    });
    entries.erase(first_zero, entries.end());
}

} // namespace detail

/// Implements provider-independent function and basic-block invocation analysis over a raw instruction stream.
class TraceAnalysisService final : public contracts::ITraceAnalyzer {
public:
    /// Creates an analyzer that consumes instruction events from the supplied provider.
    /// @param provider Format-specific source of executed instruction addresses.
    explicit TraceAnalysisService(contracts::ITraceInstructionProvider& provider) : provider_(provider) {}

    /// Maps streamed addresses to the requested function and BB entry catalogs, then returns canonical statistics.
    /// @param request Trace path, one image identity/base, executable ranges, and analyzed entry catalogs.
    /// @param context Stable operation identity and cancellation observation.
    /// @return Function/BB statistics and scan timings, or an input/provider/cancellation error.
    [[nodiscard]] core::Result<core::TraceAnalysisResult>
    analyze(core::TraceAnalysisRequest request, contracts::OperationContext context) override {
        if (!detail::is_image_digest(request.image_sha256))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Trace analysis requires a lowercase SHA-256 image identity"));
        if (request.trace.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Trace analysis requires a trace path"));
        if (request.image_path.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Trace analysis requires an image locator for module matching"));
        const auto aggregation_started = std::chrono::steady_clock::now();
        const auto runtime_image_base = provider_.resolve_image_base(
            contracts::TraceImageResolutionRequest{request.trace, request.image_path,
                                                   request.preferred_image_base}, context);
        if (!runtime_image_base)
            return std::unexpected(runtime_image_base.error());
        if (*runtime_image_base == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "Trace provider resolved an invalid zero image base"));
        auto ranges = detail::normalize_ranges(request, *runtime_image_base);
        if (!ranges)
            return std::unexpected(ranges.error());

        std::ranges::sort(request.function_entry_rvas);
        request.function_entry_rvas.erase(
            std::unique(request.function_entry_rvas.begin(), request.function_entry_rvas.end()),
            request.function_entry_rvas.end());
        std::ranges::sort(request.basic_block_entry_rvas);
        request.basic_block_entry_rvas.erase(
            std::unique(request.basic_block_entry_rvas.begin(), request.basic_block_entry_rvas.end()),
            request.basic_block_entry_rvas.end());
        for (const auto address : request.function_entry_rvas)
            if (!detail::contains_rva(address, *ranges) ||
                address > std::numeric_limits<std::uint64_t>::max() - *runtime_image_base)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "A function entry is outside the executable image ranges"));
        for (const auto address : request.basic_block_entry_rvas)
            if (!detail::contains_rva(address, *ranges) ||
                address > std::numeric_limits<std::uint64_t>::max() - *runtime_image_base)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "A basic-block entry is outside the executable image ranges"));
        if ((!request.function_entry_rvas.empty() || !request.basic_block_entry_rvas.empty()) && ranges->empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Non-empty trace catalogs require executable image ranges"));

        core::TraceAnalysisStatistics statistics{
            core::TraceInvocationStatistics{request.image_sha256,
                                            detail::make_rows(request.function_entry_rvas)},
            core::TraceInvocationStatistics{request.image_sha256,
                                            detail::make_rows(request.basic_block_entry_rvas)}};
        std::vector<std::uint64_t>().swap(request.function_entry_rvas);
        std::vector<std::uint64_t>().swap(request.basic_block_entry_rvas);

        if (statistics.functions.entries.empty() && statistics.basic_blocks.entries.empty()) {
            core::TraceAnalysisResult result;
            result.statistics = std::move(statistics);
            result.summary.timings.aggregation = std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now() - aggregation_started);
            return result;
        }

        const auto page_index = detail::build_page_index(*runtime_image_base, statistics.functions.entries,
                                                         statistics.basic_blocks.entries);
        const bool use_page_index = !page_index.empty();
        std::vector<contracts::TraceInstructionRange> provider_ranges;
        provider_ranges.reserve(ranges->size());
        for (const auto& range : *ranges)
            provider_ranges.push_back(contracts::TraceInstructionRange{range.start_address, range.end_address});
        std::vector<core::TraceImageRange>().swap(request.executable_ranges);

        contracts::TraceInstructionScanRequest scan_request{std::move(request.trace), std::move(provider_ranges),
                                                            detail::trace_instruction_batch_size};
        detail::AnalysisBatchSink sink{statistics, *runtime_image_base, page_index, use_page_index, context};
        const auto prepared_at = std::chrono::steady_clock::now();
        const auto provider_summary = provider_.enumerate(std::move(scan_request), context, sink);
        if (!provider_summary)
            return std::unexpected(provider_summary.error());
        if (const auto failure = sink.failure())
            return std::unexpected(*failure);
        if (provider_summary->executed_instructions != sink.executed_instructions())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "Trace provider instruction totals do not match delivered batches"));

        detail::remove_zero_rows(statistics.functions.entries);
        detail::remove_zero_rows(statistics.basic_blocks.entries);

        core::TraceAnalysisResult result;
        result.statistics = std::move(statistics);
        result.summary.executed_instructions = sink.executed_instructions();
        result.summary.analyzed_segments = provider_summary->analyzed_segments;
        result.summary.timings.trace_open = provider_summary->trace_open;
        result.summary.timings.replay = provider_summary->replay;
        const auto preparation_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(prepared_at - aggregation_started);
        const auto aggregation_ns = sink.aggregation_nanoseconds();
        result.summary.timings.aggregation = preparation_ns + std::chrono::nanoseconds{aggregation_ns};
        return result;
    }

private:
    /// Non-owning provider reference; the composition root controls provider lifetime.
    contracts::ITraceInstructionProvider& provider_;
};

/// Returns addresses present in A and absent from B, preserving A's counts.
[[nodiscard]] inline core::Result<core::TraceInvocationStatistics>
difference(const core::TraceInvocationStatistics& left, const core::TraceInvocationStatistics& right) {
    return detail::merge_sets(left, right, detail::MergeKind::difference);
}

/// Returns addresses present in both A and B, preserving A's counts.
[[nodiscard]] inline core::Result<core::TraceInvocationStatistics>
intersection(const core::TraceInvocationStatistics& left, const core::TraceInvocationStatistics& right) {
    return detail::merge_sets(left, right, detail::MergeKind::intersection);
}

/// Returns addresses present in either input, using the larger count for an address present in both.
[[nodiscard]] inline core::Result<core::TraceInvocationStatistics>
set_union(const core::TraceInvocationStatistics& left, const core::TraceInvocationStatistics& right) {
    return detail::merge_sets(left, right, detail::MergeKind::union_set);
}

} // namespace recode::services::trace_analysis
