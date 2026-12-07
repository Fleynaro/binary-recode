// Module purpose: Provides bounded, shared address-to-owner lookup for MASM instruction and data references.
export module recode.source_materialization.masm.reference_resolver;

import std;
import recode.core.address;
import recode.core.diagnostics;
import recode.core.function;
import recode.core.memory_region;
import recode.core.reference;
import recode.core.symbol;
import recode.source_materialization.masm.data_sections;

export namespace recode::source_materialization::masm::references {

/// Identifies linker imports without mistaking imported symbol-name provenance for PE import-table membership.
[[nodiscard]] inline bool is_import_symbol(const core::Symbol& symbol) noexcept {
    if (symbol.source != core::SymbolSource::import || symbol.name.empty())
        return false;
    if (symbol.name.starts_with("__imp_"))
        return true;
    return symbol.kind == core::SymbolKind::external || symbol.kind == core::SymbolKind::label;
}

/// Returns the MSVC import-address-table symbol for a structured imported symbol identity.
[[nodiscard]] inline std::optional<std::string> import_symbol_link_name(const core::Symbol& symbol) {
    if (!is_import_symbol(symbol))
        return std::nullopt;
    if (symbol.name.starts_with("__imp_"))
        return symbol.name;
    return "__imp_" + symbol.name;
}

/// Candidate selected by the shared sorted address lookup, before a consumer applies its extent/section policy.
struct NearestAddress final {
    std::size_t candidate_index{};
    std::uint64_t addend{};
};

/// Resolves an exact or preceding address candidate in a sorted, bounded input span.
/// The caller must sort candidates once and retain the same order as its parallel candidate records.
[[nodiscard]] inline std::optional<NearestAddress> resolve_nearest_address(
    std::span<const core::Address> sorted_candidates, const core::Address& target) {
    const auto after = std::upper_bound(sorted_candidates.begin(), sorted_candidates.end(),
        std::pair{target.space.name(), target.offset}, [](const auto& key, const auto& candidate) {
            return key.first < candidate.space.name() ||
                   (key.first == candidate.space.name() && key.second < candidate.offset);
        });
    if (after == sorted_candidates.begin())
        return std::nullopt;
    const auto nearest = std::prev(after);
    if (nearest->space != target.space)
        return std::nullopt;
    return NearestAddress{static_cast<std::size_t>(std::distance(sorted_candidates.begin(), nearest)),
                          target.offset - nearest->offset};
}

/// Shared numeric-token grammar for Listing and MASM address expressions.
[[nodiscard]] inline std::optional<std::uint64_t> parse_unsigned_literal(std::string_view text) {
    int radix{10};
    if (text.starts_with("0x") || text.starts_with("0X")) {
        text.remove_prefix(2U);
        radix = 16;
    } else if (text.ends_with('h') || text.ends_with('H')) {
        text.remove_suffix(1U);
        radix = 16;
    }
    if (text.empty())
        return std::nullopt;
    std::uint64_t value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value, radix);
    if (error != std::errc{} || end != text.data() + text.size())
        return std::nullopt;
    return value;
}

/// A single displacement and x86 base/index terms, with source coordinates for symbolic rewriting.
/// Identifier terms are syntactic only; consumers must prove their architectural meaning.
struct AddressExpression {
    std::optional<std::uint64_t> displacement;
    std::size_t literal_offset{};
    std::size_t literal_length{};
    bool negative{};
    std::string_view base;
    std::string_view index;
    std::size_t scale{};
    bool ambiguous_base{};
};

[[nodiscard]] inline std::optional<AddressExpression> parse_address_expression(std::string_view expression) {
    AddressExpression result;
    std::size_t cursor{};
    const auto skip_space = [&] {
        while (cursor < expression.size() && std::isspace(static_cast<unsigned char>(expression[cursor])))
            ++cursor;
    };
    const auto token = [&]() -> std::string_view {
        skip_space();
        const auto start = cursor;
        while (cursor < expression.size() &&
               (std::isalnum(static_cast<unsigned char>(expression[cursor])) || expression[cursor] == '_'))
            ++cursor;
        return expression.substr(start, cursor - start);
    };
    const auto identifier = [](std::string_view value) {
        return !value.empty() && (std::isalpha(static_cast<unsigned char>(value.front())) || value.front() == '_');
    };
    const auto set_index = [&](std::string_view value, std::uint64_t scale) {
        if (!identifier(value) || !result.index.empty() || result.ambiguous_base ||
            (scale != 1U && scale != 2U && scale != 4U && scale != 8U))
            return false;
        result.index = value;
        result.scale = static_cast<std::size_t>(scale);
        return true;
    };
    skip_space();
    bool negative{};
    if (cursor < expression.size() && (expression[cursor] == '+' || expression[cursor] == '-'))
        negative = expression[cursor++] == '-';
    while (true) {
        skip_space();
        const auto start = cursor;
        const auto left = token();
        if (left.empty())
            return std::nullopt;
        const auto number = parse_unsigned_literal(left);
        skip_space();
        if (cursor < expression.size() && expression[cursor] == '*') {
            ++cursor;
            const auto right = token();
            const auto right_number = parse_unsigned_literal(right);
            if (negative || number.has_value() == right_number.has_value() ||
                !(number ? set_index(right, *number) : set_index(left, *right_number)))
                return std::nullopt;
        } else if (number) {
            if (result.displacement) // Multiple literals cannot be replaced by one symbolic field.
                return std::nullopt;
            result.displacement = *number;
            result.negative = negative;
            result.literal_offset = start;
            result.literal_length = left.size();
        } else {
            if (negative || !identifier(left) || result.ambiguous_base)
                return std::nullopt;
            if (result.base.empty())
                result.base = left;
            else if (result.index.empty())
                result.ambiguous_base = true; // Two unscaled registers have no unique base.
            else
                return std::nullopt;
        }
        skip_space();
        if (cursor == expression.size())
            return result;
        const auto separator = expression[cursor++];
        if (separator != '+' && separator != '-')
            return std::nullopt;
        negative = separator == '-';
    }
}

/// Finds a single static memory address. Register, segment-relative, and compound expressions are not VAs.
[[nodiscard]] inline std::optional<std::uint64_t> parse_static_memory_operand_value(std::string_view operand) {
    operand = operand.substr(0U, operand.find_first_of(";#"));
    const auto open = operand.find('[');
    if (open == std::string_view::npos)
        return std::nullopt;
    const auto close = operand.find(']', open + 1U);
    if (close == std::string_view::npos || operand.find('[', open + 1U) != std::string_view::npos)
        return std::nullopt;
    const auto prefix_end = operand.find_last_not_of(" \t", open - 1U);
    if (open != 0U && prefix_end != std::string_view::npos && operand[prefix_end] == ':')
        return std::nullopt;
    const auto parsed = parse_address_expression(operand.substr(open + 1U, close - open - 1U));
    if (!parsed || parsed->negative || !parsed->base.empty() || !parsed->index.empty())
        return std::nullopt;
    return parsed->displacement;
}

/// Resolves a direct numeric address in a bracketed x64 memory operand using a bounded mapped region.
/// Only one literal is accepted, so indexed or arithmetic expressions cannot be mistaken for a proven address.
[[nodiscard]] inline std::optional<core::Address> resolve_static_memory_operand_target(
    std::string_view assembly, core::AddressSpaceId address_space, const core::MemoryRegion& region,
    std::uint64_t preferred_image_base) {
    const auto value = parse_static_memory_operand_value(assembly);
    if (!value)
        return std::nullopt;
    if (region.range.contains(core::Address{address_space, *value}))
        return core::Address{address_space, *value};
    if (preferred_image_base != 0U && *value <= std::numeric_limits<std::uint64_t>::max() - preferred_image_base) {
        const auto va = preferred_image_base + *value;
        if (region.range.contains(core::Address{address_space, va}))
            return core::Address{address_space, va};
    }
    return std::nullopt;
}

} // namespace recode::source_materialization::masm::references

export namespace recode::source_materialization::masm {
namespace section_materializer = recode::source_materialization::masm::data_sections;

/// Defines how a captured target can appear in an assembler operand and external declaration.
enum class ReferenceKind : std::uint8_t {
    function,       ///< A code symbol with a real function or local implementation owner.
    global,         ///< A named data object with a known storage owner.
    import_pointer, ///< An IAT slot defined by the matching DLL import library.
    external,      ///< A generic link-time dependency with no more specific operand type.
    local_label,   ///< An instruction label in the current assembly object.
    local_data,    ///< A private copied data blob or a local table owned by this object.
    section_offset ///< An exact mapped address without an owning data symbol; usable only in brackets.
};

/// One already-resolved project reference used for MASM declarations and readable address annotations.
struct ResolvedReference final {
    core::Address target;
    ReferenceKind kind{ReferenceKind::external};
    std::string display_name;
    /// Exact COFF identity or local label. Empty references remain visible as diagnostics.
    std::string link_name;
    /// Byte offset from the proven global or mapped-section start.
    std::uint64_t addend{};
};

/// Resolves the preferred image base to the linker's image-base symbol instead of a mapped PE section anchor.
[[nodiscard]] inline std::optional<ResolvedReference>
resolve_preferred_image_base(const core::Address& target, std::uint64_t preferred_image_base) {
    if (preferred_image_base == 0U || target.offset != preferred_image_base)
        return std::nullopt;
    return ResolvedReference{target, ReferenceKind::global, "__ImageBase", "__ImageBase", 0U};
}

/// The common fallback for an address with no materialized object owner. A map entry is only
/// a lookup hint; its actual range and storage permissions must prove the target belongs to it.
[[nodiscard]] inline std::optional<ResolvedReference> resolve_mapped_section_address(
    const core::Address& target, const std::map<core::Address, core::MemoryRegion>& regions) {
    const auto found = regions.find(target);
    if (found == regions.end() || !found->second.range.contains(target) ||
        !section_materializer::can_emit_section_address_anchor(found->second))
        return std::nullopt;
    const auto& region = found->second;
    return ResolvedReference{target, ReferenceKind::section_offset,
        std::format("{}:0x{:X}", target.space.name(), target.offset),
        section_materializer::section_address_anchor(region.name, region.file_backed),
        target.offset - region.range.start.offset};
}

/// How the linker encodes an address field in copied storage.
enum class MemoryRelocationEncoding : std::uint8_t { pointer, image_relative, section_relative };

/// One storage field whose bytes and reference facts were proven by the shared resolver.
struct MemoryRelocation final {
    std::size_t offset{};
    std::size_t width{};
    MemoryRelocationEncoding encoding{MemoryRelocationEncoding::pointer};
    ResolvedReference target;
};

/// Resolved fields and bounded target identities from one private-memory copy.
struct MemoryCopyRelocationPlan final {
    std::vector<MemoryRelocation> relocations;
    std::vector<core::Address> target_addresses;
    std::vector<std::string> target_entity_ids;
    std::size_t overlapping_field_count{};
};

namespace reference_resolution = recode::source_materialization::masm::references;

[[nodiscard]] inline std::uint32_t read_little_endian_dword(std::span<const std::uint8_t> bytes) noexcept {
    if (bytes.size() < sizeof(std::uint32_t))
        return 0U;
    return static_cast<std::uint32_t>(bytes[0U]) | (static_cast<std::uint32_t>(bytes[1U]) << 8U) |
           (static_cast<std::uint32_t>(bytes[2U]) << 16U) | (static_cast<std::uint32_t>(bytes[3U]) << 24U);
}

/// One generated C++ global offered as an owner for copied or referenced addresses.
struct GlobalOwnerCandidate final {
    std::string entity_id;
    core::Address address;
    std::uint64_t storage_size{};
};

/// Reports the outcome of resolving a symbol owner against a captured PE section catalog.
enum class GlobalOwnerMatchKind : std::uint8_t {
    none,
    exact,
    interior,
    outside_storage,
    ambiguous_alias,
    cross_section
};

/// Result of resolving one address against runtime-captured global and memory-region candidates.
struct GlobalOwnerMatch final {
    std::optional<std::pair<std::string, std::uint64_t>> owner;
    GlobalOwnerMatchKind kind{GlobalOwnerMatchKind::none};
    bool crosses_split_regions{};
};

/// Resolves an address to an exact or interior global using captured address and PE-section catalogs.
class GlobalOwnerResolver final {
public:
    explicit GlobalOwnerResolver(std::vector<GlobalOwnerCandidate> candidates) : candidates_(std::move(candidates)) {
        // Deduplicate identities before sorting by address. Conflicting snapshots of one identity
        // must never select an arbitrary extent or give two different addresses the same linker owner.
        std::ranges::sort(candidates_, {}, &GlobalOwnerCandidate::entity_id);
        std::vector<GlobalOwnerCandidate> unique;
        unique.reserve(candidates_.size());
        for (auto first = candidates_.begin(); first != candidates_.end();) {
            const auto last = std::find_if(first, candidates_.end(), [&](const auto& item) {
                return item.entity_id != first->entity_id;
            });
            if (!first->entity_id.empty() && !first->address.space.empty() &&
                std::all_of(first, last, [&](const auto& item) {
                    return item.address == first->address && item.storage_size == first->storage_size;
                }))
                unique.push_back(std::move(*first));
            first = last;
        }
        candidates_ = std::move(unique);
        std::ranges::sort(candidates_, [](const auto& left, const auto& right) {
            if (left.address.space != right.address.space)
                return left.address.space < right.address.space;
            if (left.address.offset != right.address.offset)
                return left.address.offset < right.address.offset;
            return left.entity_id < right.entity_id;
        });
        candidate_addresses_.reserve(candidates_.size());
        prefix_last_byte_.reserve(candidates_.size());
        for (const auto& candidate : candidates_) {
            const auto start = candidate.address.offset;
            const auto extent = candidate.storage_size == 0U ? 0U : candidate.storage_size - 1U;
            const auto last = start + std::min(extent, std::numeric_limits<std::uint64_t>::max() - start);
            const bool same_space = !candidate_addresses_.empty() &&
                                    candidate_addresses_.back().space == candidate.address.space;
            prefix_last_byte_.push_back(same_space ? std::max(last, prefix_last_byte_.back()) : last);
            candidate_addresses_.push_back(candidate.address);
        }
    }

    [[nodiscard]] GlobalOwnerMatch resolve(
        const core::Address& target,
        const std::map<core::Address, core::MemoryRegion>& address_regions,
        std::span<const core::MemoryRegion> section_regions) const {
        return resolve_containing(target, [&](const core::Address& address) -> std::optional<bool> {
            const auto target_region = address_regions.find(target);
            const auto owner_region = address_regions.find(address);
            if (target_region == address_regions.end() || owner_region == address_regions.end() ||
                !target_region->second.range.contains(target) || !owner_region->second.range.contains(address))
                return std::nullopt;
            if (target_region->second.id == owner_region->second.id)
                return false;
            if (section_materializer::share_contiguous_pe_section(section_regions, address, target))
                return true;
            return std::nullopt;
        });
    }

    /// Data-section callers already use a single validated section catalog.
    [[nodiscard]] GlobalOwnerMatch resolve(const core::Address& target) const {
        return resolve_containing(target, [](const core::Address&) { return std::optional<bool>{false}; });
    }

private:
    /// Walks only preceding candidates that can still own the address. A small intervening global or alias
    /// does not hide an earlier containing object. Exact aliases retain deterministic ordering.
    template <typename RegionCheck>
    [[nodiscard]] GlobalOwnerMatch resolve_containing(const core::Address& target, RegionCheck&& check) const {
        const auto nearest = reference_resolution::resolve_nearest_address(candidate_addresses_, target);
        if (!nearest)
            return {};
        const auto nearest_region = check(candidates_[nearest->candidate_index].address);
        auto match_kind = nearest_region ? GlobalOwnerMatchKind::outside_storage : GlobalOwnerMatchKind::cross_section;
        for (auto index = nearest->candidate_index + 1U; index != 0U;) {
            --index;
            const auto& candidate = candidates_[index];
            if (candidate.address.space != target.space || prefix_last_byte_[index] < target.offset)
                break;
            const auto addend = target.offset - candidate.address.offset;
            if (addend != 0U && addend >= candidate.storage_size)
                continue;
            const auto split = index == nearest->candidate_index ? nearest_region : check(candidate.address);
            if (!split) {
                match_kind = GlobalOwnerMatchKind::cross_section;
                continue;
            }
            return {{std::pair{candidate.entity_id, addend}},
                    addend == 0U ? GlobalOwnerMatchKind::exact : GlobalOwnerMatchKind::interior, *split};
        }
        return {{}, match_kind, nearest_region.value_or(false)};
    }

    std::vector<GlobalOwnerCandidate> candidates_;
    std::vector<core::Address> candidate_addresses_;
    std::vector<std::uint64_t> prefix_last_byte_;
};

/// Bounded global linker facts captured for a section relocation; resolution is delegated to GlobalOwnerResolver.
struct DataGlobalOwnerCandidate final {
    std::string entity_id;
    std::string link_name;
    std::string display_name;
    core::Address address;
    std::uint32_t storage_size{};
};

/// One indexed reference captured from a data section before its storage encoding is proven.
struct DataSectionReferenceCandidate final {
    std::uint64_t source_offset{};
    std::optional<core::Address> target;
    std::string target_entity;
    std::string location_name;
    bool external{};
    /// Authoritative field shape supplied by a PE relocation or metadata schema, not inferred from an xref.
    std::optional<section_materializer::ReferenceFieldEncoding> required_encoding;
    /// Only EndAddress has this role. It names the preceding runtime-function interval,
    /// not whichever symbol happens to start at the same original address.
    std::optional<core::Address> runtime_function_begin;
    /// BeginAddress carries its matching exclusive end. Both fields must resolve to the same
    /// owned code interval, independently of other symbols at the original numerical address.
    std::optional<core::Address> runtime_function_end;

    [[nodiscard]] bool is_runtime_function_boundary() const noexcept {
        return runtime_function_begin.has_value() || runtime_function_end.has_value();
    }

    /// BeginAddress carries its paired exclusive end, while EndAddress carries its begin.
    [[nodiscard]] bool is_runtime_function_begin() const noexcept {
        return runtime_function_end.has_value() && !runtime_function_begin.has_value();
    }

    /// EndAddress carries its paired begin, and never its own paired end.
    [[nodiscard]] bool is_runtime_function_end() const noexcept {
        return runtime_function_begin.has_value() && !runtime_function_end.has_value();
    }
};

/// Function facts needed to select a generated relocation target without querying project state.
struct DataSectionFunctionTarget final {
    core::Address entry;
    bool external{};
    std::string library_name;
    std::string link_name;
    std::string display_name;
    std::uint64_t addend{}; ///< Offset from the materialized function entry for a proven interior code target.
    /// Stable project function identity used for the source impact edge.
    std::string entity_id;
};

/// Function ownership policy for a referenced executable address. An exclusive end boundary
/// can also be the start of an unindexed runtime function, so it is only reusable as a code body
/// when the PE runtime-function table independently marks it as BeginAddress.
enum class AddressTakenCodeTargetOwner : std::uint8_t {
    none,
    exact_function_entry,
    function_body,
    exclusive_function_end,
    ambiguous
};

[[nodiscard]] inline AddressTakenCodeTargetOwner classify_address_taken_code_target_owner(
    bool exact_function_entry, std::size_t containing_function_count, bool function_body_end_boundary,
    bool is_runtime_function_end, bool is_runtime_function_begin) noexcept {
    if (exact_function_entry)
        return AddressTakenCodeTargetOwner::exact_function_entry;
    // Runtime EndAddress is an exclusive data boundary even when padding makes it fall
    // after the Listing body's final instruction. A shared BeginAddress remains eligible.
    if (is_runtime_function_end && !is_runtime_function_begin)
        return AddressTakenCodeTargetOwner::exclusive_function_end;
    if (containing_function_count > 1U)
        return AddressTakenCodeTargetOwner::ambiguous;
    if (containing_function_count == 1U)
        return function_body_end_boundary ? AddressTakenCodeTargetOwner::exclusive_function_end
                                          : AddressTakenCodeTargetOwner::function_body;
    return AddressTakenCodeTargetOwner::none;
}

[[nodiscard]] inline bool should_capture_address_taken_code_target(
    AddressTakenCodeTargetOwner owner, bool is_runtime_function_begin) noexcept {
    return owner == AddressTakenCodeTargetOwner::none ||
           (owner == AddressTakenCodeTargetOwner::exclusive_function_end && is_runtime_function_begin);
}

/// Exclusive ends are properties of owned ranges, not of the position of the function entry.
/// A cold range can precede the entry in the original image. Do not subtract the entry here.
[[nodiscard]] inline bool is_function_body_end_boundary(
    const core::FunctionSnapshot& function, const core::Address& target) noexcept {
    if (target.space != function.key.entry.space || target.offset == 0U)
        return false;
    return std::ranges::any_of(function.body.ranges(), [&](const core::AddressRange& range) {
        return range.end.space == target.space && range.end.offset == target.offset - 1U;
    });
}

/// A code-end symbol belongs to a particular emitted function, not to a numerical address alone.
/// Two adjacent functions can share an original address (A's exclusive end and B's entry), but
/// after assembly and linker alignment they need not share an address anymore. Use the function
/// linker identity as the namespace. The same naming policy is used by the data and code renderers.
[[nodiscard]] inline std::string function_code_end_link_name(std::string_view function_link_name,
                                                             const core::Address& boundary) {
    return section_materializer::assembler_link_name(
        std::format("?__recode_code_end_{}_{:x}", function_link_name, boundary.offset));
}

/// A range-start identity is distinct from the procedure entry, particularly when a cold
/// fragment is emitted before the main entry. Never derive it from a stale original addend.
[[nodiscard]] inline std::string function_code_start_link_name(std::string_view function_link_name,
                                                               const core::Address& boundary) {
    return section_materializer::assembler_link_name(
        std::format("?__recode_code_start_{}_{:x}", function_link_name, boundary.offset));
}

[[nodiscard]] inline std::optional<ResolvedReference> resolve_function_body_start_reference(
    const core::FunctionSnapshot& function, const core::Address& target, std::string_view function_link_name) {
    if (function_link_name.empty() || target.space != function.key.entry.space ||
        !std::ranges::any_of(function.body.ranges(), [&](const core::AddressRange& range) {
            return range.start == target;
        }))
        return std::nullopt;
    return ResolvedReference{target, ReferenceKind::function,
        std::format("Code range start of {} at 0x{:X}", function.name, target.offset),
        function_code_start_link_name(function_link_name, target), 0U};
}

/// The snapshot must own the whole runtime-function interval within one contiguous body range.
/// A neighbouring function at EndAddress is not an owner of that interval.
[[nodiscard]] inline bool owns_runtime_function_interval(const core::FunctionSnapshot& function,
                                                          const core::Address& begin, const core::Address& end) {
    if (begin.space != end.space || begin.space != function.key.entry.space || begin.offset >= end.offset)
        return false;
    const core::Address final_byte{end.space, end.offset - 1U};
    return std::ranges::any_of(function.body.ranges(), [&](const core::AddressRange& range) {
        return range.contains(begin) && range.contains(final_byte);
    });
}

/// PE can describe a strict subinterval of a Listing function. Its ownership is proven
/// by the complete interval, not by equality with Listing's start/end. Code capture
/// must independently verify the requested boundary is an actual instruction boundary.
[[nodiscard]] inline std::optional<ResolvedReference> resolve_runtime_function_boundary(
    const core::FunctionSnapshot& function, const core::Address& begin, const core::Address& end,
    bool exclusive_end, std::string_view function_link_name) {
    if (function_link_name.empty() || !owns_runtime_function_interval(function, begin, end))
        return std::nullopt;
    const auto& target = exclusive_end ? end : begin;
    return ResolvedReference{target, ReferenceKind::function,
        std::format("AMD64 runtime-function {} of {} at 0x{:X}",
            exclusive_end ? "end" : "start", function.name, target.offset),
        exclusive_end ? function_code_end_link_name(function_link_name, target)
                      : function_code_start_link_name(function_link_name, target), 0U};
}

/// Build a relocation to an exclusive body boundary rather than to entry + original byte count.
/// The renderer defines the symbol immediately after the last instruction of that owned range.
[[nodiscard]] inline std::optional<ResolvedReference> resolve_function_body_end_reference(
    const core::FunctionSnapshot& function, const core::Address& target, std::string_view function_link_name) {
    if (function_link_name.empty() || !is_function_body_end_boundary(function, target))
        return std::nullopt;
    return ResolvedReference{target, ReferenceKind::function,
        std::format("Exclusive code end of {} at 0x{:X}", function.name, target.offset),
        function_code_end_link_name(function_link_name, target), 0U};
}

/// Indexed symbol facts used to construct an import slot for a data-section reference.
struct DataSectionExternalTarget final {
    std::string entity_id;
    bool external{};
    std::string library_name;
    std::string api_name;
    std::string external_identity;
};

/// Service-selected relocation overlays and owner-resolution diagnostics for one captured section.
struct DataSectionReferencePlan final {
    std::vector<section_materializer::Relocation> relocations;
    std::vector<section_materializer::ImportSlot> import_slots;
    std::vector<section_materializer::UnresolvedReferenceField> unresolved_fields;
    std::size_t exact_global_owner_matches{};
    std::size_t interior_global_owner_matches{};
    std::size_t outside_global_owner_extents{};
};

/// Resolves captured data-section references into relocations, import slots, or explicit unresolved fields.
/// Runtime supplies only bounded indexed facts and a byte reader; this policy owns conflict handling, storage
/// encoding proof, linker-target precedence, and generated-global extent checks.
[[nodiscard]] inline core::Result<DataSectionReferencePlan> plan_data_section_reference_overlays(
    std::span<const DataSectionReferenceCandidate> references,
    std::span<const DataSectionFunctionTarget> functions,
    std::span<const DataSectionExternalTarget> external_targets,
    std::vector<DataGlobalOwnerCandidate> global_owners,
    const std::map<core::Address, core::MemoryRegion>& target_memory_regions, std::size_t section_size,
    std::uint8_t pointer_size, std::uint64_t preferred_image_base,
    const section_materializer::ByteReader& read_bytes,
    const std::map<std::uint64_t, DataSectionFunctionTarget>& runtime_boundary_targets = {}) {
    if (section_size == 0U || read_bytes == nullptr || (pointer_size != 4U && pointer_size != 8U))
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "MASM data-section reference planning requires a bounded section reader"));
    if (!std::ranges::is_sorted(references, {}, &DataSectionReferenceCandidate::source_offset) ||
        !std::ranges::is_sorted(functions, {}, &DataSectionFunctionTarget::entry) ||
        !std::ranges::is_sorted(external_targets, {}, &DataSectionExternalTarget::entity_id))
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "MASM data-section facts must be ordered before planning"));

    std::vector<GlobalOwnerCandidate> owner_candidates;
    owner_candidates.reserve(global_owners.size());
    std::map<std::string_view, const DataGlobalOwnerCandidate*, std::less<>> owners_by_id;
    for (const auto& owner : global_owners) {
        owner_candidates.push_back({owner.entity_id, owner.address, owner.storage_size});
        const auto [found, inserted] = owners_by_id.try_emplace(owner.entity_id, &owner);
        if (!inserted && (found->second->address != owner.address ||
                          found->second->storage_size != owner.storage_size ||
                          found->second->link_name != owner.link_name))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Conflicting MASM global owner facts"));
    }
    GlobalOwnerResolver global_owner_resolver{std::move(owner_candidates)};
    DataSectionReferencePlan plan;
    constexpr std::size_t byte_window_limit{64U * 1024U};
    section_materializer::BoundedByteWindow byte_window{section_size, byte_window_limit, read_bytes};
    const auto find_function = [functions](const core::Address& address) -> const DataSectionFunctionTarget* {
        const auto found = std::ranges::lower_bound(functions, address, {}, &DataSectionFunctionTarget::entry);
        return found != functions.end() && found->entry == address ? std::addressof(*found) : nullptr;
    };
    const auto find_external = [external_targets](std::string_view id) -> const DataSectionExternalTarget* {
        const auto found = std::ranges::lower_bound(external_targets, std::string{id}, {},
                                                    &DataSectionExternalTarget::entity_id);
        return found != external_targets.end() && found->entity_id == id ? std::addressof(*found) : nullptr;
    };
    const auto read_encoding = [&](std::size_t candidate_index, const DataSectionReferenceCandidate& candidate)
        -> core::Result<std::optional<section_materializer::ReferenceFieldEncoding>> {
        const auto source_offset = references[candidate_index].source_offset;
        if (source_offset > section_size || section_size - static_cast<std::size_t>(source_offset) < 4U)
            return std::optional<section_materializer::ReferenceFieldEncoding>{};
        const auto width = std::min<std::size_t>(8U, section_size - static_cast<std::size_t>(source_offset));
        auto read_ahead = width;
        if (!byte_window.contains(source_offset, width)) {
            // Dense pages share one window; sparse reference sets read only the needed prefix.
            for (auto index = candidate_index; index < references.size(); ++index) {
                const auto next_offset = references[index].source_offset;
                if (next_offset < source_offset || next_offset > section_size ||
                    next_offset - source_offset > byte_window_limit - 8U)
                    break;
                if (section_size - next_offset >= 4U)
                    read_ahead = std::max(read_ahead, static_cast<std::size_t>(
                        next_offset - source_offset + std::min<std::uint64_t>(8U, section_size - next_offset)));
            }
        }
        const auto field = byte_window.read(source_offset, width, read_ahead);
        if (!field)
            return std::unexpected(field.error());
        const auto encoding = section_materializer::match_reference_field_encoding(
            *field, candidate.target->offset, preferred_image_base, pointer_size, candidate.required_encoding);
        return encoding;
    };

    std::size_t cursor{};
    while (cursor < references.size()) {
        const auto source_offset = references[cursor].source_offset;
        auto group_end = cursor + 1U;
        while (group_end < references.size() && references[group_end].source_offset == source_offset)
            ++group_end;
        // Reconcile compatible evidence instead of treating missing entity/encoding hints as contradictions.
        auto first = references[cursor];
        // A PE code-boundary role is authoritative even if an ordinary xref arrived first.
        // Keep the source-field identity through resolution, not just its numerical address.
        for (const auto& current : references.subspan(cursor, group_end - cursor))
            if (current.is_runtime_function_boundary()) {
                first = current;
                break;
            }
        bool ambiguous{};
        std::uint8_t mandatory_width = first.required_encoding ? first.required_encoding->width : 0U;
        for (const auto& current : references.subspan(cursor, group_end - cursor)) {
            if (current.required_encoding)
                mandatory_width = std::max(mandatory_width, current.required_encoding->width);
            ambiguous |= first.external != current.external ||
                         (first.target && current.target && first.target != current.target) ||
                         (!first.is_runtime_function_boundary() && !first.target_entity.empty() &&
                          !current.target_entity.empty() && first.target_entity != current.target_entity) ||
                         (first.is_runtime_function_boundary() && current.is_runtime_function_boundary() &&
                          (first.runtime_function_begin != current.runtime_function_begin ||
                           first.runtime_function_end != current.runtime_function_end)) ||
                         (first.required_encoding && current.required_encoding &&
                          first.required_encoding != current.required_encoding);
            if (!first.target)
                first.target = current.target;
            if (!first.is_runtime_function_boundary() && first.target_entity.empty())
                first.target_entity = current.target_entity;
            if (!first.required_encoding)
                first.required_encoding = current.required_encoding;
            if (first.location_name.empty() ||
                (!current.location_name.empty() && current.location_name < first.location_name))
                first.location_name = current.location_name;
        }
        if (mandatory_width != 0U) {
            if ((mandatory_width != 4U && mandatory_width != pointer_size) ||
                source_offset > section_size || mandatory_width > section_size - source_offset)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Mandatory MASM relocation exceeds its section"));
            if (ambiguous || !first.target || first.external) {
                plan.unresolved_fields.push_back({source_offset, mandatory_width,
                    "Conflicting or missing mandatory PE relocation target", first.target_entity, true});
                cursor = group_end;
                continue;
            }
        }
        if (!ambiguous && source_offset <= section_size && 4U <= section_size - source_offset) {
            const auto* external = find_external(first.target_entity);
            const DataSectionFunctionTarget* function{};
            if (first.is_runtime_function_boundary()) {
                const auto boundary = runtime_boundary_targets.find(source_offset);
                if (boundary != runtime_boundary_targets.end() && first.target && boundary->second.entry == *first.target &&
                    boundary->second.addend == 0U && !boundary->second.external && !boundary->second.link_name.empty())
                    function = std::addressof(boundary->second);
                else {
                    // A stale entry-relative addend is never a valid fallback for either boundary.
                    plan.unresolved_fields.push_back({source_offset, 4U,
                        first.runtime_function_begin
                            ? "No emitted exclusive boundary for AMD64 RUNTIME_FUNCTION EndAddress"
                            : "No emitted code start for AMD64 RUNTIME_FUNCTION BeginAddress", {}, true});
                    cursor = group_end;
                    continue;
                }
            } else if (first.target) {
                function = find_function(*first.target);
            }
            const bool imported_function = function != nullptr && function->external;
            if (!first.required_encoding &&
                (first.external || imported_function || (external != nullptr && external->external))) {
                std::string library = external == nullptr ? std::string{"external"} : external->library_name;
                std::string api = external == nullptr ? first.location_name : external->api_name;
                if (imported_function) {
                    library = function->library_name.empty() ? std::string{"external"} : function->library_name;
                    api = function->display_name;
                }
                if (external != nullptr && !external->external_identity.empty()) {
                    const auto split = external->external_identity.find('!');
                    if (split != std::string::npos) {
                        library = external->external_identity.substr(0U, split);
                        api = external->external_identity.substr(split + 1U);
                    }
                }
                if (api.empty())
                    api = first.location_name.empty() ? first.target_entity : first.location_name;
                if (pointer_size <= section_size - source_offset)
                    plan.import_slots.push_back(
                        {source_offset, pointer_size, std::move(library), std::move(api),
                         !first.target_entity.empty() ? first.target_entity
                         : function != nullptr      ? function->entity_id
                         : external != nullptr      ? external->entity_id
                                                    : std::string{}});
            } else if (first.target && !first.external) {
                const auto encoding = read_encoding(cursor, first);
                if (!encoding)
                    return std::unexpected(encoding.error());
                if (!encoding->has_value()) {
                    if (first.required_encoding)
                        plan.unresolved_fields.push_back({source_offset, first.required_encoding->width,
                            "Mandatory PE relocation does not match its encoded bytes", first.target_entity, true});
                    cursor = group_end;
                    continue;
                }
                const auto image_base = resolve_preferred_image_base(*first.target, preferred_image_base);
                if (image_base) {
                    plan.relocations.push_back({source_offset, encoding->value().width, encoding->value().encoding,
                                                image_base->link_name, section_materializer::SymbolKind::global,
                                                image_base->display_name, 0, first.target_entity});
                } else if (function != nullptr && !function->external && !function->link_name.empty()) {
                    if (function->addend <=
                        static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                        plan.relocations.push_back({source_offset, encoding->value().width,
                                                    encoding->value().encoding,
                                                    section_materializer::assembler_link_name(function->link_name),
                                                    section_materializer::SymbolKind::function,
                                                    function->display_name,
                                                    static_cast<std::int64_t>(function->addend), function->entity_id});
                    else
                        plan.unresolved_fields.push_back({source_offset, encoding->value().width,
                            "Function interior target offset exceeds the supported relocation range",
                            function->entity_id, first.required_encoding.has_value()});
                } else if (function != nullptr && !function->external) {
                    plan.unresolved_fields.push_back(
                        {source_offset, encoding->value().width,
                         "Function pointer to " + function->display_name +
                             "; source declaration is not materialized",
                         function->entity_id, first.required_encoding.has_value()});
                } else {
                    const auto owner_match = global_owner_resolver.resolve(*first.target);
                    switch (owner_match.kind) {
                        case GlobalOwnerMatchKind::exact:
                            ++plan.exact_global_owner_matches;
                            break;
                        case GlobalOwnerMatchKind::interior:
                            ++plan.interior_global_owner_matches;
                            break;
                        case GlobalOwnerMatchKind::outside_storage:
                            ++plan.outside_global_owner_extents;
                            break;
                        case GlobalOwnerMatchKind::none:
                        case GlobalOwnerMatchKind::ambiguous_alias:
                        case GlobalOwnerMatchKind::cross_section:
                            break;
                    }
                    if (owner_match.owner && owner_match.owner->second <=
                                                 static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
                        const auto* owner = owners_by_id.at(owner_match.owner->first);
                        plan.relocations.push_back(
                            {source_offset, encoding->value().width, encoding->value().encoding,
                             section_materializer::assembler_link_name(owner->link_name),
                             section_materializer::SymbolKind::global, owner->display_name,
                             static_cast<std::int64_t>(owner_match.owner->second), owner->entity_id});
                    } else {
                        if (const auto section = resolve_mapped_section_address(*first.target, target_memory_regions);
                            section && section->addend <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
                            plan.relocations.push_back(
                                {source_offset, encoding->value().width, encoding->value().encoding,
                                 section->link_name, section_materializer::SymbolKind::global, section->display_name,
                                 static_cast<std::int64_t>(section->addend), first.target_entity});
                            cursor = group_end;
                            continue;
                        }
                        const auto target_address = std::format("{}:0x{:X}", first.target->space.name(),
                                                                first.target->offset);
                        plan.unresolved_fields.push_back({
                            source_offset, encoding->value().width,
                            "Reference: " + target_address + "; no materialized linker owner is available",
                            first.target_entity, first.required_encoding.has_value()});
                    }
                }
            }
        }
        cursor = group_end;
    }
    return plan;
}

/// Proves and coalesces relocations for one bounded private memory copy. Both function companions and PE-section
/// generation use the same byte/reference-field recognition, clipping, conflict, and overlap rules.
[[nodiscard]] inline core::Result<MemoryCopyRelocationPlan> plan_memory_copy_relocations(
    core::Address copy_address, std::span<const std::uint8_t> copy_bytes, bool switch_table,
    std::span<const core::Address> switch_targets, core::Address capture_start, std::size_t halo_before,
    std::span<const std::uint8_t> captured_bytes, std::span<const core::Reference> references,
    std::uint64_t preferred_image_base, std::uint8_t pointer_size,
    const std::function<bool(const core::Address&)>& is_local_instruction, std::size_t maximum_copy_bytes,
    std::size_t maximum_reference_count) {
    constexpr std::size_t maximum_capture_halo{14U};
    if (copy_bytes.empty() || copy_bytes.size() > maximum_copy_bytes || references.size() > maximum_reference_count ||
        captured_bytes.size() > maximum_copy_bytes + maximum_capture_halo || halo_before > 7U ||
        copy_address.space != capture_start.space || capture_start.offset > copy_address.offset ||
        copy_address.offset - capture_start.offset != halo_before || halo_before > captured_bytes.size() ||
        copy_bytes.size() > captured_bytes.size() - halo_before ||
        !std::ranges::equal(copy_bytes, captured_bytes.subspan(halo_before, copy_bytes.size())) ||
        (pointer_size != 4U && pointer_size != 8U) || is_local_instruction == nullptr)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "MASM relocation planning requires a bounded, byte-matched memory copy and reference page"));
    if ((!switch_table && !switch_targets.empty()) ||
        (switch_table && switch_targets.size() > copy_bytes.size() / sizeof(std::uint32_t)))
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "MASM switch-table targets do not fit their captured DWORD storage"));

    std::map<std::size_t, MemoryRelocation> fields;
    if (switch_table) {
        for (std::size_t slot{}; slot < switch_targets.size(); ++slot) {
            const auto& target = switch_targets[slot];
            const auto kind = is_local_instruction(target) ? ReferenceKind::local_label : ReferenceKind::external;
            fields.emplace(slot * sizeof(std::uint32_t), MemoryRelocation{
                slot * sizeof(std::uint32_t), sizeof(std::uint32_t), MemoryRelocationEncoding::image_relative,
                {target, kind}});
        }
    }

    MemoryCopyRelocationPlan plan;
    std::set<std::size_t> conflicting_starts;
    for (const auto& edge : references) {
        if (edge.source.space != capture_start.space || edge.source.offset < capture_start.offset ||
            edge.source.offset - capture_start.offset >= captured_bytes.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "MASM relocation reference falls outside its captured byte window"));
        if (!edge.target || edge.source_reference || edge.target->space != copy_address.space ||
            edge.kind == core::ReferenceKind::fallthrough || edge.kind == core::ReferenceKind::scalar ||
            edge.kind == core::ReferenceKind::stack ||
            edge.location_kind == core::ReferenceLocationKind::stack ||
            edge.location_kind == core::ReferenceLocationKind::register_location)
            continue;

        const auto source_offset = static_cast<std::size_t>(edge.source.offset - capture_start.offset);
        const auto field_bytes = captured_bytes.subspan(source_offset);
        const auto encoding = section_materializer::match_reference_field_encoding(
            field_bytes, edge.target->offset, preferred_image_base, pointer_size);
        auto width = encoding ? encoding->width : std::uint8_t{};
        auto format = encoding && encoding->encoding == section_materializer::RelocationEncoding::image_relative
                          ? MemoryRelocationEncoding::image_relative
                          : MemoryRelocationEncoding::pointer;
        if (!encoding && edge.location_kind == core::ReferenceLocationKind::offset_memory && edge.offset &&
            *edge.offset > 0 && field_bytes.size() >= sizeof(std::uint32_t) &&
            read_little_endian_dword(field_bytes) == static_cast<std::uint64_t>(*edge.offset)) {
            width = sizeof(std::uint32_t);
            format = MemoryRelocationEncoding::section_relative;
        }
        if (width == 0U || source_offset + width <= halo_before)
            continue;

        const auto start = std::max(source_offset, halo_before) - halo_before;
        const auto copy_end = halo_before + copy_bytes.size();
        const auto end = std::min(source_offset + width, copy_end) - halo_before;
        ResolvedReference target{*edge.target, ReferenceKind::external};
        if (source_offset >= halo_before && end - start == width) {
            target.link_name = edge.target_entity ? edge.target_entity->value() : std::string{};
            plan.target_addresses.push_back(*edge.target);
            if (edge.target_entity)
                plan.target_entity_ids.push_back(edge.target_entity->value());
            if (format == MemoryRelocationEncoding::section_relative)
                target.addend = static_cast<std::uint64_t>(*edge.offset);
        } else {
            target.kind = ReferenceKind::local_data;
        }
        const auto [selected, inserted] = fields.try_emplace(start, MemoryRelocation{
            start, end - start, format, target});
        if (!inserted) {
            auto& field = selected->second;
            auto& existing = field.target;
            const bool clipped = target.kind == ReferenceKind::local_data ||
                                 existing.kind == ReferenceKind::local_data;
            const bool incompatible = existing.target != target.target || field.width != end - start ||
                                      field.encoding != format || existing.addend != target.addend ||
                                      (!existing.link_name.empty() && !target.link_name.empty() &&
                                       existing.link_name != target.link_name);
            if (incompatible)
                conflicting_starts.emplace(start);
            if (incompatible || clipped || conflicting_starts.contains(start)) {
                // A conflicting or clipped field must stay raw. Select its diagnostic address and
                // shape deterministically so permuting evidence cannot change the resulting plan.
                field.width = std::max(field.width, end - start);
                field.encoding = std::min(field.encoding, format);
                existing = {std::min(existing.target, target.target), ReferenceKind::local_data};
            } else if (existing.kind == ReferenceKind::external && existing.link_name.empty()) {
                existing.link_name = std::move(target.link_name);
            }
        }
    }

    plan.overlapping_field_count = conflicting_starts.size();
    plan.relocations.reserve(fields.size());
    section_materializer::visit_overlapping_field_groups(fields.begin(), fields.end(),
        [](const auto& entry) { return entry.first; },
        [](const auto& entry) { return entry.first + entry.second.width; },
        [&](auto first, auto last, std::size_t end) {
            auto field = std::move(first->second);
            if (std::next(first) != last) {
                field.width = end - first->first;
                field.target.kind = ReferenceKind::local_data;
                field.target.link_name.clear();
                plan.overlapping_field_count += static_cast<std::size_t>(std::distance(first, last)) - 1U;
            }
            plan.relocations.push_back(std::move(field));
        });
    std::ranges::sort(plan.target_addresses);
    plan.target_addresses.erase(std::unique(plan.target_addresses.begin(), plan.target_addresses.end()),
                                plan.target_addresses.end());
    std::ranges::sort(plan.target_entity_ids);
    plan.target_entity_ids.erase(std::unique(plan.target_entity_ids.begin(), plan.target_entity_ids.end()),
                                 plan.target_entity_ids.end());
    return plan;
}


} // namespace recode::source_materialization::masm



