// Module purpose: This module provides a compact, processor-independent C++ description API for Low P-Code operations.
// It builds the same validated domain records consumed by decoder and decompiler provider boundaries, so hand-authored
// semantics can be reused without depending on Sleigh or a service implementation.
export module recode.core.low_pcode;

import std;
import recode.core.address_space;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;

export namespace recode::core::low_pcode {

/// Creates one register-space varnode for concise hand-authored Low P-Code.
/// @param offset Byte offset of the register within the named register space.
/// @param size Width of the varnode in bytes; it must be non-zero when submitted to a provider.
/// @param space Register-space name resolved by the target architecture; defaults to `register`.
/// @return A canonical storage location suitable for an operation destination or input.
[[nodiscard]] inline StorageLocation reg(std::uint64_t offset, std::uint32_t size,
                                         std::string_view space = "register") {
    return StorageLocation{std::string(space), offset, size};
}

/// Creates one unique-space temporary varnode.
/// @param offset Byte offset allocated to the temporary in the unique space.
/// @param size Width of the temporary in bytes; it must be non-zero when submitted to a provider.
/// @return A canonical unique-space storage location.
[[nodiscard]] inline StorageLocation unique(std::uint64_t offset, std::uint32_t size) {
    return StorageLocation{"unique", offset, size};
}

/// Creates one constant-space varnode whose offset carries the immediate value.
/// @param value Unsigned bit pattern represented by the constant varnode.
/// @param size Width of the encoded constant in bytes; it must be non-zero when submitted to a provider.
/// @return A canonical constant-space storage location.
[[nodiscard]] inline StorageLocation constant(std::uint64_t value, std::uint32_t size) {
    return StorageLocation{"const", value, size};
}

/// Creates a varnode in an explicitly named address space.
/// @param space Stable address-space name supplied by the target architecture.
/// @param offset Byte offset or constant value, according to the selected space.
/// @param size Width of the varnode in bytes; it must be non-zero when submitted to a provider.
/// @return A canonical storage location in `space`.
[[nodiscard]] inline StorageLocation varnode(std::string_view space, std::uint64_t offset, std::uint32_t size) {
    return StorageLocation{std::string(space), offset, size};
}

/// Builds a named one-input operation with an output varnode.
class UnaryOutputOperator final {
public:
    /// Binds this callable wrapper to one canonical opcode.
    /// @param operation_opcode Opcode emitted by calls to this wrapper.
    explicit constexpr UnaryOutputOperator(PcodeOpcode operation_opcode) : opcode_(operation_opcode) {}

    /// Emits one operation that transforms a single input into a destination value.
    /// @param destination Output varnode written by the operation.
    /// @param input Input varnode consumed by the operation.
    /// @return The canonical p-code operation in destination/input form.
    [[nodiscard]] PcodeOp operator()(StorageLocation destination, StorageLocation input) const {
        return PcodeOp{opcode_, std::move(destination), {std::move(input)}};
    }

private:
    /// Opcode retained by this lightweight callable so the listing uses a named operation.
    PcodeOpcode opcode_;
};

/// Builds a named two-input operation with an output varnode.
class BinaryOutputOperator final {
public:
    /// Binds this callable wrapper to one canonical opcode.
    /// @param operation_opcode Opcode emitted by calls to this wrapper.
    explicit constexpr BinaryOutputOperator(PcodeOpcode operation_opcode) : opcode_(operation_opcode) {}

    /// Emits one operation that combines two input varnodes into a destination value.
    /// @param destination Output varnode written by the operation.
    /// @param left First input varnode, preserving Low P-Code operand order.
    /// @param right Second input varnode, preserving Low P-Code operand order.
    /// @return The canonical p-code operation in destination/left/right form.
    [[nodiscard]] PcodeOp operator()(StorageLocation destination, StorageLocation left, StorageLocation right) const {
        return PcodeOp{opcode_, std::move(destination), {std::move(left), std::move(right)}};
    }

private:
    /// Opcode retained by this lightweight callable so the listing uses a named operation.
    PcodeOpcode opcode_;
};

/// Builds a named operation with inputs and no output varnode.
class NoOutputOperator final {
public:
    /// Binds this callable wrapper to one canonical opcode.
    /// @param operation_opcode Opcode emitted by calls to this wrapper.
    explicit constexpr NoOutputOperator(PcodeOpcode operation_opcode) : opcode_(operation_opcode) {}

    /// Emits a no-output operation with one input varnode.
    /// @param input Input varnode consumed by the operation.
    /// @return The canonical p-code operation with no destination.
    [[nodiscard]] PcodeOp operator()(StorageLocation input) const {
        return PcodeOp{opcode_, std::nullopt, {std::move(input)}};
    }

    /// Emits a no-output operation with a caller-selected number of input varnodes.
    /// @param inputs Ordered varnodes consumed by the operation; opcode arity is validated by the provider.
    /// @return The canonical p-code operation with no destination.
    [[nodiscard]] PcodeOp operator()(std::initializer_list<StorageLocation> inputs) const {
        return PcodeOp{opcode_, std::nullopt, std::vector<StorageLocation>(inputs.begin(), inputs.end())};
    }

private:
    /// Opcode retained by this lightweight callable so the listing uses a named operation.
    PcodeOpcode opcode_;
};

/// Builds an operation that combines any number of input varnodes into an output.
class VariadicOutputOperator final {
public:
    /// Binds this callable wrapper to one canonical opcode.
    /// @param operation_opcode Opcode emitted by calls to this wrapper.
    explicit constexpr VariadicOutputOperator(PcodeOpcode operation_opcode) : opcode_(operation_opcode) {}

    /// Emits an operation with a destination and ordered input varnodes.
    /// @param destination Output varnode written by the operation.
    /// @param inputs Ordered varnodes consumed by the operation; opcode arity is validated by the provider.
    /// @return The canonical p-code operation with the supplied destination and inputs.
    [[nodiscard]] PcodeOp operator()(StorageLocation destination, std::initializer_list<StorageLocation> inputs) const {
        return PcodeOp{opcode_, std::move(destination), std::vector<StorageLocation>(inputs.begin(), inputs.end())};
    }

private:
    /// Opcode retained by this lightweight callable so the listing uses a named operation.
    PcodeOpcode opcode_;
};

/// Builds a memory read while keeping the address-space selector outside the input list.
class LoadOperator final {
public:
    /// Emits Low P-Code LOAD using the canonical provider memory-space field.
    /// @param destination Output varnode receiving the loaded value.
    /// @param address Input varnode containing the effective address.
    /// @param memory_space Address space read by the operation, such as `ram`.
    /// @param volatile_access True when the read can observe external state outside the ordinary local chain.
    /// @param atomic_access True when access ordering is atomic but no concurrency model is available.
    /// @return A LOAD operation with one address input and explicit memory-space identity.
    [[nodiscard]] PcodeOp operator()(StorageLocation destination, StorageLocation address,
                                     std::string_view memory_space, bool volatile_access = false,
                                     bool atomic_access = false) const {
        return PcodeOp{PcodeOpcode::load, std::move(destination), {std::move(address)},
                       AddressSpaceId{std::string(memory_space)}, 0U, std::nullopt, volatile_access, atomic_access};
    }
};

/// Builds a memory write while keeping the address-space selector outside the input list.
class StoreOperator final {
public:
    /// Emits Low P-Code STORE using the canonical provider memory-space field.
    /// @param address Input varnode containing the effective address.
    /// @param value Input varnode whose bytes are written.
    /// @param memory_space Address space written by the operation, such as `ram`.
    /// @param volatile_access True when the write is externally observable or can be externally changed.
    /// @param atomic_access True when access ordering is atomic but no concurrency model is available.
    /// @return A STORE operation with address/value inputs and explicit memory-space identity.
    [[nodiscard]] PcodeOp operator()(StorageLocation address, StorageLocation value,
                                     std::string_view memory_space, bool volatile_access = false,
                                     bool atomic_access = false) const {
        return PcodeOp{PcodeOpcode::store,
                       std::nullopt,
                       {std::move(address), std::move(value)},
                       AddressSpaceId{std::string(memory_space)}, 0U, std::nullopt,
                       volatile_access, atomic_access};
    }
};

/// Builds a no-output operation that consumes two ordered input varnodes.
class BinaryNoOutputOperator final {
public:
    /// Binds this callable wrapper to one canonical opcode.
    /// @param operation_opcode Opcode emitted by calls to this wrapper.
    explicit constexpr BinaryNoOutputOperator(PcodeOpcode operation_opcode) : opcode_(operation_opcode) {}

    /// Emits a two-input operation with no destination, such as CBRANCH.
    /// @param first First input varnode, preserving Low P-Code operand order.
    /// @param second Second input varnode, preserving Low P-Code operand order.
    /// @return The canonical p-code operation with no destination.
    [[nodiscard]] PcodeOp operator()(StorageLocation first, StorageLocation second) const {
        return PcodeOp{opcode_, std::nullopt, {std::move(first), std::move(second)}};
    }

private:
    /// Opcode retained by this lightweight callable so the listing uses a named operation.
    PcodeOpcode opcode_;
};

/// Builds any operation whose exact arity is not represented by a named wrapper.
/// @param opcode Canonical Low P-Code opcode to emit.
/// @param output Optional destination varnode; omit it for operations without output.
/// @param inputs Ordered input varnodes consumed by the operation.
/// @param memory_space Optional address space for LOAD or STORE operations.
/// @return A canonical p-code operation for provider-side validation and emission.
[[nodiscard]] inline PcodeOp operation(PcodeOpcode opcode, std::optional<StorageLocation> output,
                                       std::initializer_list<StorageLocation> inputs,
                                       std::optional<AddressSpaceId> memory_space = std::nullopt) {
    return PcodeOp{opcode, std::move(output), std::vector<StorageLocation>(inputs.begin(), inputs.end()),
                   std::move(memory_space)};
}

/// Copies one value to a destination without changing its bit pattern.
inline constexpr UnaryOutputOperator COPY{PcodeOpcode::copy};
/// Zero-extends an integer input into a wider destination.
inline constexpr UnaryOutputOperator INT_ZEXT{PcodeOpcode::int_zext};
/// Sign-extends an integer input into a wider destination.
inline constexpr UnaryOutputOperator INT_SEXT{PcodeOpcode::int_sext};
/// Computes two's complement of one integer input.
inline constexpr UnaryOutputOperator INT_2COMP{PcodeOpcode::int_two_comp};
/// Negates every bit of one integer input.
inline constexpr UnaryOutputOperator INT_NEGATE{PcodeOpcode::int_negate};
/// Negates a one-byte boolean input.
inline constexpr UnaryOutputOperator BOOL_NEGATE{PcodeOpcode::bool_negate};
/// Applies floating-point negation to one input.
inline constexpr UnaryOutputOperator FLOAT_NEG{PcodeOpcode::float_neg};
/// Computes the absolute value of one floating-point input.
inline constexpr UnaryOutputOperator FLOAT_ABS{PcodeOpcode::float_abs};
/// Computes the square root of one floating-point input.
inline constexpr UnaryOutputOperator FLOAT_SQRT{PcodeOpcode::float_sqrt};
/// Converts an integer input to a floating-point destination.
inline constexpr UnaryOutputOperator INT2FLOAT{PcodeOpcode::float_int_to_float};
/// Converts a floating-point input to another floating-point width.
inline constexpr UnaryOutputOperator FLOAT2FLOAT{PcodeOpcode::float_float_to_float};
/// Truncates one floating-point input to an integer destination.
inline constexpr UnaryOutputOperator FLOAT_TRUNC{PcodeOpcode::float_trunc};
/// Counts set bits in one input value.
inline constexpr UnaryOutputOperator POPCOUNT{PcodeOpcode::popcount};
/// Counts leading zero bits in one input value.
inline constexpr UnaryOutputOperator LZCOUNT{PcodeOpcode::lzcount};

/// Adds two integer inputs.
inline constexpr BinaryOutputOperator INT_ADD{PcodeOpcode::int_add};
/// Subtracts the second integer input from the first.
inline constexpr BinaryOutputOperator INT_SUB{PcodeOpcode::int_sub};
/// Multiplies two integer inputs.
inline constexpr BinaryOutputOperator INT_MULT{PcodeOpcode::int_mult};
/// Divides two unsigned integer inputs.
inline constexpr BinaryOutputOperator INT_DIV{PcodeOpcode::int_div};
/// Divides two signed integer inputs.
inline constexpr BinaryOutputOperator INT_SDIV{PcodeOpcode::int_sdiv};
/// Computes the unsigned remainder of two integer inputs.
inline constexpr BinaryOutputOperator INT_REM{PcodeOpcode::int_rem};
/// Computes the signed remainder of two integer inputs.
inline constexpr BinaryOutputOperator INT_SREM{PcodeOpcode::int_srem};
/// Compares two integer inputs for equality.
inline constexpr BinaryOutputOperator INT_EQUAL{PcodeOpcode::int_equal};
/// Compares two integer inputs for inequality.
inline constexpr BinaryOutputOperator INT_NOTEQUAL{PcodeOpcode::int_not_equal};
/// Compares two integer inputs using unsigned less-than ordering.
inline constexpr BinaryOutputOperator INT_LESS{PcodeOpcode::int_less};
/// Compares two integer inputs using unsigned less-than-or-equal ordering.
inline constexpr BinaryOutputOperator INT_LESSEQUAL{PcodeOpcode::int_less_equal};
/// Compares two integer inputs using signed less-than ordering.
inline constexpr BinaryOutputOperator INT_SLESS{PcodeOpcode::int_sless};
/// Compares two integer inputs using signed less-than-or-equal ordering.
inline constexpr BinaryOutputOperator INT_SLESSEQUAL{PcodeOpcode::int_sless_equal};
/// Computes the bitwise exclusive-or of two integer inputs.
inline constexpr BinaryOutputOperator INT_XOR{PcodeOpcode::int_xor};
/// Computes the bitwise and of two integer inputs.
inline constexpr BinaryOutputOperator INT_AND{PcodeOpcode::int_and};
/// Computes the bitwise or of two integer inputs.
inline constexpr BinaryOutputOperator INT_OR{PcodeOpcode::int_or};
/// Shifts an integer left by the second input's bit count.
inline constexpr BinaryOutputOperator INT_LEFT{PcodeOpcode::int_left};
/// Shifts an integer right with zero fill.
inline constexpr BinaryOutputOperator INT_RIGHT{PcodeOpcode::int_right};
/// Shifts an integer right while preserving its sign bit.
inline constexpr BinaryOutputOperator INT_SRIGHT{PcodeOpcode::int_sright};
/// Computes boolean exclusive-or of two inputs.
inline constexpr BinaryOutputOperator BOOL_XOR{PcodeOpcode::bool_xor};
/// Computes boolean conjunction of two inputs.
inline constexpr BinaryOutputOperator BOOL_AND{PcodeOpcode::bool_and};
/// Computes boolean disjunction of two inputs.
inline constexpr BinaryOutputOperator BOOL_OR{PcodeOpcode::bool_or};
/// Compares two floating-point inputs for equality.
inline constexpr BinaryOutputOperator FLOAT_EQUAL{PcodeOpcode::float_equal};
/// Compares two floating-point inputs for inequality.
inline constexpr BinaryOutputOperator FLOAT_NOTEQUAL{PcodeOpcode::float_not_equal};
/// Compares two floating-point inputs using less-than ordering.
inline constexpr BinaryOutputOperator FLOAT_LESS{PcodeOpcode::float_less};
/// Compares two floating-point inputs using less-than-or-equal ordering.
inline constexpr BinaryOutputOperator FLOAT_LESSEQUAL{PcodeOpcode::float_less_equal};
/// Adds two floating-point inputs.
inline constexpr BinaryOutputOperator FLOAT_ADD{PcodeOpcode::float_add};
/// Divides two floating-point inputs.
inline constexpr BinaryOutputOperator FLOAT_DIV{PcodeOpcode::float_div};
/// Multiplies two floating-point inputs.
inline constexpr BinaryOutputOperator FLOAT_MULT{PcodeOpcode::float_mult};
/// Subtracts the second floating-point input from the first.
inline constexpr BinaryOutputOperator FLOAT_SUB{PcodeOpcode::float_sub};
/// Adds a scaled index to a pointer value.
inline constexpr VariadicOutputOperator PTRADD{PcodeOpcode::ptradd};
/// Adds an offset to a pointer value.
inline constexpr BinaryOutputOperator PTRSUB{PcodeOpcode::ptrsub};
/// Concatenates its ordered inputs into a wider output.
inline constexpr BinaryOutputOperator PIECE{PcodeOpcode::piece};
/// Extracts a subpiece using the byte offset encoded by its second input.
inline constexpr BinaryOutputOperator SUBPIECE{PcodeOpcode::subpiece};
/// Selects one of the incoming values at a control-flow merge point.
inline constexpr VariadicOutputOperator MULTIEQUAL{PcodeOpcode::multiequal};
/// Preserves an otherwise indirect value through a control-flow boundary.
inline constexpr UnaryOutputOperator INDIRECT{PcodeOpcode::indirect};
/// Reads a value from the selected memory space.
inline constexpr LoadOperator LOAD{};
/// Writes a value to the selected memory space.
inline constexpr StoreOperator STORE{};
/// Unconditionally transfers control to the input target.
inline constexpr NoOutputOperator BRANCH{PcodeOpcode::branch};
/// Transfers control to a target held in a varnode.
inline constexpr NoOutputOperator BRANCHIND{PcodeOpcode::branch_ind};
/// Returns from the current function using the supplied return-target input.
inline constexpr NoOutputOperator RETURN{PcodeOpcode::return_op};
/// Transfers control to the first input when the second input is true.
inline constexpr BinaryNoOutputOperator CBRANCH{PcodeOpcode::cbranch};

} // namespace recode::core::low_pcode
