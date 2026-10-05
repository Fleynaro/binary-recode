// Module purpose: This module defines decoded instruction operand values shared across architecture adapters. Keeping
// this vocabulary in core lets services and persistence exchange the same meaning without coupling values to project
// lifecycle or native implementations.
export module recode.core.operand;

import std;
import recode.core.address;
import recode.core.scalar;
import recode.core.storage_location;

export namespace recode::core {

/// Classifies one decoded operand.
enum class OperandKind : std::uint8_t { unknown, register_value, immediate, memory, address };

/// Retains the scalar/register/address objects used by FID and listing clients.
struct OperandObject {
    enum class Kind : std::uint8_t { scalar, register_value, address };
    /// Kind discriminator for the represented value.
    Kind kind{Kind::scalar};
    /// Signed scalar value represented by the operand, when available.
    std::int64_t value{};
    /// Whether the operand refers to the complete scalar value.
    bool whole_scalar{};
    /// Whether the scalar should be interpreted as an address.
    bool address_scalar{};
    /// Whether relocation has been applied to the operand value.
    bool relocated{};
};

/// Describes one instruction operand and its exact byte mask.
struct InstructionOperand {
    /// Text content represented by this value.
    std::string text;
    /// Kind discriminator for the represented value.
    OperandKind kind{OperandKind::unknown};
    /// Scalar data value represented by the object.
    std::optional<Scalar> scalar;
    /// Program address associated with this value.
    std::optional<Address> address;
    /// Register contents captured from the target thread.
    std::optional<RegisterDescriptor> register_value;
    /// Bit mask that selects the meaningful bits in the value.
    std::vector<std::uint8_t> value_mask;
    /// Projected data objects visible in the selected range.
    std::vector<OperandObject> objects;
};

} // namespace recode::core
