// Module purpose: This module projects canonical value-bit ranges into byte-ordered memory containers. It keeps
// raw Global DFG bit coordinates separate from physical layout coordinates and represents byte-reversed fields as
// ordered value-to-memory segments whenever one contiguous interval would lose their exact correspondence.
export module recode.service.class_recovery.bit_mapping;

import std;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;

namespace recode::services::class_recovery {

using recode::core::contracts::GlobalDfgBitRange;
using recode::core::contracts::SemanticBitRange;
using recode::core::contracts::SemanticBitRangeMapping;

/// Projects one exact value range into physical memory-bit coordinates under established target byte order.
/// @param value_bits Half-open selected interval in the logical value occurrence.
/// @param memory_bits Equal-width interval in the raw memory-backed SSA container.
/// @param container_bits Physical access width in bits; it must describe a whole number of bytes.
/// @param memory_big_endian Known byte order for the graph, or empty when no provider fact establishes it.
/// @return Source-ordered segment mappings, or no value when byte order/range validity is insufficient.
/// @pre The value and memory intervals are equal-width, nonempty, and the memory interval fits the access container.
/// @post Big-endian mappings reverse byte positions only; bit positions inside each byte remain unchanged.
/// @note A result may contain several segments. Consumers must not flatten those segments into one false interval.
export [[nodiscard]] std::optional<std::vector<SemanticBitRangeMapping>> project_memory_bit_mappings(
    GlobalDfgBitRange value_bits, GlobalDfgBitRange memory_bits, std::uint32_t container_bits,
    std::optional<bool> memory_big_endian) {
    if (value_bits.begin_bit >= value_bits.end_bit || memory_bits.begin_bit >= memory_bits.end_bit ||
        value_bits.end_bit - value_bits.begin_bit != memory_bits.end_bit - memory_bits.begin_bit ||
        memory_bits.end_bit > container_bits || container_bits == 0U || container_bits % 8U != 0U ||
        !memory_big_endian)
        return std::nullopt;

    std::vector<SemanticBitRangeMapping> mappings;
    if (!*memory_big_endian) {
        mappings.push_back(SemanticBitRangeMapping{
            SemanticBitRange{value_bits.begin_bit, value_bits.end_bit},
            SemanticBitRange{memory_bits.begin_bit, memory_bits.end_bit}});
        return mappings;
    }

    const auto byte_count = container_bits / 8U;
    auto source_cursor = memory_bits.begin_bit;
    while (source_cursor < memory_bits.end_bit) {
        const auto source_byte = source_cursor / 8U;
        const auto source_byte_end = (source_byte + 1U) * 8U;
        const auto segment_end = std::min(memory_bits.end_bit, source_byte_end);
        const auto destination_byte = byte_count - 1U - source_byte;
        const auto source_intra_byte_begin = source_cursor % 8U;
        const auto source_intra_byte_end = source_intra_byte_begin + (segment_end - source_cursor);
        const auto logical_begin = value_bits.begin_bit + (source_cursor - memory_bits.begin_bit);
        const auto logical_end = logical_begin + (segment_end - source_cursor);
        const auto destination_begin = destination_byte * 8U + source_intra_byte_begin;
        const auto destination_end = destination_byte * 8U + source_intra_byte_end;
        mappings.push_back(SemanticBitRangeMapping{
            SemanticBitRange{logical_begin, logical_end},
            SemanticBitRange{destination_begin, destination_end}});
        source_cursor = segment_end;
    }
    return mappings;
}

} // namespace recode::services::class_recovery
