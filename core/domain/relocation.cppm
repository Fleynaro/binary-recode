export module recode.core.relocation;

import std;
import recode.core.address;

export namespace recode::core {

/// Represents loader-neutral relocation evidence.
struct Relocation {
    /// Target address or value affected by this operation.
    Address target;
    /// Width of the relocation field, in bytes.
    std::uint32_t width{};
    /// Type descriptor associated with the value.
    std::string type;
    /// Signed constant added when applying the relocation.
    std::int64_t addend{};
    /// Loader implementation used to materialize the binary.
    std::string source_loader;
};

} // namespace recode::core
