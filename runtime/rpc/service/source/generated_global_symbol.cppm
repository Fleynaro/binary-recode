// Module purpose: This module defines generated global-symbol source artifacts independently from generated function
// bodies.
export module recode.runtime.rpc.service.source.generated_global_symbol;

import std;

export namespace recode::runtime::rpc::service::source {

/// Holds one global identity, selected name, namespace, type, address space, address, and size for source artifacts.
/// The stable identity is independent of its display name and is shared by every referencing function.
struct GeneratedGlobalSymbol final {
    /// Stable generated-symbol identity shared by referencing functions.
    std::string id;
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Text representing the type ID in this generated global symbol.
    std::string type_id;
    /// Address-space identity that distinguishes this address from offsets in other spaces.
    std::string space;
    /// Program address associated with this value.
    std::uint64_t address{};
    /// Size of the represented object in bytes.
    std::uint32_t size{};
    /// Canonical namespace path retained separately so declarations can be emitted inside namespace blocks.
    std::string namespace_name;
};

} // namespace recode::runtime::rpc::service::source
