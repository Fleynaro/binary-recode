// Module purpose: This module evaluates the bounded Low-P-code operations needed to observe concrete memory
// addresses and values at one TTD instruction boundary. It is deliberately an instruction-local interpreter: TTD
// supplies machine state and memory, while Sleigh P-code defines each memory operation's meaning.
export module recode.service.debugger.win_ttd.analysis.trace_test_snapshot_interpreter;

import std;
import recode.core;

export namespace recode::services::debugger::win_ttd::analysis {

/// Identifies whether a concrete Low-P-code memory access reads or writes trace memory.
enum class SnapshotPcodeAccessKind : std::uint8_t {
    /// Reads bytes from the current trace position before the instruction executes.
    read = 1,
    /// Writes bytes computed by the current instruction to trace memory.
    write = 2,
};

/// Computes a bounded root-relative pointer offset without allowing wraparound to manufacture a valid object path.
/// @param base_offset Proven byte offset already associated with an argument-root object.
/// @param amount Unsigned constant displacement or PTRADD index.
/// @param scale Element scale applied to amount; one for byte arithmetic and a positive constant for PTRADD.
/// @param subtract True for subtraction; false for addition.
/// @param maximum_offset Maximum representable object-relative offset for this proof.
/// @return The checked object-relative offset, or an error for multiplication, addition, subtraction, or bound failure.
[[nodiscard]] inline std::expected<std::uint64_t, std::string>
checked_snapshot_pointer_offset(std::uint64_t base_offset, std::uint64_t amount, std::uint64_t scale, bool subtract,
                                std::uint64_t maximum_offset) {
    if (scale == 0U || amount > (std::numeric_limits<std::uint64_t>::max)() / scale)
        return std::unexpected(std::string{"Pointer displacement multiplication overflows or has a zero scale."});
    const auto displacement = amount * scale;
    if (subtract) {
        if (displacement > base_offset)
            return std::unexpected(std::string{"Pointer subtraction underflows its proven object root."});
        base_offset -= displacement;
    } else {
        if (displacement > (std::numeric_limits<std::uint64_t>::max)() - base_offset)
            return std::unexpected(std::string{"Pointer addition overflows its proven object root."});
        base_offset += displacement;
    }
    if (base_offset > maximum_offset)
        return std::unexpected(std::string{"Pointer displacement exceeds the bounded object extent."});
    return base_offset;
}

/// Stores one concrete effective address and its value observed while evaluating an instruction's P-code.
struct SnapshotPcodeMemoryAccess final {
    /// Whether the P-code operation reads or writes the addressed memory.
    SnapshotPcodeAccessKind kind{SnapshotPcodeAccessKind::read};
    /// Concrete guest address at the TTD callback boundary; callers must not serialize it.
    std::uint64_t address{};
    /// Bytes read from trace memory or computed as the instruction's pending store value.
    std::vector<std::uint8_t> bytes;
    /// Sequence index that ties this access to its exact Low-P-code operation for diagnostics.
    std::size_t operation_index{};
};

/// Explains why one instruction could not be interpreted far enough to identify its concrete memory accesses.
struct SnapshotPcodeInterpreterFailure final {
    /// Absolute instruction address used only in the bounded unsupported diagnostic.
    std::uint64_t instruction_address{};
    /// Sequence index of the unresolved P-code operation.
    std::size_t operation_index{};
    /// P-code operation whose input or semantics could not be resolved.
    recode::core::PcodeOpcode opcode{recode::core::PcodeOpcode::unknown};
    /// Short reason that never includes memory bytes or register contents.
    std::string reason;
};

namespace snapshot_interpreter_detail {

/// Recognizes architectural one- and multi-byte x86 NOPs even when the decoder omits their semantically empty p-code.
/// @param instruction_bytes Exact decoded bytes for one instruction.
/// @return True only for an encoding in the x86 NOP family, whose execution has no data or control effect.
[[nodiscard]] inline bool is_architectural_nop(std::span<const std::uint8_t> instruction_bytes) noexcept {
    if (instruction_bytes.size() == 1U && instruction_bytes.front() == 0x90U)
        return true;
    // MSVC aligns hot function bodies with the defined 0F 1F /0 multi-byte NOP family, often with a memory-shaped
    // ModRM operand such as `0F 1F 00`; execution does not read or write that apparent memory operand.
    return instruction_bytes.size() >= 3U && instruction_bytes[0U] == 0x0FU && instruction_bytes[1U] == 0x1FU &&
           (instruction_bytes[2U] & 0x38U) == 0U;
}

/// Decides whether a missing decoded instruction belongs to the selected path or an intentionally opaque callee.
/// @param in_selected_image True when the concrete PC is inside the selected target's loaded image.
/// @param has_decoded_instruction True when the analyzed instruction catalog contains this PC.
/// @param nested_call_depth Number of active opaque callee frames between the selected target and this PC.
/// @return True when an unmapped selected-image instruction makes the observed target path incomplete.
[[nodiscard]] inline bool unmapped_target_instruction_requires_rejection(bool in_selected_image,
                                                                         bool has_decoded_instruction,
                                                                         std::size_t nested_call_depth) noexcept {
    return in_selected_image && !has_decoded_instruction && nested_call_depth == 0U;
}

/// Decodes at most eight little-endian bytes into the bit-vector used by integer P-code operations.
[[nodiscard]] inline std::optional<std::uint64_t> scalar_bits(std::span<const std::uint8_t> bytes) {
    if (bytes.empty() || bytes.size() > sizeof(std::uint64_t))
        return std::nullopt;
    std::uint64_t bits{};
    for (std::size_t index = 0U; index < bytes.size(); ++index)
        bits |= static_cast<std::uint64_t>(bytes[index]) << (index * 8U);
    return bits;
}

/// Keeps scalar arithmetic within the exact output varnode width without shifting by 64 bits.
[[nodiscard]] inline std::uint64_t width_mask(std::uint32_t width) {
    return width >= sizeof(std::uint64_t) ? (std::numeric_limits<std::uint64_t>::max)()
                                          : (std::uint64_t{1U} << (width * 8U)) - 1U;
}

/// Encodes one scalar result using the P-code output width and the snapshot's little-endian byte order.
[[nodiscard]] inline std::vector<std::uint8_t> scalar_bytes(std::uint64_t value, std::uint32_t width) {
    std::vector<std::uint8_t> bytes(width);
    for (std::size_t index = 0U; index < bytes.size(); ++index)
        bytes[index] = index < sizeof(value) ? static_cast<std::uint8_t>(value >> (index * 8U)) : 0U;
    return bytes;
}

/// Sign-extends an encoded integer width into the host's signed comparison domain.
[[nodiscard]] inline std::int64_t signed_bits(std::uint64_t value, std::uint32_t width) {
    const auto bit_count = width * 8U;
    if (bit_count >= 64U)
        return std::bit_cast<std::int64_t>(value);
    const auto sign_bit = std::uint64_t{1U} << (bit_count - 1U);
    const auto extended = (value ^ sign_bit) - sign_bit;
    return std::bit_cast<std::int64_t>(extended);
}

/// Applies one supported scalar opcode after its inputs have been read from TTD or earlier P-code operations.
[[nodiscard]] inline std::optional<std::vector<std::uint8_t>>
evaluate_scalar(recode::core::PcodeOpcode opcode, std::span<const std::vector<std::uint8_t>> inputs,
                std::uint32_t output_width) {
    using recode::core::PcodeOpcode;
    if (output_width == 0U || output_width > sizeof(std::uint64_t) || inputs.empty())
        return std::nullopt;
    const auto first = scalar_bits(inputs[0]);
    if (!first)
        return std::nullopt;
    const auto second = inputs.size() >= 2U ? scalar_bits(inputs[1]) : std::nullopt;
    const auto mask = width_mask(output_width);
    std::uint64_t result{};
    switch (opcode) {
        case PcodeOpcode::copy:
        case PcodeOpcode::cast:
        case PcodeOpcode::int_zext:
            result = *first;
            break;
        case PcodeOpcode::int_sext:
            result = static_cast<std::uint64_t>(signed_bits(*first, static_cast<std::uint32_t>(inputs[0].size())));
            break;
        case PcodeOpcode::int_add:
        case PcodeOpcode::ptrsub:
            if (!second)
                return std::nullopt;
            result = *first + *second;
            break;
        case PcodeOpcode::int_sub:
            if (!second)
                return std::nullopt;
            result = *first - *second;
            break;
        case PcodeOpcode::int_mult:
            if (!second)
                return std::nullopt;
            result = *first * *second;
            break;
        case PcodeOpcode::int_carry:
            if (!second)
                return std::nullopt;
            result = (*first & mask) > mask - (*second & mask);
            break;
        case PcodeOpcode::int_scarry:
        case PcodeOpcode::int_sborrow: {
            if (!second)
                return std::nullopt;
            const auto left = *first & mask;
            const auto right = *second & mask;
            const auto sign = std::uint64_t{1U} << (output_width * 8U - 1U);
            const auto combined = opcode == PcodeOpcode::int_scarry ? left + right : left - right;
            result = opcode == PcodeOpcode::int_scarry ? ((~(left ^ right) & (left ^ combined) & sign) != 0U)
                                                       : (((left ^ right) & (left ^ combined) & sign) != 0U);
            break;
        }
        case PcodeOpcode::int_div:
        case PcodeOpcode::int_rem:
            if (!second || *second == 0U)
                return std::nullopt;
            result = opcode == PcodeOpcode::int_div ? *first / *second : *first % *second;
            break;
        case PcodeOpcode::int_sdiv:
        case PcodeOpcode::int_srem: {
            if (!second || *second == 0U)
                return std::nullopt;
            const auto left = signed_bits(*first, static_cast<std::uint32_t>(inputs[0].size()));
            const auto right = signed_bits(*second, static_cast<std::uint32_t>(inputs[1].size()));
            if (left == std::numeric_limits<std::int64_t>::min() && right == -1)
                return std::nullopt;
            result = static_cast<std::uint64_t>(opcode == PcodeOpcode::int_sdiv ? left / right : left % right);
            break;
        }
        case PcodeOpcode::popcount:
            result = static_cast<std::uint64_t>(std::popcount(*first));
            break;
        case PcodeOpcode::lzcount:
            if (inputs[0].empty() || inputs[0].size() > sizeof(std::uint64_t))
                return std::nullopt;
            result = static_cast<std::uint64_t>(
                std::countl_zero(*first) - (sizeof(std::uint64_t) * 8U - inputs[0].size() * 8U));
            break;
        case PcodeOpcode::ptradd: {
            if (inputs.size() != 3U)
                return std::nullopt;
            const auto scale = scalar_bits(inputs[2]);
            if (!second || !scale || *second != 0U && *scale > mask / *second)
                return std::nullopt;
            result = *first + *second * *scale;
            break;
        }
        case PcodeOpcode::int_and:
            if (!second)
                return std::nullopt;
            result = *first & *second;
            break;
        case PcodeOpcode::int_or:
            if (!second)
                return std::nullopt;
            result = *first | *second;
            break;
        case PcodeOpcode::int_xor:
            if (!second)
                return std::nullopt;
            result = *first ^ *second;
            break;
        case PcodeOpcode::int_left:
        case PcodeOpcode::int_right:
        case PcodeOpcode::int_sright: {
            if (!second)
                return std::nullopt;
            const auto bit_width = output_width * 8U;
            if (*second >= bit_width) {
                result = opcode == PcodeOpcode::int_sright &&
                                 signed_bits(*first, static_cast<std::uint32_t>(inputs[0].size())) < 0
                             ? mask
                             : 0U;
                break;
            }
            const auto shift = static_cast<unsigned>(*second);
            if (opcode == PcodeOpcode::int_left)
                result = *first << shift;
            else if (opcode == PcodeOpcode::int_right)
                result = *first >> shift;
            else
                result = static_cast<std::uint64_t>(signed_bits(*first, static_cast<std::uint32_t>(inputs[0].size())) >>
                                                    shift);
            break;
        }
        case PcodeOpcode::int_two_comp:
            result = 0U - *first;
            break;
        case PcodeOpcode::int_negate:
            result = ~*first;
            break;
        case PcodeOpcode::int_equal:
        case PcodeOpcode::int_not_equal:
        case PcodeOpcode::int_less:
        case PcodeOpcode::int_less_equal:
        case PcodeOpcode::int_sless:
        case PcodeOpcode::int_sless_equal:
            if (!second)
                return std::nullopt;
            if (opcode == PcodeOpcode::int_equal)
                result = *first == *second;
            else if (opcode == PcodeOpcode::int_not_equal)
                result = *first != *second;
            else if (opcode == PcodeOpcode::int_less)
                result = *first < *second;
            else if (opcode == PcodeOpcode::int_less_equal)
                result = *first <= *second;
            else if (opcode == PcodeOpcode::int_sless)
                result = signed_bits(*first, static_cast<std::uint32_t>(inputs[0].size())) <
                         signed_bits(*second, static_cast<std::uint32_t>(inputs[1].size()));
            else
                result = signed_bits(*first, static_cast<std::uint32_t>(inputs[0].size())) <=
                         signed_bits(*second, static_cast<std::uint32_t>(inputs[1].size()));
            break;
        case PcodeOpcode::bool_negate:
            result = *first == 0U;
            break;
        case PcodeOpcode::bool_xor:
        case PcodeOpcode::bool_and:
        case PcodeOpcode::bool_or:
            if (!second)
                return std::nullopt;
            if (opcode == PcodeOpcode::bool_xor)
                result = (*first != 0U) != (*second != 0U);
            else if (opcode == PcodeOpcode::bool_and)
                result = *first != 0U && *second != 0U;
            else
                result = *first != 0U || *second != 0U;
            break;
        case PcodeOpcode::float_equal:
        case PcodeOpcode::float_not_equal:
        case PcodeOpcode::float_less:
        case PcodeOpcode::float_less_equal:
        case PcodeOpcode::float_add:
        case PcodeOpcode::float_div:
        case PcodeOpcode::float_mult:
        case PcodeOpcode::float_sub: {
            if (!second || inputs[0].size() != inputs[1].size() ||
                (inputs[0].size() != sizeof(float) && inputs[0].size() != sizeof(double)))
                return std::nullopt;
            if (inputs[0].size() == sizeof(float)) {
                const auto left_bits = scalar_bits(inputs[0]);
                const auto right_bits = scalar_bits(inputs[1]);
                if (!left_bits || !right_bits)
                    return std::nullopt;
                const float left = std::bit_cast<float>(static_cast<std::uint32_t>(*left_bits));
                const float right = std::bit_cast<float>(static_cast<std::uint32_t>(*right_bits));
                if (opcode == PcodeOpcode::float_equal)
                    result = left == right;
                else if (opcode == PcodeOpcode::float_not_equal)
                    result = left != right;
                else if (opcode == PcodeOpcode::float_less)
                    result = left < right;
                else if (opcode == PcodeOpcode::float_less_equal)
                    result = left <= right;
                else {
                    const float value = opcode == PcodeOpcode::float_add   ? left + right
                                        : opcode == PcodeOpcode::float_div ? left / right
                                        : opcode == PcodeOpcode::float_mult ? left * right
                                                                           : left - right;
                    result = std::bit_cast<std::uint32_t>(value);
                }
            } else {
                const auto left_bits = scalar_bits(inputs[0]);
                const auto right_bits = scalar_bits(inputs[1]);
                if (!left_bits || !right_bits)
                    return std::nullopt;
                const double left = std::bit_cast<double>(*left_bits);
                const double right = std::bit_cast<double>(*right_bits);
                if (opcode == PcodeOpcode::float_equal)
                    result = left == right;
                else if (opcode == PcodeOpcode::float_not_equal)
                    result = left != right;
                else if (opcode == PcodeOpcode::float_less)
                    result = left < right;
                else if (opcode == PcodeOpcode::float_less_equal)
                    result = left <= right;
                else {
                    const double value = opcode == PcodeOpcode::float_add   ? left + right
                                         : opcode == PcodeOpcode::float_div ? left / right
                                         : opcode == PcodeOpcode::float_mult ? left * right
                                                                            : left - right;
                    result = std::bit_cast<std::uint64_t>(value);
                }
            }
            break;
        }
        case PcodeOpcode::float_neg:
        case PcodeOpcode::float_abs:
        case PcodeOpcode::float_sqrt:
        case PcodeOpcode::float_nan:
        case PcodeOpcode::float_float_to_float:
        case PcodeOpcode::float_int_to_float:
        case PcodeOpcode::float_trunc:
        case PcodeOpcode::float_ceil:
        case PcodeOpcode::float_floor:
        case PcodeOpcode::float_round: {
            if (inputs[0].empty() || inputs[0].size() > sizeof(std::uint64_t))
                return std::nullopt;
            const auto input_bits = scalar_bits(inputs[0]);
            if (!input_bits)
                return std::nullopt;
            const auto float_value = [&]() -> std::optional<double> {
                if (opcode == PcodeOpcode::float_int_to_float)
                    return static_cast<double>(signed_bits(*input_bits, static_cast<std::uint32_t>(inputs[0].size())));
                if (inputs[0].size() == sizeof(float))
                    return static_cast<double>(std::bit_cast<float>(static_cast<std::uint32_t>(*input_bits)));
                if (inputs[0].size() == sizeof(double))
                    return std::bit_cast<double>(*input_bits);
                return std::nullopt;
            }();
            if (!float_value)
                return std::nullopt;
            if (opcode == PcodeOpcode::float_nan) {
                result = std::isnan(*float_value);
                break;
            }
            if (opcode == PcodeOpcode::float_trunc) {
                const auto truncated = std::trunc(*float_value);
                if (!std::isfinite(truncated) || truncated < static_cast<double>(std::numeric_limits<std::int64_t>::min()) ||
                    truncated > static_cast<double>(std::numeric_limits<std::int64_t>::max()))
                    return std::nullopt;
                result = static_cast<std::uint64_t>(static_cast<std::int64_t>(truncated));
                break;
            }
            double value = *float_value;
            if (opcode == PcodeOpcode::float_neg)
                value = -value;
            else if (opcode == PcodeOpcode::float_abs)
                value = std::fabs(value);
            else if (opcode == PcodeOpcode::float_sqrt)
                value = std::sqrt(value);
            else if (opcode == PcodeOpcode::float_ceil)
                value = std::ceil(value);
            else if (opcode == PcodeOpcode::float_floor)
                value = std::floor(value);
            else if (opcode == PcodeOpcode::float_round)
                value = std::nearbyint(value);
            if (output_width == sizeof(float))
                result = std::bit_cast<std::uint32_t>(static_cast<float>(value));
            else if (output_width == sizeof(double))
                result = std::bit_cast<std::uint64_t>(value);
            else
                return std::nullopt;
            break;
        }
        case PcodeOpcode::indirect:
            result = *first;
            break;
        default:
            return std::nullopt;
    }
    return scalar_bytes(result & mask, output_width);
}

} // namespace snapshot_interpreter_detail

/// Evaluates the concrete memory operations of one decoded instruction using callback-provided machine state.
/// @tparam StorageReader Resolves register and fixed-memory varnodes to their current little-endian bytes.
/// @tparam MemoryReader Reads the exact addressed bytes from the current TTD callback position.
/// @param instruction Decoded instruction whose ordered Low-P-code operations define this observation.
/// @param read_storage Callback-local reader for concrete register, unique, and direct address-space values.
/// @param read_memory Callback-local TTD memory reader for P-code LOAD operations.
/// @return Exact effective addresses and values, or a bounded failure when an executed memory address/value is unknown.
/// @post Does not mutate the TTD machine, the trace, or the decoded P-code sequence.
template <typename StorageReader, typename MemoryReader>
[[nodiscard]] std::expected<std::vector<SnapshotPcodeMemoryAccess>, SnapshotPcodeInterpreterFailure>
interpret_snapshot_instruction(const recode::core::Instruction& instruction, StorageReader&& read_storage,
                               MemoryReader&& read_memory) {
    using namespace snapshot_interpreter_detail;
    using recode::core::PcodeOpcode;
    std::vector<SnapshotPcodeMemoryAccess> accesses;
    const auto fail = [&](const recode::core::PcodeOp& operation, std::string reason) {
        return std::unexpected(SnapshotPcodeInterpreterFailure{.instruction_address = instruction.key.address.offset,
                                                               .operation_index = operation.sequence_index,
                                                               .opcode = operation.opcode,
                                                               .reason = std::move(reason)});
    };
    std::map<std::pair<std::string, std::uint64_t>, std::uint8_t> storage_overlay;
    std::map<std::uint64_t, std::uint8_t> memory_overlay;
    const auto read_overlaid_storage = [&](const recode::core::StorageLocation& storage)
        -> std::optional<std::vector<std::uint8_t>> {
        auto bytes = std::invoke(read_storage, storage);
        if (!bytes || bytes->size() != storage.size) {
            const bool fully_defined = std::ranges::all_of(
                std::views::iota(std::uint32_t{0U}, storage.size), [&](std::uint32_t index) {
                    return storage_overlay.contains({storage.space.name(), storage.offset + index});
                });
            if (!fully_defined)
                return std::nullopt;
            bytes = std::vector<std::uint8_t>(storage.size);
        }
        for (std::uint32_t index = 0U; index < storage.size; ++index) {
            const auto byte_key = std::pair{storage.space.name(), storage.offset + index};
            if (const auto overlaid = storage_overlay.find(byte_key); overlaid != storage_overlay.end())
                (*bytes)[index] = overlaid->second;
        }
        return bytes;
    };
    const auto read_input = [&](const recode::core::StorageLocation& storage)
        -> std::optional<std::vector<std::uint8_t>> {
        if (storage.size == 0U || storage.size > 64U)
            return std::nullopt;
        if (storage.space.name() == "const")
            return scalar_bytes(storage.offset, storage.size);
        return read_overlaid_storage(storage);
    };
    const auto write_storage_overlay = [&](const recode::core::StorageLocation& storage,
                                           std::span<const std::uint8_t> bytes) {
        for (std::size_t index = 0U; index < bytes.size(); ++index) {
            const auto key = std::pair{storage.space.name(), storage.offset + index};
            storage_overlay.insert_or_assign(key, bytes[index]);
        }
    };
    const auto branch_index = [&](const recode::core::StorageLocation& target) -> std::optional<std::size_t> {
        if (target.space.name() != "const")
            return std::nullopt;
        const auto operation = std::ranges::find(instruction.pcode.operations, target.offset,
                                                 [](const recode::core::PcodeOp& candidate) {
                                                     return candidate.sequence_index;
                                                 });
        if (operation == instruction.pcode.operations.end())
            return std::nullopt;
        return static_cast<std::size_t>(operation - instruction.pcode.operations.begin());
    };
    std::size_t operation_cursor{};
    std::size_t executed_operations{};
    const auto operation_limit = std::max<std::size_t>(instruction.pcode.operations.size() * 1024U, 1024U);
    while (operation_cursor < instruction.pcode.operations.size()) {
        if (++executed_operations > operation_limit) {
            const auto& operation = instruction.pcode.operations[operation_cursor];
            return fail(operation, "Instruction-local p-code control flow exceeded its bounded operation limit.");
        }
        const auto& operation = instruction.pcode.operations[operation_cursor];
        ++operation_cursor;
        if (operation.opcode == PcodeOpcode::load) {
            if (!operation.output || operation.inputs.size() != 1U || !operation.memory_space ||
                operation.memory_space->name() != "ram" || operation.output->size == 0U ||
                operation.output->size > 64U * 1024U)
                return fail(operation, "LOAD has no single RAM address input, output, or supported memory space.");
            const auto address_bytes = read_input(operation.inputs.front());
            const auto address = address_bytes ? scalar_bits(*address_bytes) : std::nullopt;
            if (!address)
                return fail(operation, "LOAD effective address is unavailable from callback state and prior P-code.");
            if (*address > std::numeric_limits<std::uint64_t>::max() - operation.output->size)
                return fail(operation, "LOAD address range overflows the guest address domain.");
            auto bytes = std::invoke(read_memory, *address, operation.output->size);
            if (!bytes || bytes->size() != operation.output->size)
                return fail(operation, "LOAD bytes are not fully readable at the current TTD instruction boundary.");
            for (std::size_t index = 0U; index < bytes->size(); ++index)
                if (const auto overlaid = memory_overlay.find(*address + index); overlaid != memory_overlay.end())
                    (*bytes)[index] = overlaid->second;
            write_storage_overlay(*operation.output, *bytes);
            accesses.push_back(SnapshotPcodeMemoryAccess{.kind = SnapshotPcodeAccessKind::read,
                                                         .address = *address,
                                                         .bytes = *bytes,
                                                         .operation_index = operation.sequence_index});
            continue;
        }
        if (operation.opcode == PcodeOpcode::store ||
            (operation.opcode == PcodeOpcode::copy && operation.output && operation.output->space.name() == "ram")) {
            const bool direct_global_copy = operation.opcode == PcodeOpcode::copy;
            if ((direct_global_copy && operation.inputs.size() != 1U) ||
                (!direct_global_copy &&
                 (operation.inputs.size() != 2U || !operation.memory_space || operation.memory_space->name() != "ram")))
                return fail(operation, "STORE has unsupported inputs or memory space.");
            const auto address = direct_global_copy ? std::optional<std::uint64_t>{operation.output->offset} : [&]() {
                const auto address_bytes = read_input(operation.inputs.front());
                return address_bytes ? scalar_bits(*address_bytes) : std::nullopt;
            }();
            const auto& value_location = direct_global_copy ? operation.inputs.front() : operation.inputs[1];
            const auto value = read_input(value_location);
            if (!address || !value || value->empty() || value->size() > 64U)
                return fail(operation, "STORE address or value is unavailable from callback state and prior P-code.");
            if (*address > std::numeric_limits<std::uint64_t>::max() - value->size())
                return fail(operation, "STORE address range overflows the guest address domain.");
            for (std::size_t index = 0U; index < value->size(); ++index)
                memory_overlay.insert_or_assign(*address + index, (*value)[index]);
            accesses.push_back(SnapshotPcodeMemoryAccess{.kind = SnapshotPcodeAccessKind::write,
                                                         .address = *address,
                                                         .bytes = *value,
                                                         .operation_index = operation.sequence_index});
            continue;
        }

        if (operation.opcode == PcodeOpcode::branch || operation.opcode == PcodeOpcode::cbranch) {
            if (operation.inputs.empty() ||
                (operation.opcode == PcodeOpcode::cbranch && operation.inputs.size() != 2U))
                return fail(operation, "Control-flow operation has an invalid p-code target or condition.");
            const auto internal_target = branch_index(operation.inputs.front());
            if (!internal_target) {
                // Machine-level branches are already resolved by TTD's next executed PC; their condition need not be
                // re-evaluated merely to observe memory effects earlier in this instruction.
                break;
            }
            bool take_branch = operation.opcode == PcodeOpcode::branch;
            if (operation.opcode == PcodeOpcode::cbranch) {
                const auto condition = read_input(operation.inputs[1]);
                const auto condition_bits = condition ? scalar_bits(*condition) : std::nullopt;
                if (!condition_bits)
                    return fail(operation, "Conditional-branch condition is unavailable from current instruction state.");
                take_branch = *condition_bits != 0U;
            }
            if (!take_branch)
                continue;
            operation_cursor = *internal_target;
            continue;
        }
        if (operation.opcode == PcodeOpcode::branch_ind || operation.opcode == PcodeOpcode::return_op)
            break;
        if (operation.opcode == PcodeOpcode::call || operation.opcode == PcodeOpcode::call_ind)
            continue;

        if (!operation.output) {
            return fail(operation, "Executed P-code operation has no modeled instruction-local side-effect handler.");
        }
        std::vector<std::vector<std::uint8_t>> inputs;
        inputs.reserve(operation.inputs.size());
        bool inputs_known = true;
        for (const auto& input : operation.inputs) {
            auto bytes = read_input(input);
            if (!bytes) {
                inputs_known = false;
                break;
            }
            inputs.push_back(std::move(*bytes));
        }
        std::optional<std::vector<std::uint8_t>> result;
        if (inputs_known && operation.opcode == PcodeOpcode::subpiece && inputs.size() == 2U) {
            const auto offset = scalar_bits(inputs[1]);
            if (offset && *offset <= inputs[0].size() && operation.output->size <= inputs[0].size() - *offset)
                result = std::vector<std::uint8_t>(inputs[0].begin() + static_cast<std::ptrdiff_t>(*offset),
                                                   inputs[0].begin() +
                                                       static_cast<std::ptrdiff_t>(*offset + operation.output->size));
        } else if (inputs_known && operation.opcode == PcodeOpcode::piece && inputs.size() == 2U &&
                   operation.output->size == inputs[0].size() + inputs[1].size()) {
            // PIECE inputs are high then low, while this vector is little-endian bytes, so low must be stored first.
            result = inputs[1];
            result->insert(result->end(), inputs[0].begin(), inputs[0].end());
        } else if (inputs_known) {
            result = evaluate_scalar(operation.opcode, inputs, operation.output->size);
            if (!result && (operation.opcode == PcodeOpcode::copy || operation.opcode == PcodeOpcode::cast) &&
                inputs.size() == 1U && operation.output->size <= inputs[0].size())
                result = std::vector<std::uint8_t>(inputs[0].begin(), inputs[0].begin() + operation.output->size);
        }
        if (result) {
            write_storage_overlay(*operation.output, *result);
        } else {
            return fail(operation, "Executed P-code output depends on unavailable inputs or unsupported semantics.");
        }
    }
    return accesses;
}

/// Reads a Windows AMD64 context register varnode by its x86 Sleigh register-space byte offset.
/// @tparam Context Windows AMD64 context type exposing GPR, flags, and XMM register fields.
/// @param context TTD callback register state before the observed instruction executes.
/// @param storage Register-space varnode whose exact subregister bytes are requested.
/// @return Little-endian register bytes, or no value for a register range outside the mapped context.
template <typename Context>
[[nodiscard]] std::optional<std::vector<std::uint8_t>>
read_snapshot_amd64_register(const Context& context, const recode::core::StorageLocation& storage) {
    if (storage.space.name() != "register" || storage.size == 0U || storage.size > 16U ||
        storage.offset > (std::numeric_limits<std::uint64_t>::max)() - storage.size)
        return std::nullopt;
    const std::array<std::pair<std::uint64_t, std::uint64_t>, 17> general_registers{{
        {0x00U, context.Rax},
        {0x08U, context.Rcx},
        {0x10U, context.Rdx},
        {0x18U, context.Rbx},
        {0x20U, context.Rsp},
        {0x28U, context.Rbp},
        {0x30U, context.Rsi},
        {0x38U, context.Rdi},
        {0x80U, context.R8},
        {0x88U, context.R9},
        {0x90U, context.R10},
        {0x98U, context.R11},
        {0xa0U, context.R12},
        {0xa8U, context.R13},
        {0xb0U, context.R14},
        {0xb8U, context.R15},
        {0xc0U, context.Rip},
    }};
    for (const auto& [base, value] : general_registers) {
        if (storage.offset < base || storage.offset - base > sizeof(value) ||
            storage.size > sizeof(value) - (storage.offset - base))
            continue;
        const auto encoded =
            snapshot_interpreter_detail::scalar_bytes(value, static_cast<std::uint32_t>(sizeof(value)));
        const auto begin = static_cast<std::size_t>(storage.offset - base);
        return std::vector<std::uint8_t>(encoded.begin() + static_cast<std::ptrdiff_t>(begin),
                                         encoded.begin() + static_cast<std::ptrdiff_t>(begin + storage.size));
    }
    if (storage.offset >= 0xc8U && storage.offset - 0xc8U <= sizeof(context.EFlags) &&
        storage.size <= sizeof(context.EFlags) - (storage.offset - 0xc8U)) {
        const auto encoded = snapshot_interpreter_detail::scalar_bytes(
            context.EFlags, static_cast<std::uint32_t>(sizeof(context.EFlags)));
        const auto begin = static_cast<std::size_t>(storage.offset - 0xc8U);
        return std::vector<std::uint8_t>(encoded.begin() + static_cast<std::ptrdiff_t>(begin),
                                         encoded.begin() + static_cast<std::ptrdiff_t>(begin + storage.size));
    }
    std::array<std::array<std::uint64_t, 2U>, 16U> xmm_registers{{
        {static_cast<std::uint64_t>(context.Xmm0.Low), static_cast<std::uint64_t>(context.Xmm0.High)},
        {static_cast<std::uint64_t>(context.Xmm1.Low), static_cast<std::uint64_t>(context.Xmm1.High)},
        {static_cast<std::uint64_t>(context.Xmm2.Low), static_cast<std::uint64_t>(context.Xmm2.High)},
        {static_cast<std::uint64_t>(context.Xmm3.Low), static_cast<std::uint64_t>(context.Xmm3.High)},
        {static_cast<std::uint64_t>(context.Xmm4.Low), static_cast<std::uint64_t>(context.Xmm4.High)},
        {static_cast<std::uint64_t>(context.Xmm5.Low), static_cast<std::uint64_t>(context.Xmm5.High)},
        {static_cast<std::uint64_t>(context.Xmm6.Low), static_cast<std::uint64_t>(context.Xmm6.High)},
        {static_cast<std::uint64_t>(context.Xmm7.Low), static_cast<std::uint64_t>(context.Xmm7.High)},
        {static_cast<std::uint64_t>(context.Xmm8.Low), static_cast<std::uint64_t>(context.Xmm8.High)},
        {static_cast<std::uint64_t>(context.Xmm9.Low), static_cast<std::uint64_t>(context.Xmm9.High)},
        {static_cast<std::uint64_t>(context.Xmm10.Low), static_cast<std::uint64_t>(context.Xmm10.High)},
        {static_cast<std::uint64_t>(context.Xmm11.Low), static_cast<std::uint64_t>(context.Xmm11.High)},
        {static_cast<std::uint64_t>(context.Xmm12.Low), static_cast<std::uint64_t>(context.Xmm12.High)},
        {static_cast<std::uint64_t>(context.Xmm13.Low), static_cast<std::uint64_t>(context.Xmm13.High)},
        {static_cast<std::uint64_t>(context.Xmm14.Low), static_cast<std::uint64_t>(context.Xmm14.High)},
        {static_cast<std::uint64_t>(context.Xmm15.Low), static_cast<std::uint64_t>(context.Xmm15.High)},
    }};
    constexpr std::uint64_t xmm_base = 0x1200U;
    if (storage.offset < xmm_base)
        return std::nullopt;
    const auto xmm_index = static_cast<std::size_t>((storage.offset - xmm_base) / 0x10U);
    const auto within = static_cast<std::size_t>((storage.offset - xmm_base) % 0x10U);
    if (xmm_index >= xmm_registers.size() || storage.size > 0x10U - within)
        return std::nullopt;
    std::vector<std::uint8_t> encoded;
    encoded.reserve(0x10U);
    for (const auto lane : xmm_registers[xmm_index]) {
        auto lane_bytes = snapshot_interpreter_detail::scalar_bytes(lane, static_cast<std::uint32_t>(sizeof(lane)));
        encoded.insert(encoded.end(), lane_bytes.begin(), lane_bytes.end());
    }
    return std::vector<std::uint8_t>(encoded.begin() + static_cast<std::ptrdiff_t>(within),
                                     encoded.begin() + static_cast<std::ptrdiff_t>(within + storage.size));
}

} // namespace recode::services::debugger::win_ttd::analysis
