// Module purpose: Renders one original data-like image section as a standalone MASM data object with zero-width
// symbol labels and evidence-backed linker relocations. Runtime owns bounded fact capture and publication.
export module recode.source_materialization.masm.data_sections;

import std;
import recode.core.address;
import recode.core.data_type;
import recode.core.diagnostics;
import recode.core.memory_region;
import recode.core.source_materialization;
import recode.core.digest;
import recode.services.source_materialization.type_rendering;

export namespace recode::source_materialization::masm {

/// Renders one MASM compile-error marker, commenting it out in non-strict materialization mode.
[[nodiscard]] inline std::string assembler_error_directive(std::string_view message, bool non_strict_errors) {
    std::string directive;
    directive.reserve(message.size() + 11U);
    directive.append(non_strict_errors ? ";.ERR <" : ".ERR <");
    directive.append(message);
    directive.append(">\n");
    return directive;
}

} // namespace recode::source_materialization::masm
export namespace recode::source_materialization::masm::data_sections {

namespace cpp_materialization = recode::services::source_materialization;

// Sweep connected components of validated, nonempty half-open fields in ascending start order.
// Adjacent fields do not overlap. The running maximum end is essential for transitive overlaps.
template <typename Iterator, typename Begin, typename End, typename Visit>
void visit_overlapping_field_groups(Iterator first, Iterator last, Begin begin, End end, Visit visit) {
    while (first != last) {
        auto group_end = end(*first);
        auto next = std::next(first);
        while (next != last && begin(*next) < group_end) {
            group_end = std::max(group_end, end(*next));
            ++next;
        }
        visit(first, next, group_end);
        first = next;
    }
}

/// Maximum captured bytes in one independently materialized PE data region.
inline constexpr std::size_t maximum_section_bytes{64U * 1024U * 1024U};
inline constexpr std::size_t preferred_data_chunk_bytes{4U * 1024U};
inline constexpr std::string_view section_part_source_identity_prefix{"masm-data-section-part-v1:"};

/// Builds the generic source-index identity for one stable section owner and one one-based output part.
[[nodiscard]] inline core::Result<core::SourceFileIdentity>
section_part_source_identity(std::string_view owner_id, std::uint32_t part_index) {
    if (owner_id.empty() || owner_id.size() > 4096U || part_index == 0U || part_index > 16'384U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "MASM source-part identity has an invalid owner or index"));
    return core::SourceFileIdentity{std::string{section_part_source_identity_prefix} +
                                    core::sha256_digest_hex(owner_id) + ":" + std::to_string(part_index)};
}

/// Identifies generic source-index records that belong to a standalone MASM section part.
[[nodiscard]] inline bool is_section_part_source_identity(const core::SourceFileIdentity& identity) noexcept {
    return identity.id.starts_with(section_part_source_identity_prefix);
}

/// One half-open section-relative extent that a generated part must keep intact.
struct SectionChunkBoundary final {
    std::uint64_t begin_offset{};
    std::uint64_t end_offset{};
};

/// One non-empty, half-open section-relative chunk. Part indices are one-based for stable file names.
struct SectionChunkRange final {
    std::uint32_t part_index{};
    std::uint64_t begin_offset{};
    std::uint64_t end_offset{};
};

/// Splits a bounded section near the preferred byte target without cutting through protected entity extents.
/// Overlapping extents are merged; adjacent half-open extents remain independently cuttable.
[[nodiscard]] inline core::Result<std::vector<SectionChunkRange>>
plan_section_chunks(std::uint64_t section_size, std::span<const SectionChunkBoundary> boundaries,
                    std::size_t preferred_chunk_bytes = preferred_data_chunk_bytes) {
    if (section_size == 0U || section_size > maximum_section_bytes || preferred_chunk_bytes == 0U ||
        preferred_chunk_bytes > maximum_section_bytes)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "MASM section chunk plan has an invalid section or target size"));

    std::vector<SectionChunkBoundary> protected_extents;
    protected_extents.reserve(boundaries.size());
    for (const auto& boundary : boundaries) {
        if (boundary.begin_offset >= boundary.end_offset || boundary.end_offset > section_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "MASM section chunk boundary is outside the section"));
        protected_extents.push_back(boundary);
    }
    std::ranges::sort(protected_extents, [](const auto& left, const auto& right) {
        return std::tie(left.begin_offset, left.end_offset) < std::tie(right.begin_offset, right.end_offset);
    });
    std::vector<SectionChunkBoundary> merged;
    merged.reserve(protected_extents.size());
    for (const auto& extent : protected_extents) {
        if (!merged.empty() && extent.begin_offset < merged.back().end_offset)
            merged.back().end_offset = std::max(merged.back().end_offset, extent.end_offset);
        else
            merged.push_back(extent);
    }

    std::vector<SectionChunkRange> parts;
    const auto maximum_parts = (section_size + preferred_chunk_bytes - 1U) / preferred_chunk_bytes;
    parts.reserve(static_cast<std::size_t>(std::min<std::uint64_t>(maximum_parts, 16'384U)));
    std::uint64_t cursor{};
    while (cursor < section_size) {
        const auto remaining = section_size - cursor;
        auto cut = cursor + std::min<std::uint64_t>(preferred_chunk_bytes, remaining);
        if (cut < section_size) {
            for (const auto& extent : merged) {
                if (extent.begin_offset >= cut)
                    break;
                if (extent.begin_offset < cut && cut < extent.end_offset) {
                    const auto previous = extent.begin_offset;
                    const auto following = extent.end_offset;
                    cut = previous <= cursor || following - cut <= cut - previous ? following : previous;
                    break;
                }
            }
        }
        if (cut <= cursor || cut > section_size || parts.size() >= std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "MASM section chunk plan could not advance safely"));
        parts.push_back({static_cast<std::uint32_t>(parts.size() + 1U), cursor, cut});
        cursor = cut;
    }
    return parts;
}

/// Whether one initialized, readable, non-code memory region can be emitted with a section-address anchor.
/// File-backed storage is not required: generated data-section artifacts also contain initialized virtual tails.
[[nodiscard]] inline bool can_emit_section_address_anchor(const core::MemoryRegion& region) noexcept {
    if (region.range.start.space.empty() || region.range.start.space != region.range.end.space ||
        region.range.start.offset > region.range.end.offset || !region.initialized ||
        !region.permissions.readable || region.permissions.executable)
        return false;
    const auto delta = region.range.end.offset - region.range.start.offset;
    return delta != std::numeric_limits<std::uint64_t>::max() && delta + 1U <= maximum_section_bytes;
}

/// Checks that two data addresses lie in one continuously mapped PE section, even when GZF split that section
/// into adjacent file-backed and virtual-tail memory regions. Disjoint same-named sections are rejected.
[[nodiscard]] inline bool share_contiguous_pe_section(std::span<const core::MemoryRegion> regions,
                                                       const core::Address& first,
                                                       const core::Address& last) {
    if (first.space.empty() || first.space != last.space || first.offset > last.offset || regions.empty())
        return false;
    const auto containing_region = [&](const core::Address& address) -> const core::MemoryRegion* {
        const core::MemoryRegion* result{};
        for (const auto& region : regions) {
            if (region.range.start.space != address.space || !region.range.contains(address))
                continue;
            if (result != nullptr)
                return nullptr;
            result = std::addressof(region);
        }
        return result;
    };
    const auto* first_region = containing_region(first);
    const auto* last_region = containing_region(last);
    if (first_region == nullptr || last_region == nullptr || first_region->name.empty() ||
        first_region->name != last_region->name)
        return false;

    auto cursor = first.offset;
    for (;;) {
        const core::MemoryRegion* covering{};
        for (const auto& region : regions) {
            if (region.range.start.space != first.space || region.range.start.offset > cursor ||
                region.range.end.offset < cursor)
                continue;
            if (covering != nullptr)
                return false;
            covering = std::addressof(region);
        }
        if (covering == nullptr || covering->name != first_region->name ||
            !can_emit_section_address_anchor(*covering))
            return false;
        if (covering->range.end.offset >= last.offset)
            return true;
        if (covering->range.end.offset == std::numeric_limits<std::uint64_t>::max())
            return false;
        cursor = covering->range.end.offset + 1U;
    }
}

/// Chooses the portable MASM spelling for a COFF name in both section and function objects.
/// @param link_name Original COFF name, which may exceed the assembler's identifier limit.
/// @return The name itself or its stable FNV-1a short form used in every generated assembly object.
[[nodiscard]] inline std::string assembler_link_name(std::string_view link_name) {
    constexpr std::size_t maximum_masm_identifier_bytes{240U};
    if (link_name.size() <= maximum_masm_identifier_bytes)
        return std::string{link_name};
    std::uint64_t hash{14695981039346656037ULL};
    for (const unsigned char character : link_name) {
        hash ^= character;
        hash *= 1099511628211ULL;
    }
    return std::format("recode_masm_{:016X}", hash);
}

enum class SectionKind : std::uint8_t { writable, read_only };
enum class SymbolKind : std::uint8_t { global, function, linker };
enum class RelocationEncoding : std::uint8_t { pointer, image_relative };

/// Storage format proven by comparing a reference target with its original encoded bytes.
struct ReferenceFieldEncoding final {
    std::uint8_t width{};
    RelocationEncoding encoding{RelocationEncoding::pointer};

    bool operator==(const ReferenceFieldEncoding&) const = default;
};

/// Matches original bytes against supported x64 VA-pointer and PE RVA field encodings.
/// Unmatched values are deliberately left as original bytes; a reference alone does not prove a pointer slot.
[[nodiscard]] inline std::optional<ReferenceFieldEncoding>
match_reference_field_encoding(std::span<const std::uint8_t> bytes, std::uint64_t target_address,
                               std::uint64_t preferred_image_base, std::uint8_t pointer_size,
                               std::optional<ReferenceFieldEncoding> required = std::nullopt) noexcept {
    const auto read_little_endian = [](std::span<const std::uint8_t> value) {
        std::uint64_t result{};
        for (std::size_t index{}; index < value.size(); ++index)
            result |= static_cast<std::uint64_t>(value[index]) << (index * 8U);
        return result;
    };
    // Explicit PE metadata must retain its encoding even when another numeric interpretation also matches.
    const ReferenceFieldEncoding pointer{pointer_size, RelocationEncoding::pointer};
    const ReferenceFieldEncoding rva_field{4U, RelocationEncoding::image_relative};
    if ((!required || *required == pointer) && pointer_size == 8U &&
        bytes.size() >= pointer_size && read_little_endian(bytes.first(pointer_size)) == target_address)
        return pointer;
    if ((!required || *required == rva_field) &&
        preferred_image_base != 0U && target_address >= preferred_image_base) {
        const auto rva = target_address - preferred_image_base;
        if (rva <= std::numeric_limits<std::uint32_t>::max() && bytes.size() >= 4U &&
            read_little_endian(bytes.first(4U)) == rva)
            return rva_field;
    }
    return std::nullopt;
}

/// Converts an original section name to the deterministic file/segment suffix shared by runtime publication.
[[nodiscard]] inline std::string safe_section_file_stem(std::string_view name) {
    if (name.starts_with('.'))
        name.remove_prefix(1U);
    std::string result;
    result.reserve(name.size());
    for (const auto value : name) {
        const auto character = static_cast<unsigned char>(value);
        if ((character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
            (character >= '0' && character <= '9') || character == '_')
            result.push_back(static_cast<char>(character));
        else if (result.empty() || result.back() != '_')
            result.push_back('_');
    }
    while (!result.empty() && result.back() == '_')
        result.pop_back();
    if (result.empty())
        result = "section";
    if (result.front() >= '0' && result.front() <= '9')
        result.insert(0U, "s_");
    return result;
}

/// Checks whether an original PE section name can be represented as an 8-byte COFF section alias in MASM.
/// MASM receives the name inside a quoted ALIAS string, so control bytes and quotes cannot be emitted verbatim.
[[nodiscard]] inline bool valid_coff_section_alias(std::string_view name) noexcept {
    return !name.empty() && name.size() <= 8U &&
           std::ranges::all_of(name, [](const char value) {
               const auto byte = static_cast<unsigned char>(value);
               return byte >= 0x20U && byte <= 0x7EU && value != '"';
           });
}

/// Keeps copied PE payloads out of COFF sections whose contents are interpreted or synthesized by link.exe.
/// The returned names are ordinary data sections and remain distinct from the original PE aliases.
[[nodiscard]] inline std::string_view materialized_coff_section_alias(std::string_view name) noexcept {
    constexpr std::array reserved_aliases{
        std::pair{std::string_view{".pdata"}, std::string_view{".rcdpd"}},
        std::pair{std::string_view{".xdata"}, std::string_view{".rcdxd"}},
        std::pair{std::string_view{".reloc"}, std::string_view{".rcdrl"}},
        std::pair{std::string_view{".drectve"}, std::string_view{".rcddr"}},
        std::pair{std::string_view{".sxdata"}, std::string_view{".rcdsx"}},
        std::pair{std::string_view{".gfids$y"}, std::string_view{".rcdgf"}},
        std::pair{std::string_view{".giats$y"}, std::string_view{".rcdgi"}},
        std::pair{std::string_view{".gljmp$y"}, std::string_view{".rcdlj"}},
        std::pair{std::string_view{".gehcont"}, std::string_view{".rcdgh"}},
    };
    const auto reserved = std::ranges::find_if(reserved_aliases, [name](const auto& alias) {
        return alias.first == name;
    });
    return reserved == reserved_aliases.end() ? name : reserved->second;
}

/// Creates the readable COFF anchor for a mapped PE section's beginning.
/// @param section_name Original PE section name, such as `.rdata` or `.data`.
/// @return The same `recode_<section>_start` label emitted by that section's artifact.
[[nodiscard]] inline std::string section_address_anchor(std::string_view section_name, bool file_backed = true) {
    return "recode_" + safe_section_file_stem(section_name) + (file_backed ? "_start" : "_virtual_start");
}

/// One current link-visible symbol whose address lies in the captured section.
struct Symbol final {
    std::uint64_t offset{};
    std::string link_name;
    SymbolKind kind{SymbolKind::global};
    std::string display_name;
    /// Canonical type identity and recovered extent for readable global-layout comments.
    std::string data_type_id;
    std::uint32_t data_size{};
    /// Stable project identity for the emitted global symbol; empty for non-project synthetic labels.
    std::string entity_id;
};

/// One selected typed Listing root that has no generated C++ global definition.
/// Its bytes remain part of the original section stream; this fact adds only comments and layout boundaries.
struct DataObjectRoot final {
    std::uint64_t offset{};
    std::uint64_t data_size{};
    std::string data_type_id;
    std::string display_type_name;
    bool string_value{};
    bool unicode_string{};
    std::string string_text;
};

/// Bounds human-readable data-object annotations emitted into the generated MASM companion.
inline constexpr std::size_t maximum_data_object_string_comment_bytes{512U};
inline constexpr std::size_t maximum_data_object_display_comment_bytes{192U};
/// Maximum compact reference candidates retained before data-section relocation planning.
inline constexpr std::size_t maximum_reference_candidates{262'144U};

/// Counts the typed string roots selected for special MASM comment rendering.
struct DataObjectPreparationSummary final {
    std::size_t string_count{};
    std::size_t unicode_string_count{};
};

/// Truncates one UTF-8 comment without leaving a partial trailing code point.
inline void truncate_comment_text(std::string& value, std::size_t maximum_bytes) {
    if (value.size() <= maximum_bytes)
        return;
    value.resize(maximum_bytes);
    auto sequence_start = value.size();
    while (sequence_start > 0U &&
           (static_cast<unsigned char>(value[sequence_start - 1U]) & 0xC0U) == 0x80U)
        --sequence_start;
    if (sequence_start == 0U)
        return;
    const auto lead_index = sequence_start - 1U;
    const auto lead = static_cast<unsigned char>(value[lead_index]);
    const auto expected_bytes = lead >= 0xF0U && lead <= 0xF4U ? 4U
                                : lead >= 0xE0U && lead <= 0xEFU ? 3U
                                : lead >= 0xC2U && lead <= 0xDFU ? 2U
                                                                  : 1U;
    if (value.size() - lead_index < expected_bytes)
        value.resize(lead_index);
}

/// Applies source-type string classification to a bounded set of captured Listing roots.
/// The root order is preserved, and descriptor lookup is O(types + roots) with a temporary index bounded by the
/// already bounded type closure.
[[nodiscard]] inline DataObjectPreparationSummary classify_data_object_strings(
    std::span<DataObjectRoot> roots, std::span<const core::DataTypeDescriptor> types) {
    std::unordered_map<std::string_view, std::string_view> names_by_id;
    names_by_id.reserve(types.size());
    for (const auto& type : types) {
        const auto& spelling = type.source_name.empty() ? type.name : type.source_name;
        names_by_id.try_emplace(type.id, spelling);
    }

    DataObjectPreparationSummary summary;
    for (auto& root : roots) {
        const auto type = names_by_id.find(root.data_type_id);
        if (type == names_by_id.end() ||
            !cpp_materialization::TypeRendering::is_string_type_name(type->second) ||
            (!root.string_value && root.string_text.empty()))
            continue;
        root.string_value = true;
        root.unicode_string = cpp_materialization::TypeRendering::is_unicode_string_type_name(type->second);
        root.display_type_name.clear();
        ++summary.string_count;
        summary.unicode_string_count += root.unicode_string;
    }
    return summary;
}

/// One reference-proven relocation field in the original byte stream.
struct Relocation final {
    std::uint64_t offset{};
    std::uint8_t width{};
    RelocationEncoding encoding{RelocationEncoding::pointer};
    std::string target_link_name;
    SymbolKind target_kind{SymbolKind::global};
    std::string target_display_name;
    std::int64_t addend{};
    /// Stable semantic target whose linker identity is emitted by this relocation, when known.
    std::string target_entity_id;
};

/// One known import address-table cell whose original bytes are intentionally retained in this milestone.
struct ImportSlot final {
    std::uint64_t offset{};
    std::uint8_t width{};
    std::string library_name;
    std::string api_name;
    /// Stable imported symbol/function identity whose name is emitted in the import annotation.
    std::string target_entity_id;
};

/// A reference-proven pointer field whose target is not yet available as a linkable symbol.
struct UnresolvedReferenceField final {
    std::uint64_t offset{};
    std::uint8_t width{};
    std::string description;
    /// Stable project target identity retained even when a usable linker name is unavailable.
    std::string target_entity_id;
    /// PE metadata establishes a real field, not merely an inferred Listing annotation.
    bool mandatory{};
};

/// All bounded facts required to render one initialized data-like region.
struct Input final {
    std::string section_name;
    /// Stable artifact stem for this region's source-file chain; defaults to section_name for standalone callers.
    std::string artifact_name;
    SectionKind kind{SectionKind::writable};
    core::Address start;
    bool section_file_backed{true};
    /// Emits assembler errors as comments so incomplete but useful source remains assemblable by default.
    bool non_strict_errors{true};
    /// Full section byte count; stream-only callers leave original_bytes empty and supply a ByteReader.
    std::size_t section_size{};
    std::vector<std::uint8_t> original_bytes;
    std::vector<Symbol> symbols;
    /// Link names defined by sibling parts of this same section; metadata only, never layout roots or extents.
    std::vector<std::string> sibling_part_symbol_link_names;
    /// Link names defined by supporting code procedures emitted into this section's assembly module.
    std::vector<std::string> local_code_target_link_names;
    /// Additional validated EXTERN declarations required by supporting decoded code procedures.
    std::vector<std::string> supporting_code_extern_declarations;
    /// Decoded supporting code definitions that belong to this independently rendered section part.
    std::string supporting_code_definitions;
    /// Selected typed or string Listing roots that have no generated global label at their exact address.
    std::vector<DataObjectRoot> data_objects;
    /// Pinned type closure borrowed for the duration of materialization; no descriptors are copied.
    std::span<const core::DataTypeDescriptor> data_types;
    std::vector<Relocation> relocations;
    std::vector<ImportSlot> import_slots;
    std::vector<UnresolvedReferenceField> unresolved_reference_fields;
    std::uint8_t pointer_size{8U};
    std::size_t maximum_section_bytes{64U * 1024U * 1024U};
    std::size_t maximum_output_bytes{256U * 1024U * 1024U};
    std::size_t maximum_symbols{131'072U};
    std::size_t maximum_data_objects{131'072U};
    std::size_t maximum_relocations{262'144U};
    std::size_t maximum_import_slots{131'072U};
};

/// Builds protected extents from the renderer's global, typed-object, and encoded-field facts.
[[nodiscard]] inline core::Result<std::vector<SectionChunkRange>>
plan_input_chunks(const Input& input, std::span<const SectionChunkBoundary> additional_boundaries = {}) {
    const auto section_size = input.section_size == 0U ? input.original_bytes.size() : input.section_size;
    if (section_size == 0U || section_size > input.maximum_section_bytes)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "MASM chunk planner received an invalid input section size"));
    const auto extent = static_cast<std::uint64_t>(section_size);
    std::map<std::string_view, const core::DataTypeDescriptor*, std::less<>> types_by_id;
    for (const auto& type : input.data_types)
        types_by_id.try_emplace(type.id, std::addressof(type));
    const auto type_size = [&types_by_id](std::string_view identity) {
        const core::DataTypeDescriptor* type{};
        if (const auto found = types_by_id.find(identity); found != types_by_id.end())
            type = found->second;
        for (std::size_t depth{}; type && type->kind == core::DataTypeKind::typedef_type && depth < 16U; ++depth) {
            if (type->size != 0U)
                return static_cast<std::uint64_t>(type->size);
            const auto next = types_by_id.find(type->element_type);
            type = next == types_by_id.end() ? nullptr : next->second;
        }
        return type ? static_cast<std::uint64_t>(type->size) : 0U;
    };
    std::vector<std::uint64_t> global_offsets;
    for (const auto& symbol : input.symbols)
        if (symbol.kind == SymbolKind::global && symbol.offset < extent)
            global_offsets.push_back(symbol.offset);
    std::ranges::sort(global_offsets);
    global_offsets.erase(std::unique(global_offsets.begin(), global_offsets.end()), global_offsets.end());

    std::vector<SectionChunkBoundary> boundaries;
    boundaries.reserve(input.symbols.size() + input.data_objects.size() + input.relocations.size() +
                       input.import_slots.size() + input.unresolved_reference_fields.size() +
                       additional_boundaries.size());
    const auto append_extent = [&](std::uint64_t offset, std::uint64_t size) {
        if (offset >= extent || size == 0U)
            return;
        const auto bounded = std::min(size, extent - offset);
        boundaries.push_back({offset, offset + bounded});
    };
    for (const auto& symbol : input.symbols) {
        if ((symbol.kind != SymbolKind::global && symbol.kind != SymbolKind::linker) || symbol.offset >= extent)
            continue;
        auto size = type_size(symbol.data_type_id);
        if (size == 0U)
            size = symbol.data_size;
        if (size == 0U) {
            const auto next = std::ranges::upper_bound(global_offsets, symbol.offset);
            if (next != global_offsets.end())
                size = *next - symbol.offset;
        }
        append_extent(symbol.offset, size);
    }
    for (const auto& object : input.data_objects) {
        if (object.offset >= extent)
            continue;
        auto size = object.string_value ? std::uint64_t{} : type_size(object.data_type_id);
        if (size == 0U)
            size = object.data_size;
        append_extent(object.offset, size);
    }
    for (const auto& relocation : input.relocations)
        append_extent(relocation.offset, relocation.width);
    for (const auto& slot : input.import_slots)
        append_extent(slot.offset, slot.width);
    for (const auto& reference : input.unresolved_reference_fields)
        append_extent(reference.offset, reference.width);
    boundaries.insert(boundaries.end(), additional_boundaries.begin(), additional_boundaries.end());
    return plan_section_chunks(extent, boundaries);
}

/// Fills one caller-owned fixed-size byte window from an absolute section-relative offset.
using ByteReader = std::function<core::Result<void>(std::uint64_t, std::span<std::uint8_t>)>;

/// Reusable bounded reader for atomic fields. A returned view is valid only until the next read.
/// Reloads always begin at the requested field, so no valid field can be clipped by a cache boundary.
class BoundedByteWindow final {
public:
    BoundedByteWindow(std::uint64_t extent, std::size_t capacity, const ByteReader& reader)
        : extent_(extent), capacity_(capacity), reader_(reader) {}

    [[nodiscard]] bool contains(std::uint64_t offset, std::size_t width) const noexcept {
        return valid_ && offset >= start_ && offset - start_ <= bytes_.size() &&
               width <= bytes_.size() - static_cast<std::size_t>(offset - start_);
    }

    [[nodiscard]] core::Result<std::span<const std::uint8_t>>
    read(std::uint64_t offset, std::size_t width, std::size_t read_ahead) {
        if (!reader_ || width == 0U || width > capacity_ || offset > extent_ || width > extent_ - offset)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "MASM field exceeds its bounded byte window"));
        if (!contains(offset, width)) {
            const auto size = static_cast<std::size_t>(std::min<std::uint64_t>(
                extent_ - offset, std::min(capacity_, std::max(width, read_ahead))));
            valid_ = false;
            bytes_.resize(size);
            const auto result = reader_(offset, bytes_);
            if (!result)
                return std::unexpected(result.error());
            start_ = offset;
            valid_ = true;
        }
        return std::span<const std::uint8_t>{bytes_}.subspan(
            static_cast<std::size_t>(offset - start_), width);
    }

private:
    std::uint64_t extent_{};
    std::size_t capacity_{};
    const ByteReader& reader_;
    std::vector<std::uint8_t> bytes_;
    std::uint64_t start_{};
    bool valid_{};
};

/// One DWORD from an AMD64 IMAGE_RUNTIME_FUNCTION_ENTRY. EndAddress carries the
/// corresponding BeginAddress, and BeginAddress carries its corresponding exclusive end.
/// These roles are not interchangeable with ordinary pointers to the same original RVA.
struct RuntimeFunctionRvaField final {
    std::uint64_t field_offset{};
    std::uint32_t target_rva{};
    std::optional<std::uint32_t> range_begin_rva;
    std::optional<std::uint32_t> range_end_rva;
};

/// Decode the same record format in .pdata and in an UNW_FLAG_CHAININFO tail.
/// A zero record is padding only in the top-level directory, never in a chain.
struct RuntimeFunctionRecord final {
    std::uint32_t begin{};
    std::uint32_t end{};
    std::uint32_t unwind{};
    [[nodiscard]] bool padding() const noexcept { return begin == 0U && end == 0U && unwind == 0U; }
};

[[nodiscard]] inline std::uint32_t runtime_function_dword(std::span<const std::uint8_t> bytes,
                                                          std::size_t offset) noexcept {
    std::uint32_t value{};
    for (std::size_t i{}; i < 4U; ++i)
        value |= static_cast<std::uint32_t>(bytes[offset + i]) << (8U * i);
    return value;
}

[[nodiscard]] inline core::Result<RuntimeFunctionRecord> decode_runtime_function_record(
    std::span<const std::uint8_t> bytes, std::uint32_t image_size, bool allow_padding) {
    if (bytes.size() != 12U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
            "Truncated AMD64 RUNTIME_FUNCTION record"));
    const RuntimeFunctionRecord record{
        runtime_function_dword(bytes, 0U), runtime_function_dword(bytes, 4U), runtime_function_dword(bytes, 8U)};
    if (allow_padding && record.padding())
        return record;
    if (record.begin == 0U || record.begin >= record.end || record.end > image_size ||
        record.unwind == 0U || record.unwind >= image_size)
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
            "Invalid AMD64 RUNTIME_FUNCTION entry"));
    return record;
}

[[nodiscard]] inline std::array<RuntimeFunctionRvaField, 3U> runtime_function_fields(
    const RuntimeFunctionRecord& record, std::uint64_t offset) {
    return {RuntimeFunctionRvaField{offset, record.begin, {}, record.end},
            RuntimeFunctionRvaField{offset + 4U, record.end, record.begin},
            RuntimeFunctionRvaField{offset + 8U, record.unwind, {}}};
}

/// Visit only intersecting top-level records using a bounded byte cache. Consumers can either
/// collect relocation fields for a chunk or discover unwind roots without allocating three
/// candidate objects for every record in a large exception directory.
template <typename Visitor>
[[nodiscard]] inline core::Result<void> visit_runtime_function_records(
    std::uint64_t directory_size, std::uint32_t image_size, std::uint64_t capture_begin,
    std::uint64_t capture_end, const ByteReader& read_bytes, std::stop_token stop, Visitor&& visitor) {
    constexpr std::uint64_t record_size{12U};
    if (directory_size % record_size != 0U || capture_begin > capture_end ||
        capture_end > directory_size || directory_size > maximum_section_bytes || !read_bytes)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
            "Invalid AMD64 exception-directory capture range"));
    if (capture_begin == capture_end)
        return {};
    constexpr std::size_t window_size{64U * 1024U};
    BoundedByteWindow window{directory_size, window_size, read_bytes};
    for (auto offset = capture_begin - capture_begin % record_size; offset < capture_end; offset += record_size) {
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                "AMD64 exception-directory capture cancelled"));
        const auto bytes = window.read(offset, record_size, window_size);
        if (!bytes)
            return std::unexpected(bytes.error());
        const auto record = decode_runtime_function_record(*bytes, image_size, true);
        if (!record)
            return std::unexpected(record.error());
        if (!record->padding())
            if (const auto result = visitor(offset, *record); !result)
                return std::unexpected(result.error());
    }
    return {};
}

/// Ordered directory access shared by exact and interval lookups. The cache belongs to
/// a single pinned image, and the directory is ordered by BeginAddress as required by PE.
[[nodiscard]] inline core::Result<RuntimeFunctionRecord> probe_runtime_function_record(
    std::uint64_t index, std::uint64_t directory_size, std::uint32_t image_size,
    const ByteReader& read_directory, std::map<std::uint64_t, RuntimeFunctionRecord>& probes) {
    constexpr std::uint64_t record_size{12U};
    if (index >= directory_size / record_size)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
            "AMD64 exception directory probe exceeds its extent"));
    if (const auto found = probes.find(index); found != probes.end())
        return found->second;
    std::array<std::uint8_t, record_size> bytes{};
    if (const auto read = read_directory(index * record_size, bytes); !read)
        return std::unexpected(read.error());
    const auto record = decode_runtime_function_record(bytes, image_size, true);
    if (!record)
        return std::unexpected(record.error());
    probes.emplace(index, *record);
    return *record;
}

[[nodiscard]] inline core::Result<std::uint64_t> lower_bound_runtime_function_record(
    std::uint64_t directory_size, std::uint32_t image_size, std::uint32_t begin,
    const ByteReader& read_directory, std::map<std::uint64_t, RuntimeFunctionRecord>& probes) {
    if (directory_size % 12U != 0U || directory_size > maximum_section_bytes || !read_directory)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
            "Invalid AMD64 exception directory for ordered lookup"));
    std::uint64_t first{}, last = directory_size / 12U;
    while (first < last) {
        const auto middle = first + (last - first) / 2U;
        const auto record = probe_runtime_function_record(middle, directory_size, image_size, read_directory, probes);
        if (!record)
            return std::unexpected(record.error());
        if (!record->padding() && record->begin < begin)
            first = middle + 1U;
        else
            last = middle;
    }
    return first;
}

[[nodiscard]] inline core::Result<std::optional<RuntimeFunctionRecord>> find_runtime_function_record(
    std::uint64_t directory_size, std::uint32_t image_size, std::uint32_t begin,
    const ByteReader& read_directory, std::map<std::uint64_t, RuntimeFunctionRecord>& probes) {
    const auto index = lower_bound_runtime_function_record(directory_size, image_size, begin, read_directory, probes);
    if (!index)
        return std::unexpected(index.error());
    if (*index == directory_size / 12U)
        return std::optional<RuntimeFunctionRecord>{};
    const auto record = probe_runtime_function_record(*index, directory_size, image_size, read_directory, probes);
    if (!record)
        return std::unexpected(record.error());
    if (!record->padding() && record->begin == begin)
        return std::optional<RuntimeFunctionRecord>{*record};
    return std::optional<RuntimeFunctionRecord>{};
}

/// Enumerate the runtime intervals wholly contained in a contiguous owned code range.
/// The preceding record is checked too: a partially captured interval is not a leaf
/// function and must not silently escape the unwind-layout checks. Complexity is
/// logarithmic in the directory size plus the number of intersecting records.
[[nodiscard]] inline core::Result<std::vector<RuntimeFunctionRecord>> runtime_function_records_in_range(
    std::uint64_t directory_size, std::uint32_t image_size, std::uint32_t begin, std::uint32_t end,
    const ByteReader& read_directory, std::map<std::uint64_t, RuntimeFunctionRecord>& probes) {
    if (begin >= end || end > image_size)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
            "Invalid owned code interval for AMD64 exception lookup"));
    const auto first = lower_bound_runtime_function_record(directory_size, image_size, begin, read_directory, probes);
    if (!first)
        return std::unexpected(first.error());
    const auto partial = [] {
        return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
            "AMD64 runtime-function interval only partially belongs to captured code"));
    };
    if (*first != 0U) {
        const auto previous = probe_runtime_function_record(*first - 1U, directory_size, image_size,
                                                            read_directory, probes);
        if (!previous)
            return std::unexpected(previous.error());
        if (!previous->padding() && previous->end > begin)
            return partial();
    }
    std::vector<RuntimeFunctionRecord> records;
    for (auto index = *first; index < directory_size / 12U; ++index) {
        const auto record = probe_runtime_function_record(index, directory_size, image_size, read_directory, probes);
        if (!record)
            return std::unexpected(record.error());
        if (record->padding() || record->begin >= end)
            break;
        if (record->begin < begin || record->end > end ||
            (!records.empty() && record->begin < records.back().end))
            return partial();
        if (records.size() >= maximum_reference_candidates)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                "AMD64 runtime-function interval lookup exceeds its record budget"));
        records.push_back(*record);
    }
    return records;
}

/// Enumerates PE runtime intervals owned by code beginning in a captured Listing range.
/// A record may extend beyond the Listing body's last instruction because PE intervals can
/// include executable alignment bytes. Such intervals are returned whole so the caller can
/// capture and validate the uncovered bytes before emitting the matching boundary symbols.
/// A preceding interval is included only when its BeginAddress is the owning function entry;
/// otherwise it belongs to another owner that happens to overlap this Listing range.
[[nodiscard]] inline core::Result<std::vector<RuntimeFunctionRecord>> runtime_function_records_owned_by_range(
    std::uint64_t directory_size, std::uint32_t image_size, std::uint32_t begin, std::uint32_t end,
    std::optional<std::uint32_t> function_entry, const ByteReader& read_directory,
    std::map<std::uint64_t, RuntimeFunctionRecord>& probes) {
    if (begin >= end || end > image_size)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
            "Invalid owned code interval for AMD64 exception lookup"));
    const auto first = lower_bound_runtime_function_record(directory_size, image_size, begin, read_directory, probes);
    if (!first)
        return std::unexpected(first.error());

    std::vector<RuntimeFunctionRecord> records;
    if (*first != 0U && function_entry) {
        const auto previous = probe_runtime_function_record(*first - 1U, directory_size, image_size,
                                                            read_directory, probes);
        if (!previous)
            return std::unexpected(previous.error());
        if (!previous->padding() && previous->begin == *function_entry && previous->end > begin)
            records.push_back(*previous);
    }
    for (auto index = *first; index < directory_size / 12U; ++index) {
        const auto record = probe_runtime_function_record(index, directory_size, image_size, read_directory, probes);
        if (!record)
            return std::unexpected(record.error());
        if (record->padding() || record->begin >= end)
            break;
        if ((!records.empty() && record->begin < records.back().end) ||
            records.size() >= maximum_reference_candidates)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                "Overlapping or excessive AMD64 runtime-function intervals in an owned code range"));
        records.push_back(*record);
    }
    return records;
}

/// Append an indivisible RVA field only if it belongs to the requested output chunk.
[[nodiscard]] inline core::Result<void> append_runtime_function_field(
    std::vector<RuntimeFunctionRvaField>& fields, const RuntimeFunctionRvaField& field,
    std::uint64_t capture_begin, std::uint64_t capture_end) {
    if (field.field_offset >= capture_end || field.field_offset + 4U <= capture_begin)
        return {};
    if (field.field_offset < capture_begin || field.field_offset + 4U > capture_end)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
            "MASM capture splits an AMD64 exception RVA field"));
    if (fields.size() >= maximum_reference_candidates)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
            "AMD64 exception metadata exceeds the bounded reference budget"));
    fields.push_back(field);
    return {};
}

/// Offsets returned by this top-level collector are relative to the exception directory.
[[nodiscard]] inline core::Result<std::vector<RuntimeFunctionRvaField>>
capture_runtime_function_rva_fields(std::uint64_t directory_size, std::uint32_t image_size,
                                    std::uint64_t capture_begin, std::uint64_t capture_end,
                                    const ByteReader& read_bytes, std::stop_token stop = {}) {
    std::vector<RuntimeFunctionRvaField> fields;
    const auto visited = visit_runtime_function_records(directory_size, image_size, capture_begin, capture_end,
        read_bytes, stop, [&](std::uint64_t offset, const RuntimeFunctionRecord& record) -> core::Result<void> {
            for (const auto& field : runtime_function_fields(record, offset))
                if (const auto appended = append_runtime_function_field(fields, field, capture_begin, capture_end);
                    !appended)
                    return std::unexpected(appended.error());
            return {};
        });
    if (!visited)
        return std::unexpected(visited.error());
    return fields;
}

/// Capture the fixed RVA tail of an AMD64 UNWIND_INFO (versions 1 and 2). CountOfCodes counts
/// two-byte slots, including operand payload slots. Round it up to an even count before reading
/// the optional DWORD handler or 12-byte chained record; never scan for address-like integers.
/// Handler-specific C++/SEH payloads and byte-sized prolog offsets have separate semantics.
struct UnwindInfoReferences final {
    std::uint8_t prolog_size{};
    std::vector<RuntimeFunctionRvaField> fields;
    std::optional<std::uint32_t> chained_unwind;
    std::optional<RuntimeFunctionRecord> chained_record;
};

[[nodiscard]] inline core::Result<UnwindInfoReferences> capture_unwind_info_references(
    std::uint32_t unwind_rva, std::uint32_t image_size, const ByteReader& read_image) {
    const auto invalid = [] {
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
            "Invalid or unsupported AMD64 UNWIND_INFO header or tail"));
    };
    if (!read_image || unwind_rva == 0U || unwind_rva % 4U != 0U ||
        unwind_rva >= image_size || image_size - unwind_rva < 4U)
        return invalid();
    std::array<std::uint8_t, 4U> header{};
    if (const auto read = read_image(unwind_rva, header); !read)
        return std::unexpected(read.error());
    const auto version = header[0] & 7U;
    const auto flags = header[0] >> 3U;
    constexpr unsigned handler_flags{3U};
    constexpr unsigned chain_flag{4U};
    if ((version != 1U && version != 2U) || (flags & ~7U) != 0U ||
        ((flags & chain_flag) != 0U && (flags & handler_flags) != 0U))
        return invalid();
    const auto slots = static_cast<std::uint64_t>(header[2]);
    const auto tail = static_cast<std::uint64_t>(unwind_rva) + 4U + ((slots + 1U) & ~std::uint64_t{1U}) * 2U;
    const std::size_t tail_size = flags & chain_flag ? 12U : flags & handler_flags ? 4U : 0U;
    if (tail > image_size || tail_size > image_size - tail)
        return invalid();
    UnwindInfoReferences result;
    result.prolog_size = header[1];
    if (tail_size == 0U)
        return result;
    std::array<std::uint8_t, 12U> storage{};
    const auto bytes = std::span{storage}.first(tail_size);
    if (const auto read = read_image(tail, bytes); !read)
        return std::unexpected(read.error());
    if (flags & chain_flag) {
        const auto record = decode_runtime_function_record(bytes, image_size, false);
        if (!record)
            return std::unexpected(record.error());
        const auto fields = runtime_function_fields(*record, tail);
        result.fields.assign(fields.begin(), fields.end());
        result.chained_unwind = record->unwind;
        result.chained_record = *record;
    } else {
        const auto handler = runtime_function_dword(bytes, 0U);
        if (handler == 0U || handler >= image_size)
            return invalid();
        result.fields.push_back({tail, handler, {}, {}});
    }
    return result;
}

/// Layout facts are distinct from address relocations: CodeOffset and SizeOfProlog are
/// byte counts relative to the runtime-function start, not RVAs. In v1 each real opcode
/// may consume extra operand slots; those payload bytes must not be interpreted as offsets.
struct UnwindLayoutFacts final {
    std::uint8_t prolog_size{};
    bool preserve_entire_range{}; ///< V2 epilog descriptors also depend on code outside the prolog.
    std::vector<std::uint8_t> operation_end_offsets;
    std::optional<RuntimeFunctionRecord> chained_record;
};

[[nodiscard]] inline core::Result<UnwindLayoutFacts> capture_unwind_layout_facts(
    const RuntimeFunctionRecord& record, std::uint32_t image_size, const ByteReader& read_image) {
    const auto info = capture_unwind_info_references(record.unwind, image_size, read_image);
    if (!info)
        return std::unexpected(info.error());
    const auto invalid = [] {
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
            "Invalid AMD64 unwind operation offsets or slot operands"));
    };
    if (record.begin >= record.end || info->prolog_size > record.end - record.begin)
        return invalid();
    std::array<std::uint8_t, 4U> header{};
    if (const auto read = read_image(record.unwind, header); !read)
        return std::unexpected(read.error());
    UnwindLayoutFacts result{info->prolog_size, (header[0] & 7U) == 2U, {}, info->chained_record};
    if (result.preserve_entire_range)
        return result; // Do not interpret v2 epilog descriptors as v1 prolog operations.
    std::vector<std::uint8_t> slots(static_cast<std::size_t>(header[2]) * 2U);
    if (!slots.empty())
        if (const auto read = read_image(static_cast<std::uint64_t>(record.unwind) + 4U, slots); !read)
            return std::unexpected(read.error());
    for (std::size_t slot{}; slot < header[2];) {
        const auto offset = slots[slot * 2U];
        const auto opcode = slots[slot * 2U + 1U] & 0x0FU;
        const auto opinfo = slots[slot * 2U + 1U] >> 4U;
        std::size_t width{1U};
        switch (opcode) {
        case 0U: // UWOP_PUSH_NONVOL
        case 2U: // UWOP_ALLOC_SMALL
        case 3U: // UWOP_SET_FPREG
        case 10U: // UWOP_PUSH_MACHFRAME
            break;
        case 1U: // UWOP_ALLOC_LARGE: OpInfo selects the size representation.
            if (opinfo > 1U)
                return invalid();
            width = opinfo == 0U ? 2U : 3U;
            break;
        case 4U: // UWOP_SAVE_NONVOL
        case 8U: // UWOP_SAVE_XMM128
            width = 2U;
            break;
        case 5U: // UWOP_SAVE_NONVOL_FAR
        case 9U: // UWOP_SAVE_XMM128_FAR
            width = 3U;
            break;
        default:
            return invalid();
        }
        if (width > header[2] - slot || offset > result.prolog_size)
            return invalid();
        // CodeOffset is the address immediately AFTER the operation. Zero can describe
        // a synthetic operation (e.g. a machine frame) at the range start.
        result.operation_end_offsets.push_back(offset);
        slot += width;
    }
    std::ranges::sort(result.operation_end_offsets);
    result.operation_end_offsets.erase(std::unique(result.operation_end_offsets.begin(),
        result.operation_end_offsets.end()), result.operation_end_offsets.end());
    return result;
}

/// Discover unwind roots from the authoritative PE exception directory and follow chained
/// records across section boundaries. Each unique UNWIND_INFO is decoded once per capture.
/// Returned source offsets are RVAs (unlike the directory-relative top-level collector).
[[nodiscard]] inline core::Result<std::vector<RuntimeFunctionRvaField>> capture_unwind_rva_fields(
    std::uint64_t directory_size, std::uint32_t image_size, std::uint64_t capture_begin,
    std::uint64_t capture_end, const ByteReader& read_directory, const ByteReader& read_image,
    std::stop_token stop = {}) {
    if (capture_begin > capture_end || capture_end > image_size)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
            "Invalid AMD64 unwind capture range"));
    std::set<std::uint32_t> pending;
    std::map<std::uint32_t, std::optional<std::uint32_t>> visited;
    const auto schedule = [&](std::uint32_t rva) -> core::Result<void> {
        if (visited.contains(rva) || pending.contains(rva))
            return {};
        if (pending.size() + visited.size() >= maximum_reference_candidates)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                "AMD64 unwind graph exceeds the bounded record budget"));
        pending.emplace(rva);
        return {};
    };
    const auto roots = visit_runtime_function_records(directory_size, image_size, 0U, directory_size,
        read_directory, stop, [&](std::uint64_t, const RuntimeFunctionRecord& record) {
            return schedule(record.unwind);
        });
    if (!roots)
        return std::unexpected(roots.error());
    std::vector<RuntimeFunctionRvaField> fields;
    while (!pending.empty()) {
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                "AMD64 unwind graph capture cancelled"));
        const auto rva = *pending.begin();
        pending.erase(pending.begin());
        const auto info = capture_unwind_info_references(rva, image_size, read_image);
        if (!info)
            return std::unexpected(info.error());
        visited.emplace(rva, info->chained_unwind);
        for (const auto& field : info->fields)
            if (const auto appended = append_runtime_function_field(fields, field, capture_begin, capture_end);
                !appended)
                return std::unexpected(appended.error());
        if (info->chained_unwind)
            if (const auto scheduled = schedule(*info->chained_unwind); !scheduled)
                return std::unexpected(scheduled.error());
    }
    // A visited set prevents unbounded reads, but is not proof that the chain is valid.
    // Each node has at most one outgoing chain edge; mark completed paths in linear graph work.
    std::set<std::uint32_t> complete;
    for (const auto& [root, next] : visited) {
        static_cast<void>(next);
        std::set<std::uint32_t> path;
        std::optional<std::uint32_t> current = root;
        while (current && !complete.contains(*current)) {
            if (!path.emplace(*current).second)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                    "Cyclic AMD64 chained unwind information"));
            current = visited.at(*current);
        }
        complete.insert(path.begin(), path.end());
    }
    std::ranges::sort(fields, {}, &RuntimeFunctionRvaField::field_offset);
    return fields;
}

/// One PE resource data-directory field that stores an image-relative target RVA.
struct ResourceDataRvaField final {
    std::uint32_t field_offset{};
    std::uint32_t target_rva{};
};

/// Walks the bounded PE resource tree and captures every leaf's OffsetToData field without loading resource payloads.
/// The reader is relative to the beginning of IMAGE_DIRECTORY_ENTRY_RESOURCE and should use a bounded page cache.
[[nodiscard]] inline core::Result<std::vector<ResourceDataRvaField>> capture_resource_data_rva_fields(
    std::uint32_t directory_size, std::uint32_t image_size, const ByteReader& read_bytes, std::stop_token stop) {
    constexpr std::size_t maximum_directory_entries{maximum_reference_candidates};
    constexpr std::size_t maximum_directory_nodes{16'384U};
    constexpr std::size_t read_chunk_bytes{64U * 1024U};
    constexpr std::uint32_t directory_header_bytes{16U};
    constexpr std::uint32_t directory_entry_bytes{8U};
    constexpr std::uint32_t data_entry_bytes{16U};
    constexpr std::uint32_t directory_offset_mask{0x7fffffffU};
    constexpr std::uint32_t directory_child_flag{0x80000000U};

    if (directory_size == 0U || directory_size > maximum_section_bytes || image_size == 0U || !read_bytes)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "PE resource directory has an invalid size or reader"));
    const auto read_checked = [&](std::uint32_t offset, std::span<std::uint8_t> destination) -> core::Result<void> {
        if (offset > directory_size || destination.size() > directory_size - offset)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "PE resource directory contains an out-of-range entry"));
        return read_bytes(offset, destination);
    };

    std::vector<std::uint32_t> pending_directories{0U};
    std::unordered_set<std::uint32_t> visited_directories;
    std::vector<ResourceDataRvaField> fields;
    std::vector<std::uint8_t> table_chunk;
    table_chunk.reserve(read_chunk_bytes);
    std::array<std::uint8_t, directory_header_bytes> header{};
    std::array<std::uint8_t, data_entry_bytes> data_entry{};
    std::size_t total_entries{};
    std::size_t cursor{};
    while (cursor < pending_directories.size()) {
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "PE resource directory traversal was cancelled"));
        const auto directory_offset = pending_directories[cursor++];
        if (!visited_directories.emplace(directory_offset).second)
            continue;
        if (visited_directories.size() > maximum_directory_nodes)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "PE resource directory exceeds its node limit"));
        const auto header_read = read_checked(directory_offset, header);
        if (!header_read)
            return std::unexpected(header_read.error());
        const auto named_entries = static_cast<std::uint32_t>(header[12U]) |
                                  (static_cast<std::uint32_t>(header[13U]) << 8U);
        const auto id_entries = static_cast<std::uint32_t>(header[14U]) |
                                (static_cast<std::uint32_t>(header[15U]) << 8U);
        const auto entry_count = named_entries + id_entries;
        if (entry_count > maximum_directory_entries - std::min(total_entries, maximum_directory_entries))
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "PE resource directory exceeds its entry limit"));
        total_entries += entry_count;
        const auto table_offset = static_cast<std::uint64_t>(directory_offset) + directory_header_bytes;
        const auto table_size = static_cast<std::uint64_t>(entry_count) * directory_entry_bytes;
        if (table_offset > directory_size || table_size > directory_size - table_offset)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "PE resource directory entry table is truncated"));

        std::uint32_t entries_read{};
        while (entries_read < entry_count) {
            if (stop.stop_requested())
                return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                         "PE resource directory traversal was cancelled"));
            const auto chunk_entries = std::min<std::uint32_t>(
                static_cast<std::uint32_t>(read_chunk_bytes / directory_entry_bytes), entry_count - entries_read);
            const auto chunk_size = static_cast<std::size_t>(chunk_entries) * directory_entry_bytes;
            table_chunk.resize(chunk_size);
            const auto chunk_offset = static_cast<std::uint32_t>(table_offset +
                static_cast<std::uint64_t>(entries_read) * directory_entry_bytes);
            const auto table_read = read_checked(chunk_offset, table_chunk);
            if (!table_read)
                return std::unexpected(table_read.error());
            for (std::size_t byte_offset{}; byte_offset < table_chunk.size(); byte_offset += directory_entry_bytes) {
                const auto child = static_cast<std::uint32_t>(table_chunk[byte_offset + 4U]) |
                                   (static_cast<std::uint32_t>(table_chunk[byte_offset + 5U]) << 8U) |
                                   (static_cast<std::uint32_t>(table_chunk[byte_offset + 6U]) << 16U) |
                                   (static_cast<std::uint32_t>(table_chunk[byte_offset + 7U]) << 24U);
                const auto child_offset = child & directory_offset_mask;
                if ((child & directory_child_flag) != 0U) {
                    if (pending_directories.size() >= maximum_directory_nodes)
                        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                                 "PE resource directory exceeds its pending-node limit"));
                    pending_directories.push_back(child_offset);
                    continue;
                }
                const auto leaf_read = read_checked(child_offset, data_entry);
                if (!leaf_read)
                    return std::unexpected(leaf_read.error());
                const auto target_rva = static_cast<std::uint32_t>(data_entry[0U]) |
                                        (static_cast<std::uint32_t>(data_entry[1U]) << 8U) |
                                        (static_cast<std::uint32_t>(data_entry[2U]) << 16U) |
                                        (static_cast<std::uint32_t>(data_entry[3U]) << 24U);
                const auto payload_size = static_cast<std::uint32_t>(data_entry[4U]) |
                                          (static_cast<std::uint32_t>(data_entry[5U]) << 8U) |
                                          (static_cast<std::uint32_t>(data_entry[6U]) << 16U) |
                                          (static_cast<std::uint32_t>(data_entry[7U]) << 24U);
                if (target_rva >= image_size || payload_size > image_size - target_rva)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                             "PE resource payload RVA exceeds the mapped image"));
                fields.push_back({child_offset, target_rva});
                if (fields.size() > maximum_directory_entries)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                             "PE resource directory exceeds its leaf limit"));
            }
            entries_read += chunk_entries;
        }
    }
    std::ranges::sort(fields, {}, &ResourceDataRvaField::field_offset);
    fields.erase(std::unique(fields.begin(), fields.end(), [](const auto& left, const auto& right) {
        return left.field_offset == right.field_offset;
    }), fields.end());
    return fields;
}

/// Appends one bounded text fragment to a staged file or another caller-owned sink.
using TextSink = std::function<bool(std::string_view)>;

/// MASM text and bounded diagnostics for one original section.
struct Output final {
    std::string relative_path;
    std::string content;
    std::vector<std::string> diagnostics;
    std::size_t raw_byte_count{};
    std::size_t relocation_count{};
    bool compile_ready{};
    /// Known reconstruction failures, independent of whether assembler errors are commented out.
    /// False does not imply executable equivalence.
    bool has_materialization_errors{};
};

/// Streaming result that avoids retaining the complete section byte array and generated source text.
struct StreamSummary final {
    std::string relative_path;
    std::vector<std::string> diagnostics;
    std::size_t raw_byte_count{};
    std::size_t relocation_count{};
    std::size_t output_byte_count{};
    bool compile_ready{};
    /// Known reconstruction failures, independent of whether assembler errors are commented out.
    /// False does not imply executable equivalence.
    bool has_materialization_errors{};
};

/// Returns the physical path for one independently generated artifact-chain part.
[[nodiscard]] inline std::string section_part_relative_path(std::string_view artifact_name, std::uint32_t part_index) {
    const auto safe_artifact = safe_section_file_stem(artifact_name);
    if (part_index == 1U)
        return "asm/" + safe_artifact + ".asm";
    return "asm/" + safe_artifact + "_part_" + std::to_string(part_index) + ".inc";
}

/// Database-free deterministic generator for standalone data-section MASM objects.
class MaterializationService final {
public:
    /// Renders one captured section without querying project state or performing filesystem I/O.
    [[nodiscard]] core::Result<Output> materialize(const Input& input) const {
        Output output;
        const auto section_size = input.section_size == 0U ? input.original_bytes.size() : input.section_size;
        if (input.original_bytes.size() != section_size)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument,
                                  "In-memory MASM input byte count does not match its section size"));
        const ByteReader reader = [&input](std::uint64_t offset,
                                           std::span<std::uint8_t> destination) -> core::Result<void> {
            if (offset > input.original_bytes.size() || destination.size() > input.original_bytes.size() - offset)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "MASM byte reader request exceeds the captured section"));
            std::ranges::copy(std::span<const std::uint8_t>{input.original_bytes}.subspan(
                                  static_cast<std::size_t>(offset), destination.size()),
                              destination.begin());
            return {};
        };
        const TextSink sink = [&output](std::string_view fragment) {
            output.content.append(fragment);
            return true;
        };
        const auto rendered = materialize_to(input, reader, sink);
        if (!rendered)
            return std::unexpected(rendered.error());
        output.relative_path = rendered->relative_path;
        output.diagnostics = rendered->diagnostics;
        output.raw_byte_count = rendered->raw_byte_count;
        output.relocation_count = rendered->relocation_count;
        output.compile_ready = rendered->compile_ready;
        output.has_materialization_errors = rendered->has_materialization_errors;
        return output;
    }

    /// Streams a section through a fixed 64 KiB byte window and a buffered text sink.
    /// @param input Section metadata and bounded symbol/reference overlays.
    /// @param read_bytes Indexed immutable-memory reader; each request is at most 64 KiB.
    /// @param write_text Staged-file writer; it receives buffered fragments rather than per-byte callbacks.
    /// @return Counts and concise diagnostics without retaining the full input bytes or output text.
    [[nodiscard]] core::Result<StreamSummary> materialize_to(
        const Input& input, const ByteReader& read_bytes, const TextSink& write_text,
        std::optional<SectionChunkRange> part = std::nullopt, std::uint32_t part_count = 1U) const {
        const auto section_size = input.section_size == 0U ? input.original_bytes.size() : input.section_size;
        if (input.section_name.empty() || input.section_name.size() > 128U ||
            !valid_coff_section_alias(input.section_name) || input.start.space.empty() ||
            section_size == 0U || section_size > input.maximum_section_bytes || !read_bytes || !write_text ||
            (!input.original_bytes.empty() && input.original_bytes.size() != section_size) ||
            input.maximum_output_bytes == 0U || (input.pointer_size != 4U && input.pointer_size != 8U) ||
            (!input.artifact_name.empty() && input.artifact_name.size() > 128U) ||
            input.symbols.size() > input.maximum_symbols || input.data_objects.size() > input.maximum_data_objects ||
            input.relocations.size() > input.maximum_relocations ||
            input.import_slots.size() > input.maximum_import_slots ||
            section_size - 1U > std::numeric_limits<std::uint64_t>::max() - input.start.offset)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument,
                                  "MASM data-section input has an invalid COFF section name, range, bytes, or limits"));

        StreamSummary output;
        const auto safe_section = safe_section_file_stem(input.section_name);
        const auto artifact_name = input.artifact_name.empty() ? std::string_view{input.section_name}
                                                               : std::string_view{input.artifact_name};
        const auto safe_artifact = safe_section_file_stem(artifact_name);
        const auto extent = static_cast<std::uint64_t>(section_size);
        const auto render_begin = part ? part->begin_offset : 0U;
        const auto render_end = part ? part->end_offset : extent;
        if (render_begin >= render_end || render_end > extent || part_count == 0U ||
            (part && (part->part_index == 0U || part->part_index > part_count)) || (!part && part_count != 1U))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "MASM output part has an invalid range or index"));
        output.relative_path = part ? section_part_relative_path(artifact_name, part->part_index)
                                    : "asm/" + safe_artifact + ".asm";
        std::map<std::uint64_t, std::vector<const Symbol*>> symbols_at;
        std::map<std::uint64_t, std::vector<const DataObjectRoot*>> data_objects_at;
        std::map<std::string, std::uint64_t, std::less<>> section_defined_names;
        std::map<std::string, std::uint64_t, std::less<>> defined_names;
        std::map<std::uint64_t, const Relocation*> relocations_at;
        std::map<std::uint64_t, const ImportSlot*> imports_at;
        std::map<std::uint64_t, const UnresolvedReferenceField*> unresolved_references_at;
        bool preflight_error{};
        std::map<std::string, SymbolKind, std::less<>> external_names;
        std::set<std::string, std::less<>> section_owned_link_names;

        for (const auto& symbol : input.symbols) {
            if (!valid_masm_identifier(symbol.link_name) || symbol.offset >= extent)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::invalid_argument,
                                      "MASM section symbol has an invalid name or lies outside the section"));
            if (const auto existing = section_defined_names.find(symbol.link_name);
                existing != section_defined_names.end()) {
                if (existing->second != symbol.offset)
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "One MASM linker symbol is assigned to multiple section offsets"));
                continue;
            }
            section_defined_names.emplace(symbol.link_name, symbol.offset);
            section_owned_link_names.emplace(symbol.link_name);
            if (symbol.offset >= render_begin && symbol.offset < render_end) {
                defined_names.emplace(symbol.link_name, symbol.offset);
                symbols_at[symbol.offset].push_back(std::addressof(symbol));
            }
        }
        for (const auto& link_name : input.sibling_part_symbol_link_names) {
            if (!valid_masm_identifier(link_name))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "MASM sibling-part symbol has an invalid linker name"));
            section_owned_link_names.emplace(link_name);
        }
        for (const auto& link_name : input.local_code_target_link_names) {
            if (!valid_masm_identifier(link_name))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "MASM supporting code target has an invalid linker name"));
            section_owned_link_names.emplace(link_name);
        }
        for (const auto& declaration : input.supporting_code_extern_declarations)
            if (!declaration.starts_with("EXTERN ") || declaration.size() > 8192U ||
                declaration.find_first_of("\r\n") != std::string::npos ||
                (!declaration.ends_with(":PROC") && !declaration.ends_with(":QWORD") &&
                 !declaration.ends_with(":BYTE")))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "MASM supporting code has an invalid external declaration"));
        // Supporting procedures share the section module, so only live directives alter its assembly structure;
        // comment-only diagnostics from non-strict rendering are safe to retain verbatim.
        if (input.supporting_code_definitions.size() > input.maximum_output_bytes)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "MASM supporting code definitions exceed the output limit"));
        if (contains_masm_directive(input.supporting_code_definitions, "END"))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "MASM supporting code definitions must not contain an END directive"));
        if (contains_active_masm_error_directive(input.supporting_code_definitions))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "MASM supporting code definitions contain an active assembler error directive"));
        for (auto& [offset, labels] : symbols_at) {
            static_cast<void>(offset);
            std::ranges::sort(labels, {},
                              [](const Symbol* symbol) { return std::tie(symbol->link_name, symbol->display_name); });
        }
        for (const auto& data_object : input.data_objects) {
            if (data_object.offset >= extent || (data_object.string_value && data_object.string_text.size() > 4096U))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "MASM data-object root has an invalid section offset or oversized string comment"));
            if (data_object.offset >= render_begin && data_object.offset < render_end) {
                const auto declared = data_object.data_size;
                if (part && declared != 0U &&
                    (declared > extent - data_object.offset || data_object.offset + declared > render_end))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "MASM chunk range splits a typed or string data-object root"));
                data_objects_at[data_object.offset].push_back(std::addressof(data_object));
            }
        }
        for (auto& [offset, roots] : data_objects_at) {
            static_cast<void>(offset);
            std::ranges::sort(roots, [](const DataObjectRoot* left, const DataObjectRoot* right) {
                return std::tie(left->data_type_id, left->display_type_name, left->string_value,
                                left->unicode_string, left->string_text, left->data_size) <
                       std::tie(right->data_type_id, right->display_type_name, right->string_value,
                                right->unicode_string, right->string_text, right->data_size);
            });
        }
        std::vector<std::uint64_t> global_symbol_offsets;
        global_symbol_offsets.reserve(input.symbols.size());
        for (const auto& symbol : input.symbols)
            if (symbol.kind == SymbolKind::global)
                global_symbol_offsets.push_back(symbol.offset);
        std::ranges::sort(global_symbol_offsets);
        global_symbol_offsets.erase(std::unique(global_symbol_offsets.begin(), global_symbol_offsets.end()),
                                    global_symbol_offsets.end());
        const auto inferred_global_span = [&global_symbol_offsets](std::uint64_t offset) {
            const auto next = std::ranges::upper_bound(global_symbol_offsets, offset);
            return next == global_symbol_offsets.end() ? std::uint64_t{} : *next - offset;
        };

        std::map<std::string, const core::DataTypeDescriptor*, std::less<>> types_by_id;
        for (const auto& type : input.data_types)
            types_by_id.try_emplace(type.id, std::addressof(type));
        const auto find_type = [&types_by_id](std::string_view id) -> const core::DataTypeDescriptor* {
            const auto found = types_by_id.find(id);
            return found == types_by_id.end() ? nullptr : found->second;
        };
        const auto layout_type = [&find_type](std::string_view id) {
            const core::DataTypeDescriptor* type = find_type(id);
            for (std::size_t depth{}; type && type->kind == core::DataTypeKind::typedef_type && depth < 16U; ++depth)
                type = find_type(type->element_type);
            return type;
        };
        const auto global_declared_size = [&find_type, &layout_type](const Symbol& symbol) {
            const auto* declared_type = find_type(symbol.data_type_id);
            if (declared_type && declared_type->size != 0U)
                return declared_type->size;
            const auto* resolved_type = layout_type(symbol.data_type_id);
            if (resolved_type && resolved_type->size != 0U)
                return resolved_type->size;
            return symbol.data_size;
        };
        const auto data_object_declared_size = [&find_type, &layout_type, extent](const DataObjectRoot& root) {
            if (root.string_value)
                return std::min<std::uint64_t>(root.data_size, extent - root.offset);
            const auto* declared_type = find_type(root.data_type_id);
            if (declared_type && declared_type->size != 0U)
                return std::min<std::uint64_t>(declared_type->size, extent - root.offset);
            const auto* resolved_type = layout_type(root.data_type_id);
            if (resolved_type && resolved_type->size != 0U)
                return std::min<std::uint64_t>(resolved_type->size, extent - root.offset);
            return std::min<std::uint64_t>(root.data_size, extent - root.offset);
        };
        const auto type_name = [&find_type](const auto& self, std::string_view id, std::size_t depth) -> std::string {
            const auto* type = find_type(id);
            if (!type || depth >= 16U)
                return "unknown";
            if (type->kind == core::DataTypeKind::array) {
                const auto element = self(self, type->element_type, depth + 1U);
                return element + "[" + std::to_string(type->element_count) + "]";
            }
            auto name = !type->source_name.empty() ? type->source_name : type->name;
            const bool generated_placeholder = name.starts_with("ghidra_type_");
            if (generated_placeholder && (type->kind == core::DataTypeKind::pointer ||
                                           type->kind == core::DataTypeKind::typedef_type)) {
                const auto target = self(self, type->element_type, depth + 1U);
                if (type->kind == core::DataTypeKind::typedef_type)
                    return target;
                return (target == "unknown" ? std::string{"void"} : target) + "*";
            }
            if (name.empty() || generated_placeholder)
                name = "unknown";
            if (!type->namespace_name.empty() && name.find("::") == std::string::npos)
                name = type->namespace_name + "::" + name;
            return name;
        };
        const auto type_declaration = [&layout_type, &type_name](const auto& self, std::string_view id,
                                                                 std::string_view symbol_name,
                                                                 std::size_t depth) -> std::string {
            const auto* type = layout_type(id);
            if (!type || depth >= 16U)
                return "unknown " + std::string{symbol_name};
            if (type->kind == core::DataTypeKind::array)
                return self(self, type->element_type,
                            std::string{symbol_name} + "[" + std::to_string(type->element_count) + "]", depth + 1U);
            return type_name(type_name, id, depth) + " " + std::string{symbol_name};
        };
        struct LayoutComment final {
            std::uint64_t end{};
            std::size_t depth{};
            std::string text;
        };
        std::map<std::uint64_t, std::vector<LayoutComment>> layout_comments_at;
        struct LayoutRoot final {
            std::uint64_t offset{};
            std::uint64_t size{};
            std::string_view data_type_id;
        };
        std::vector<LayoutRoot> layout_roots;
        layout_roots.reserve(input.symbols.size() + input.data_objects.size());
        for (const auto& symbol : input.symbols)
            if (symbol.kind == SymbolKind::global && symbol.offset >= render_begin && symbol.offset < render_end &&
                !symbol.data_type_id.empty())
                layout_roots.push_back({symbol.offset, global_declared_size(symbol), symbol.data_type_id});
        for (const auto& data_object : input.data_objects) {
            if (data_object.offset < render_begin || data_object.offset >= render_end)
                continue;
            const auto labels = symbols_at.find(data_object.offset);
            if (labels != symbols_at.end() &&
                std::ranges::any_of(labels->second,
                                    [](const Symbol* symbol) { return symbol->kind == SymbolKind::global; }))
                continue;
            // A string root already has a semantic value comment. Expanding its
            // character array into one layout comment per byte obscures that
            // value without adding useful structure information.
            if (!data_object.string_value && !data_object.data_type_id.empty())
                layout_roots.push_back(
                    {data_object.offset, data_object_declared_size(data_object), data_object.data_type_id});
        }
        constexpr std::size_t maximum_layout_comments_per_symbol{2048U};
        constexpr std::size_t maximum_layout_comments_per_section{131'072U};
        constexpr std::size_t maximum_array_elements_to_render{128U};
        constexpr std::size_t maximum_layout_depth{16U};
        std::size_t layout_comment_count{};
        for (const auto& root : layout_roots) {
            if (root.offset >= extent || root.data_type_id.empty())
                continue;
            const auto* root_type = layout_type(root.data_type_id);
            if (!root_type ||
                (root_type->kind != core::DataTypeKind::structure &&
                 root_type->kind != core::DataTypeKind::union_type && root_type->kind != core::DataTypeKind::array))
                continue;
            const auto available = extent - root.offset;
            const auto declared_size = root.size;
            const auto root_size = std::min<std::uint64_t>(declared_size, available);
            if (root_size == 0U)
                continue;
            std::size_t root_layout_comment_count{};
            const auto add_comment = [&](std::uint64_t offset, std::uint64_t size, std::size_t depth,
                                         std::string text) {
                if (size == 0U || offset >= extent || depth > maximum_layout_depth ||
                    layout_comment_count >= maximum_layout_comments_per_section ||
                    root_layout_comment_count >= maximum_layout_comments_per_symbol)
                    return false;
                const auto end = offset + std::min(size, extent - offset);
                layout_comments_at[offset].push_back({end, depth, std::move(text)});
                ++layout_comment_count;
                ++root_layout_comment_count;
                return true;
            };
            bool truncated{};
            const auto visit = [&](const auto& self, std::string_view type_id, std::uint64_t base,
                                   std::uint64_t available_size, std::size_t depth,
                                   std::unordered_set<std::string>& active_types) -> void {
                if (depth > maximum_layout_depth || layout_comment_count >= maximum_layout_comments_per_section)
                    return;
                const auto* type = layout_type(type_id);
                if (!type || !active_types.emplace(type->id).second)
                    return;
                if (type->kind == core::DataTypeKind::structure || type->kind == core::DataTypeKind::union_type) {
                    if (type->fields.size() > maximum_layout_comments_per_symbol - root_layout_comment_count) {
                        const auto remaining_fields = type->fields.size();
                        if (add_comment(base, available_size, depth + 1U,
                                        "... " + std::to_string(remaining_fields) +
                                            " structure fields omitted by the annotation limit"))
                            truncated = true;
                        active_types.erase(type->id);
                        return;
                    }
                    std::vector<const core::DataTypeField*> fields;
                    fields.reserve(type->fields.size());
                    for (const auto& field : type->fields)
                        fields.push_back(std::addressof(field));
                    std::ranges::stable_sort(fields, [](const auto* left, const auto* right) {
                        return std::tie(left->offset, left->ordinal) < std::tie(right->offset, right->ordinal);
                    });
                    for (const auto* field : fields) {
                        if (field->offset >= available_size)
                            continue;
                        const auto* field_type = layout_type(field->type_id);
                        const auto declared_field_size =
                            field->length != 0U ? field->length : (field_type ? field_type->size : 0U);
                        const auto field_size =
                            std::min<std::uint64_t>(declared_field_size, available_size - field->offset);
                        if (field_size == 0U)
                            continue;
                        const auto child_name = field->name.empty() ? "<unnamed>" : field->name;
                        const auto child_type_name = type_name(type_name, field->type_id, 0U);
                        if (!add_comment(base + field->offset, field_size, depth + 1U,
                                         "+ " + child_name + " : " + child_type_name)) {
                            truncated = true;
                            break;
                        }
                        if (field_type && (field_type->kind == core::DataTypeKind::structure ||
                                           field_type->kind == core::DataTypeKind::union_type ||
                                           field_type->kind == core::DataTypeKind::array))
                            self(self, field->type_id, base + field->offset, field_size, depth + 1U, active_types);
                    }
                } else if (type->kind == core::DataTypeKind::array) {
                    const auto* element_type = layout_type(type->element_type);
                    const auto element_size = element_type && element_type->size != 0U
                                                  ? static_cast<std::uint64_t>(element_type->size)
                                                  : (type->element_count != 0U && available_size != 0U &&
                                                             available_size % type->element_count == 0U
                                                         ? available_size / type->element_count
                                                         : 0U);
                    const auto count =
                        element_size == 0U
                            ? 0U
                            : std::min<std::uint64_t>({type->element_count, available_size / element_size,
                                                       maximum_array_elements_to_render});
                    for (std::uint64_t index{}; index < count; ++index) {
                        const auto element_offset = base + index * element_size;
                        const auto element_label =
                            "[" + std::to_string(index) + "] : " + type_name(type_name, type->element_type, 0U);
                        if (!add_comment(element_offset, element_size, depth + 1U, element_label)) {
                            truncated = true;
                            break;
                        }
                        if (element_type && (element_type->kind == core::DataTypeKind::structure ||
                                             element_type->kind == core::DataTypeKind::union_type ||
                                             element_type->kind == core::DataTypeKind::array))
                            self(self, type->element_type, element_offset, element_size, depth + 1U, active_types);
                    }
                    if (count < type->element_count && count != 0U) {
                        const auto omitted_offset = base + count * element_size;
                        if (omitted_offset < base + available_size &&
                            layout_comment_count < maximum_layout_comments_per_section &&
                            root_layout_comment_count < maximum_layout_comments_per_symbol) {
                            layout_comments_at[omitted_offset].push_back(
                                {base + available_size, depth + 1U,
                                 "... " + std::to_string(type->element_count - count) +
                                     " remaining array elements omitted"});
                            ++layout_comment_count;
                            ++root_layout_comment_count;
                        }
                    }
                }
                active_types.erase(type->id);
            };
            std::unordered_set<std::string> active_types;
            visit(visit, root.data_type_id, root.offset, root_size, 0U, active_types);
            if (truncated && layout_comment_count < maximum_layout_comments_per_section &&
                root_layout_comment_count < maximum_layout_comments_per_symbol) {
                layout_comments_at[root.offset + root_size].push_back(
                    {root.offset + root_size, 1U, "... remaining layout annotations omitted"});
                ++layout_comment_count;
                ++root_layout_comment_count;
            }
        }
        if (layout_comment_count >= maximum_layout_comments_per_section)
            output.diagnostics.push_back(
                "Section layout comments reached their 131072-entry cap; remaining aggregates are left byte-only.");
        for (auto& [offset, comments] : layout_comments_at) {
            static_cast<void>(offset);
            std::ranges::stable_sort(comments, [](const auto& left, const auto& right) {
                if (left.depth != right.depth)
                    return left.depth < right.depth;
                return left.text < right.text;
            });
        }

        std::set<std::uint64_t> typed_root_ends;
        for (const auto& [offset, labels] : symbols_at) {
            for (const auto* symbol : labels) {
                if ((symbol->kind != SymbolKind::global && symbol->kind != SymbolKind::linker) || offset >= extent)
                    continue;
                const auto declared_size = symbol->kind == SymbolKind::linker
                                               ? static_cast<std::uint64_t>(symbol->data_size)
                                               : global_declared_size(*symbol);
                const auto effective_size = declared_size != 0U ? declared_size : inferred_global_span(offset);
                const auto bounded_size = std::min<std::uint64_t>(effective_size, extent - offset);
                if (part && bounded_size != 0U && offset + bounded_size > render_end)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument, "MASM chunk range splits a global data object"));
                if (bounded_size != 0U)
                    typed_root_ends.emplace(offset + bounded_size);
            }
        }
        for (const auto& data_object : input.data_objects) {
            if (data_object.offset < render_begin || data_object.offset >= render_end)
                continue;
            const auto labels = symbols_at.find(data_object.offset);
            if (labels != symbols_at.end() &&
                std::ranges::any_of(labels->second,
                                    [](const Symbol* symbol) { return symbol->kind == SymbolKind::global; }))
                continue;
            const auto bounded_size = data_object_declared_size(data_object);
            if (part && bounded_size != 0U && data_object.offset + bounded_size > render_end)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument, "MASM chunk range splits a typed data-object root"));
            if (bounded_size != 0U)
                typed_root_ends.emplace(data_object.offset + bounded_size);
        }

        std::vector<const Relocation*> ordered_relocations;
        ordered_relocations.reserve(input.relocations.size());
        for (const auto& relocation : input.relocations) {
            const auto width = static_cast<std::uint64_t>(relocation.width);
            const auto expected_width = relocation.encoding == RelocationEncoding::pointer
                                            ? static_cast<std::uint64_t>(input.pointer_size)
                                            : 4U;
            if (relocation.width != expected_width || relocation.offset > extent ||
                width > extent - relocation.offset || !valid_masm_identifier(relocation.target_link_name)) {
                preflight_error = true;
                output.diagnostics.push_back("Unsupported or out-of-range relocation at section offset " +
                                             hex(relocation.offset) + "; original bytes retained.");
                continue;
            }
            if (part && relocation.offset < render_end && relocation.offset + width > render_begin &&
                (relocation.offset < render_begin || relocation.offset + width > render_end))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument, "MASM chunk range splits a relocation field"));
            if (relocation.offset < render_begin || relocation.offset >= render_end)
                continue;
            ordered_relocations.push_back(std::addressof(relocation));
        }
        for (const auto& slot : input.import_slots) {
            const auto width = static_cast<std::uint64_t>(slot.width);
            if (width == 0U || slot.offset > extent || width > extent - slot.offset || slot.api_name.empty()) {
                preflight_error = true;
                output.diagnostics.push_back("Invalid import slot at section offset " + hex(slot.offset) +
                                             "; original bytes retained without annotation.");
                continue;
            }
            if (part && slot.offset < render_end && slot.offset + width > render_begin &&
                (slot.offset < render_begin || slot.offset + width > render_end))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "MASM chunk range splits an import slot"));
            if (slot.offset < render_begin || slot.offset >= render_end)
                continue;
            imports_at.try_emplace(slot.offset, std::addressof(slot));
        }

        std::set<std::uint64_t> mandatory_unresolved_offsets;
        for (const auto& reference : input.unresolved_reference_fields) {
            const auto width = static_cast<std::uint64_t>(reference.width);
            if ((width != 4U && width != input.pointer_size) || reference.description.empty() ||
                reference.offset > extent || width > extent - reference.offset) {
                preflight_error = true;
                output.diagnostics.push_back("Invalid unresolved-reference field at section offset " +
                                             hex(reference.offset) + "; original bytes retained.");
                continue;
            }
            if (part && reference.offset < render_end && reference.offset + width > render_begin &&
                (reference.offset < render_begin || reference.offset + width > render_end))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument, "MASM chunk range splits an unresolved reference field"));
            if (reference.offset < render_begin || reference.offset >= render_end)
                continue;
            if (reference.mandatory)
                mandatory_unresolved_offsets.emplace(reference.offset);
            const auto [existing, inserted] =
                unresolved_references_at.try_emplace(reference.offset, std::addressof(reference));
            if (!inserted && (reference.width > existing->second->width ||
                (reference.width == existing->second->width &&
                 std::tie(reference.mandatory, reference.description, reference.target_entity_id) >
                 std::tie(existing->second->mandatory, existing->second->description, existing->second->target_entity_id))))
                existing->second = std::addressof(reference);
        }

        std::map<std::uint64_t, std::vector<const ImportSlot*>> import_comments;
        for (const auto& [offset, slot] : imports_at)
            import_comments[offset].push_back(slot);
        enum class FieldKind : std::uint8_t { relocation, import_slot, unresolved };
        struct FieldClaim {
            std::uint64_t begin;
            std::uint64_t end;
            FieldKind kind;
            const Relocation* relocation{};
        };
        std::vector<FieldClaim> claims;
        claims.reserve(ordered_relocations.size() + imports_at.size() + unresolved_references_at.size());
        for (const auto* item : ordered_relocations)
            claims.push_back({item->offset, item->offset + item->width, FieldKind::relocation, item});
        for (const auto& [offset, slot] : imports_at)
            claims.push_back({offset, offset + slot->width, FieldKind::import_slot});
        for (const auto& [offset, field] : unresolved_references_at)
            claims.push_back({offset, offset + field->width, FieldKind::unresolved});
        std::ranges::sort(claims, [](const auto& left, const auto& right) {
            return std::tie(left.begin, left.end, left.kind) < std::tie(right.begin, right.end, right.kind);
        });
        std::set<std::uint64_t> conflicting_imports;
        std::set<std::uint64_t> conflicting_unresolved;
        visit_overlapping_field_groups(claims.begin(), claims.end(),
            [](const auto& field) { return field.begin; },
            [](const auto& field) { return field.end; },
            [&](auto first, auto last, std::uint64_t) {
                const auto relocation = std::find_if(first, last, [](const auto& field) {
                    return field.kind == FieldKind::relocation;
                });
                const auto import = std::find_if(first, last, [](const auto& field) {
                    return field.kind == FieldKind::import_slot;
                });
                const auto& selected = relocation != last ? *relocation->relocation : Relocation{};
                const auto equivalent_relocation = [&](const auto& field) {
                    if (field.kind != FieldKind::relocation)
                        return false;
                    const auto& item = *field.relocation;
                    return item.offset == selected.offset && item.width == selected.width &&
                           item.encoding == selected.encoding && item.target_link_name == selected.target_link_name &&
                           item.target_kind == selected.target_kind && item.addend == selected.addend;
                };
                if (relocation != last && import != last) {
                    const auto& slot = *imports_at.at(import->begin);
                    const auto import_is_same_pointer_storage = [&](const auto& field) {
                        if (field.kind == FieldKind::import_slot)
                            return field.begin == slot.offset && field.end - field.begin == slot.width;
                        return field.kind == FieldKind::relocation && field.begin == slot.offset &&
                               field.end - field.begin == slot.width &&
                               field.relocation->encoding == RelocationEncoding::pointer &&
                               equivalent_relocation(field);
                    };
                    if (std::all_of(first, last, import_is_same_pointer_storage)) {
                        // The import-table record identifies this exact pointer cell. Preserve its captured bytes;
                        // emitting a second symbolic relocation would reinterpret the IAT storage.
                        return;
                    }
                }
                if (relocation != last && import == last &&
                    std::ranges::all_of(first, last, [&](const auto& field) {
                        if (field.kind == FieldKind::relocation)
                            return equivalent_relocation(field);
                        // A resolved field can subsume weak interior annotations, but cannot
                        // erase a missing or conflicting field independently proven by PE metadata.
                        return field.kind == FieldKind::unresolved &&
                               !mandatory_unresolved_offsets.contains(field.begin) &&
                               field.begin >= selected.offset && field.end <= selected.offset + selected.width;
                    })) {
                    const auto best = std::min_element(first, last, [](const auto& left, const auto& right) {
                        if (left.kind != FieldKind::relocation || right.kind != FieldKind::relocation)
                            return left.kind == FieldKind::relocation;
                        return std::tie(left.relocation->target_display_name, left.relocation->target_entity_id) <
                               std::tie(right.relocation->target_display_name, right.relocation->target_entity_id);
                    });
                    relocations_at.emplace(selected.offset, best->relocation);
                    return;
                }
                if (std::next(first) == last)
                    return;
                preflight_error = true;
                output.diagnostics.push_back("Overlapping relocation or storage fields at section offset " +
                                             hex(first->begin) + "; original bytes retained.");
                // Reject the entire conflict component, not just the last overlapping field. Raw rendering
                // still emits every byte and every real symbol; conflicting comments cannot skip events.
                for (auto item = first; item != last; ++item) {
                    if (item->kind == FieldKind::import_slot)
                        conflicting_imports.emplace(item->begin);
                    else if (item->kind == FieldKind::unresolved)
                        conflicting_unresolved.emplace(item->begin);
                }
            });
        std::vector<std::uint64_t> relocations_with_interior_labels;
        auto interior_symbol = symbols_at.begin();
        for (const auto& [relocation_offset, relocation] : relocations_at) {
            while (interior_symbol != symbols_at.end() && interior_symbol->first <= relocation_offset)
                ++interior_symbol;
            if (interior_symbol != symbols_at.end() && interior_symbol->first < relocation_offset + relocation->width) {
                preflight_error = true;
                output.diagnostics.push_back("Symbol label inside relocation at section offset " +
                                             hex(interior_symbol->first) + "; original bytes retained.");
                relocations_with_interior_labels.push_back(relocation_offset);
            }
        }
        for (const auto offset : relocations_with_interior_labels)
            relocations_at.erase(offset);
        std::set<std::uint64_t> grouped_import_slot_offsets;
        for (const auto& [offset, slot] : imports_at) {
            const auto end = offset + slot->width;
            if (slot->width > 16U || conflicting_imports.contains(offset))
                continue;
            const auto interior_symbol = symbols_at.upper_bound(offset);
            if (interior_symbol != symbols_at.end() && interior_symbol->first < end)
                continue;
            const auto interior_relocation = relocations_at.lower_bound(offset);
            if (interior_relocation != relocations_at.end() && interior_relocation->first < end)
                continue;
            const auto interior_slot = std::next(imports_at.find(offset));
            if (interior_slot != imports_at.end() && interior_slot->first < end)
                continue;
            const auto overlapping_unresolved = unresolved_references_at.lower_bound(offset);
            if (overlapping_unresolved != unresolved_references_at.end() && overlapping_unresolved->first < end)
                continue;
            const auto preceding_unresolved = unresolved_references_at.lower_bound(offset);
            if (preceding_unresolved != unresolved_references_at.begin()) {
                const auto& [previous_offset, previous] = *std::prev(preceding_unresolved);
                if (previous_offset + previous->width > offset)
                    continue;
            }
            const auto interior_layout_comment = layout_comments_at.lower_bound(offset);
            if (interior_layout_comment != layout_comments_at.end() && interior_layout_comment->first < end)
                continue;
            bool contains_oversized_data_root{};
            for (auto root = data_objects_at.lower_bound(offset);
                 root != data_objects_at.end() && root->first < end; ++root) {
                if (std::ranges::any_of(root->second, [&](const DataObjectRoot* item) {
                        return data_object_declared_size(*item) > end - item->offset;
                    })) {
                    contains_oversized_data_root = true;
                    break;
                }
            }
            if (!contains_oversized_data_root)
                grouped_import_slot_offsets.emplace(offset);
        }
        const auto section_start_label = section_address_anchor(input.section_name, input.section_file_backed);
        const auto section_end_label = "recode_" + safe_section + "_end";
        const auto offset_macro = "CHECK_OFFSET";
        // Every continuation is textually included after part one defines this same-section anchor. Treating it as an
        // external in the included text redeclares a locally defined symbol in MASM; only cross-section targets belong
        // in this part's EXTERN set.
        for (const auto& [offset, relocation] : relocations_at) {
            static_cast<void>(offset);
            // Same-section symbols can be defined by any included part of this assembly module, so only names absent
            // from the complete section symbol set are true externals. Sibling names are metadata only and do not
            // participate in this part's layout or boundary validation.
            if (!section_owned_link_names.contains(relocation->target_link_name) &&
                relocation->target_link_name != section_start_label)
                external_names.try_emplace(relocation->target_link_name, relocation->target_kind);
        }

        TextBuilder assembly{input.maximum_output_bytes, write_text};
        if (preflight_error && !assembly.append(
                assembler_error_directive("Conflicting or invalid MASM storage fields", input.non_strict_errors)))
            return output_limit_error();
        if (!assembly.append("; Generated data section ") || !assembly.append(safe_comment(input.section_name)) ||
            !assembly.append(part ? " part " : ".\n; Original start: ") ||
            (part && (!assembly.append_decimal(part->part_index) || !assembly.append(" of ") ||
                      !assembly.append_decimal(part_count) || !assembly.append(".\n; Original start: "))) ||
            !assembly.append_hex(input.start.offset + render_begin) ||
            !assembly.append("; size: ") || !assembly.append_hex(render_end - render_begin) ||
            !assembly.append(".\nOPTION CASEMAP:NONE\n\n") ||
            ((!part || part->part_index == 1U) &&
             (!assembly.append("CHECK_OFFSET MACRO base_label, expected_offset\n") ||
              !assembly.append("    .ERRNZ (($ - base_label) - expected_offset)\n") ||
              !assembly.append("ENDM\n\n"))))
            return output_limit_error();
        for (const auto& [name, kind] : external_names) {
            if (!assembly.append("EXTERN ") || !assembly.append(name) ||
                !assembly.append(kind == SymbolKind::function ? ":PROC\n" : ":BYTE\n"))
                return output_limit_error();
        }
        std::set<std::string, std::less<>> supporting_external_names;
        for (const auto& declaration : input.supporting_code_extern_declarations) {
            const auto name_begin = std::string_view{"EXTERN "}.size();
            const auto name_end = declaration.find(':', name_begin);
            if (name_end == std::string::npos)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "MASM supporting code has an external declaration without a symbol type"));
            const auto name = std::string_view{declaration}.substr(name_begin, name_end - name_begin);
            if (section_owned_link_names.contains(name) || name == section_start_label ||
                external_names.contains(name) || !supporting_external_names.emplace(name).second)
                continue;
            if (!assembly.append(declaration) || !assembly.append('\n'))
                return output_limit_error();
        }
        if (!external_names.empty() && !assembly.append('\n'))
            return output_limit_error();
        if (!supporting_external_names.empty() && !assembly.append('\n'))
            return output_limit_error();

        const auto segment_name = "recode_" + safe_section + " SEGMENT ALIGN(16) " +
                                  (input.kind == SectionKind::read_only ? "READ ALIAS(\""
                                                                        : "READ WRITE ALIAS(\"") +
                                  std::string{materialized_coff_section_alias(input.section_name)} +
                                  (input.kind == SectionKind::read_only ? "\") 'CONST'\n" : "\") 'DATA'\n");
        if (!assembly.append(segment_name))
            return output_limit_error();
        if (render_begin == 0U &&
            (!assembly.append("PUBLIC ") || !assembly.append(section_start_label) || !assembly.append('\n') ||
             !assembly.append(section_start_label) || !assembly.append(" LABEL BYTE\n")))
            return output_limit_error();
        std::size_t cursor{static_cast<std::size_t>(render_begin)};
        auto symbol_position = symbols_at.begin();
        auto import_position = import_comments.begin();
        auto relocation_position = relocations_at.begin();
        auto unresolved_reference_position = unresolved_references_at.begin();
        auto layout_position = layout_comments_at.begin();
        auto data_object_position = data_objects_at.begin();
        auto typed_root_end_position = typed_root_ends.begin();
        std::vector<std::pair<std::uint64_t, std::size_t>> active_layout_ranges;
        std::array<std::uint8_t, 64U * 1024U> byte_window{};
        std::uint64_t byte_window_start{std::numeric_limits<std::uint64_t>::max()};
        std::size_t byte_window_size{};
        std::optional<core::Error> byte_read_error;
        const auto ensure_byte_window = [&](std::uint64_t offset) {
            if (byte_window_start != std::numeric_limits<std::uint64_t>::max() && offset >= byte_window_start &&
                offset - byte_window_start < byte_window_size)
                return true;
            byte_window_start = offset;
            byte_window_size =
                std::min<std::size_t>(byte_window.size(), static_cast<std::size_t>(render_end - offset));
            auto result = read_bytes(offset, std::span<std::uint8_t>{byte_window}.first(byte_window_size));
            if (!result) {
                byte_read_error = result.error();
                return false;
            }
            return true;
        };
        const auto append_tabs = [&assembly](std::size_t count) {
            for (std::size_t index{}; index < count; ++index)
                if (!assembly.append('\t'))
                    return false;
            return true;
        };
        const auto append_trailing_address_comment = [&](std::uint64_t offset) {
            return assembly.append(" ; Address: 0x") && assembly.append_hex(input.start.offset + offset);
        };
        std::optional<std::uint64_t> last_checked_offset;
        const auto append_offset_check = [&](std::uint64_t offset, std::size_t indentation = 0U) {
            const bool appended = append_tabs(indentation) && assembly.append(offset_macro) && assembly.append(' ') &&
                                  assembly.append(section_start_label) && assembly.append(", ") &&
                                  assembly.append_hex_literal(offset) && assembly.append("h\n");
            if (appended)
                last_checked_offset = offset;
            return appended;
        };
        const auto append_data_object_comment = [&](const DataObjectRoot& root) {
            const auto display_size = data_object_declared_size(root);
            if (root.string_value) {
                if (!assembly.append(root.unicode_string ? "; Unicode string: \"" : "; C string: \"") ||
                    !assembly.append(safe_string_comment(root.string_text)) || !assembly.append("\" (") ||
                    !assembly.append_decimal(display_size) || !assembly.append(" bytes)\n"))
                    return false;
                return true;
            }
            const auto* layout = layout_type(root.data_type_id);
            const auto display_type = type_name(type_name, root.data_type_id, 0U);
            const auto aggregate_display_type = display_type == "unknown" && !root.display_type_name.empty()
                                                    ? root.display_type_name
                                                    : display_type;
            if (layout && (layout->kind == core::DataTypeKind::structure ||
                           layout->kind == core::DataTypeKind::union_type)) {
                return assembly.append(layout->kind == core::DataTypeKind::union_type ? "; union " : "; struct ") &&
                       assembly.append(safe_comment(aggregate_display_type)) && assembly.append(" (") &&
                       assembly.append_decimal(display_size) && assembly.append(" bytes)\n");
            }
            const auto& comment_type = root.data_type_id.empty() ? root.display_type_name : display_type;
            return assembly.append("; ") && assembly.append(safe_comment(comment_type.empty() ? "typed data" : comment_type)) &&
                   assembly.append(" (") && assembly.append_decimal(display_size) && assembly.append(" bytes)\n");
        };
        bool separator_before_next_block{};
        while (cursor < render_end) {
            const auto offset = static_cast<std::uint64_t>(cursor);
            std::erase_if(active_layout_ranges, [offset](const auto& range) { return range.first <= offset; });
            const bool symbol_starts_here = symbol_position != symbols_at.end() && symbol_position->first == offset;
            const bool grouped_import_slot = grouped_import_slot_offsets.contains(offset);
            if (typed_root_end_position != typed_root_ends.end() && *typed_root_end_position == offset) {
                if ((!last_checked_offset || *last_checked_offset != offset) && !append_offset_check(offset))
                    return output_limit_error();
                if (!separator_before_next_block && !assembly.append('\n'))
                    return output_limit_error();
                separator_before_next_block = true;
                ++typed_root_end_position;
            }
            if (!grouped_import_slot && data_object_position != data_objects_at.end() &&
                data_object_position->first == offset) {
                const auto labels = symbols_at.find(offset);
                const bool has_global_label =
                    labels != symbols_at.end() &&
                    std::ranges::any_of(labels->second,
                                        [](const Symbol* symbol) { return symbol->kind == SymbolKind::global; });
                // A proven symbolic relocation owns the complete storage field. Suppress only clipped
                // Listing annotations whose declared extent is smaller than that field; larger typed roots
                // (for example an IMAGE_RUNTIME_FUNCTION_ENTRY) still describe meaningful surrounding data.
                const auto* starting_relocation = relocation_position != relocations_at.end() &&
                                                          relocation_position->first == offset
                                                      ? relocation_position->second
                                                      : nullptr;
                const auto unresolved_reference = unresolved_references_at.find(offset);
                for (const auto* root : data_object_position->second) {
                    if (has_global_label && !root->string_value)
                        continue;
                    if (starting_relocation != nullptr && root->data_size != 0U &&
                        root->data_size < starting_relocation->width)
                        continue;
                    if (unresolved_reference != unresolved_references_at.end() && root->data_size != 0U &&
                        root->data_size < unresolved_reference->second->width)
                        continue;
                    if (!separator_before_next_block && offset != 0U && !assembly.append('\n'))
                        return output_limit_error();
                    if (!append_data_object_comment(*root))
                        return output_limit_error();
                    separator_before_next_block = false;
                }
                ++data_object_position;
            }
            if (symbol_starts_here) {
                if (!separator_before_next_block && !assembly.append('\n'))
                    return output_limit_error();
                separator_before_next_block = false;
                for (const auto* symbol : symbol_position->second) {
                    if (!assembly.append("PUBLIC ") || !assembly.append(symbol->link_name) || !assembly.append('\n'))
                        return output_limit_error();
                    bool defer_offset_check{};
                    if (symbol->kind == SymbolKind::global) {
                        const auto* type = find_type(symbol->data_type_id);
                        const auto* layout = layout_type(symbol->data_type_id);
                        const auto display_type = type ? type_name(type_name, symbol->data_type_id, 0U) : "unknown";
                        const auto declared_size = global_declared_size(*symbol);
                        const auto inferred_span = declared_size == 0U ? inferred_global_span(offset) : 0U;
                        const bool inferred_size = inferred_span != 0U;
                        const auto display_size = inferred_size ? inferred_span : declared_size;
                        defer_offset_check = display_size != 0U;
                        const auto append_size_comment = [&assembly, display_size, inferred_size]() {
                            if (display_size == 0U)
                                return true;
                            return assembly.append(" (") && assembly.append_decimal(display_size) &&
                                   assembly.append(inferred_size ? " bytes, inferred to next global label)" : " bytes)");
                        };
                        if (layout && (layout->kind == core::DataTypeKind::structure ||
                                       layout->kind == core::DataTypeKind::union_type)) {
                            if (!assembly.append(layout->kind == core::DataTypeKind::union_type ? "; union "
                                                                                                : "; struct ") ||
                                !assembly.append(safe_comment(display_type)) ||
                                !append_size_comment() || !assembly.append('\n'))
                                return output_limit_error();
                        } else if (layout && layout->kind == core::DataTypeKind::array) {
                            const auto name = symbol->display_name.empty() ? "<unnamed>" : symbol->display_name;
                            const auto declaration = type_declaration(type_declaration, symbol->data_type_id, name, 0U);
                            if (!assembly.append("; ") || !assembly.append(safe_comment(declaration)) ||
                                !append_size_comment() || !assembly.append('\n'))
                                return output_limit_error();
                        } else if (!symbol->data_type_id.empty()) {
                            const auto name = symbol->display_name.empty() ? "<unnamed>" : symbol->display_name;
                            const auto declaration = type_declaration(type_declaration, symbol->data_type_id, name, 0U);
                            if (!assembly.append("; ") || !assembly.append(safe_comment(declaration)) ||
                                !append_size_comment() ||
                                !assembly.append('\n'))
                                return output_limit_error();
                        } else {
                            if (!assembly.append("; global ") ||
                                !assembly.append(safe_comment(symbol->display_name.empty() ? symbol->link_name
                                                                                           : symbol->display_name)) ||
                                !assembly.append(" (type unavailable") ||
                                (display_size != 0U &&
                                 (!assembly.append(", ") || !assembly.append_decimal(display_size) ||
                                  !assembly.append(inferred_size ? " bytes, inferred to next global label"
                                                                 : " bytes"))) ||
                                !assembly.append(")\n"))
                                return output_limit_error();
                        }
                    } else if (symbol->kind == SymbolKind::function) {
                        if (!assembly.append("; function ") ||
                            !assembly.append(safe_comment(symbol->display_name.empty() ? symbol->link_name
                                                                                       : symbol->display_name)) ||
                            (!symbol->data_type_id.empty() &&
                             (!assembly.append(" : ") ||
                              !assembly.append(safe_comment(type_name(type_name, symbol->data_type_id, 0U))))) ||
                            !assembly.append('\n'))
                            return output_limit_error();
                    } else if (!symbol->display_name.empty() &&
                               (!assembly.append("; label ") || !assembly.append(safe_comment(symbol->display_name)) ||
                                !assembly.append('\n'))) {
                        return output_limit_error();
                    }
                    if (!assembly.append(symbol->link_name) || !assembly.append(" LABEL BYTE\n") ||
                        (!defer_offset_check && !append_offset_check(offset)))
                        return output_limit_error();
                }
                ++symbol_position;
            }

            if (layout_position != layout_comments_at.end() && layout_position->first == offset) {
                for (const auto& comment : layout_position->second) {
                    if (!append_tabs(comment.depth) || !assembly.append("; ") ||
                        !assembly.append(safe_comment(comment.text)) || !assembly.append('\n'))
                        return output_limit_error();
                    separator_before_next_block = false;
                    if (comment.end > offset)
                        active_layout_ranges.emplace_back(comment.end, comment.depth);
                }
                ++layout_position;
            }
            const auto layout_depth =
                std::ranges::fold_left(active_layout_ranges, std::size_t{}, [](std::size_t depth, const auto& range) {
                    return std::max(depth, range.second);
                });
            if (import_position != import_comments.end() && import_position->first == offset) {
                for (const auto* slot : import_position->second) {
                    if (!append_tabs(layout_depth) || !assembly.append("; IAT slot for imported API: ") ||
                        (!slot->library_name.empty() &&
                         (!assembly.append(safe_comment(slot->library_name)) || !assembly.append('!'))) ||
                        !assembly.append(safe_comment(slot->api_name)) || !assembly.append(" (") ||
                        !assembly.append_decimal(slot->width) || !assembly.append(" bytes); original bytes retained.\n")
                    )
                        return output_limit_error();
                }
                separator_before_next_block = false;
                ++import_position;
            }

            if (grouped_import_slot) {
                const auto* slot = imports_at.at(offset);
                const auto slot_end = offset + slot->width;
                if (!ensure_byte_window(offset) || slot_end > byte_window_start + byte_window_size)
                    return byte_read_error ? std::unexpected(*byte_read_error) : output_limit_error();
                if (!append_tabs(layout_depth) || !assembly.append("DB "))
                    return output_limit_error();
                for (auto byte_offset = offset; byte_offset < slot_end; ++byte_offset) {
                    const auto byte = byte_window[static_cast<std::size_t>(byte_offset - byte_window_start)];
                    if ((byte_offset != offset && !assembly.append(',')) || !assembly.append_byte_hex(byte) ||
                        !assembly.append('h'))
                        return output_limit_error();
                }
                if (!append_trailing_address_comment(offset) || !assembly.append('\n') ||
                    !append_offset_check(slot_end, layout_depth) ||
                    (slot_end < render_end && !assembly.append('\n')))
                    return output_limit_error();
                output.raw_byte_count += slot->width;
                cursor = static_cast<std::size_t>(slot_end);
                while (data_object_position != data_objects_at.end() && data_object_position->first < slot_end)
                    ++data_object_position;
                while (typed_root_end_position != typed_root_ends.end() && *typed_root_end_position < slot_end)
                    ++typed_root_end_position;
                while (layout_position != layout_comments_at.end() && layout_position->first < slot_end)
                    ++layout_position;
                separator_before_next_block = slot_end < render_end;
                continue;
            }

            if (relocation_position != relocations_at.end() && relocation_position->first == offset) {
                const auto& item = *relocation_position->second;
                if (!item.target_display_name.empty()) {
                    if (layout_depth == 0U && !separator_before_next_block && !assembly.append('\n'))
                        return output_limit_error();
                    if (!append_tabs(layout_depth) || !assembly.append("; Reference: ") ||
                        !assembly.append(safe_comment(item.target_display_name)) || !assembly.append('\n'))
                        return output_limit_error();
                    separator_before_next_block = false;
                }
                if (!append_tabs(layout_depth) || !assembly.append(item.width == 8U ? "DQ " : "DD ") ||
                    !assembly.append(item.encoding == RelocationEncoding::image_relative ? "IMAGEREL " : "OFFSET ") ||
                    !assembly.append(item.target_link_name))
                    return output_limit_error();
                separator_before_next_block = false;
                if (item.addend > 0) {
                    if (!assembly.append(" + ") ||
                        !assembly.append_hex_literal(static_cast<std::uint64_t>(item.addend)) || !assembly.append('h'))
                        return output_limit_error();
                } else if (item.addend < 0) {
                    if (!assembly.append(" - ") ||
                        !assembly.append_hex_literal(static_cast<std::uint64_t>(-(item.addend + 1)) + 1U) ||
                        !assembly.append('h'))
                        return output_limit_error();
                }
                if (!append_trailing_address_comment(offset) || !assembly.append('\n') ||
                    !append_offset_check(offset + item.width, layout_depth) ||
                    (cursor + item.width < render_end && !assembly.append('\n')))
                    return output_limit_error();
                cursor += item.width;
                // One COFF relocation is indivisible. Analysis annotations can begin or end in its interior;
                // consume those boundaries so they cannot strand the streaming cursor behind the written bytes.
                // Real linker labels inside the field were rejected when selecting the relocation above.
                while (typed_root_end_position != typed_root_ends.end() && *typed_root_end_position < cursor)
                    ++typed_root_end_position;
                while (data_object_position != data_objects_at.end() && data_object_position->first < cursor)
                    ++data_object_position;
                while (layout_position != layout_comments_at.end() && layout_position->first < cursor)
                    ++layout_position;
                while (unresolved_reference_position != unresolved_references_at.end() &&
                       unresolved_reference_position->first < cursor)
                    ++unresolved_reference_position;
                separator_before_next_block = cursor < render_end;
                ++output.relocation_count;
                ++relocation_position;
                continue;
            }

            std::optional<std::uint64_t> unresolved_reference_end;
            if (unresolved_reference_position != unresolved_references_at.end() &&
                unresolved_reference_position->first == offset) {
                const auto& reference = *unresolved_reference_position->second;
                const auto error_line = recode::source_materialization::masm::assembler_error_directive(
                    std::format("Unresolved MASM reference at address {:X}h", input.start.offset + offset),
                    input.non_strict_errors);
                if (!append_tabs(layout_depth) || !assembly.append(error_line))
                    return output_limit_error();
                output.has_materialization_errors = true;
                separator_before_next_block = false;
                unresolved_reference_end = offset + reference.width;
                ++unresolved_reference_position;
                const auto interior_symbol = symbols_at.upper_bound(offset);
                if (!conflicting_unresolved.contains(offset) &&
                    (interior_symbol == symbols_at.end() || interior_symbol->first >= *unresolved_reference_end)) {
                    if (!assembly.append("DB "))
                        return output_limit_error();
                    for (auto byte_offset = offset; byte_offset < *unresolved_reference_end; ++byte_offset) {
                        if (!ensure_byte_window(byte_offset))
                            return std::unexpected(*byte_read_error);
                        if ((byte_offset != offset && !assembly.append(',')) ||
                            !assembly.append_byte_hex(byte_window[static_cast<std::size_t>(byte_offset -
                                                                                          byte_window_start)]) ||
                            !assembly.append('h'))
                            return output_limit_error();
                    }
                    if (!append_trailing_address_comment(offset) || !assembly.append('\n') ||
                        !append_offset_check(*unresolved_reference_end, layout_depth) ||
                        (*unresolved_reference_end < render_end && !assembly.append('\n')))
                        return output_limit_error();
                    output.raw_byte_count += reference.width;
                    cursor = static_cast<std::size_t>(*unresolved_reference_end);
                    while (typed_root_end_position != typed_root_ends.end() && *typed_root_end_position < cursor)
                        ++typed_root_end_position;
                    while (data_object_position != data_objects_at.end() && data_object_position->first < cursor)
                        ++data_object_position;
                    while (layout_position != layout_comments_at.end() && layout_position->first < cursor)
                        ++layout_position;
                    separator_before_next_block = cursor < render_end;
                    continue;
                }
            }

            std::size_t end = std::min(cursor + 64U, static_cast<std::size_t>(render_end));
            if (symbol_position != symbols_at.end())
                end = std::min(end, static_cast<std::size_t>(symbol_position->first));
            if (relocation_position != relocations_at.end())
                end = std::min(end, static_cast<std::size_t>(relocation_position->first));
            if (import_position != import_comments.end())
                end = std::min(end, static_cast<std::size_t>(import_position->first));
            if (unresolved_reference_position != unresolved_references_at.end())
                end = std::min(end, static_cast<std::size_t>(unresolved_reference_position->first));
            if (unresolved_reference_end.has_value())
                end = std::min(end, static_cast<std::size_t>(*unresolved_reference_end));
            if (typed_root_end_position != typed_root_ends.end())
                end = std::min(end, static_cast<std::size_t>(*typed_root_end_position));
            if (data_object_position != data_objects_at.end())
                end = std::min(end, static_cast<std::size_t>(data_object_position->first));
            if (layout_position != layout_comments_at.end())
                end = std::min(end, static_cast<std::size_t>(layout_position->first));
            for (const auto& active_range : active_layout_ranges)
                end = std::min(end, static_cast<std::size_t>(active_range.first));
            if (end <= cursor)
                return std::unexpected(core::Error::make(core::DiagnosticCode::unknown,
                                                         "MASM section renderer could not advance its byte cursor"));
            for (auto index = cursor; index < end;) {
                if (!ensure_byte_window(index))
                    return std::unexpected(*byte_read_error);
                const auto raw_end = std::min<std::uint64_t>(end, byte_window_start + byte_window_size);
                const auto first_byte = byte_window[static_cast<std::size_t>(index - byte_window_start)];
                auto repeated_end = index + 1U;
                while (repeated_end < raw_end &&
                       byte_window[static_cast<std::size_t>(repeated_end - byte_window_start)] == first_byte)
                    ++repeated_end;
                if (repeated_end - index >= 8U) {
                    if (!append_tabs(layout_depth) || !assembly.append("DB ") ||
                        !assembly.append_decimal(repeated_end - index) || !assembly.append(" DUP (") ||
                        !assembly.append_byte_hex(first_byte) || !assembly.append("h)") ||
                        !append_trailing_address_comment(index) || !assembly.append('\n'))
                        return assembly.error_or_output_limit();
                    separator_before_next_block = false;
                    index = repeated_end;
                    continue;
                }

                if (!append_tabs(layout_depth) || !assembly.append("DB "))
                    return assembly.error_or_output_limit();
                separator_before_next_block = false;
                auto run_end = index;
                const auto line_end = std::min<std::uint64_t>(raw_end, index + 16U);
                while (run_end < line_end) {
                    const auto current = byte_window[static_cast<std::size_t>(run_end - byte_window_start)];
                    auto candidate_end = run_end + 1U;
                    while (candidate_end < line_end &&
                           byte_window[static_cast<std::size_t>(candidate_end - byte_window_start)] == current)
                        ++candidate_end;
                    if (candidate_end - run_end >= 8U)
                        break;
                    run_end = candidate_end;
                }
                for (auto byte_index = index; byte_index < run_end; ++byte_index) {
                    if (!ensure_byte_window(byte_index))
                        return std::unexpected(*byte_read_error);
                    const auto byte = byte_window[static_cast<std::size_t>(byte_index - byte_window_start)];
                    if ((byte_index != index && !assembly.append(',')) || !assembly.append_byte_hex(byte) ||
                        !assembly.append('h'))
                        return assembly.error_or_output_limit();
                }
                if (!append_trailing_address_comment(index) || !assembly.append('\n'))
                    return assembly.error_or_output_limit();
                index = run_end;
            }
            output.raw_byte_count += end - cursor;
            cursor = end;
        }
        if (typed_root_end_position != typed_root_ends.end() && *typed_root_end_position == render_end) {
            if ((!last_checked_offset || *last_checked_offset != render_end) && !append_offset_check(render_end))
                return output_limit_error();
            if (!separator_before_next_block && !assembly.append('\n'))
                return output_limit_error();
        }
        if ((!last_checked_offset || *last_checked_offset != render_end) && !append_offset_check(render_end))
            return output_limit_error();
        if ((render_end == extent &&
             (!assembly.append(section_end_label) || !assembly.append(" LABEL BYTE\n"))) ||
            !assembly.append("recode_") || !assembly.append(safe_section) || !assembly.append(" ENDS\n"))
            return assembly.error_or_output_limit();
        if (!part || part->part_index == 1U) {
            // MASM limits nested INCLUDE depth. Keep the sections in one assembly module and preserve byte order,
            // but include every continuation directly from part one instead of building a recursive include chain.
            for (std::uint32_t continuation_part{2U}; continuation_part <= part_count; ++continuation_part)
                if (!assembly.append("\nINCLUDE asm\\") || !assembly.append(safe_artifact) ||
                    !assembly.append("_part_") || !assembly.append_decimal(continuation_part) ||
                    !assembly.append(".inc\n"))
                    return assembly.error_or_output_limit();
        }
        if (!input.supporting_code_definitions.empty() &&
            (!assembly.append('\n') || !assembly.append(input.supporting_code_definitions) ||
             (!input.supporting_code_definitions.ends_with('\n') && !assembly.append('\n'))))
            return assembly.error_or_output_limit();
        if (!part || part->part_index == 1U) {
            if (!assembly.append("\nEND\n"))
                return assembly.error_or_output_limit();
        }
        if (!assembly.finish())
            return assembly.error_or_output_limit();
        if (part)
            output.raw_byte_count = static_cast<std::size_t>(render_end - render_begin);
        output.output_byte_count = assembly.size();
        output.has_materialization_errors |= preflight_error;
        output.compile_ready = input.non_strict_errors || !output.has_materialization_errors;
        return output;
    }

private:
    /// Scans directive tokens rather than raw text so comments cannot be mistaken for active MASM directives.
    [[nodiscard]] static bool contains_masm_directive(std::string_view text, std::string_view expected) noexcept {
        const auto equal_ascii_case_insensitive = [](std::string_view left, std::string_view right) noexcept {
            if (left.size() != right.size())
                return false;
            for (std::size_t index{}; index < left.size(); ++index) {
                auto left_character = left[index];
                auto right_character = right[index];
                if (left_character >= 'a' && left_character <= 'z')
                    left_character = static_cast<char>(left_character - ('a' - 'A'));
                if (right_character >= 'a' && right_character <= 'z')
                    right_character = static_cast<char>(right_character - ('a' - 'A'));
                if (left_character != right_character)
                    return false;
            }
            return true;
        };

        for (std::size_t line_begin{}; line_begin < text.size();) {
            const auto line_end = text.find('\n', line_begin);
            auto line = text.substr(line_begin,
                                    (line_end == std::string_view::npos ? text.size() : line_end) - line_begin);
            while (!line.empty() && (line.front() == ' ' || line.front() == '\t' || line.front() == '\r'))
                line.remove_prefix(1U);
            if (!line.empty() && line.front() != ';') {
                const auto token_end = line.find_first_of(" \t\r;<>\n");
                const auto token = line.substr(0U, token_end);
                if (equal_ascii_case_insensitive(token, expected))
                    return true;
            }
            if (line_end == std::string_view::npos)
                break;
            line_begin = line_end + 1U;
        }
        return false;
    }

    /// Recognizes MASM's active compile-time error directives while ignoring comment-only markers.
    [[nodiscard]] static bool contains_active_masm_error_directive(std::string_view text) noexcept {
        constexpr std::array<std::string_view, 10U> directives{
            ".ERR",   ".ERRB",   ".ERRDEF", ".ERRDIF", ".ERRDIFI", ".ERRE",
            ".ERRIDN", ".ERRIDNI", ".ERRNB",  ".ERRNDEF"};
        for (const auto directive : directives)
            if (contains_masm_directive(text, directive))
                return true;
        return false;
    }

    /// Appends directly into the final output while enforcing its budget before every write.
    /// This avoids iostream formatting allocations for each byte and prevents oversized temporary output.
    class TextBuilder final {
    public:
        TextBuilder(std::size_t maximum_size, const TextSink& sink) : maximum_size_(maximum_size), sink_(sink) {
            buffer_.reserve(64U * 1024U);
        }

        [[nodiscard]] bool append(std::string_view value) {
            if (value.size() > maximum_size_ - size_)
                return false;
            if (value.size() > buffer_.capacity()) {
                if (!flush() || !sink_(value))
                    return false;
                size_ += value.size();
                return true;
            }
            if (value.size() > buffer_.capacity() - buffer_.size() && !flush())
                return false;
            buffer_.append(value);
            size_ += value.size();
            return true;
        }

        [[nodiscard]] bool append(char value) {
            if (size_ == maximum_size_)
                return false;
            if (buffer_.size() == buffer_.capacity() && !flush())
                return false;
            buffer_.push_back(value);
            ++size_;
            return true;
        }

        [[nodiscard]] bool append_hex(std::uint64_t value) {
            std::array<char, 16U> buffer{};
            const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 16);
            if (error != std::errc{})
                return false;
            std::ranges::transform(buffer.data(), end, buffer.data(), [](char digit) {
                return digit >= 'a' && digit <= 'f' ? static_cast<char>(digit - 'a' + 'A') : digit;
            });
            return append(std::string_view{buffer.data(), static_cast<std::size_t>(end - buffer.data())});
        }

        [[nodiscard]] bool append_hex_literal(std::uint64_t value) {
            std::array<char, 16U> buffer{};
            const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 16);
            if (error != std::errc{})
                return false;
            std::ranges::transform(buffer.data(), end, buffer.data(), [](char digit) {
                return digit >= 'a' && digit <= 'f' ? static_cast<char>(digit - 'a' + 'A') : digit;
            });
            const auto first = buffer.front();
            return ((first >= 'A' && first <= 'F') ? append('0') : true) &&
                   append(std::string_view{buffer.data(), static_cast<std::size_t>(end - buffer.data())});
        }

        [[nodiscard]] bool append_decimal(std::uint64_t value) {
            std::array<char, 20U> buffer{};
            const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 10);
            return error == std::errc{} &&
                   append(std::string_view{buffer.data(), static_cast<std::size_t>(end - buffer.data())});
        }

        [[nodiscard]] bool append_byte_hex(std::uint8_t value) {
            constexpr char digits[]{"0123456789ABCDEF"};
            const auto high = static_cast<std::uint8_t>(value >> 4U);
            if ((high >= 0x0AU || (value >= 0x0AU && value < 0x10U)) && !append('0'))
                return false;
            if (value >= 0x10U)
                return append(digits[high]) && append(digits[value & 0x0FU]);
            return append(digits[value & 0x0FU]);
        }

        [[nodiscard]] bool finish() {
            return flush();
        }

        [[nodiscard]] std::size_t size() const noexcept {
            return size_;
        }

        [[nodiscard]] core::Result<StreamSummary> error_or_output_limit() const {
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable,
                                  "MASM data-section output exceeds its per-file byte budget or sink failed"));
        }

    private:
        [[nodiscard]] bool flush() {
            if (buffer_.empty())
                return true;
            if (!sink_(buffer_))
                return false;
            buffer_.clear();
            return true;
        }

        std::size_t maximum_size_{};
        const TextSink& sink_;
        std::string buffer_;
        std::size_t size_{};
    };

    [[nodiscard]] static core::Result<StreamSummary> output_limit_error() {
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "MASM data-section output exceeds its per-file byte budget"));
    }

    [[nodiscard]] static std::string safe_comment(std::string_view value) {
        std::string result;
        result.reserve(std::min(value.size(), std::size_t{192U}));
        for (const auto character : value) {
            if (character == '\r' || character == '\n')
                continue;
            if (result.size() == 192U)
                break;
            result.push_back(character);
        }
        return result;
    }

    [[nodiscard]] static std::string safe_string_comment(std::string_view value) {
        // Keep the entire MASM comment line, including its type prefix and byte-count suffix, below ml64's line limit.
        constexpr std::size_t maximum_output{448U};
        constexpr char hex_digits[]{"0123456789ABCDEF"};
        std::string result;
        result.reserve(std::min(value.size(), maximum_output));
        for (const auto character : value) {
            if (result.size() >= maximum_output)
                break;
            const auto byte = static_cast<unsigned char>(character);
            if (character == '\\' || character == '"') {
                result.push_back('\\');
                result.push_back(character);
            } else if (character == '\n') {
                result.append("\\n");
            } else if (character == '\r') {
                result.append("\\r");
            } else if (character == '\t') {
                result.append("\\t");
            } else if (byte < 0x20U || byte == 0x7FU) {
                result.append("\\x");
                result.push_back(hex_digits[byte >> 4U]);
                result.push_back(hex_digits[byte & 0x0FU]);
            } else {
                result.push_back(character);
            }
            if (result.size() > maximum_output)
                result.resize(maximum_output);
        }
        return result;
    }

    [[nodiscard]] static bool valid_masm_identifier(std::string_view value) noexcept {
        if (value.empty() || value.size() > 240U)
            return false;
        const auto alpha = [](unsigned char character) {
            return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                   character == '_' || character == '?' || character == '@' || character == '$';
        };
        const auto alnum = [&](unsigned char character) {
            return alpha(character) || (character >= '0' && character <= '9');
        };
        return alpha(static_cast<unsigned char>(value.front())) &&
               std::ranges::all_of(value.substr(1U),
                                   [&](char character) { return alnum(static_cast<unsigned char>(character)); });
    }

    [[nodiscard]] static std::string hex(std::uint64_t value) {
        std::ostringstream stream;
        stream << std::uppercase << std::hex << value;
        return stream.str();
    }
};

} // namespace recode::source_materialization::masm::data_sections
