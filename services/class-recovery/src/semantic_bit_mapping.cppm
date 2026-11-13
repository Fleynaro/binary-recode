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
using recode::core::contracts::SemanticMemoryValueBitMapping;

/// Describes one exact source-value to destination-value bit interval produced by composing a STORE and LOAD map.
/// The mapping is transient: persisted semantic relations still store their scalar source and destination ranges.
export struct SemanticValueBitTransferMapping final {
    /// Selected bits in the reaching STORE value.
    SemanticBitRange source_value_bits;
    /// Corresponding bits in the destination LOAD value.
    SemanticBitRange destination_value_bits;

    /// Compares both logical value coordinates.
    friend bool operator==(const SemanticValueBitTransferMapping&, const SemanticValueBitTransferMapping&) = default;
};

/// Composes address-ordered STORE and LOAD maps without confusing physical byte order with logical value order.
/// @param source_to_memory Exact mappings from the STORE operand's value bits to physical memory bits.
/// @param destination_to_memory Exact mappings from the LOAD result's value bits to the same physical memory bits.
/// @param source_value_width_bits Width of the complete reaching STORE value.
/// @param destination_value_width_bits Width of the complete LOAD result.
/// @param physical_memory_width_bits Width of the common address-ordered memory container.
/// @param maximum_segments Hard cap for each input map and the composed result.
/// @return Source-ordered piecewise mapping. Adjacent affine intervals are coalesced; gaps, overlaps, invalid ranges,
///         and inputs beyond the explicit cap are rejected.
/// @pre Both maps describe the same complete physical memory interval [0, physical_memory_width_bits).
/// @post A returned segment is exact and orientation-preserving. A piecewise permutation remains piecewise and is
///       never replaced by its convex hull.
export [[nodiscard]] std::optional<std::vector<SemanticValueBitTransferMapping>>
compose_memory_value_bit_mappings(std::span<const SemanticMemoryValueBitMapping> source_to_memory,
                                  std::span<const SemanticBitRangeMapping> destination_to_memory,
                                  std::uint32_t source_value_width_bits, std::uint32_t destination_value_width_bits,
                                  std::uint32_t physical_memory_width_bits, std::size_t maximum_segments = 4096U) {
    if (source_to_memory.empty() || destination_to_memory.empty() || maximum_segments == 0U ||
        source_to_memory.size() > maximum_segments || destination_to_memory.size() > maximum_segments ||
        source_value_width_bits == 0U || destination_value_width_bits == 0U || physical_memory_width_bits == 0U)
        return std::nullopt;

    const auto valid_ranges = [](auto mappings, std::uint32_t value_width_bits, std::uint32_t memory_width_bits,
                                 auto value_range_of) {
        std::vector<SemanticBitRange> memory_ranges;
        memory_ranges.reserve(mappings.size());
        std::vector<SemanticBitRange> value_ranges;
        value_ranges.reserve(mappings.size());
        for (const auto& mapping : mappings) {
            const auto value_range = value_range_of(mapping);
            const auto memory_range = mapping.memory_bits;
            if (value_range.begin_bit >= value_range.end_bit || value_range.end_bit > value_width_bits ||
                memory_range.begin_bit >= memory_range.end_bit || memory_range.end_bit > memory_width_bits ||
                value_range.end_bit - value_range.begin_bit != memory_range.end_bit - memory_range.begin_bit)
                return false;
            memory_ranges.push_back(memory_range);
            value_ranges.push_back(value_range);
        }
        const auto covers_without_overlap = [](std::vector<SemanticBitRange> ranges, std::uint32_t width_bits) {
            std::ranges::sort(ranges, [](const auto& left, const auto& right) {
                return std::tie(left.begin_bit, left.end_bit) < std::tie(right.begin_bit, right.end_bit);
            });
            auto cursor = std::uint32_t{};
            for (const auto range : ranges) {
                if (range.begin_bit != cursor)
                    return false;
                cursor = range.end_bit;
            }
            return cursor == width_bits;
        };
        // Physical memory must have one exact owner per bit. Value ranges may be sparse, but may not overlap.
        const auto value_ranges_disjoint = [&] {
            std::ranges::sort(value_ranges, [](const auto& left, const auto& right) {
                return std::tie(left.begin_bit, left.end_bit) < std::tie(right.begin_bit, right.end_bit);
            });
            for (std::size_t index = 1U; index < value_ranges.size(); ++index)
                if (value_ranges[index - 1U].end_bit > value_ranges[index].begin_bit)
                    return false;
            return true;
        };
        return covers_without_overlap(std::move(memory_ranges), memory_width_bits) && value_ranges_disjoint();
    };
    if (!valid_ranges(source_to_memory, source_value_width_bits, physical_memory_width_bits,
                      [](const SemanticMemoryValueBitMapping& mapping) { return mapping.source_value_bits; }) ||
        !valid_ranges(destination_to_memory, destination_value_width_bits, physical_memory_width_bits,
                      [](const SemanticBitRangeMapping& mapping) { return mapping.value_bits; }))
        return std::nullopt;

    // Sort only bounded pointer views. The original provenance mappings remain untouched and source ordered.
    std::vector<const SemanticMemoryValueBitMapping*> source_by_memory;
    source_by_memory.reserve(source_to_memory.size());
    for (const auto& mapping : source_to_memory)
        source_by_memory.push_back(&mapping);
    std::ranges::sort(source_by_memory, [](const auto* left, const auto* right) {
        return std::tie(left->memory_bits.begin_bit, left->memory_bits.end_bit) <
               std::tie(right->memory_bits.begin_bit, right->memory_bits.end_bit);
    });
    std::vector<const SemanticBitRangeMapping*> destination_by_memory;
    destination_by_memory.reserve(destination_to_memory.size());
    for (const auto& mapping : destination_to_memory)
        destination_by_memory.push_back(&mapping);
    std::ranges::sort(destination_by_memory, [](const auto* left, const auto* right) {
        return std::tie(left->memory_bits.begin_bit, left->memory_bits.end_bit) <
               std::tie(right->memory_bits.begin_bit, right->memory_bits.end_bit);
    });

    std::vector<SemanticValueBitTransferMapping> composed;
    composed.reserve(std::min(source_by_memory.size() + destination_by_memory.size(), maximum_segments));
    auto source_index = std::size_t{};
    auto destination_index = std::size_t{};
    while (source_index < source_by_memory.size() && destination_index < destination_by_memory.size()) {
        const auto& source = *source_by_memory[source_index];
        const auto& destination = *destination_by_memory[destination_index];
        const auto memory_begin = std::max(source.memory_bits.begin_bit, destination.memory_bits.begin_bit);
        const auto memory_end = std::min(source.memory_bits.end_bit, destination.memory_bits.end_bit);
        if (memory_begin >= memory_end)
            return std::nullopt;
        const auto composed_width = memory_end - memory_begin;
        composed.push_back(SemanticValueBitTransferMapping{
            SemanticBitRange{source.source_value_bits.begin_bit + (memory_begin - source.memory_bits.begin_bit),
                             source.source_value_bits.begin_bit + (memory_begin - source.memory_bits.begin_bit) +
                                 composed_width},
            SemanticBitRange{destination.value_bits.begin_bit + (memory_begin - destination.memory_bits.begin_bit),
                             destination.value_bits.begin_bit + (memory_begin - destination.memory_bits.begin_bit) +
                                 composed_width}});
        if (composed.size() > maximum_segments)
            return std::nullopt;
        if (source.memory_bits.end_bit == memory_end)
            ++source_index;
        if (destination.memory_bits.end_bit == memory_end)
            ++destination_index;
    }
    if (source_index != source_by_memory.size() || destination_index != destination_by_memory.size())
        return std::nullopt;

    std::ranges::sort(composed, [](const auto& left, const auto& right) {
        return std::tie(left.source_value_bits.begin_bit, left.destination_value_bits.begin_bit) <
               std::tie(right.source_value_bits.begin_bit, right.destination_value_bits.begin_bit);
    });
    std::vector<SemanticValueBitTransferMapping> coalesced;
    coalesced.reserve(composed.size());
    for (const auto& mapping : composed) {
        if (!coalesced.empty() && coalesced.back().source_value_bits.end_bit > mapping.source_value_bits.begin_bit)
            return std::nullopt;
        if (!coalesced.empty() && coalesced.back().source_value_bits.end_bit == mapping.source_value_bits.begin_bit &&
            coalesced.back().destination_value_bits.end_bit == mapping.destination_value_bits.begin_bit) {
            coalesced.back().source_value_bits.end_bit = mapping.source_value_bits.end_bit;
            coalesced.back().destination_value_bits.end_bit = mapping.destination_value_bits.end_bit;
        } else {
            coalesced.push_back(mapping);
        }
    }
    return coalesced;
}

/// Composes one sparse STORE fragment with a complete LOAD map while retaining only bits supplied by that STORE.
/// @param source_to_memory Exact mapped bits contributed by one STORE fragment; gaps are intentional.
/// @param destination_to_memory Exact mapping for the complete LOAD value and its physical container.
/// @param source_value_width_bits Width of the complete reaching STORE operand.
/// @param destination_value_width_bits Width of the complete LOAD result.
/// @param physical_memory_width_bits Width of the address-ordered LOAD container.
/// @param maximum_segments Hard cap on input and output mapping fragments.
/// @return Source-ordered exact segments, or no value for invalid, overlapping, or unbounded maps.
/// @pre STORE fragments do not overlap in either source-value or memory coordinates; the LOAD map covers its full
///      physical container exactly once.
/// @post Unwritten gaps remain gaps, and each result keeps independent source and destination coordinates.
export [[nodiscard]] std::optional<std::vector<SemanticValueBitTransferMapping>>
compose_memory_value_bit_mapping_fragments(std::span<const SemanticMemoryValueBitMapping> source_to_memory,
                                           std::span<const SemanticBitRangeMapping> destination_to_memory,
                                           std::uint32_t source_value_width_bits,
                                           std::uint32_t destination_value_width_bits,
                                           std::uint32_t physical_memory_width_bits,
                                           std::size_t maximum_segments = 4096U) {
    if (source_to_memory.empty() || destination_to_memory.empty() || maximum_segments == 0U ||
        source_to_memory.size() > maximum_segments || destination_to_memory.size() > maximum_segments ||
        source_value_width_bits == 0U || destination_value_width_bits == 0U || physical_memory_width_bits == 0U)
        return std::nullopt;

    const auto valid_fragment_ranges = [](const auto mappings, const auto value_range_of,
                                          const std::uint32_t value_width_bits, const std::uint32_t memory_width_bits) {
        std::vector<SemanticBitRange> value_ranges;
        std::vector<SemanticBitRange> memory_ranges;
        value_ranges.reserve(mappings.size());
        memory_ranges.reserve(mappings.size());
        for (const auto& mapping : mappings) {
            const auto value_range = value_range_of(mapping);
            const auto memory_range = mapping.memory_bits;
            if (value_range.begin_bit >= value_range.end_bit || value_range.end_bit > value_width_bits ||
                memory_range.begin_bit >= memory_range.end_bit || memory_range.end_bit > memory_width_bits ||
                value_range.end_bit - value_range.begin_bit != memory_range.end_bit - memory_range.begin_bit)
                return false;
            value_ranges.push_back(value_range);
            memory_ranges.push_back(memory_range);
        }
        const auto disjoint = [](std::vector<SemanticBitRange>& ranges) {
            std::ranges::sort(ranges, [](const auto& left, const auto& right) {
                return std::tie(left.begin_bit, left.end_bit) < std::tie(right.begin_bit, right.end_bit);
            });
            for (std::size_t index = 1U; index < ranges.size(); ++index)
                if (ranges[index - 1U].end_bit > ranges[index].begin_bit)
                    return false;
            return true;
        };
        return disjoint(value_ranges) && disjoint(memory_ranges);
    };
    if (!valid_fragment_ranges(
            source_to_memory, [](const SemanticMemoryValueBitMapping& mapping) { return mapping.source_value_bits; },
            source_value_width_bits, physical_memory_width_bits) ||
        !valid_fragment_ranges(
            destination_to_memory, [](const SemanticBitRangeMapping& mapping) { return mapping.value_bits; },
            destination_value_width_bits, physical_memory_width_bits))
        return std::nullopt;

    std::vector<SemanticBitRange> destination_memory_ranges;
    destination_memory_ranges.reserve(destination_to_memory.size());
    for (const auto& mapping : destination_to_memory)
        destination_memory_ranges.push_back(mapping.memory_bits);
    std::ranges::sort(destination_memory_ranges, [](const auto& left, const auto& right) {
        return std::tie(left.begin_bit, left.end_bit) < std::tie(right.begin_bit, right.end_bit);
    });
    auto memory_cursor = std::uint32_t{};
    for (const auto range : destination_memory_ranges) {
        if (range.begin_bit != memory_cursor)
            return std::nullopt;
        memory_cursor = range.end_bit;
    }
    if (memory_cursor != physical_memory_width_bits)
        return std::nullopt;

    std::vector<SemanticValueBitTransferMapping> composed;
    composed.reserve(std::min(source_to_memory.size() + destination_to_memory.size(), maximum_segments));
    for (const auto& source : source_to_memory) {
        for (const auto& destination : destination_to_memory) {
            const auto memory_begin = std::max(source.memory_bits.begin_bit, destination.memory_bits.begin_bit);
            const auto memory_end = std::min(source.memory_bits.end_bit, destination.memory_bits.end_bit);
            if (memory_begin >= memory_end)
                continue;
            const auto source_begin =
                source.source_value_bits.begin_bit + (memory_begin - source.memory_bits.begin_bit);
            const auto destination_begin =
                destination.value_bits.begin_bit + (memory_begin - destination.memory_bits.begin_bit);
            composed.push_back(
                SemanticValueBitTransferMapping{{source_begin, source_begin + (memory_end - memory_begin)},
                                                {destination_begin, destination_begin + (memory_end - memory_begin)}});
            if (composed.size() > maximum_segments)
                return std::nullopt;
        }
    }
    if (composed.empty())
        return std::nullopt;

    std::ranges::sort(composed, [](const auto& left, const auto& right) {
        return std::tie(left.source_value_bits.begin_bit, left.destination_value_bits.begin_bit) <
               std::tie(right.source_value_bits.begin_bit, right.destination_value_bits.begin_bit);
    });
    std::vector<SemanticValueBitTransferMapping> coalesced;
    coalesced.reserve(composed.size());
    for (const auto& mapping : composed) {
        if (!coalesced.empty() && coalesced.back().source_value_bits.end_bit > mapping.source_value_bits.begin_bit)
            return std::nullopt;
        if (!coalesced.empty() && coalesced.back().source_value_bits.end_bit == mapping.source_value_bits.begin_bit &&
            coalesced.back().destination_value_bits.end_bit == mapping.destination_value_bits.begin_bit) {
            coalesced.back().source_value_bits.end_bit = mapping.source_value_bits.end_bit;
            coalesced.back().destination_value_bits.end_bit = mapping.destination_value_bits.end_bit;
        } else {
            coalesced.push_back(mapping);
        }
    }
    return coalesced;
}

/// Projects one exact value range into physical memory-bit coordinates under established target byte order.
/// @param value_bits Half-open selected interval in the logical value occurrence.
/// @param memory_bits Equal-width interval in the raw memory-backed SSA container.
/// @param container_bits Physical access width in bits; it must describe a whole number of bytes.
/// @param memory_big_endian Known byte order for the graph, or empty when no provider fact establishes it.
/// @return Source-ordered segment mappings, or no value when byte order/range validity is insufficient.
/// @pre The value and memory intervals are equal-width, nonempty, and the memory interval fits the access container.
/// @post Big-endian mappings reverse byte positions only; bit positions inside each byte remain unchanged.
/// @note A result may contain several segments. Consumers must not flatten those segments into one false interval.
export [[nodiscard]] std::optional<std::vector<SemanticBitRangeMapping>>
project_memory_bit_mappings(GlobalDfgBitRange value_bits, GlobalDfgBitRange memory_bits, std::uint32_t container_bits,
    std::optional<bool> memory_big_endian) {
    if (value_bits.begin_bit >= value_bits.end_bit || memory_bits.begin_bit >= memory_bits.end_bit ||
        value_bits.end_bit - value_bits.begin_bit != memory_bits.end_bit - memory_bits.begin_bit ||
        memory_bits.end_bit > container_bits || container_bits == 0U || container_bits % 8U != 0U ||
        !memory_big_endian)
        return std::nullopt;

    std::vector<SemanticBitRangeMapping> mappings;
    if (!*memory_big_endian) {
        mappings.push_back(SemanticBitRangeMapping{SemanticBitRange{value_bits.begin_bit, value_bits.end_bit},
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
        mappings.push_back(SemanticBitRangeMapping{SemanticBitRange{logical_begin, logical_end},
            SemanticBitRange{destination_begin, destination_end}});
        source_cursor = segment_end;
    }
    return mappings;
}

/// Maps one address-ordered fragment from a STORE value into a later LOAD's address-ordered memory container.
/// @param source_byte_offset Address-order byte offset of the fragment within the STORE operand.
/// @param destination_byte_offset Address-order byte offset within the later LOAD container.
/// @param fragment_size_bytes Number of consecutive bytes supplied by this one source component.
/// @param source_container_bytes Width in bytes of the complete STORE operand.
/// @param destination_container_bytes Width in bytes requested by the later LOAD.
/// @param memory_big_endian Established byte order shared by the source STORE and destination LOAD.
/// @return Exact logical-source-bit to memory-bit segments, or no value for an unknown order or invalid range.
/// @pre Offsets and sizes are the exact byte intervals reported by the memory resolver for one component.
/// @post Segments are ordered by increasing source-value bits, matching canonical value-flow ordering; big-endian
///       destination intervals may therefore descend and must not be merged across reversed byte lanes.
export [[nodiscard]] std::optional<std::vector<SemanticMemoryValueBitMapping>>
project_memory_component_bit_mappings(std::uint32_t source_byte_offset, std::uint32_t destination_byte_offset,
    std::uint32_t fragment_size_bytes, std::uint32_t source_container_bytes,
    std::uint32_t destination_container_bytes, std::optional<bool> memory_big_endian) {
    constexpr auto maximum_bits = std::numeric_limits<std::uint32_t>::max();
    if (!memory_big_endian || fragment_size_bytes == 0U || source_container_bytes == 0U ||
        destination_container_bytes == 0U || source_container_bytes > maximum_bits / 8U ||
        destination_container_bytes > maximum_bits / 8U || source_byte_offset > source_container_bytes ||
        fragment_size_bytes > source_container_bytes - source_byte_offset ||
        destination_byte_offset > destination_container_bytes ||
        fragment_size_bytes > destination_container_bytes - destination_byte_offset)
        return std::nullopt;

    std::vector<SemanticMemoryValueBitMapping> mappings;
    mappings.reserve(*memory_big_endian ? fragment_size_bytes : 1U);
    for (std::uint32_t fragment_byte = 0U; fragment_byte < fragment_size_bytes; ++fragment_byte) {
        const auto source_value_byte = *memory_big_endian
                                          ? source_container_bytes - source_byte_offset - fragment_size_bytes +
                                                fragment_byte
                                          : source_byte_offset + fragment_byte;
        const auto source_address_byte = *memory_big_endian
                                             ? source_container_bytes - 1U - source_value_byte
                                             : source_value_byte;
        const auto destination_memory_byte = destination_byte_offset +
                                             (source_address_byte - source_byte_offset);
        const SemanticMemoryValueBitMapping mapping{
            SemanticBitRange{source_value_byte * 8U, (source_value_byte + 1U) * 8U},
            SemanticBitRange{destination_memory_byte * 8U, (destination_memory_byte + 1U) * 8U}};
        if (!*memory_big_endian && !mappings.empty() &&
            mappings.back().source_value_bits.end_bit == mapping.source_value_bits.begin_bit &&
            mappings.back().memory_bits.end_bit == mapping.memory_bits.begin_bit) {
            mappings.back().source_value_bits.end_bit = mapping.source_value_bits.end_bit;
            mappings.back().memory_bits.end_bit = mapping.memory_bits.end_bit;
        } else {
            mappings.push_back(mapping);
        }
    }
    return mappings;
}

/// Extracts a fully covered LOAD constant from one wider constant STORE value under shared byte order.
/// @param source_constant Complete constant bits carried by the STORE operand.
/// @param source_byte_offset Address-order offset of the LOAD fragment inside the STORE value.
/// @param destination_byte_offset Address-order offset covered inside the LOAD container.
/// @param fragment_size_bytes Number of bytes supplied by this memory component.
/// @param source_container_bytes Complete STORE operand width in bytes.
/// @param destination_container_bytes Complete LOAD width in bytes.
/// @param memory_big_endian Established byte order shared by the source STORE and destination LOAD.
/// @return Zero-extended LOAD value when one component covers its entire container and both widths fit in 64 bits.
/// @pre Component offsets and widths are validated against their storage containers by the caller.
/// @post The returned bits are in the LOAD's numeric value order, independent of address-order byte placement.
export [[nodiscard]] std::optional<std::uint64_t>
project_memory_component_constant_value(std::uint64_t source_constant, std::uint32_t source_byte_offset,
    std::uint32_t destination_byte_offset, std::uint32_t fragment_size_bytes,
    std::uint32_t source_container_bytes, std::uint32_t destination_container_bytes,
    std::optional<bool> memory_big_endian) {
    if (!memory_big_endian || source_container_bytes == 0U || destination_container_bytes == 0U ||
        source_container_bytes > sizeof(source_constant) ||
        destination_container_bytes > sizeof(source_constant) || fragment_size_bytes != destination_container_bytes ||
        destination_byte_offset != 0U || source_byte_offset > source_container_bytes ||
        fragment_size_bytes > source_container_bytes - source_byte_offset)
        return std::nullopt;

    std::uint64_t destination_constant{};
    for (std::uint32_t fragment_byte = 0U; fragment_byte < fragment_size_bytes; ++fragment_byte) {
        const auto source_address_byte = source_byte_offset + fragment_byte;
        const auto source_value_byte = *memory_big_endian
                                          ? source_container_bytes - 1U - source_address_byte
                                          : source_address_byte;
        const auto destination_address_byte = destination_byte_offset + fragment_byte;
        const auto destination_value_byte = *memory_big_endian
                                                ? destination_container_bytes - 1U - destination_address_byte
                                                : destination_address_byte;
        const auto source_byte = (source_constant >> (source_value_byte * 8U)) & 0xffU;
        destination_constant |= source_byte << (destination_value_byte * 8U);
    }
    return destination_constant;
}

} // namespace recode::services::class_recovery
