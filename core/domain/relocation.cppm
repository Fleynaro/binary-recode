// Module purpose: This module defines binary relocation facts that adjust addresses or values during image loading.
// Keeping this vocabulary in core lets services and persistence exchange the same meaning without coupling values to
// project lifecycle or native implementations.
export module recode.core.relocation;

import std;
import recode.core.address;

export namespace recode::core {

/// Represents loader-neutral relocation evidence.
struct Relocation {
    /// Target address or value affected by this operation.
    Address target;
    /// Width of the relocation field, in bytes; zero means the loader preserved a relocation whose extent is unknown.
    std::uint32_t width{};
    /// Type descriptor associated with the value.
    std::string type;
    /// Signed constant added when applying the relocation.
    std::int64_t addend{};
    /// Loader implementation used to materialize the binary.
    std::string source_loader;
};

} // namespace recode::core
