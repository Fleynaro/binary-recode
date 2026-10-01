export module recode.runtime.rpc.service.listing_row;

import recode.core;
import std;

export namespace recode::runtime::rpc::service {

namespace core = recode::core;

/// Identifies one presentation row by indexes into the current canonical snapshots.
struct ListingRow final {
    bool function_header{};
    std::size_t instruction_index{};
    std::size_t function_index{};
    bool data_row{};
    std::size_t symbol_index{};
};

/// Resolves one indexed row to its canonical address using the borrowed project snapshots.
/// @param row Presentation row whose indexes refer to the supplied snapshots.
/// @param functions Canonical functions retained for the current listing version.
/// @param instructions Canonical instructions retained for the current listing version.
/// @param symbols Canonical symbols retained for the current listing version.
/// @pre Every selected row index is in range, and a data row references a symbol with an address.
/// @return The function entry, symbol address, or instruction address represented by the row.
[[nodiscard]] inline core::Address listing_row_address(const ListingRow& row,
                                                       const std::vector<core::FunctionSnapshot>& functions,
                                                       const std::vector<core::Instruction>& instructions,
                                                       const std::vector<core::Symbol>& symbols) {
    if (row.function_header)
        return functions[row.function_index].key.entry;
    if (row.data_row)
        return *symbols[row.symbol_index].address;
    return instructions[row.instruction_index].key.address;
}

} // namespace recode::runtime::rpc::service
