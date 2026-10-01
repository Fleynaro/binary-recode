export module recode.runtime.rpc.service.source.generated_global_symbol;

import std;

export namespace recode::runtime::rpc::service::source {

/// Holds one global identity, selected name, type, address space, address, and storage size for source artifacts.
/// The stable identity is independent of its display name and is shared by every referencing function.
struct GeneratedGlobalSymbol final {
    std::string id;
    std::string name;
    std::string type_id;
    std::string space;
    std::uint64_t address{};
    std::uint32_t size{};
};

} // namespace recode::runtime::rpc::service::source
