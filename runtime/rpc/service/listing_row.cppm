// Module purpose: This module defines the complete listing-row value and shared address projection over borrowed
// function, instruction, and symbol snapshots.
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
    std::size_t function_index{};
    /// Symbol index recorded for data rows; unused for other row kinds.
    std::size_t symbol_index{};
    /// Memory-region index for segment headers, or the sentinel when this row is not a segment header.
    std::uint32_t memory_region_index{no_memory_region_index};
    /// Whether this row is a function header.
    bool function_header{};
    /// Whether this row represents projected data rather than an instruction.
    bool data_row{};
};

// Keep the hot million-row projection compact: segment identity uses one narrow index instead of an embedded region.
static_assert(sizeof(ListingRow) <= 32U, "Listing rows must remain within the bounded 32-byte layout");

/// Resolves one indexed row to its canonical address using the borrowed project snapshots.
/// @param row Presentation row whose indexes refer to the supplied snapshots.
/// @param functions Canonical functions retained for the current listing version.
/// @param instructions Canonical instructions retained for the current listing version.
/// @param symbols Canonical symbols retained for the current listing version.
/// @param memory_regions Canonical mapped regions retained for the current listing version.
/// @pre The selected index is in range for its row kind; data rows reference addressed symbols and segment rows reference mapped regions.
/// @return The segment start, function entry, symbol address, or instruction address represented by the row.
[[nodiscard]] inline core::Address listing_row_address(const ListingRow& row,
                                                       const std::vector<core::FunctionSnapshot>& functions,
                                                       const std::vector<core::Instruction>& instructions,
                                                       const std::vector<core::Symbol>& symbols,
                                                       const std::vector<core::MemoryRegion>& memory_regions) {
    if (row.memory_region_index != ListingRow::no_memory_region_index)
        return memory_regions[row.memory_region_index].range.start;
    if (row.function_header)
        return functions[row.function_index].key.entry;
    if (row.data_row)
        return *symbols[row.symbol_index].address;
    return instructions[row.instruction_index].key.address;
}

} // namespace recode::runtime::rpc::service
