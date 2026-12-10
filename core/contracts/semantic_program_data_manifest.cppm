// Module purpose: This module defines digest-only executable-image evidence and its compact fixed-row representation.
// Public reads materialize the existing owning fact values while rows and interned text can use bounded pages.
export module recode.core.contracts.semantic_program_data_manifest;

import std;
import recode.core.address;
import recode.core.contracts.global_dfg;
import recode.core.contracts.semantic_program_data_record_table;

export namespace recode::core::contracts {

/// States which source coordinates a durable anchor depends on and whether they survive process relocation.
enum class SemanticIdentityStability : std::uint8_t {
    /// The anchor uses typed graph facts and module- or function-relative coordinates.
    canonical,
    /// Required source facts were missing, so a graph-local allocation ID participates in the anchor.
    local_fallback,
    /// An absolute image address participates because no provider mapping can relocate it safely.
    absolute_fallback,
};

/// Retains one digest-only mapped byte range and its relocation-normalized identity coordinates.
struct SemanticMachineDataRegionIdentity final {
    /// Current address-space-qualified start used to connect the digest to runtime Global DFG reads.
    recode::core::Address absolute_start;
    /// Stable module instance when the entire region lies within one source image mapping.
    std::optional<std::string> module_identity;
    /// Start RVA when module_identity is present; absent for explicit absolute-address fallback ranges.
    std::optional<std::uint64_t> module_relative_start;
    /// Number of exact bytes represented by both content digests.
    std::uint64_t size_bytes{};
    /// Digest of exact loader-visible bytes, including any relocation placeholder bytes.
    std::string content_id;
    /// Digest with relocation slots masked; relocation records carry their separate loader semantics.
    std::string relocation_normalized_content_id;
    /// Whether the image mapping marked these bytes read-only; this does not guarantee runtime immutability.
    bool read_only{};
    /// Whether the image mapping marked these bytes executable.
    bool executable{};
    /// Optional target byte order supplied for this region.
    std::optional<bool> memory_big_endian;
    /// Whether durable identity can use a module RVA or requires this generation's absolute address.
    SemanticIdentityStability stability{SemanticIdentityStability::absolute_fallback};

    /// Compares source coordinates, exact and normalized digests, and all mapped-region metadata.
    friend bool operator==(const SemanticMachineDataRegionIdentity&,
                           const SemanticMachineDataRegionIdentity&) = default;
};

/// Preserves one loader relocation with mapped coordinates where the source image manifest permits them.
struct SemanticMachineDataRelocationIdentity final {
    /// Current absolute address of the relocation's first byte.
    recode::core::Address absolute_place;
    /// Stable place module when the complete relocated span is mapped inside one source module.
    std::optional<std::string> place_module_identity;
    /// Place RVA when place_module_identity is present; otherwise the exact absolute place remains authoritative.
    std::optional<std::uint64_t> place_module_relative;
    /// Width of the encoded relocation expression in bytes.
    std::uint8_t width_bytes{};
    /// Current absolute target when the loader resolved one; absent for unresolved relocation expressions.
    std::optional<recode::core::Address> absolute_target;
    /// Stable target module when the resolved target address is inside a source image mapping.
    std::optional<std::string> target_module_identity;
    /// Target RVA when target_module_identity is present; absent for unmapped or unresolved targets.
    std::optional<std::uint64_t> target_module_relative;
    /// Signed loader addend applied after the relocation expression.
    std::int64_t addend{};
    /// Formula class required to interpret the relocation without guessing from stored placeholder bytes.
    GlobalDfgRelocationKind kind{GlobalDfgRelocationKind::unknown};

    /// Compares exact relocation facts and both stable and current-generation coordinates.
    friend bool operator==(const SemanticMachineDataRelocationIdentity&,
                           const SemanticMachineDataRelocationIdentity&) = default;
};

/// Summarizes byte coverage and the digest available for one mapped source module.
struct SemanticModuleDataIdentity final {
    /// Stable module instance key shared with SemanticProgramSourceManifest.
    std::string module_identity;
    /// Expected half-open source image extent supplied by the image provider.
    std::uint64_t image_size{};
    /// Number of non-overlapping known bytes mapped into this module.
    std::uint64_t covered_byte_count{};
    /// Number of Global DFG regions fully mapped to this module.
    std::uint64_t region_count{};
    /// Number of relocation records whose complete place range maps to this module.
    std::uint64_t relocation_count{};
    /// True only when mapped regions exactly cover every byte in [0, image_size) without gaps.
    bool complete_image_coverage{};
    /// Relocation-normalized module digest, present only for complete coverage and stable relocation semantics.
    std::optional<std::string> relocation_normalized_content_id;
    /// False when an unresolved formula or unmapped relocation target prevents rebasing this identity safely.
    bool identity_is_module_relative{true};

    /// Compares complete coverage and derived module identity facts.
    friend bool operator==(const SemanticModuleDataIdentity&, const SemanticModuleDataIdentity&) = default;
};

/// Compact address coordinates shared by image-range and relocation rows.
struct SemanticProgramDataAddressRow final {
    SemanticProgramDataTextSpan address_space;
    std::uint64_t offset{};
    friend bool operator==(const SemanticProgramDataAddressRow&, const SemanticProgramDataAddressRow&) = default;
};

/// Fixed row for one image-region digest; strings are referenced through a flat pageable arena.
struct SemanticMachineDataRegionIdentityRow final {
    SemanticProgramDataAddressRow absolute_start;
    SemanticProgramDataTextSpan module_identity;
    SemanticProgramDataTextSpan content_id;
    SemanticProgramDataTextSpan relocation_normalized_content_id;
    std::uint64_t module_relative_start{};
    std::uint64_t size_bytes{};
    std::uint8_t flags{};
    std::uint8_t stability{};
    std::uint16_t reserved{};
    friend bool operator==(const SemanticMachineDataRegionIdentityRow&,
                           const SemanticMachineDataRegionIdentityRow&) = default;
};

/// Fixed row for a relocation equation and its absolute and module-relative endpoints.
struct SemanticMachineDataRelocationIdentityRow final {
    SemanticProgramDataAddressRow absolute_place;
    SemanticProgramDataAddressRow absolute_target;
    SemanticProgramDataTextSpan place_module_identity;
    SemanticProgramDataTextSpan target_module_identity;
    std::uint64_t place_module_relative{};
    std::uint64_t target_module_relative{};
    std::int64_t addend{};
    std::uint8_t width_bytes{};
    std::uint8_t kind{};
    std::uint16_t flags{};
    friend bool operator==(const SemanticMachineDataRelocationIdentityRow&,
                           const SemanticMachineDataRelocationIdentityRow&) = default;
};

/// Fixed row for module coverage and normalized digest identity.
struct SemanticModuleDataIdentityRow final {
    SemanticProgramDataTextSpan module_identity;
    SemanticProgramDataTextSpan relocation_normalized_content_id;
    std::uint64_t image_size{};
    std::uint64_t covered_byte_count{};
    std::uint64_t region_count{};
    std::uint64_t relocation_count{};
    std::uint8_t flags{};
    std::array<std::uint8_t, 7U> reserved{};
    friend bool operator==(const SemanticModuleDataIdentityRow&, const SemanticModuleDataIdentityRow&) = default;
};

static_assert(std::is_trivially_copyable_v<SemanticMachineDataRegionIdentityRow>);
static_assert(std::is_trivially_copyable_v<SemanticMachineDataRelocationIdentityRow>);
static_assert(std::is_trivially_copyable_v<SemanticModuleDataIdentityRow>);

/// Encodes and reconstructs one machine-data region using interned address-space/module names.
struct SemanticMachineDataRegionIdentityCodec final {
    using storage_row_type = SemanticMachineDataRegionIdentityRow;
    static constexpr std::uint8_t module_rva_present{1U << 0U};
    static constexpr std::uint8_t has_memory_endian{1U << 1U};
    static constexpr std::uint8_t memory_is_big_endian{1U << 2U};
    static constexpr std::uint8_t is_read_only{1U << 3U};
    static constexpr std::uint8_t is_executable{1U << 4U};

    [[nodiscard]] static storage_row_type encode(const SemanticMachineDataRegionIdentity& value,
                                                  SemanticProgramDataStringArena& strings) {
        storage_row_type row;
        row.absolute_start = {strings.store(value.absolute_start.space.name(), true), value.absolute_start.offset};
        if (value.module_identity)
            row.module_identity = strings.store(*value.module_identity, true);
        row.content_id = strings.store(value.content_id);
        row.relocation_normalized_content_id = strings.store(value.relocation_normalized_content_id);
        if (value.module_relative_start) {
            row.flags |= module_rva_present;
            row.module_relative_start = *value.module_relative_start;
        }
        if (value.memory_big_endian) {
            row.flags |= has_memory_endian;
            if (*value.memory_big_endian)
                row.flags |= memory_is_big_endian;
        }
        if (value.read_only)
            row.flags |= is_read_only;
        if (value.executable)
            row.flags |= is_executable;
        row.size_bytes = value.size_bytes;
        row.stability = static_cast<std::uint8_t>(value.stability);
        return row;
    }

    [[nodiscard]] static SemanticMachineDataRegionIdentity decode(const storage_row_type& row,
                                                                   const SemanticProgramDataStringArena& strings) {
        SemanticMachineDataRegionIdentity value;
        value.absolute_start = {recode::core::AddressSpaceId{strings.read(row.absolute_start.address_space)},
                                row.absolute_start.offset};
        if (row.module_identity.present != 0U)
            value.module_identity = strings.read(row.module_identity);
        if ((row.flags & module_rva_present) != 0U)
            value.module_relative_start = row.module_relative_start;
        value.size_bytes = row.size_bytes;
        value.content_id = strings.read(row.content_id);
        value.relocation_normalized_content_id = strings.read(row.relocation_normalized_content_id);
        value.read_only = (row.flags & is_read_only) != 0U;
        value.executable = (row.flags & is_executable) != 0U;
        if ((row.flags & has_memory_endian) != 0U)
            value.memory_big_endian = (row.flags & memory_is_big_endian) != 0U;
        if (row.stability > static_cast<std::uint8_t>(SemanticIdentityStability::absolute_fallback))
            throw std::logic_error{"Program data-manifest region has an invalid identity-stability value"};
        value.stability = static_cast<SemanticIdentityStability>(row.stability);
        return value;
    }

    /// Drops variable-sized source strings after `assign()` copies their bytes into the canonical arena.
    static void release_source_payload(SemanticMachineDataRegionIdentity& value) noexcept {
        std::optional<std::string>{}.swap(value.module_identity);
        std::string{}.swap(value.content_id);
        std::string{}.swap(value.relocation_normalized_content_id);
    }
};

/// Encodes and reconstructs one loader relocation without losing unresolved-target state.
struct SemanticMachineDataRelocationIdentityCodec final {
    using storage_row_type = SemanticMachineDataRelocationIdentityRow;
    static constexpr std::uint16_t has_place_module{1U << 0U};
    static constexpr std::uint16_t has_place_rva{1U << 1U};
    static constexpr std::uint16_t has_absolute_target{1U << 2U};
    static constexpr std::uint16_t has_target_module{1U << 3U};
    static constexpr std::uint16_t has_target_rva{1U << 4U};

    [[nodiscard]] static storage_row_type encode(const SemanticMachineDataRelocationIdentity& value,
                                                  SemanticProgramDataStringArena& strings) {
        storage_row_type row;
        row.absolute_place = {strings.store(value.absolute_place.space.name(), true), value.absolute_place.offset};
        if (value.absolute_target)
            row.absolute_target = {strings.store(value.absolute_target->space.name(), true),
                                   value.absolute_target->offset};
        if (value.place_module_identity) {
            row.place_module_identity = strings.store(*value.place_module_identity, true);
            row.flags |= has_place_module;
        }
        if (value.place_module_relative) {
            row.place_module_relative = *value.place_module_relative;
            row.flags |= has_place_rva;
        }
        if (value.absolute_target)
            row.flags |= has_absolute_target;
        if (value.target_module_identity) {
            row.target_module_identity = strings.store(*value.target_module_identity, true);
            row.flags |= has_target_module;
        }
        if (value.target_module_relative) {
            row.target_module_relative = *value.target_module_relative;
            row.flags |= has_target_rva;
        }
        row.width_bytes = value.width_bytes;
        row.addend = value.addend;
        row.kind = static_cast<std::uint8_t>(value.kind);
        return row;
    }

    [[nodiscard]] static SemanticMachineDataRelocationIdentity decode(
        const storage_row_type& row, const SemanticProgramDataStringArena& strings) {
        SemanticMachineDataRelocationIdentity value;
        value.absolute_place = {recode::core::AddressSpaceId{strings.read(row.absolute_place.address_space)},
                               row.absolute_place.offset};
        if ((row.flags & has_place_module) != 0U)
            value.place_module_identity = strings.read(row.place_module_identity);
        if ((row.flags & has_place_rva) != 0U)
            value.place_module_relative = row.place_module_relative;
        value.width_bytes = row.width_bytes;
        if ((row.flags & has_absolute_target) != 0U)
            value.absolute_target = recode::core::Address{
                recode::core::AddressSpaceId{strings.read(row.absolute_target.address_space)},
                row.absolute_target.offset};
        if ((row.flags & has_target_module) != 0U)
            value.target_module_identity = strings.read(row.target_module_identity);
        if ((row.flags & has_target_rva) != 0U)
            value.target_module_relative = row.target_module_relative;
        value.addend = row.addend;
        if (row.kind > static_cast<std::uint8_t>(GlobalDfgRelocationKind::unknown))
            throw std::logic_error{"Program data-manifest relocation has an invalid formula kind"};
        value.kind = static_cast<GlobalDfgRelocationKind>(row.kind);
        return value;
    }

    /// Drops variable-sized source labels after `assign()` copies their bytes into the canonical arena.
    static void release_source_payload(SemanticMachineDataRelocationIdentity& value) noexcept {
        std::optional<std::string>{}.swap(value.place_module_identity);
        std::optional<std::string>{}.swap(value.target_module_identity);
    }
};

/// Encodes and reconstructs module coverage evidence.
struct SemanticModuleDataIdentityCodec final {
    using storage_row_type = SemanticModuleDataIdentityRow;
    static constexpr std::uint8_t complete_coverage{1U << 0U};
    static constexpr std::uint8_t has_normalized_digest{1U << 1U};
    static constexpr std::uint8_t module_relative_identity{1U << 2U};

    [[nodiscard]] static storage_row_type encode(const SemanticModuleDataIdentity& value,
                                                  SemanticProgramDataStringArena& strings) {
        storage_row_type row;
        row.module_identity = strings.store(value.module_identity, true);
        if (value.relocation_normalized_content_id) {
            row.relocation_normalized_content_id = strings.store(*value.relocation_normalized_content_id);
            row.flags |= has_normalized_digest;
        }
        if (value.complete_image_coverage)
            row.flags |= complete_coverage;
        if (value.identity_is_module_relative)
            row.flags |= module_relative_identity;
        row.image_size = value.image_size;
        row.covered_byte_count = value.covered_byte_count;
        row.region_count = value.region_count;
        row.relocation_count = value.relocation_count;
        return row;
    }

    [[nodiscard]] static SemanticModuleDataIdentity decode(const storage_row_type& row,
                                                            const SemanticProgramDataStringArena& strings) {
        SemanticModuleDataIdentity value;
        value.module_identity = strings.read(row.module_identity);
        if ((row.flags & has_normalized_digest) != 0U)
            value.relocation_normalized_content_id = strings.read(row.relocation_normalized_content_id);
        value.image_size = row.image_size;
        value.covered_byte_count = row.covered_byte_count;
        value.region_count = row.region_count;
        value.relocation_count = row.relocation_count;
        value.complete_image_coverage = (row.flags & complete_coverage) != 0U;
        value.identity_is_module_relative = (row.flags & module_relative_identity) != 0U;
        return value;
    }

    /// Drops variable-sized source strings after `assign()` copies their bytes into the canonical arena.
    static void release_source_payload(SemanticModuleDataIdentity& value) noexcept {
        std::string{}.swap(value.module_identity);
        std::optional<std::string>{}.swap(value.relocation_normalized_content_id);
    }
};

/// Aggregates exact and relocation-normalized Global DFG machine data without retaining source bytes.
export class SemanticProgramDataManifest final {
public:
    using RegionTable = SemanticProgramDataRecordTable<SemanticMachineDataRegionIdentity,
                                                         SemanticMachineDataRegionIdentityCodec>;
    using RelocationTable = SemanticProgramDataRecordTable<SemanticMachineDataRelocationIdentity,
                                                            SemanticMachineDataRelocationIdentityCodec>;
    using ModuleTable = SemanticProgramDataRecordTable<SemanticModuleDataIdentity,
                                                        SemanticModuleDataIdentityCodec>;
    using RegionRow = SemanticMachineDataRegionIdentityRow;
    using RelocationRow = SemanticMachineDataRelocationIdentityRow;
    using ModuleRow = SemanticModuleDataIdentityRow;

    /// Digest inventory contract version; zero is absent, one is schema v22, two is legacy v23, and three requires
    /// explicit exhaustive module-mapping evidence before publishing a derived image-set identity.
    std::uint32_t manifest_version{};
    /// Global DFG image revision captured by the function inventory used for this semantic build.
    std::uint64_t snapshot_version{};
    /// Exact Global DFG inventory digest, retained as provider provenance rather than a portable model identity.
    std::string global_dfg_content_id;
    /// Content identity of all known source-data rows, including exact loaded bytes and explicit address fallbacks.
    std::string content_id;
    /// Rebase-comparable identity of known bytes and relocation facts under available source-module mappings.
    /// This is not authoritative for ASLR identity unless `relocation_inventory_complete` is true.
    std::string relocation_normalized_content_id;
    /// Whole image-set digest, present only when architecture, complete module bytes, and all relocations are stable.
    std::optional<std::string> derived_image_set_content_id;
    /// Sum of exact known bytes across all mapped regions; gaps are never counted as zero-filled data.
    std::uint64_t mapped_byte_count{};
    /// Whether the source provider supplied every relocation that can affect these bytes.
    /// False keeps module-relative and image-set identities unresolved even if byte coverage is complete.
    bool relocation_inventory_complete{true};
    /// Canonically ordered digest-only byte ranges across mapped modules and absolute fallbacks.
    RegionTable regions;
    /// Canonically ordered relocation facts with both module-relative and current absolute coordinates.
    RelocationTable relocations;
    /// One coverage row for every module in the source manifest, including modules with no known bytes.
    ModuleTable modules;
    /// True only when at least one mapped module exists and every mapped module has complete byte coverage.
    bool all_modules_fully_covered{};

    /// Reports whether every nonempty manifest segment has immutable backing.
    [[nodiscard]] bool is_backed() const noexcept {
        return regions.is_backed() && relocations.is_backed() && modules.is_backed();
    }
    /// Reports whether every nonempty manifest segment uses bounded page backing.
    [[nodiscard]] bool is_paged_backed() const noexcept {
        return regions.is_paged_backed() && relocations.is_paged_backed() && modules.is_paged_backed() &&
               is_backed();
    }

    /// Releases build-only text interning indexes across all three data-manifest families.
    void release_interning_indexes() noexcept {
        regions.release_interning_index();
        relocations.release_interning_index();
        modules.release_interning_index();
    }

    /// Compares all public facts while ignoring whether each family is resident, contiguous-backed, or page-backed.
    friend bool operator==(const SemanticProgramDataManifest& left, const SemanticProgramDataManifest& right) {
        return left.manifest_version == right.manifest_version && left.snapshot_version == right.snapshot_version &&
               left.global_dfg_content_id == right.global_dfg_content_id && left.content_id == right.content_id &&
               left.relocation_normalized_content_id == right.relocation_normalized_content_id &&
               left.derived_image_set_content_id == right.derived_image_set_content_id &&
               left.mapped_byte_count == right.mapped_byte_count &&
               left.relocation_inventory_complete == right.relocation_inventory_complete && left.regions == right.regions &&
               left.relocations == right.relocations && left.modules == right.modules &&
               left.all_modules_fully_covered == right.all_modules_fully_covered;
    }
};

} // namespace recode::core::contracts
