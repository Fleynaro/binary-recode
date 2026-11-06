// Module purpose: Decodes Ghidra's encoded BitFieldDataType identities into canonical base-type and bit-range facts.
export module recode.services.migrators.ghidra.gzf.bitfield_type_id;

import std;

export namespace recode::services::migrators::ghidra::gzf {

/// Identifies which datatype table supplies the base type encoded inside a Ghidra bitfield identity.
enum class GzfBitfieldBaseTypeKind : std::uint8_t {
    unresolved = 0U,
    typedef_type = 1U,
    enumeration = 2U,
    integer = 3U,
};

/// Stores the source base-type key and bit range encoded into Ghidra's table-9 bitfield identity.
struct GzfBitfieldTypeId final {
    /// Ghidra base-type manager row key, or `0xffffffff` when the source bitfield has no resolved base row.
    std::uint32_t base_type_index{};
    /// Bit position within the component's storage unit, as persisted by Ghidra.
    std::uint8_t bit_offset{};
    /// Declared width in bits, including zero-width source markers.
    std::uint8_t bit_size{};
    /// Base datatype family encoded by Ghidra's bitfield ID.
    GzfBitfieldBaseTypeKind base_type_kind{GzfBitfieldBaseTypeKind::unresolved};

    /// Reconstructs the Ghidra datatype ID used by the corresponding source table.
    /// @return Full source datatype ID, or no value when Ghidra stored only its integer fallback.
    [[nodiscard]] constexpr std::optional<std::uint64_t> source_base_type_id() const noexcept {
        if (base_type_index == 0xffffffffU)
            return std::nullopt;

        std::uint64_t table_id{};
        switch (base_type_kind) {
            case GzfBitfieldBaseTypeKind::integer:
                table_id = 0U; // DataTypeManagerDB.BUILT_IN
                break;
            case GzfBitfieldBaseTypeKind::typedef_type:
                table_id = 5U; // DataTypeManagerDB.TYPEDEF
                break;
            case GzfBitfieldBaseTypeKind::enumeration:
                table_id = 8U; // DataTypeManagerDB.ENUM
                break;
            case GzfBitfieldBaseTypeKind::unresolved:
                return std::nullopt;
        }
        return (table_id << 56U) | base_type_index;
    }
};

/// Decodes a database-managed Ghidra BitFieldDataType ID without treating it as a persisted table row.
///
/// Ghidra reserves table ID 9 for bitfields and encodes their base-type table/index, bit offset, and bit size in
/// the remaining ID bits. This parser mirrors `BitFieldDBDataType.getBitFieldDataType` and `getId`.
/// @param source_type_id Full datatype ID from a GZF Component Data Types row.
/// @return Decoded bitfield metadata for table 9, or no value for an ordinary datatype ID.
[[nodiscard]] constexpr std::optional<GzfBitfieldTypeId>
decode_gzf_bitfield_type_id(std::uint64_t source_type_id) noexcept {
    constexpr std::uint64_t table_id_shift{56U};
    constexpr std::uint64_t bitfield_table_id{9U}; // DataTypeManagerDB.BITFIELD
    if ((source_type_id >> table_id_shift) != bitfield_table_id)
        return std::nullopt;

    const auto base_type_info = static_cast<std::uint8_t>((source_type_id >> 16U) & 0xffU);
    const auto base_type_kind = static_cast<GzfBitfieldBaseTypeKind>((base_type_info >> 5U) & 0x03U);
    return GzfBitfieldTypeId{
        .base_type_index = static_cast<std::uint32_t>((source_type_id >> 24U) & 0xffffffffU),
        .bit_offset = static_cast<std::uint8_t>((source_type_id >> 8U) & 0xffU),
        .bit_size = static_cast<std::uint8_t>(source_type_id & 0xffU),
        .base_type_kind = base_type_kind,
    };
}

} // namespace recode::services::migrators::ghidra::gzf
