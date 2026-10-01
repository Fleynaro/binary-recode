export module recode.runtime.rpc.service.listing_row;

import std;

export namespace recode::runtime::rpc::service {

/// Identifies one presentation row by indexes into the current canonical snapshots.
struct ListingRow final {
    bool function_header{};
    std::size_t instruction_index{};
    std::size_t function_index{};
    bool data_row{};
    std::size_t symbol_index{};
};

} // namespace recode::runtime::rpc::service
