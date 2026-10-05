// Module purpose: This module defines width-aware integer and bit-vector values used by machine-level analysis. Keeping
// this vocabulary in core lets services and persistence exchange the same meaning without coupling values to project
// lifecycle or native implementations.
export module recode.core.scalar;

import std;
import recode.core.address;

export namespace recode::core {

/// Preserves integer width and semantic interpretation for decoded operands.
struct Scalar {
    /// Unsigned bit pattern of the scalar value before signed interpretation.
    std::uint64_t value{};
    /// Width of the scalar value, in bits.
    std::uint32_t bit_width{};
    /// Whether the scalar is interpreted as a signed integer.
    bool signed_value{};
    /// Whether the scalar represents an address.
    bool address_value{};
    /// Whether relocation has been applied to the scalar value.
    bool relocated{};

    /// Compares scalar value and interpretation metadata.
    friend bool operator==(const Scalar&, const Scalar&) = default;
};

} // namespace recode::core
