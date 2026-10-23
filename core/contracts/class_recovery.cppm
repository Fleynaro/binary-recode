// Module purpose: This module defines the durable, value-only contract for whole-program semantic recovery over
// Global DFG. It separates exact bit identity, object views, type evidence, contextual field observations, and tags
// client hypotheses, and tags so downstream binary-lifting clients can query one compact model without retaining
// source graph pointers.
export module recode.core.contracts.class_recovery;

import std;
export import recode.core.contracts.semantic_table;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.diagnostics;
import recode.core.function;
import recode.core.contracts.global_dfg;

export namespace recode::core::contracts {

/// Classifies a durable source node while keeping operation and value identifier spaces distinct.
enum class SemanticNodeKind : std::uint8_t {
    /// A graph value, including a constant occurrence or an SSA result.
    value,
    /// A canonical Low P-code operation.
    operation,
    /// A shared absolute-memory vertex that has no local function owner.
    global_memory,
};

/// States which source coordinates a durable anchor depends on and whether it survives process relocation.
enum class SemanticIdentityStability : std::uint8_t {
    /// The anchor uses typed graph facts and module- or function-relative coordinates.
    canonical,
    /// Required source facts were missing, so a graph-local allocation ID participates in the anchor.
    local_fallback,
    /// An absolute image address participates because no provider mapping can relocate it safely.
    absolute_fallback,
};

/// Classifies a semantic relation without collapsing unrelated analysis meanings into one equivalence relation.
enum class SemanticRelationKind : std::uint8_t {
    /// Selected source and destination bits are proven equal under the attached range map.
    exact_bits,
    /// Source bits influence a computed result without implying bit equality.
    computed_dependency,
    /// Two contextual references denote one runtime object under their shared lifetime proof.
    same_object,
    /// Two references may denote overlapping runtime storage.
    may_alias,
    /// One reference denotes a byte-relative subobject or adjusted view of another.
    subobject,
    /// One pointer value may refer to an abstract object or region.
    points_to,
    /// Two interpretation occurrences have a justified equal source-type constraint.
    same_type,
    /// Two interpretations are compatible without proving nominal type equality.
    compatible_type,
    /// A semantic tag is propagated according to an explicit policy.
    semantic_tag,
    /// One concrete caller-side value supplies a callee entry under this static callsite.
    call_argument,
    /// One callee-side value reaches a caller's continuation under this static callsite.
    call_return,
    /// One exact incoming CFG edge supplies an alternative PHI operand.
    phi_alternative,
    /// One memory operation reads or writes the represented value bits.
    memory_value,
    /// One address expression selects an offset or affine subobject of another value.
    address_expression,
    /// Two distinct machine values represent one quantity under an approved update policy.
    semantic_quantity,
    /// A registered context value is supplied later to an explicitly modeled asynchronous callback.
    external_callback_capture,
    /// An opaque dispatch event is supplied to the callback selected by an explicit environment relation.
    external_callback_event,
};

/// Names the bit-level transformation carried by one semantic dependency edge.
enum class SemanticTransformationKind : std::uint8_t {
    /// No detailed transformation contract is available for this relation.
    unspecified,
    /// Source and destination bits are identical over the selected ranges.
    exact_identity,
    /// The operation selects a source interval and preserves its bit contents.
    extraction,
    /// The operation places source bits into a larger destination value.
    composition,
    /// The operation inverts selected source bits.
    inversion,
    /// The operation replicates a source sign bit into destination bits.
    sign_extension,
    /// The operation fills destination bits with known zeroes.
    zero_extension,
    /// The operation supplies destination bits from known constants or architecture-defined fill.
    constant_fill,
    /// The operation constrains destination bits through a bitwise mask or selector.
    mask,
    /// The operation computes destination bits from source payload rather than copying them.
    computed,
    /// A memory LOAD supplies value bits from an address-selected region.
    memory_load,
    /// A memory STORE writes value bits to an address-selected region.
    memory_store,
    /// A matched call boundary transfers argument bits into a callee entry.
    call_argument,
    /// A matched call boundary transfers a callee result into the caller continuation.
    call_return,
    /// A CFG merge selects one incoming value under its associated edge guard.
    phi_alternative,
    /// An arithmetic expression computes an address or subobject displacement.
    address_calculation,
    /// Available graph facts do not support a sound bit mapping.
    unresolved,
};

/// States how strongly one machine-grounded or derived fact is supported.
enum class SemanticEvidenceStrength : std::uint8_t {
    /// The relation holds on every represented execution in a closed modeled context.
    must,
    /// At least one represented execution may establish the relation.
    may,
    /// The relation is a supported interpretation that is not yet proven.
    hypothesis,
    /// Available machine facts cannot decide the relation.
    unknown,
};

/// Describes one stable graph-node identity without using a graph pointer or process-local revision.
struct StableGlobalDfgNodeRef final {
    /// Stable digest of the function identity, independent of graph allocation and process lifetime.
    std::string function_anchor;
    /// Full content digest that rejects provenance after the function body or graph schema changes.
    std::string function_content_id;
    /// Node category that prevents equal numeric value and operation IDs from colliding.
    SemanticNodeKind kind{SemanticNodeKind::value};
    /// Local node identity within the content-qualified function graph.
    GlobalDfgId local_id{};
    /// Absolute range for a shared memory vertex; absent for function-local nodes.
    std::optional<GlobalDfgGlobalMemoryLocation> global_memory;
    /// Canonical node digest used to rebind the node after local IDs change; empty only for legacy snapshots.
    std::string node_anchor;

    /// Compares the complete durable identity, including node category and content generation.
    friend bool operator==(const StableGlobalDfgNodeRef&, const StableGlobalDfgNodeRef&) = default;
};

/// Maps one loaded module instance to its content identity so code addresses can be interpreted as module RVAs.
struct SemanticModuleImageMapping final {
    /// Stable identity of this module instance across load-base changes, distinct when identical content is mapped twice.
    std::string module_identity;
    /// Stable content identity supplied by the image provider; the load base is deliberately not part of it.
    std::string image_content_id;
    /// Address-space-qualified load base supplied by the image provider for this model generation.
    Address load_base;
    /// Mapped image size in bytes; the covered address interval is half-open from load_base.
    std::uint64_t image_size{};

    /// Compares the complete source mapping, including its generation-specific load address.
    friend bool operator==(const SemanticModuleImageMapping&, const SemanticModuleImageMapping&) = default;
};

/// Maps one digest-only machine-code range back to the current image or an explicit absolute-address fallback.
struct SemanticSourceBodyRange final {
    /// Address of the first exact-byte instruction in the current loaded image generation.
    Address absolute_start;
    /// Stable mapped-module identity when this range is fully covered by a source image mapping.
    std::optional<std::string> module_identity;
    /// Relative byte offset within module_identity; absent when the provider did not map this range.
    std::optional<std::uint64_t> module_relative_start;
    /// Number of exact instruction bytes represented without filling gaps.
    std::uint64_t size_bytes{};
    /// Number of complete instruction encodings contributing to content_id.
    std::uint64_t instruction_count{};
    /// Digest of the instruction encodings and their normalized source coordinates.
    std::string content_id;
    /// Whether the range identity uses module-relative coordinates or depends on its absolute address.
    SemanticIdentityStability stability{SemanticIdentityStability::absolute_fallback};

    /// Compares exact source range provenance and its relocation stability.
    friend bool operator==(const SemanticSourceBodyRange&, const SemanticSourceBodyRange&) = default;
};

/// Records target and image-set identities that the source provider actually knows for this analysis input.
struct SemanticProgramSourceManifest final {
    /// Canonical target/lifter architecture identity, absent when the provider cannot establish the target.
    std::optional<std::string> target_architecture_identity;
    /// Content identity of the complete mapped image set, absent when only individual module IDs are available.
    std::optional<std::string> image_set_content_id;
    /// True only when the provider enumerated every module belonging to this source image set.
    bool module_mapping_is_complete{};
    /// Canonically ordered module mappings; load bases describe this generation and are excluded from content IDs.
    std::vector<SemanticModuleImageMapping> modules;

    /// Compares all supplied source facts while preserving the distinction between absent and unknown values.
    friend bool operator==(const SemanticProgramSourceManifest&, const SemanticProgramSourceManifest&) = default;
};

/// Retains one digest-only mapped byte range and its relocation-normalized identity coordinates.
struct SemanticMachineDataRegionIdentity final {
    /// Current address-space-qualified start used to connect the digest to runtime Global DFG reads.
    Address absolute_start;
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
    Address absolute_place;
    /// Stable place module when the complete relocated span is mapped inside one source module.
    std::optional<std::string> place_module_identity;
    /// Place RVA when place_module_identity is present; otherwise the exact absolute place remains authoritative.
    std::optional<std::uint64_t> place_module_relative;
    /// Width of the encoded relocation expression in bytes.
    std::uint8_t width_bytes{};
    /// Current absolute target when the loader resolved one; absent for unresolved relocation expressions.
    std::optional<Address> absolute_target;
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

/// Aggregates exact and relocation-normalized Global DFG machine data without retaining source bytes.
struct SemanticProgramDataManifest final {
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
    std::string relocation_normalized_content_id;
    /// Whole image-set digest, present only when architecture, complete module bytes, and all relocations are stable.
    std::optional<std::string> derived_image_set_content_id;
    /// Sum of exact known bytes across all mapped regions; gaps are never counted as zero-filled data.
    std::uint64_t mapped_byte_count{};
    /// Canonically ordered digest-only byte ranges across mapped modules and absolute fallbacks.
    std::vector<SemanticMachineDataRegionIdentity> regions;
    /// Canonically ordered relocation facts with both module-relative and current absolute coordinates.
    std::vector<SemanticMachineDataRelocationIdentity> relocations;
    /// One coverage row for every module in the source manifest, including modules with no known bytes.
    std::vector<SemanticModuleDataIdentity> modules;
    /// True only when at least one mapped module exists and every mapped module has complete byte coverage.
    bool all_modules_fully_covered{};

    /// Compares all derived source-data facts while keeping the process-local snapshot pin explicit.
    friend bool operator==(const SemanticProgramDataManifest&, const SemanticProgramDataManifest&) = default;
};

/// Validates bounded module identities, non-overlapping ranges, and nonempty exhaustive-inventory attestations.
/// @param manifest Source image facts supplied to a semantic-model build or loaded from a snapshot.
/// @return True when optional identities and every module mapping are valid, deterministically ordered, and any
///         complete-inventory claim has at least one declared module.
inline bool semantic_program_source_manifest_is_valid(const SemanticProgramSourceManifest& manifest) {
    constexpr std::size_t maximum_module_count = 4096U;
    constexpr std::size_t maximum_identity_bytes = 256U;
    if ((manifest.target_architecture_identity &&
         (manifest.target_architecture_identity->empty() ||
          manifest.target_architecture_identity->size() > maximum_identity_bytes)) ||
        (manifest.image_set_content_id &&
         (manifest.image_set_content_id->empty() || manifest.image_set_content_id->size() > maximum_identity_bytes)) ||
        manifest.modules.size() > maximum_module_count ||
        (manifest.module_mapping_is_complete && manifest.modules.empty()))
        return false;

    std::set<std::string, std::less<>> module_identities;
    std::optional<std::tuple<std::string, std::uint64_t, std::string>> previous_key;
    std::optional<std::pair<std::string, std::uint64_t>> previous_end;
    for (const auto& module : manifest.modules) {
        const auto space = module.load_base.space.name();
        const auto key = std::tuple{space, module.load_base.offset, module.module_identity};
        if (module.module_identity.empty() || module.module_identity.size() > maximum_identity_bytes ||
            module.image_content_id.empty() || module.image_content_id.size() > maximum_identity_bytes ||
            space.empty() || module.image_size == 0U ||
            module.load_base.offset > std::numeric_limits<std::uint64_t>::max() - module.image_size ||
            (previous_key && *previous_key >= key) ||
            !module_identities.insert(module.module_identity).second)
            return false;

        // Sorted half-open ranges allow an adjacent comparison to reject overlap without quadratic work.
        if (previous_end && previous_end->first == space && previous_end->second > module.load_base.offset)
            return false;
        previous_key = key;
        previous_end = std::pair{space, module.load_base.offset + module.image_size};
    }
    return true;
}

/// Finds the unique source module whose mapped range contains one exact code address.
/// @param manifest Canonically validated module mappings for the current program image.
/// @param address Address-space-qualified function entry or operation address.
/// @return Matching module mapping, or null when the source manifest has no mapping for this address.
inline const SemanticModuleImageMapping* semantic_module_for_address(
    const SemanticProgramSourceManifest& manifest, const Address& address) {
    for (const auto& module : manifest.modules) {
        if (module.load_base.space != address.space || address.offset < module.load_base.offset)
            continue;
        const auto relative = address.offset - module.load_base.offset;
        if (relative < module.image_size)
            return &module;
    }
    return nullptr;
}

/// Finds the unique source module that contains every byte in one nonempty half-open range.
/// @param manifest Canonically validated module mappings for one semantic-model generation.
/// @param start Address of the first byte in the candidate range.
/// @param size_bytes Number of bytes that must fit inside the same module mapping.
/// @return The containing module, or null when the range crosses or misses every mapped image.
inline const SemanticModuleImageMapping* semantic_module_for_range(
    const SemanticProgramSourceManifest& manifest, const Address& start, std::uint64_t size_bytes) {
    if (size_bytes == 0U)
        return nullptr;
    const auto* module = semantic_module_for_address(manifest, start);
    if (!module)
        return nullptr;
    const auto relative = start.offset - module->load_base.offset;
    return relative <= module->image_size && size_bytes <= module->image_size - relative ? module : nullptr;
}

/// Validates the bounded digest vocabulary used by derived source-data rows.
/// @param value Persisted digest text to check.
/// @param prefix Exact digest category and version required for this row.
/// @return True only when prefix is followed by exactly one lowercase SHA-256 hexadecimal value.
inline bool semantic_digest_label_is_valid(std::string_view value, std::string_view prefix) {
    if (!value.starts_with(prefix) || value.size() != prefix.size() + 64U)
        return false;
    return std::ranges::all_of(value.substr(prefix.size()), [](char character) {
        return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
    });
}

/// Validates derived machine-data provenance and its agreement with the source module map.
/// @param data Digest-only machine data and relocation facts loaded from or staged for the semantic model.
/// @param source_manifest Canonical module mappings used to map exact ranges and expected image extents.
/// @return True for a consistent legacy-empty manifest or a fully canonical current data inventory.
inline bool semantic_program_data_manifest_is_valid(
    const SemanticProgramDataManifest& data, const SemanticProgramSourceManifest& source_manifest) {
    constexpr std::size_t maximum_machine_data_rows = 1'000'000U;
    constexpr std::size_t maximum_module_count = 4096U;
    // Schema migrations deliberately preserve a distinct empty representation until current snapshots carry a source
    // inventory; accepting a half-populated version-zero object would make missing provenance look authoritative.
    if (data.global_dfg_content_id.empty())
        return data.manifest_version == 0U && data.snapshot_version == 0U && data.content_id.empty() &&
               data.relocation_normalized_content_id.empty() && !data.derived_image_set_content_id &&
               data.mapped_byte_count == 0U &&
               data.regions.empty() && data.relocations.empty() && data.modules.empty() &&
               !data.all_modules_fully_covered;

    // The Global DFG identity versions, row budgets, and module count are the compatibility boundary for durable data.
    if ((data.manifest_version != 1U && data.manifest_version != 2U && data.manifest_version != 3U) ||
        !semantic_digest_label_is_valid(data.global_dfg_content_id, "gdf-machine-data-inventory-sha256-v2-") ||
        !semantic_digest_label_is_valid(data.content_id, "psm-source-data-exact-sha256-v1-") ||
        !semantic_digest_label_is_valid(data.relocation_normalized_content_id,
                                        "psm-source-data-normalized-sha256-v1-") ||
        (data.manifest_version < 3U && data.derived_image_set_content_id) ||
        (data.derived_image_set_content_id &&
         !semantic_digest_label_is_valid(*data.derived_image_set_content_id,
                                         "psm-derived-image-set-sha256-v2-")) ||
        data.regions.size() > maximum_machine_data_rows || data.relocations.size() > maximum_machine_data_rows ||
        data.modules.size() != source_manifest.modules.size() || data.modules.size() > maximum_module_count)
        return false;

    using RegionKey = std::tuple<std::uint32_t, std::string, std::uint64_t, std::string, std::uint64_t>;
    const auto region_key = [](const SemanticMachineDataRegionIdentity& region) -> RegionKey {
        return {region.module_identity ? 0U : 1U, region.module_identity.value_or(std::string{}),
                region.module_relative_start.value_or(0U), region.absolute_start.space.name(),
                region.absolute_start.offset};
    };
    std::uint64_t byte_count{};
    std::optional<RegionKey> previous_region_key;
    std::vector<const SemanticMachineDataRegionIdentity*> absolute_regions;
    absolute_regions.reserve(data.regions.size());
    for (const auto& region : data.regions) {
        const auto key = region_key(region);
        // Reject malformed extents and unstable row ordering before using any range arithmetic or module lookup.
        if (region.absolute_start.space.name().empty() || region.size_bytes == 0U ||
            region.absolute_start.offset > std::numeric_limits<std::uint64_t>::max() - region.size_bytes ||
            !semantic_digest_label_is_valid(region.content_id, "gdf-machine-data-region-sha256-v1-") ||
            !semantic_digest_label_is_valid(region.relocation_normalized_content_id,
                                             "gdf-machine-data-region-relocation-normalized-sha256-v1-") ||
            (previous_region_key && *previous_region_key >= key) ||
            region.size_bytes > std::numeric_limits<std::uint64_t>::max() - byte_count)
            return false;
        const auto* module = semantic_module_for_range(source_manifest, region.absolute_start, region.size_bytes);
        // A row is canonical only when its entire byte range fits one module and its RVA exactly matches that map;
        // ranges that cross mapping boundaries must remain explicit absolute fallbacks.
        if ((module && (region.module_identity != module->module_identity || !region.module_relative_start ||
                        *region.module_relative_start != region.absolute_start.offset - module->load_base.offset ||
                        region.stability != SemanticIdentityStability::canonical)) ||
            (!module && (region.module_identity || region.module_relative_start ||
                         region.stability != SemanticIdentityStability::absolute_fallback)))
            return false;
        byte_count += region.size_bytes;
        previous_region_key = key;
        absolute_regions.push_back(&region);
    }
    std::ranges::sort(absolute_regions, [](const auto* left, const auto* right) {
        return std::tuple{left->absolute_start.space.name(), left->absolute_start.offset} <
               std::tuple{right->absolute_start.space.name(), right->absolute_start.offset};
    });
    for (std::size_t index = 1U; index < absolute_regions.size(); ++index) {
        const auto* previous = absolute_regions[index - 1U];
        const auto* current = absolute_regions[index];
        // Canonical RVA order alone cannot detect overlap between a mapped row and an absolute fallback row.
        if (previous->absolute_start.space == current->absolute_start.space &&
            previous->absolute_start.offset + previous->size_bytes > current->absolute_start.offset)
            return false;
    }
    if (byte_count != data.mapped_byte_count)
        return false;

    using RelocationKey = std::tuple<std::uint32_t, std::string, std::uint64_t, std::string, std::uint64_t,
                                     std::uint8_t>;
    const auto relocation_key = [](const SemanticMachineDataRelocationIdentity& relocation) -> RelocationKey {
        return {relocation.place_module_identity ? 0U : 1U, relocation.place_module_identity.value_or(std::string{}),
                relocation.place_module_relative.value_or(0U), relocation.absolute_place.space.name(),
                relocation.absolute_place.offset, relocation.width_bytes};
    };
    std::optional<RelocationKey> previous_relocation_key;
    for (const auto& relocation : data.relocations) {
        const auto key = relocation_key(relocation);
        // Keep the loader expression bounded and stable before checking place/target mapping metadata.
        if (relocation.absolute_place.space.name().empty() || relocation.width_bytes == 0U ||
            relocation.width_bytes > 16U ||
            relocation.absolute_place.offset >
                std::numeric_limits<std::uint64_t>::max() - relocation.width_bytes ||
            std::to_underlying(relocation.kind) > std::to_underlying(GlobalDfgRelocationKind::unknown) ||
            (relocation.kind != GlobalDfgRelocationKind::unknown && !relocation.absolute_target) ||
            (previous_relocation_key && *previous_relocation_key >= key))
            return false;
        const auto* place_module =
            semantic_module_for_range(source_manifest, relocation.absolute_place, relocation.width_bytes);
        // Relocation places are mapped only when their complete encoded span belongs to one source image.
        if ((place_module && (relocation.place_module_identity != place_module->module_identity ||
                              !relocation.place_module_relative ||
                              *relocation.place_module_relative !=
                                  relocation.absolute_place.offset - place_module->load_base.offset)) ||
            (!place_module && (relocation.place_module_identity || relocation.place_module_relative)))
            return false;
        if (relocation.absolute_target) {
            const auto* target_module = semantic_module_for_address(source_manifest, *relocation.absolute_target);
            // The target's RVA is supplementary; retain the current address whenever no source mapping owns it.
            if ((target_module && (relocation.target_module_identity != target_module->module_identity ||
                                   !relocation.target_module_relative ||
                                   *relocation.target_module_relative !=
                                       relocation.absolute_target->offset - target_module->load_base.offset)) ||
                (!target_module && (relocation.target_module_identity || relocation.target_module_relative)))
                return false;
        } else if (relocation.target_module_identity || relocation.target_module_relative) {
            return false;
        }
        previous_relocation_key = key;
    }

    if (data.modules.size() != source_manifest.modules.size())
        return false;
    std::uint64_t complete_module_count{};
    for (std::size_t module_index = 0; module_index < data.modules.size(); ++module_index) {
        const auto& module = data.modules[module_index];
        const auto& expected = source_manifest.modules[module_index];
        if (module.module_identity != expected.module_identity || module.image_size != expected.image_size)
            return false;
        std::uint64_t covered_bytes{};
        std::uint64_t expected_next_rva{};
        std::uint64_t region_count{};
        bool continuous = true;
        for (const auto& region : data.regions) {
            if (region.module_identity != module.module_identity)
                continue;
            ++region_count;
            if (region.size_bytes > std::numeric_limits<std::uint64_t>::max() - covered_bytes)
                return false;
            covered_bytes += region.size_bytes;
            // Any skipped RVA makes whole-image identity unavailable; do not treat a gap as zero-filled bytes.
            if (!region.module_relative_start || *region.module_relative_start != expected_next_rva) {
                continuous = false;
            } else if (region.size_bytes > std::numeric_limits<std::uint64_t>::max() - expected_next_rva) {
                return false;
            } else {
                expected_next_rva += region.size_bytes;
            }
        }
        std::uint64_t relocation_count{};
        bool module_relative_identity = true;
        for (const auto& relocation : data.relocations) {
            if (relocation.place_module_identity != module.module_identity)
                continue;
            ++relocation_count;
            if (data.manifest_version == 1U) {
                // Preserve the schema-v22 interpretation while the v2 manifest tightens unknown-formula handling.
                if (relocation.absolute_target && !relocation.target_module_identity)
                    module_relative_identity = false;
            } else if (relocation.kind == GlobalDfgRelocationKind::unknown || !relocation.absolute_target ||
                       !relocation.target_module_identity) {
                // Masking an unknown loader expression is not a stable rebase rule, even with complete bytes.
                module_relative_identity = false;
            }
        }
        const bool complete_coverage = continuous && expected_next_rva == module.image_size;
        const bool has_relocatable_module_digest =
            complete_coverage && (data.manifest_version == 1U || module_relative_identity);
        // Persisted coverage claims are derived facts and must agree with this reconstruction from exact ranges.
        if (module.covered_byte_count != covered_bytes || module.region_count != region_count ||
            module.relocation_count != relocation_count || module.complete_image_coverage != complete_coverage ||
            module.relocation_normalized_content_id.has_value() != has_relocatable_module_digest ||
            module.identity_is_module_relative != module_relative_identity ||
            (module.relocation_normalized_content_id &&
             !semantic_digest_label_is_valid(*module.relocation_normalized_content_id,
                                             "psm-derived-module-image-sha256-v1-")))
            return false;
        if (complete_coverage)
            ++complete_module_count;
    }
    const bool all_modules_covered = !data.modules.empty() && complete_module_count == data.modules.size();
    if (data.all_modules_fully_covered != all_modules_covered)
        return false;
    if (data.manifest_version < 3U)
        return !data.derived_image_set_content_id;

    const bool stable_complete_image_set = source_manifest.module_mapping_is_complete &&
        source_manifest.target_architecture_identity && all_modules_covered &&
        std::ranges::all_of(data.modules, [](const SemanticModuleDataIdentity& module) {
            return module.identity_is_module_relative && module.relocation_normalized_content_id.has_value();
        });
    return data.derived_image_set_content_id.has_value() == stable_complete_image_set;
}

/// Records a function's stable identity and the exact body revision used to derive its model observations.
struct SemanticFunctionManifest final {
    /// Function key retained for callers that still have the matching program snapshot.
    FunctionKey function;
    /// Stable digest of module-relative identity when mapped, otherwise address-space-qualified absolute identity.
    std::string function_anchor;
    /// Exact framed preimage of function_anchor, retained once per function for collision verification.
    std::string function_anchor_material;
    /// Full digest of canonical operations, ranges, and graph schema used to validate node references.
    std::string function_content_id;
    /// Stable loaded-module identity when the source manifest maps this function entry.
    std::optional<std::string> module_identity;
    /// Entry RVA within module_identity; absent for unmapped or external function addresses.
    std::optional<std::uint64_t> module_relative_entry;
    /// Digest of all in-scope decoded instruction facts, including explicit markers for missing byte coverage.
    std::string source_body_manifest_id;
    /// Exact source-code digest, present only when every decoded instruction had its complete byte encoding.
    std::optional<std::string> source_body_content_id;
    /// Number of decoded instructions retained by the Global DFG graph builder.
    std::uint64_t source_instruction_count{};
    /// Number of instructions whose source bytes exactly matched their decoded length.
    std::uint64_t source_exact_instruction_count{};
    /// Number of observed instruction bytes, including partial byte vectors.
    std::uint64_t source_observed_byte_count{};
    /// True only when all in-scope instructions have exact byte coverage.
    bool source_body_bytes_complete{};
    /// Contiguous exact-byte ranges mapped to module RVAs where possible.
    std::vector<SemanticSourceBodyRange> source_body_ranges;
    /// Number of source operations scanned while creating the model.
    std::uint64_t operation_count{};
    /// Number of source values scanned while creating the model.
    std::uint64_t value_count{};
    /// Exact resolved register and stack convention facts, when the source graph carries an established profile.
    std::optional<recode::core::AbiCallingConventionProfile> calling_convention_profile;
    /// Exact call-preservation, stack, and register-alias rules captured for this function graph.
    std::optional<GlobalDfgMachineEffectProfile> machine_effect_profile;
    /// Data byte order used to interpret memory-to-value bit ranges; absent means the provider did not establish it.
    std::optional<bool> memory_big_endian;
};

/// Names one half-open bit interval in a source value or physical memory container.
struct SemanticBitRange final {
    /// Inclusive least-significant-bit offset of the first selected bit.
    std::uint32_t begin_bit{};
    /// Exclusive bit offset immediately after the selected range.
    std::uint32_t end_bit{};

    /// Compares the exact selected interval.
    friend bool operator==(const SemanticBitRange&, const SemanticBitRange&) = default;
};

/// Maps one half-open value-bit interval to the physical bit interval that stores those bits.
struct SemanticBitRangeMapping final {
    /// Selected range in the logical SSA value carried by the field observation.
    SemanticBitRange value_bits;
    /// Corresponding range relative to the physical memory access container.
    SemanticBitRange memory_bits;

    /// Orders mappings by logical source position so scatter ranges have deterministic persistence and rendering.
    bool operator<(const SemanticBitRangeMapping& right) const {
        return std::tie(value_bits.begin_bit, value_bits.end_bit,
                        memory_bits.begin_bit, memory_bits.end_bit) <
               std::tie(right.value_bits.begin_bit, right.value_bits.end_bit,
                        right.memory_bits.begin_bit, right.memory_bits.end_bit);
    }

    /// Compares both coordinate spaces to preserve the exact value-to-memory relation.
    friend bool operator==(const SemanticBitRangeMapping&, const SemanticBitRangeMapping&) = default;
};

/// Maps one reaching STORE value interval to the physical memory-container bits supplied by that value.
struct SemanticMemoryValueBitMapping final {
    /// Bit interval in the SSA value consumed by the reaching STORE.
    SemanticBitRange source_value_bits;
    /// Corresponding address-container bit interval at the later memory access.
    SemanticBitRange memory_bits;

    /// Compares the exact source and memory coordinate pair, including identity mappings.
    friend bool operator==(const SemanticMemoryValueBitMapping&, const SemanticMemoryValueBitMapping&) = default;
};

/// Binds one source graph node to dense model relations and an optional selected bit range.
struct SemanticOccurrence final {
    /// Index into the model's deduplicated function manifest.
    std::uint32_t function_index{};
    /// Category of the local graph identity.
    SemanticNodeKind kind{SemanticNodeKind::value};
    /// Local node ID, interpreted only with function_index and kind.
    GlobalDfgId local_id{};
    /// Exact-value group ID, or UINT32_MAX when the node is not a value occurrence.
    std::uint32_t exact_value_group{std::numeric_limits<std::uint32_t>::max()};
    /// Semantic-domain ID for policy-approved quantity propagation, or UINT32_MAX when unassigned.
    std::uint32_t semantic_domain{std::numeric_limits<std::uint32_t>::max()};
};

/// Provides sorted source-node lookup without copying function digests into each occurrence row.
struct SemanticNodeIndexEntry final {
    /// Index into the model's deduplicated function manifest.
    std::uint32_t function_index{};
    /// Category that separates operation and value ID namespaces.
    SemanticNodeKind kind{SemanticNodeKind::value};
    /// Local graph ID resolved by this index row.
    GlobalDfgId local_id{};
    /// Occurrence row returned for this stable function/content/node tuple.
    std::uint32_t occurrence_index{};
    /// Versioned digest of the canonical operation/value identity, absent in migrated legacy snapshots.
    std::string stable_anchor;
    /// Compact node-specific descriptor; owner function and node kind are reconstructed for digest validation.
    std::string canonical_identity;
    /// Whether the canonical material avoided graph-local identity fallbacks.
    SemanticIdentityStability stability{SemanticIdentityStability::local_fallback};
};

/// Maps one local CFG edge ordinal to a canonical, collision-verifiable edge identity.
struct SemanticCfgEdgeIdentity final {
    /// Function manifest index owning the local CFG edge.
    std::uint32_t function_index{};
    /// Current graph-local edge ID, meaningful only with the function content generation.
    GlobalDfgId local_id{};
    /// Versioned digest over function identity and exact source/target edge occurrence facts.
    std::string stable_anchor;
    /// Compact edge descriptor; the owner function is reconstructed for digest validation after reload.
    std::string canonical_identity;
    /// Whether both block endpoints and source coordinates were canonically identified.
    SemanticIdentityStability stability{SemanticIdentityStability::local_fallback};
};

/// Names an absolute or module-relative static storage range observed by one or more machine accesses.
struct SemanticGlobalStorageIdentity final {
    /// Versioned digest of the canonical module-relative or address-space-qualified range.
    std::string stable_anchor;
    /// Exact framed digest preimage retained for collision verification and provenance audits.
    std::string canonical_identity;
    /// Address space containing the represented bytes.
    std::string memory_space;
    /// Stable mapped module identity when the range falls inside a provider-supplied image mapping.
    std::optional<std::string> module_identity;
    /// Module-relative first byte when module_identity is present.
    std::optional<std::uint64_t> module_relative_start;
    /// Absolute first byte in the current image generation; retained for source display and legacy resolution.
    std::uint64_t absolute_start{};
    /// Number of bytes in the half-open storage range.
    std::uint64_t size_bytes{};
    /// Whether the range anchor uses module-relative coordinates or an absolute-address fallback.
    SemanticIdentityStability stability{SemanticIdentityStability::absolute_fallback};
    /// Source operation occurrences that accessed this interned range.
    std::vector<std::uint32_t> access_operation_occurrences;
};

/// Resolves one durable CFG edge through the current Program Semantic Model generation.
struct StableGlobalDfgEdgeRef final {
    /// Stable owner-function identity used to find the current manifest row.
    std::string function_anchor;
    /// Exact current local-body content ID; rejects rebinding after body or ABI changes.
    std::string function_content_id;
    /// Canonical CFG edge occurrence digest, distinct for parallel outgoing and incoming routes.
    std::string edge_anchor;
    /// Graph-local edge ID retained as a compatibility fallback for older snapshots.
    GlobalDfgId local_id{};
};

/// Names a deduplicated static storage range without depending on the current graph installation or load base.
struct StableGlobalStorageRef final {
    /// Versioned content digest of the module-relative or exact absolute range.
    std::string storage_anchor;
    /// Exact canonical range preimage used to reject digest collisions and stale references.
    std::string canonical_identity;
    /// Indicates whether the reference survives image relocation or depends on an absolute address.
    SemanticIdentityStability stability{SemanticIdentityStability::absolute_fallback};
};

/// Stores members whose selected machine bits are proven identical in the represented model.
struct SemanticExactValueGroup final {
    /// Dense generation-local group identity.
    std::uint32_t id{};
    /// Occurrence indexes in this group; all members have compatible full-width identity evidence.
    std::vector<std::uint32_t> members;
};

/// Stores one exact-value identity group while its occurrence members live in a flat model-owned arena.
struct SemanticExactValueGroupRow final {
    /// Dense generation-local group identity.
    std::uint32_t id{};
    /// First member occurrence in ProgramSemanticModel::exact_value_group_members.
    std::uint64_t member_offset{};
    /// Number of contiguous member occurrence handles beginning at member_offset.
    std::uint64_t member_count{};

    /// Compares the stable group identity and range coordinates in the canonical row.
    friend bool operator==(const SemanticExactValueGroupRow&, const SemanticExactValueGroupRow&) = default;
};

static_assert(std::is_trivially_copyable_v<SemanticExactValueGroupRow>);

/// Names one policy-approved transfer rule for values in a shared semantic quantity domain.
/// The stable string spelling remains part of the snapshot and model identity; this compact code avoids storing a
/// heap-allocated string in every domain.
enum class SemanticDomainRuleKind : std::uint8_t {
    /// Same-width COPY transfers preserve the represented quantity.
    copy_same_width_bits,
    /// Floating-point addition/subtraction by a constant preserves quantity meaning.
    float_constant_quantity_update,
    /// Integer addition/subtraction by a constant preserves quantity meaning.
    integer_constant_quantity_update,
};

/// Stores one semantic quantity domain while its members and rule codes live in model-owned flat arenas.
struct SemanticDomainRow final {
    /// Dense generation-local domain identity.
    std::uint32_t id{};
    /// First value occurrence in ProgramSemanticModel::semantic_domain_members.
    std::uint64_t member_offset{};
    /// Number of contiguous value occurrence handles beginning at member_offset.
    std::uint64_t member_count{};
    /// First policy rule code in ProgramSemanticModel::semantic_domain_rules.
    std::uint64_t rule_offset{};
    /// Number of contiguous policy rule codes beginning at rule_offset.
    std::uint64_t rule_count{};

    /// Compares identity and both flat arena ranges in the canonical row.
    friend bool operator==(const SemanticDomainRow&, const SemanticDomainRow&) = default;
};

static_assert(std::is_trivially_copyable_v<SemanticDomainRow>);

/// Stores values that can represent one semantic quantity while retaining distinct bit-level identities.
/// This owning form is used at value-oriented boundaries; ProgramSemanticModel keeps compact rows and arenas.
struct SemanticDomain final {
    /// Dense generation-local domain identity.
    std::uint32_t id{};
    /// Value occurrence indexes associated by a policy-qualified transfer relation.
    std::vector<std::uint32_t> members;
    /// Stable rule names that justify the non-identity semantic transfer.
    std::vector<std::string> propagation_rules;
};

/// Identifies one semantic tag assignment independently of its machine spelling or source symbol.
struct SemanticTagAssignment final {
    /// Canonical client-defined tag, such as Ammo or Entity.
    std::string tag;
    /// Semantic-domain identity receiving the assignment.
    std::uint32_t semantic_domain{};
    /// Context limiting where the assignment applies, or UINT32_MAX for the whole model view.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Whether propagation follows only exact identity or an approved semantic policy.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
};

/// Defines which already-proven semantic relations may carry a client tag beyond its seed node.
struct SemanticTagPropagationPolicy final {
    /// Propagate through full-width exact bit identity groups.
    bool through_exact_bits{true};
    /// Propagate through policy-approved semantic quantity domains such as an integer counter update.
    bool through_semantic_domains{};
    /// Propagate through same-object relations; this never implies same-type propagation.
    bool through_same_object{};
    /// Propagate through explicit SameType facts; compatible-only evidence is excluded.
    bool through_same_type{};
    /// Preserve only MUST relations when true; MAY/HYPOTHESIS relations remain listed but do not carry the tag.
    bool require_must{true};
};

/// Names one client-supplied semantic tag seed on a content-qualified model occurrence.
struct SemanticTagSeed final {
    /// Canonical client label such as Ammo, Entity, or FileHandle.
    std::string tag;
    /// Value or operation occurrence chosen by the client as the tag's initial evidence point.
    std::uint32_t occurrence{};
    /// Optional context limiting the seed, or UINT32_MAX for every execution context.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
};

/// Records one node-level tag binding and the seed that justifies its propagation.
struct SemanticTagBinding final {
    /// Canonical client label copied from a requested seed.
    std::string tag;
    /// Occurrence that receives the scoped tag in this immutable overlay.
    std::uint32_t occurrence{};
    /// Context limiting this binding, or UINT32_MAX for all contexts.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Evidence strength of the path from seed to occurrence.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
    /// Original user-selected seed occurrence.
    std::uint32_t seed_occurrence{};
    /// Relation class that justified propagation; seed bindings use exact_bits as the identity path.
    SemanticRelationKind propagation_relation{SemanticRelationKind::exact_bits};
};

/// Stores tag propagation results separately from the immutable machine-derived model generation.
struct SemanticTagOverlay final {
    /// Model generation this client-owned overlay was derived from.
    std::string model_id;
    /// Deterministically ordered scoped tag bindings with their seed provenance.
    std::vector<SemanticTagBinding> bindings;
};

/// Stores one dynamic address term in an affine field path.
struct SemanticAddressIndexTerm final {
    /// Value occurrence supplying the array or table index.
    std::uint32_t index_occurrence{};
    /// Signed byte stride multiplied by this index.
    std::int64_t stride_bytes{};
};

/// Names the interpretation evidence collected for one value without selecting a source declaration.
enum class SemanticTypeKind : std::uint8_t {
    /// No narrower interpretation is supported by current evidence.
    unknown_bits,
    /// Integer arithmetic, comparison-operand, or bit-pattern use evidence.
    integer,
    /// IEEE or architecture-specific floating-point use evidence.
    floating_point,
    /// Data address use evidence, with pointee type left as an independent variable.
    data_pointer,
    /// Code address use evidence from a call or branch target role.
    code_pointer,
    /// Vector or lane use evidence without an invented source vector declaration.
    vector_value,
    /// Aggregate or byte-layout use evidence from memory operations.
    aggregate,
    /// Predicate or condition value produced by comparisons or Boolean operations.
    boolean_value,
};

/// States whether one type fact describes a produced alternative or a consumer requirement.
enum class SemanticTypeBoundKind : std::uint8_t {
    /// Historical observation whose direction was not persisted; retain symmetric propagation when loading it.
    legacy_symmetric,
    /// A lower alternative is assignable to downstream values along the directed machine transfer.
    lower_alternative,
    /// An upper requirement flows backward from the constrained value to its producers.
    upper_requirement,
};

/// Names the pointee-memory capability demanded when a value is used as an access address.
enum class SemanticPointerAccessCapability : std::uint8_t {
    /// This type fact constrains a pointer's data address but does not carry a pointee access effect.
    none,
    /// A memory read requires the pointed-to location to be readable along this contextual route.
    read_pointee,
    /// A memory write requires the pointed-to location to be writable along this contextual route.
    write_pointee,
};

/// Maximum node budget accepted for one query-built regular type graph.
inline constexpr std::uint32_t semantic_regular_type_graph_maximum_node_budget{4096U};
/// Maximum edge budget accepted for one query-built regular type graph.
inline constexpr std::uint32_t semantic_regular_type_graph_maximum_edge_budget{16384U};
/// Maximum machine type-use facts attached to one query-built regular type graph.
inline constexpr std::uint32_t semantic_regular_type_graph_maximum_type_evidence_budget{65536U};

/// Preserves one machine-use constraint and the provenance needed to explain it.
struct SemanticTypeEvidence final {
    /// Occurrence whose interpretation is constrained.
    std::uint32_t subject_occurrence{};
    /// Machine-use category supported by this evidence site.
    SemanticTypeKind kind{SemanticTypeKind::unknown_bits};
    /// Machine bit width consumed or produced by the evidence site.
    std::uint32_t bit_width{};
    /// Source instruction or access establishing the use.
    std::uint32_t provenance_occurrence{};
    /// Strength of the interpretation in its machine context.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
    /// Context ID qualifying conditional uses, or UINT32_MAX when no context was recovered.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Directional constraint polarity; legacy rows preserve the pre-v30 symmetric interpretation.
    SemanticTypeBoundKind bound_kind{SemanticTypeBoundKind::legacy_symmetric};
    /// Pointee read/write requirement carried by pointer-use evidence, or none for ordinary type observations.
    SemanticPointerAccessCapability pointer_capability{SemanticPointerAccessCapability::none};
};

/// Classifies how one source value participates at a machine operation or resolved interprocedural boundary.
enum class SemanticUseRole : std::uint8_t {
    /// Value occupies an ordinary Low P-code input slot whose more specific role is not modeled.
    operation_operand,
    /// Value computes the address read by a LOAD or written by a STORE.
    memory_address,
    /// Value supplies the payload written by a STORE.
    memory_write_value,
    /// Value is the result materialized by a LOAD from the addressed memory range.
    memory_read_value,
    /// Value computes the target of a CALL or CALLIND.
    call_target,
    /// Caller value is transferred into one exact callee entry by a resolved ABI binding.
    call_argument,
    /// Callee value is selected as the result crossing a matched return boundary.
    returned_value,
    /// Value selects a BRANCH or CBRANCH destination.
    branch_target,
    /// Value controls whether a CBRANCH takes its selected edge.
    branch_condition,
    /// Value supplies one alternative of a PHI-like merge.
    phi_alternative,
    /// Value is explicitly related to an asynchronous callback's captured context entry.
    callback_context,
    /// Value is explicitly related to an asynchronous callback's dispatched event entry.
    callback_event,
};

/// Retains one value-use role with exact source, boundary, range, context, and relation provenance.
struct SemanticUseObservation final {
    /// Value occurrence that occupies or supplies this role.
    std::uint32_t subject_occurrence{};
    /// Operation, merge result, or call-boundary occurrence that establishes the role.
    std::uint32_t provenance_occurrence{};
    /// Machine or interprocedural role assigned from graph facts, never from a source declaration.
    SemanticUseRole role{SemanticUseRole::operation_operand};
    /// Low P-code operand ordinal for a local operation role, absent for roles derived only from a boundary fact.
    std::optional<std::uint32_t> operation_input_ordinal;
    /// ABI argument ordinal when the exact value-storage-to-profile-slot mapping is available from graph facts.
    std::optional<std::uint32_t> abi_argument_ordinal;
    /// Related value occurrence, such as a callee entry or the other endpoint of a PHI/call relation.
    std::optional<std::uint32_t> related_occurrence;
    /// Relation-table row that proves an interprocedural or PHI role; absent for direct local operand uses.
    std::optional<std::uint32_t> relation_index;
    /// Subject bit interval when the role names a proper slice rather than the complete value.
    std::optional<SemanticBitRange> subject_bits;
    /// Storage width of the value in bits, or zero when the graph does not provide a bounded width.
    std::uint32_t bit_width{};
    /// Context qualifying this particular role, or UINT32_MAX when the source facts are unconditional/unknown.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Certainty of the role relation, kept distinct from the value's inferred source type.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};

    /// Compares every provenance and context coordinate so distinct call alternatives remain separate.
    friend bool operator==(const SemanticUseObservation&, const SemanticUseObservation&) = default;
};

/// Describes one canonical byte/bit slot in a machine-observed aggregate layout candidate.
struct SemanticObservedLayoutField final {
    /// Signed byte displacement from the candidate view's current origin.
    std::int64_t byte_offset{};
    /// Physical byte width accessed by the contributing LOAD or STORE operations.
    std::uint32_t access_width_bytes{};
    /// One contiguous physical memory range; absent for whole accesses and physically scattered lanes.
    std::optional<SemanticBitRange> logical_bits;
    /// Paired value/memory coordinates when the logical value range differs from its physical interval or scatters.
    std::vector<SemanticBitRangeMapping> bit_mappings;
    /// Canonically ordered affine index strides; the index values remain in field provenance rows.
    std::vector<std::int64_t> index_strides;
    /// Distinct machine-use interpretations observed for the accessed contents, if any.
    std::vector<SemanticTypeKind> value_kinds;
    /// Whether at least one read observation contributes to this slot.
    bool read_observed{};
    /// Whether at least one write observation contributes to this slot.
    bool write_observed{};

    /// Compares the full observed slot description, not a guessed source-language declaration.
    friend bool operator==(const SemanticObservedLayoutField&, const SemanticObservedLayoutField&) = default;
};

/// Deduplicates object views with the same observed layout while explicitly avoiding nominal type equality claims.
struct SemanticObservedLayoutShape final {
    /// Dense generation-local candidate identity.
    std::uint32_t id{};
    /// Canonically ordered byte/bit slots observed across all member views.
    std::vector<SemanticObservedLayoutField> fields;
    /// Object views with exactly this observed field signature; their runtime and type identities remain separate.
    std::vector<std::uint32_t> object_groups;
    /// Source field rows supporting this deduplicated shape, sorted by model field index.
    std::vector<std::uint32_t> support_field_indexes;
    /// True only when every member object view has no known unresolved owner/path frontier.
    bool all_member_groups_complete{};
};

/// Classifies a machine-supported storage origin without asserting source-level allocation or nominal type identity.
enum class SemanticObjectOriginKind : std::uint8_t {
    /// The available value and memory facts do not establish a stable region or lifetime.
    unknown,
    /// A value addresses one exact location in a process-wide absolute memory space.
    absolute_storage,
    /// An explicitly identified TLS address space names a per-thread storage template.
    thread_local_storage,
    /// A normalized entry stack pointer names function-scoped frame coordinates, not one dynamic invocation.
    stack_frame,
};

/// Names conservative memory regions independently from object-view and source-type candidates.
enum class SemanticAbstractRegionKind : std::uint8_t {
    /// Unresolved pointer values share one open external region so distinct SSA names are never assumed disjoint.
    unknown_external,
    /// One process-wide address-space-qualified static storage coordinate, with extent left open unless proven.
    absolute_storage,
    /// One TLS template coordinate whose runtime instance is selected per thread.
    thread_local_template,
    /// A function-scoped abstract frame for an inferred lifetime epoch; repeated runtime activations are not distinct.
    stack_frame,
};

/// Records one point-to-set membership without claiming object-view equality or a source-language pointer type.
struct SemanticPointsToFact final {
    /// Pointer-valued occurrence whose possible target set contains the selected abstract region.
    std::uint32_t pointer_occurrence{};
    /// Abstract region selected by this inclusion fact.
    std::uint32_t region_id{};
    /// Candidate view that supplied the target interpretation, absent for the shared unknown region.
    std::optional<std::uint32_t> target_object_group;
    /// Context qualifying this possible target, or UINT32_MAX for an unconditional route.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Local field or transfer evidence that introduced this membership, including the parent value occurrence when
    /// propagated; clients can follow that parent row to reconstruct a route without storing every ancestor here.
    std::vector<std::uint32_t> support_occurrences;
    /// Certainty of this one target membership, independent of other targets in the set.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// True while the set can contain targets that are not represented by explicit region rows.
    bool target_set_open{true};
    /// Signed byte coordinate within the selected region, absent when only region membership is known.
    std::optional<std::int64_t> byte_displacement;

    /// Compares the pointer, target, context, provenance, and openness of one inclusion constraint.
    friend bool operator==(const SemanticPointsToFact&, const SemanticPointsToFact&) = default;
};

/// Stores the fixed-layout portion of one points-to fact; support handles live in the model's flat support table.
struct SemanticPointsToFactRow final {
    /// Pointer-valued occurrence whose possible target set contains the selected abstract region.
    std::uint32_t pointer_occurrence{};
    /// Abstract region selected by this inclusion fact.
    std::uint32_t region_id{};
    /// Candidate view that supplied the target interpretation, absent for the shared unknown region.
    std::optional<std::uint32_t> target_object_group;
    /// Context qualifying this possible target, or UINT32_MAX for an unconditional route.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// First support occurrence in ProgramSemanticModel::points_to_support_occurrences.
    std::uint64_t support_occurrence_offset{};
    /// Number of contiguous support occurrences beginning at support_occurrence_offset.
    std::uint64_t support_occurrence_count{};
    /// Certainty of this one target membership, independent of other targets in the set.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// True while the set can contain targets that are not represented by explicit region rows.
    bool target_set_open{true};
    /// Signed byte coordinate within the selected region, absent when only region membership is known.
    std::optional<std::int64_t> byte_displacement;

    /// Compares the target membership and stable support-range coordinates stored in one canonical row.
    friend bool operator==(const SemanticPointsToFactRow&, const SemanticPointsToFactRow&) = default;
};

static_assert(std::is_trivially_copyable_v<SemanticPointsToFactRow>);

/// Captures one deferred pointer-inclusion delta without retaining a graph pointer or process-local node ID.
/// Source membership is repeated as a compact value key so canonical point-table sorting cannot invalidate it.
struct SemanticPendingDependency final {
    /// Source pointer occurrence whose possible region must cross one relation.
    std::uint32_t source_pointer_occurrence{};
    /// Source region membership selected by this delta.
    std::uint32_t source_region_id{};
    /// Candidate source object view, absent for the shared unknown region.
    std::optional<std::uint32_t> source_target_object_group;
    /// Context on the source region membership before applying the relation.
    std::uint32_t source_context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Certainty of the source membership whose delta is waiting.
    SemanticEvidenceStrength source_strength{SemanticEvidenceStrength::unknown};
    /// Whether the source membership has unresolved targets beyond represented regions.
    bool source_target_set_open{true};
    /// Signed coordinate of the source pointer inside its region, when known.
    std::optional<std::int64_t> source_byte_displacement;
    /// Relation row supplying transfer direction and provenance within this immutable model generation.
    std::uint32_t relation_index{};
    /// Destination pointer occurrence selected by the relation direction.
    std::uint32_t destination_occurrence{};
    /// Exact source bits demanded by this relation, absent when the whole pointer value is used.
    std::optional<SemanticBitRange> bit_demand;
    /// Machine role that keeps this dependency distinct from another interpretation of the same value.
    SemanticUseRole role{SemanticUseRole::operation_operand};
    /// Context to attach to the derived target membership, or UINT32_MAX when unconditional.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Memory-state fact handle within the owning ProgramSemanticModel memory epoch, when a memory relation has one.
    std::optional<std::uint32_t> memory_epoch_fact_index;
    /// Zero-based position in this source membership's deterministic outgoing-transfer list. A present ordinal marks
    /// the compact cursor format; absence preserves legacy snapshots that stored one row per relation.
    std::optional<std::uint64_t> transfer_ordinal;

    /// Compares the complete persisted dependency key used for identity and snapshot round-trips.
    friend bool operator==(const SemanticPendingDependency&, const SemanticPendingDependency&) = default;
};

/// Identifies how a represented region becomes observable outside its current local analysis boundary.
enum class SemanticEscapeSink : std::uint8_t {
    /// Pointer is written into process-wide absolute storage.
    global_storage,
    /// Pointer is written into a thread-local storage template.
    thread_local_storage,
    /// Pointer is returned from its defining function.
    function_return,
    /// Pointer is passed to a call with an unresolved or externally modeled effect.
    unknown_call_argument,
    /// Pointer is retained by an explicitly modeled asynchronous callback capture.
    callback_capture,
};

/// Preserves one possible lifetime escape with the exact pointer and sink provenance that supports it.
struct SemanticEscapeFact final {
    /// Abstract region whose lifetime may be observed beyond its current local boundary.
    std::uint32_t region_id{};
    /// Pointer value occurrence that is published, returned, or supplied to an opaque boundary.
    std::uint32_t pointer_occurrence{};
    /// Sink category that makes the region reachable outside its current local scope.
    SemanticEscapeSink sink{SemanticEscapeSink::unknown_call_argument};
    /// STORE, RETURN, CALL, or callback relation that establishes the publication route, when available.
    std::optional<std::uint32_t> boundary_occurrence;
    /// Context qualifying the route, or UINT32_MAX when path context is unavailable.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Evidence strength of this escape possibility; it does not prove the pointer is dereferenced later.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// True when the current target/effect set is open and other escaped regions may exist.
    bool target_set_open{true};
    /// Signed target coordinate within region, absent when the escaped address is not field-sensitive.
    std::optional<std::int64_t> byte_displacement;

    /// Compares the region, publishing value, sink, context, and uncertainty of this escape route.
    friend bool operator==(const SemanticEscapeFact&, const SemanticEscapeFact&) = default;
};

/// Stores one interned memory region independently from contextual object and type views.
struct SemanticAbstractRegion final {
    /// Dense generation-local region identity referenced by points-to and escape rows.
    std::uint32_t id{};
    /// Region storage class grounded by machine origin facts.
    SemanticAbstractRegionKind kind{SemanticAbstractRegionKind::unknown_external};
    /// Stable abstract-region identity material; this is not a runtime object or dynamic activation handle.
    std::string stable_identity;
    /// Address-space-qualified location for static/TLS regions; absent for unknown and activation-local frames.
    std::optional<Address> address;
    /// Function manifest ordinal that scopes a stack-frame abstraction; it does not identify a dynamic invocation.
    std::optional<std::uint32_t> function_scope;
    /// Inferred static stack lifetime epoch; repeated or recursive runtime activations remain indistinguishable here.
    std::uint32_t lifetime_epoch{};
    /// True when the region's represented target set or extent is deliberately open to unmodeled memory.
    bool open_world{true};

    /// Compares every stable region coordinate and uncertainty marker.
    friend bool operator==(const SemanticAbstractRegion&, const SemanticAbstractRegion&) = default;
};

/// Gives a candidate object view a durable, evidence-qualified storage origin.
struct SemanticObjectOrigin final {
    /// Machine-derived origin category; it never names a source type or proves a heap allocation.
    SemanticObjectOriginKind kind{SemanticObjectOriginKind::unknown};
    /// Exact address for absolute or explicitly TLS-addressed storage; absent for frame-local roots.
    std::optional<Address> address;
    /// Function-manifest scope for activation-local origins; absent for process-wide addressed locations.
    std::optional<std::uint32_t> function_scope;
    /// Strength of the machine facts that establish this origin classification.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};

    /// Compares every persisted origin coordinate and its certainty.
    friend bool operator==(const SemanticObjectOrigin&, const SemanticObjectOrigin&) = default;
};

/// Groups field observations by a candidate object interpretation while preserving ambiguous alternatives.
struct SemanticObjectGroup final {
    /// Dense generation-local object/type-view identity.
    std::uint32_t id{};
    /// Machine values that can serve as roots for this object interpretation.
    std::vector<std::uint32_t> root_occurrences;
    /// Indexes into ProgramSemanticModel::fields owned by this view.
    std::vector<std::uint32_t> field_indexes;
    /// Context-qualified parent views that may describe the same allocation or subobject.
    std::vector<std::uint32_t> related_object_groups;
    /// Whether the group has a field, alias, root, or context frontier.
    bool incomplete{};
    /// True when this function belongs to a proven recursive call-graph component, so this abstract stack frame may
    /// represent multiple dynamic activations and equal frame-relative offsets cannot establish must-alias.
    bool stack_activation_ambiguous{};
    /// Observed layout-shape candidate; this is compatibility evidence and never proves SameType.
    std::optional<std::uint32_t> observed_layout_shape;
    /// Explicit storage origin when its address space or frame root is supported by machine facts.
    std::optional<SemanticObjectOrigin> origin;
    /// Abstract memory region containing this view; the region does not imply SameObject or SameType.
    std::optional<std::uint32_t> abstract_region;
    /// Stack-view epoch used to avoid merging reused frame slots into one allocation lifetime.
    std::uint32_t lifetime_epoch{};
    /// Indices into ProgramSemanticModel::memory_state_facts owned by this object view.
    std::vector<std::uint32_t> memory_state_fact_indexes;
};

/// Describes one byte or bit observation from a memory read or write.
struct SemanticFieldObservation final {
    /// Candidate owner group for this relative offset; alternatives remain separate groups.
    std::uint32_t owner_group{};
    /// Signed byte displacement from the current owner or rebased subobject origin.
    std::int64_t byte_offset{};
    /// Physical memory access width, in bytes.
    std::uint32_t access_width_bytes{};
    /// One contiguous physical memory range; absent for whole accesses and physically scattered observations.
    std::optional<SemanticBitRange> logical_bits;
    /// Coordinate-paired ranges when a packed field's value range differs from its physical memory interval.
    std::vector<SemanticBitRangeMapping> bit_mappings;
    /// Byte stride for an affine indexed field observation, when proven.
    std::optional<std::int64_t> array_stride_bytes;
    /// Independent index terms for multidimensional or strength-reduced accesses.
    std::vector<SemanticAddressIndexTerm> address_terms;
    /// Source access operation occurrence retained as compact provenance.
    std::uint32_t operation_occurrence{};
    /// SSA value occurrence carrying the logical field contents, when available; packed reads bind to the extracted
    /// lane value rather than the wider physical LOAD container when an exact range mapping is known.
    std::optional<std::uint32_t> content_occurrence;
    /// Local guard rendering retained for display until typed guard contracts are available.
    std::string guard;
    /// Strength of the field ownership and offset evidence.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
    /// Context fact qualifying the access, or UINT32_MAX when no guard is available.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// True when the memory operation writes the represented bytes.
    bool is_write{};
    /// Stable client hypothesis identity; empty means this row is grounded only in machine observations.
    std::string user_hypothesis_id;
    /// Immediate prior field row in the call-projection provenance chain. The first row points to an original local
    /// observation; a projected source may itself be projected, so consumers can reconstruct every call boundary.
    std::optional<std::uint32_t> projection_source_field;
    /// Call operation that supplies the receiver view for this projected field observation.
    std::optional<std::uint32_t> projection_call_occurrence;
    /// Exact actual argument occurrence paired with the projected callee formal at this callsite.
    std::optional<std::uint32_t> projection_actual_occurrence;
    /// Signed caller-side pointer displacement composed with the immediate source row's offset; zero is valid for an
    /// unadjusted receiver and still records an exact callsite projection. The full offset is accumulated by following
    /// the prior-row chain to the original machine observation.
    std::optional<std::int64_t> projection_byte_displacement;
};

/// Fixed-layout row for one field observation; payload coordinates refer to flat generation-owned arenas.
/// Keeping this row trivially copyable lets the service spill canonical field facts without persisting C++ pointers,
/// allocator state, or one nested allocation per observation.
struct SemanticFieldObservationRow final {
    /// Candidate object group that owns this relative access.
    std::uint32_t owner_group{};
    /// Signed byte displacement from the object or rebased subobject origin.
    std::int64_t byte_offset{};
    /// Physical byte width of the source memory operation.
    std::uint32_t access_width_bytes{};
    /// First bit of a contiguous logical memory range, or zero when absent.
    std::uint32_t logical_begin_bit{};
    /// Exclusive end bit of a contiguous logical memory range, or zero when absent.
    std::uint32_t logical_end_bit{};
    /// First mapping row in the flat value-to-memory bit-map arena.
    std::uint32_t bit_mapping_offset{};
    /// Number of mapping rows in the flat value-to-memory bit-map arena.
    std::uint32_t bit_mapping_count{};
    /// Signed byte stride for a proven affine array access, or zero when absent.
    std::int64_t array_stride_bytes{};
    /// First address-index term in the flat affine-term arena.
    std::uint32_t address_term_offset{};
    /// Number of address-index terms in the flat affine-term arena.
    std::uint32_t address_term_count{};
    /// Source access operation occurrence retained for provenance.
    std::uint32_t operation_occurrence{};
    /// Logical contents occurrence, or the invalid-index sentinel when absent.
    std::uint32_t content_occurrence{std::numeric_limits<std::uint32_t>::max()};
    /// First byte in the flat guard-text arena.
    std::uint32_t guard_text_offset{};
    /// Guard-text byte count.
    std::uint32_t guard_text_size{};
    /// Strength of field ownership and byte-offset evidence.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
    /// Context row qualifying this access, or the invalid-index sentinel when absent.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// First byte in the flat client-hypothesis-text arena.
    std::uint32_t hypothesis_text_offset{};
    /// Client-hypothesis-text byte count.
    std::uint32_t hypothesis_text_size{};
    /// Immediate source field row for call-projected observations, or the invalid-index sentinel.
    std::uint32_t projection_source_field{std::numeric_limits<std::uint32_t>::max()};
    /// Call operation occurrence for a projected field, or the invalid-index sentinel.
    std::uint32_t projection_call_occurrence{std::numeric_limits<std::uint32_t>::max()};
    /// Actual pointer argument occurrence for a projected field, or the invalid-index sentinel.
    std::uint32_t projection_actual_occurrence{std::numeric_limits<std::uint32_t>::max()};
    /// Signed pointer displacement for a projected field, meaningful when its flag is set.
    std::int64_t projection_byte_displacement{};
    /// Presence flags for optional values and write direction.
    std::uint16_t flags{};
};
static_assert(std::is_trivially_copyable_v<SemanticFieldObservationRow>);

/// Read-only allocation-free view over one packed field row and its flat payload ranges.
/// The view is valid while its parent field table remains unchanged and alive.
struct SemanticFieldObservationView final {
    /// Candidate owner group for this relative offset.
    std::uint32_t owner_group{};
    /// Signed byte displacement from the current owner or rebased subobject origin.
    std::int64_t byte_offset{};
    /// Physical memory access width, in bytes.
    std::uint32_t access_width_bytes{};
    /// One contiguous physical memory range, absent for whole or scattered accesses.
    std::optional<SemanticBitRange> logical_bits;
    /// Coordinate-paired mappings between logical value bits and physical memory bits.
    std::span<const SemanticBitRangeMapping> bit_mappings;
    /// Byte stride for an affine indexed access, when proven.
    std::optional<std::int64_t> array_stride_bytes;
    /// Independent dynamic address terms for this field path.
    std::span<const SemanticAddressIndexTerm> address_terms;
    /// Source access operation occurrence.
    std::uint32_t operation_occurrence{};
    /// SSA value occurrence carrying logical field contents, when available.
    std::optional<std::uint32_t> content_occurrence;
    /// Local guard rendering retained for display.
    std::string_view guard;
    /// Strength of field ownership and offset evidence.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
    /// Context fact qualifying this access, or UINT32_MAX when absent.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// True when the memory operation writes the represented bytes.
    bool is_write{};
    /// Stable client hypothesis identity; empty for machine-only facts.
    std::string_view user_hypothesis_id;
    /// Immediate prior field row in a call-projection provenance chain.
    std::optional<std::uint32_t> projection_source_field;
    /// Call operation occurrence that supplies the projected receiver.
    std::optional<std::uint32_t> projection_call_occurrence;
    /// Actual argument occurrence paired with the projected callee formal.
    std::optional<std::uint32_t> projection_actual_occurrence;
    /// Caller-side pointer displacement composed with the source field offset.
    std::optional<std::int64_t> projection_byte_displacement;

    /// Reconstructs the owning public contract for APIs that require retained strings and vectors.
    /// @return Full independent field observation with copied payloads.
    [[nodiscard]] SemanticFieldObservation to_value() const {
        SemanticFieldObservation value;
        value.owner_group = owner_group;
        value.byte_offset = byte_offset;
        value.access_width_bytes = access_width_bytes;
        value.logical_bits = logical_bits;
        value.bit_mappings.assign(bit_mappings.begin(), bit_mappings.end());
        value.array_stride_bytes = array_stride_bytes;
        value.address_terms.assign(address_terms.begin(), address_terms.end());
        value.operation_occurrence = operation_occurrence;
        value.content_occurrence = content_occurrence;
        value.guard = std::string{guard};
        value.strength = strength;
        value.context_id = context_id;
        value.is_write = is_write;
        value.user_hypothesis_id = std::string{user_hypothesis_id};
        value.projection_source_field = projection_source_field;
        value.projection_call_occurrence = projection_call_occurrence;
        value.projection_actual_occurrence = projection_actual_occurrence;
        value.projection_byte_displacement = projection_byte_displacement;
        return value;
    }
};

/// Stores canonical field observations as fixed scalar rows plus flat typed payload arenas.
/// Construction is append-only except for guard and hypothesis text replacement; copies share immutable spill owners
/// through SemanticRowTable and detach before a later projection mutates row membership.
class SemanticFieldObservationTable final {
private:
    /// Encodes presence without inflating each fixed row with several optional-value wrappers.
    enum Flag : std::uint16_t {
        has_logical_bits = 1U << 0U,
        has_array_stride = 1U << 1U,
        has_content_occurrence = 1U << 2U,
        is_write = 1U << 3U,
        has_projection_source = 1U << 4U,
        has_projection_call = 1U << 5U,
        has_projection_actual = 1U << 6U,
        has_projection_displacement = 1U << 7U,
    };

public:
    /// Row type exposed by materializing iteration for compatibility with owning client contracts.
    using value_type = SemanticFieldObservation;

    /// Input iterator that materializes one owning row when dereferenced.
    /// Hot service scans should use `views()` to avoid rebuilding nested payloads per row.
    class const_iterator final {
    public:
        /// Declares the owner value yielded by this iterator.
        using value_type = SemanticFieldObservation;
        /// Difference type used by standard input-range algorithms.
        using difference_type = std::ptrdiff_t;
        /// Input iterator category reflects that dereference replaces this cursor's cached owning value.
        using iterator_concept = std::input_iterator_tag;
        /// Legacy category that avoids promising stable references across cursor advancement.
        using iterator_category = std::input_iterator_tag;
        /// Reference type is the cursor's read-only materialization cache.
        using reference = const value_type&;
        /// Pointer type addresses the iterator's most recent cached materialization.
        using pointer = const value_type*;

        /// Creates an unbound cursor required by standard iterator concepts.
        const_iterator() = default;

        /// Creates an end or row-position cursor owned by one field table.
        /// @param table Parent table whose rows this cursor reads.
        /// @param index Dense field row index, including the one-past-end position.
        const_iterator(const SemanticFieldObservationTable* table, std::size_t index) noexcept
            : table_{table}, index_{index} {}

        /// Materializes the current owning row into this cursor's stable cache.
        /// @return A complete row whose variable-size payloads own their bytes; advancing and dereferencing this
        ///         cursor may replace the cached value.
        reference operator*() const {
            cached_row_ = table_->get(index_);
            return cached_row_;
        }

        /// Materializes a row for ordinary pointer-style iterator access.
        /// @return Pointer valid until this iterator is dereferenced or advanced again.
        pointer operator->() const { return &operator*(); }

        /// Advances to the next dense field row.
        /// @return This cursor after advancement.
        const_iterator& operator++() noexcept {
            ++index_;
            return *this;
        }

        /// Advances to the next dense field row while preserving the prior cursor value.
        /// @return The cursor value from before advancement.
        const_iterator operator++(int) noexcept {
            auto previous = *this;
            ++*this;
            return previous;
        }

        /// Compares table identity and dense row index.
        /// @param left Cursor on the left side of the comparison.
        /// @param right Cursor on the right side of the comparison.
        /// @return True when both cursors name the same position in the same table.
        friend bool operator==(const const_iterator& left, const const_iterator& right) noexcept {
            return left.table_ == right.table_ && left.index_ == right.index_;
        }

        /// Computes a same-table dense row distance for indexed provenance calculations.
        /// @param left Cursor whose index is the minuend.
        /// @param right Cursor whose index is the subtrahend.
        /// @return Signed row count between the cursors.
        friend difference_type operator-(const const_iterator& left, const const_iterator& right) noexcept {
            return static_cast<difference_type>(left.index_) - static_cast<difference_type>(right.index_);
        }

    private:
        /// Parent row table; cursors do not outlive its model generation.
        const SemanticFieldObservationTable* table_{};
        /// Dense position into the parent table.
        std::size_t index_{};
        /// Per-cursor owner used only for `operator->` compatibility.
        mutable value_type cached_row_;
    };

    /// Creates an empty field table ready for canonical construction.
    SemanticFieldObservationTable() = default;

    /// Copies resident arenas or shares the immutable row mapping pinned by the source.
    /// @param other Existing field table whose row sequence is copied exactly.
    SemanticFieldObservationTable(const SemanticFieldObservationTable& other) = default;

    /// Copies resident arenas or shares the immutable row mapping pinned by the source.
    /// @param other Existing table whose row sequence replaces this value.
    /// @return This table after replacement.
    SemanticFieldObservationTable& operator=(const SemanticFieldObservationTable& other) = default;

    /// Transfers fixed rows and their payload arenas without copying nested field data.
    /// @param other Table whose storage is transferred.
    SemanticFieldObservationTable(SemanticFieldObservationTable&& other) noexcept = default;

    /// Transfers fixed rows and their payload arenas without copying nested field data.
    /// @param other Table whose storage replaces this value.
    /// @return This table after replacement.
    SemanticFieldObservationTable& operator=(SemanticFieldObservationTable&& other) noexcept = default;

    /// Returns the number of canonical field observations.
    /// @return Dense row count shared by all side arenas' range references.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether the field fact table has no observations.
    /// @return True when its row count is zero.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports whether all fixed and payload rows are currently supplied by external backing.
    /// @return True when the table's fixed row table is mapped rather than resident.
    [[nodiscard]] bool is_backed() const noexcept { return rows_.is_backed(); }

    /// Reports fixed and flat payload bytes supplied by the external backing owner.
    /// @return Sum of row and arena bytes, excluding file headers and alignment padding.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept {
        return rows_.backed_bytes() + bit_mappings_.backed_bytes() + address_terms_.backed_bytes() +
               text_bytes_.backed_bytes();
    }

    /// Reports currently resident vector capacity for all four canonical table segments.
    /// @return Row and side-arena capacity bytes, excluding allocator metadata.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        const auto byte_count = [](std::size_t count, std::size_t width) {
            constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
            if (count > std::numeric_limits<std::uint64_t>::max() / width)
                return maximum;
            return static_cast<std::uint64_t>(count) * static_cast<std::uint64_t>(width);
        };
        const auto add = [](std::uint64_t left, std::uint64_t right) {
            constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
            return right > maximum - left ? maximum : left + right;
        };
        return add(add(byte_count(rows_.capacity(), sizeof(SemanticFieldObservationRow)),
                       byte_count(bit_mappings_.capacity(), sizeof(SemanticBitRangeMapping))),
                   add(byte_count(address_terms_.capacity(), sizeof(SemanticAddressIndexTerm)),
                       byte_count(text_bytes_.capacity(), sizeof(char))));
    }

    /// Returns a non-owning view over all field facts for allocation-free service scans.
    /// @return Repeatable input range of lightweight views valid while this table is unchanged.
    [[nodiscard]] auto views() const {
        return std::views::iota(std::size_t{0U}, size()) |
               std::views::transform([this](std::size_t index) { return view(index); });
    }

    /// Returns an owning field value reconstructed from one canonical row and its arenas.
    /// @param index Dense field row index.
    /// @return Full value-owned field fact for clients, builders, or snapshots.
    /// @errors Throws std::out_of_range when the row index is not present.
    [[nodiscard]] SemanticFieldObservation get(std::size_t index) const {
        const auto row = rows_[index];
        SemanticFieldObservation value;
        const auto row_has = [&](Flag flag) { return (row.flags & static_cast<std::uint16_t>(flag)) != 0U; };
        value.owner_group = row.owner_group;
        value.byte_offset = row.byte_offset;
        value.access_width_bytes = row.access_width_bytes;
        if (row_has(has_logical_bits))
            value.logical_bits = SemanticBitRange{row.logical_begin_bit, row.logical_end_bit};
        const auto mappings = arena_range(bit_mappings_, row.bit_mapping_offset, row.bit_mapping_count);
        value.bit_mappings.assign(mappings.begin(), mappings.end());
        if (row_has(has_array_stride))
            value.array_stride_bytes = row.array_stride_bytes;
        const auto terms = arena_range(address_terms_, row.address_term_offset, row.address_term_count);
        value.address_terms.assign(terms.begin(), terms.end());
        value.operation_occurrence = row.operation_occurrence;
        if (row_has(has_content_occurrence))
            value.content_occurrence = row.content_occurrence;
        value.guard = copy_text(row.guard_text_offset, row.guard_text_size);
        value.strength = row.strength;
        value.context_id = row.context_id;
        value.is_write = row_has(is_write);
        value.user_hypothesis_id = copy_text(row.hypothesis_text_offset, row.hypothesis_text_size);
        if (row_has(has_projection_source))
            value.projection_source_field = row.projection_source_field;
        if (row_has(has_projection_call))
            value.projection_call_occurrence = row.projection_call_occurrence;
        if (row_has(has_projection_actual))
            value.projection_actual_occurrence = row.projection_actual_occurrence;
        if (row_has(has_projection_displacement))
            value.projection_byte_displacement = row.projection_byte_displacement;
        return value;
    }

    /// Returns a checked, allocation-free view over one canonical field observation.
    /// @param index Dense field row index.
    /// @return View whose ranges and text point into this table's flat arenas.
    /// @errors Throws std::out_of_range when the row index is not present.
    [[nodiscard]] SemanticFieldObservationView view(std::size_t index) const {
        const auto row = rows_[index];
        const auto row_has = [&](Flag flag) { return (row.flags & static_cast<std::uint16_t>(flag)) != 0U; };
        return SemanticFieldObservationView{
            .owner_group = row.owner_group,
            .byte_offset = row.byte_offset,
            .access_width_bytes = row.access_width_bytes,
            .logical_bits = row_has(has_logical_bits)
                                ? std::optional<SemanticBitRange>{
                                      SemanticBitRange{row.logical_begin_bit, row.logical_end_bit}}
                                : std::nullopt,
            .bit_mappings = arena_range(bit_mappings_, row.bit_mapping_offset, row.bit_mapping_count),
            .array_stride_bytes = row_has(has_array_stride)
                                      ? std::optional<std::int64_t>{row.array_stride_bytes}
                                      : std::nullopt,
            .address_terms = arena_range(address_terms_, row.address_term_offset, row.address_term_count),
            .operation_occurrence = row.operation_occurrence,
            .content_occurrence = row_has(has_content_occurrence)
                                      ? std::optional<std::uint32_t>{row.content_occurrence}
                                      : std::nullopt,
            .guard = view_text(row.guard_text_offset, row.guard_text_size),
            .strength = row.strength,
            .context_id = row.context_id,
            .is_write = row_has(is_write),
            .user_hypothesis_id = view_text(row.hypothesis_text_offset, row.hypothesis_text_size),
            .projection_source_field = row_has(has_projection_source)
                                           ? std::optional<std::uint32_t>{row.projection_source_field}
                                           : std::nullopt,
            .projection_call_occurrence = row_has(has_projection_call)
                                              ? std::optional<std::uint32_t>{row.projection_call_occurrence}
                                              : std::nullopt,
            .projection_actual_occurrence = row_has(has_projection_actual)
                                                ? std::optional<std::uint32_t>{row.projection_actual_occurrence}
                                                : std::nullopt,
            .projection_byte_displacement = row_has(has_projection_displacement)
                                                ? std::optional<std::int64_t>{row.projection_byte_displacement}
                                                : std::nullopt,
        };
    }

    /// Reads one row through the owning value interface used by existing callers.
    /// @param index Dense field row index.
    /// @return Complete value-owned field observation.
    /// @errors Throws std::out_of_range when the row index is not present.
    [[nodiscard]] SemanticFieldObservation operator[](std::size_t index) const { return get(index); }

    /// Returns an iterator to the first owning field row.
    /// @return Cursor at row zero.
    [[nodiscard]] const_iterator begin() const noexcept { return const_iterator{this, 0U}; }

    /// Returns an iterator one past the final owning field row.
    /// @return Cursor at the table's current size.
    [[nodiscard]] const_iterator end() const noexcept { return const_iterator{this, size()}; }

    /// Returns the first owning field row.
    /// @return A complete row value.
    /// @errors Throws std::out_of_range when the table is empty.
    [[nodiscard]] SemanticFieldObservation front() const { return get(0U); }

    /// Returns the final owning field row.
    /// @return A complete row value.
    /// @errors Throws std::out_of_range when the table is empty.
    [[nodiscard]] SemanticFieldObservation back() const {
        if (empty())
            throw std::out_of_range{"The final semantic field row was requested from an empty table"};
        return get(size() - 1U);
    }

    /// Reserves fixed row capacity before a known append batch.
    /// @param count Minimum number of rows to reserve.
    /// @return No value.
    void reserve(std::size_t count) { rows_.reserve(count); }

    /// Encodes one owning field fact into its fixed row and flat payload arenas.
    /// @param value Complete source fact whose variable payload ownership is transferred where possible.
    /// @return No value; the new dense row index is the previous size.
    /// @errors Throws std::length_error when an arena range cannot fit its 32-bit compact handle.
    void push_back(SemanticFieldObservation value) {
        SemanticFieldObservationRow row;
        row.owner_group = value.owner_group;
        row.byte_offset = value.byte_offset;
        row.access_width_bytes = value.access_width_bytes;
        if (value.logical_bits) {
            row.flags |= has_logical_bits;
            row.logical_begin_bit = value.logical_bits->begin_bit;
            row.logical_end_bit = value.logical_bits->end_bit;
        }
        row.bit_mapping_offset = checked_offset(bit_mappings_.size());
        row.bit_mapping_count = checked_count(value.bit_mappings.size());
        bit_mappings_.append_range(std::make_move_iterator(value.bit_mappings.begin()),
                                   std::make_move_iterator(value.bit_mappings.end()));
        if (value.array_stride_bytes) {
            row.flags |= has_array_stride;
            row.array_stride_bytes = *value.array_stride_bytes;
        }
        row.address_term_offset = checked_offset(address_terms_.size());
        row.address_term_count = checked_count(value.address_terms.size());
        address_terms_.append_range(std::make_move_iterator(value.address_terms.begin()),
                                    std::make_move_iterator(value.address_terms.end()));
        row.operation_occurrence = value.operation_occurrence;
        if (value.content_occurrence) {
            row.flags |= has_content_occurrence;
            row.content_occurrence = *value.content_occurrence;
        }
        append_text(value.guard, row.guard_text_offset, row.guard_text_size);
        row.strength = value.strength;
        row.context_id = value.context_id;
        if (value.is_write)
            row.flags |= is_write;
        append_text(value.user_hypothesis_id, row.hypothesis_text_offset, row.hypothesis_text_size);
        if (value.projection_source_field) {
            row.flags |= has_projection_source;
            row.projection_source_field = *value.projection_source_field;
        }
        if (value.projection_call_occurrence) {
            row.flags |= has_projection_call;
            row.projection_call_occurrence = *value.projection_call_occurrence;
        }
        if (value.projection_actual_occurrence) {
            row.flags |= has_projection_actual;
            row.projection_actual_occurrence = *value.projection_actual_occurrence;
        }
        if (value.projection_byte_displacement) {
            row.flags |= has_projection_displacement;
            row.projection_byte_displacement = *value.projection_byte_displacement;
        }
        rows_.push_back(std::move(row));
    }

    /// Appends one snapshot batch while rebasing its arena handles into this table's dense coordinates.
    /// @param source Source batch table whose rows are appended in their original order.
    /// @return No value; source is cleared after a successful nonempty append.
    /// @pre Source and destination are distinct table objects.
    /// @errors Throws std::length_error if any combined arena exceeds the compact 32-bit handle range.
    /// @sideeffects The empty-destination fast path transfers all resident or mapped segments without decoding rows.
    void append_from(SemanticFieldObservationTable& source) {
        if (this == &source || source.empty())
            return;
        if (empty() && bit_mappings_.empty() && address_terms_.empty() && text_bytes_.empty()) {
            *this = std::move(source);
            return;
        }

        const auto row_base = rows_.size();
        const auto mapping_base = checked_offset(bit_mappings_.size());
        const auto address_term_base = checked_offset(address_terms_.size());
        const auto text_base = checked_offset(text_bytes_.size());
        const auto ensure_combined_count = [](std::uint32_t base, std::size_t additional) {
            if (additional > std::numeric_limits<std::uint32_t>::max() - base)
                throw std::length_error{"Combined semantic field payload exceeds compact arena handles"};
        };
        ensure_combined_count(checked_count(row_base), source.size());
        ensure_combined_count(mapping_base, source.bit_mappings_.size());
        ensure_combined_count(address_term_base, source.address_terms_.size());
        ensure_combined_count(text_base, source.text_bytes_.size());

        rows_.reserve_for_append(source.size());
        bit_mappings_.reserve_for_append(source.bit_mappings_.size());
        address_terms_.reserve_for_append(source.address_terms_.size());
        text_bytes_.reserve_for_append(source.text_bytes_.size());
        for (const auto& source_row : source.rows_) {
            auto row = source_row;
            row.bit_mapping_offset += mapping_base;
            row.address_term_offset += address_term_base;
            row.guard_text_offset += text_base;
            row.hypothesis_text_offset += text_base;
            rows_.push_back(std::move(row));
        }
        bit_mappings_.append_range(source.bit_mappings_.begin(), source.bit_mappings_.end());
        address_terms_.append_range(source.address_terms_.begin(), source.address_terms_.end());
        text_bytes_.append_range(source.text_bytes_.begin(), source.text_bytes_.end());
        source.clear();
    }

    /// Replaces only the guard text range while preserving stable field identity and other payload references.
    /// @param index Dense field row to update.
    /// @param text New normalized guard rendering.
    /// @return No value; the previous arena bytes remain unreachable until final table spill/rebuild.
    /// @errors Throws std::out_of_range for an invalid row and std::length_error for an oversized arena.
    void replace_guard(std::size_t index, std::string_view text) {
        auto row = rows_[index];
        append_text(text, row.guard_text_offset, row.guard_text_size);
        rows_.replace(index, row);
    }

    /// Replaces only the client hypothesis identity for one field row.
    /// @param index Dense field row to update.
    /// @param text New stable hypothesis identity, or empty for a machine-only fact.
    /// @return No value; the previous arena bytes remain unreachable until final table spill/rebuild.
    /// @errors Throws std::out_of_range for an invalid row and std::length_error for an oversized arena.
    void replace_hypothesis(std::size_t index, std::string_view text) {
        auto row = rows_[index];
        append_text(text, row.hypothesis_text_offset, row.hypothesis_text_size);
        rows_.replace(index, row);
    }

    /// Replaces the optional callsite handle used to validate projected field provenance.
    /// @param index Dense field row whose callsite handle changes.
    /// @param occurrence New call operation occurrence, or no value to model missing provenance.
    /// @return No value; the row keeps its stable field identity and all non-callsite payload ranges.
    /// @errors Throws std::out_of_range when the row index is not present.
    void replace_projection_call_occurrence(std::size_t index, std::optional<std::uint32_t> occurrence) {
        auto row = rows_[index];
        if (occurrence) {
            row.flags |= has_projection_call;
            row.projection_call_occurrence = *occurrence;
        } else {
            row.flags &= static_cast<std::uint16_t>(~has_projection_call);
            row.projection_call_occurrence = std::numeric_limits<std::uint32_t>::max();
        }
        rows_.replace(index, row);
    }

    /// Replaces the path context, display guard, and certainty for one existing machine access.
    /// @param index Dense field row whose path evidence was refined.
    /// @param context_id Canonical context row selected by the memory-state resolver.
    /// @param guard Normalized guard text for that selected path.
    /// @param strength Resulting evidence certainty after path refinement.
    /// @return No value; access identity, bit coordinates, and provenance handles remain unchanged.
    /// @errors Throws std::out_of_range for an invalid row and std::length_error for an oversized text arena.
    void replace_context_and_guard(std::size_t index, std::uint32_t context_id, std::string_view guard,
                                   SemanticEvidenceStrength strength) {
        auto row = rows_[index];
        append_text(guard, row.guard_text_offset, row.guard_text_size);
        row.context_id = context_id;
        row.strength = strength;
        rows_.replace(index, row);
    }

    /// Removes rows matching a predicate by rebuilding all flat ranges in dense order.
    /// @tparam Predicate Callable accepting a const owning field observation.
    /// @param predicate Returns true for rows to discard.
    /// @return No value; every retained row receives fresh compact arena ranges.
    /// @sideeffects Allocates a replacement table before releasing this table's previous resident or mapped storage.
    template <typename Predicate>
    void erase_if(Predicate predicate) {
        SemanticFieldObservationTable replacement;
        replacement.reserve(size());
        for (const auto& row : *this)
            if (!predicate(row))
                replacement.push_back(row);
        *this = std::move(replacement);
    }

    /// Releases every resident or externally backed row and payload segment.
    /// @return No value; the table becomes empty and ready for construction.
    void clear() noexcept {
        rows_.clear();
        bit_mappings_.clear();
        address_terms_.clear();
        text_bytes_.clear();
    }

    /// Exposes the fixed row segment to the service-owned spill writer.
    /// @return Mutable row segment; callers may only bind it as part of an atomic multi-segment spill.
    [[nodiscard]] SemanticRowTable<SemanticFieldObservationRow>& row_segment() noexcept { return rows_; }

    /// Exposes the flat bit-map segment to the service-owned spill writer.
    /// @return Mutable bit-map segment paired with the same owner as the fixed rows.
    [[nodiscard]] SemanticRowTable<SemanticBitRangeMapping>& bit_mapping_segment() noexcept { return bit_mappings_; }

    /// Exposes the flat affine-term segment to the service-owned spill writer.
    /// @return Mutable address-term segment paired with the same owner as the fixed rows.
    [[nodiscard]] SemanticRowTable<SemanticAddressIndexTerm>& address_term_segment() noexcept { return address_terms_; }

    /// Exposes the flat UTF-8 text segment to the service-owned spill writer.
    /// @return Mutable text-byte segment paired with the same owner as the fixed rows.
    [[nodiscard]] SemanticRowTable<char>& text_segment() noexcept { return text_bytes_; }

private:
    /// Converts a flat arena start into its fixed-width row handle.
    /// @param size Current arena row count.
    /// @return Checked 32-bit offset.
    /// @errors Throws std::length_error when the handle space is exhausted.
    [[nodiscard]] static std::uint32_t checked_offset(std::size_t size) {
        return checked_count(size);
    }

    /// Converts a payload length into its fixed-width row count.
    /// @param size Payload element count.
    /// @return Checked 32-bit count.
    /// @errors Throws std::length_error when the compact count cannot represent the payload.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t size) {
        if (size > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Semantic field payload exceeds the compact 32-bit arena range"};
        return static_cast<std::uint32_t>(size);
    }

    /// Returns a typed payload subrange without forming a pointer from an empty arena.
    /// @tparam Row Fixed-layout arena row type.
    /// @param table Arena containing the requested payload.
    /// @param offset First payload row.
    /// @param count Number of payload rows.
    /// @return Empty or bounded read-only span into the arena.
    template <typename Row>
    [[nodiscard]] static std::span<const Row> arena_range(const SemanticRowTable<Row>& table,
                                                          std::uint32_t offset, std::uint32_t count) noexcept {
        if (count == 0U)
            return {};
        return std::span<const Row>{table.data() + offset, static_cast<std::size_t>(count)};
    }

    /// Appends text bytes without per-observation heap allocations.
    /// @param text Text to preserve exactly as UTF-8 bytes.
    /// @param offset Receives the first byte offset in the flat text arena.
    /// @param count Receives the encoded byte length.
    /// @return No value; empty strings use a zero-length range.
    /// @errors Throws std::length_error when the flat text arena range exceeds 32-bit handles.
    void append_text(std::string_view text, std::uint32_t& offset, std::uint32_t& count) {
        offset = checked_offset(text_bytes_.size());
        count = checked_count(text.size());
        text_bytes_.append_range(text.begin(), text.end());
    }

    /// Returns a view over an arena string while avoiding null-pointer arithmetic for empty strings.
    /// @param offset First byte of the string.
    /// @param count Encoded byte length.
    /// @return Empty view or the exact stored byte sequence.
    [[nodiscard]] std::string_view view_text(std::uint32_t offset, std::uint32_t count) const noexcept {
        return count == 0U ? std::string_view{}
                           : std::string_view{text_bytes_.data() + offset, static_cast<std::size_t>(count)};
    }

    /// Reconstructs an owning string from its flat arena range.
    /// @param offset First byte of the string.
    /// @param count Encoded byte length.
    /// @return Copy of the exact text payload.
    [[nodiscard]] std::string copy_text(std::uint32_t offset, std::uint32_t count) const {
        const auto view = view_text(offset, count);
        return std::string{view};
    }

    /// Fixed-size semantic field coordinates and provenance handles.
    SemanticRowTable<SemanticFieldObservationRow> rows_;
    /// Flat value-to-memory range mappings shared by all field rows.
    SemanticRowTable<SemanticBitRangeMapping> bit_mappings_;
    /// Flat affine address-index terms shared by all field rows.
    SemanticRowTable<SemanticAddressIndexTerm> address_terms_;
    /// Flat guard and client-hypothesis UTF-8 bytes addressed by row ranges.
    SemanticRowTable<char> text_bytes_;
};

/// Classifies the address overlap between two machine-observed memory ranges.
enum class SemanticMemoryAliasKind : std::uint8_t {
    /// Complete address evidence proves that the two byte ranges are disjoint.
    no_alias,
    /// Both accesses name the same exact byte range under a closed address interpretation.
    must_alias,
    /// Exact coordinates prove overlap, while access widths or starting positions differ.
    must_overlap,
    /// Available points-to or symbolic-index alternatives allow overlap but do not prove it.
    may_alias,
    /// The available model cannot decide whether the ranges overlap.
    unknown,
};

/// Maps one proven shared memory fragment into each access's byte/bit coordinate system.
struct SemanticMemoryBitMapping final {
    /// Inclusive first bit in the left access value's address-ordered physical byte container.
    std::uint64_t left_begin_bit{};
    /// Exclusive end bit in the left access value's address-ordered physical byte container.
    std::uint64_t left_end_bit{};
    /// Inclusive first bit in the right access value's address-ordered physical byte container.
    std::uint64_t right_begin_bit{};
    /// Exclusive end bit in the right access value's address-ordered physical byte container.
    std::uint64_t right_end_bit{};

    /// Compares both side mappings for one common memory fragment.
    friend bool operator==(const SemanticMemoryBitMapping&, const SemanticMemoryBitMapping&) = default;
};

/// Returns the evidence-backed overlap classification for two field-access rows.
struct SemanticMemoryAliasResult final {
    /// Field observation index on the left side of the query.
    std::uint32_t left_field_index{};
    /// Field observation index on the right side of the query.
    std::uint32_t right_field_index{};
    /// Conservative relation between the represented physical memory ranges.
    SemanticMemoryAliasKind kind{SemanticMemoryAliasKind::unknown};
    /// Exact shared fragment mapping when both physical coordinates are known.
    std::optional<SemanticMemoryBitMapping> overlap_bits;
    /// True when no unresolved target, address expression, or owner route can change the classification.
    bool complete{};
    /// Stable reason code explaining exact, possible, or unresolved alias reasoning.
    std::string reason;

    /// Compares the queried field pair, overlap mapping, completeness, and explanation category.
    friend bool operator==(const SemanticMemoryAliasResult&, const SemanticMemoryAliasResult&) = default;
};

/// Links one caller-side guard operand to the exact caller object base used by a callee memory-state route.
struct SemanticMemoryGuardFieldBinding final {
    /// Index of the disjunctive guard route containing the selected predicate.
    std::uint32_t guard_alternative_index{};
    /// Index of the typed predicate within that guard route.
    std::uint32_t predicate_index{};
    /// True when the memory field supplies the predicate's left operand; false selects its right operand.
    bool is_left_operand{};
    /// Caller-local field observation whose loaded value is compared by the selected predicate operand.
    std::uint32_t field_observation_index{};
    /// Caller-local object root whose exact storage equals this route's caller memory base.
    std::uint32_t object_base_root_occurrence{};
    /// Exact call_argument relation corroborating the base projection when Global DFG materialized one.
    std::optional<std::uint32_t> object_argument_relation_index;

    /// Compares the guard predicate, caller object root, field observation, and optional ABI proof as one projection.
    friend bool operator==(const SemanticMemoryGuardFieldBinding&,
                           const SemanticMemoryGuardFieldBinding&) = default;
};

/// Describes one caller-to-callee hop used to reach a STORE that contributes to later current memory.
/// The row keeps memory-address substitution, typed caller guard context, and argument relations separate so clients
/// can inspect each scope without treating textual guards as proof or equating caller and callee values.
struct SemanticMemoryInvocationRoute final {
    /// Exact caller CALL occurrence for this hop, absent only when a stale resolver site cannot be rebound.
    std::optional<std::uint32_t> call_occurrence;
    /// Caller-side path predicate attached to this invocation by Global DFG.
    std::string guard{"unknown"};
    /// Typed local caller-CFG path context for this exact call operation, when rebound.
    /// The Global DFG invocation guard may also include value history and remains separate from this local path row.
    std::optional<std::uint32_t> caller_context_id;
    /// Exact source object-base storage when a full-width identity-preserving memory argument was resolved.
    std::optional<recode::core::StorageLocation> caller_memory_base;
    /// Caller-relative byte displacement of the queried memory range, when exact address arithmetic was resolved.
    std::optional<std::int64_t> caller_memory_offset;
    /// Exact destination argument/access-base storage paired with caller_memory_base.
    std::optional<recode::core::StorageLocation> callee_memory_base;
    /// Callee-relative byte displacement translated to the same queried memory address.
    std::optional<std::int64_t> callee_memory_offset;
    /// Exact full-width call-argument rows that bind the memory base across this hop; unrelated scalar/vector
    /// parameters are excluded even when they share the same call operation.
    std::vector<std::uint32_t> argument_relation_indexes;
    /// Caller-local field operands in this call's typed guard that are proven to belong to the passed memory object.
    /// These links preserve caller and callee scopes separately rather than rewriting caller SSA identities.
    std::vector<SemanticMemoryGuardFieldBinding> caller_guard_field_bindings;
    /// True when an exact full-width base-and-offset substitution exists, or when a direct leaf callee is proven to
    /// perform no writes.
    bool binding_complete{};

    /// Compares the call identity, typed caller guard context, binding rows, and their completeness as one route hop.
    friend bool operator==(const SemanticMemoryInvocationRoute&, const SemanticMemoryInvocationRoute&) = default;
};

/// Retains one STORE source fragment that contributes bytes to a resolved memory alternative.
/// A memory result assembled from several STOREs contains one source row per STORE mapping; these rows collectively
/// describe the same path alternative and must never be interpreted as mutually exclusive values.
struct SemanticMemoryStateSourceFragment final {
    /// STORE operation that introduced this fragment in the represented memory version.
    std::uint32_t source_operation_occurrence{};
    /// SSA value consumed by the source STORE, preserved even when constant propagation supplies its bits.
    std::uint32_t value_occurrence{};
    /// Typed source-side CFG contexts compatible with this fragment; an empty list means they were unavailable.
    std::vector<std::uint32_t> context_ids;
    /// Exact source-value bit intervals mapped to portions of the later access's byte-addressed memory container.
    /// The union across every source fragment must cover the complete container for a complete fact.
    std::vector<SemanticMemoryValueBitMapping> source_bit_mappings;

    /// Compares source identity, compatible contexts, and every mapped source/destination bit interval.
    friend bool operator==(const SemanticMemoryStateSourceFragment&,
                           const SemanticMemoryStateSourceFragment&) = default;
};

/// Retains one concrete reaching memory-path alternative for a later access point.
struct SemanticMemoryStateAlternative final {
    /// Known zero-extended bits for the complete queried memory container; absent for nonconstant data.
    std::optional<std::uint64_t> constant_value;
    /// Guard returned by the bounded memory resolver for this complete memory path.
    std::string guard{"unknown"};
    /// Certainty of this path after alias, call, and control-flow effects were considered.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// STORE origins that collectively supply this path's memory bytes; each row keeps its own source and bit ranges.
    std::vector<SemanticMemoryStateSourceFragment> sources;
    /// Caller-to-callee rebase path for this memory result, outermost call first.
    std::vector<SemanticMemoryInvocationRoute> invocation_routes;
    /// False when a guard, base substitution, or no-write callee proof could not be durably rebound.
    bool invocation_routes_complete{};

    /// Compares the complete memory-path alternative, its source fragments, route, and certainty.
    friend bool operator==(const SemanticMemoryStateAlternative&, const SemanticMemoryStateAlternative&) = default;
};

/// Describes the current bytes or selected packed bits immediately before an object-field access.
struct SemanticMemoryStateFact final {
    /// Candidate object view whose relative memory is described by this state observation.
    std::uint32_t owner_group{};
    /// Signed object-relative byte displacement of the state bytes.
    std::int64_t byte_offset{};
    /// Exact byte width requested from Global DFG for the state value.
    std::uint32_t access_width_bytes{};
    /// Selected field bits within the byte-addressed access container, absent for a whole-container state query.
    std::optional<SemanticBitRange> logical_bits;
    /// Exact extracted-value to memory-container mappings for a packed/scattered field read at this access.
    std::vector<SemanticBitRangeMapping> bit_mappings;
    /// Field access operation occurrence whose pre-operation memory state is being described.
    std::uint32_t access_operation_occurrence{};
    /// Context retaining the historical branch route and any caller binding for this access.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Known reaching STORE alternatives; each keeps its source guard context separate from this access context.
    std::vector<SemanticMemoryStateAlternative> alternatives;
    /// False when a memory path, alias, call, or resolver budget can still provide another value. True means either
    /// every path agrees on one known constant or every alternative has an exact source-to-memory bit mapping for
    /// the selected byte or packed-bit range; distinct exact branch values remain separate alternatives.
    bool complete{};
    /// Strength of the current value set as a whole, separate from each reaching STORE route.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};

    /// Compares every memory coordinate, context, and reaching alternative.
    friend bool operator==(const SemanticMemoryStateFact&, const SemanticMemoryStateFact&) = default;
};

/// Fixed row for one current-memory observation; its nested path data is encoded in a generation-owned byte arena.
/// The arena is process-local spill data, while the public JSON snapshot remains the versioned portable format.
export struct SemanticMemoryStateFactRow final {
    /// Candidate object view whose relative memory is described by this observation.
    std::uint32_t owner_group{};
    /// Signed object-relative byte displacement of the observed container.
    std::int64_t byte_offset{};
    /// Exact byte width requested from Global DFG.
    std::uint32_t access_width_bytes{};
    /// Field access operation occurrence whose pre-operation memory state is described.
    std::uint32_t access_operation_occurrence{};
    /// Context retaining the historical branch route and caller binding.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// First byte in the flat nested-payload arena.
    std::uint32_t payload_offset{};
    /// Number of bytes in this row's nested payload.
    std::uint32_t payload_size{};
    /// Selected packed field bit interval when the query concerns a subrange of its container.
    SemanticBitRange logical_bits{};
    /// Aggregate certainty for the complete memory-state value set.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// Presence flags for optional logical range and path completeness.
    std::uint16_t flags{};
};
static_assert(std::is_trivially_copyable_v<SemanticMemoryStateFactRow>);

/// Stores complete memory-state observations without one heap allocation per nested alternative, source, or route.
/// Each row owns one bounded byte range containing exact bit mappings, reaching STORE fragments, path guards, and
/// caller-to-callee route provenance. Owning public facts are materialized at query boundaries; shared spill mapping
/// can back both fixed rows and payload bytes without retaining graph objects.
export class SemanticMemoryStateFactTable final {
private:
    /// Marks the optional logical range and value-set completeness in the fixed row.
    enum Flag : std::uint16_t {
        has_logical_bits = 1U << 0U,
        is_complete = 1U << 1U,
    };

    /// Builds one process-local payload before publishing its row and flat byte range.
    class PayloadEncoder final {
    public:
        /// Appends one trivially copyable scalar in the current process representation.
        /// @tparam Value Scalar or fixed coordinate type.
        /// @param value Value to encode.
        /// @return No value; bytes are appended in order.
        template <typename Value>
        void scalar(const Value& value) {
            static_assert(std::is_trivially_copyable_v<Value>);
            const auto* begin = reinterpret_cast<const char*>(&value);
            bytes_.insert(bytes_.end(), begin, begin + sizeof(Value));
        }

        /// Appends a length-prefixed UTF-8 string.
        /// @param value Exact string contents.
        /// @return No value; the string length and bytes are appended.
        /// @errors Throws std::length_error when the string exceeds compact 32-bit lengths.
        void string(std::string_view value) {
            scalar(checked_count(value.size()));
            bytes_.insert(bytes_.end(), value.begin(), value.end());
        }

        /// Encodes an optional trivially copyable scalar without a process pointer.
        /// @tparam Value Optional scalar type.
        /// @param value Optional value to encode.
        /// @return No value; a one-byte presence marker precedes present values.
        template <typename Value>
        void optional(const std::optional<Value>& value) {
            scalar(static_cast<std::uint8_t>(value.has_value()));
            if (value)
                scalar(*value);
        }

        /// Encodes a bounded sequence of trivially copyable values.
        /// @tparam Value Sequence element type.
        /// @param values Values to encode in source order.
        /// @return No value; the count and every value are appended.
        /// @errors Throws std::length_error when the sequence exceeds compact 32-bit lengths.
        template <typename Value>
        void sequence(std::span<const Value> values) {
            scalar(checked_count(values.size()));
            for (const auto& value : values)
                scalar(value);
        }

        /// Returns the bytes accumulated for the complete nested observation.
        /// @return Encoded payload owned by this encoder.
        [[nodiscard]] const std::vector<char>& bytes() const noexcept { return bytes_; }

    private:
        /// Converts a host size into a compact payload coordinate.
        /// @param size Size to represent.
        /// @return Exact 32-bit size.
        /// @errors Throws std::length_error when the size exceeds the compact format.
        [[nodiscard]] static std::uint32_t checked_count(std::size_t size) {
            if (size > std::numeric_limits<std::uint32_t>::max())
                throw std::length_error{"Semantic memory-state payload exceeds compact 32-bit lengths"};
            return static_cast<std::uint32_t>(size);
        }

        /// Temporary contiguous payload assembled before a fixed row becomes visible.
        std::vector<char> bytes_;
    };

    /// Reads one row's checked process-local payload without trusting offsets or lengths.
    class PayloadDecoder final {
    public:
        /// Creates a decoder over one row's exact arena range.
        /// @param bytes Bounded payload range owned by the parent fact table.
        explicit PayloadDecoder(std::span<const char> bytes) noexcept : bytes_{bytes} {}

        /// Reads one trivially copyable scalar from the bounded range.
        /// @tparam Value Scalar or fixed coordinate type.
        /// @return Decoded scalar.
        /// @errors Throws std::logic_error if the internally generated payload is truncated.
        template <typename Value>
        [[nodiscard]] Value scalar() {
            static_assert(std::is_trivially_copyable_v<Value>);
            require(sizeof(Value));
            Value value{};
            std::memcpy(&value, bytes_.data() + position_, sizeof(Value));
            position_ += sizeof(Value);
            return value;
        }

        /// Reads a length-prefixed UTF-8 string.
        /// @return Exact owned copy of the encoded string.
        /// @errors Throws std::logic_error if the string range exceeds this row's payload.
        [[nodiscard]] std::string string() {
            const auto count = scalar<std::uint32_t>();
            require(count);
            if (count == 0U)
                return {};
            std::string value{bytes_.data() + position_, static_cast<std::size_t>(count)};
            position_ += count;
            return value;
        }

        /// Reads a sequence of trivially copyable values.
        /// @tparam Value Sequence element type.
        /// @return Exact sequence in encoded order.
        /// @errors Throws std::logic_error for truncated or impossible counts.
        template <typename Value>
        [[nodiscard]] std::vector<Value> sequence() {
            const auto count = scalar<std::uint32_t>();
            if (count > remaining() / sizeof(Value))
                throw std::logic_error{"Semantic memory-state sequence exceeds its payload range"};
            std::vector<Value> values;
            values.reserve(count);
            for (std::uint32_t index = 0U; index < count; ++index)
                values.push_back(scalar<Value>());
            return values;
        }

        /// Reads a bounded sequence count whose entries are decoded structurally by the caller.
        /// @param minimum_bytes Smallest legal encoded entry size.
        /// @return Number of entries that can fit in the remaining range.
        /// @errors Throws std::logic_error for an impossible count.
        [[nodiscard]] std::uint32_t sequence_count(std::size_t minimum_bytes) {
            const auto count = scalar<std::uint32_t>();
            if (minimum_bytes == 0U || count > remaining() / minimum_bytes)
                throw std::logic_error{"Semantic memory-state record count exceeds its payload range"};
            return count;
        }

        /// Reads a presence marker for an optional scalar.
        /// @return True if a following value is encoded.
        /// @errors Throws std::logic_error for an invalid marker.
        [[nodiscard]] bool has_optional() {
            const auto present = scalar<std::uint8_t>();
            if (present > 1U)
                throw std::logic_error{"Semantic memory-state optional marker is invalid"};
            return present != 0U;
        }

        /// Reports whether the current field sequence consumed the entire payload.
        /// @return True when no encoded bytes remain.
        [[nodiscard]] bool exhausted() const noexcept { return position_ == bytes_.size(); }

    private:
        /// Ensures a requested field remains in this row's local payload.
        /// @param count Bytes needed for the next encoded value.
        /// @return No value.
        /// @errors Throws std::logic_error when the payload is truncated.
        void require(std::size_t count) const {
            if (count > remaining())
                throw std::logic_error{"Semantic memory-state payload is truncated"};
        }

        /// Returns bytes not yet consumed by this decoder.
        /// @return Remaining bounded byte count.
        [[nodiscard]] std::size_t remaining() const noexcept { return bytes_.size() - position_; }

        /// Exact byte range for a single fixed memory-state row.
        std::span<const char> bytes_;
        /// Next unread byte within the row-local range.
        std::size_t position_{};
    };

public:
    /// Owning value contract yielded by compatibility iteration.
    using value_type = SemanticMemoryStateFact;

    /// Creates an empty memory-state table ready for construction.
    SemanticMemoryStateFactTable() = default;

    /// Input iterator materializing one nested fact into cursor-local storage.
    class const_iterator final {
    public:
        /// Declares the owning value yielded by dereference.
        using value_type = SemanticMemoryStateFact;
        /// Difference type for standard range algorithms.
        using difference_type = std::ptrdiff_t;
        /// Dereference replaces this cursor's cached nested value.
        using iterator_concept = std::input_iterator_tag;
        /// Legacy category avoids promising stable references across dereferences.
        using iterator_category = std::input_iterator_tag;
        /// Reference to the latest value materialized by this cursor.
        using reference = const value_type&;
        /// Pointer to the latest value materialized by this cursor.
        using pointer = const value_type*;

        /// Creates a default cursor required by iterator concepts.
        const_iterator() = default;

        /// Creates a cursor at one dense row position.
        /// @param table Parent table retaining fixed rows and payload bytes.
        /// @param index Dense row position, including the one-past-end position.
        const_iterator(const SemanticMemoryStateFactTable* table, std::size_t index) noexcept
            : table_{table}, index_{index} {}

        /// Materializes the current nested fact once per cursor position.
        /// @return Full owning fact, stable across repeated dereferences until this cursor advances and is dereferenced again.
        reference operator*() const {
            if (!cached_valid_) {
                cached_row_ = table_->get(index_);
                cached_valid_ = true;
            }
            return cached_row_;
        }

        /// Provides pointer-style access to the latest materialized fact.
        /// @return Pointer stable across repeated field access until this cursor advances and is dereferenced again.
        pointer operator->() const { return &operator*(); }

        /// Advances to the following dense row.
        /// @return This cursor after advancement.
        const_iterator& operator++() noexcept { ++index_; cached_valid_ = false; return *this; }

        /// Advances while preserving the prior position.
        /// @return Cursor position from before advancement.
        const_iterator operator++(int) noexcept { auto previous = *this; ++*this; return previous; }

        /// Compares parent table identity and dense row position.
        /// @param left Cursor on the left side.
        /// @param right Cursor on the right side.
        /// @return True when both denote the same table row.
        friend bool operator==(const const_iterator& left, const const_iterator& right) noexcept {
            return left.table_ == right.table_ && left.index_ == right.index_;
        }

        /// Computes the dense row distance between two same-table cursors.
        /// @param left Cursor whose position is the minuend.
        /// @param right Cursor whose position is the subtrahend.
        /// @return Signed difference between row positions.
        friend difference_type operator-(const const_iterator& left, const const_iterator& right) noexcept {
            return static_cast<difference_type>(left.index_) - static_cast<difference_type>(right.index_);
        }

    private:
        /// Parent table that owns all payload ranges referenced by the row.
        const SemanticMemoryStateFactTable* table_{};
        /// Dense row position within the parent table.
        std::size_t index_{};
        /// Per-cursor owner replaced once at each newly dereferenced row position.
        mutable value_type cached_row_;
        /// Keeps nested vectors stable while clients inspect multiple fields at this cursor position.
        mutable bool cached_valid_{};
    };

    /// Copies resident segments or shares their immutable spill-mapping owner.
    /// @param other Source table whose canonical rows and payload ranges are copied or shared.
    SemanticMemoryStateFactTable(const SemanticMemoryStateFactTable& other) = default;

    /// Transfers resident or backed segments without per-fact allocations.
    /// @param other Source table whose segments are transferred.
    SemanticMemoryStateFactTable(SemanticMemoryStateFactTable&& other) noexcept = default;

    /// Replaces this table with a copy or shared immutable view of another generation.
    /// @param other Source table replacing this table.
    /// @return This table after replacement.
    SemanticMemoryStateFactTable& operator=(const SemanticMemoryStateFactTable& other) = default;

    /// Replaces this table by transferring another generation's fixed and payload segments.
    /// @param other Source table replacing this table.
    /// @return This table after transfer.
    SemanticMemoryStateFactTable& operator=(SemanticMemoryStateFactTable&& other) noexcept = default;

    /// Returns the number of dense memory-state facts.
    /// @return Row count.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether the table has any memory-state facts.
    /// @return True when no rows exist.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports whether fixed memory-state rows use shared backing.
    /// @return True when the row segment is mapped.
    [[nodiscard]] bool is_backed() const noexcept { return rows_.is_backed(); }

    /// Returns the total mapped row and payload bytes.
    /// @return Exact bytes backed by the shared spill mapping.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept {
        return static_cast<std::uint64_t>(rows_.backed_bytes()) + payload_bytes_.backed_bytes();
    }

    /// Returns resident capacity consumed by fixed rows and the nested payload arena.
    /// @return Capacity bytes excluding allocator metadata.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
        const auto row_capacity = rows_.capacity();
        if (row_capacity > maximum / sizeof(SemanticMemoryStateFactRow))
            return maximum;
        const auto row_bytes = static_cast<std::uint64_t>(row_capacity) * sizeof(SemanticMemoryStateFactRow);
        return payload_bytes_.capacity() > maximum - row_bytes
                   ? maximum
                   : row_bytes + static_cast<std::uint64_t>(payload_bytes_.capacity());
    }

    /// Reads one canonical fact by dense row position.
    /// @param index Dense row index.
    /// @return Independent owning fact reconstructed from the row payload.
    /// @errors Throws std::out_of_range for a missing row and std::logic_error for malformed internal bytes.
    [[nodiscard]] SemanticMemoryStateFact get(std::size_t index) const {
        const auto& row = rows_[index];
        const auto has = [&](Flag flag) { return (row.flags & static_cast<std::uint16_t>(flag)) != 0U; };
        SemanticMemoryStateFact fact;
        fact.owner_group = row.owner_group;
        fact.byte_offset = row.byte_offset;
        fact.access_width_bytes = row.access_width_bytes;
        if (has(has_logical_bits))
            fact.logical_bits = row.logical_bits;
        fact.access_operation_occurrence = row.access_operation_occurrence;
        fact.context_id = row.context_id;
        fact.complete = has(is_complete);
        fact.strength = row.strength;
        const auto payload = payload_range(row.payload_offset, row.payload_size);
        PayloadDecoder decoder{payload};
        if (decoder.scalar<std::uint8_t>() != 1U)
            throw std::logic_error{"Semantic memory-state payload version is unsupported"};
        fact.bit_mappings = read_field_mappings(decoder);
        const auto alternative_count = decoder.sequence_count(15U);
        fact.alternatives.reserve(alternative_count);
        for (std::uint32_t alternative_index = 0U; alternative_index < alternative_count;
             ++alternative_index)
            fact.alternatives.push_back(read_alternative(decoder));
        if (!decoder.exhausted())
            throw std::logic_error{"Semantic memory-state payload has trailing bytes"};
        return fact;
    }

    /// Reads one fact by dense index as an owning public value.
    /// @param index Dense row index.
    /// @return Full memory-state fact.
    [[nodiscard]] SemanticMemoryStateFact operator[](std::size_t index) const { return get(index); }

    /// Returns a cursor at the first memory-state row.
    /// @return Begin cursor.
    [[nodiscard]] const_iterator begin() const noexcept { return const_iterator{this, 0U}; }

    /// Returns a cursor one row past the final memory-state row.
    /// @return End cursor.
    [[nodiscard]] const_iterator end() const noexcept { return const_iterator{this, size()}; }

    /// Reserves fixed-row capacity before known construction batches.
    /// @param count Minimum row capacity.
    /// @return No value.
    void reserve(std::size_t count) { rows_.reserve(count); }

    /// Appends one owning fact by encoding every nested route into the shared byte arena.
    /// @param fact Source fact whose nested vectors and strings are encoded without retaining them.
    /// @return No value; the input row order is preserved.
    /// @errors Throws std::length_error if a compact payload offset exceeds its supported range.
    void push_back(const SemanticMemoryStateFact& fact) { append(fact); }

    /// Appends one movable owning fact using the same canonical encoding.
    /// @param fact Source fact whose nested data is encoded.
    /// @return No value; the input row order is preserved.
    /// @errors Throws std::length_error if a compact payload offset exceeds its supported range.
    void push_back(SemanticMemoryStateFact&& fact) { append(fact); }

    /// Appends a decoded batch and rebases its payload ranges into this generation.
    /// @param source Temporary table whose row ranges are local to its payload segment.
    /// @return No value; source is cleared after transfer.
    /// @errors Throws std::length_error when the combined compact payload exceeds 32-bit offsets.
    void append_from(SemanticMemoryStateFactTable& source) {
        if (this == &source || source.empty())
            return;
        if (empty() && payload_bytes_.empty()) {
            *this = std::move(source);
            return;
        }
        const auto row_base = checked_count(size());
        ensure_combined_count(row_base, source.size());
        const auto payload_base = checked_count(payload_bytes_.size());
        ensure_combined_count(payload_base, source.payload_bytes_.size());
        rows_.reserve_for_append(source.size());
        payload_bytes_.reserve_for_append(source.payload_bytes_.size());
        for (const auto& source_row : source.rows_) {
            auto row = source_row;
            row.payload_offset += payload_base;
            rows_.push_back(row);
        }
        payload_bytes_.append_range(source.payload_bytes_.begin(), source.payload_bytes_.end());
        source.clear();
    }

    /// Replaces one fact while preserving its dense public row identity.
    /// @param index Dense row position to replace.
    /// @param fact New canonical fact.
    /// @return No value; prior payload bytes remain unreachable until the generation is rebuilt.
    /// @errors Throws std::out_of_range or std::length_error on invalid rows or arena overflow.
    void replace(std::size_t index, const SemanticMemoryStateFact& fact) {
        if (index >= size())
            throw std::out_of_range{"Semantic memory-state fact index is out of range"};
        auto row = encode_row(fact);
        row.payload_offset = checked_count(payload_bytes_.size());
        const auto encoded = encode_payload(fact);
        row.payload_size = checked_count(encoded.size());
        ensure_combined_count(row.payload_offset, encoded.size());
        payload_bytes_.reserve_for_append(encoded.size());
        append_payload(encoded);
        rows_.replace(index, row);
    }

    /// Removes all rows and payload bytes.
    /// @return No value; mapped backing ownership is released.
    void clear() noexcept { rows_.clear(); payload_bytes_.clear(); }

    /// Releases unused resident capacity only when the table is empty.
    /// @return No value; nonempty ranges keep their stable ownership.
    void release_empty_resident_capacity() noexcept {
        rows_.release_empty_resident_capacity();
        payload_bytes_.release_empty_resident_capacity();
    }

    /// Exposes fixed rows to the shared atomic spill writer.
    /// @return Mutable segment that the writer binds only with the payload segment.
    [[nodiscard]] auto& row_segment() noexcept { return rows_; }

    /// Exposes nested payload bytes to the shared atomic spill writer.
    /// @return Flat byte segment containing exact encoded path alternatives and provenance.
    [[nodiscard]] auto& payload_segment() noexcept { return payload_bytes_; }

    /// Compares canonical owning facts rather than allocator state or payload encoding offsets.
    /// @param left First fact table.
    /// @param right Second fact table.
    /// @return True when both contain the same ordered public facts.
    friend bool operator==(const SemanticMemoryStateFactTable& left,
                           const SemanticMemoryStateFactTable& right) {
        if (left.size() != right.size())
            return false;
        for (std::size_t index = 0U; index < left.size(); ++index)
            if (left.get(index) != right.get(index))
                return false;
        return true;
    }

private:
    /// Encodes one fact into its compact row header and one contiguous nested payload.
    /// @param fact Owning fact to encode.
    /// @return Fixed row whose payload offsets are filled when appended.
    [[nodiscard]] static SemanticMemoryStateFactRow encode_row(const SemanticMemoryStateFact& fact) {
        SemanticMemoryStateFactRow row;
        row.owner_group = fact.owner_group;
        row.byte_offset = fact.byte_offset;
        row.access_width_bytes = fact.access_width_bytes;
        row.access_operation_occurrence = fact.access_operation_occurrence;
        row.context_id = fact.context_id;
        row.strength = fact.strength;
        if (fact.logical_bits) {
            row.flags |= has_logical_bits;
            row.logical_bits = *fact.logical_bits;
        }
        if (fact.complete)
            row.flags |= is_complete;
        return row;
    }

    /// Encodes a complete fact payload before mutating resident table segments.
    /// @param fact Fact whose mappings, reaching alternatives, and invocation routes are preserved.
    /// @return Contiguous pointer-free payload bytes.
    [[nodiscard]] static std::vector<char> encode_payload(const SemanticMemoryStateFact& fact) {
        PayloadEncoder encoder;
        encoder.scalar(std::uint8_t{1U});
        write_field_mappings(encoder, fact.bit_mappings);
        encoder.scalar(checked_count(fact.alternatives.size()));
        for (const auto& alternative : fact.alternatives)
            write_alternative(encoder, alternative);
        return encoder.bytes();
    }

    /// Appends one encoded owning fact after reserving both rows and payload bytes.
    /// @param fact Fact whose nested data is appended.
    /// @return No value; the row becomes visible after its payload range has been stored.
    void append(const SemanticMemoryStateFact& fact) {
        auto row = encode_row(fact);
        row.payload_offset = checked_count(payload_bytes_.size());
        auto encoded = encode_payload(fact);
        row.payload_size = checked_count(encoded.size());
        ensure_combined_count(row.payload_offset, encoded.size());
        rows_.reserve_for_append(1U);
        payload_bytes_.reserve_for_append(encoded.size());
        append_payload(encoded);
        rows_.push_back(row);
    }

    /// Appends a prepared payload to the flat byte segment.
    /// @param bytes Complete payload range for one fact.
    /// @return No value; byte order remains canonical.
    void append_payload(std::span<const char> bytes) {
        payload_bytes_.append_range(bytes.begin(), bytes.end());
    }

    /// Converts a host size into an exact 32-bit arena coordinate.
    /// @param size Size to represent.
    /// @return Exact compact coordinate.
    /// @errors Throws std::length_error when the size exceeds 32-bit handles.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t size) {
        if (size > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Semantic memory-state payload exceeds compact 32-bit handles"};
        return static_cast<std::uint32_t>(size);
    }

    /// Verifies that existing and appended payload lengths fit one compact range.
    /// @param base Existing arena length.
    /// @param additional Appended byte count.
    /// @return No value when the combined range is representable.
    /// @errors Throws std::length_error on compact-offset overflow.
    static void ensure_combined_count(std::uint32_t base, std::size_t additional) {
        if (additional > std::numeric_limits<std::uint32_t>::max() - base)
            throw std::length_error{"Combined semantic memory-state payload exceeds compact handles"};
    }

    /// Returns an exact row-local payload span without forming a pointer for an empty range.
    /// @param offset First byte of the row payload.
    /// @param count Payload byte count.
    /// @return Bounded read-only byte range.
    [[nodiscard]] std::span<const char> payload_range(std::uint32_t offset, std::uint32_t count) const {
        if (static_cast<std::uint64_t>(offset) + count > payload_bytes_.size())
            throw std::logic_error{"Semantic memory-state payload handle exceeds its backing arena"};
        if (count == 0U)
            return {};
        return {payload_bytes_.data() + offset, static_cast<std::size_t>(count)};
    }

    /// Writes each packed field mapping as its four exact half-open coordinates.
    /// @param encoder Payload builder.
    /// @param mappings Value-to-memory mappings to retain in source order.
    /// @return No value.
    static void write_field_mappings(PayloadEncoder& encoder,
                                     std::span<const SemanticBitRangeMapping> mappings) {
        encoder.scalar(checked_count(mappings.size()));
        for (const auto& mapping : mappings) {
            encoder.scalar(mapping.value_bits.begin_bit);
            encoder.scalar(mapping.value_bits.end_bit);
            encoder.scalar(mapping.memory_bits.begin_bit);
            encoder.scalar(mapping.memory_bits.end_bit);
        }
    }

    /// Reads packed field mappings while preserving exact value and container coordinates.
    /// @param decoder Bounded row-payload decoder.
    /// @return Mapping rows in their original order.
    [[nodiscard]] static std::vector<SemanticBitRangeMapping> read_field_mappings(PayloadDecoder& decoder) {
        const auto count = decoder.sequence_count(sizeof(std::uint32_t) * 4U);
        std::vector<SemanticBitRangeMapping> mappings;
        mappings.reserve(count);
        for (std::uint32_t index = 0U; index < count; ++index)
            mappings.push_back({{decoder.scalar<std::uint32_t>(), decoder.scalar<std::uint32_t>()},
                                {decoder.scalar<std::uint32_t>(), decoder.scalar<std::uint32_t>()}});
        return mappings;
    }

    /// Writes a memory value mapping as source-value and destination-container bit coordinates.
    /// @param encoder Payload builder.
    /// @param mapping Exact mapping to preserve.
    /// @return No value.
    static void write_memory_mapping(PayloadEncoder& encoder, const SemanticMemoryValueBitMapping& mapping) {
        encoder.scalar(mapping.source_value_bits.begin_bit);
        encoder.scalar(mapping.source_value_bits.end_bit);
        encoder.scalar(mapping.memory_bits.begin_bit);
        encoder.scalar(mapping.memory_bits.end_bit);
    }

    /// Reads one exact STORE-source bit mapping.
    /// @param decoder Bounded row-payload decoder.
    /// @return Exact source-to-memory mapping.
    [[nodiscard]] static SemanticMemoryValueBitMapping read_memory_mapping(PayloadDecoder& decoder) {
        return {{decoder.scalar<std::uint32_t>(), decoder.scalar<std::uint32_t>()},
                {decoder.scalar<std::uint32_t>(), decoder.scalar<std::uint32_t>()}};
    }

    /// Writes one reaching STORE fragment and its source-side CFG contexts.
    /// @param encoder Payload builder.
    /// @param source STORE fragment retaining the value and exact bit mappings.
    /// @return No value.
    static void write_source(PayloadEncoder& encoder, const SemanticMemoryStateSourceFragment& source) {
        encoder.scalar(source.source_operation_occurrence);
        encoder.scalar(source.value_occurrence);
        encoder.sequence<std::uint32_t>(source.context_ids);
        encoder.scalar(checked_count(source.source_bit_mappings.size()));
        for (const auto& mapping : source.source_bit_mappings)
            write_memory_mapping(encoder, mapping);
    }

    /// Reads one reaching STORE fragment without merging its context with the LOAD path.
    /// @param decoder Bounded row-payload decoder.
    /// @return Reconstructed source fragment.
    [[nodiscard]] static SemanticMemoryStateSourceFragment read_source(PayloadDecoder& decoder) {
        SemanticMemoryStateSourceFragment source;
        source.source_operation_occurrence = decoder.scalar<std::uint32_t>();
        source.value_occurrence = decoder.scalar<std::uint32_t>();
        source.context_ids = decoder.sequence<std::uint32_t>();
        const auto mapping_count = decoder.sequence_count(sizeof(std::uint32_t) * 4U);
        source.source_bit_mappings.reserve(mapping_count);
        for (std::uint32_t index = 0U; index < mapping_count; ++index)
            source.source_bit_mappings.push_back(read_memory_mapping(decoder));
        return source;
    }

    /// Writes a storage location using its stable address-space name, offset, and byte width.
    /// @param encoder Payload builder.
    /// @param location Storage location to preserve.
    /// @return No value.
    static void write_storage(PayloadEncoder& encoder, const recode::core::StorageLocation& location) {
        encoder.string(location.space.name());
        encoder.scalar(location.offset);
        encoder.scalar(location.size);
    }

    /// Reads an optional address-space storage location.
    /// @param decoder Bounded row-payload decoder.
    /// @return Exact storage location when present.
    [[nodiscard]] static std::optional<recode::core::StorageLocation> read_storage(PayloadDecoder& decoder) {
        if (!decoder.has_optional())
            return std::nullopt;
        auto space = decoder.string();
        const auto offset = decoder.scalar<std::uint64_t>();
        const auto size = decoder.scalar<std::uint32_t>();
        return recode::core::StorageLocation{std::move(space), offset, size};
    }

    /// Writes one caller-side memory invocation hop and its exact field-guard bindings.
    /// @param encoder Payload builder.
    /// @param route Caller-to-callee address and predicate provenance.
    /// @return No value.
    static void write_route(PayloadEncoder& encoder, const SemanticMemoryInvocationRoute& route) {
        encoder.optional(route.call_occurrence);
        encoder.string(route.guard);
        encoder.optional(route.caller_context_id);
        encoder.scalar(static_cast<std::uint8_t>(route.caller_memory_base.has_value()));
        if (route.caller_memory_base)
            write_storage(encoder, *route.caller_memory_base);
        encoder.optional(route.caller_memory_offset);
        encoder.scalar(static_cast<std::uint8_t>(route.callee_memory_base.has_value()));
        if (route.callee_memory_base)
            write_storage(encoder, *route.callee_memory_base);
        encoder.optional(route.callee_memory_offset);
        encoder.sequence<std::uint32_t>(route.argument_relation_indexes);
        encoder.scalar(checked_count(route.caller_guard_field_bindings.size()));
        for (const auto& binding : route.caller_guard_field_bindings) {
            encoder.scalar(binding.guard_alternative_index);
            encoder.scalar(binding.predicate_index);
            encoder.scalar(static_cast<std::uint8_t>(binding.is_left_operand));
            encoder.scalar(binding.field_observation_index);
            encoder.scalar(binding.object_base_root_occurrence);
            encoder.optional(binding.object_argument_relation_index);
        }
        encoder.scalar(static_cast<std::uint8_t>(route.binding_complete));
    }

    /// Reads one caller-to-callee route, keeping caller guard and address bindings independent.
    /// @param decoder Bounded row-payload decoder.
    /// @return Reconstructed route hop.
    [[nodiscard]] static SemanticMemoryInvocationRoute read_route(PayloadDecoder& decoder) {
        SemanticMemoryInvocationRoute route;
        if (decoder.has_optional())
            route.call_occurrence = decoder.scalar<std::uint32_t>();
        route.guard = decoder.string();
        if (decoder.has_optional())
            route.caller_context_id = decoder.scalar<std::uint32_t>();
        route.caller_memory_base = read_storage(decoder);
        if (decoder.has_optional())
            route.caller_memory_offset = decoder.scalar<std::int64_t>();
        route.callee_memory_base = read_storage(decoder);
        if (decoder.has_optional())
            route.callee_memory_offset = decoder.scalar<std::int64_t>();
        route.argument_relation_indexes = decoder.sequence<std::uint32_t>();
        const auto binding_count = decoder.sequence_count(sizeof(std::uint32_t) * 5U + 2U);
        route.caller_guard_field_bindings.reserve(binding_count);
        for (std::uint32_t index = 0U; index < binding_count; ++index) {
            SemanticMemoryGuardFieldBinding binding;
            binding.guard_alternative_index = decoder.scalar<std::uint32_t>();
            binding.predicate_index = decoder.scalar<std::uint32_t>();
            const auto is_left = decoder.scalar<std::uint8_t>();
            if (is_left > 1U)
                throw std::logic_error{"Semantic memory-state guard binding marker is invalid"};
            binding.is_left_operand = is_left != 0U;
            binding.field_observation_index = decoder.scalar<std::uint32_t>();
            binding.object_base_root_occurrence = decoder.scalar<std::uint32_t>();
            if (decoder.has_optional())
                binding.object_argument_relation_index = decoder.scalar<std::uint32_t>();
            route.caller_guard_field_bindings.push_back(binding);
        }
        const auto complete = decoder.scalar<std::uint8_t>();
        if (complete > 1U)
            throw std::logic_error{"Semantic memory-state route completeness marker is invalid"};
        route.binding_complete = complete != 0U;
        return route;
    }

    /// Writes one complete reaching-path alternative without collapsing disjunctive routes.
    /// @param encoder Payload builder.
    /// @param alternative One independent memory path.
    /// @return No value.
    static void write_alternative(PayloadEncoder& encoder, const SemanticMemoryStateAlternative& alternative) {
        encoder.optional(alternative.constant_value);
        encoder.string(alternative.guard);
        encoder.scalar(std::to_underlying(alternative.strength));
        encoder.scalar(checked_count(alternative.sources.size()));
        for (const auto& source : alternative.sources)
            write_source(encoder, source);
        encoder.scalar(checked_count(alternative.invocation_routes.size()));
        for (const auto& route : alternative.invocation_routes)
            write_route(encoder, route);
        encoder.scalar(static_cast<std::uint8_t>(alternative.invocation_routes_complete));
    }

    /// Reads one complete reaching-path alternative, including all source fragments and call hops.
    /// @param decoder Bounded row-payload decoder.
    /// @return Reconstructed path alternative.
    [[nodiscard]] static SemanticMemoryStateAlternative read_alternative(PayloadDecoder& decoder) {
        SemanticMemoryStateAlternative alternative;
        if (decoder.has_optional())
            alternative.constant_value = decoder.scalar<std::uint64_t>();
        alternative.guard = decoder.string();
        const auto strength = decoder.scalar<std::underlying_type_t<SemanticEvidenceStrength>>();
        if (strength > std::to_underlying(SemanticEvidenceStrength::unknown))
            throw std::logic_error{"Semantic memory-state strength code is invalid"};
        alternative.strength = static_cast<SemanticEvidenceStrength>(strength);
        const auto source_count = decoder.sequence_count(sizeof(std::uint32_t) * 2U + sizeof(std::uint32_t));
        alternative.sources.reserve(source_count);
        for (std::uint32_t index = 0U; index < source_count; ++index)
            alternative.sources.push_back(read_source(decoder));
        const auto route_count = decoder.sequence_count(sizeof(std::uint8_t));
        alternative.invocation_routes.reserve(route_count);
        for (std::uint32_t index = 0U; index < route_count; ++index)
            alternative.invocation_routes.push_back(read_route(decoder));
        const auto complete = decoder.scalar<std::uint8_t>();
        if (complete > 1U)
            throw std::logic_error{"Semantic memory-state route-set completeness marker is invalid"};
        alternative.invocation_routes_complete = complete != 0U;
        return alternative;
    }

    /// Fixed-layout memory-state identity and payload-range handles.
    SemanticRowTable<SemanticMemoryStateFactRow> rows_;
    /// Flat process-local payload bytes for bit maps, alternatives, STOREs, guards, and call routes.
    SemanticRowTable<char> payload_bytes_;
};

/// Stores one branch-edge predicate atom after its operands have been mapped to durable model occurrences.
struct SemanticGuardPredicate final {
    /// Left operand occurrence, or the directly tested value for zero/nonzero predicates.
    std::uint32_t left_occurrence{};
    /// Right comparison operand, including a constant occurrence when the raw P-code supplied one.
    std::optional<std::uint32_t> right_occurrence;
    /// Boolean SSA occurrence consumed by the branch instruction.
    std::uint32_t branch_condition_occurrence{};
    /// Comparison operation occurrence, absent only for a direct truth test.
    std::optional<std::uint32_t> comparison_operation_occurrence;
    /// Function-local controller block that groups mutually exclusive outgoing edge atoms.
    GlobalDfgId alternative_group{};
    /// Exact function-local CFG edge that supplies this predicate atom.
    GlobalDfgId controlling_edge{};
    /// Effective comparison selected by this edge, including fallthrough and BOOL_NEGATE polarity.
    GlobalDfgPredicateOperator predicate{GlobalDfgPredicateOperator::nonzero};
    /// Evidence certainty for the exact machine edge and its bounded control-dependence mapping.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// Width of left_occurrence's compared value in bits, independent of its inferred source type.
    std::uint32_t left_width_bits{};
    /// Width of right_occurrence's compared value in bits, zero for a direct truth test.
    std::uint32_t right_width_bits{};
    /// Constant AND mask applied to the original left operand before comparison, when proven from Low P-code.
    std::optional<std::uint64_t> left_operand_mask;
    /// Constant AND mask applied to the original right operand before comparison, when proven from Low P-code.
    std::optional<std::uint64_t> right_operand_mask;
};

/// Preserves one route-specific conjunction of typed branch predicates from the local CFG.
struct SemanticGuardAlternative final {
    /// Typed predicates that must hold together on this one route to a guarded operation.
    std::vector<SemanticGuardPredicate> predicates;
    /// False when CFG widening, unresolved edges, or a route budget may have omitted a path.
    bool complete{true};
};

/// Stores one typed branch or caller fact without merging mutually exclusive execution alternatives.
struct SemanticContextFact final {
    /// Dense context identity shared by observations with this exact fact set.
    std::uint32_t id{};
    /// Subject occurrence whose value or object field is compared.
    std::optional<std::uint32_t> subject_occurrence;
    /// Machine guard as currently provided by the local Global DFG contract.
    std::string predicate;
    /// Evidence strength; unsupported or unrelated predicates remain unknown.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// Contexts from different callers are alternatives, not a conjunction.
    std::vector<std::uint32_t> alternative_contexts;
    /// Function index that scopes local SSA identities and CFG-edge identities in this context.
    std::uint32_t function_index{std::numeric_limits<std::uint32_t>::max()};
    /// Typed branch atoms retained per exact edge; equal alternative_group values are OR alternatives.
    std::vector<SemanticGuardPredicate> typed_predicates;
    /// Full local path formula: predicates within each row are conjunctive; rows are disjunctive alternatives.
    /// This is authoritative when present. `typed_predicates` remains a flattened index for legacy clients.
    std::vector<SemanticGuardAlternative> guard_alternatives;
};

/// Fixed descriptor for an interned context and its ranges in flat predicate and caller-context arenas.
export struct SemanticContextFactRow final {
    /// Dense context identity shared by every observation with this exact fact set.
    std::uint32_t id{};
    /// Subject occurrence, or UINT32_MAX when no value or object field is refined.
    std::uint32_t subject_occurrence{std::numeric_limits<std::uint32_t>::max()};
    /// UTF-8 presentation predicate byte range.
    std::uint32_t predicate_text_offset{};
    std::uint32_t predicate_text_size{};
    /// Disjunctive caller-context ID range.
    std::uint32_t alternative_context_offset{};
    std::uint32_t alternative_context_count{};
    /// Function-local namespace for SSA and CFG identities in the guard atoms.
    std::uint32_t function_index{std::numeric_limits<std::uint32_t>::max()};
    /// Flattened typed-predicate compatibility range.
    std::uint32_t typed_predicate_offset{};
    std::uint32_t typed_predicate_count{};
    /// Disjunctive guard-route descriptor range.
    std::uint32_t guard_alternative_offset{};
    std::uint32_t guard_alternative_count{};
    /// Certainty of the entire contextual interpretation.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
};
static_assert(std::is_trivially_copyable_v<SemanticContextFactRow>);

/// Fixed descriptor for one disjunctive route and its conjunctive predicate atoms.
export struct SemanticGuardAlternativeRow final {
    /// First route-specific predicate row.
    std::uint32_t predicate_offset{};
    /// Number of predicate atoms required together on this route.
    std::uint32_t predicate_count{};
    /// Zero when the route may omit paths; one when the route is complete.
    std::uint8_t complete{1U};
};
static_assert(std::is_trivially_copyable_v<SemanticGuardAlternativeRow>);

/// Non-owning route within one DNF context; atoms are conjunctive and routes are disjunctive.
export struct SemanticGuardAlternativeView final {
    /// Typed predicate atoms that must all hold on this route.
    std::span<const SemanticGuardPredicate> predicates;
    /// Whether the route covers every modeled path represented by its context.
    bool complete{};
};

/// Non-owning context read view for allocation-free internal scans over canonical flat arenas.
export class SemanticContextFactView final {
public:
    /// Dense stable context identity.
    std::uint32_t id{};
    /// Subject occurrence, or empty when the context is not scoped to one value.
    std::optional<std::uint32_t> subject_occurrence;
    /// Human-readable predicate retained for compatibility and reports.
    std::string_view predicate;
    /// Certainty of the entire contextual interpretation.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// Disjunctive caller-context identities, separate from local guard routes.
    std::span<const std::uint32_t> alternative_contexts;
    /// Function-local namespace for every SSA and CFG identity in the guard atoms.
    std::uint32_t function_index{std::numeric_limits<std::uint32_t>::max()};
    /// Flattened compatibility projection of all typed predicate atoms.
    std::span<const SemanticGuardPredicate> typed_predicates;
    /// Disjunctive route descriptors for the local guard formula.
    std::span<const SemanticGuardAlternativeRow> guard_routes;
    /// Full flat arena addressed by route descriptors; retained as a view, not copied per context.
    std::span<const SemanticGuardPredicate> guard_predicate_arena;

    /// Returns one route and its conjunction without materializing nested vectors.
    /// @param index Dense route index within this context.
    /// @return A non-owning predicate span and the route completeness bit.
    /// @errors Throws std::out_of_range for a missing route or std::logic_error for invalid arena coordinates.
    [[nodiscard]] SemanticGuardAlternativeView guard_alternative(std::size_t index) const {
        if (index >= guard_routes.size())
            throw std::out_of_range{"Semantic guard alternative index is out of range"};
        const auto& route = guard_routes[index];
        if (route.predicate_offset > guard_predicate_arena.size() ||
            route.predicate_count > guard_predicate_arena.size() - route.predicate_offset || route.complete > 1U)
            throw std::logic_error{"Semantic guard alternative points outside its flat arena"};
        return SemanticGuardAlternativeView{
            guard_predicate_arena.subspan(route.predicate_offset, route.predicate_count), route.complete != 0U};
    }
};

/// Stores interned contexts in fixed rows with flat caller, predicate, route, and string arenas.
/// The public owning context remains a compatibility value; immutable model storage avoids one heap allocation per
/// nested caller list or guard route and can share the service's bounded spill mapping.
export class SemanticContextFactTable final {
public:
    /// Public owning value yielded by indexed reads and compatibility iteration.
    using value_type = SemanticContextFact;

    /// Creates an empty context table ready for deterministic interning.
    SemanticContextFactTable() = default;

    /// Input iterator retaining one materialized owner until the cursor advances.
    class const_iterator final {
    public:
        /// Owning value returned by iterator dereference.
        using value_type = SemanticContextFact;
        /// Difference type used by standard range algorithms.
        using difference_type = std::ptrdiff_t;
        /// Cursor materializes one nested value for the current position.
        using iterator_concept = std::input_iterator_tag;
        /// Legacy category avoids promising stable nested references across increments.
        using iterator_category = std::input_iterator_tag;
        /// Reference to this cursor's current owner.
        using reference = const value_type&;
        /// Pointer to this cursor's current owner.
        using pointer = const value_type*;

        /// Creates an empty iterator required by standard range concepts.
        const_iterator() = default;

        /// Creates a cursor at one dense context row.
        /// @param table Parent table owning the fixed rows and flat arenas.
        /// @param index Dense row index, including the one-past-end position.
        const_iterator(const SemanticContextFactTable* table, std::size_t index) noexcept
            : table_{table}, index_{index} {}

        /// Materializes the current context once for this cursor position.
        /// @return Owner whose nested ranges remain stable until this cursor advances and is dereferenced again.
        reference operator*() const {
            if (!cached_valid_) {
                cached_row_ = table_->get(index_);
                cached_valid_ = true;
            }
            return cached_row_;
        }

        /// Provides pointer-style access to the current materialized context.
        /// @return Pointer valid until this cursor advances and is dereferenced again.
        pointer operator->() const { return &operator*(); }

        /// Advances to the next dense context row.
        /// @return This iterator after advancement.
        const_iterator& operator++() noexcept { ++index_; cached_valid_ = false; return *this; }

        /// Advances while returning the previous position.
        /// @return Cursor position before advancement.
        const_iterator operator++(int) noexcept { auto previous = *this; ++*this; return previous; }

        /// Compares parent-table identity and row position.
        /// @param left First iterator.
        /// @param right Second iterator.
        /// @return True when both iterators denote the same row.
        friend bool operator==(const_iterator left, const_iterator right) noexcept {
            return left.table_ == right.table_ && left.index_ == right.index_;
        }

    private:
        /// Parent table retaining every arena addressed by the current row.
        const SemanticContextFactTable* table_{};
        /// Dense row position in the parent table.
        std::size_t index_{};
        /// Cursor-owned nested value protecting references across repeated dereferences.
        mutable value_type cached_row_;
        /// Indicates that cached_row_ represents index_.
        mutable bool cached_valid_{};
    };

    /// Returns the dense context row count.
    /// @return Number of interned context facts.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether this table has no context facts.
    /// @return True when no context rows are present.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports whether the row segment is backed by the shared immutable spill mapping.
    /// @return True when fixed rows are externally backed.
    [[nodiscard]] bool is_backed() const noexcept { return rows_.is_backed(); }

    /// Returns mapped bytes across all nonempty context and guard segments.
    /// @return Exact externally backed row and arena bytes.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept {
        return static_cast<std::uint64_t>(rows_.backed_bytes()) + predicate_text_.backed_bytes() +
               alternative_contexts_.backed_bytes() + typed_predicates_.backed_bytes() +
               guard_alternatives_.backed_bytes() + guard_predicates_.backed_bytes();
    }

    /// Returns resident vector capacity across the fixed row and flat arena segments.
    /// @return Capacity bytes, excluding allocator metadata and vector object size.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        std::uint64_t total{};
        add_capacity(total, rows_);
        add_capacity(total, predicate_text_);
        add_capacity(total, alternative_contexts_);
        add_capacity(total, typed_predicates_);
        add_capacity(total, guard_alternatives_);
        add_capacity(total, guard_predicates_);
        return total;
    }

    /// Reads one context as an owning compatibility value.
    /// @param index Dense context row index.
    /// @return Full context with ordered alternatives and guard predicates reconstructed.
    /// @errors Throws std::out_of_range for a missing row or std::logic_error for an invalid arena range.
    [[nodiscard]] SemanticContextFact get(std::size_t index) const {
        const auto fact_view = view(index);
        SemanticContextFact context;
        context.id = fact_view.id;
        context.subject_occurrence = fact_view.subject_occurrence;
        context.predicate.assign(fact_view.predicate);
        context.strength = fact_view.strength;
        context.alternative_contexts.assign(fact_view.alternative_contexts.begin(),
                                            fact_view.alternative_contexts.end());
        context.function_index = fact_view.function_index;
        context.typed_predicates.assign(fact_view.typed_predicates.begin(), fact_view.typed_predicates.end());
        context.guard_alternatives.reserve(fact_view.guard_routes.size());
        for (std::size_t route_index = 0U; route_index < fact_view.guard_routes.size(); ++route_index) {
            const auto route_view = fact_view.guard_alternative(route_index);
            SemanticGuardAlternative route;
            route.complete = route_view.complete;
            route.predicates.assign(route_view.predicates.begin(), route_view.predicates.end());
            context.guard_alternatives.push_back(std::move(route));
        }
        return context;
    }

    /// Reads one context as spans and a string view over the canonical flat arenas.
    /// @param index Dense context row index.
    /// @return Non-owning view valid while this table generation remains alive and unchanged.
    /// @errors Throws std::out_of_range for a missing row or std::logic_error for an invalid arena range.
    [[nodiscard]] SemanticContextFactView view(std::size_t index) const {
        const auto& row = rows_[index];
        const auto predicate = range(predicate_text_, row.predicate_text_offset, row.predicate_text_size);
        SemanticContextFactView context;
        context.id = row.id;
        if (row.subject_occurrence != no_context)
            context.subject_occurrence = row.subject_occurrence;
        context.predicate = predicate.empty() ? std::string_view{} : std::string_view{predicate.data(), predicate.size()};
        context.strength = row.strength;
        context.alternative_contexts = range(alternative_contexts_, row.alternative_context_offset,
                                             row.alternative_context_count);
        context.function_index = row.function_index;
        context.typed_predicates = range(typed_predicates_, row.typed_predicate_offset,
                                         row.typed_predicate_count);
        context.guard_routes = range(guard_alternatives_, row.guard_alternative_offset,
                                     row.guard_alternative_count);
        context.guard_predicate_arena = std::span<const SemanticGuardPredicate>{
            guard_predicates_.data(), guard_predicates_.size()};
        return context;
    }

    /// Returns a full owning context by dense row index.
    /// @param index Dense context row index.
    /// @return Independent owning context value.
    [[nodiscard]] SemanticContextFact operator[](std::size_t index) const { return get(index); }

    /// Returns a cursor at the first context row.
    /// @return Begin iterator.
    [[nodiscard]] const_iterator begin() const noexcept { return {this, 0U}; }

    /// Returns a cursor one row beyond the final context.
    /// @return End iterator.
    [[nodiscard]] const_iterator end() const noexcept { return {this, size()}; }

    /// Reserves fixed descriptor capacity before deterministic context construction.
    /// @param count Minimum row capacity.
    /// @return No value.
    void reserve(std::size_t count) { rows_.reserve(count); }

    /// Appends one copied owner while flattening all nested arrays into table-owned arenas.
    /// @param context Owning context value to append in its original order.
    /// @return No value.
    /// @errors Throws std::length_error when a row or arena exceeds compact 32-bit coordinates.
    void push_back(const SemanticContextFact& context) { append(context); }

    /// Appends one moved owner while flattening all nested arrays into table-owned arenas.
    /// @param context Owning context value whose ranges are copied to flat storage.
    /// @return No value.
    /// @errors Throws std::length_error when a row or arena exceeds compact 32-bit coordinates.
    void push_back(SemanticContextFact&& context) { append(context); }

    /// Appends a decoded context batch and rebases every range into this generation.
    /// @param source Temporary table whose rows and arenas are transferred when resident or copied when mapped.
    /// @return No value; destination order remains before source order, and source is cleared after transfer.
    /// @errors Throws std::length_error when combined row or arena coordinates overflow.
    void append_from(SemanticContextFactTable& source) {
        if (this == &source || source.empty())
            return;
        if (empty() && all_arenas_empty()) {
            *this = std::move(source);
            return;
        }
        detach_all();
        ensure_range(checked_count(rows_.size()), source.rows_.size());
        const auto text_base = checked_count(predicate_text_.size());
        const auto caller_base = checked_count(alternative_contexts_.size());
        const auto typed_base = checked_count(typed_predicates_.size());
        const auto route_base = checked_count(guard_alternatives_.size());
        const auto route_predicate_base = checked_count(guard_predicates_.size());
        ensure_range(text_base, source.predicate_text_.size());
        ensure_range(caller_base, source.alternative_contexts_.size());
        ensure_range(typed_base, source.typed_predicates_.size());
        ensure_range(route_base, source.guard_alternatives_.size());
        ensure_range(route_predicate_base, source.guard_predicates_.size());
        rows_.reserve_for_append(source.rows_.size());
        predicate_text_.reserve_for_append(source.predicate_text_.size());
        alternative_contexts_.reserve_for_append(source.alternative_contexts_.size());
        typed_predicates_.reserve_for_append(source.typed_predicates_.size());
        guard_alternatives_.reserve_for_append(source.guard_alternatives_.size());
        guard_predicates_.reserve_for_append(source.guard_predicates_.size());
        for (auto row : source.rows_) {
            row.predicate_text_offset += text_base;
            row.alternative_context_offset += caller_base;
            row.typed_predicate_offset += typed_base;
            row.guard_alternative_offset += route_base;
            rows_.push_back(row);
        }
        for (auto route : source.guard_alternatives_) {
            route.predicate_offset += route_predicate_base;
            guard_alternatives_.push_back(route);
        }
        predicate_text_.append_range(source.predicate_text_.begin(), source.predicate_text_.end());
        alternative_contexts_.append_range(source.alternative_contexts_.begin(),
                                           source.alternative_contexts_.end());
        typed_predicates_.append_range(source.typed_predicates_.begin(), source.typed_predicates_.end());
        guard_alternatives_.append_range(source.guard_alternatives_.begin(), source.guard_alternatives_.end());
        guard_predicates_.append_range(source.guard_predicates_.begin(), source.guard_predicates_.end());
        source.clear();
    }

    /// Replaces a context by appending its new flat ranges and publishing its descriptor last.
    /// @param index Existing dense context row position.
    /// @param context Replacement owning value.
    /// @return No value; row identity and ordering remain unchanged.
    /// @errors Throws std::out_of_range or std::length_error for an invalid row or compact-range overflow.
    void replace(std::size_t index, const SemanticContextFact& context) {
        if (index >= size())
            throw std::out_of_range{"Semantic context index is out of range"};
        detach_all();
        const auto row = encode_and_append(context);
        rows_.replace(index, row);
    }

    /// Replaces only one rendered predicate, preserving all typed guard ranges.
    /// @param index Existing dense context row position.
    /// @param predicate New UTF-8 display text.
    /// @return No value; typed atoms and caller alternatives remain unchanged.
    /// @errors Throws std::out_of_range or std::length_error for an invalid row or text range.
    void replace_predicate(std::size_t index, std::string_view predicate) {
        if (index >= size())
            throw std::out_of_range{"Semantic context index is out of range"};
        detach_all();
        auto row = rows_[index];
        row.predicate_text_offset = checked_count(predicate_text_.size());
        row.predicate_text_size = checked_count(predicate.size());
        ensure_range(row.predicate_text_offset, predicate.size());
        predicate_text_.append_range(predicate.begin(), predicate.end());
        rows_.replace(index, row);
    }

    /// Replaces caller alternatives without materializing any other context fields.
    /// @param index Existing dense context row position.
    /// @param alternatives Disjunctive caller/context identities in source order.
    /// @return No value; caller alternatives remain separate from path guard formulas.
    /// @errors Throws std::out_of_range or std::length_error for an invalid row or compact-range overflow.
    void replace_alternative_contexts(std::size_t index, std::span<const std::uint32_t> alternatives) {
        if (index >= size())
            throw std::out_of_range{"Semantic context index is out of range"};
        detach_all();
        auto row = rows_[index];
        row.alternative_context_offset = checked_count(alternative_contexts_.size());
        row.alternative_context_count = checked_count(alternatives.size());
        ensure_range(row.alternative_context_offset, alternatives.size());
        alternative_contexts_.append_range(alternatives.begin(), alternatives.end());
        rows_.replace(index, row);
    }

    /// Removes all fixed rows and flat ranges.
    /// @return No value; shared spill owners are released by the cleared segments.
    void clear() noexcept {
        rows_.clear();
        predicate_text_.clear();
        alternative_contexts_.clear();
        typed_predicates_.clear();
        guard_alternatives_.clear();
        guard_predicates_.clear();
    }

    /// Releases unused resident capacity from empty table segments.
    /// @return No value; nonempty ranges retain stable addresses.
    void release_empty_resident_capacity() noexcept {
        rows_.release_empty_resident_capacity();
        predicate_text_.release_empty_resident_capacity();
        alternative_contexts_.release_empty_resident_capacity();
        typed_predicates_.release_empty_resident_capacity();
        guard_alternatives_.release_empty_resident_capacity();
        guard_predicates_.release_empty_resident_capacity();
    }

    /// Exposes fixed context rows to the bounded spill writer.
    /// @return Row segment bound together with nonempty arena segments.
    [[nodiscard]] auto& row_segment() noexcept { return rows_; }

    /// Exposes UTF-8 guard renderings to the bounded spill writer.
    /// @return Flat predicate-text segment.
    [[nodiscard]] auto& predicate_text_segment() noexcept { return predicate_text_; }

    /// Exposes caller-context IDs to the bounded spill writer.
    /// @return Flat disjunctive context-ID segment.
    [[nodiscard]] auto& alternative_context_segment() noexcept { return alternative_contexts_; }

    /// Exposes flattened typed guard atoms to the bounded spill writer.
    /// @return Fixed typed-predicate segment.
    [[nodiscard]] auto& typed_predicate_segment() noexcept { return typed_predicates_; }

    /// Exposes route descriptors to the bounded spill writer.
    /// @return Fixed guard-alternative segment.
    [[nodiscard]] auto& guard_alternative_segment() noexcept { return guard_alternatives_; }

    /// Exposes route-specific conjunctive guard atoms to the bounded spill writer.
    /// @return Fixed route-predicate segment.
    [[nodiscard]] auto& guard_predicate_segment() noexcept { return guard_predicates_; }

private:
    /// Sentinel representing an absent subject occurrence.
    static constexpr std::uint32_t no_context = std::numeric_limits<std::uint32_t>::max();

    /// Converts host counts to compact 32-bit arena coordinates.
    /// @param count Host byte or row count.
    /// @return Exact compact count.
    /// @errors Throws std::length_error when count exceeds UINT32_MAX.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Semantic context table exceeds compact 32-bit coordinates"};
        return static_cast<std::uint32_t>(count);
    }

    /// Checks an append against the compact address-space limit.
    /// @param offset First byte or row coordinate.
    /// @param count Appended byte or row count.
    /// @return No value.
    /// @errors Throws std::length_error when the combined range exceeds UINT32_MAX.
    static void ensure_range(std::uint32_t offset, std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max() - offset)
            throw std::length_error{"Semantic context range exceeds compact 32-bit coordinates"};
    }

    /// Encodes a complete owning context into its flat arenas and returns its fixed descriptor.
    /// @param context Context whose exact order and branch disjunctions must be preserved.
    /// @return Descriptor for the appended presentation and nested ranges.
    [[nodiscard]] SemanticContextFactRow encode_and_append(const SemanticContextFact& context) {
        SemanticContextFactRow row;
        row.id = context.id;
        row.subject_occurrence = context.subject_occurrence.value_or(no_context);
        row.predicate_text_offset = checked_count(predicate_text_.size());
        row.predicate_text_size = checked_count(context.predicate.size());
        row.alternative_context_offset = checked_count(alternative_contexts_.size());
        row.alternative_context_count = checked_count(context.alternative_contexts.size());
        row.function_index = context.function_index;
        row.typed_predicate_offset = checked_count(typed_predicates_.size());
        row.typed_predicate_count = checked_count(context.typed_predicates.size());
        row.guard_alternative_offset = checked_count(guard_alternatives_.size());
        row.guard_alternative_count = checked_count(context.guard_alternatives.size());
        row.strength = context.strength;
        ensure_range(row.predicate_text_offset, context.predicate.size());
        ensure_range(row.alternative_context_offset, context.alternative_contexts.size());
        ensure_range(row.typed_predicate_offset, context.typed_predicates.size());
        ensure_range(row.guard_alternative_offset, context.guard_alternatives.size());
        std::size_t route_predicate_count{};
        for (const auto& route : context.guard_alternatives) {
            if (route.predicates.size() > std::numeric_limits<std::size_t>::max() - route_predicate_count)
                throw std::length_error{"Semantic context predicate count overflows host size"};
            route_predicate_count += route.predicates.size();
        }
        auto route_predicate_offset = checked_count(guard_predicates_.size());
        ensure_range(route_predicate_offset, route_predicate_count);
        predicate_text_.reserve_for_append(context.predicate.size());
        alternative_contexts_.reserve_for_append(context.alternative_contexts.size());
        typed_predicates_.reserve_for_append(context.typed_predicates.size());
        guard_alternatives_.reserve_for_append(context.guard_alternatives.size());
        guard_predicates_.reserve_for_append(route_predicate_count);
        predicate_text_.append_range(context.predicate.begin(), context.predicate.end());
        alternative_contexts_.append_range(context.alternative_contexts.begin(), context.alternative_contexts.end());
        typed_predicates_.append_range(context.typed_predicates.begin(), context.typed_predicates.end());
        for (const auto& route : context.guard_alternatives) {
            const auto predicate_count = checked_count(route.predicates.size());
            guard_alternatives_.push_back(SemanticGuardAlternativeRow{
                route_predicate_offset, predicate_count, static_cast<std::uint8_t>(route.complete)});
            guard_predicates_.append_range(route.predicates.begin(), route.predicates.end());
            route_predicate_offset += predicate_count;
        }
        return row;
    }

    /// Appends a context and publishes its descriptor after all referenced ranges exist.
    /// @param context Owning value to flatten.
    /// @return No value.
    void append(const SemanticContextFact& context) {
        detach_all();
        ensure_range(checked_count(rows_.size()), 1U);
        rows_.reserve_for_append(1U);
        const auto row = encode_and_append(context);
        rows_.push_back(row);
    }

    /// Materializes every backed arena before a mutation changes any one segment.
    /// @return No value; all nonempty segment storage becomes resident and independently owned.
    void detach_all() {
        rows_.reserve(rows_.size());
        predicate_text_.reserve(predicate_text_.size());
        alternative_contexts_.reserve(alternative_contexts_.size());
        typed_predicates_.reserve(typed_predicates_.size());
        guard_alternatives_.reserve(guard_alternatives_.size());
        guard_predicates_.reserve(guard_predicates_.size());
    }

    /// Adds one segment's capacity bytes to a saturated aggregate.
    /// @tparam Table Semantic row-table segment type.
    /// @param total Accumulated capacity.
    /// @param table Segment whose resident row capacity is counted.
    /// @return No value; arithmetic overflow saturates at UINT64_MAX.
    template <typename Table>
    static void add_capacity(std::uint64_t& total, const Table& table) noexcept {
        using Row = typename Table::value_type;
        const auto capacity = static_cast<std::uint64_t>(table.capacity());
        if (capacity > std::numeric_limits<std::uint64_t>::max() / sizeof(Row)) {
            total = std::numeric_limits<std::uint64_t>::max();
            return;
        }
        const auto bytes = capacity * sizeof(Row);
        total = bytes > std::numeric_limits<std::uint64_t>::max() - total
            ? std::numeric_limits<std::uint64_t>::max() : total + bytes;
    }

    /// Returns a bounds-checked immutable view into a flat row segment.
    /// @tparam Value Segment row type.
    /// @param segment Flat table containing the requested rows.
    /// @param offset First row coordinate.
    /// @param count Number of requested rows.
    /// @return Exact subspan, or an empty span for count zero.
    /// @errors Throws std::logic_error when the range is outside the segment.
    template <typename Value>
    [[nodiscard]] static std::span<const Value> range(const SemanticRowTable<Value>& segment,
                                                       std::uint32_t offset, std::uint32_t count) {
        if (offset > segment.size() || count > segment.size() - offset)
            throw std::logic_error{"Semantic context range is outside its flat arena"};
        return count == 0U ? std::span<const Value>{}
                           : std::span<const Value>{segment.data() + offset, count};
    }

    /// Copies one checked UTF-8 range for the compatibility owner.
    /// @param offset First text byte.
    /// @param count Number of text bytes.
    /// @return Owned predicate text; empty when count is zero.
    /// @errors Throws std::logic_error when the text range is outside the arena.
    [[nodiscard]] std::string text_range(std::uint32_t offset, std::uint32_t count) const {
        const auto text = range(predicate_text_, offset, count);
        return count == 0U ? std::string{} : std::string{text.data(), text.size()};
    }

    /// Reports whether all nested arenas are empty for a direct generation transfer.
    /// @return True when no text, caller IDs, predicates, or route descriptors exist.
    [[nodiscard]] bool all_arenas_empty() const noexcept {
        return predicate_text_.empty() && alternative_contexts_.empty() && typed_predicates_.empty() &&
               guard_alternatives_.empty() && guard_predicates_.empty();
    }

    /// Dense fixed context descriptors.
    SemanticRowTable<SemanticContextFactRow> rows_;
    /// Flat UTF-8 presentation predicates.
    SemanticRowTable<char> predicate_text_;
    /// Flat disjunctive caller-context identities.
    SemanticRowTable<std::uint32_t> alternative_contexts_;
    /// Flat legacy-compatible typed guard atoms.
    SemanticRowTable<SemanticGuardPredicate> typed_predicates_;
    /// Flat disjunctive route descriptors.
    SemanticRowTable<SemanticGuardAlternativeRow> guard_alternatives_;
    /// Flat conjunctive route-specific guard atoms.
    SemanticRowTable<SemanticGuardPredicate> guard_predicates_;
};

/// Groups relation provenance occurrences that one original relation producer emitted together.
/// The grouping retains source facts without assigning AND/OR proof semantics before a rule-aware derivation contract
/// exists.
struct SemanticRelationSupportBundle final {
    /// Occurrences emitted together as provenance for one original relation row.
    std::vector<std::uint32_t> occurrences;

    /// Compares the exact grouped source occurrence sequence.
    friend bool operator==(const SemanticRelationSupportBundle&, const SemanticRelationSupportBundle&) = default;
};

/// Preserves one typed relation instance without conflating callsite alternatives or source support.
struct SemanticRelationFact final {
    /// Semantic relation category kept separate from exact machine-bit identity.
    SemanticRelationKind kind{SemanticRelationKind::computed_dependency};
    /// Source value/operation occurrence in semantic dependency direction.
    std::uint32_t source_occurrence{};
    /// Destination value/operation occurrence that depends on the source.
    std::uint32_t destination_occurrence{};
    /// Exact source bit interval when this relation maps a selected range.
    std::optional<SemanticBitRange> source_bits;
    /// Exact destination bit interval when this relation maps a selected range.
    std::optional<SemanticBitRange> destination_bits;
    /// Static callsite occurrence, exact PHI edge context, or supporting memory operation when applicable.
    std::optional<std::uint32_t> boundary_occurrence;
    /// Context row describing this invocation/guard alternative, or UINT32_MAX when unconditional.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Machine or solver support rows; separate rows remain OR alternatives.
    std::vector<std::uint32_t> support_occurrences;
    /// Must/may/hypothesis/unknown strength of this specific relation instance.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// Guard rendering retained from Global DFG until typed predicate expressions are exposed there.
    std::string guard{"true"};
    /// Transformation semantics retained separately from path certainty and range precision.
    SemanticTransformationKind transformation{SemanticTransformationKind::unspecified};
    /// Stable client hypothesis identity; empty means the relation was derived from machine facts.
    std::string user_hypothesis_id;
    /// Signed byte displacement for an address expression, or a byte-relative destination view for a subobject
    /// relation. A subobject relation describes an adjusted pointer view, not allocation identity or type equality.
    std::optional<std::int64_t> byte_displacement;
    /// Stable provider contract authorizing this opaque asynchronous callback edge; empty for other relations.
    std::string environment_contract_id;
    /// Original producer support groups retained without assigning proof-combination semantics when available.
    std::vector<SemanticRelationSupportBundle> support_bundles;
    /// False when a legacy snapshot retained only the union and the original producer grouping is unknowable.
    bool support_bundles_complete{true};
};

/// Fixed-layout semantic relation row; variable support and text payloads live in generation arenas.
/// The row contains no C++ ownership objects, so it can be copied into the bounded model mapping.
struct SemanticRelationFactRow final {
    /// Semantic relation category kept separate from exact machine-bit identity.
    SemanticRelationKind kind{SemanticRelationKind::computed_dependency};
    /// Source value/operation occurrence in semantic dependency direction.
    std::uint32_t source_occurrence{};
    /// Destination value/operation occurrence that depends on the source.
    std::uint32_t destination_occurrence{};
    /// Source half-open bit interval, when present.
    std::uint32_t source_begin_bit{};
    /// Exclusive end of the source bit interval.
    std::uint32_t source_end_bit{};
    /// Destination half-open bit interval, when present.
    std::uint32_t destination_begin_bit{};
    /// Exclusive end of the destination bit interval.
    std::uint32_t destination_end_bit{};
    /// Static boundary occurrence, or the invalid-index sentinel when absent.
    std::uint32_t boundary_occurrence{std::numeric_limits<std::uint32_t>::max()};
    /// Context row, or the invalid-index sentinel when unconditional.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// First support occurrence in the flat support arena.
    std::uint32_t support_offset{};
    /// Number of contiguous support occurrences beginning at support_offset.
    std::uint32_t support_count{};
    /// First descriptor in the flat support-bundle directory.
    std::uint32_t support_bundle_offset{};
    /// Number of original producer bundles retained for this canonical relation.
    std::uint32_t support_bundle_count{};
    /// First UTF-8 byte of the display guard in the shared relation text arena.
    std::uint32_t guard_offset{};
    /// Number of UTF-8 guard bytes.
    std::uint32_t guard_size{};
    /// Must/may/hypothesis/unknown strength of this relation instance.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// Transformation semantics retained separately from certainty and range precision.
    SemanticTransformationKind transformation{SemanticTransformationKind::unspecified};
    /// First UTF-8 byte of the client hypothesis identity.
    std::uint32_t hypothesis_offset{};
    /// Number of hypothesis identity bytes.
    std::uint32_t hypothesis_size{};
    /// First UTF-8 byte of the external environment contract identity.
    std::uint32_t environment_contract_offset{};
    /// Number of environment contract identity bytes.
    std::uint32_t environment_contract_size{};
    /// Signed address displacement when the relation describes an adjusted pointer view.
    std::int64_t byte_displacement{};
    /// Presence bits for optional ranges, boundary, and byte displacement.
    std::uint16_t flags{};
    /// Whether bundle grouping fully represents the producer rows that were canonicalized.
    std::uint8_t support_bundles_complete{1U};
};
static_assert(std::is_trivially_copyable_v<SemanticRelationFactRow>);

/// Fixed directory row for one producer-grouped relation support bundle.
struct SemanticRelationSupportBundleRow final {
    /// First occurrence handle in the flat bundle-occurrence arena.
    std::uint32_t occurrence_offset{};
    /// Number of occurrence handles belonging to this producer bundle.
    std::uint32_t occurrence_count{};
};
static_assert(std::is_trivially_copyable_v<SemanticRelationSupportBundleRow>);

/// Allocation-free read view over one relation row and its support/text arena ranges.
/// Its spans and string views are valid only while the parent table remains alive and unchanged.
struct SemanticRelationFactView final {
    /// Semantic relation category kept separate from exact machine-bit identity.
    SemanticRelationKind kind{SemanticRelationKind::computed_dependency};
    /// Source value/operation occurrence in semantic dependency direction.
    std::uint32_t source_occurrence{};
    /// Destination value/operation occurrence that depends on the source.
    std::uint32_t destination_occurrence{};
    /// Exact source bit interval when this relation maps selected bits.
    std::optional<SemanticBitRange> source_bits;
    /// Exact destination bit interval when this relation maps selected bits.
    std::optional<SemanticBitRange> destination_bits;
    /// Static callsite occurrence, PHI edge context, or supporting memory operation when applicable.
    std::optional<std::uint32_t> boundary_occurrence;
    /// Context row describing this invocation/guard alternative, or UINT32_MAX when unconditional.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Machine or solver support rows; separate rows remain OR alternatives.
    std::span<const std::uint32_t> support_occurrences;
    /// Original producer bundle directory for exact support-provenance grouping.
    std::span<const SemanticRelationSupportBundleRow> support_bundle_rows;
    /// Full flat occurrence arena addressed by support_bundle_rows.
    std::span<const std::uint32_t> support_bundle_occurrence_arena;
    /// False when a legacy snapshot retained only the support union, not its original grouping.
    bool support_bundles_complete{true};
    /// Must/may/hypothesis/unknown strength of this relation instance.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// Guard rendering retained from Global DFG until typed predicate expressions are exposed there.
    std::string_view guard{"true"};
    /// Transformation semantics retained separately from path certainty and range precision.
    SemanticTransformationKind transformation{SemanticTransformationKind::unspecified};
    /// Stable client hypothesis identity; empty means machine-derived relation.
    std::string_view user_hypothesis_id;
    /// Signed byte displacement for an address expression or rebased subobject view.
    std::optional<std::int64_t> byte_displacement;
    /// Stable provider contract authorizing an opaque asynchronous callback edge.
    std::string_view environment_contract_id;

    /// Reads one original producer bundle as a non-owning occurrence span.
    /// @param index Dense producer-bundle index within this relation.
    /// @return Source occurrence handles that were emitted together by the original relation producer.
    /// @errors Throws std::out_of_range when index is absent or std::logic_error for invalid arena coordinates.
    [[nodiscard]] std::span<const std::uint32_t> support_bundle(std::size_t index) const {
        if (index >= support_bundle_rows.size())
            throw std::out_of_range{"Semantic relation support-bundle index is out of range"};
        const auto& bundle = support_bundle_rows[index];
        if (bundle.occurrence_offset > support_bundle_occurrence_arena.size() ||
            bundle.occurrence_count > support_bundle_occurrence_arena.size() - bundle.occurrence_offset)
            throw std::logic_error{"Semantic relation support bundle points outside its flat arena"};
        return support_bundle_occurrence_arena.subspan(bundle.occurrence_offset, bundle.occurrence_count);
    }

    /// Reconstructs the owning public relation contract for pages and long-lived client values.
    /// @return Independent relation value with copied support rows and strings.
    [[nodiscard]] SemanticRelationFact to_value() const {
        SemanticRelationFact value;
        value.kind = kind;
        value.source_occurrence = source_occurrence;
        value.destination_occurrence = destination_occurrence;
        value.source_bits = source_bits;
        value.destination_bits = destination_bits;
        value.boundary_occurrence = boundary_occurrence;
        value.context_id = context_id;
        value.support_occurrences.assign(support_occurrences.begin(), support_occurrences.end());
        value.strength = strength;
        value.guard = std::string{guard};
        value.transformation = transformation;
        value.user_hypothesis_id = std::string{user_hypothesis_id};
        value.byte_displacement = byte_displacement;
        value.environment_contract_id = std::string{environment_contract_id};
        value.support_bundles_complete = support_bundles_complete;
        value.support_bundles.reserve(support_bundle_rows.size());
        for (std::size_t index = 0U; index < support_bundle_rows.size(); ++index) {
            const auto occurrences = support_bundle(index);
            value.support_bundles.push_back(SemanticRelationSupportBundle{
                std::vector<std::uint32_t>{occurrences.begin(), occurrences.end()}});
        }
        return value;
    }
};

/// Stores semantic relation facts as fixed rows plus flat support, bundle, and UTF-8 arenas.
/// Owning values remain available at query boundaries; hot index and snapshot scans can use non-owning views.
class SemanticRelationFactTable final {
private:
    /// Encodes optional scalar coordinates without embedding std::optional in mapped rows.
    enum Flag : std::uint16_t {
        has_source_bits = 1U << 0U,
        has_destination_bits = 1U << 1U,
        has_boundary = 1U << 2U,
        has_byte_displacement = 1U << 3U,
    };

public:
    /// Owning public contract materialized by compatibility iteration.
    using value_type = SemanticRelationFact;

    /// Input iterator that materializes one relation into a cursor-local owner cache.
    class const_iterator final {
    public:
        /// Declares the owning relation yielded by dereference.
        using value_type = SemanticRelationFact;
        /// Difference type for standard range algorithms.
        using difference_type = std::ptrdiff_t;
        /// Input category reflects that dereference replaces this cursor's cached row.
        using iterator_concept = std::input_iterator_tag;
        /// Legacy category avoids promising stable references across dereferences.
        using iterator_category = std::input_iterator_tag;
        /// Reference to this cursor's most recently materialized relation.
        using reference = const value_type&;
        /// Pointer to this cursor's most recently materialized relation.
        using pointer = const value_type*;

        /// Creates a default cursor required by C++ iterator concepts.
        const_iterator() = default;

        /// Creates a cursor at one dense relation row.
        /// @param table Parent table owning the row and its payload arenas.
        /// @param index Dense row position, including the one-past-end position.
        const_iterator(const SemanticRelationFactTable* table, std::size_t index) noexcept
            : table_{table}, index_{index} {}

        /// Materializes the current row into the cursor-local owner cache.
        /// @return Full relation value; the reference remains valid until this cursor is dereferenced again.
        reference operator*() const {
            cached_row_ = table_->get(index_);
            return cached_row_;
        }

        /// Provides pointer-style access to the most recently materialized row.
        /// @return Pointer valid until this cursor is dereferenced again.
        pointer operator->() const { return &operator*(); }

        /// Advances to the following dense relation row.
        /// @return This cursor after advancement.
        const_iterator& operator++() noexcept {
            ++index_;
            return *this;
        }

        /// Advances while preserving the prior cursor position as a value.
        /// @return Cursor position from before advancement.
        const_iterator operator++(int) noexcept {
            auto previous = *this;
            ++*this;
            return previous;
        }

        /// Compares table identity and dense position.
        /// @param left Cursor on the left side.
        /// @param right Cursor on the right side.
        /// @return True when both cursors denote the same row position.
        friend bool operator==(const const_iterator& left, const const_iterator& right) noexcept {
            return left.table_ == right.table_ && left.index_ == right.index_;
        }

        /// Computes the same-table dense relation row distance.
        /// @param left Cursor whose index is the minuend.
        /// @param right Cursor whose index is the subtrahend.
        /// @return Signed row count between positions.
        friend difference_type operator-(const const_iterator& left, const const_iterator& right) noexcept {
            return static_cast<difference_type>(left.index_) - static_cast<difference_type>(right.index_);
        }

    private:
        /// Parent table; cursors never extend model-generation lifetime.
        const SemanticRelationFactTable* table_{};
        /// Dense row position into the parent table.
        std::size_t index_{};
        /// Per-cursor compatibility owner replaced on dereference.
        mutable value_type cached_row_;
    };

    /// Creates an empty relation table ready for construction.
    SemanticRelationFactTable() = default;

    /// Copies resident arenas or shares the source generation's immutable mapping owner.
    /// @param other Source table whose rows and payload ranges are copied or shared.
    SemanticRelationFactTable(const SemanticRelationFactTable& other) = default;

    /// Replaces this table with a copy or shared immutable view of another generation.
    /// @param other Source table replacing this value.
    /// @return This table after replacement.
    SemanticRelationFactTable& operator=(const SemanticRelationFactTable& other) = default;

    /// Transfers fixed rows and flat payload arenas without nested per-relation allocations.
    /// @param other Source table whose storage is transferred.
    SemanticRelationFactTable(SemanticRelationFactTable&& other) noexcept = default;

    /// Replaces this table by transferring another table's rows and arenas.
    /// @param other Source table replacing this value.
    /// @return This table after replacement.
    SemanticRelationFactTable& operator=(SemanticRelationFactTable&& other) noexcept = default;

    /// Returns the dense relation row count.
    /// @return Number of canonical relation facts.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether the relation table contains no rows.
    /// @return True when there are no relation facts.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports whether fixed rows are supplied by an external immutable mapping.
    /// @return True when the fixed-row segment is backed.
    [[nodiscard]] bool is_backed() const noexcept { return rows_.is_backed(); }

    /// Reports row and payload bytes supplied by the shared spill mapping.
    /// @return Sum of canonical segment bytes, excluding alignment and file headers.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept {
        return rows_.backed_bytes() + support_occurrences_.backed_bytes() + support_bundle_rows_.backed_bytes() +
               support_bundle_occurrences_.backed_bytes() + text_bytes_.backed_bytes();
    }

    /// Reports resident vector capacity for the fixed rows and both flat arenas.
    /// @return Capacity bytes excluding allocator metadata.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        const auto multiply = [](std::size_t count, std::size_t width) {
            constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
            return count > maximum / width ? maximum : static_cast<std::uint64_t>(count) * width;
        };
        const auto add = [](std::uint64_t left, std::uint64_t right) {
            constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
            return right > maximum - left ? maximum : left + right;
        };
        auto total = add(multiply(rows_.capacity(), sizeof(SemanticRelationFactRow)),
                         multiply(support_occurrences_.capacity(), sizeof(std::uint32_t)));
        total = add(total, multiply(support_bundle_rows_.capacity(), sizeof(SemanticRelationSupportBundleRow)));
        total = add(total, multiply(support_bundle_occurrences_.capacity(), sizeof(std::uint32_t)));
        return add(total, multiply(text_bytes_.capacity(), sizeof(char)));
    }

    /// Returns an allocation-free range over every relation fact.
    /// @return Transform view whose row spans remain valid while this table is unchanged.
    [[nodiscard]] auto views() const {
        return std::views::iota(std::size_t{0U}, size()) |
               std::views::transform([this](std::size_t index) { return view(index); });
    }

    /// Reads one relation through non-owning support and string views.
    /// @param index Dense relation row index.
    /// @return Allocation-free view of its fixed row and arena ranges.
    /// @errors Throws std::out_of_range when index is absent.
    [[nodiscard]] SemanticRelationFactView view(std::size_t index) const {
        const auto& row = rows_[index];
        const auto has = [&](Flag flag) { return (row.flags & static_cast<std::uint16_t>(flag)) != 0U; };
        return SemanticRelationFactView{
            .kind = row.kind,
            .source_occurrence = row.source_occurrence,
            .destination_occurrence = row.destination_occurrence,
            .source_bits = has(has_source_bits)
                               ? std::optional<SemanticBitRange>{{row.source_begin_bit, row.source_end_bit}}
                               : std::nullopt,
            .destination_bits = has(has_destination_bits)
                                   ? std::optional<SemanticBitRange>{{row.destination_begin_bit,
                                                                      row.destination_end_bit}}
                                   : std::nullopt,
            .boundary_occurrence = has(has_boundary) ? std::optional<std::uint32_t>{row.boundary_occurrence}
                                                     : std::nullopt,
            .context_id = row.context_id,
            .support_occurrences = support_range(row.support_offset, row.support_count),
            .support_bundle_rows = support_bundle_range(row.support_bundle_offset, row.support_bundle_count),
            .support_bundle_occurrence_arena = std::span<const std::uint32_t>{
                support_bundle_occurrences_.data(), support_bundle_occurrences_.size()},
            .support_bundles_complete = row.support_bundles_complete != 0U,
            .strength = row.strength,
            .guard = view_text(row.guard_offset, row.guard_size),
            .transformation = row.transformation,
            .user_hypothesis_id = view_text(row.hypothesis_offset, row.hypothesis_size),
            .byte_displacement = has(has_byte_displacement)
                                     ? std::optional<std::int64_t>{row.byte_displacement}
                                     : std::nullopt,
            .environment_contract_id = view_text(row.environment_contract_offset,
                                                  row.environment_contract_size),
        };
    }

    /// Reads one relation through the owning public value contract.
    /// @param index Dense relation row index.
    /// @return Complete independent relation value.
    /// @errors Throws std::out_of_range when index is absent.
    [[nodiscard]] SemanticRelationFact get(std::size_t index) const { return view(index).to_value(); }

    /// Reads one relation by dense index as an owning value.
    /// @param index Dense relation row index.
    /// @return Complete independent relation value.
    [[nodiscard]] SemanticRelationFact operator[](std::size_t index) const { return get(index); }

    /// Returns a cursor positioned at the first relation row.
    /// @return Cursor at row zero.
    [[nodiscard]] const_iterator begin() const noexcept { return const_iterator{this, 0U}; }

    /// Returns a cursor positioned one row past the final relation.
    /// @return End cursor for this generation.
    [[nodiscard]] const_iterator end() const noexcept { return const_iterator{this, size()}; }

    /// Reserves fixed-row capacity before a known relation batch.
    /// @param count Minimum row capacity to reserve.
    /// @return No value.
    void reserve(std::size_t count) { rows_.reserve(count); }

    /// Encodes one copied owning relation into fixed and flat storage.
    /// @param value Source relation whose payloads are copied into compact arenas.
    /// @return No value; the prior row count is its new dense index.
    /// @errors Throws std::length_error when a compact 32-bit arena range is exceeded.
    void push_back(const SemanticRelationFact& value) { append(value); }

    /// Encodes one moved owning relation into fixed and flat storage.
    /// @param value Source relation whose nested payloads may be consumed.
    /// @return No value; the prior row count is its new dense index.
    /// @errors Throws std::length_error when a compact 32-bit arena range is exceeded.
    void push_back(SemanticRelationFact&& value) { append(value); }

    /// Appends an input range of owning relations in source order.
    /// @tparam Iterator Input iterator yielding relation-compatible values.
    /// @tparam Sentinel End marker compatible with Iterator.
    /// @param first First relation to append.
    /// @param last One-past-end sentinel.
    /// @return No value; every appended row retains source order.
    template <std::input_iterator Iterator, std::sentinel_for<Iterator> Sentinel>
    void append_range(Iterator first, Sentinel last) {
        for (; first != last; ++first)
            push_back(*first);
    }

    /// Appends a decoded relation batch and rebases its local payload handles.
    /// @param source Decoded batch whose handles are rebased into this destination.
    /// @return No value; source is cleared after successful transfer or append.
    /// @errors Throws std::length_error if combined row or arena lengths exceed 32-bit handles.
    void append_from(SemanticRelationFactTable& source) {
        if (this == &source || source.empty())
            return;
        if (empty() && support_occurrences_.empty() && support_bundle_rows_.empty() &&
            support_bundle_occurrences_.empty() && text_bytes_.empty()) {
            *this = std::move(source);
            return;
        }
        const auto support_base = checked_offset(support_occurrences_.size());
        const auto bundle_base = checked_offset(support_bundle_rows_.size());
        const auto bundle_occurrence_base = checked_offset(support_bundle_occurrences_.size());
        const auto text_base = checked_offset(text_bytes_.size());
        ensure_combined_count(checked_count(size()), source.size());
        ensure_combined_count(support_base, source.support_occurrences_.size());
        ensure_combined_count(bundle_base, source.support_bundle_rows_.size());
        ensure_combined_count(bundle_occurrence_base, source.support_bundle_occurrences_.size());
        ensure_combined_count(text_base, source.text_bytes_.size());
        rows_.reserve_for_append(source.size());
        support_occurrences_.reserve_for_append(source.support_occurrences_.size());
        support_bundle_rows_.reserve_for_append(source.support_bundle_rows_.size());
        support_bundle_occurrences_.reserve_for_append(source.support_bundle_occurrences_.size());
        text_bytes_.reserve_for_append(source.text_bytes_.size());
        for (const auto& source_row : source.rows_) {
            auto row = source_row;
            row.support_offset += support_base;
            row.support_bundle_offset += bundle_base;
            row.guard_offset += text_base;
            row.hypothesis_offset += text_base;
            row.environment_contract_offset += text_base;
            rows_.push_back(std::move(row));
        }
        for (auto bundle : source.support_bundle_rows_) {
            bundle.occurrence_offset += bundle_occurrence_base;
            support_bundle_rows_.push_back(bundle);
        }
        support_occurrences_.append_range(source.support_occurrences_.begin(), source.support_occurrences_.end());
        support_bundle_occurrences_.append_range(source.support_bundle_occurrences_.begin(),
                                                 source.support_bundle_occurrences_.end());
        text_bytes_.append_range(source.text_bytes_.begin(), source.text_bytes_.end());
        source.clear();
    }

    /// Replaces a guard rendering after register-name normalization.
    /// @param index Dense relation row to update.
    /// @param guard New stable display text for the relation guard.
    /// @return No value; other relation coordinates and payload ranges remain unchanged.
    /// @errors Throws std::out_of_range for an invalid row and std::length_error for an oversized text arena.
    void replace_guard(std::size_t index, std::string_view guard) {
        auto row = rows_[index];
        append_text(guard, row.guard_offset, row.guard_size);
        rows_.replace(index, row);
    }

    /// Removes rows satisfying a predicate and compacts all flat payload ranges.
    /// @tparam Predicate Callable accepting one const owning relation.
    /// @param predicate Returns true for rows to discard.
    /// @return No value; retained relations preserve their prior dense order.
    /// @sideeffects Builds a replacement table before releasing the old row and arena storage.
    template <typename Predicate>
    void erase_if(Predicate predicate) {
        SemanticRelationFactTable replacement;
        replacement.reserve(size());
        for (const auto& relation : *this)
            if (!predicate(relation))
                replacement.push_back(relation);
        *this = std::move(replacement);
    }

    /// Releases all resident or externally backed relation rows and payload arenas.
    /// @return No value; the table becomes empty.
    void clear() noexcept {
        rows_.clear();
        support_occurrences_.clear();
        support_bundle_rows_.clear();
        support_bundle_occurrences_.clear();
        text_bytes_.clear();
    }

    /// Releases unused capacity when the relation table is empty.
    /// @return No value; nonempty rows and backing remain unchanged.
    void release_empty_resident_capacity() noexcept {
        rows_.release_empty_resident_capacity();
        support_occurrences_.release_empty_resident_capacity();
        support_bundle_rows_.release_empty_resident_capacity();
        support_bundle_occurrences_.release_empty_resident_capacity();
        text_bytes_.release_empty_resident_capacity();
    }

    /// Exposes fixed relation rows to an atomic shared spill writer.
    /// @return Mutable fixed-row segment, bindable only with the associated payload segments.
    [[nodiscard]] auto& row_segment() noexcept { return rows_; }

    /// Exposes support handles to an atomic shared spill writer.
    /// @return Mutable flat support segment.
    [[nodiscard]] auto& support_segment() noexcept { return support_occurrences_; }

    /// Exposes producer bundle descriptors to the shared spill writer.
    /// @return Fixed support-bundle directory segment.
    [[nodiscard]] auto& support_bundle_segment() noexcept { return support_bundle_rows_; }

    /// Exposes grouped source occurrences to the shared spill writer.
    /// @return Flat support-bundle occurrence segment.
    [[nodiscard]] auto& support_bundle_occurrence_segment() noexcept { return support_bundle_occurrences_; }

    /// Exposes shared guard/hypothesis/environment text to an atomic shared spill writer.
    /// @return Mutable flat UTF-8 byte segment.
    [[nodiscard]] auto& text_segment() noexcept { return text_bytes_; }

private:
    /// Encodes one relation value after checking compact offsets and appending its payloads.
    /// @param value Source relation whose values are represented by this new row.
    /// @return No value; the row is published after all arena ranges are recorded.
    /// @errors Throws std::length_error when any 32-bit arena coordinate is exceeded.
    void append(const SemanticRelationFact& value) {
        SemanticRelationFactRow row;
        row.kind = value.kind;
        row.source_occurrence = value.source_occurrence;
        row.destination_occurrence = value.destination_occurrence;
        if (value.source_bits) {
            row.flags |= has_source_bits;
            row.source_begin_bit = value.source_bits->begin_bit;
            row.source_end_bit = value.source_bits->end_bit;
        }
        if (value.destination_bits) {
            row.flags |= has_destination_bits;
            row.destination_begin_bit = value.destination_bits->begin_bit;
            row.destination_end_bit = value.destination_bits->end_bit;
        }
        if (value.boundary_occurrence) {
            row.flags |= has_boundary;
            row.boundary_occurrence = *value.boundary_occurrence;
        }
        row.context_id = value.context_id;
        row.support_offset = checked_offset(support_occurrences_.size());
        row.support_count = checked_count(value.support_occurrences.size());
        row.support_bundle_offset = checked_offset(support_bundle_rows_.size());
        const bool synthesize_bundle = value.support_bundles_complete && value.support_bundles.empty() &&
                                       !value.support_occurrences.empty();
        const auto bundle_count = value.support_bundles.size() + static_cast<std::size_t>(synthesize_bundle);
        row.support_bundle_count = checked_count(bundle_count);
        row.support_bundles_complete = static_cast<std::uint8_t>(value.support_bundles_complete);
        ensure_combined_count(row.support_bundle_offset, bundle_count);
        std::size_t bundle_occurrence_count{};
        for (const auto& bundle : value.support_bundles) {
            if (bundle.occurrences.size() > std::numeric_limits<std::size_t>::max() - bundle_occurrence_count)
                throw std::length_error{"Semantic relation support-bundle size overflows host size"};
            bundle_occurrence_count += bundle.occurrences.size();
        }
        if (synthesize_bundle) {
            if (value.support_occurrences.size() >
                std::numeric_limits<std::size_t>::max() - bundle_occurrence_count)
                throw std::length_error{"Semantic relation support-bundle size overflows host size"};
            bundle_occurrence_count += value.support_occurrences.size();
        }
        const auto bundle_occurrence_offset = checked_offset(support_bundle_occurrences_.size());
        ensure_combined_count(bundle_occurrence_offset, bundle_occurrence_count);
        support_bundle_rows_.reserve_for_append(bundle_count);
        support_bundle_occurrences_.reserve_for_append(bundle_occurrence_count);
        support_occurrences_.append_range(value.support_occurrences.begin(), value.support_occurrences.end());
        const auto append_bundle = [&](std::span<const std::uint32_t> occurrences) {
            const auto offset = checked_offset(support_bundle_occurrences_.size());
            const auto count = checked_count(occurrences.size());
            support_bundle_occurrences_.append_range(occurrences.begin(), occurrences.end());
            support_bundle_rows_.push_back(SemanticRelationSupportBundleRow{offset, count});
        };
        for (const auto& bundle : value.support_bundles)
            append_bundle(bundle.occurrences);
        if (synthesize_bundle)
            append_bundle(value.support_occurrences);
        append_text(value.guard, row.guard_offset, row.guard_size);
        row.strength = value.strength;
        row.transformation = value.transformation;
        append_text(value.user_hypothesis_id, row.hypothesis_offset, row.hypothesis_size);
        if (value.byte_displacement) {
            row.flags |= has_byte_displacement;
            row.byte_displacement = *value.byte_displacement;
        }
        append_text(value.environment_contract_id, row.environment_contract_offset,
                    row.environment_contract_size);
        rows_.push_back(std::move(row));
    }

    /// Converts a payload count or start position into a checked 32-bit handle.
    /// @param count Size to represent.
    /// @return Exact 32-bit value when representable.
    /// @errors Throws std::length_error when count exceeds the row format.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Semantic relation payload exceeds compact 32-bit handles"};
        return static_cast<std::uint32_t>(count);
    }

    /// Converts an arena size to a checked 32-bit start offset.
    /// @param size Current arena length.
    /// @return Exact offset when representable.
    /// @errors Throws std::length_error when size exceeds the row format.
    [[nodiscard]] static std::uint32_t checked_offset(std::size_t size) { return checked_count(size); }

    /// Verifies that a base offset plus a batch length fits the compact arena domain.
    /// @param base Existing arena length.
    /// @param additional Appended payload length.
    /// @return No value when the combined end offset is representable.
    /// @errors Throws std::length_error on overflow.
    static void ensure_combined_count(std::uint32_t base, std::size_t additional) {
        if (additional > std::numeric_limits<std::uint32_t>::max() - base)
            throw std::length_error{"Combined semantic relation payload exceeds compact arena handles"};
    }

    /// Appends one exact UTF-8 string range to the shared text arena.
    /// @param text Source text to preserve.
    /// @param offset Receives the first byte position.
    /// @param count Receives the encoded byte length.
    /// @return No value; empty text is represented by a zero-length range.
    /// @errors Throws std::length_error when the shared text arena exceeds 32-bit coordinates.
    void append_text(std::string_view text, std::uint32_t& offset, std::uint32_t& count) {
        offset = checked_offset(text_bytes_.size());
        count = checked_count(text.size());
        text_bytes_.append_range(text.begin(), text.end());
    }

    /// Returns a typed support subrange without forming a pointer for an empty range.
    /// @param offset First support occurrence.
    /// @param count Number of contiguous support occurrences.
    /// @return Empty or bounded read-only span into the support arena.
    [[nodiscard]] std::span<const std::uint32_t> support_range(std::uint32_t offset,
                                                               std::uint32_t count) const noexcept {
        if (count == 0U)
            return {};
        return {support_occurrences_.data() + offset, static_cast<std::size_t>(count)};
    }

    /// Returns a bounded view over this relation's producer-bundle directory.
    /// @param offset First bundle row.
    /// @param count Number of contiguous bundle rows.
    /// @return Empty or bounded span into the bundle directory.
    /// @errors Throws std::logic_error when the range exceeds the directory.
    [[nodiscard]] std::span<const SemanticRelationSupportBundleRow> support_bundle_range(
        std::uint32_t offset, std::uint32_t count) const {
        if (offset > support_bundle_rows_.size() || count > support_bundle_rows_.size() - offset)
            throw std::logic_error{"Semantic relation support-bundle range is outside its directory"};
        return count == 0U ? std::span<const SemanticRelationSupportBundleRow>{}
                           : std::span<const SemanticRelationSupportBundleRow>{
                                 support_bundle_rows_.data() + offset, static_cast<std::size_t>(count)};
    }

    /// Returns one text subrange while avoiding pointer arithmetic for empty strings.
    /// @param offset First UTF-8 byte.
    /// @param count Encoded byte length.
    /// @return Exact string view or an empty view.
    [[nodiscard]] std::string_view view_text(std::uint32_t offset, std::uint32_t count) const noexcept {
        return count == 0U ? std::string_view{}
                           : std::string_view{text_bytes_.data() + offset, static_cast<std::size_t>(count)};
    }

    /// Fixed-size relation coordinates and provenance handles.
    SemanticRowTable<SemanticRelationFactRow> rows_;
    /// Flat operation and solver support occurrence handles.
    SemanticRowTable<std::uint32_t> support_occurrences_;
    /// Fixed descriptors for producer-grouped support occurrences.
    SemanticRowTable<SemanticRelationSupportBundleRow> support_bundle_rows_;
    /// Flat source occurrence handles grouped by their original relation producer.
    SemanticRowTable<std::uint32_t> support_bundle_occurrences_;
    /// Flat guard, hypothesis, and environment-contract UTF-8 bytes.
    SemanticRowTable<char> text_bytes_;
};

/// Selects one reversible client assertion that adds an interpretation without editing machine-derived facts.
enum class SemanticUserHypothesisKind : std::uint8_t {
    /// The two selected value occurrences should be treated as one source type for this model generation.
    same_type,
    /// A machine-observed field access is hypothesized at a caller-supplied byte offset and optional bit range.
    field_layout,
};

/// Describes one stable, replaceable client hypothesis applied to a machine-derived semantic model.
struct SemanticUserHypothesis final {
    /// Caller-stable nonempty identity used to trace or revoke this assertion.
    std::string id;
    /// Interpretation relation proposed by the client.
    SemanticUserHypothesisKind kind{SemanticUserHypothesisKind::same_type};
    /// First value endpoint for SameType, or the observed LOAD/STORE operation for field_layout.
    StableGlobalDfgNodeRef subject;
    /// Second value endpoint required only for SameType.
    std::optional<StableGlobalDfgNodeRef> related_value;
    /// Signed owner-relative byte offset required only for field_layout.
    std::optional<std::int64_t> field_byte_offset;
    /// Optional logical lane in the existing physical access; absent preserves its whole-access interpretation.
    std::optional<SemanticBitRange> logical_bits;
};

/// Records one bounded analysis limitation and its strongest unambiguous source coordinates.
/// The occurrence and object group are generation-local handles; context and bit range are optional refinements.
/// A missing context uses UINT32_MAX, while competing context/range alternatives remain intentionally unset.
struct SemanticFrontier final {
    /// Stable reason code suitable for queries and telemetry aggregation.
    std::string reason;
    /// Related source occurrence, when a concrete graph node was available.
    std::optional<std::uint32_t> occurrence;
    /// Optional object group whose interpretation has this unresolved dependency.
    std::optional<std::uint32_t> object_group;
    /// Short explanation suitable for a diagnostic report without exposing a binary payload.
    std::string explanation;
    /// Context that uniquely qualifies this frontier, or UINT32_MAX when several alternatives remain possible.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Exact half-open bit interval involved in the unresolved relation, when one is uniquely supported.
    std::optional<SemanticBitRange> bit_range;
};

/// Describes how a static-image scalar was interpreted without retaining its bytes.
enum class SemanticMachineDataReadResolution : std::uint8_t {
    /// Mapping, permissions, byte order, or relocation formula prevented pointer interpretation.
    unresolved,
    /// Exact bytes from a read-only non-executable mapping supplied the scalar value.
    read_only_bytes,
    /// A fully covering absolute relocation supplied the target address.
    absolute_relocation,
    /// A fully covering place-relative relocation supplied an encoded displacement.
    relative_to_place_relocation,
};

/// Records one bounded machine-image read used while evaluating an indirect target expression.
struct SemanticMachineDataReadFact final {
    /// LOAD operation occurrence whose raw P-code requested this address.
    std::uint32_t load_occurrence{};
    /// Address range requested from the revision-pinned Global DFG image.
    Address address;
    /// Requested width in bytes; static pointer evaluation is bounded to eight bytes.
    std::uint32_t width_bytes{};
    /// Exact mapped bytes returned by Global DFG, excluding unmapped gaps.
    std::uint32_t mapped_byte_count{};
    /// True only when every mapped byte came from an image region marked read-only.
    bool read_only{};
    /// True if any mapped byte came from an executable region.
    bool executable{};
    /// Relocation formula overlapping this access, when one was present.
    std::optional<GlobalDfgRelocationKind> relocation_kind;
    /// Interpretation selected for this individual read.
    SemanticMachineDataReadResolution resolution{SemanticMachineDataReadResolution::unresolved};
    /// Stable digest of the exact returned bytes, chunk map, permissions, byte order, and relocations; absent if the
    /// revision-pinned read failed before returning a result. The raw machine bytes are deliberately not retained.
    std::optional<std::string> image_content_id;
};

/// Classifies one edge inside an indirect-call target's bounded local provenance route.
enum class SemanticIndirectCallFlowKind : std::uint8_t {
    /// A defining operation produces an input consumed by a later expression operation.
    ssa_dependency,
    /// A reaching STORE supplies the bytes consumed by a later LOAD.
    memory_store_to_load,
    /// The final target expression supplies the selected CALLIND operation.
    target_to_call,
};

/// Retains one durable, operation-level edge on a resolved indirect-call expression route.
struct SemanticIndirectCallFlowEdge final {
    /// Source operation occurrence that supplies the target expression or memory contents.
    std::uint32_t source_occurrence{};
    /// Destination operation occurrence consuming the source value or memory state.
    std::uint32_t destination_occurrence{};
    /// Relationship type that distinguishes ordinary value flow from memory and call-target flow.
    SemanticIndirectCallFlowKind kind{SemanticIndirectCallFlowKind::ssa_dependency};
    /// Evidence strength retained by the resolver; may edges must never render as exact dependencies.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
};

/// Retains candidate targets and the value/image paths that contributed them to one CALLIND.
struct SemanticIndirectCallTargetFact final {
    /// CALLIND operation occurrence that consumes the evaluated target expression.
    std::uint32_t call_occurrence{};
    /// Indexes into ProgramSemanticModel::machine_data_reads in expression traversal order.
    std::vector<std::uint32_t> image_read_indexes;
    /// Bounded operation-level data and memory dependencies that explain the target expression.
    std::vector<SemanticIndirectCallFlowEdge> value_flow_edges;
    /// Function manifests whose exact entry addresses matched discovered candidate addresses.
    std::vector<std::uint32_t> candidate_function_indexes;
    /// All discovered address alternatives, including targets whose function bodies are not installed.
    std::vector<Address> candidate_entries;
    /// True unless the analyzer proves every target and effect alternative is represented.
    bool residual_unknown{true};
    /// True when each supported expression, image read, and relocation step was evaluated.
    bool expression_resolution_complete{};
};

/// Identifies an optional machine layout used to interpret the metadata slot before a virtual table address point.
enum class SemanticVirtualTableMetadataSchema : std::uint8_t {
    /// No supported ABI schema matched the observed bytes and relocation records.
    unknown,
    /// Itanium ABI type_info object reached through the address point's preceding RTTI pointer.
    itanium_type_info,
    /// MSVC x64 Complete Object Locator reached through the vftable's preceding pointer slot.
    msvc_complete_object_locator,
};

/// Reports whether one table[-1] record passed a supported machine-format validation.
enum class SemanticVirtualTableMetadataResolution : std::uint8_t {
    /// The available bytes do not establish a supported metadata schema; RTTI presence remains unknown.
    unresolved,
    /// Exact mapped bytes, permissions, and relocation/RVA relationships satisfy one optional ABI schema.
    schema_validated,
};

/// Retains the digest-only provenance for one bounded read performed by an ABI metadata probe.
struct SemanticVirtualTableMetadataRead final {
    /// Address of the requested table slot or metadata record bytes.
    Address address;
    /// Maximum requested byte count for this read.
    std::uint32_t width_bytes{};
    /// Number of returned bytes that came from an unambiguous mapped image chunk.
    std::uint32_t mapped_byte_count{};
    /// Whether all represented bytes are in a read-only mapped region.
    bool read_only{};
    /// Whether any represented byte is mapped executable.
    bool executable{};
    /// Relocation formula that overlaps the range, if present.
    std::optional<GlobalDfgRelocationKind> relocation_kind;
    /// Interpretation of the exact read, independent of its use in a type hypothesis.
    SemanticMachineDataReadResolution resolution{SemanticMachineDataReadResolution::unresolved};
    /// Content digest of returned bytes and relocation metadata; raw bytes are never persisted.
    std::optional<std::string> image_content_id;

    /// Compares exact digest-only provenance when two CALLINDs reach the same inferred address point.
    friend bool operator==(const SemanticVirtualTableMetadataRead&,
                           const SemanticVirtualTableMetadataRead&) = default;
};

/// Stores a conservative table[-1] metadata candidate without promoting it to a proven class or hierarchy.
struct SemanticVirtualTableMetadataFact final {
    /// CALLIND operations whose exact image-backed function slot led to this address point.
    std::vector<std::uint32_t> call_occurrences;
    /// First function-slot address after the optional ABI metadata prefix.
    Address table_address_point;
    /// Exact address of the preceding pointer slot inspected as table[-1].
    Address metadata_slot;
    /// Resolved metadata-record address, absent when the pointer or schema is unavailable.
    std::optional<Address> metadata_record;
    /// Optional format that passed all checks; unknown never means that RTTI is absent.
    SemanticVirtualTableMetadataSchema schema{SemanticVirtualTableMetadataSchema::unknown};
    /// Whether one supported ABI schema was validated from exact machine evidence.
    SemanticVirtualTableMetadataResolution resolution{SemanticVirtualTableMetadataResolution::unresolved};
    /// Itanium offset-to-top or MSVC Complete Object Locator subobject offset, when schema-validated.
    std::optional<std::int64_t> object_offset;
    /// Bounded ABI-encoded type name extracted from a schema-validated metadata record, when available.
    std::optional<std::string> encoded_type_name;
    /// MSVC hierarchy attributes, retained only for the Complete Object Locator schema.
    std::optional<std::uint32_t> hierarchy_attributes;
    /// MSVC base-class descriptor count, retained only after validating its bounded RVA array.
    std::optional<std::uint32_t> base_class_count;
    /// Stable explanation for an unresolved probe; empty only after successful validation.
    std::string unresolved_reason;
    /// Exact metadata reads and their provenance; every row is digest-only and bounded.
    std::vector<SemanticVirtualTableMetadataRead> reads;

    /// Compares the full optional ABI interpretation and all bounded evidence used to validate it.
    friend bool operator==(const SemanticVirtualTableMetadataFact&,
                           const SemanticVirtualTableMetadataFact&) = default;
};

/// Compact posting from one source occurrence to one row in a semantic fact table.
struct SemanticOccurrencePosting final {
    /// Dense semantic occurrence owning or touching the fact.
    std::uint32_t occurrence{};
    /// Row index in the fact table selected by the posting vector.
    std::uint32_t row_index{};
};

/// Compact posting from a candidate object group to one row in an owned-field fact table.
struct SemanticGroupPosting final {
    /// Candidate owner group whose field rows are selected by this posting.
    std::uint32_t group_id{};
    /// Row index in the fact table selected by the posting vector.
    std::uint32_t row_index{};
};

/// Compact posting from one imported call context to a primary argument or return substitution relation.
struct SemanticContextRelationPosting final {
    /// Context whose typed local guard qualifies this exact boundary binding.
    std::uint32_t context_id{};
    /// Primary call_argument or call_return relation row that maps the bound values.
    std::uint32_t relation_index{};
};

/// Derived sorted postings used to answer client queries without rescanning every semantic fact.
struct SemanticModelQueryIndex final {
    /// Model generation whose authoritative fact tables produced these transient postings.
    std::string model_id;
    /// Relation rows grouped by source, destination, or boundary occurrence.
    SemanticRowTable<SemanticOccurrencePosting> relations_by_occurrence;
    /// Primary call argument and return substitutions grouped by their imported caller context.
    SemanticRowTable<SemanticContextRelationPosting> call_bindings_by_context;
    /// Field rows grouped by access operation or data-content occurrence.
    SemanticRowTable<SemanticOccurrencePosting> fields_by_occurrence;
    /// Field rows grouped by candidate owner view for bounded recursive-type graph expansion.
    SemanticRowTable<SemanticGroupPosting> fields_by_owner_group;
    /// Memory-state rows grouped by access point, reaching STORE, or stored-value occurrence.
    SemanticRowTable<SemanticOccurrencePosting> memory_state_facts_by_occurrence;
    /// Points-to memberships grouped by their pointer value and retained transfer support.
    SemanticRowTable<SemanticOccurrencePosting> points_to_facts_by_occurrence;
    /// Escape facts grouped by pointer value and optional publication/call boundary.
    SemanticRowTable<SemanticOccurrencePosting> escape_facts_by_occurrence;
    /// Type-use rows grouped by constrained occurrence.
    SemanticRowTable<SemanticOccurrencePosting> type_evidence_by_occurrence;
    /// Machine-use role rows grouped by subject, operation/boundary, and related value occurrence.
    SemanticRowTable<SemanticOccurrencePosting> use_observations_by_occurrence;
    /// Frontier rows grouped by their affected occurrence.
    SemanticRowTable<SemanticOccurrencePosting> frontiers_by_occurrence;
    /// Candidate object groups grouped by each supporting root occurrence.
    SemanticRowTable<SemanticOccurrencePosting> object_groups_by_root;
    /// Machine-image LOAD facts grouped by their source operation occurrence.
    SemanticRowTable<SemanticOccurrencePosting> machine_data_reads_by_occurrence;
    /// Indirect target facts grouped by the CALLIND operation occurrence.
    SemanticRowTable<SemanticOccurrencePosting> indirect_call_targets_by_occurrence;
    /// Optional ABI metadata facts grouped by every CALLIND that reached their address point.
    SemanticRowTable<SemanticOccurrencePosting> virtual_table_metadata_by_occurrence;
    /// Node-index rows ordered by durable function/node identity for local-ID-independent rebinding.
    SemanticRowTable<std::uint32_t> stable_node_index_rows;
    /// CFG edge-directory rows ordered by durable function/edge identity for local-ID-independent rebinding.
    SemanticRowTable<std::uint32_t> stable_cfg_edge_index_rows;
    /// Global-storage rows ordered by durable range identity for bounded lookup.
    SemanticRowTable<std::uint32_t> stable_global_storage_index_rows;
};

/// Aggregates source coverage and bounded work counters for one immutable model generation.
struct SemanticModelStatistics final {
    /// Number of function graphs included in the coherent input inventory.
    std::uint64_t functions_scanned{};
    /// Number of operations indexed from those graphs.
    std::uint64_t operations_scanned{};
    /// Number of SSA values indexed from those graphs.
    std::uint64_t values_scanned{};
    /// Number of raw memory accesses inspected for field observations.
    std::uint64_t memory_accesses_scanned{};
    /// Number of Global DFG value-flow transitions used by semantic analysis.
    std::uint64_t value_flow_transitions{};
    /// Number of bounded Global DFG flow and slice queries performed during model construction.
    std::uint64_t value_flow_queries{};
    /// Number of call-argument resolver queries used to bind caller values to callee entries.
    std::uint64_t call_input_queries{};
    /// Number of call-return resolver queries used to bind callee outputs to caller continuations.
    std::uint64_t call_output_queries{};
    /// Longest productive full-width pointer-transfer path, excluding the original pointer seed.
    std::uint64_t pointer_propagation_depth{};
};

/// Declares one trusted external function's complete effect on existing object lifetimes.
/// A contract is intentionally narrow: it does not describe allocation, memory reads/writes, exceptions, or return
/// values. Absence means the effect is unknown; presence replaces only the lifetime-effect uncertainty for this
/// exact target address. Function names and source-language types are never used as matching keys.
struct SemanticExternalLifetimeEffectContract final {
    /// Stable provider-owned identity for the versioned effect statement.
    std::string contract_id;
    /// Exact code address that identifies the external target in the current machine image.
    Address target_entry;
    /// True when the call may end the lifetime of one or more existing objects reachable by the analyzed program.
    bool may_end_any_object_lifetime{};

    /// Compares the full provider statement so contracts can be canonicalized and checked for duplicates.
    friend bool operator==(const SemanticExternalLifetimeEffectContract&,
                           const SemanticExternalLifetimeEffectContract&) = default;
};

/// Declares that one exact external code target performs no writes to program memory.
/// The statement closes only memory-write uncertainty for that direct target. Register clobbers, return values,
/// exceptions, object lifetimes, indirect calls, and residual targets remain governed by their own contracts.
struct SemanticExternalMemoryNoWriteContract final {
    /// Stable provider-owned identity for this versioned effect statement.
    std::string contract_id;
    /// Exact code address that identifies the external target in the current machine image.
    Address target_entry;

    /// Compares the complete provider statement for canonicalization and snapshot validation.
    friend bool operator==(const SemanticExternalMemoryNoWriteContract&,
                           const SemanticExternalMemoryNoWriteContract&) = default;
};

/// Installs one narrowly scoped environment relation across opaque registration and event-dispatch calls.
/// Registration does not imply that the callback runs synchronously. This contract only relates one selected
/// registration's callback/context ABI inputs and one selected dispatch's event input to the callback's ABI entries;
/// all other registrations, events, and callback targets remain unresolved.
struct SemanticExternalCallbackRelationContract final {
    /// Stable provider-owned identity for this exact external callback interpretation.
    std::string contract_id;
    /// Exact function-local CALL operation that registers the callback and its captured context.
    GlobalDfgNodeRef registration_call;
    /// Exact installed machine function hypothesized as the registered callback implementation.
    FunctionKey callback_function;
    /// ABI storage slice carrying the callback code pointer at the registration boundary.
    StorageLocation callback_argument_storage;
    /// ABI storage slice carrying the context pointer captured by this registration.
    StorageLocation captured_context_argument_storage;
    /// Exact function-local CALL operation that asks an opaque source to dispatch an event.
    GlobalDfgNodeRef dispatch_call;
    /// ABI storage slice carrying the event value at the opaque dispatch boundary.
    StorageLocation dispatch_event_argument_storage;
    /// Callback entry storage receiving the previously captured context pointer.
    StorageLocation callback_context_entry_storage;
    /// Callback entry storage receiving the event delivered by the opaque dispatcher.
    StorageLocation callback_event_entry_storage;

    /// Compares the complete provider statement, including both external boundaries and ABI slices.
    friend bool operator==(const SemanticExternalCallbackRelationContract&,
                           const SemanticExternalCallbackRelationContract&) = default;
};

/// Bounds trusted external lifetime summaries so malformed clients cannot inflate build or snapshot state.
inline constexpr std::size_t semantic_external_lifetime_contract_limit{65536U};

/// Bounds trusted external memory no-write facts retained in one model generation.
inline constexpr std::size_t semantic_external_memory_no_write_contract_limit{
    global_dfg_query_no_write_call_target_limit};

/// Bounds explicit callback relations before call-input resolution or model publication.
inline constexpr std::size_t semantic_external_callback_contract_limit{65536U};

/// Persists the deterministic controls that bounded one whole-program model build.
struct SemanticBuildPolicyManifest final {
    /// Versioned SHA-256 digest of the fields below; callback objects and live revision counters are excluded.
    std::string policy_id;
    /// Maximum function bodies accepted from the pinned graph inventory.
    std::uint64_t maximum_functions{};
    /// Maximum source operation and value occurrences retained in staging tables.
    std::uint64_t maximum_occurrences{};
    /// Maximum field observations retained before build degradation or failure.
    std::uint64_t maximum_field_observations{};
    /// Maximum transparent bit-range and shared-memory queries issued during construction.
    std::uint64_t maximum_value_flow_queries{};
    /// Maximum semantic worklist steps used to reach a fixed point.
    std::uint64_t maximum_work_items{};
    /// Maximum productive static-dispatch feedback rounds allowed in this build.
    std::uint32_t maximum_static_dispatch_feedback_rounds{};
    /// Maximum nested pointer-field loads followed from one object path.
    std::uint32_t maximum_pointer_depth{};
    /// Maximum exact value/call transfers used to propagate pointer and general type-use interpretations.
    std::uint32_t maximum_pointer_transfer_depth{};
    /// Maximum SSA definitions visited while normalizing one address expression.
    std::uint32_t maximum_address_expression_depth{};
    /// Maximum local/global states visited by each bounded Global DFG query.
    std::uint64_t query_maximum_visited_states{};
    /// Maximum matched call depth used by one interprocedural query.
    std::uint64_t query_maximum_call_depth{};
    /// Maximum call frames expanded into compatibility call-chain vectors.
    std::uint64_t query_maximum_materialized_call_chain_depth{};
    /// Maximum may-alias alternatives retained for one memory query.
    std::uint64_t query_maximum_alias_candidates{};
    /// Maximum nested pointer LOADs followed by a Global DFG memory query.
    std::uint64_t query_maximum_pointer_dereference_depth{};
    /// Whether Global DFG keeps unresolved effect alternatives explicit.
    bool query_include_unknown_remainders{};
    /// Execution boundary used to interpret local and effective input-use proofs.
    GlobalDfgExitPolicy query_exit_policy{GlobalDfgExitPolicy::all_reachable_paths_including_divergence};
    /// Algorithm selected for resolving exact return-only relays.
    GlobalDfgReturnResolutionMode query_return_resolution_mode{
        GlobalDfgReturnResolutionMode::iterative_relay_summaries};
    /// Whether work limits publish a partial model with explicit frontiers or fail the build.
    bool allow_partial_results{};

    /// Compares the full reproducibility-relevant policy snapshot.
    friend bool operator==(const SemanticBuildPolicyManifest&, const SemanticBuildPolicyManifest&) = default;
};

/// Owns the compact queryable semantic result for one coherent Global DFG input generation.
struct ProgramSemanticModel final {
    /// Content-addressed identity of this model and its rule/policy version.
    std::string model_id;
    /// Stable identifier supplied for the analyzed program image or function corpus.
    std::string program_identity;
    /// Explicit target architecture and loaded-module mappings supplied by the source provider.
    SemanticProgramSourceManifest source_manifest;
    /// Derived digest-only byte and relocation inventory read from the exact pinned Global DFG image revision.
    SemanticProgramDataManifest data_manifest;
    /// Function manifest used to resolve dense occurrence indexes and provenance.
    std::vector<SemanticFunctionManifest> functions;
    /// Deduplicated references to source graph nodes; no entry stores a graph pointer.
    std::vector<SemanticOccurrence> occurrences;
    /// Content-sorted node lookup index; references are qualified by the function manifest.
    std::vector<SemanticNodeIndexEntry> node_index;
    /// Durable CFG edge directory; function-local edge IDs resolve only with their function content generation.
    std::vector<SemanticCfgEdgeIdentity> cfg_edge_identities;
    /// Interned module-relative or absolute static ranges used by global-memory observations.
    std::vector<SemanticGlobalStorageIdentity> global_storage_identities;
    /// Fixed-layout full-width identity groups; their member handles live in a separate flat arena.
    SemanticRowTable<SemanticExactValueGroupRow> exact_value_groups;
    /// Contiguous sorted occurrence-member ranges referenced by exact_value_groups rows.
    SemanticRowTable<std::uint32_t> exact_value_group_members;
    /// Fixed-layout quantity-domain rows; member and policy-rule handles live in separate flat arenas.
    SemanticRowTable<SemanticDomainRow> semantic_domains;
    /// Contiguous sorted value occurrences referenced by semantic-domain rows.
    SemanticRowTable<std::uint32_t> semantic_domain_members;
    /// Contiguous sorted policy rule codes referenced by semantic-domain rows.
    SemanticRowTable<SemanticDomainRuleKind> semantic_domain_rules;
    /// Client-supplied semantic tags stored as a lightweight projection over semantic domains.
    std::vector<SemanticTagAssignment> tag_assignments;
    /// Candidate object and type views with field evidence.
    std::vector<SemanticObjectGroup> object_groups;
    /// Interned addressable regions shared by contextual object views when machine coordinates justify sharing.
    std::vector<SemanticAbstractRegion> abstract_regions;
    /// Deduplicated observed layout signatures for downstream type and class projections.
    std::vector<SemanticObservedLayoutShape> observed_layout_shapes;
    /// Machine-grounded field and packed-range observations in fixed rows with flat variable-payload arenas.
    SemanticFieldObservationTable fields;
    /// Current memory values in fixed rows plus one flat payload, preserving separate reaching STORE alternatives.
    SemanticMemoryStateFactTable memory_state_facts;
    /// Domain-separated identity of the immutable model generation that owns these whole-program memory facts.
    /// It changes whenever the generation changes, so a resumed dependency cannot silently bind to another snapshot.
    std::string memory_state_epoch_identity;
    /// Fixed-layout inclusion rows; nested route support occurrences are stored in the adjacent flat table.
    SemanticRowTable<SemanticPointsToFactRow> points_to_facts;
    /// Contiguous support-occurrence ranges referenced by points_to_facts rows.
    SemanticRowTable<std::uint32_t> points_to_support_occurrences;
    /// Possible region publication, return, unknown-call, and callback escape routes in canonical row order.
    SemanticRowTable<SemanticEscapeFact> escape_facts;
    /// Typed pointer-inclusion deltas retained when the build work budget stopped before reaching a fixed point.
    SemanticRowTable<SemanticPendingDependency> pending_dependencies;
    /// Pinned query-session identity shared by every pending dependency in this generation.
    std::string pending_dependency_session_identity;
    /// True only when draining pending dependencies can restore completeness without another known frontier.
    bool pending_dependency_drain_restores_completeness{};
    /// Next canonical relation row whose call, return, PHI, or callback use role still needs materialization.
    /// This cursor is value-owned and generation-scoped, so it remains valid after the source graphs are released.
    std::optional<std::uint32_t> pending_use_observation_relation_index;
    /// True only when draining the relation-use cursor can restore completeness without another known frontier.
    bool pending_use_observation_drain_restores_completeness{};
    /// Context-qualified argument/return, PHI, memory, and derived object relations in compact row/arena storage.
    SemanticRelationFactTable relations;
    /// Read-only image facts used to evaluate static indirect-call target expressions; raw bytes are never stored.
    std::vector<SemanticMachineDataReadFact> machine_data_reads;
    /// Candidate target alternatives with exact call and image-read provenance.
    std::vector<SemanticIndirectCallTargetFact> indirect_call_targets;
    /// Optional, schema-validated table metadata candidates; these never prove a source class by themselves.
    std::vector<SemanticVirtualTableMetadataFact> virtual_table_metadata;
    /// Machine-use constraints for scalar, pointer, vector, and aggregate interpretations.
    SemanticRowTable<SemanticTypeEvidence> type_evidence;
    /// Explicit operand, memory, control-flow, PHI, and call-boundary roles for indexed source values.
    SemanticRowTable<SemanticUseObservation> use_observations;
    /// Interned path and caller-context facts used by field and type observations.
    SemanticContextFactTable contexts;
    /// Bounded unresolved dependencies that prevent a stronger claim.
    std::vector<SemanticFrontier> frontiers;
    /// Rebuildable compact query postings; source facts remain authoritative and this index is not serialized.
    SemanticModelQueryIndex query_index;
    /// Bounded work and input coverage counts.
    SemanticModelStatistics statistics;
    /// True when no modeled path, source, or configured work frontier remains unresolved.
    bool complete{};
    /// Global DFG target-set epoch used by every interprocedural result in this model.
    std::uint64_t target_snapshot_version{};
    /// Global DFG machine-image revision used by image reads and virtual-target hypotheses.
    std::uint64_t machine_data_snapshot_version{};
    /// Versioned analyzer rule vocabulary used to create this model's derived relations.
    std::string rule_set_version{"program-semantic-model.rules.v28"};
    /// Canonically ordered external lifetime summaries that were part of this model's explicit analysis inputs.
    std::vector<SemanticExternalLifetimeEffectContract> external_lifetime_effect_contracts;
    /// Canonically ordered exact external targets whose memory-write effect was explicitly proven empty.
    std::vector<SemanticExternalMemoryNoWriteContract> external_memory_no_write_contracts;
    /// Separate build provenance; absent only for legacy snapshots and excluded from the semantic-fact model ID.
    std::optional<SemanticBuildPolicyManifest> build_policy_manifest;
};

/// Returns the stable occurrence-member range belonging to one exact-value group row.
/// @param model Immutable model whose flat exact-group member arena owns the row's range.
/// @param row Fixed-layout group row containing the generation-local member coordinates.
/// @return Read-only member occurrences, or an empty span if the row range is invalid or empty.
/// @invariants Published models validate every row range before exposure; the empty fallback keeps diagnostics safe.
[[nodiscard]] inline std::span<const std::uint32_t> semantic_exact_value_group_members(
    const ProgramSemanticModel& model, const SemanticExactValueGroupRow& row) noexcept {
    const auto member_count = model.exact_value_group_members.size();
    if (row.member_offset > member_count || row.member_count > member_count - row.member_offset ||
        row.member_count == 0U)
        return {};
    const auto* first = model.exact_value_group_members.data() + static_cast<std::size_t>(row.member_offset);
    return {first, static_cast<std::size_t>(row.member_count)};
}

/// Materializes one owning exact-value group from its compact row and member range.
/// @param model Immutable model owning the fixed row and flat member arena.
/// @param row Fixed-layout group row to expand for a value-oriented result.
/// @return Group value with an independently owned, canonically ordered member vector.
[[nodiscard]] inline SemanticExactValueGroup semantic_exact_value_group(
    const ProgramSemanticModel& model, const SemanticExactValueGroupRow& row) {
    const auto members = semantic_exact_value_group_members(model, row);
    return SemanticExactValueGroup{row.id, std::vector<std::uint32_t>{members.begin(), members.end()}};
}

/// Appends one owning exact-value group as a fixed row plus its contiguous member occurrences.
/// @param model Mutable destination model being constructed or decoded.
/// @param group Value-oriented exact group whose member sequence is already canonicalized.
/// @return No value; the row addresses the appended member range.
/// @errors Throws std::length_error if the arena range exceeds the portable/host addressable range.
/// @sideeffects Reserves both tables before appending so allocation failure cannot publish a row without its members.
inline void append_semantic_exact_value_group(ProgramSemanticModel& model, SemanticExactValueGroup group) {
    const auto member_offset = static_cast<std::uint64_t>(model.exact_value_group_members.size());
    if (group.members.size() > std::numeric_limits<std::uint64_t>::max() - member_offset ||
        group.members.size() >
            std::numeric_limits<std::size_t>::max() - model.exact_value_group_members.size() ||
        model.exact_value_groups.size() == std::numeric_limits<std::size_t>::max())
        throw std::length_error{"Exact-value group member arena exceeds the supported range"};
    model.exact_value_group_members.reserve_for_append(group.members.size());
    model.exact_value_groups.reserve_for_append(1U);
    model.exact_value_group_members.append_range(group.members.begin(), group.members.end());
    model.exact_value_groups.push_back(SemanticExactValueGroupRow{
        group.id, member_offset, static_cast<std::uint64_t>(group.members.size())});
}

/// Appends a streamed batch of exact-value groups and rebases every flat member range.
/// @param destination Mutable whole-model generation that already owns all rows preceding the batch.
/// @param source Temporary decoded batch whose group IDs already equal their final whole-model row positions.
/// @return No value; copied rows address the corresponding member values in destination.
/// @precondition Destination rows are canonical and source group IDs are dense beginning at
///               destination.exact_value_groups.size(); this preserves occurrence-to-group handles while snapshot
///               rows are streamed in serialized order.
/// @errors Throws std::length_error for an unrepresentable combined arena and std::invalid_argument for invalid source
///          ranges or noncontiguous generation-global group IDs.
/// @sideeffects Reserves both destination tables before copying any rows or member handles.
inline void append_semantic_exact_value_groups(ProgramSemanticModel& destination,
                                               const ProgramSemanticModel& source) {
    if (&destination == &source)
        throw std::invalid_argument{"An exact-value group table cannot append itself"};
    const auto member_offset = static_cast<std::uint64_t>(destination.exact_value_group_members.size());
    const auto source_member_count = static_cast<std::uint64_t>(source.exact_value_group_members.size());
    if (source_member_count > std::numeric_limits<std::uint64_t>::max() - member_offset ||
        source.exact_value_group_members.size() >
            std::numeric_limits<std::size_t>::max() - destination.exact_value_group_members.size() ||
        source.exact_value_groups.size() >
            std::numeric_limits<std::size_t>::max() - destination.exact_value_groups.size())
        throw std::length_error{"Combined exact-value group tables exceed the supported range"};
    std::uint64_t expected_source_offset{};
    auto expected_group_id = destination.exact_value_groups.size();
    for (const auto& source_row : source.exact_value_groups) {
        if (source_row.id != expected_group_id)
            throw std::invalid_argument{"Source exact-value group IDs are not contiguous in the destination generation"};
        ++expected_group_id;
        if (source_row.member_offset != expected_source_offset ||
            source_row.member_offset > source_member_count ||
            source_row.member_count < 2U ||
            source_row.member_count > source_member_count - source_row.member_offset)
            throw std::invalid_argument{"Source exact-value group has a noncanonical member range"};
        if (source_row.member_offset > std::numeric_limits<std::uint64_t>::max() - member_offset)
            throw std::length_error{"Rebased exact-value member range exceeds the portable offset range"};
        expected_source_offset += source_row.member_count;
    }
    if (expected_source_offset != source_member_count)
        throw std::invalid_argument{"Source exact-value member arena has unreferenced rows"};
    destination.exact_value_group_members.reserve_for_append(source.exact_value_group_members.size());
    destination.exact_value_groups.reserve_for_append(source.exact_value_groups.size());
    destination.exact_value_group_members.append_range(source.exact_value_group_members.begin(),
                                                        source.exact_value_group_members.end());
    for (const auto& source_row : source.exact_value_groups) {
        auto row = source_row;
        row.member_offset += member_offset;
        destination.exact_value_groups.push_back(row);
    }
}

/// Returns the canonical persisted spelling for one built-in semantic-domain policy rule.
/// @param rule Typed policy rule stored in the compact rule-code arena.
/// @return Stable ASCII spelling used by snapshots and semantic model identity; empty for an invalid enum value.
[[nodiscard]] inline std::string_view semantic_domain_rule_name(SemanticDomainRuleKind rule) noexcept {
    switch (rule) {
    case SemanticDomainRuleKind::copy_same_width_bits:
        return "copy.same-width.bits.v1";
    case SemanticDomainRuleKind::float_constant_quantity_update:
        return "float.constant.quantity_update.v1";
    case SemanticDomainRuleKind::integer_constant_quantity_update:
        return "integer.constant.quantity_update.v1";
    }
    return {};
}

/// Parses one stable snapshot spelling into its compact policy rule code.
/// @param name Persisted semantic-domain rule spelling.
/// @return The matching built-in rule, or no value when the spelling is unsupported.
[[nodiscard]] inline std::optional<SemanticDomainRuleKind> semantic_domain_rule_kind(std::string_view name) noexcept {
    if (name == semantic_domain_rule_name(SemanticDomainRuleKind::copy_same_width_bits))
        return SemanticDomainRuleKind::copy_same_width_bits;
    if (name == semantic_domain_rule_name(SemanticDomainRuleKind::float_constant_quantity_update))
        return SemanticDomainRuleKind::float_constant_quantity_update;
    if (name == semantic_domain_rule_name(SemanticDomainRuleKind::integer_constant_quantity_update))
        return SemanticDomainRuleKind::integer_constant_quantity_update;
    return std::nullopt;
}

/// Returns the occurrence-member range belonging to one compact semantic-domain row.
/// @param model Immutable owner of the flat quantity-domain member arena.
/// @param row Fixed-layout domain row containing generation-local member coordinates.
/// @return Read-only member occurrences, or an empty span when the row range is invalid or empty.
/// @invariants Published models validate contiguous in-bounds ranges; the empty fallback makes diagnostics safe.
[[nodiscard]] inline std::span<const std::uint32_t> semantic_domain_members(
    const ProgramSemanticModel& model, const SemanticDomainRow& row) noexcept {
    const auto member_count = model.semantic_domain_members.size();
    if (row.member_offset > member_count || row.member_count > member_count - row.member_offset ||
        row.member_count == 0U)
        return {};
    const auto* first = model.semantic_domain_members.data() + static_cast<std::size_t>(row.member_offset);
    return {first, static_cast<std::size_t>(row.member_count)};
}

/// Returns the compact policy-rule range belonging to one semantic-domain row.
/// @param model Immutable owner of the flat quantity-domain rule arena.
/// @param row Fixed-layout domain row containing generation-local rule coordinates.
/// @return Read-only rule codes, or an empty span when the row range is invalid or empty.
/// @invariants Published models validate contiguous in-bounds ranges and supported enum values.
[[nodiscard]] inline std::span<const SemanticDomainRuleKind> semantic_domain_rule_kinds(
    const ProgramSemanticModel& model, const SemanticDomainRow& row) noexcept {
    const auto rule_count = model.semantic_domain_rules.size();
    if (row.rule_offset > rule_count || row.rule_count > rule_count - row.rule_offset || row.rule_count == 0U)
        return {};
    const auto* first = model.semantic_domain_rules.data() + static_cast<std::size_t>(row.rule_offset);
    return {first, static_cast<std::size_t>(row.rule_count)};
}

/// Materializes one owning semantic domain for value-oriented callers and snapshot output.
/// @param model Immutable owner of the compact row and both flat arenas.
/// @param row Fixed-layout domain row to expand.
/// @return Domain value with independently owned members and stable rule spellings.
[[nodiscard]] inline SemanticDomain semantic_domain(const ProgramSemanticModel& model,
                                                     const SemanticDomainRow& row) {
    const auto members = semantic_domain_members(model, row);
    SemanticDomain result{row.id, std::vector<std::uint32_t>{members.begin(), members.end()}, {}};
    const auto rule_kinds = semantic_domain_rule_kinds(model, row);
    result.propagation_rules.reserve(rule_kinds.size());
    for (const auto kind : rule_kinds) {
        const auto name = semantic_domain_rule_name(kind);
        if (!name.empty())
            result.propagation_rules.emplace_back(name);
    }
    return result;
}

/// Appends canonical member and typed-rule ranges to one semantic-domain row.
/// @param model Mutable whole-model generation receiving the quantity domain.
/// @param id Dense generation-local identity assigned to this semantic domain.
/// @param members Sorted unique value-occurrence handles; at least two are required for a nontrivial domain.
/// @param rules Sorted unique built-in transfer policies; an empty rule range is not meaningful evidence.
/// @return No value; the fixed row refers to the copied member and typed-rule ranges.
/// @errors Throws std::invalid_argument for unsupported, unsorted, duplicate, or undersized domain evidence and
///          std::length_error when a table offset exceeds the host or portable range.
/// @sideeffects Reserves all destination tables before appending, so no row can refer to a partially copied arena.
inline void append_semantic_domain(ProgramSemanticModel& model, std::uint32_t id,
                                   std::span<const std::uint32_t> members,
                                   std::span<const SemanticDomainRuleKind> rules) {
    if (members.size() < 2U || rules.empty() || !std::ranges::is_sorted(members) ||
        std::ranges::adjacent_find(members) != members.end() || !std::ranges::is_sorted(rules) ||
        std::ranges::adjacent_find(rules) != rules.end() ||
        std::ranges::any_of(rules, [](SemanticDomainRuleKind rule) { return semantic_domain_rule_name(rule).empty(); }))
        throw std::invalid_argument{"Semantic domain members and rules must be nonempty canonical sets"};

    const auto member_offset = static_cast<std::uint64_t>(model.semantic_domain_members.size());
    const auto rule_offset = static_cast<std::uint64_t>(model.semantic_domain_rules.size());
    if (members.size() > std::numeric_limits<std::uint64_t>::max() - member_offset ||
        rules.size() > std::numeric_limits<std::uint64_t>::max() - rule_offset ||
        members.size() > std::numeric_limits<std::size_t>::max() - model.semantic_domain_members.size() ||
        rules.size() > std::numeric_limits<std::size_t>::max() - model.semantic_domain_rules.size() ||
        model.semantic_domains.size() == std::numeric_limits<std::size_t>::max())
        throw std::length_error{"Semantic-domain arenas exceed the supported range"};
    model.semantic_domain_members.reserve_for_append(members.size());
    model.semantic_domain_rules.reserve_for_append(rules.size());
    model.semantic_domains.reserve_for_append(1U);
    model.semantic_domain_members.append_range(members.begin(), members.end());
    model.semantic_domain_rules.append_range(rules.begin(), rules.end());
    model.semantic_domains.push_back(SemanticDomainRow{
        id, member_offset, static_cast<std::uint64_t>(members.size()), rule_offset,
        static_cast<std::uint64_t>(rules.size())});
}

/// Appends a moved staging member buffer without retaining a second per-domain allocation.
/// @param model Mutable whole-model generation receiving the quantity domain.
/// @param id Dense generation-local identity assigned to this semantic domain.
/// @param members Ordered member partition whose buffer transfers to this bounded append operation.
/// @param rules Sorted unique built-in transfer policies in a caller-owned short-lived span.
/// @return No value; the canonical model keeps the flattened range and releases the staging buffer on return.
/// @errors Forwards canonicality and address-range errors from the span-based appender.
/// @ownership The input vector is passed by value so callers can move their sole staging allocation into this function.
inline void append_semantic_domain(ProgramSemanticModel& model, std::uint32_t id,
                                   std::vector<std::uint32_t> members,
                                   std::span<const SemanticDomainRuleKind> rules) {
    append_semantic_domain(model, id, std::span<const std::uint32_t>{members}, rules);
}

/// Appends one owning semantic domain into its fixed row and flat member/rule arenas.
/// @param model Mutable whole-model generation receiving the quantity domain.
/// @param domain Value-oriented domain with canonically sorted unique members and known rules.
/// @return No value; the fixed row refers to the appended member and typed-rule ranges.
/// @errors Throws std::invalid_argument for unsupported, unsorted, duplicate, or undersized domain evidence.
/// @sideeffects Converts stable rule spellings to compact codes, then delegates to the span-based canonical appender.
inline void append_semantic_domain(ProgramSemanticModel& model, SemanticDomain domain) {
    if (!std::ranges::is_sorted(domain.propagation_rules) ||
        std::ranges::adjacent_find(domain.propagation_rules) != domain.propagation_rules.end())
        throw std::invalid_argument{"Semantic domain rules must be sorted and unique"};
    std::array<SemanticDomainRuleKind, 3U> rule_kinds{};
    if (domain.propagation_rules.size() > rule_kinds.size())
        throw std::invalid_argument{"Semantic domain contains more rules than the built-in policy set"};
    std::size_t rule_count{};
    for (const auto& name : domain.propagation_rules) {
        const auto kind = semantic_domain_rule_kind(name);
        if (!kind)
            throw std::invalid_argument{"Semantic domain contains an unsupported propagation rule"};
        rule_kinds[rule_count++] = *kind;
    }
    append_semantic_domain(model, domain.id, std::move(domain.members),
                           std::span<const SemanticDomainRuleKind>{rule_kinds.data(), rule_count});
}

/// Appends a streamed domain batch and rebases both flat member and rule-code ranges.
/// @param destination Whole-model generation that owns every row preceding the streamed batch.
/// @param source Temporary decoded batch whose domain IDs already equal their final generation row positions.
/// @return No value; each appended row addresses its copied member and rule-code slices.
/// @precondition Destination rows are canonical and source IDs are dense starting at destination.semantic_domains.size().
/// @errors Throws std::invalid_argument for noncanonical source ranges, rules, or IDs and std::length_error when either
///          combined arena exceeds its portable/host addressable range.
/// @sideeffects Reserves all destination tables after validating the batch, then copies and rebases its flat ranges.
inline void append_semantic_domains(ProgramSemanticModel& destination, const ProgramSemanticModel& source) {
    if (&destination == &source)
        throw std::invalid_argument{"A semantic-domain table cannot append itself"};
    const auto member_offset = static_cast<std::uint64_t>(destination.semantic_domain_members.size());
    const auto rule_offset = static_cast<std::uint64_t>(destination.semantic_domain_rules.size());
    const auto source_member_count = static_cast<std::uint64_t>(source.semantic_domain_members.size());
    const auto source_rule_count = static_cast<std::uint64_t>(source.semantic_domain_rules.size());
    if (source_member_count > std::numeric_limits<std::uint64_t>::max() - member_offset ||
        source_rule_count > std::numeric_limits<std::uint64_t>::max() - rule_offset ||
        source.semantic_domain_members.size() >
            std::numeric_limits<std::size_t>::max() - destination.semantic_domain_members.size() ||
        source.semantic_domain_rules.size() >
            std::numeric_limits<std::size_t>::max() - destination.semantic_domain_rules.size() ||
        source.semantic_domains.size() >
            std::numeric_limits<std::size_t>::max() - destination.semantic_domains.size())
        throw std::length_error{"Combined semantic-domain tables exceed the supported range"};

    std::uint64_t expected_member_offset{};
    std::uint64_t expected_rule_offset{};
    auto expected_domain_id = destination.semantic_domains.size();
    for (const auto& source_row : source.semantic_domains) {
        if (source_row.id != expected_domain_id)
            throw std::invalid_argument{"Source semantic-domain IDs are not contiguous in the destination generation"};
        ++expected_domain_id;
        if (source_row.member_offset != expected_member_offset || source_row.member_count < 2U ||
            source_row.member_offset > source_member_count ||
            source_row.member_count > source_member_count - source_row.member_offset ||
            source_row.rule_offset != expected_rule_offset || source_row.rule_count == 0U ||
            source_row.rule_offset > source_rule_count ||
            source_row.rule_count > source_rule_count - source_row.rule_offset)
            throw std::invalid_argument{"Source semantic domain has a noncanonical arena range"};
        const auto members = semantic_domain_members(source, source_row);
        const auto rules = semantic_domain_rule_kinds(source, source_row);
        if (!std::ranges::is_sorted(members) || std::ranges::adjacent_find(members) != members.end() ||
            !std::ranges::is_sorted(rules) || std::ranges::adjacent_find(rules) != rules.end() ||
            std::ranges::any_of(rules, [](SemanticDomainRuleKind kind) {
                return semantic_domain_rule_name(kind).empty();
            }))
            throw std::invalid_argument{"Source semantic domain contains noncanonical members or rules"};
        expected_member_offset += source_row.member_count;
        expected_rule_offset += source_row.rule_count;
    }
    if (expected_member_offset != source_member_count || expected_rule_offset != source_rule_count)
        throw std::invalid_argument{"Source semantic-domain arenas contain unreferenced rows"};

    destination.semantic_domain_members.reserve_for_append(source.semantic_domain_members.size());
    destination.semantic_domain_rules.reserve_for_append(source.semantic_domain_rules.size());
    destination.semantic_domains.reserve_for_append(source.semantic_domains.size());
    destination.semantic_domain_members.append_range(source.semantic_domain_members.begin(),
                                                     source.semantic_domain_members.end());
    destination.semantic_domain_rules.append_range(source.semantic_domain_rules.begin(),
                                                    source.semantic_domain_rules.end());
    for (const auto& source_row : source.semantic_domains) {
        auto row = source_row;
        row.member_offset += member_offset;
        row.rule_offset += rule_offset;
        destination.semantic_domains.push_back(row);
    }
}

/// Returns the stable support-occurrence range belonging to a points-to fact row.
/// @param model Immutable model whose flat points-to support array owns the row's range.
/// @param row Fixed-layout points-to row containing the generation-local range.
/// @return Read-only support occurrences, or an empty span if the row range is invalid or empty.
/// @invariants Published models validate every row range before exposure; the empty fallback keeps diagnostics safe.
[[nodiscard]] inline std::span<const std::uint32_t> semantic_points_to_supports(
    const ProgramSemanticModel& model, const SemanticPointsToFactRow& row) noexcept {
    const auto support_count = model.points_to_support_occurrences.size();
    if (row.support_occurrence_offset > support_count ||
        row.support_occurrence_count > support_count - row.support_occurrence_offset ||
        row.support_occurrence_count == 0U)
        return {};
    const auto* first = model.points_to_support_occurrences.data() +
                        static_cast<std::size_t>(row.support_occurrence_offset);
    return {first, static_cast<std::size_t>(row.support_occurrence_count)};
}

/// Materializes one public points-to query value from its compact canonical row and support range.
/// @param model Immutable model owning the fixed row and its flat support array.
/// @param row Fixed-layout points-to row to expand for an owning query result.
/// @return Value-oriented fact with an independently owned support-occurrence vector.
[[nodiscard]] inline SemanticPointsToFact semantic_points_to_fact(
    const ProgramSemanticModel& model, const SemanticPointsToFactRow& row) {
    const auto supports = semantic_points_to_supports(model, row);
    return SemanticPointsToFact{row.pointer_occurrence, row.region_id, row.target_object_group, row.context_id,
                                std::vector<std::uint32_t>{supports.begin(), supports.end()}, row.strength,
                                row.target_set_open, row.byte_displacement};
}

/// Appends one owning points-to fact as a fixed row plus its contiguous support occurrences.
/// @param model Mutable destination model being constructed or decoded.
/// @param fact Value-oriented points-to fact whose support list is already canonicalized.
/// @return No value; both flat tables preserve the input fact's support order.
/// @errors Throws std::length_error if row offsets exceed the portable or host range; allocation failures propagate.
/// @sideeffects Reserves both tables before changing either row sequence, then appends one row and its support range.
inline void append_semantic_points_to_fact(ProgramSemanticModel& model, SemanticPointsToFact fact) {
    const auto support_offset = static_cast<std::uint64_t>(model.points_to_support_occurrences.size());
    if (fact.support_occurrences.size() > std::numeric_limits<std::uint64_t>::max() - support_offset)
        throw std::length_error{"Points-to support table exceeds its portable offset range"};
    if (fact.support_occurrences.size() >
            std::numeric_limits<std::size_t>::max() - model.points_to_support_occurrences.size() ||
        model.points_to_facts.size() == std::numeric_limits<std::size_t>::max())
        throw std::length_error{"Points-to fact tables exceed the host addressable range"};
    model.points_to_support_occurrences.reserve_for_append(fact.support_occurrences.size());
    model.points_to_facts.reserve_for_append(1U);
    model.points_to_support_occurrences.append_range(fact.support_occurrences.begin(),
                                                      fact.support_occurrences.end());
    model.points_to_facts.push_back(SemanticPointsToFactRow{
        fact.pointer_occurrence, fact.region_id, fact.target_object_group, fact.context_id, support_offset,
        static_cast<std::uint64_t>(fact.support_occurrences.size()), fact.strength, fact.target_set_open,
        fact.byte_displacement});
}

/// Appends another model's compact points-to ranges while rebasing their flat support offsets.
/// @param destination Mutable model receiving rows in source order.
/// @param source Model owning rows and support ranges to append.
/// @return No value; every copied row addresses the corresponding support occurrences in destination.
/// @errors Throws std::length_error if the combined arena exceeds the portable/host range, or
///          std::invalid_argument if a source row references an invalid or nonrepresentable range.
inline void append_semantic_points_to_facts(ProgramSemanticModel& destination,
                                            const ProgramSemanticModel& source) {
    if (&destination == &source)
        throw std::invalid_argument{"A points-to fact table cannot append itself"};
    const auto support_offset = static_cast<std::uint64_t>(destination.points_to_support_occurrences.size());
    if (source.points_to_support_occurrences.size() >
        std::numeric_limits<std::uint64_t>::max() - support_offset)
        throw std::length_error{"Points-to support table exceeds its portable offset range"};
    if (source.points_to_support_occurrences.size() >
            std::numeric_limits<std::size_t>::max() - destination.points_to_support_occurrences.size() ||
        source.points_to_facts.size() >
            std::numeric_limits<std::size_t>::max() - destination.points_to_facts.size())
        throw std::length_error{"Points-to fact tables exceed the host addressable range"};
    for (const auto& source_row : source.points_to_facts) {
        if (source_row.support_occurrence_offset > source.points_to_support_occurrences.size() ||
            source_row.support_occurrence_count >
                source.points_to_support_occurrences.size() - source_row.support_occurrence_offset ||
            source_row.support_occurrence_offset >
                std::numeric_limits<std::uint64_t>::max() - support_offset)
            throw std::invalid_argument{"Source points-to fact has an invalid support range"};
    }
    destination.points_to_support_occurrences.reserve_for_append(source.points_to_support_occurrences.size());
    destination.points_to_facts.reserve_for_append(source.points_to_facts.size());
    destination.points_to_support_occurrences.append_range(source.points_to_support_occurrences.begin(),
                                                            source.points_to_support_occurrences.end());
    for (const auto& source_row : source.points_to_facts) {
        auto row = source_row;
        row.support_occurrence_offset += support_offset;
        destination.points_to_facts.push_back(row);
    }
}

/// Namespaces the content-addressed model generation as the whole-program memory-state epoch.
/// @param model_id Stable identity of the immutable semantic generation, including its memory facts and pending work.
/// @return Empty for an empty model identity; otherwise a versioned memory-epoch identifier scoped to this generation.
/// @invariants The value identifies this persisted generation, embeds no graph pointer/handle, and is not a
///             cross-build memory-equivalence digest; independent model builds may have different epoch labels.
[[nodiscard]] inline std::string semantic_memory_state_epoch_identity(std::string_view model_id) {
    if (model_id.empty())
        return {};
    return "psm-memory-state-epoch.v1/" + std::string{model_id};
}

/// Rebuilds deterministic compact query postings after model construction or snapshot reload.
/// @param model Mutable staging model whose authoritative fact tables have already been validated.
/// @return No value; replaces derived postings with sorted occurrence-to-row indexes.
inline void rebuild_semantic_query_index(ProgramSemanticModel& model) {
    SemanticModelQueryIndex index;
    index.model_id = model.model_id;
    for (std::uint32_t row_index = 0; row_index < model.node_index.size(); ++row_index)
        if (!model.node_index[row_index].stable_anchor.empty())
            index.stable_node_index_rows.push_back(row_index);
    index.stable_node_index_rows.sort([&](std::uint32_t left, std::uint32_t right) {
        const auto& left_row = model.node_index[left];
        const auto& right_row = model.node_index[right];
        return std::tuple{model.functions[left_row.function_index].function_anchor,
                          left_row.stable_anchor, left_row.kind} <
               std::tuple{model.functions[right_row.function_index].function_anchor,
                          right_row.stable_anchor, right_row.kind};
    });
    for (std::uint32_t row_index = 0; row_index < model.cfg_edge_identities.size(); ++row_index)
        if (!model.cfg_edge_identities[row_index].stable_anchor.empty())
            index.stable_cfg_edge_index_rows.push_back(row_index);
    index.stable_cfg_edge_index_rows.sort([&](std::uint32_t left, std::uint32_t right) {
        const auto& left_row = model.cfg_edge_identities[left];
        const auto& right_row = model.cfg_edge_identities[right];
        return std::tuple{model.functions[left_row.function_index].function_anchor,
                          left_row.stable_anchor} <
               std::tuple{model.functions[right_row.function_index].function_anchor,
                          right_row.stable_anchor};
    });
    for (std::uint32_t row_index = 0; row_index < model.global_storage_identities.size(); ++row_index)
        if (!model.global_storage_identities[row_index].stable_anchor.empty())
            index.stable_global_storage_index_rows.push_back(row_index);
    index.stable_global_storage_index_rows.sort([&](std::uint32_t left, std::uint32_t right) {
        return model.global_storage_identities[left].stable_anchor <
               model.global_storage_identities[right].stable_anchor;
    });
    for (std::uint32_t group_index = 0; group_index < model.object_groups.size(); ++group_index)
        for (const auto root : model.object_groups[group_index].root_occurrences)
            index.object_groups_by_root.push_back(SemanticOccurrencePosting{root, group_index});

    for (std::uint32_t relation_index = 0; relation_index < model.relations.size(); ++relation_index) {
        const auto relation = model.relations.view(relation_index);
        if (relation.context_id < model.contexts.size() &&
            (relation.kind == SemanticRelationKind::call_argument ||
             relation.kind == SemanticRelationKind::call_return))
            index.call_bindings_by_context.push_back(
                SemanticContextRelationPosting{relation.context_id, relation_index});
        std::array<std::uint32_t, 3U> occurrences{
            relation.source_occurrence, relation.destination_occurrence,
            relation.boundary_occurrence.value_or(std::numeric_limits<std::uint32_t>::max())};
        std::ranges::sort(occurrences);
        const auto unique_end = std::ranges::unique(occurrences).begin();
        for (auto current = occurrences.begin(); current != unique_end; ++current)
            if (*current != std::numeric_limits<std::uint32_t>::max())
                index.relations_by_occurrence.push_back(SemanticOccurrencePosting{*current, relation_index});
    }
    for (std::uint32_t field_index = 0; field_index < model.fields.size(); ++field_index) {
        const auto& field = model.fields[field_index];
        index.fields_by_owner_group.push_back(SemanticGroupPosting{field.owner_group, field_index});
        std::array<std::uint32_t, 2U> occurrences{
            field.operation_occurrence,
            field.content_occurrence.value_or(std::numeric_limits<std::uint32_t>::max())};
        std::ranges::sort(occurrences);
        const auto unique_end = std::ranges::unique(occurrences).begin();
        for (auto current = occurrences.begin(); current != unique_end; ++current)
            if (*current != std::numeric_limits<std::uint32_t>::max())
                index.fields_by_occurrence.push_back(SemanticOccurrencePosting{*current, field_index});
    }
    for (std::uint32_t state_index = 0; state_index < model.memory_state_facts.size(); ++state_index) {
        const auto& fact = model.memory_state_facts[state_index];
        std::set<std::uint32_t> occurrences{fact.access_operation_occurrence};
        for (const auto& alternative : fact.alternatives) {
            for (const auto& source : alternative.sources) {
                occurrences.insert(source.source_operation_occurrence);
                occurrences.insert(source.value_occurrence);
            }
        }
        for (const auto occurrence : occurrences)
            index.memory_state_facts_by_occurrence.push_back(
                SemanticOccurrencePosting{occurrence, state_index});
    }
    for (std::uint32_t points_to_index = 0; points_to_index < model.points_to_facts.size(); ++points_to_index) {
        const auto& fact = model.points_to_facts[points_to_index];
        std::set<std::uint32_t> occurrences{fact.pointer_occurrence};
        const auto supports = semantic_points_to_supports(model, fact);
        occurrences.insert(supports.begin(), supports.end());
        for (const auto occurrence : occurrences)
            index.points_to_facts_by_occurrence.push_back(
                SemanticOccurrencePosting{occurrence, points_to_index});
    }
    for (std::uint32_t escape_index = 0; escape_index < model.escape_facts.size(); ++escape_index) {
        const auto& fact = model.escape_facts[escape_index];
        std::set<std::uint32_t> occurrences{fact.pointer_occurrence};
        if (fact.boundary_occurrence)
            occurrences.insert(*fact.boundary_occurrence);
        for (const auto occurrence : occurrences)
            index.escape_facts_by_occurrence.push_back(SemanticOccurrencePosting{occurrence, escape_index});
    }
    for (std::uint32_t type_index = 0; type_index < model.type_evidence.size(); ++type_index)
        index.type_evidence_by_occurrence.push_back(
            SemanticOccurrencePosting{model.type_evidence[type_index].subject_occurrence, type_index});
    for (std::uint32_t frontier_index = 0; frontier_index < model.frontiers.size(); ++frontier_index)
        if (model.frontiers[frontier_index].occurrence)
            index.frontiers_by_occurrence.push_back(
                SemanticOccurrencePosting{*model.frontiers[frontier_index].occurrence, frontier_index});
    for (std::uint32_t read_index = 0; read_index < model.machine_data_reads.size(); ++read_index)
        index.machine_data_reads_by_occurrence.push_back(
            SemanticOccurrencePosting{model.machine_data_reads[read_index].load_occurrence, read_index});
    for (std::uint32_t target_index = 0; target_index < model.indirect_call_targets.size(); ++target_index)
        index.indirect_call_targets_by_occurrence.push_back(
            SemanticOccurrencePosting{model.indirect_call_targets[target_index].call_occurrence, target_index});
    for (std::uint32_t metadata_index = 0; metadata_index < model.virtual_table_metadata.size(); ++metadata_index)
        for (const auto call_occurrence : model.virtual_table_metadata[metadata_index].call_occurrences)
            index.virtual_table_metadata_by_occurrence.push_back(
                SemanticOccurrencePosting{call_occurrence, metadata_index});

    /// Orders every posting vector so a query can binary-search a compact occurrence interval.
    /// @param postings Rows for one fact category.
    /// @return No value; establishes occurrence then fact-row ordering.
    const auto order_postings = [](SemanticRowTable<SemanticOccurrencePosting>& postings) {
        postings.sort([](const SemanticOccurrencePosting& left,
                         const SemanticOccurrencePosting& right) {
            return std::tie(left.occurrence, left.row_index) < std::tie(right.occurrence, right.row_index);
        });
    };
    order_postings(index.relations_by_occurrence);
    index.call_bindings_by_context.sort([](const SemanticContextRelationPosting& left,
                                           const SemanticContextRelationPosting& right) {
        return std::tie(left.context_id, left.relation_index) <
               std::tie(right.context_id, right.relation_index);
    });
    order_postings(index.fields_by_occurrence);
    order_postings(index.memory_state_facts_by_occurrence);
    order_postings(index.points_to_facts_by_occurrence);
    order_postings(index.escape_facts_by_occurrence);
    order_postings(index.type_evidence_by_occurrence);
    for (std::uint32_t use_index = 0; use_index < model.use_observations.size(); ++use_index) {
        const auto& use = model.use_observations[use_index];
        std::set<std::uint32_t> occurrences{use.subject_occurrence, use.provenance_occurrence};
        if (use.related_occurrence)
            occurrences.insert(*use.related_occurrence);
        for (const auto occurrence : occurrences)
            index.use_observations_by_occurrence.push_back(
                SemanticOccurrencePosting{occurrence, use_index});
    }
    order_postings(index.use_observations_by_occurrence);
    order_postings(index.frontiers_by_occurrence);
    order_postings(index.object_groups_by_root);
    order_postings(index.machine_data_reads_by_occurrence);
    order_postings(index.indirect_call_targets_by_occurrence);
    order_postings(index.virtual_table_metadata_by_occurrence);
    index.fields_by_owner_group.sort([](const SemanticGroupPosting& left,
                                        const SemanticGroupPosting& right) {
        return std::tie(left.group_id, left.row_index) < std::tie(right.group_id, right.row_index);
    });
    model.query_index = std::move(index);
}

/// Resolves a durable node reference through the generation-qualified identity directory.
/// @param model Model whose function manifest and node indexes own the referenced identity.
/// @param node Stable reference produced for an earlier or current model generation.
/// @return Matching node-index row, or nullptr for stale, absent, or legacy-unanchored identities.
[[nodiscard]] inline const SemanticNodeIndexEntry* find_semantic_node_identity(
    const ProgramSemanticModel& model, const StableGlobalDfgNodeRef& node) {
    if (node.function_anchor.empty() || node.function_content_id.empty())
        return nullptr;
    const auto function = std::ranges::find(model.functions, node.function_anchor,
                                            &SemanticFunctionManifest::function_anchor);
    if (function == model.functions.end() || function->function_content_id != node.function_content_id)
        return nullptr;
    const auto function_index = static_cast<std::uint32_t>(function - model.functions.begin());
    if (!node.node_anchor.empty() && !model.query_index.stable_node_index_rows.empty()) {
        const auto key = std::tuple{function->function_anchor, node.node_anchor, node.kind};
        const auto found = std::ranges::lower_bound(
            model.query_index.stable_node_index_rows, key, {}, [&](std::uint32_t row_index) {
                const auto& row = model.node_index[row_index];
                return std::tuple{model.functions[row.function_index].function_anchor,
                                  row.stable_anchor, row.kind};
            });
        if (found == model.query_index.stable_node_index_rows.end())
            return nullptr;
        const auto& row = model.node_index[*found];
        if (std::tuple{model.functions[row.function_index].function_anchor, row.stable_anchor, row.kind} != key ||
            row.function_index != function_index)
            return nullptr;
        return &row;
    }

    // Legacy references without a node digest remain resolvable only by their content-qualified local ID.
    const auto local_key = std::tuple{function_index, node.kind, node.local_id};
    const auto found = std::ranges::lower_bound(
        model.node_index, local_key, {}, [](const SemanticNodeIndexEntry& row) {
            return std::tuple{row.function_index, row.kind, row.local_id};
        });
    if (found == model.node_index.end() ||
        std::tie(found->function_index, found->kind, found->local_id) != local_key ||
        (!node.node_anchor.empty() && found->stable_anchor != node.node_anchor))
        return nullptr;
    return &*found;
}

/// Builds the stable source reference represented by one model occurrence.
/// @param model Model whose function manifest and occurrence table own the requested row.
/// @param occurrence_index Dense row in ProgramSemanticModel::occurrences.
/// @return Content-qualified node reference that does not contain process-local graph revisions.
/// @errors Returns invalid_argument when occurrence_index or its function manifest reference is out of range.
[[nodiscard]] inline Result<StableGlobalDfgNodeRef> stable_node_reference(
    const ProgramSemanticModel& model, std::uint32_t occurrence_index) {
    if (occurrence_index >= model.occurrences.size())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic occurrence index is outside the model"));
    const auto& occurrence = model.occurrences[occurrence_index];
    if (occurrence.function_index >= model.functions.size())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic occurrence references a missing function manifest"));
    const auto& function = model.functions[occurrence.function_index];
    const auto key = std::tuple{occurrence.function_index, occurrence.kind, occurrence.local_id};
    const auto found = std::ranges::lower_bound(
        model.node_index, key, {}, [](const SemanticNodeIndexEntry& entry) {
            return std::tuple{entry.function_index, entry.kind, entry.local_id};
        });
    if (found == model.node_index.end() ||
        std::tie(found->function_index, found->kind, found->local_id) != key ||
        found->occurrence_index != occurrence_index)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic occurrence has no canonical node-index row"));
    return StableGlobalDfgNodeRef{function.function_anchor, function.function_content_id,
                                  occurrence.kind, occurrence.local_id, std::nullopt, found->stable_anchor};
}

/// Builds a content-qualified reference for one persisted CFG edge identity.
/// @param model Model owning the edge identity and its function manifest.
/// @param edge_index Dense row in ProgramSemanticModel::cfg_edge_identities.
/// @return Stable edge reference or invalid_argument if the directory row is inconsistent.
[[nodiscard]] inline Result<StableGlobalDfgEdgeRef> stable_cfg_edge_reference(
    const ProgramSemanticModel& model, std::uint32_t edge_index) {
    if (edge_index >= model.cfg_edge_identities.size())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic CFG edge index is outside the model"));
    const auto& edge = model.cfg_edge_identities[edge_index];
    if (edge.function_index >= model.functions.size() || edge.stable_anchor.empty())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic CFG edge identity is incomplete"));
    const auto& function = model.functions[edge.function_index];
    return StableGlobalDfgEdgeRef{function.function_anchor, function.function_content_id,
                                  edge.stable_anchor, edge.local_id};
}

/// Resolves a durable CFG edge reference to its current function-local edge ID.
/// @param model Model generation that owns the edge directory and current content manifests.
/// @param edge Stable edge reference produced for an earlier or current model generation.
/// @return Current local edge ID when owner content and canonical edge identity still match; otherwise no value.
[[nodiscard]] inline std::optional<GlobalDfgId> resolve_stable_cfg_edge(
    const ProgramSemanticModel& model, const StableGlobalDfgEdgeRef& edge) {
    if (edge.function_anchor.empty() || edge.function_content_id.empty())
        return std::nullopt;
    const auto function = std::ranges::find(model.functions, edge.function_anchor,
                                            &SemanticFunctionManifest::function_anchor);
    if (function == model.functions.end() || function->function_content_id != edge.function_content_id)
        return std::nullopt;
    const auto key = std::tuple{function->function_anchor, edge.edge_anchor};
    if (!edge.edge_anchor.empty() && !model.query_index.stable_cfg_edge_index_rows.empty()) {
        const auto found = std::ranges::lower_bound(
            model.query_index.stable_cfg_edge_index_rows, key, {}, [&](std::uint32_t row_index) {
                const auto& row = model.cfg_edge_identities[row_index];
                return std::tuple{model.functions[row.function_index].function_anchor, row.stable_anchor};
            });
        if (found == model.query_index.stable_cfg_edge_index_rows.end())
            return std::nullopt;
        const auto& row = model.cfg_edge_identities[*found];
        if (std::tuple{model.functions[row.function_index].function_anchor, row.stable_anchor} != key ||
            row.function_index != static_cast<std::uint32_t>(function - model.functions.begin()))
            return std::nullopt;
        return row.local_id;
    }

    const auto function_index = static_cast<std::uint32_t>(function - model.functions.begin());
    const auto found = std::ranges::find_if(model.cfg_edge_identities, [&](const auto& row) {
        return row.function_index == function_index && row.local_id == edge.local_id;
    });
    if (found == model.cfg_edge_identities.end() ||
        (!edge.edge_anchor.empty() && found->stable_anchor != edge.edge_anchor))
        return std::nullopt;
    return found->local_id;
}

/// Creates a durable reference for one interned global-storage identity.
/// @param model Model owning the canonical global-storage directory.
/// @param storage_index Dense row in ProgramSemanticModel::global_storage_identities.
/// @return Stable content-addressed range reference or invalid_argument for an absent/invalid row.
[[nodiscard]] inline Result<StableGlobalStorageRef> stable_global_storage_reference(
    const ProgramSemanticModel& model, std::uint32_t storage_index) {
    if (storage_index >= model.global_storage_identities.size())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic global-storage index is outside the model"));
    const auto& storage = model.global_storage_identities[storage_index];
    if (storage.stable_anchor.empty() || storage.canonical_identity.empty())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic global-storage identity is incomplete"));
    return StableGlobalStorageRef{storage.stable_anchor, storage.canonical_identity, storage.stability};
}

/// Resolves one global-storage reference after snapshot reload or image relocation.
/// @param model Model whose current range directory is queried.
/// @param storage Stable range reference containing both its digest and collision-verification material.
/// @return Current directory row when both canonical identity components match; otherwise no value.
[[nodiscard]] inline std::optional<std::uint32_t> resolve_stable_global_storage(
    const ProgramSemanticModel& model, const StableGlobalStorageRef& storage) {
    const auto& rows = model.query_index.stable_global_storage_index_rows;
    const auto found = std::ranges::lower_bound(rows, storage.storage_anchor, {}, [&](std::uint32_t row_index) {
        return model.global_storage_identities[row_index].stable_anchor;
    });
    if (found == rows.end())
        return std::nullopt;
    const auto& row = model.global_storage_identities[*found];
    if (row.stable_anchor != storage.storage_anchor || row.canonical_identity != storage.canonical_identity ||
        row.stability != storage.stability)
        return std::nullopt;
    return *found;
}

/// Bounds whole-program model construction and controls whether recoverable frontiers may be published.
struct ClassRecoveryBuildPolicy final {
    /// Maximum number of function graphs accepted in one build.
    std::uint64_t maximum_functions{200000U};
    /// Maximum number of total operations and values retained in the in-memory staging model.
    std::uint64_t maximum_occurrences{100000000U};
    /// Maximum memory accesses retained as field observations.
    std::uint64_t maximum_field_observations{10000000U};
    /// Maximum number of bounded Global DFG value-flow, memory-state, and slice queries used by semantic recovery.
    std::uint64_t maximum_value_flow_queries{1000000U};
    /// Maximum number of semantic worklist steps before the result is marked partial.
    std::uint64_t maximum_work_items{100000000U};
    /// Maximum productive overlay epochs used to discover indirect targets exposed by earlier callees.
    std::uint32_t maximum_static_dispatch_feedback_rounds{8U};
    /// Optional query-local target facts that seed one fresh semantic build without mutating Global DFG's registry.
    /// Rows must name installed indirect-call boundaries; this supports deterministic overlays and external analysis
    /// producers while preserving the Global DFG graph revision. Automatic discovery can add candidates afterward.
    std::vector<GlobalDfgAnalysisCallTargetFact> initial_analysis_call_targets;
    /// Maximum number of logical fields followed through nested pointer loads.
    std::uint32_t maximum_pointer_depth{32U};
    /// Maximum transfer-graph hops for propagating pointer and type-use interpretations across exact value/call relations.
    /// This separate bound keeps long call relays from consuming the nested pointer-field depth budget.
    std::uint32_t maximum_pointer_transfer_depth{100000U};
    /// Maximum SSA definition steps used to normalize one address expression, independent of pointer dereferences.
    std::uint32_t maximum_address_expression_depth{64U};
    /// Base interprocedural query budgets; build pins coherent graph and target revisions on every query.
    GlobalDfgQueryPolicy query;
    /// Complete lifetime-effect summaries for exact external code addresses; other external effects remain unknown.
    std::vector<SemanticExternalLifetimeEffectContract> external_lifetime_effect_contracts;
    /// Exact external code targets proven to perform no memory writes; other effects remain unknown.
    std::vector<SemanticExternalMemoryNoWriteContract> external_memory_no_write_contracts;
    /// Explicit, per-registration relations for callbacks invoked later by opaque external dispatchers.
    std::vector<SemanticExternalCallbackRelationContract> external_callback_relation_contracts;
    /// True to return a partial model with explicit frontiers when a work budget is reached.
    bool allow_partial_results{true};
    /// Optional cancellation check invoked between graph and fixed-point stages.
    std::function<bool()> is_cancelled;
};

/// Caps iterative static target discovery independently from the general semantic work-item budget.
inline constexpr std::uint32_t semantic_static_dispatch_feedback_round_limit{64U};

/// Records one exact or explicitly incomplete sequence of argument bindings from callers to a queried callee.
struct SemanticInvocationContextRoute final {
    /// Call-argument relation rows ordered from the outermost represented caller toward the queried function.
    std::vector<std::uint32_t> call_binding_relation_indexes;
    /// Guard contexts aligned with the binding rows; UINT32_MAX denotes a binding with no known guard context.
    std::vector<std::uint32_t> context_ids;
    /// Weakest evidence among the represented argument bindings.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// True only when every hop preserves one complete bit range and no cycle, unmapped value, or budget cut occurred.
    /// The strength field separately retains whether this exact route is must, may, or weaker evidence.
    bool exact_complete{};
    /// Stable bounded reason when the route cannot safely project every caller predicate to the queried object.
    std::string incomplete_reason;
};

/// Returns every contextual interpretation associated with one stable source node.
struct SemanticNodeViews final {
    /// Stable source identity that was queried.
    StableGlobalDfgNodeRef node;
    /// Exact-value group when the source node has proven full-width identity.
    std::optional<std::uint32_t> exact_value_group;
    /// Semantic quantity group when a supported propagation rule connected the source node.
    std::optional<std::uint32_t> semantic_domain;
    /// Object/type views associated with this value occurrence.
    std::vector<std::uint32_t> object_groups;
    /// Context facts that qualify this view; separate vector rows returned by the query are alternatives.
    /// Exact invocation routes include their ordered caller contexts plus local field contexts, while route strength
    /// retains whether this alternative is must or may.
    std::vector<std::uint32_t> contexts;
    /// One alternative caller-to-callee route, when this object view is reached through argument boundaries.
    /// Fully mapped routes may jointly apply their ordered contexts; incomplete routes are provenance only and their
    /// outer predicates must not be projected onto this node. The route strength is never upgraded by projection.
    std::optional<SemanticInvocationContextRoute> invocation_route;
    /// True when every discovered invocation-route alternative fit within the query's bounded route search.
    bool invocation_route_alternatives_complete{true};
    /// Bounded reason explaining why additional invocation alternatives may have been omitted.
    std::string invocation_route_incomplete_reason;
    /// Relation-table rows whose endpoint or boundary is this source occurrence.
    std::vector<std::uint32_t> relation_indexes;
    /// Field-table rows whose operation or contents endpoint is this source occurrence.
    std::vector<std::uint32_t> field_indexes;
    /// Current memory-state rows whose access point, reaching STORE, or value is this occurrence.
    std::vector<std::uint32_t> memory_state_fact_indexes;
    /// Points-to constraints touching this node as a pointer or supporting route.
    std::vector<std::uint32_t> points_to_fact_indexes;
    /// Escape constraints naming this node as a pointer or publishing boundary.
    std::vector<std::uint32_t> escape_fact_indexes;
    /// Type-use evidence rows directly constraining this source occurrence.
    std::vector<std::uint32_t> type_evidence_indexes;
    /// Explicit machine-use role rows whose subject or provenance is this source occurrence.
    std::vector<std::uint32_t> use_observation_indexes;
    /// Frontier rows that explain unresolved interpretations affecting this occurrence.
    std::vector<std::uint32_t> frontier_indexes;
    /// True when no specific interpretation was discovered but the source occurrence is indexed.
    bool explicitly_unknown{};
};

/// Describes one offset-based page for model queries with checked client-controlled limits.
struct SemanticQueryPage final {
    /// Zero-based row offset into a deterministic query result.
    std::uint64_t offset{};
    /// Maximum number of rows returned by one call.
    std::uint32_t limit{256U};
};

/// Returns one deterministic page of copied model facts and its complete matching-row count.
/// @tparam Fact Compact public fact type owned by the immutable model generation.
template <typename Fact>
struct SemanticFactPage final {
    /// Requested page offset after filtering and canonical ordering.
    std::uint64_t offset{};
    /// Total number of rows matching the query before pagination.
    std::uint64_t total_count{};
    /// Rows copied from the model for this page only.
    std::vector<Fact> rows;
};

/// Summarizes accessed byte coordinates without claiming that observed accesses reveal an object's full extent.
struct SemanticObservedAccessEnvelope final {
    /// Lowest signed owner-relative byte offset among the included physical memory accesses, when any exist.
    std::optional<std::int64_t> lowest_observed_offset;
    /// Highest exclusive end among the included static access bases; dynamic index terms can reach farther.
    std::optional<std::int64_t> highest_observed_access_end_exclusive;
    /// True when at least one contributing field has a runtime-dependent array/index term.
    bool has_dynamic_index_terms{};
    /// True when the static base/end envelope is representable; dynamic indexed reach is separately flagged and unbounded.
    bool summary_complete{};
    /// Exact allocation/object extent is absent unless independent machine evidence proves it; largest access alone
    /// is never promoted to a complete source layout size.
    std::optional<std::uint64_t> exact_object_extent_bytes;
};

/// Groups the self-contained parts of one candidate object view into page-bounded query results.
struct SemanticObjectGroupView final {
    /// Dense object-group identity selected by the caller.
    std::uint32_t id{};
    /// Root machine values that support this object interpretation.
    std::vector<std::uint32_t> root_occurrences;
    /// Related contextual object views; these do not imply type equality.
    std::vector<std::uint32_t> related_object_groups;
    /// Whether the view retains unresolved owner, field, or context dependencies.
    bool incomplete{};
    /// True when a recursive call component can reuse this abstract stack frame across dynamic activations.
    bool stack_activation_ambiguous{};
    /// Observed layout-shape candidate, if the view has at least one machine field observation.
    std::optional<std::uint32_t> observed_layout_shape;
    /// Machine-supported storage origin; absent when the root region or lifetime is not established.
    std::optional<SemanticObjectOrigin> origin;
    /// Interned region containing this object view, if the builder has machine-supported address evidence.
    std::optional<std::uint32_t> abstract_region;
    /// Compact access envelope computed over every owned field row, independent of the requested page.
    SemanticObservedAccessEnvelope observed_access_envelope;
    /// Page of actual field observations owned by this view.
    SemanticFactPage<SemanticFieldObservation> fields;
    /// Page of current memory-state facts applying at this object's field-access points.
    SemanticFactPage<SemanticMemoryStateFact> memory_state_facts;
    /// Points-to memberships introduced by this group's roots and pointer-valued fields.
    SemanticFactPage<SemanticPointsToFact> points_to_facts;
    /// Escape routes that publish or return pointers into this group's region.
    SemanticFactPage<SemanticEscapeFact> escape_facts;
    /// Page of relations touching this view's roots or fields.
    SemanticFactPage<SemanticRelationFact> relations;
    /// Page of type-use constraints attached to this view's roots or fields.
    SemanticFactPage<SemanticTypeEvidence> type_evidence;
    /// Page of unresolved dependencies attached to this view.
    SemanticFactPage<SemanticFrontier> frontiers;
};

/// Selects the root and hard work bounds for a finite recursive type-shape graph query.
struct SemanticRegularTypeGraphQuery final {
    /// Candidate object view whose field slots start the graph expansion.
    std::uint32_t root_group{};
    /// Optional caller or guard context; UINT32_MAX means include every compatible alternative.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Maximum contextual object-view states returned by this query.
    std::uint32_t maximum_nodes{256U};
    /// Maximum field-to-content/pointee transitions returned by this query.
    std::uint32_t maximum_edges{1024U};
    /// Maximum context-compatible machine type-use references attached to returned field routes.
    std::uint32_t maximum_type_evidence{4096U};
};

/// Identifies one contextual object-view state in a finite regular type-shape graph.
struct SemanticRegularTypeGraphNode final {
    /// Candidate object group represented by this graph node; this is not a nominal type identity.
    std::uint32_t object_group_id{};
    /// Contextual route represented by this state, or UINT32_MAX when alternatives are unconstrained.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Strength of the route used to reach this node from the selected root.
    SemanticEvidenceStrength path_strength{SemanticEvidenceStrength::must};
    /// Strongly connected component ID when this candidate shape participates in a recursive cycle.
    std::optional<std::uint32_t> recursive_component;
};

/// States which evidence justifies one field-content route in a regular type-shape graph.
enum class SemanticRegularTypeGraphEdgeKind : std::uint8_t {
    /// A field observation exposes a contents value, but no candidate pointee view was recovered.
    field_contents,
    /// A points-to inclusion fact connects field contents to one possible target view or region.
    points_to_target,
    /// The exact field contents occurrence is also the root value of the containing object view.
    same_root_value,
};

/// Describes one field-content and optional points-to transition without equating the source and target views.
struct SemanticRegularTypeGraphEdge final {
    /// Index of the containing object-view state in the query-local node vector.
    std::uint32_t source_node_index{};
    /// Evidence class that justifies the contents, points-to, or exact root-value reference.
    SemanticRegularTypeGraphEdgeKind kind{SemanticRegularTypeGraphEdgeKind::field_contents};
    /// Index of the target object-view state, absent when no target group was recovered or the node cap was reached.
    std::optional<std::uint32_t> target_node_index;
    /// Target candidate group retained even when its contextual node could not be added within the node budget.
    std::optional<std::uint32_t> target_object_group;
    /// Source-model field observation that establishes this offset and access width.
    std::uint32_t field_index{};
    /// Value occurrence supplying the field contents, absent for address-only observations.
    std::optional<std::uint32_t> content_occurrence;
    /// Points-to row supporting the target, absent when the field has no known pointer target.
    std::optional<std::uint32_t> points_to_fact_index;
    /// Abstract target region when points-to analysis found one, even if it has no object-view node.
    std::optional<std::uint32_t> target_region_id;
    /// Context qualifying this field/target route, or UINT32_MAX when no context was recovered.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Local context of the original machine field reached through the projection chain. It stays separate from
    /// context_id because caller and source guards belong to different functions and are not one conjunction.
    std::optional<std::uint32_t> projection_source_context_id;
    /// Conservative route certainty after combining field and points-to evidence.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// True when the points-to target set can include unrepresented regions.
    bool target_set_open{true};
    /// Model-local indexes of compatible type-use facts about the field-content value on this route.
    std::vector<std::uint32_t> type_evidence_indexes;
};

/// Returns a bounded finite graph of candidate object layouts and pointer-field targets.
struct SemanticRegularTypeGraph final {
    /// Semantic-model generation that owns every group, field, occurrence, and points-to handle below.
    std::string model_id;
    /// Query-local node index for the requested root object group.
    std::uint32_t root_node_index{};
    /// Contextual object-view states; recursive references point to existing indexes instead of expanding trees.
    std::vector<SemanticRegularTypeGraphNode> nodes;
    /// Field-to-content and field-to-pointee transitions with exact source fact indexes.
    std::vector<SemanticRegularTypeGraphEdge> edges;
    /// Number of recursive strongly connected components in the returned graph.
    std::uint32_t recursive_component_count{};
    /// Number of contextual group states dequeued during expansion.
    std::uint64_t traversed_group_states{};
    /// Number of compatible type-use fact references retained on field routes.
    std::uint32_t attached_type_evidence_count{};
    /// False when the model or query work bounds leave part of the graph unresolved.
    bool complete{};
    /// Stable reason such as node_budget, edge_budget, or source_model_partial; empty when complete.
    std::string truncation_reason;
};

/// Returns the bounded descriptor and provenance pages for one structural layout candidate.
struct SemanticObservedLayoutShapeView final {
    /// Dense candidate identity in the owning ProgramSemanticModel generation.
    std::uint32_t id{};
    /// Whether every member object view is free of a known unresolved path or field frontier.
    bool all_member_groups_complete{};
    /// Byte-coordinate envelope across the canonical physical slots; this does not prove source allocation size.
    SemanticObservedAccessEnvelope observed_access_envelope;
    /// Canonical byte/bit slots with machine-use summaries.
    SemanticFactPage<SemanticObservedLayoutField> fields;
    /// Distinct object views that share this observed signature; membership does not imply SameType.
    SemanticFactPage<std::uint32_t> object_groups;
    /// Source field rows that support the signature, suitable for provenance expansion.
    SemanticFactPage<std::uint32_t> support_field_indexes;
};

/// Returns the bounded evidence needed to explain one stable source node to a client.
struct SemanticExplanation final {
    /// Durable source identity requested by the client.
    StableGlobalDfgNodeRef node;
    /// True when the stable reference resolves in this model generation; false means it is absent or stale.
    bool source_present{};
    /// Context-separated semantic views retained for the source node.
    std::vector<SemanticNodeViews> views;
    /// Relations directly involving the node or one of its field observations.
    SemanticFactPage<SemanticRelationFact> relations;
    /// Static-image reads directly requested by a LOAD node or referenced by this node's CALLIND target facts.
    SemanticFactPage<SemanticMachineDataReadFact> machine_data_reads;
    /// Indirect-call target alternatives directly owned by this CALLIND operation.
    SemanticFactPage<SemanticIndirectCallTargetFact> indirect_call_targets;
    /// Optional table[-1] metadata evidence associated with this CALLIND, if any address-point probe applied.
    SemanticFactPage<SemanticVirtualTableMetadataFact> virtual_table_metadata;
    /// Memory observations whose operation or payload is the requested node.
    SemanticFactPage<SemanticFieldObservation> fields;
    /// Current memory-state facts whose access, source STORE, or value references the requested node.
    SemanticFactPage<SemanticMemoryStateFact> memory_state_facts;
    /// Type-use constraints directly attached to the node.
    SemanticFactPage<SemanticTypeEvidence> type_evidence;
    /// Machine operand and boundary roles directly attached to the node.
    SemanticFactPage<SemanticUseObservation> use_observations;
    /// Unresolved dependencies directly attached to the node.
    SemanticFactPage<SemanticFrontier> frontiers;
};

/// Provides automatic whole-program semantic indexing over the existing isolated Global DFG service.
class IClassRecoveryService {
public:
    /// Releases a service implementation through the backend-independent contract.
    virtual ~IClassRecoveryService() = default;

    /// Builds one deterministic semantic model without caller-selected roots or family labels.
    /// @param global_dfg Coherent function-graph service used as the authoritative machine graph.
    /// @param program_identity Stable caller-supplied identity for the image or function corpus.
    /// @param policy Function, occurrence, access, work and cancellation limits for the staging generation.
    /// @param source_manifest Optional provider-established architecture and module mappings; absent mappings remain
    ///        unknown and never get guessed from function names or graph contents.
    /// @return Immutable value-only model whose references remain valid after graph bodies are released.
    /// @errors Returns invalid_argument for malformed policy/identity, resource_unavailable for a changing graph
    /// inventory, cancelled for explicit cancellation, and resource_unavailable when a hard work limit is reached.
    [[nodiscard]] virtual Result<std::shared_ptr<const ProgramSemanticModel>> build(
        IGlobalDataFlowService& global_dfg, std::string_view program_identity,
        const ClassRecoveryBuildPolicy& policy = {},
        const SemanticProgramSourceManifest& source_manifest = {}) = 0;

    /// Continues the value-only pointer dependency worklist of a partial generation without reacquiring graph bodies.
    /// @param partial_model Immutable generation returned by build or an earlier resume call.
    /// @param additional_work_items Maximum number of queued dependency rows to process in this delta pass.
    /// @return A new immutable generation with newly derived points-to and escape facts and any remaining work.
    /// @errors Returns invalid_argument for a stale/malformed generation, zero budget, or invalid pending dependency;
    ///         the input model is never modified and other unresolved analysis limits remain explicit in frontiers.
    [[nodiscard]] virtual Result<std::shared_ptr<const ProgramSemanticModel>> resume_pending_dependencies(
        const ProgramSemanticModel& partial_model, std::uint64_t additional_work_items) = 0;

    /// Reprojects a machine-derived model with a complete replacement set of reversible client hypotheses.
    /// @param machine_model Immutable model whose machine observations and graph identities remain authoritative.
    /// @param hypotheses Full active hypothesis set for the derived generation; an empty span removes all client input.
    /// @return New immutable model containing separately marked hypothesis rows and rebuilt query postings.
    /// @errors Returns invalid_argument for stale source references, conflicting hypothesis shapes, duplicate IDs,
    ///         invalid field ranges, or a malformed source model; the input model is never modified.
    [[nodiscard]] virtual Result<std::shared_ptr<const ProgramSemanticModel>> apply_user_hypotheses(
        const ProgramSemanticModel& machine_model,
        std::span<const SemanticUserHypothesis> hypotheses) = 0;

    /// Resolves one durable node reference to all supported contexts and semantic views.
    /// @param model Immutable model generation that owns the requested result.
    /// @param node Stable identity previously issued for this program input.
    /// @return Context-separated views with exact caller-to-callee route provenance, or an empty vector when the
    ///         body/content anchor is not in this model. Incomplete routes remain provenance and do not project
    ///         outer caller contexts onto the queried object.
    /// @errors Returns invalid_argument for malformed digests and resource_exhausted for an invalid page limit.
    [[nodiscard]] virtual Result<std::vector<SemanticNodeViews>> find_node_views(
        const ProgramSemanticModel& model, const StableGlobalDfgNodeRef& node,
        SemanticQueryPage page = {}) const = 0;

    /// Resolves one object-group identity to its fields, type-use constraints, relations, and frontiers.
    /// @param model Immutable model generation owning the requested group and all provenance handles.
    /// @param group_id Dense object-group identity from this model.
    /// @param page Common offset and maximum result size applied independently to each fact category.
    /// @return Group header plus bounded evidence pages, or invalid_argument when group_id is absent.
    /// @errors Returns invalid_argument for an invalid page or out-of-range group identity.
    [[nodiscard]] virtual Result<SemanticObjectGroupView> get_group(
        const ProgramSemanticModel& model, std::uint32_t group_id,
        SemanticQueryPage page = {}) const = 0;

    /// Expands candidate object views into a bounded finite graph of field contents and possible pointee views.
    /// @param model Immutable semantic generation owning all referenced facts.
    /// @param query Root group, optional context, and strict graph node/edge/type-use budgets.
    /// @return Context-qualified graph whose recursive references point to existing nodes; its edges retain field
    /// and points-to provenance plus references to compatible field-content type-use facts; no edge implies SameType
    /// or SameObject.
    /// @errors Returns invalid_argument for a stale model index, invalid root/context, or a zero/oversized budget.
    [[nodiscard]] virtual Result<SemanticRegularTypeGraph> query_regular_type_graph(
        const ProgramSemanticModel& model, SemanticRegularTypeGraphQuery query) const = 0;

    /// Resolves an observed-layout shape into bounded descriptors, members, and supporting machine field rows.
    /// @param model Immutable semantic generation owning the selected shape and all returned handles.
    /// @param shape_id Dense layout-shape identity from this model generation.
    /// @param page Common offset and limit applied independently to descriptors, object groups, and support rows.
    /// @return Shape summary plus deterministic evidence pages, or invalid_argument for a missing shape/page.
    /// @errors Returns invalid_argument for invalid page, shape identity, or stale/malformed model query indexes.
    [[nodiscard]] virtual Result<SemanticObservedLayoutShapeView> get_observed_layout_shape(
        const ProgramSemanticModel& model, std::uint32_t shape_id,
        SemanticQueryPage page = {}) const = 0;

    /// Queries field observations across the model or narrows them to one group and/or node occurrence.
    /// @param model Immutable model generation whose compact field table is queried.
    /// @param group_id Optional owner group filter.
    /// @param occurrence Optional operation or content occurrence filter.
    /// @param page Offset and maximum result size for the deterministic filtered sequence.
    /// @return Matching field observations and their pre-pagination count.
    /// @errors Returns invalid_argument for an invalid page or filter handle.
    [[nodiscard]] virtual Result<SemanticFactPage<SemanticFieldObservation>> query_fields(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> group_id = std::nullopt,
        std::optional<std::uint32_t> occurrence = std::nullopt,
        SemanticQueryPage page = {}) const = 0;

    /// Queries machine-use roles across the model or for one subject, operation, or boundary occurrence.
    /// @param model Immutable semantic generation whose explicit use-role table is queried.
    /// @param occurrence Optional subject/provenance/related value occurrence restriction.
    /// @param page Offset and maximum row count for the deterministic filtered sequence.
    /// @return Matching role observations and their pre-pagination count.
    /// @errors Returns invalid_argument for an invalid page or occurrence handle.
    [[nodiscard]] virtual Result<SemanticFactPage<SemanticUseObservation>> query_use_observations(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> occurrence = std::nullopt,
        SemanticQueryPage page = {}) const = 0;

    /// Queries current memory-state facts globally or by owner group/access/source/value occurrence.
    /// @param model Immutable semantic generation whose state facts are queried.
    /// @param group_id Optional candidate owner group restriction.
    /// @param occurrence Optional access, reaching STORE, or stored-value occurrence restriction.
    /// @param page Offset and maximum result size for the deterministic filtered sequence.
    /// @return Matching state facts and the complete pre-pagination count.
    /// @errors Returns invalid_argument for an invalid page, group, or occurrence handle.
    [[nodiscard]] virtual Result<SemanticFactPage<SemanticMemoryStateFact>> query_memory_state_facts(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> group_id = std::nullopt,
        std::optional<std::uint32_t> occurrence = std::nullopt,
        SemanticQueryPage page = {}) const = 0;

    /// Classifies overlap between two field observations without inferring source-language type compatibility.
    /// @param model Immutable semantic generation that owns the field and abstract-region handles.
    /// @param left_field_index First physical memory access in the generation's field table.
    /// @param right_field_index Second physical memory access in the generation's field table.
    /// @return Exact, partial, possible, disjoint, or unresolved byte-range alias evidence with bit mappings.
    /// @errors Returns invalid_argument for a stale model index or either field handle.
    [[nodiscard]] virtual Result<SemanticMemoryAliasResult> query_memory_alias(
        const ProgramSemanticModel& model, std::uint32_t left_field_index,
        std::uint32_t right_field_index) const = 0;

    /// Materializes a session-local Global DFG overlay from exact process-global/TLS fields and trusted no-write facts.
    /// @param model Immutable semantic generation supplying stable region identities and field coordinates.
    /// @param global_dfg Current graph service whose matching body revisions will own the returned access handles.
    /// @param session_identity Nonempty analysis-session identifier used to isolate query caches and telemetry.
    /// @return Immutable overlay bound to the model's target snapshot. Ambiguous, dynamic, stack-frame, or open field
    ///         addresses are omitted; exact external memory no-write contracts are included as direct-call facts.
    ///         TLS coordinates name a per-thread template, not one concrete thread's runtime instance.
    /// @errors Returns invalid_argument for a stale/malformed model or empty session identity, conflict when the
    ///         model and graph service revisions differ, and propagates graph-lease acquisition failures.
    [[nodiscard]] virtual Result<std::shared_ptr<const GlobalDfgQueryAnalysisMemoryOverlay>>
    create_memory_region_overlay(const ProgramSemanticModel& model, IGlobalDataFlowService& global_dfg,
                                 std::string_view session_identity) const = 0;

    /// Queries possible pointer targets globally or for a particular pointer occurrence.
    /// @param model Immutable semantic generation whose inclusion facts are queried.
    /// @param occurrence Optional pointer or provenance occurrence restriction.
    /// @param page Offset and maximum row count for the deterministic filtered sequence.
    /// @return Matching points-to rows with a complete pre-pagination count.
    /// @errors Returns invalid_argument for an invalid page, occurrence, or stale query index.
    [[nodiscard]] virtual Result<SemanticFactPage<SemanticPointsToFact>> query_points_to_facts(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> occurrence = std::nullopt,
        SemanticQueryPage page = {}) const = 0;

    /// Queries possible region escapes globally or by region, pointer value, or boundary occurrence.
    /// @param model Immutable semantic generation whose escape facts are queried.
    /// @param region_id Optional abstract region restriction.
    /// @param occurrence Optional pointer or publishing boundary occurrence restriction.
    /// @param page Offset and maximum row count for the deterministic filtered sequence.
    /// @return Matching escape rows with a complete pre-pagination count.
    /// @errors Returns invalid_argument for an invalid page or filter handle.
    [[nodiscard]] virtual Result<SemanticFactPage<SemanticEscapeFact>> query_escape_facts(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> region_id = std::nullopt,
        std::optional<std::uint32_t> occurrence = std::nullopt,
        SemanticQueryPage page = {}) const = 0;

    /// Queries semantic relations touching one occurrence, optionally narrowed to a relation category.
    /// @param model Immutable model generation whose relation table is queried.
    /// @param occurrence Optional source, destination, or boundary occurrence filter.
    /// @param kind Optional typed relation filter.
    /// @param page Offset and maximum result size for the deterministic filtered sequence.
    /// @return Matching relation facts and their pre-pagination count.
    /// @errors Returns invalid_argument for an invalid page or occurrence handle.
    [[nodiscard]] virtual Result<SemanticFactPage<SemanticRelationFact>> query_relations(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> occurrence = std::nullopt,
        std::optional<SemanticRelationKind> kind = std::nullopt,
        SemanticQueryPage page = {}) const = 0;

    /// Queries the exact call argument and return substitutions qualified by one imported caller context.
    /// @param model Immutable semantic generation owning the context, relation rows, and compact query postings.
    /// @param context_id Dense typed guard/invocation context used by the binding relation rows.
    /// @param page Offset and maximum result count for the deterministic context-local binding sequence.
    /// @return Bounded primary call-binding relations and their complete matching-row count.
    /// @errors Returns invalid_argument for an invalid page, context handle, or stale model query index.
    [[nodiscard]] virtual Result<SemanticFactPage<SemanticRelationFact>> query_context_call_bindings(
        const ProgramSemanticModel& model, std::uint32_t context_id,
        SemanticQueryPage page = {}) const = 0;

    /// Produces a bounded explanation of one durable node, including positive facts and unresolved frontiers.
    /// @param model Immutable model generation with the source node and evidence.
    /// @param node Stable source reference to explain.
    /// @param page Common offset and limit used for each explanation fact category.
    /// @return Context-separated views and bounded evidence rows for this node.
    /// @errors Returns invalid_argument for malformed query inputs and resource_exhausted for an invalid page.
    [[nodiscard]] virtual Result<SemanticExplanation> explain(
        const ProgramSemanticModel& model, const StableGlobalDfgNodeRef& node,
        SemanticQueryPage page = {}) const = 0;

    /// Propagates explicit semantic labels through only the relation categories approved by the caller.
    /// @param model Immutable machine-derived generation used to resolve the seed and proof relations.
    /// @param seeds Nonempty client-owned labels attached to valid source occurrences and optional contexts.
    /// @param policy Exact/domain/object/type propagation switches; false switches never infer a relation.
    /// @return Deterministic overlay whose bindings retain the originating seed and propagation relation.
    /// @errors Returns invalid_argument for stale model IDs, empty labels, or out-of-range occurrence/context IDs.
    [[nodiscard]] virtual Result<SemanticTagOverlay> build_tag_overlay(
        const ProgramSemanticModel& model, std::span<const SemanticTagSeed> seeds,
        const SemanticTagPropagationPolicy& policy = {}) const = 0;

    /// Encodes one model in a deterministic versioned representation for durable storage.
    /// @param model Complete or partial immutable semantic model to serialize.
    /// @param is_cancelled Optional nonblocking probe checked before validation, at bounded table rows, and during JSON
    ///                     output. It must not block or reenter the service.
    /// @return Canonical encoded bytes as a string, without source graph pointers or machine payloads.
    /// @errors Returns cancelled when the probe requests a stop, invalid_argument for noncanonical handles or a
    ///         throwing probe, and resource_unavailable for oversized data.
    [[nodiscard]] virtual Result<std::string> encode_snapshot(
        const ProgramSemanticModel& model, const std::function<bool()>& is_cancelled = {}) const = 0;

    /// Decodes and validates one durable semantic model snapshot.
    /// @param encoded_snapshot Versioned bytes previously returned by encode_snapshot.
    /// @param is_cancelled Optional nonblocking probe checked before parsing, during JSON parser events, and at
    ///                     bounded reconstructed-table rows. It must not block or reenter the service.
    /// @return Immutable validated model generation.
    /// @errors Returns cancelled when the probe requests a stop, invalid_argument for malformed, stale, unsupported
    ///         schema data or a throwing probe, and resource_unavailable when the snapshot exceeds the byte limit.
    [[nodiscard]] virtual Result<std::shared_ptr<const ProgramSemanticModel>> decode_snapshot(
        std::string_view encoded_snapshot, const std::function<bool()>& is_cancelled = {}) const = 0;
};

/// Bounds one durable artifact repository without coupling the contract to a filesystem implementation.
struct SemanticSnapshotStoreLimits final {
    /// Maximum encoded snapshot size accepted by one publication or load operation.
    std::size_t maximum_snapshot_bytes{256U * 1024U * 1024U};
    /// Maximum aggregate snapshot payload bytes plus preexisting untracked payload bytes in a file-backed repository.
    std::uint64_t maximum_store_bytes{4ULL * 1024ULL * 1024ULL * 1024ULL};
};

/// Stores immutable encoded PSM generations independently of Global DFG graph-body residency.
/// Implementations return content-addressed locators, validate bytes against the locator on reload, and make each
/// complete generation visible atomically. Semantic schema validation remains the responsibility of the codec.
class ISemanticSnapshotStore {
public:
    /// Destroys the capability through the owning storage implementation.
    virtual ~ISemanticSnapshotStore() = default;

    /// Publishes one bounded encoded snapshot as an immutable generation.
    /// @param encoded_snapshot Versioned bytes returned by IClassRecoveryService::encode_snapshot.
    /// @param is_cancelled Optional nonblocking cancellation probe; it may be called before storage work, while waiting
    ///                     for cross-process repository access, during one-time legacy quota migration, and immediately before
    ///                     atomic publication. It must not reenter this store.
    /// @return Stable content-addressed locator that can be used in a later load or erase operation.
    /// @errors Returns invalid_argument for an empty payload, invalid limits, or a throwing cancellation probe;
    ///         cancelled for requested cancellation, resource_unavailable for a byte budget or I/O failure, and
    ///         conflict only if a content-address collision is detected.
    [[nodiscard]] virtual Result<std::string> publish_snapshot(
        std::string_view encoded_snapshot, const std::function<bool()>& is_cancelled = {}) = 0;

    /// Loads and verifies one previously published immutable generation.
    /// @param locator Stable content-addressed locator previously returned by publish_snapshot.
    /// @return Encoded bytes whose SHA-256 digest matches the locator; callers decode the semantic schema separately.
    /// @errors Returns invalid_argument for a malformed locator or oversized stored bytes, resource_unavailable for a
    ///         missing artifact or I/O failure, and parse_failure when stored bytes no longer match their locator.
    [[nodiscard]] virtual Result<std::string> load_snapshot(std::string_view locator) const = 0;

    /// Removes one immutable generation so its occupied bytes become available to later publications.
    /// @param locator Stable content-addressed locator previously returned by publish_snapshot.
    /// @return Success when the generation has been removed; removing a missing generation is idempotent.
    /// @errors Returns invalid_argument for a malformed locator and resource_unavailable for an I/O failure.
    [[nodiscard]] virtual Result<void> erase_snapshot(std::string_view locator) = 0;
};

} // namespace recode::core::contracts
