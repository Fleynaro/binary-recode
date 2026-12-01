// Module purpose: This module renders independently assemblable MASM companions from bounded instruction and
// initializer snapshots. Runtime owns indexed capture, symbol lookup, freshness, and publication.
export module recode.source_materialization.masm;

import std;
import recode.source_materialization.masm.data_sections;
import recode.core.address;
import recode.core.diagnostics;
import recode.core.memory_region;
import recode.core.reference;
import recode.core.source_materialization;
import recode.core.function;
import recode.core.contracts.project_query;

export namespace recode::source_materialization::masm {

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

/// One generated C++ global with a valid linker identity, offered as an owner for captured data addresses.
struct DataGlobalOwnerCandidate final {
    std::string entity_id;
    std::string link_name;
    std::string display_name;
    core::Address address;
    std::uint32_t storage_size{};
};

/// Describes why the nearest preceding generated global could or could not own a data address.
enum class DataGlobalOwnerMatchKind : std::uint8_t {
    none,
    exact,
    interior,
    outside_storage
};

/// Result of resolving one address against the bounded set of generated globals captured for a source file.
struct DataGlobalOwnerMatch final {
    /// Points into the resolver's immutable candidate storage; valid while that resolver remains alive.
    const DataGlobalOwnerCandidate* owner{};
    std::uint64_t addend{};
    DataGlobalOwnerMatchKind kind{DataGlobalOwnerMatchKind::none};
};

/// Applies the shared MASM policy for mapping captured data addresses to generated global linker identities.
/// Candidates are runtime-selected and file-scoped; an interior address is owned only while it remains inside the
/// nearest preceding global's known storage extent.
class DataGlobalOwnerResolver final {
public:
    explicit DataGlobalOwnerResolver(std::vector<DataGlobalOwnerCandidate> candidates)
        : candidates_(std::move(candidates)) {
        std::ranges::sort(candidates_, [](const auto& left, const auto& right) {
            if (left.address.space != right.address.space)
                return left.address.space < right.address.space;
            if (left.address.offset != right.address.offset)
                return left.address.offset < right.address.offset;
            return left.entity_id < right.entity_id;
        });
        candidates_.erase(std::unique(candidates_.begin(), candidates_.end(), [](const auto& left, const auto& right) {
            return left.entity_id == right.entity_id;
        }), candidates_.end());
    }

    /// Resolves a target using the same deterministic nearest-start order as the emitted global aliases.
    [[nodiscard]] DataGlobalOwnerMatch resolve(const core::Address& target) const {
        const auto after = std::upper_bound(candidates_.begin(), candidates_.end(),
            std::pair{target.space.name(), target.offset}, [](const auto& key, const auto& candidate) {
                return key.first < candidate.address.space.name() ||
                       (key.first == candidate.address.space.name() && key.second < candidate.address.offset);
            });
        if (after == candidates_.begin())
            return {};

        const auto nearest = std::prev(after);
        if (nearest->address.space != target.space)
            return {};

        const auto offset = target.offset - nearest->address.offset;
        if (offset == 0U)
            return {std::addressof(*nearest), offset, DataGlobalOwnerMatchKind::exact};
        // Several generated identities may describe the same exact storage start while carrying different
        // declarations/sizes. Keep the historical stable-ID preference where possible, but do not reject an
        // interior relocation merely because the preferred alias has a smaller extent than another alias.
        auto alias = nearest;
        for (;;) {
            if (alias->storage_size != 0U && offset < alias->storage_size)
                return {std::addressof(*alias), offset, DataGlobalOwnerMatchKind::interior};
            if (alias == candidates_.begin())
                break;
            const auto previous = std::prev(alias);
            if (previous->address.space != nearest->address.space ||
                previous->address.offset != nearest->address.offset)
                break;
            alias = previous;
        }
        return {nullptr, 0U, DataGlobalOwnerMatchKind::outside_storage};
    }

private:
    std::vector<DataGlobalOwnerCandidate> candidates_;
};

/// One indexed reference captured from a data section before its storage encoding is proven.
struct DataSectionReferenceCandidate final {
    std::uint64_t source_offset{};
    std::optional<core::Address> target;
    std::string target_entity;
    std::string location_name;
    bool external{};
};

/// Function facts needed to select a generated relocation target without querying project state.
struct DataSectionFunctionTarget final {
    core::Address entry;
    bool external{};
    std::string library_name;
    std::string link_name;
    std::string display_name;
};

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
    std::vector<data_sections::Relocation> relocations;
    std::vector<data_sections::ImportSlot> import_slots;
    std::vector<data_sections::UnresolvedReferenceField> unresolved_fields;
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
    std::vector<DataGlobalOwnerCandidate> global_owners, std::size_t section_size, std::uint8_t pointer_size,
    std::uint64_t preferred_image_base, const data_sections::ByteReader& read_bytes) {
    if (section_size == 0U || read_bytes == nullptr || (pointer_size != 4U && pointer_size != 8U))
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "MASM data-section reference planning requires a bounded section reader"));
    if (!std::ranges::is_sorted(references, {}, &DataSectionReferenceCandidate::source_offset) ||
        !std::ranges::is_sorted(functions, {}, &DataSectionFunctionTarget::entry) ||
        !std::ranges::is_sorted(external_targets, {}, &DataSectionExternalTarget::entity_id))
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "MASM data-section facts must be ordered before planning"));

    DataGlobalOwnerResolver global_owner_resolver{std::move(global_owners)};
    DataSectionReferencePlan plan;
    constexpr std::size_t byte_window_limit{64U * 1024U};
    std::vector<std::uint8_t> byte_window;
    std::uint64_t byte_window_start{std::numeric_limits<std::uint64_t>::max()};
    const auto find_function = [functions](const core::Address& address) -> const DataSectionFunctionTarget* {
        const auto found = std::ranges::lower_bound(functions, address, {}, &DataSectionFunctionTarget::entry);
        return found != functions.end() && found->entry == address ? std::addressof(*found) : nullptr;
    };
    const auto find_external = [external_targets](std::string_view id) -> const DataSectionExternalTarget* {
        const auto found = std::ranges::lower_bound(external_targets, std::string{id}, {},
                                                    &DataSectionExternalTarget::entity_id);
        return found != external_targets.end() && found->entity_id == id ? std::addressof(*found) : nullptr;
    };
    const auto read_encoding = [&](std::size_t candidate_index, std::uint64_t target_address)
        -> core::Result<std::optional<data_sections::ReferenceFieldEncoding>> {
        const auto source_offset = references[candidate_index].source_offset;
        if (source_offset > section_size || section_size - static_cast<std::size_t>(source_offset) < 4U)
            return std::optional<data_sections::ReferenceFieldEncoding>{};
        const auto cached = byte_window_start != std::numeric_limits<std::uint64_t>::max() &&
                            source_offset >= byte_window_start &&
                            source_offset - byte_window_start <= byte_window.size() &&
                            std::min<std::size_t>(8U, section_size - static_cast<std::size_t>(source_offset)) <=
                                byte_window.size() - static_cast<std::size_t>(source_offset - byte_window_start);
        if (!cached) {
            const auto maximum_end = std::min<std::uint64_t>(section_size, source_offset + byte_window_limit);
            auto read_end = std::min<std::uint64_t>(section_size, source_offset + 8U);
            for (auto index = candidate_index; index < references.size(); ++index) {
                const auto next_offset = references[index].source_offset;
                if (next_offset < source_offset || next_offset > maximum_end ||
                    next_offset - source_offset > byte_window_limit - 8U)
                    break;
                if (next_offset <= section_size && section_size - static_cast<std::size_t>(next_offset) >= 4U)
                    read_end = std::max(read_end, std::min<std::uint64_t>(section_size, next_offset + 8U));
            }
            byte_window_start = source_offset;
            byte_window.resize(static_cast<std::size_t>(read_end - source_offset));
            const auto read_result = read_bytes(byte_window_start, byte_window);
            if (!read_result)
                return std::unexpected(read_result.error());
        }
        const auto byte_offset = static_cast<std::size_t>(source_offset - byte_window_start);
        const auto encoding = data_sections::match_reference_field_encoding(
            std::span<const std::uint8_t>{byte_window}.subspan(byte_offset), target_address,
            preferred_image_base, pointer_size);
        return encoding;
    };

    std::size_t cursor{};
    while (cursor < references.size()) {
        const auto source_offset = references[cursor].source_offset;
        auto group_end = cursor + 1U;
        while (group_end < references.size() && references[group_end].source_offset == source_offset)
            ++group_end;
        const auto& first = references[cursor];
        const bool ambiguous = std::ranges::any_of(references.subspan(cursor + 1U, group_end - cursor - 1U),
            [&first](const auto& current) {
                return current.target != first.target || current.target_entity != first.target_entity ||
                       current.external != first.external;
            });
        if (!ambiguous && source_offset <= section_size && 4U <= section_size - source_offset) {
            const auto* external = find_external(first.target_entity);
            const auto* function = first.target ? find_function(*first.target) : nullptr;
            const bool imported_function = function != nullptr && function->external;
            if (first.external || imported_function || (external != nullptr && external->external)) {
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
                    plan.import_slots.push_back({source_offset, pointer_size, std::move(library), std::move(api)});
            } else if (first.target && !first.external) {
                const auto encoding = read_encoding(cursor, first.target->offset);
                if (!encoding)
                    return std::unexpected(encoding.error());
                if (!encoding->has_value()) {
                    cursor = group_end;
                    continue;
                }
                if (function != nullptr && !function->external && !function->link_name.empty()) {
                    plan.relocations.push_back({source_offset, encoding->value().width, encoding->value().encoding,
                                                data_sections::assembler_link_name(function->link_name),
                                                data_sections::SymbolKind::function, function->display_name, 0});
                } else if (function != nullptr && !function->external) {
                    plan.unresolved_fields.push_back(
                        {source_offset, encoding->value().width,
                         "Function pointer to " + function->display_name +
                             "; source declaration is not materialized"});
                } else {
                    const auto owner_match = global_owner_resolver.resolve(*first.target);
                    switch (owner_match.kind) {
                        case DataGlobalOwnerMatchKind::exact:
                            ++plan.exact_global_owner_matches;
                            break;
                        case DataGlobalOwnerMatchKind::interior:
                            ++plan.interior_global_owner_matches;
                            break;
                        case DataGlobalOwnerMatchKind::outside_storage:
                            ++plan.outside_global_owner_extents;
                            break;
                        case DataGlobalOwnerMatchKind::none:
                            break;
                    }
                    if (owner_match.owner && owner_match.addend <=
                                                 static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
                        plan.relocations.push_back(
                            {source_offset, encoding->value().width, encoding->value().encoding,
                             data_sections::assembler_link_name(owner_match.owner->link_name),
                             data_sections::SymbolKind::global, owner_match.owner->display_name,
                             static_cast<std::int64_t>(owner_match.addend)});
                    }
                }
            }
        }
        cursor = group_end;
    }
    return plan;
}

/// One generated C++ global offered as an owner for copied or referenced addresses.
struct GlobalOwnerCandidate final {
    std::string entity_id;
    core::Address address;
};

/// Reports the outcome of resolving a symbol owner against a captured PE section catalog.
enum class GlobalOwnerMatchKind : std::uint8_t {
    none,
    exact,
    interior,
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
        std::ranges::sort(candidates_, [](const auto& left, const auto& right) {
            if (left.address.space != right.address.space)
                return left.address.space < right.address.space;
            if (left.address.offset != right.address.offset)
                return left.address.offset < right.address.offset;
            return left.entity_id < right.entity_id;
        });
        candidates_.erase(std::unique(candidates_.begin(), candidates_.end(), [](const auto& left, const auto& right) {
            return left.entity_id == right.entity_id;
        }), candidates_.end());
    }

    [[nodiscard]] GlobalOwnerMatch resolve(
        const core::Address& target,
        const std::map<core::Address, core::MemoryRegion>& address_regions,
        std::span<const core::MemoryRegion> section_regions) const {
        const auto after = std::upper_bound(candidates_.begin(), candidates_.end(),
            std::pair{target.space.name(), target.offset}, [](const auto& key, const auto& candidate) {
                return key.first < candidate.address.space.name() ||
                       (key.first == candidate.address.space.name() && key.second < candidate.address.offset);
            });
        if (after == candidates_.begin())
            return {};
        const auto nearest = std::prev(after);
        if (nearest->address.space != target.space)
            return {};
        const auto target_region = address_regions.find(target);
        const auto owner_region = address_regions.find(nearest->address);
        if (target_region == address_regions.end() || owner_region == address_regions.end() ||
            !data_sections::share_contiguous_pe_section(section_regions, nearest->address, target))
            return {{}, GlobalOwnerMatchKind::cross_section, false};
        const bool split_regions = target_region->second.id != owner_region->second.id;
        if (target.offset == nearest->address.offset)
            return {{std::pair{nearest->entity_id, std::uint64_t{0U}}}, GlobalOwnerMatchKind::exact, split_regions};
        if (nearest != candidates_.begin()) {
            const auto previous = std::prev(nearest);
            if (previous->address.space == nearest->address.space &&
                previous->address.offset == nearest->address.offset)
                return {{}, GlobalOwnerMatchKind::ambiguous_alias, split_regions};
        }
        return {{std::pair{nearest->entity_id, target.offset - nearest->address.offset}},
                GlobalOwnerMatchKind::interior, split_regions};
    }

private:
    std::vector<GlobalOwnerCandidate> candidates_;
};

/// One captured instruction boundary. Assembly text is the source for MASM instruction emission; bytes validate
/// the captured boundary and remain available for diagnostics, but are never emitted as instruction DB data.
struct Instruction final {
    core::Address address;
    std::vector<std::uint8_t> bytes;
    std::string assembly;
    std::optional<core::Address> branch_target;
    std::vector<ResolvedReference> references;
};

/// Definition member owned by one generated implementation file.
struct Function final {
    std::string entity_id;
    std::string display_name;
    std::string msvc_link_name;
    std::vector<Instruction> instructions;
    /// Public source definitions participate in the MSVC link-name ABI; synthetic stubs remain local to this object.
    bool public_definition{true};
};

/// How the linker must encode a proven embedded address in copied storage.
enum class MemoryRelocationEncoding : std::uint8_t {
    pointer,          ///< Full virtual address (`OFFSET`).
    image_relative,   ///< RVA from the PE image base (`IMAGEREL`).
    section_relative  ///< Offset from the beginning of the destination section (`SECTIONREL`).
};

/// One field in a private memory copy. An empty unresolved target reserves zero bytes instead of publishing a stale VA/RVA.
struct MemoryRelocation final {
    std::size_t offset{}; ///< Byte position in the copy, not an image offset.
    std::size_t width{}; ///< Number of original bytes owned by this field, including an ambiguous overlapping span.
    MemoryRelocationEncoding encoding{MemoryRelocationEncoding::pointer}; ///< Proven field representation.
    ResolvedReference target; ///< Link identity or exact local address; unresolved fields are diagnosed.
};

/// One bounded private snapshot of image storage, including data read out of executable sections.
struct ReadOnlyData final {
    core::Address source_address; ///< First byte in the imported image.
    std::string label; ///< Private assembly identity referenced by the original operands.
    std::vector<std::uint8_t> bytes; ///< Original storage; relocation slots override these bytes.
    std::uint32_t alignment{1U}; ///< Power-of-two alignment of the private label.
    std::vector<MemoryRelocation> relocations; ///< Non-overlapping fields ordered by byte offset.
    bool switch_table{}; ///< Proven DWORD dispatch table, rather than a byte-typed storage label.
    std::string global_alias_link_name; ///< Generated global identity when this range is only a private fallback.
    std::uint64_t global_alias_addend{}; ///< Offset from the generated global to this range's source address.
};

/// Service-selected relocation fields and the exact address identities required for later runtime resolution.
struct MemoryCopyRelocationPlan final {
    std::vector<MemoryRelocation> relocations;
    std::vector<core::Address> target_addresses;
    std::vector<std::string> target_entity_ids;
    std::size_t overlapping_field_count{};
};

/// Exact numeric token that names a referenced memory base in decoded x86 operands.
struct MemoryOperand final {
    std::size_t literal_start{}; ///< Offset in the original assembly string.
    std::size_t literal_length{}; ///< Length of the address token to replace, excluding the operand expression.
    std::size_t width{}; ///< Explicit Listing operand width in bytes; zero when unavailable.
    std::size_t operand_index{}; ///< Zero-based Listing operand position.
    bool indexed{}; ///< Other registers participate in the effective address.
    bool image_relative{}; ///< A register expression contains the referenced address minus the PE image base.
};

/// Finds the memory displacement that agrees with the projected target, ignoring immediates and scale factors.
/// @param assembly Decoded x86 instruction with bracketed memory expressions.
/// @param address Exact projected or independently verified base VA.
/// @param image_base Preferred PE image base, or zero if unavailable.
/// @return The unique matching memory operand, or no result when absent or ambiguous.
[[nodiscard]] inline std::optional<MemoryOperand> memory_operand(std::string_view assembly, std::uint64_t address,
                                                                std::uint64_t image_base) {
    assembly = assembly.substr(0U, assembly.find_first_of(";#"));
    std::optional<MemoryOperand> match;
    std::size_t operand_index{};
    std::size_t operand_start{};
    for (std::size_t cursor{}; cursor < assembly.size(); ++cursor) {
        if (assembly[cursor] == ',') {
            ++operand_index;
            operand_start = cursor + 1U;
        }
        if (assembly[cursor] != '[')
            continue;
        const auto end = assembly.find(']', cursor + 1U);
        if (end == std::string_view::npos)
            break;
        std::optional<MemoryOperand> absolute;
        std::optional<MemoryOperand> relative;
        bool register_term{};
        bool unscaled_register{};
        for (auto token = cursor + 1U; token < end;) {
            if (!std::isalnum(static_cast<unsigned char>(assembly[token])) && assembly[token] != '_') {
                ++token;
                continue;
            }
            auto next = token + 1U;
            while (next < end && (std::isalnum(static_cast<unsigned char>(assembly[next])) || assembly[next] == '_'))
                ++next;
            auto digits = assembly.substr(token, next - token);
            const auto left = assembly.find_last_not_of(" \t", token - 1U);
            const auto right = assembly.find_first_not_of(" \t", next);
            const bool scale = assembly[left] == '*' || (right < end && assembly[right] == '*');
            int radix{10};
            if (digits.starts_with("0x") || digits.starts_with("0X")) {
                radix = 16;
                digits.remove_prefix(2U);
            } else if (digits.ends_with('h') || digits.ends_with('H')) {
                radix = 16;
                digits.remove_suffix(1U);
            }
            std::uint64_t value{};
            const auto [tail, error] = std::from_chars(digits.data(), digits.data() + digits.size(), value, radix);
            if (error == std::errc{} && tail == digits.data() + digits.size()) {
                if (!scale && assembly[left] != '-') {
                    const MemoryOperand field{token, next - token, 0U, operand_index};
                    if (value == address) {
                        if (absolute)
                            return std::nullopt;
                        absolute = field;
                    } else if (image_base != 0U && address >= image_base && value == address - image_base) {
                        if (relative)
                            return std::nullopt;
                        relative = field;
                    }
                }
            } else {
                register_term = true;
                unscaled_register |= !scale;
            }
            token = next;
        }
        if (auto candidate = absolute ? absolute : (unscaled_register ? relative : std::nullopt)) {
            if (match)
                return std::nullopt;
            candidate->indexed = register_term;
            candidate->image_relative = !absolute;
            auto prefix = std::string{assembly.substr(operand_start, cursor - operand_start)};
            std::ranges::transform(prefix, prefix.begin(), [](unsigned char c) {
                return static_cast<char>(std::toupper(c));
            });
            constexpr std::array<std::pair<std::string_view, std::size_t>, 10U> widths{{
                {"ZMMWORD PTR", 64U}, {"YMMWORD PTR", 32U}, {"XMMWORD PTR", 16U}, {"OWORD PTR", 16U},
                {"TBYTE PTR", 10U}, {"FWORD PTR", 6U}, {"QWORD PTR", 8U}, {"DWORD PTR", 4U},
                {"WORD PTR", 2U}, {"BYTE PTR", 1U},
            }};
            for (const auto& [spelling, width] : widths)
                if (prefix.find(spelling) != std::string::npos) {
                    candidate->width = width;
                    break;
                }
            match = candidate;
        }
        cursor = end;
    }
    return match;
}

/// Identifies a captured control-flow edge that should resolve to a code definition or procedure label.
[[nodiscard]] inline bool is_function_reference(core::ReferenceKind kind) noexcept {
    switch (kind) {
    case core::ReferenceKind::conditional_jump:
    case core::ReferenceKind::unconditional_jump:
    case core::ReferenceKind::conditional_call:
    case core::ReferenceKind::unconditional_call:
    case core::ReferenceKind::computed_jump:
    case core::ReferenceKind::computed_call:
    case core::ReferenceKind::call_override_unconditional:
    case core::ReferenceKind::jump_override_unconditional:
    case core::ReferenceKind::callother_override_call:
    case core::ReferenceKind::callother_override_jump:
    case core::ReferenceKind::thunk:
    case core::ReferenceKind::conditional_computed_jump:
    case core::ReferenceKind::conditional_computed_call:
        return true;
    default:
        return false;
    }
}

/// Reads a little-endian DWORD without depending on the host's alignment or byte order.
[[nodiscard]] inline std::uint32_t read_little_endian_dword(std::span<const std::uint8_t> bytes) noexcept {
    return static_cast<std::uint32_t>(bytes[0]) | (static_cast<std::uint32_t>(bytes[1]) << 8U) |
           (static_cast<std::uint32_t>(bytes[2]) << 16U) | (static_cast<std::uint32_t>(bytes[3]) << 24U);
}

/// Describes the table base and preferred-image-base register proven by one x64 jump-table dispatch sequence.
struct SwitchTableBase final {
    core::Address address;
    std::string image_base_register;
};

/// Recognizes the bounded x64 load/add/indirect-jump sequence used for image-relative DWORD switch tables.
/// The caller remains responsible for cross-checking this candidate against projected references/destinations.
[[nodiscard]] inline std::optional<SwitchTableBase> resolve_switch_table_base(
    const Instruction& load, const Instruction& add, const Instruction& jump, std::uint64_t image_base) {
    if (image_base == 0U || load.bytes.size() < 6U)
        return std::nullopt;
    const auto canonical = [](std::string_view text) {
        std::string value;
        for (const unsigned char c : text.substr(0U, text.find_first_of(";#")))
            if (!std::isspace(c))
                value.push_back(static_cast<char>(std::toupper(c)));
        return value;
    };
    const auto transfer = canonical(jump.assembly);
    if (!transfer.starts_with("JMPR"))
        return std::nullopt;
    const auto result = transfer.substr(3U);
    const auto sum = canonical(add.assembly);
    const auto prefix = "ADD" + result + ',';
    if (!sum.starts_with(prefix) || sum.size() == prefix.size())
        return std::nullopt;
    const auto base_register = sum.substr(prefix.size());
    const auto assembly = canonical(load.assembly);
    const auto destination = result.size() == 3U && std::isalpha(static_cast<unsigned char>(result[1]))
        ? "E" + result.substr(1U) : result + 'D';
    if (!assembly.starts_with("MOV" + destination + ",DWORDPTR[") || !assembly.contains('*'))
        return std::nullopt;
    const auto memory = std::string_view{assembly}.substr(assembly.find('[') + 1U);
    if (!memory.starts_with(base_register + '+') && !memory.contains('+' + base_register + '+') &&
        !memory.ends_with('+' + base_register + ']'))
        return std::nullopt;
    const auto rva = read_little_endian_dword(std::span<const std::uint8_t>{load.bytes}.last(4U));
    if (rva > std::numeric_limits<std::uint64_t>::max() - image_base)
        return std::nullopt;
    const core::Address address{load.address.space, image_base + rva};
    const auto operand = memory_operand(load.assembly, address.offset, image_base);
    if (!operand || !operand->image_relative || operand->width != 4U)
        return std::nullopt;
    return SwitchTableBase{address, base_register};
}

/// Returns whether text is a bounded, lexically safe MSVC decorated linker identity.
[[nodiscard]] inline bool valid_msvc_link_name(std::string_view value) noexcept {
    return !value.empty() && value.size() <= 4096U && value.front() == '?' &&
           std::ranges::all_of(value, [](unsigned char character) {
               return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                      (character >= '0' && character <= '9') || character == '_' || character == '@' ||
                      character == '$' || character == '?';
           });
}

/// Creates the deterministic private procedure identity used by one MASM object for an unresolved code target.
[[nodiscard]] inline std::string local_function_link_name(const core::Address& address,
                                                            std::string_view database_name = {}) {
    std::string result{"?__recode_local_function_"};
    const auto append_identifier_fragment = [&result](std::string_view value) {
        for (const unsigned char character : value) {
            if ((character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                (character >= '0' && character <= '9') || character == '_')
                result.push_back(static_cast<char>(character));
            else if (!result.ends_with('_'))
                result.push_back('_');
            if (result.size() >= 120U)
                break;
        }
    };
    append_identifier_fragment(database_name);
    if (!database_name.empty())
        result.push_back('_');
    append_identifier_fragment(address.space.name());
    if (!result.ends_with('_'))
        result.push_back('_');
    result += std::format("{:x}", address.offset);
    result += "@@YAXXZ";
    return result;
}

/// Creates a deterministic private data label for a copied mapped range.
[[nodiscard]] inline std::string local_read_only_data_label(const core::Address& address) {
    std::string label{"L_rdata_"};
    for (const unsigned char character : address.space.name()) {
        if ((character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
            (character >= '0' && character <= '9') || character == '_')
            label.push_back(static_cast<char>(character));
        else if (!label.ends_with('_'))
            label.push_back('_');
    }
    label += '_' + std::format("{:x}", address.offset);
    return label;
}

/// Union of compatible memory reads that require one bounded private data copy.
struct MemoryReadRequirements final {
    std::size_t width{};
    bool indexed{};
    bool address_only{};

    void include(const MemoryReadRequirements& candidate) noexcept {
        width = std::max(width, candidate.width);
        indexed |= candidate.indexed;
        address_only |= candidate.address_only;
    }
};

/// Applies MASM service policy to one reference before runtime decides whether it can read/copy that address.
/// Writable, executable, unresolved, scalar, control-flow and ambiguous operand references are not data copies.
[[nodiscard]] inline std::optional<MemoryReadRequirements> classify_read_only_memory_read(
    const Instruction& instruction, const core::Reference& reference, const core::MemoryRegion& region,
    std::uint64_t image_base) {
    if (!reference.target || reference.external || is_function_reference(reference.kind) ||
        reference.kind == core::ReferenceKind::scalar || reference.kind == core::ReferenceKind::fallthrough ||
        reference.location_kind == core::ReferenceLocationKind::stack ||
        reference.location_kind == core::ReferenceLocationKind::register_location)
        return std::nullopt;
    const auto kind = core::effective_reference_kind(reference);
    if (kind == core::ReferenceKind::write || kind == core::ReferenceKind::write_indirect ||
        kind == core::ReferenceKind::read_write || kind == core::ReferenceKind::read_write_indirect)
        return std::nullopt;
    if (!region.initialized || !region.permissions.readable || region.permissions.writable)
        return std::nullopt;
    const auto operand = memory_operand(instruction.assembly, reference.target->offset, image_base);
    if (!operand || (reference.operand_index && *reference.operand_index < 4U &&
                     *reference.operand_index != operand->operand_index))
        return std::nullopt;
    const bool address_only = instruction.assembly.starts_with("LEA ");
    if (address_only || region.permissions.executable || reference.target->offset == image_base ||
        operand->width == 0U)
        return std::nullopt;
    return MemoryReadRequirements{operand->width, operand->indexed, address_only};
}

/// All bounded source facts needed to materialize one `.cpp` file's `.asm` companion.
struct Input final {
    std::string implementation_relative_path;
    /// Preferred VA base from the imported PE metadata; zero means unavailable.
    std::uint64_t preferred_image_base{};
    std::vector<Function> functions;
    std::vector<ReadOnlyData> read_only_data;
    std::size_t maximum_output_bytes{96U * 1024U * 1024U};
};

/// Captured address indexes passed from runtime so switch-table policy does not rebuild project-wide lookup state.
using InstructionLocationIndex =
    std::map<core::Address, std::vector<std::pair<std::size_t, std::size_t>>>;
using ReferenceAddressIndex = std::map<core::Address, std::vector<core::Reference>>;

/// One already-classified instruction reference whose project lookups are complete and ready for attachment.
/// Runtime resolves target identities and linker names; the service owns instruction fanout and local-stub policy.
struct InstructionReferenceBinding final {
    core::Address source_address; ///< Captured instruction address that owns this reference.
    ResolvedReference reference; ///< Linker-facing target and readable identity selected from bounded project facts.
    std::string unresolved_function_name; ///< Original Listing/reference spelling used for a local fallback link name.
    bool function_reference{}; ///< Whether a missing nonlocal target must receive a private RET stub.
    bool local_branch{}; ///< Whether every instruction at the source address branches to this target locally.
};

/// Bounded outcome counters for attaching references to captured instruction rows.
struct InstructionReferenceAttachment final {
    std::size_t attached_reference_count{}; ///< Number of instruction rows that received a reference.
    std::size_t local_function_stub_count{}; ///< Number of deduplicated local RET stubs appended to the input.
    std::size_t local_branch_count{}; ///< Number of bindings resolved to local instruction labels.
};

/// A proven x64 image-relative switch dispatch candidate selected from one bounded file capture.
struct SwitchTableDispatchCandidate final {
    std::size_t function_index{};
    core::Address load;
    core::Address table;
    std::set<core::Address> allowed;
};

/// Validated DWORD destinations and any selected-function instructions still needed for a dispatch table.
struct SwitchTableSlotResolution final {
    std::vector<core::Address> slots;
    std::vector<core::Address> missing_function_instructions;
};

/// Consecutive captured Listing rows that form a safe candidate case tail.
struct SwitchTableCaseTailCapture final {
    std::vector<Instruction> instructions;
    std::vector<core::Address> addresses;
    bool ends_in_return{};
};

/// Explicit per-file admission limits shared by runtime capture and the deterministic MASM renderer.
struct CaptureLimits final {
    std::size_t functions{9'000U};
    std::size_t instructions{25'000U};
    std::size_t instruction_bytes{2U * 1024U * 1024U};
    std::size_t references{8'192U};
    std::size_t types{16'384U};
    std::size_t read_only_data_bytes{16U * 1024U * 1024U};
    std::size_t read_only_data_range_bytes{64U * 1024U};
    std::size_t diagnostic_events{16U};
    std::size_t diagnostic_bytes{512U};
};

inline constexpr CaptureLimits capture_limits{};

/// Complete MASM text and compileability diagnostics for one source file.
struct Output final {
    std::string relative_path;
    std::string content;
    std::vector<std::string> diagnostics;
    std::size_t instruction_count{};
    bool compile_ready{};
};

/// Database-free deterministic renderer for MSVC MASM source companions.
class MaterializationService final {
public:
    /// Selects switch dispatch candidates from captured instructions and runtime-provided address indexes.
    /// The scan is proportional to the bounded file input and does not read project state.
    [[nodiscard]] std::vector<SwitchTableDispatchCandidate>
    detect_switch_table_dispatches(const Input& input, const InstructionLocationIndex& instruction_locations,
                                   const ReferenceAddressIndex& references_by_address) const {
        std::vector<SwitchTableDispatchCandidate> candidates;
        for (std::size_t function_index{}; function_index < input.functions.size(); ++function_index) {
            const auto& function = input.functions[function_index];
            const auto next_instruction = [&](const Instruction& current) -> const Instruction* {
                if (current.address.offset > std::numeric_limits<std::uint64_t>::max() - current.bytes.size())
                    return nullptr;
                const auto location = instruction_locations.find(
                    core::Address{current.address.space, current.address.offset + current.bytes.size()});
                if (location == instruction_locations.end())
                    return nullptr;
                const auto owner = std::ranges::find(location->second, function_index,
                                                     &std::pair<std::size_t, std::size_t>::first);
                return owner == location->second.end()
                           ? nullptr
                           : std::addressof(function.instructions[owner->second]);
            };
            std::set<std::string, std::less<>> image_base_registers;
            for (const auto& load : function.instructions) {
                if (input.preferred_image_base != 0U && load.assembly.starts_with("LEA ")) {
                    if (const auto anchor = memory_operand(load.assembly, input.preferred_image_base, 0U);
                        anchor && !anchor->indexed) {
                        const auto first = load.assembly.find_first_not_of(" \t", 4U);
                        const auto last = load.assembly.find_first_of(" \t,", first);
                        if (first < last)
                            image_base_registers.emplace(load.assembly.substr(first, last - first));
                    }
                }
                if (!load.assembly.starts_with("MOV ") || !load.assembly.contains('['))
                    continue;
                const auto* add = next_instruction(load);
                const auto* jump = add ? next_instruction(*add) : nullptr;
                if (!jump)
                    continue;
                const auto base = resolve_switch_table_base(load, *add, *jump, input.preferred_image_base);
                if (!base || !image_base_registers.contains(base->image_base_register))
                    continue;
                SwitchTableDispatchCandidate candidate{function_index, load.address, base->address, {}};
                if (const auto dispatch = references_by_address.find(jump->address);
                    dispatch != references_by_address.end())
                    for (const auto& edge : dispatch->second)
                        if (edge.target && (edge.kind == core::ReferenceKind::computed_jump ||
                                            edge.kind == core::ReferenceKind::conditional_computed_jump))
                            candidate.allowed.emplace(*edge.target);
                const auto load_references = references_by_address.find(load.address);
                const bool projected_table = load_references != references_by_address.end() &&
                    std::ranges::any_of(load_references->second, [&](const auto& edge) {
                        return edge.target == candidate.table && !is_function_reference(edge.kind);
                    });
                if (!candidate.allowed.empty() || projected_table)
                    candidates.push_back(std::move(candidate));
            }
        }
        return candidates;
    }

    /// Validates the RVA slots captured for one proven switch dispatch and identifies missing local case entries.
    /// Bytes and function snapshots are supplied by runtime; this policy performs no project or memory reads.
    [[nodiscard]] core::Result<std::optional<SwitchTableSlotResolution>> resolve_switch_table_slots(
        const Input& input, std::span<const core::FunctionSnapshot> functions,
        const SwitchTableDispatchCandidate& candidate, std::span<const std::uint8_t> bytes,
        const InstructionLocationIndex& instruction_locations) const {
        constexpr std::size_t maximum_switch_table_bytes{256U * sizeof(std::uint32_t)};
        if (candidate.function_index >= input.functions.size() || candidate.function_index >= functions.size() ||
            input.functions[candidate.function_index].entity_id !=
                functions[candidate.function_index].key.entity.value() ||
            bytes.size() > maximum_switch_table_bytes)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Switch-table resolution does not match a bounded selected MASM function"));

        const auto& function = functions[candidate.function_index];
        std::set<core::Address> seen;
        SwitchTableSlotResolution resolution;
        for (std::size_t offset{}; offset + sizeof(std::uint32_t) <= bytes.size();
             offset += sizeof(std::uint32_t)) {
            const auto rva = read_little_endian_dword(bytes.subspan(offset));
            if (rva == 0U || rva > std::numeric_limits<std::uint64_t>::max() - input.preferred_image_base)
                break;
            const core::Address target{candidate.table.space, input.preferred_image_base + rva};
            if (!candidate.allowed.empty() && !candidate.allowed.contains(target))
                break;
            // Without computed edges, accept only plausible nearby code addresses; runtime still requires exact
            // labels and ownership checks before it recovers omitted Listing instructions.
            if (candidate.allowed.empty() &&
                (target.offset < function.key.entry.offset ||
                 (target.offset > candidate.load.offset && target.offset - candidate.load.offset > 4096U)))
                break;
            seen.emplace(target);
            resolution.slots.push_back(target);
        }
        if (resolution.slots.empty() || (!candidate.allowed.empty() && seen != candidate.allowed))
            return std::optional<SwitchTableSlotResolution>{};

        for (const auto& target : seen) {
            const auto location = instruction_locations.find(target);
            if (location == instruction_locations.end() ||
                std::ranges::none_of(location->second, [&](const auto& item) {
                    return item.first == candidate.function_index;
                }))
                resolution.missing_function_instructions.push_back(target);
        }
        return std::optional<SwitchTableSlotResolution>{std::move(resolution)};
    }

    /// Retains only exact contiguous, straight-line Listing rows for a bounded imported switch case tail.
    /// Runtime queries the range; service policy decides which rows can be considered for recovery.
    [[nodiscard]] core::Result<SwitchTableCaseTailCapture> capture_switch_table_case_tail(
        std::span<const core::contracts::ListingQueryRecord> records, core::Address first) const {
        constexpr std::size_t maximum_record_count{256U};
        constexpr std::size_t maximum_instruction_bytes{15U};
        if (records.size() > maximum_record_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Switch-table case-tail Listing page exceeds its 256-row budget"));

        SwitchTableCaseTailCapture capture;
        capture.instructions.reserve(records.size());
        capture.addresses.reserve(records.size());
        auto cursor = first.offset;
        for (const auto& row : records) {
            const auto& decoded = row.instruction;
            if (decoded.key.address.space != first.space || decoded.key.address.offset != cursor ||
                decoded.length == 0U || decoded.length > maximum_instruction_bytes ||
                decoded.length != decoded.bytes.size() ||
                (decoded.flow.kind != core::FlowKind::none && decoded.flow.kind != core::FlowKind::return_op) ||
                decoded.assembly.empty())
                break;
            auto assembly = decoded.assembly;
            if (!decoded.mnemonic.empty() && !assembly.starts_with(decoded.mnemonic))
                assembly = decoded.mnemonic + ' ' + assembly;
            capture.addresses.push_back(decoded.key.address);
            capture.instructions.push_back(
                {decoded.key.address, decoded.bytes.values(), std::move(assembly), {}, {}});
            if (decoded.flow.kind == core::FlowKind::return_op || decoded.mnemonic == "RET") {
                capture.ends_in_return = true;
                break;
            }
            if (cursor > std::numeric_limits<std::uint64_t>::max() - decoded.length)
                break;
            cursor += decoded.length;
        }
        return capture;
    }

    /// Proves and coalesces relocations for one bounded private memory copy.
    /// Runtime supplies captured bytes and indexed reference rows; this method owns field recognition,
    /// clipping, conflicts, and overlap policy without reading project state.
    [[nodiscard]] core::Result<MemoryCopyRelocationPlan> plan_memory_copy_relocations(
        const ReadOnlyData& copy, core::Address capture_start, std::size_t halo_before,
        std::span<const std::uint8_t> captured_bytes, std::span<const core::Reference> references,
        std::span<const core::Address> switch_targets, std::uint64_t preferred_image_base,
        const InstructionLocationIndex& instruction_locations) const {
        constexpr std::size_t maximum_reference_count{8192U};
        constexpr std::size_t maximum_capture_bytes{capture_limits.read_only_data_bytes + 14U};
        if (copy.bytes.empty() || copy.bytes.size() > capture_limits.read_only_data_bytes ||
            references.size() > maximum_reference_count || captured_bytes.size() > maximum_capture_bytes ||
            halo_before > 7U || copy.source_address.space != capture_start.space ||
            capture_start.offset > copy.source_address.offset ||
            copy.source_address.offset - capture_start.offset != halo_before ||
            halo_before > captured_bytes.size() || copy.bytes.size() > captured_bytes.size() - halo_before ||
            !std::ranges::equal(copy.bytes, captured_bytes.subspan(halo_before, copy.bytes.size())))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "MASM relocation planning requires a bounded, byte-matched memory copy and reference page"));
        if ((!copy.switch_table && !switch_targets.empty()) ||
            (copy.switch_table && switch_targets.size() > copy.bytes.size() / sizeof(std::uint32_t)))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "MASM switch-table targets do not fit their captured DWORD storage"));

        std::map<std::size_t, MemoryRelocation> fields;
        if (copy.switch_table)
            for (std::size_t slot{}; slot < switch_targets.size(); ++slot) {
                const auto& target = switch_targets[slot];
                const auto kind = instruction_locations.contains(target) ? ReferenceKind::local_label
                                                                           : ReferenceKind::external;
                fields.emplace(slot * sizeof(std::uint32_t), MemoryRelocation{
                    slot * sizeof(std::uint32_t), sizeof(std::uint32_t), MemoryRelocationEncoding::image_relative,
                    {target, kind}});
            }

        MemoryCopyRelocationPlan plan;
        for (const auto& edge : references) {
            if (edge.source.space != capture_start.space || edge.source.offset < capture_start.offset ||
                edge.source.offset - capture_start.offset >= captured_bytes.size())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "MASM relocation reference falls outside its captured byte window"));
            if (!edge.target || edge.source_reference || edge.target->space != copy.source_address.space ||
                edge.kind == core::ReferenceKind::fallthrough || edge.kind == core::ReferenceKind::scalar ||
                edge.location_kind == core::ReferenceLocationKind::stack ||
                edge.location_kind == core::ReferenceLocationKind::register_location)
                continue;

            const auto source_offset = static_cast<std::size_t>(edge.source.offset - capture_start.offset);
            const auto field_bytes = captured_bytes.subspan(source_offset);
            const auto encoding = data_sections::match_reference_field_encoding(
                field_bytes, edge.target->offset, preferred_image_base, 8U);
            auto width = encoding ? encoding->width : std::uint8_t{};
            auto format = encoding && encoding->encoding == data_sections::RelocationEncoding::image_relative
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
            const auto copy_end = halo_before + copy.bytes.size();
            const auto end = std::min(source_offset + width, copy_end) - halo_before;
            ResolvedReference target{*edge.target, ReferenceKind::external};
            if (source_offset >= halo_before && end - start == width) {
                target.link_name = edge.target_entity ? edge.target_entity->value() : std::string{};
                plan.target_addresses.push_back(*edge.target);
                if (edge.target_entity)
                    plan.target_entity_ids.push_back(edge.target_entity->value());
                // Runtime resolves this evidence against the destination section before emission.
                if (format == MemoryRelocationEncoding::section_relative)
                    target.addend = static_cast<std::uint64_t>(*edge.offset);
            } else {
                target.kind = ReferenceKind::local_data;
            }
            const auto [selected, inserted] = fields.try_emplace(start, MemoryRelocation{
                start, end - start, format, std::move(target)});
            if (!inserted && (selected->second.target.target != *edge.target ||
                              selected->second.width != end - start || selected->second.encoding != format)) {
                selected->second.width = std::max(selected->second.width, end - start);
                selected->second.target = {*edge.target, ReferenceKind::local_data};
            }
        }

        plan.relocations.reserve(fields.size());
        for (auto& [offset, field] : fields) {
            if (!plan.relocations.empty()) {
                auto& previous = plan.relocations.back();
                if (offset < previous.offset + previous.width) {
                    previous.width = std::max(previous.offset + previous.width, offset + field.width) - previous.offset;
                    previous.target.kind = ReferenceKind::local_data;
                    previous.target.link_name.clear();
                    ++plan.overlapping_field_count;
                    continue;
                }
            }
            plan.relocations.push_back(std::move(field));
        }
        std::ranges::sort(plan.target_addresses);
        plan.target_addresses.erase(std::unique(plan.target_addresses.begin(), plan.target_addresses.end()),
                                    plan.target_addresses.end());
        std::ranges::sort(plan.target_entity_ids);
        plan.target_entity_ids.erase(std::unique(plan.target_entity_ids.begin(), plan.target_entity_ids.end()),
                                     plan.target_entity_ids.end());
        return plan;
    }

    /// Attaches the exact persisted ABI linker identities to the bounded function set for one file generation.
    /// This keeps name lookup and missing/ambiguous metadata policy out of the RPC adapter and never scans C++ text.
    [[nodiscard]] core::Result<void>
    apply_function_linkages(Input& input,
                            std::span<const core::SourceMaterializationFunctionLinkage> linkages) const {
        constexpr std::size_t maximum_function_count{9'000U};
        if (input.functions.size() > maximum_function_count || linkages.size() > maximum_function_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "MASM function linkage metadata exceeds the 9,000-record file budget"));

        std::unordered_map<std::string_view, const core::SourceMaterializationFunctionLinkage*> by_function;
        by_function.reserve(linkages.size());
        for (const auto& linkage : linkages) {
            if (linkage.function_id.empty() || linkage.function_id.size() > 512U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "MASM function linkage metadata contains an invalid function identity"));
            if (!by_function.emplace(linkage.function_id, std::addressof(linkage)).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "MASM function linkage metadata contains a duplicate function identity: " +
                        linkage.function_id));
        }

        std::unordered_set<std::string_view> seen_functions;
        seen_functions.reserve(input.functions.size());
        for (auto& function : input.functions) {
            if (function.entity_id.empty() || function.entity_id.size() > 512U ||
                !seen_functions.emplace(function.entity_id).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "MASM input contains an invalid or duplicate function identity"));
            const auto found = by_function.find(function.entity_id);
            if (found == by_function.end())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "The published source generation has no linker metadata for function " + function.entity_id +
                        "; regenerate its C++ source before MASM."));
            const auto& linkage = *found->second;
            if (linkage.link_name.empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "Unable to resolve the generated ABI linker identity for " + function.entity_id + ": " +
                        linkage.diagnostic));
            function.msvc_link_name = linkage.link_name;
        }
        return {};
    }

    /// Converts one runtime-captured Listing row into the corresponding bounded MASM input instruction.
    /// The query provider owns paging; conversion and source-address indexing stay with materialization policy.
    [[nodiscard]] core::Result<void> append_listing_instruction(
        Input& input, std::span<const core::FunctionSnapshot> selected_functions, std::size_t function_index,
        const core::contracts::ListingQueryRecord& record, InstructionLocationIndex& instruction_locations,
        std::vector<core::Address>& reference_addresses) const {
        if (function_index >= selected_functions.size() || function_index >= input.functions.size() ||
            input.functions[function_index].entity_id != selected_functions[function_index].key.entity.value())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "MASM Listing row no longer matches its selected function identity"));

        const auto& function = selected_functions[function_index];
        const auto& instruction = record.instruction;
        Instruction converted;
        converted.address = instruction.key.address;
        converted.bytes = instruction.bytes.values();
        converted.assembly = instruction.assembly;
        // Native providers can store the mnemonic separately and put only operands in assembly. GZF rows may
        // already include it; prefix only when the first token is different.
        if (!instruction.mnemonic.empty()) {
            const auto text = std::string_view{instruction.assembly};
            const auto first = text.substr(0U, text.find_first_of(" \t"));
            if (!std::ranges::equal(first, instruction.mnemonic, [](unsigned char left, unsigned char right) {
                    return std::toupper(left) == std::toupper(right);
                })) {
                converted.assembly = instruction.mnemonic;
                if (!text.empty())
                    converted.assembly += ' ' + instruction.assembly;
            }
        }
        if (instruction.flow.target && function.body.contains(*instruction.flow.target))
            converted.branch_target = instruction.flow.target;

        const auto converted_index = input.functions[function_index].instructions.size();
        instruction_locations[instruction.key.address].emplace_back(function_index, converted_index);
        reference_addresses.push_back(instruction.key.address);
        input.functions[function_index].instructions.push_back(std::move(converted));
        return {};
    }

    /// Attaches pre-resolved references to every captured instruction at its source address.
    /// This keeps source-to-instruction fanout, local branch labels, missing-function stubs, and post-capture
    /// instruction ordering in the materialization service while runtime retains indexed entity resolution.
    /// @param input Mutable bounded MASM input whose function and instruction indices match the runtime capture.
    /// @param instruction_locations Capture-built address index mapping each instruction to its owning function row.
    /// @param bindings Ordered project-resolved references; callers keep source order stable for deterministic output.
    /// @param sort_instruction_addresses Whether supplemental switch-case instructions require final address sorting.
    /// @return Attachment and local-stub counts, or a diagnostic for invalid capture indices or budget overflow.
    [[nodiscard]] core::Result<InstructionReferenceAttachment> attach_instruction_references(
        Input& input, const InstructionLocationIndex& instruction_locations,
        std::span<const InstructionReferenceBinding> bindings, bool sort_instruction_addresses) const {
        constexpr auto maximum_reference_bindings = capture_limits.references + capture_limits.instructions;
        if (input.functions.size() > capture_limits.functions || bindings.size() > maximum_reference_bindings)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "MASM instruction reference attachment exceeds the per-file capture budget"));

        InstructionReferenceAttachment result;
        std::map<core::Address, Function> local_function_stubs;
        for (const auto& binding : bindings) {
            auto reference = binding.reference;
            if (binding.local_branch) {
                reference.kind = ReferenceKind::local_label;
                ++result.local_branch_count;
            } else if (binding.function_reference && reference.link_name.empty()) {
                // A target outside this materialized file still needs a defined local symbol for object linking;
                // the stub stays private and makes no claim about the target's runtime behavior.
                const auto [stub, inserted] = local_function_stubs.try_emplace(reference.target);
                if (inserted) {
                    stub->second.entity_id = "masm.local.function." + reference.target.space.name() + ":" +
                                             std::format("{:x}", reference.target.offset);
                    stub->second.display_name = binding.unresolved_function_name;
                    stub->second.msvc_link_name = local_function_link_name(reference.target,
                                                                           binding.unresolved_function_name);
                    stub->second.public_definition = false;
                    stub->second.instructions.push_back(
                        {reference.target, {0xC3U}, "RET", std::nullopt, {}});
                }
                reference.link_name = stub->second.msvc_link_name;
            }

            const auto locations = instruction_locations.find(binding.source_address);
            if (locations == instruction_locations.end())
                continue;
            for (const auto& [function_index, instruction_index] : locations->second) {
                if (function_index >= input.functions.size() ||
                    instruction_index >= input.functions[function_index].instructions.size() ||
                    input.functions[function_index].instructions[instruction_index].address != binding.source_address)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict,
                        "MASM instruction reference index no longer matches its captured input"));
                input.functions[function_index].instructions[instruction_index].references.push_back(reference);
                ++result.attached_reference_count;
            }
        }

        result.local_function_stub_count = local_function_stubs.size();
        for (auto& [address, stub] : local_function_stubs) {
            static_cast<void>(address);
            input.functions.push_back(std::move(stub));
        }
        if (sort_instruction_addresses)
            for (auto& function : input.functions)
                std::ranges::sort(function.instructions, {}, &Instruction::address);
        return result;
    }

    /// Renders one bounded MASM implementation file without performing queries or file I/O.
    [[nodiscard]] core::Result<Output> materialize(const Input& input) const {
        if (input.implementation_relative_path.empty() ||
            std::filesystem::path{input.implementation_relative_path}.extension() != ".cpp" ||
            input.maximum_output_bytes == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                      "MASM input requires a .cpp path and a positive output budget"));
        Output output;
        auto relative_path = std::filesystem::path{input.implementation_relative_path};
        relative_path.replace_extension(".asm");
        output.relative_path = relative_path.generic_string();
        std::set<std::string, std::less<>> public_names;
        std::map<std::string, ReferenceKind, std::less<>> external_names;
        std::size_t read_only_data_bytes{};
        std::map<std::string, core::Address, std::less<>> read_only_data_addresses;
        std::map<core::Address, std::string> switch_table_labels;
        std::map<std::string, std::pair<std::string, std::uint64_t>, std::less<>> global_aliases;
        std::set<core::Address> exported_instruction_labels;
        for (const auto& blob : input.read_only_data) {
            if (!valid_assembler_identifier(blob.label) || blob.bytes.empty() || blob.alignment == 0U ||
                blob.alignment > 4096U || !std::has_single_bit(blob.alignment) ||
                blob.bytes.size() > maximum_read_only_data_bytes -
                                        std::min(maximum_read_only_data_bytes, read_only_data_bytes) ||
                !read_only_data_addresses.emplace(blob.label, blob.source_address).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "A MASM read-only data range has an invalid label, alignment, extent, or duplicate identity"));
            read_only_data_bytes += blob.bytes.size();
            if (blob.switch_table && !switch_table_labels.emplace(blob.source_address, blob.label).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Multiple captured MASM switch tables share one source address"));
            if (!blob.global_alias_link_name.empty()) {
                if (!valid_symbol(blob.global_alias_link_name) ||
                    !global_aliases.emplace(blob.label,
                                            std::pair{blob.global_alias_link_name, blob.global_alias_addend}).second)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "A MASM copied range has an invalid or duplicate generated-global alias identity"));
            }
            std::size_t previous_end{};
            for (const auto& relocation : blob.relocations) {
                if (relocation.width == 0U || relocation.offset < previous_end ||
                    relocation.offset > blob.bytes.size() || relocation.width > blob.bytes.size() - relocation.offset)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                              "A copied MASM address field overlaps or exceeds its range"));
                previous_end = relocation.offset + relocation.width;
                if (relocation.target.kind == ReferenceKind::local_label)
                    exported_instruction_labels.emplace(relocation.target.target);
            }
        }
        for (const auto& function : input.functions)
            for (const auto& instruction : function.instructions)
                for (const auto& reference : instruction.references)
                    if (reference.kind == ReferenceKind::local_data) {
                        const auto label = read_only_data_addresses.find(reference.link_name);
                        if (label == read_only_data_addresses.end() || label->second != reference.target)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::invalid_argument,
                                "A MASM local-data reference has no matching copied read-only data label"));
                    }
        const auto valid_definition_name = [](std::string_view name, bool public_definition) {
            return public_definition ? valid_symbol(name) : valid_assembler_identifier(name);
        };
        std::ostringstream code;
        code << ".code\n";
        // Render source-owned bodies first. Private fallback procedures are held until the actual instruction
        // operands have been rendered, so only a stub whose decorated name was inserted into emitted code remains.
        std::vector<const Function*> ordered_functions;
        ordered_functions.reserve(input.functions.size());
        for (const auto& function : input.functions)
            if (function.public_definition)
                ordered_functions.push_back(std::addressof(function));
        for (const auto& function : input.functions)
            if (!function.public_definition)
                ordered_functions.push_back(std::addressof(function));
        std::set<std::string, std::less<>> used_operand_symbols;
        auto remaining_instruction_labels = exported_instruction_labels;
        for (const auto* function_pointer : ordered_functions) {
            const auto& function = *function_pointer;
            if (!function.public_definition && !used_operand_symbols.contains(function.msvc_link_name))
                continue;
            if (!valid_definition_name(function.msvc_link_name, function.public_definition))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "A function definition has no valid MSVC decorated linker name: " + function.entity_id));
            const auto assembler_link_name = assembler_name(function.msvc_link_name);
            if (!public_names.emplace(assembler_link_name).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Multiple definitions resolve to the same MSVC decorated name: " + function.msvc_link_name));

            code << "ALIGN 16\n";
            if (function.public_definition)
                code << "PUBLIC " << assembler_link_name << '\n';
            code << assembler_link_name << " PROC";
            if (!function.public_definition)
                code << " PRIVATE";
            code << '\n';
            if (function.instructions.empty()) {
                // The initial fallback prioritizes object-file compileability. Empty capture still gets a valid,
                // intentionally non-equivalent body so one unavailable listing range cannot suppress the file.
                code << "RET\n";
                ++output.instruction_count;
            }
            std::vector<core::Address> instruction_addresses;
            instruction_addresses.reserve(function.instructions.size());
            for (const auto& instruction : function.instructions)
                instruction_addresses.push_back(instruction.address);
            std::ranges::sort(instruction_addresses);
            instruction_addresses.erase(std::unique(instruction_addresses.begin(), instruction_addresses.end()),
                                        instruction_addresses.end());
            for (const auto& instruction : function.instructions) {
                if (instruction.bytes.empty() || instruction.bytes.size() > 15U)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::unsupported,
                        "An instruction has an invalid x86 encoding length in " + function.entity_id));
                // A field emitted outside PROC needs file scope. Ordinary labels remain scoped so overlapping
                // Listing bodies do not each try to define the same file-scope identity.
                code << label_for(instruction.address)
                     << (remaining_instruction_labels.erase(instruction.address) != 0U ? "::\n" : ":\n");
                const bool local_branch_target = instruction.branch_target &&
                    std::ranges::binary_search(instruction_addresses, *instruction.branch_target);
                std::optional<Instruction> alias_adjusted_instruction;
                for (std::size_t reference_index{}; reference_index < instruction.references.size();
                     ++reference_index) {
                    const auto& reference = instruction.references[reference_index];
                    if (reference.kind == ReferenceKind::local_data) {
                        const auto alias = global_aliases.find(reference.link_name);
                        if (alias == global_aliases.end())
                            continue;
                        if (!alias_adjusted_instruction)
                            alias_adjusted_instruction = instruction;
                        auto& adjusted = alias_adjusted_instruction->references[reference_index];
                        adjusted.kind = ReferenceKind::global;
                        adjusted.link_name = alias->second.first;
                        if (alias->second.second > std::numeric_limits<std::uint64_t>::max() - adjusted.addend)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::invalid_argument,
                                "A generated-global MASM alias addend overflows the address width"));
                        adjusted.addend += alias->second.second;
                        continue;
                    }
                    // A verified switch table is emitted as local data in this companion. Keep its instruction
                    // references bound to that emitted definition even when Listing also names a C++ global
                    // that is absent from an assembly-only build.
                    if (reference.kind == ReferenceKind::local_label || reference.kind == ReferenceKind::function ||
                        reference.kind == ReferenceKind::import_pointer)
                        continue;
                    if (const auto table = switch_table_labels.find(reference.target);
                        table != switch_table_labels.end()) {
                        if (!alias_adjusted_instruction)
                            alias_adjusted_instruction = instruction;
                        auto& adjusted = alias_adjusted_instruction->references[reference_index];
                        adjusted.kind = ReferenceKind::local_data;
                        adjusted.link_name = table->second;
                        adjusted.addend = 0U;
                    }
                }
                const auto& rendered_instruction = alias_adjusted_instruction
                    ? *alias_adjusted_instruction : instruction;
                std::vector<std::string_view> operand_symbols;
                std::vector<std::uint64_t> relocated_reference_targets;
                const auto rendered = render_instruction(rendered_instruction, local_branch_target,
                                                          instruction_addresses, input.preferred_image_base,
                                                          operand_symbols, relocated_reference_targets);
                for (const auto symbol : operand_symbols)
                    used_operand_symbols.emplace(symbol);
                if (std::ranges::contains(operand_symbols, std::string_view{"__ImageBase"}))
                    external_names.try_emplace("__ImageBase", ReferenceKind::global);
                std::set<std::string, std::less<>> annotations;
                std::set<std::string, std::less<>> fallback_warnings;
                for (const auto& reference : rendered_instruction.references) {
                    if (reference.kind == ReferenceKind::global && reference.addend != 0U)
                        fallback_warnings.emplace(
                            "; Warning: Exact generated global not found; using the nearest generated global plus offset.");
                    else if (reference.kind == ReferenceKind::section_offset)
                        fallback_warnings.emplace(
                            "; Warning: No generated global was found; using the mapped section start plus offset.");
                    if (reference.kind == ReferenceKind::local_label || reference.display_name.empty() ||
                        reference.display_name.find('?') != std::string::npos ||
                        reference.display_name.starts_with("Symbols:"))
                        continue;
                    annotations.emplace(safe_comment(reference.display_name));
                }
                for (const auto& warning : fallback_warnings)
                    code << warning << '\n';
                for (const auto& annotation : annotations)
                    code << "; " << annotation << '\n';
                if (!rendered) {
                    // Listing records can retain instruction boundaries without decoded text. Keep the companion
                    // assemblable and make the loss explicit rather than falling back to instruction DB bytes.
                    code << "NOP\n";
                    output.diagnostics.push_back("Missing decoded instruction text at " +
                                                 address_text(instruction.address) + " in " + function.entity_id +
                                                 "; emitted NOP for compileability.");
                } else {
                    code << *rendered << '\n';
                }
                for (const auto& reference : rendered_instruction.references) {
                    if (reference.kind == ReferenceKind::local_data)
                        continue;
                    // ml64 records even an unused EXTERN in COFF. Analysis-only edges (e.g. a switch table
                    // described by an indexed image-relative displacement) do not create linker dependencies.
                    if (!valid_symbol(reference.link_name) &&
                        std::ranges::contains(relocated_reference_targets, reference.target.offset))
                        continue;
                    if (!valid_symbol(reference.link_name) ||
                        std::ranges::contains(operand_symbols, std::string_view{reference.link_name}))
                        add_external(reference, external_names, output.diagnostics);
                }
                code << '\n';
                ++output.instruction_count;
            }
            code << assembler_link_name << " ENDP\n\n";
        }

        std::ostringstream read_only_data;
        const bool has_emitted_read_only_data = std::ranges::any_of(input.read_only_data, [](const auto& blob) {
            return blob.global_alias_link_name.empty();
        });
        if (has_emitted_read_only_data) {
            read_only_data << "recode_masm_rdata SEGMENT ALIGN(16) READ ALIAS(\".rdata\") 'CONST'\n";
            for (const auto& blob : input.read_only_data) {
                if (!blob.global_alias_link_name.empty())
                    continue;
                read_only_data << "ALIGN " << blob.alignment << '\n';
                read_only_data << blob.label << (blob.switch_table ? " LABEL DWORD\n" : " LABEL BYTE\n");
                const auto bytes = std::span<const std::uint8_t>{blob.bytes};
                std::size_t cursor{};
                for (const auto& field : blob.relocations) {
                    write_bytes(read_only_data, bytes.subspan(cursor, field.offset - cursor));
                    const auto& target = field.target;
                    std::string expression;
                    auto relocation_addend = target.addend;
                    auto relocation_kind = target.kind;
                    if (target.kind == ReferenceKind::local_label &&
                        !remaining_instruction_labels.contains(target.target)) {
                        expression = label_for(target.target);
                    } else if (target.kind == ReferenceKind::local_data) {
                        if (const auto alias = global_aliases.find(target.link_name);
                            alias != global_aliases.end()) {
                            expression = assembler_name(alias->second.first);
                            relocation_kind = ReferenceKind::global;
                            auto global_reference = target;
                            global_reference.kind = ReferenceKind::global;
                            global_reference.link_name = alias->second.first;
                            if (alias->second.second > std::numeric_limits<std::uint64_t>::max() - relocation_addend)
                                return std::unexpected(core::Error::make(
                                    core::DiagnosticCode::invalid_argument,
                                    "A copied MASM relocation alias addend overflows the address width"));
                            relocation_addend += alias->second.second;
                            global_reference.addend = relocation_addend;
                            add_external(global_reference, external_names, output.diagnostics);
                        } else if (read_only_data_addresses.contains(target.link_name)) {
                            expression = target.link_name;
                        }
                    } else if (target.kind != ReferenceKind::local_data && target.kind != ReferenceKind::local_label &&
                               valid_symbol(target.link_name) &&
                               (field.width == 4U || field.width == 8U)) {
                        expression = assembler_name(target.link_name);
                        add_external(target, external_names, output.diagnostics);
                    }
                    const bool pointer = field.encoding == MemoryRelocationEncoding::pointer;
                    if (expression.empty() || field.width != (pointer ? 8U : 4U)) {
                        const core::Address source{blob.source_address.space, blob.source_address.offset + field.offset};
                        const auto diagnostic = "Unresolved copied address field at " + address_text(source) +
                                                "; original bytes retained because no symbolic relocation was proven.";
                        output.diagnostics.push_back(diagnostic);
                        read_only_data << "; " << diagnostic << '\n';
                        if (field.width > bytes.size() - cursor)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::invalid_argument,
                                "A copied MASM address field extends beyond its source bytes"));
                        write_bytes(read_only_data, bytes.subspan(cursor, field.width));
                    } else {
                        if (relocation_addend != 0U &&
                            (relocation_kind == ReferenceKind::global ||
                             relocation_kind == ReferenceKind::section_offset)) {
                            read_only_data << (relocation_kind == ReferenceKind::global
                                ? "; Warning: Exact generated global not found; using the nearest generated global plus offset.\n"
                                : "; Warning: No generated global was found; using the mapped section start plus offset.\n");
                        }
                        read_only_data << (pointer ? "DQ OFFSET " :
                                           field.encoding == MemoryRelocationEncoding::image_relative
                                               ? "DD IMAGEREL " : "DD SECTIONREL ") << expression;
                        if (relocation_addend != 0U)
                            read_only_data << " + 0" << hex(relocation_addend) << 'h';
                        read_only_data << '\n';
                    }
                    cursor = field.offset + field.width;
                }
                write_bytes(read_only_data, bytes.subspan(cursor));
            }
            read_only_data << "recode_masm_rdata ENDS\n";
        }

        std::ostringstream assembly;
        assembly << "; Generated companion for " << safe_comment(input.implementation_relative_path) << ".\n";
        assembly << "; Function bodies use decoded MASM instructions; generated C++ globals remain in their C++ files.\n";
        // MSVC decorated names are case-sensitive; MASM otherwise folds identifiers to uppercase.
        assembly << "OPTION CASEMAP:NONE\n";
        for (const auto& [name, kind] : external_names) {
            if (public_names.contains(name))
                continue;
            assembly << "EXTERN " << name
                     << (kind == ReferenceKind::function ? ":PROC\n"
                         : kind == ReferenceKind::import_pointer ? ":QWORD\n"
                                                                 : ":BYTE\n");
        }
        assembly << "\n\n\n; Generated MASM companion from decoded instruction text; runtime equivalence is not asserted.\n";
        assembly << code.str();
        if (has_emitted_read_only_data)
            assembly << read_only_data.str();
        assembly << "END\n";
        output.content = assembly.str();
        if (output.content.size() > input.maximum_output_bytes)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                      "MASM output exceeds its per-file byte budget"));
        // Diagnostics report references whose database facts did not provide a linker identity. Their listing
        // operands remain as decoded numeric values; callers can inspect these diagnostics without hiding bytes in
        // an instruction DB fallback.
        output.compile_ready = std::ranges::none_of(output.diagnostics, [](const std::string& diagnostic) {
            return diagnostic.find("has no valid linker name") != std::string::npos ||
                   diagnostic.starts_with("Unresolved copied address field");
        });
        return output;
    }

private:
    static constexpr std::size_t maximum_read_only_data_bytes{16U * 1024U * 1024U};

    [[nodiscard]] static std::string assembler_name(std::string_view link_name) {
        return data_sections::assembler_link_name(link_name);
    }

    [[nodiscard]] static std::string_view mnemonic(std::string_view assembly) noexcept {
        const auto begin = assembly.find_first_not_of(" \t");
        if (begin == std::string_view::npos)
            return {};
        const auto end = assembly.find_first_of(" \t", begin);
        return assembly.substr(begin, end == std::string_view::npos ? std::string_view::npos : end - begin);
    }

    [[nodiscard]] static bool is_conditional_branch(std::string_view value) noexcept {
        static constexpr std::array branches{
            std::string_view{"JA"}, std::string_view{"JAE"}, std::string_view{"JB"}, std::string_view{"JBE"},
            std::string_view{"JC"}, std::string_view{"JCXZ"}, std::string_view{"JE"}, std::string_view{"JG"},
            std::string_view{"JGE"}, std::string_view{"JL"}, std::string_view{"JLE"}, std::string_view{"JNA"},
            std::string_view{"JNAE"}, std::string_view{"JNB"}, std::string_view{"JNBE"}, std::string_view{"JNC"},
            std::string_view{"JNE"}, std::string_view{"JNG"}, std::string_view{"JNGE"}, std::string_view{"JNL"},
            std::string_view{"JNLE"}, std::string_view{"JNO"}, std::string_view{"JNP"}, std::string_view{"JNS"},
            std::string_view{"JNZ"}, std::string_view{"JO"}, std::string_view{"JP"}, std::string_view{"JPE"},
            std::string_view{"JPO"}, std::string_view{"JS"}, std::string_view{"JZ"}, std::string_view{"JECXZ"},
            std::string_view{"JRCXZ"}};
        return std::ranges::find(branches, value) != branches.end();
    }

    /// Renders a decoded instruction and reports only the identities inserted into its actual operands.
    /// @param instruction Listing instruction and semantic reference candidates.
    /// @param local_branch_target Whether the exact flow target is an instruction in this procedure.
    /// @param preferred_image_base Imported PE base used to match proven RVA displacements.
    /// @param operand_symbols Receives views into `instruction` for linker identities used by rendered operands.
    /// @param relocated_reference_targets Receives addresses whose original operand literals were replaced.
    /// @return Assembler source, or no value for unavailable Listing text.
    [[nodiscard]] static std::optional<std::string> render_instruction(
        const Instruction& instruction, bool local_branch_target,
        std::span<const core::Address> local_instruction_addresses, std::uint64_t preferred_image_base,
        std::vector<std::string_view>& operand_symbols,
        std::vector<std::uint64_t>& relocated_reference_targets) {
        const auto first = instruction.assembly.find_first_not_of(" \t\r\n");
        if (first == std::string::npos)
            return std::nullopt;
        auto result = instruction.assembly.substr(first);
        const auto comment = result.find_first_of(";#");
        if (comment != std::string::npos)
            result.resize(comment);
        while (!result.empty() && std::isspace(static_cast<unsigned char>(result.back())) != 0)
            result.pop_back();
        if (result.empty())
            return std::nullopt;

        auto operation = mnemonic(result);
        std::string normalized_mnemonic{operation};
        std::ranges::transform(normalized_mnemonic, normalized_mnemonic.begin(), [](unsigned char character) {
            return static_cast<char>(std::toupper(character));
        });
        if (const auto suffix = normalized_mnemonic.find('.'); suffix != std::string::npos) {
            const auto prefix = normalized_mnemonic.substr(suffix + 1U);
            if (prefix == "LOCK" || prefix == "REP" || prefix == "REPE" || prefix == "REPNE") {
                const auto base = normalized_mnemonic.substr(0U, suffix);
                const bool string_instruction = prefix != "LOCK" &&
                    (base == "MOVSB" || base == "MOVSW" || base == "MOVSD" || base == "MOVSQ" ||
                     base == "STOSB" || base == "STOSW" || base == "STOSD" || base == "STOSQ" ||
                     base == "LODSB" || base == "LODSW" || base == "LODSD" || base == "LODSQ" ||
                     base == "SCASB" || base == "SCASW" || base == "SCASD" || base == "SCASQ" ||
                     base == "CMPSB" || base == "CMPSW" || base == "CMPSD" || base == "CMPSQ" ||
                     base == "INSB" || base == "INSW" || base == "INSD" || base == "OUTSB" ||
                     base == "OUTSW" || base == "OUTSD");
                const auto normalized_line = prefix + " " + base;
                result.replace(0U, string_instruction ? result.size() : operation.size(), normalized_line);
                operation = mnemonic(result);
                normalized_mnemonic = std::string{operation};
            }
        }
        // Disassemblers commonly spell the one-byte breakpoint opcode as INT3; MASM accepts it as INT 3.
        // Keeping the alias conversion here preserves the real instruction instead of emitting raw bytes.
        if (normalized_mnemonic == "INT3")
            return "INT 3";
        if (local_branch_target && instruction.branch_target) {
            // A direct local call (including recursion) needs a label even if Listing has no named edge.
            // Replace only a concrete direct address token; an indirect call must keep its operand intact.
            if (normalized_mnemonic == "CALL" || normalized_mnemonic == "CALLQ") {
                const auto operand_offset = operation.size();
                if (result.find_first_of("[]", operand_offset) == std::string::npos &&
                    replace_address_literal(result, instruction.branch_target->offset,
                                            label_for(*instruction.branch_target)))
                    return "CALL" + result.substr(operand_offset);
            } else if (normalized_mnemonic == "JMP" || normalized_mnemonic == "JMPQ" ||
                       is_conditional_branch(normalized_mnemonic)) {
                return normalized_mnemonic + " " + label_for(*instruction.branch_target);
            }
        }

        if (normalized_mnemonic == "LEA" && preferred_image_base != 0U &&
            std::ranges::any_of(instruction.references, [preferred_image_base](const ResolvedReference& reference) {
                return reference.target.offset == preferred_image_base;
            }) && replace_address_literal(result, preferred_image_base, "__ImageBase")) {
            operand_symbols.emplace_back("__ImageBase");
            relocated_reference_targets.push_back(preferred_image_base);
        }

        // Listing text can encode an address-taken instruction inside this same procedure as an absolute VA.
        // Keeping that VA in a generated object points back into the original image, while MASM rejects LEA
        // with a bare absolute memory expression. Use the already-emitted local label so the address relocates
        // to the corresponding instruction in this object. The lookup is O(log N) in this function's bounded,
        // sorted instruction-address list.
        if (normalized_mnemonic == "LEA")
            if (const auto local_target = local_lea_instruction_target(instruction, result,
                                                                        local_instruction_addresses)) {
                static_cast<void>(replace_address_literal(result, local_target->offset, label_for(*local_target)));
                relocated_reference_targets.push_back(local_target->offset);
            }

        for (const auto& reference : instruction.references) {
            if (!valid_symbol(reference.link_name) || reference.kind == ReferenceKind::external)
                continue;
            auto expression = reference.kind == ReferenceKind::local_label ? label_for(reference.target)
                                                                          : assembler_name(reference.link_name);
            if (reference.addend != 0U) {
                const auto digits = hex(reference.addend);
                expression += digits.front() >= 'a' ? " + 0" : " + ";
                expression += digits + 'h';
            }
            if (const auto operand = memory_operand(result, reference.target.offset, preferred_image_base)) {
                if (reference.kind == ReferenceKind::section_offset && operand->indexed && !operand->image_relative)
                    continue; // A generic section edge does not prove the meaning of an absolute indexed term.
                // The projected VA and the displacement in this operand agree. Unlike a linear register tracker,
                // this evidence survives an unrelated conditional branch or a fragmented Listing body.
                if (operand->image_relative)
                    expression.insert(0U, "IMAGEREL ");
                result.replace(operand->literal_start, operand->literal_length, expression);
                if (reference.kind != ReferenceKind::local_data && reference.kind != ReferenceKind::local_label)
                    operand_symbols.emplace_back(reference.link_name);
                relocated_reference_targets.push_back(reference.target.offset);
            } else if (reference.kind != ReferenceKind::section_offset && reference.kind != ReferenceKind::local_data &&
                       result.find('[') == std::string::npos &&
                       replace_address_literal(result, reference.target.offset, expression)) {
                if (reference.kind != ReferenceKind::local_label)
                    operand_symbols.emplace_back(reference.link_name);
                relocated_reference_targets.push_back(reference.target.offset);
            }
        }

        // Ghidra listing uses C-style 0xNN literals. MASM requires H-suffix literals and a leading zero when
        // the first hexadecimal digit is A-F. Convert only complete numeric tokens, preserving other text.
        for (std::size_t cursor{}; (cursor = result.find("0x", cursor)) != std::string::npos;) {
            const auto begin = cursor + 2U;
            auto end = begin;
            while (end < result.size() && std::isxdigit(static_cast<unsigned char>(result[end])) != 0)
                ++end;
            if (end == begin) {
                cursor = begin;
                continue;
            }
            const bool token_end = end == result.size() ||
                !(std::isalnum(static_cast<unsigned char>(result[end])) != 0 || result[end] == '_');
            if (!token_end) {
                cursor = end;
                continue;
            }
            std::string literal = result.substr(begin, end - begin);
            std::ranges::transform(literal, literal.begin(), [](unsigned char character) {
                return static_cast<char>(std::toupper(character));
            });
            if (literal.front() >= 'A' && literal.front() <= 'F')
                literal.insert(literal.begin(), '0');
            literal.push_back('h');
            result.replace(cursor, end - cursor, literal);
            cursor += literal.size();
        }

        // Some listing providers already spell constants with MASM's H suffix. Make those literals legal too:
        // tokens such as f8h are parsed as identifiers unless prefixed with a zero. Restrict the rewrite to
        // complete hex-digit tokens so register, mnemonic, and decorated-symbol text is left untouched.
        for (std::size_t cursor{}; cursor < result.size();) {
            const auto is_hex_digit = [](unsigned char character) {
                return std::isxdigit(character) != 0;
            };
            const bool token_start = cursor == 0U ||
                !(std::isalnum(static_cast<unsigned char>(result[cursor - 1U])) != 0 ||
                  result[cursor - 1U] == '_' || result[cursor - 1U] == '?' || result[cursor - 1U] == '@');
            if (!token_start || ((result[cursor] < 'a' || result[cursor] > 'f') &&
                                 (result[cursor] < 'A' || result[cursor] > 'F'))) {
                ++cursor;
                continue;
            }
            auto digits_end = cursor;
            while (digits_end < result.size() &&
                   is_hex_digit(static_cast<unsigned char>(result[digits_end])))
                ++digits_end;
            if (digits_end == cursor || digits_end == result.size() ||
                (result[digits_end] != 'h' && result[digits_end] != 'H') ||
                (digits_end + 1U < result.size() &&
                 (std::isalnum(static_cast<unsigned char>(result[digits_end + 1U])) != 0 ||
                  result[digits_end + 1U] == '_'))) {
                cursor = std::max(cursor + 1U, digits_end);
                continue;
            }
            result.insert(cursor, 1U, '0');
            cursor = digits_end + 2U;
        }

        if (mnemonic(result).empty())
            return std::nullopt;
        return result;
    }

    /// Replaces an exact address token, leaving unrelated constants and register/memory syntax intact.
    /// @param text Decoded instruction text to update in place.
    /// @param address Target address supplied by the reference, not guessed from the instruction.
    /// @param symbol MASM spelling for that target.
    /// @return True only when a token was replaced and now refers to the symbol.
    static bool replace_address_literal(std::string& text, std::uint64_t address, std::string_view symbol) {
        const auto digits = hex(address);
        auto hex_value = digits;
        if (!hex_value.empty() && hex_value.front() >= 'a' && hex_value.front() <= 'f')
            hex_value.insert(hex_value.begin(), '0');
        const std::array spellings{std::string{"0x"} + digits, hex_value + "h"};
        bool replaced{};
        for (const auto& spelling : spellings) {
            std::size_t position{};
            while (position < text.size()) {
                const auto remaining = std::string_view{text}.substr(position);
                const auto match = std::ranges::search(remaining, spelling,
                    [](unsigned char left, unsigned char right) { return std::tolower(left) == right; });
                if (match.empty())
                    break;
                position += static_cast<std::size_t>(match.begin() - remaining.begin());
                const auto end = position + spelling.size();
                const bool left_boundary = position == 0U ||
                    !(std::isalnum(static_cast<unsigned char>(text[position - 1U])) != 0 || text[position - 1U] == '_');
                const bool right_boundary = end == text.size() ||
                    !(std::isalnum(static_cast<unsigned char>(text[end])) != 0 || text[end] == '_');
                if (left_boundary && right_boundary) {
                    text.replace(position, spelling.size(), symbol);
                    position += symbol.size();
                    replaced = true;
                } else {
                    position = end;
                }
            }
        }
        return replaced;
    }

    /// Finds a direct absolute LEA target when it names an instruction in the current procedure.
    [[nodiscard]] static std::optional<core::Address> local_lea_instruction_target(
        const Instruction& instruction, std::string_view assembly,
        std::span<const core::Address> local_instruction_addresses) {
        const auto open = assembly.find('[');
        if (open == std::string_view::npos)
            return std::nullopt;
        const auto close = assembly.find(']', open + 1U);
        if (close == std::string_view::npos)
            return std::nullopt;
        auto token = assembly.substr(open + 1U, close - open - 1U);
        const auto first = token.find_first_not_of(" \t");
        if (first == std::string_view::npos)
            return std::nullopt;
        token.remove_prefix(first);
        const auto last = token.find_last_not_of(" \t");
        token = token.substr(0U, last + 1U);

        int radix{10};
        if (token.starts_with("0x") || token.starts_with("0X")) {
            token.remove_prefix(2U);
            radix = 16;
        } else if (token.ends_with('h') || token.ends_with('H')) {
            token.remove_suffix(1U);
            radix = 16;
        } else {
            // Unqualified values in decoded assembly are not unambiguously addresses.
            return std::nullopt;
        }
        if (token.empty())
            return std::nullopt;
        std::uint64_t offset{};
        const auto [end, error] = std::from_chars(token.data(), token.data() + token.size(), offset, radix);
        if (error != std::errc{} || end != token.data() + token.size())
            return std::nullopt;

        const core::Address target{instruction.address.space, offset};
        return std::ranges::binary_search(local_instruction_addresses, target)
                   ? std::optional<core::Address>{target}
                   : std::nullopt;
    }

    [[nodiscard]] static bool valid_symbol(std::string_view name) noexcept {
        if (name.empty() || name.size() > 4096U)
            return false;
        return std::ranges::all_of(name, [](unsigned char character) {
            return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                   (character >= '0' && character <= '9') || character == '_' || character == '@' ||
                   character == '?' || character == '$';
        });
    }

    [[nodiscard]] static bool valid_assembler_identifier(std::string_view name) noexcept {
        if (name.empty() || name.size() > 4096U)
            return false;
        const auto first = static_cast<unsigned char>(name.front());
        const bool valid_first = (first >= 'a' && first <= 'z') || (first >= 'A' && first <= 'Z') ||
                                 first == '_' || first == '@' || first == '?' || first == '$';
        if (!valid_first)
            return false;
        return std::ranges::all_of(name.substr(1U), [](unsigned char character) {
            return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                   (character >= '0' && character <= '9') || character == '_' || character == '@' ||
                   character == '?' || character == '$';
        });
    }

    [[nodiscard]] static std::string safe_comment(std::string_view value) {
        std::string result;
        result.reserve(std::min<std::size_t>(value.size(), 220U));
        for (const unsigned char character : value) {
            if (result.size() >= 220U)
                break;
            if (character == '\r' || character == '\n' || character == '\0' || character < 0x20U)
                result.push_back(' ');
            else
                result.push_back(static_cast<char>(character));
        }
        return result;
    }

    [[nodiscard]] static std::string hex(std::uint64_t value) {
        std::array<char, 16U> buffer{};
        const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 16);
        return error == std::errc{} ? std::string{buffer.data(), end} : std::string{"0"};
    }

    [[nodiscard]] static std::string address_text(const core::Address& address) {
        return address.space.name() + ":0x" + hex(address.offset);
    }

    [[nodiscard]] static std::string label_for(const core::Address& address) {
        std::string space;
        for (const unsigned char character : address.space.name())
            space.push_back(((character >= 'a' && character <= 'z') ||
                             (character >= 'A' && character <= 'Z') ||
                             (character >= '0' && character <= '9') || character == '_')
                                ? static_cast<char>(character)
                                : '_');
        if (space.empty())
            space = "unknown";
        return "L_" + space + "_" + hex(address.offset);
    }

    static void write_bytes(std::ostringstream& output, std::span<const std::uint8_t> bytes) {
        constexpr std::size_t bytes_per_line{16U};
        for (std::size_t offset{}; offset < bytes.size(); offset += bytes_per_line) {
            const auto count = std::min(bytes_per_line, bytes.size() - offset);
            output << "DB ";
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    output << ',';
                const auto byte = bytes[offset + index];
                // MASM reads an A-F leading character as an identifier, not a hexadecimal literal; its H-suffixed
                // numeric form therefore needs a zero prefix for both single-digit and A-F-leading bytes.
                if (byte < 0x10U || byte >= 0xA0U)
                    output << '0';
                output << std::uppercase << std::hex << static_cast<unsigned>(byte) << 'h' << std::dec;
            }
            output << '\n';
        }
    }

    static void add_external(const ResolvedReference& reference,
                             std::map<std::string, ReferenceKind, std::less<>>& external_names,
                             std::vector<std::string>& diagnostics) {
        if (reference.kind == ReferenceKind::local_label)
            return;
        if (!valid_symbol(reference.link_name)) {
            diagnostics.push_back("Reference at " + address_text(reference.target) +
                                  " has no valid linker name; its decoded listing operand remains numeric.");
            return;
        }
        const auto assembler_link_name = assembler_name(reference.link_name);
        const auto existing = external_names.find(assembler_link_name);
        if (existing != external_names.end() && existing->second != reference.kind) {
            if (existing->second == ReferenceKind::import_pointer || reference.kind == ReferenceKind::import_pointer) {
                diagnostics.push_back("Reference " + reference.link_name +
                                      " is used as an import address and another symbol kind; emitted as QWORD data.");
                existing->second = ReferenceKind::import_pointer;
                return;
            }
            diagnostics.push_back("Reference " + reference.link_name +
                                  " is used as both code and data; emitted as a generic external data symbol.");
            existing->second = ReferenceKind::external;
            return;
        }
        external_names.try_emplace(assembler_link_name, reference.kind);
    }
};

} // namespace recode::source_materialization::masm
