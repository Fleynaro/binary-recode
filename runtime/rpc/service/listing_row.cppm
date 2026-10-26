// Module purpose: This module defines compact stored listing rows, lazy unknown-byte runs, and shared address
// projection over borrowed function, instruction, symbol, and PE-region snapshots. Unknown bytes remain run metadata
// here and are materialized only when a bounded RPC page asks for them.
export module recode.runtime.rpc.service.listing_row;

import recode.core;
import std;

export namespace recode::runtime::rpc::service {

namespace core = recode::core;

/// Identifies one presentation row by indexes into the current canonical snapshots.
struct ListingRow final {
    /// Sentinel that distinguishes ordinary rows from the small PE-region header set without enlarging every row.
    static constexpr std::uint32_t no_memory_region_index{std::numeric_limits<std::uint32_t>::max()};
    /// Instruction index recorded for instruction rows; unused for headers and data rows.
    std::size_t instruction_index{};
    /// Function index recorded for function-header rows; unused for other row kinds.
    std::size_t function_index{std::numeric_limits<std::size_t>::max()};
    /// Symbol index recorded for data rows; unused for other row kinds.
    std::size_t symbol_index{};
    /// Memory-region index for segment headers, or the sentinel when this row is not a segment header.
    std::uint32_t memory_region_index{no_memory_region_index};
    /// Whether this row is a function header.
    bool function_header{};
    /// Whether this row represents projected data rather than an instruction.
    bool data_row{};
    /// Whether an instruction row's function index was resolved while the listing snapshot was built.
    bool function_owner_indexed{};
};

/// Describes an address-contiguous run whose individual byte rows are synthesized only for requested pages.
/// The narrow indexes keep sparse gaps affordable beside the existing million-row instruction projection.
struct ListingUnknownSpan final {
    /// Byte offset from the owning PE region start represented by the run.
    std::uint32_t start_delta{};
    /// Number of mapped bytes in this run; the PE image size limit keeps this below 2^32.
    std::uint32_t byte_count{};
    /// PE region index that supplies permissions and the run's address space.
    std::uint32_t memory_region_index{};
    /// Number of materialized listing descriptors ordered before this run.
    std::uint32_t physical_index{};
    /// Total expanded unknown-byte rows ordered before this run.
    std::uint32_t expanded_prefix_count{};
};

static_assert(sizeof(ListingUnknownSpan) <= 20U, "Unknown-byte run metadata must remain compact");

// Keep the hot million-row projection compact: segment identity uses one narrow index instead of an embedded region.
static_assert(sizeof(ListingRow) <= 32U, "Listing rows must remain within the bounded 32-byte layout");

/// Resolves one indexed row to a borrowed canonical address without copying its address-space name.
/// @param row Presentation row whose indexes refer to the supplied snapshots.
/// @param functions Canonical functions retained for the current listing version.
/// @param instructions Canonical instructions retained for the current listing version.
/// @param symbols Canonical symbols retained for the current listing version.
/// @param memory_regions Canonical mapped regions retained for the current listing version.
/// @pre The selected index is in range for its row kind; data rows reference addressed symbols and segment rows reference mapped regions.
/// @return A reference to the segment start, function entry, symbol address, or instruction address represented by the row.
[[nodiscard]] inline const core::Address& listing_row_address_ref(
    const ListingRow& row, const std::vector<core::FunctionSnapshot>& functions,
    const std::vector<core::Instruction>& instructions, const std::vector<core::Symbol>& symbols,
    const std::vector<core::MemoryRegion>& memory_regions) {
    if (row.memory_region_index != ListingRow::no_memory_region_index)
        return memory_regions[row.memory_region_index].range.start;
    if (row.function_header)
        return functions[row.function_index].key.entry;
    if (row.data_row)
        return *symbols[row.symbol_index].address;
    return instructions[row.instruction_index].key.address;
}

/// Resolves one indexed row to an owned address for callers that need to retain the value.
/// @param row Presentation row whose indexes refer to the supplied snapshots.
/// @param functions Canonical functions retained for the current listing version.
/// @param instructions Canonical instructions retained for the current listing version.
/// @param symbols Canonical symbols retained for the current listing version.
/// @param memory_regions Canonical mapped regions retained for the current listing version.
/// @pre The selected index is in range for its row kind; data rows reference addressed symbols and segment rows reference mapped regions.
/// @return A copy of the segment start, function entry, symbol address, or instruction address represented by the row.
[[nodiscard]] inline core::Address listing_row_address(const ListingRow& row,
                                                       const std::vector<core::FunctionSnapshot>& functions,
                                                       const std::vector<core::Instruction>& instructions,
                                                       const std::vector<core::Symbol>& symbols,
                                                       const std::vector<core::MemoryRegion>& memory_regions) {
    return listing_row_address_ref(row, functions, instructions, symbols, memory_regions);
}

} // namespace recode::runtime::rpc::service
