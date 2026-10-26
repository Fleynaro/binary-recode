// Module purpose: Convert supported PE loader facts into the durable source identity contract consumed by PSM builds.
export module recode.service.class_recovery.source_manifest;

import std;
import recode.core.address;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.contracts.memory_provider;
import recode.core.contracts.pe_loader;
import recode.core.diagnostics;
import recode.core.hypothesis;
import recode.core.memory_region;
import recode.core.relocation;
import recode.runtime.telemetry;

namespace recode::services::class_recovery::semantic_source_manifest_detail {

using recode::core::DiagnosticCode;
using recode::core::Error;
using recode::core::HypothesisDigestBuilder;
using recode::core::Result;
using recode::core::contracts::PeLoadResult;
using recode::core::contracts::GlobalDfgMachineDataRegion;
using recode::core::contracts::GlobalDfgMachineDataRelocation;
using recode::core::contracts::GlobalDfgRelocationKind;
using recode::core::contracts::IMemoryProvider;
using recode::core::Relocation;
using recode::core::contracts::SemanticModuleImageMapping;
using recode::core::contracts::SemanticProgramSourceManifest;
namespace telemetry = recode::runtime::telemetry;

/// Hashes one canonical field using decimal byte length and a delimiter before its raw bytes.
/// @param digest Incremental digest currently collecting one canonical identity.
/// @param value Exact field text; length framing prevents ambiguity across adjacent fields.
void append_digest_component(HypothesisDigestBuilder& digest, std::string_view value) {
    digest.update(std::to_string(value.size()));
    digest.update(":");
    digest.update(value);
}

/// Encodes one unsigned integer with the same unambiguous component framing as string fields.
/// @param digest Incremental digest currently collecting one canonical identity.
/// @param value Unsigned source fact to add.
void append_digest_integer(HypothesisDigestBuilder& digest, std::uint64_t value) {
    append_digest_component(digest, std::to_string(value));
}

/// Validates a full lowercase SHA-256 digest without accepting abbreviated or caller-formatted identities.
/// @param value Artifact digest returned by the PE loader.
/// @return True only for exactly 64 lowercase hexadecimal characters.
[[nodiscard]] bool is_lowercase_sha256(std::string_view value) {
    return value.size() == 64U && std::ranges::all_of(value, [](char character) {
               return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
           });
}

/// Computes a bounded architecture identity from the fields selected by the PE loader.
/// @param loaded Validated loader result whose architecture facts identify this module.
/// @return Versioned SHA-256 identity independent of load address and process state.
[[nodiscard]] std::string pe_architecture_identity(const PeLoadResult& loaded) {
    HypothesisDigestBuilder digest;
    digest.update("recode.psm.pe_architecture_identity.v1");
    append_digest_component(digest, loaded.details.machine);
    append_digest_component(digest, loaded.architecture.language_id);
    append_digest_component(digest, loaded.architecture.compiler_spec_id);
    append_digest_component(digest, loaded.architecture.architecture_id);
    append_digest_integer(digest, loaded.architecture.pointer_size);
    append_digest_integer(digest, loaded.architecture.big_endian ? 1U : 0U);
    append_digest_component(digest, loaded.architecture.code_space.name());
    return "pe-target-architecture-sha256-v1-" + digest.finish();
}

/// Computes an image-set identity in stable module-identity order, excluding all current load bases.
/// @param manifest Validated module mappings collected from PE loader results.
/// @return Versioned SHA-256 identity for this complete, architecture-qualified module set.
[[nodiscard]] std::string pe_image_set_identity(const SemanticProgramSourceManifest& manifest) {
    std::vector<const SemanticModuleImageMapping*> modules;
    modules.reserve(manifest.modules.size());
    for (const auto& module : manifest.modules)
        modules.push_back(&module);
    std::ranges::sort(modules, {}, [](const SemanticModuleImageMapping* module) -> const std::string& {
        return module->module_identity;
    });

    HypothesisDigestBuilder digest;
    digest.update("recode.psm.pe_image_set_identity.v1");
    append_digest_component(digest, *manifest.target_architecture_identity);
    append_digest_integer(digest, modules.size());
    for (const auto* module : modules) {
        append_digest_component(digest, module->module_identity);
        append_digest_component(digest, module->image_content_id);
        append_digest_integer(digest, module->image_size);
    }
    return "pe-image-set-sha256-v1-" + digest.finish();
}

} // namespace recode::services::class_recovery::semantic_source_manifest_detail

export namespace recode::services::class_recovery {

using recode::core::contracts::GlobalDfgMachineDataRegion;
using recode::core::contracts::GlobalDfgMachineDataRelocation;
using recode::core::contracts::IMemoryProvider;

/// States whether the caller enumerated every PE module in the source program image set.
/// This is an explicit provider attestation; a list of loaded modules alone cannot prove completeness.
enum class PeModuleInventoryCoverage : std::uint8_t {
    /// The supplied module rows are known but may omit other program images.
    partial,
    /// The provider has independently established that every module in the image set is supplied.
    exhaustive,
};

/// Borrows one loaded PE result while associating it with its stable instance key and current mapped base.
struct PeModuleSourceInput final {
    /// Stable identity for this particular loaded module instance, distinct for duplicate mappings of one file.
    std::string module_identity;
    /// Loader result borrowed only for the duration of `build_pe_source_manifest`.
    std::reference_wrapper<const recode::core::contracts::PeLoadResult> loaded;
    /// Current address-space-qualified base of this image in the Global DFG generation being analyzed.
    recode::core::Address load_base;
};

/// Builds a canonical PSM source manifest from the supported PE loader's immutable artifact and architecture facts.
/// @param modules Loaded module facts and their generation-specific mapping bases.
/// @param coverage Explicit provider statement about whether the module list is exhaustive.
/// @return Validated manifest with architecture-qualified content IDs, or a typed diagnostic for inconsistent input.
/// @remarks The function hashes loader digests and bounded module metadata only; it never copies image bytes.
[[nodiscard]] recode::core::Result<recode::core::contracts::SemanticProgramSourceManifest>
build_pe_source_manifest(std::span<const PeModuleSourceInput> modules, PeModuleInventoryCoverage coverage);

/// Hard limits for materializing loader bytes into the Global DFG's owned machine-data snapshot.
inline constexpr std::uint64_t pe_machine_data_maximum_bytes = 256ULL * 1024ULL * 1024ULL;
inline constexpr std::uint32_t pe_machine_data_maximum_chunk_bytes = 64U * 1024U;

/// Borrows one PE source mapping and the immutable provider that supplies its exact original-base bytes.
struct PeModuleMemorySourceInput final {
    /// Module identity and generation-specific destination base.
    PeModuleSourceInput module;
    /// Immutable source provider captured from the same loader image as `module.loaded`.
    std::reference_wrapper<const IMemoryProvider> memory;
};

/// Bounds temporary and retained data while constructing a Global DFG image snapshot.
struct PeMachineDataMaterializationPolicy final {
    /// Maximum total exact bytes retained in the resulting snapshot; hard-capped at 256 MiB.
    std::uint64_t maximum_materialized_bytes{pe_machine_data_maximum_bytes};
    /// Maximum bytes requested from the provider by one read; hard-capped at 64 KiB.
    std::uint32_t read_chunk_bytes{pe_machine_data_maximum_chunk_bytes};
};

/// Describes whether every mapped PE byte could be represented by the current Global DFG relocation contract.
enum class PeMachineDataCoverage : std::uint8_t {
    /// Every mapped range and every relocation extent was represented exactly.
    complete,
    /// Unknown-width relocation entries caused the affected mapped suffixes to be withheld conservatively.
    partial_unknown_relocation_extent,
};

/// Exact mapped bytes and relocation expressions ready for atomic publication into Global DFG.
struct PeMachineDataSnapshot final {
    /// Owned mapped ranges, shifted to their generation-specific load bases.
    std::vector<GlobalDfgMachineDataRegion> regions;
    /// Relocation facts whose place and extent are known; unsupported formulas remain explicitly unknown.
    std::vector<GlobalDfgMachineDataRelocation> relocations;
    /// Number of exact bytes retained in `regions`.
    std::uint64_t materialized_byte_count{};
    /// Number of mapped bytes withheld after unknown-width relocation places.
    std::uint64_t omitted_unknown_extent_byte_count{};
    /// Count of loader relocation records whose field extent is unknown.
    std::uint32_t unknown_extent_relocation_count{};
    /// Coverage status of the materialized machine-data inventory.
    PeMachineDataCoverage coverage{PeMachineDataCoverage::complete};
};

/// Materializes a bounded, address-remapped PE byte inventory and converts its relocation facts for Global DFG.
/// @param modules Loaded PE facts, immutable source providers, and destination load bases.
/// @param policy Explicit upper bounds for retained image bytes and each provider read.
/// @return Exact Global DFG machine-data facts, or an error before any service publication occurs.
/// @remarks Unknown-width relocations quarantine the remainder of their mapped region instead of exposing bytes
///          that could be mistaken for unrelocated constants. HIGH/LOW/HIGHADJ forms keep a known extent but an
///          unknown value formula. HIGHLOW/DIR64 targets are decoded from exact source bytes and rebased when they
///          point into one uniquely identified input module.
[[nodiscard]] recode::core::Result<PeMachineDataSnapshot>
build_pe_machine_data_snapshot(std::span<const PeModuleMemorySourceInput> modules,
                               PeMachineDataMaterializationPolicy policy = {});

} // namespace recode::services::class_recovery

namespace recode::services::class_recovery::semantic_source_manifest_detail {

using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::MemoryRegion;
using recode::core::Relocation;

/// Holds provider metadata and the safe prefix of each mapped region after unknown-width relocation quarantine.
struct PeModuleMaterializationPlan final {
    const PeModuleMemorySourceInput* input{};
    std::vector<MemoryRegion> regions;
    std::vector<std::uint64_t> safe_region_sizes;
};

/// Connects one known-width loader relocation to its original and destination region coordinates.
struct PeRelocationMaterializationPlan final {
    std::size_t module_index{};
    std::size_t region_index{};
    const Relocation* source{};
    Address mapped_place;
};

/// Returns the exact image width encoded by the PE base-relocation type string.
/// @param relocation PE loader record whose type follows its public canonical naming format.
/// @return Numeric IMAGE_REL_BASED value, or no value for malformed/non-PE labels.
[[nodiscard]] std::optional<std::uint32_t> pe_base_relocation_type(const Relocation& relocation) {
    constexpr std::string_view prefix{"IMAGE_REL_BASED_"};
    if (!relocation.type.starts_with(prefix) || relocation.type.size() == prefix.size())
        return std::nullopt;
    std::uint32_t type{};
    const auto* first = relocation.type.data() + static_cast<std::ptrdiff_t>(prefix.size());
    const auto* last = relocation.type.data() + static_cast<std::ptrdiff_t>(relocation.type.size());
    const auto [end, error] = std::from_chars(first, last, type);
    if (error != std::errc{} || end != last)
        return std::nullopt;
    return type;
}

/// Compares the address and permission view returned by a memory provider with the load-result contract.
/// @param left PE load-result region.
/// @param right provider region.
/// @return True when mapped ranges and their access semantics agree exactly.
[[nodiscard]] bool same_mapped_region(const MemoryRegion& left, const MemoryRegion& right) noexcept {
    return left.range == right.range && left.permissions.readable == right.permissions.readable &&
           left.permissions.writable == right.permissions.writable &&
           left.permissions.executable == right.permissions.executable;
}

/// Decodes a little-endian unsigned value from a mapped relocation slot.
/// @param bytes Exact bytes occupied by one supported HIGHLOW or DIR64 base relocation.
/// @return Unsigned target value before applying the destination image-base adjustment.
[[nodiscard]] std::uint64_t decode_pe_relocation_target(std::span<const std::uint8_t> bytes) noexcept {
    std::uint64_t value{};
    for (std::size_t index = 0; index < bytes.size(); ++index)
        value |= static_cast<std::uint64_t>(bytes[index]) << (index * 8U);
    return value;
}

} // namespace recode::services::class_recovery::semantic_source_manifest_detail

namespace recode::services::class_recovery {

using recode::core::Address;
using recode::core::DiagnosticCode;
using recode::core::Error;
using recode::core::Result;
using recode::core::contracts::GlobalDfgMachineDataRegion;
using recode::core::contracts::GlobalDfgMachineDataRelocation;
using recode::core::contracts::GlobalDfgRelocationKind;
namespace machine_data_detail = recode::services::class_recovery::semantic_source_manifest_detail;
namespace telemetry = recode::runtime::telemetry;

Result<PeMachineDataSnapshot> build_pe_machine_data_snapshot(
    std::span<const PeModuleMemorySourceInput> modules, PeMachineDataMaterializationPolicy policy) {
    telemetry::Span span{"class_recovery.pe_machine_data.build", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "class_recovery"};
    span.attribute("class_recovery.pe_machine_data.module_count", static_cast<std::int64_t>(modules.size()));
    span.attribute("class_recovery.pe_machine_data.byte_budget",
                   static_cast<std::int64_t>(std::min<std::uint64_t>(policy.maximum_materialized_bytes,
                                                                     pe_machine_data_maximum_bytes)));
    span.attribute("class_recovery.pe_machine_data.chunk_limit", static_cast<std::int64_t>(policy.read_chunk_bytes));

    const auto reject = [&](Error error, std::string_view stage) -> Result<PeMachineDataSnapshot> {
        span.fail(error, stage);
        telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "pe_machine_data", error);
        return std::unexpected(std::move(error));
    };

    if (modules.empty() || modules.size() > 4096U)
        return reject(Error::make(DiagnosticCode::invalid_argument,
                                  "PE machine-data materialization requires between one and 4096 modules"),
                      "validate_module_count");
    if (policy.maximum_materialized_bytes == 0U ||
        policy.maximum_materialized_bytes > pe_machine_data_maximum_bytes || policy.read_chunk_bytes == 0U ||
        policy.read_chunk_bytes > pe_machine_data_maximum_chunk_bytes)
        return reject(Error::make(DiagnosticCode::invalid_argument,
                                  "PE machine-data materialization exceeds its hard byte or chunk limits"),
                      "validate_materialization_policy");

    std::vector<PeModuleSourceInput> module_mappings;
    module_mappings.reserve(modules.size());
    for (const auto& input : modules)
        module_mappings.push_back(input.module);
    const auto validated_manifest = build_pe_source_manifest(module_mappings, PeModuleInventoryCoverage::partial);
    if (!validated_manifest)
        return reject(validated_manifest.error(), "validate_module_mappings");

    constexpr std::size_t maximum_pe_regions_per_module = 65536U;
    constexpr std::size_t maximum_pe_regions_total = 262144U;
    constexpr std::size_t maximum_pe_relocations = 1'000'000U;
    std::vector<machine_data_detail::PeModuleMaterializationPlan> module_plans;
    module_plans.reserve(modules.size());
    std::size_t total_relocations{};
    std::size_t total_regions{};
    for (const auto& input : modules) {
        const auto& loaded = input.module.loaded.get();
        auto expected_regions = loaded.memory_regions;
        auto provider_regions = input.memory.get().regions();
        const auto region_order = [](const auto& left, const auto& right) {
            return std::tie(left.range.start.space, left.range.start.offset, left.range.end.offset) <
                   std::tie(right.range.start.space, right.range.start.offset, right.range.end.offset);
        };
        std::ranges::sort(expected_regions, region_order);
        std::ranges::sort(provider_regions, region_order);
        if (expected_regions.empty() || expected_regions.size() > maximum_pe_regions_per_module ||
            expected_regions.size() > maximum_pe_regions_total - total_regions ||
            expected_regions.size() != provider_regions.size())
            return reject(Error::make(DiagnosticCode::conflict,
                                      "PE loader metadata and immutable memory provider expose different region sets"),
                          "validate_provider_regions");
        total_regions += expected_regions.size();

        const auto image_end = static_cast<std::uint64_t>(loaded.details.image_base) + loaded.details.image_size;
        if (image_end < loaded.details.image_base || image_end == loaded.details.image_base)
            return reject(Error::make(DiagnosticCode::invalid_argument, "PE image extent overflows its address space"),
                          "validate_image_extent");
        machine_data_detail::PeModuleMaterializationPlan plan;
        plan.input = &input;
        plan.regions = std::move(expected_regions);
        plan.safe_region_sizes.reserve(plan.regions.size());
        for (std::size_t index = 0; index < plan.regions.size(); ++index) {
            const auto& expected = plan.regions[index];
            const auto& provider = provider_regions[index];
            if (!machine_data_detail::same_mapped_region(expected, provider) ||
                expected.range.start.space != loaded.architecture.data_space ||
                expected.range.end.space != loaded.architecture.data_space ||
                input.module.load_base.space != loaded.architecture.data_space ||
                expected.range.start.offset < loaded.details.image_base ||
                expected.range.end.offset >= image_end || expected.range.end.offset < expected.range.start.offset ||
                expected.range.end.offset == std::numeric_limits<std::uint64_t>::max())
                return reject(Error::make(
                                  DiagnosticCode::conflict,
                                  "PE source ranges, permissions, or address spaces do not match the loader image"),
                              "validate_region_mapping");
            const auto size = expected.range.end.offset - expected.range.start.offset + 1U;
            plan.safe_region_sizes.push_back(size);
        }
        if (loaded.relocations.size() > maximum_pe_relocations - total_relocations)
            return reject(Error::make(DiagnosticCode::resource_unavailable,
                                      "PE relocation inventory exceeds the bounded materialization limit"),
                          "validate_relocation_count");
        total_relocations += loaded.relocations.size();
        module_plans.push_back(std::move(plan));
    }

    PeMachineDataSnapshot snapshot;
    std::vector<machine_data_detail::PeRelocationMaterializationPlan> relocation_plans;
    relocation_plans.reserve(total_relocations);
    std::vector<std::vector<std::optional<std::size_t>>> output_region_indices;
    output_region_indices.resize(module_plans.size());
    std::uint64_t total_mapped_bytes{};
    for (std::size_t module_index = 0; module_index < module_plans.size(); ++module_index) {
        auto& plan = module_plans[module_index];
        const auto& loaded = plan.input->module.loaded.get();
        output_region_indices[module_index].resize(plan.regions.size());
        // Discover all unknown extents first so input relocation order cannot expose bytes beyond an opaque fixup.
        for (const auto& relocation : loaded.relocations) {
            if (relocation.target.space != loaded.architecture.data_space)
                return reject(Error::make(DiagnosticCode::invalid_argument,
                                          "PE relocation place uses a different address space than its image"),
                              "validate_relocation_space");
            const auto type = machine_data_detail::pe_base_relocation_type(relocation);
            if (type == 0U)
                continue;
            const auto region_iterator = std::ranges::find_if(plan.regions, [&](const auto& region) {
                return region.range.contains(relocation.target);
            });
            if (region_iterator == plan.regions.end())
                return reject(Error::make(DiagnosticCode::invalid_argument,
                                          "PE relocation place is outside every exact mapped memory region"),
                              "validate_relocation_place");
            const auto region_index = static_cast<std::size_t>(region_iterator - plan.regions.begin());
            const auto relative_place = relocation.target.offset - region_iterator->range.start.offset;
            if (relocation.width == 0U) {
                plan.safe_region_sizes[region_index] = std::min(plan.safe_region_sizes[region_index], relative_place);
                ++snapshot.unknown_extent_relocation_count;
                snapshot.coverage = PeMachineDataCoverage::partial_unknown_relocation_extent;
            }
        }

        for (const auto& relocation : loaded.relocations) {
            const auto type = machine_data_detail::pe_base_relocation_type(relocation);
            if (type == 0U || relocation.width == 0U)
                continue;
            const auto region_iterator = std::ranges::find_if(plan.regions, [&](const auto& region) {
                return region.range.contains(relocation.target);
            });
            if (region_iterator == plan.regions.end())
                return reject(Error::make(DiagnosticCode::invalid_argument,
                                          "PE relocation place is outside every exact mapped memory region"),
                              "validate_relocation_place");
            const auto region_index = static_cast<std::size_t>(region_iterator - plan.regions.begin());
            if (relocation.width > 16U || relocation.target.offset >
                                               std::numeric_limits<std::uint64_t>::max() - relocation.width)
                return reject(Error::make(DiagnosticCode::invalid_argument,
                                          "PE relocation has an unsupported or overflowing field width"),
                              "validate_relocation_width");
            const auto relocation_end = relocation.target.offset + relocation.width;
            if (relocation_end > region_iterator->range.end.offset + 1U)
                return reject(Error::make(DiagnosticCode::invalid_argument,
                                          "PE relocation field extends beyond its mapped region"),
                              "validate_relocation_extent");
            const auto safe_end = region_iterator->range.start.offset + plan.safe_region_sizes[region_index];
            if (relocation.target.offset >= safe_end)
                continue;
            if (relocation_end > safe_end)
                return reject(Error::make(DiagnosticCode::conflict,
                                          "Known PE relocation overlaps a quarantined unknown-width relocation suffix"),
                              "validate_relocation_quarantine");
            const auto mapped_offset = relocation.target.offset - loaded.details.image_base;
            if (plan.input->module.load_base.offset >
                std::numeric_limits<std::uint64_t>::max() - mapped_offset)
                return reject(Error::make(DiagnosticCode::invalid_argument,
                                          "PE relocation place overflows its destination mapping"),
                              "map_relocation_place");
            relocation_plans.push_back({module_index, region_index, &relocation,
                                        Address{plan.input->module.load_base.space,
                                                plan.input->module.load_base.offset + mapped_offset}});
        }

        for (std::size_t index = 0; index < plan.regions.size(); ++index) {
            const auto& source_region = plan.regions[index];
            const auto safe_size = plan.safe_region_sizes[index];
            const auto full_size = source_region.range.end.offset - source_region.range.start.offset + 1U;
            if (safe_size > full_size || safe_size > std::numeric_limits<std::uint64_t>::max() - total_mapped_bytes)
                return reject(Error::make(DiagnosticCode::invalid_argument,
                                          "PE machine-data byte count overflows its bounded representation"),
                              "count_machine_data_bytes");
            total_mapped_bytes += safe_size;
            snapshot.omitted_unknown_extent_byte_count += full_size - safe_size;
        }
        if (snapshot.omitted_unknown_extent_byte_count != 0U &&
            snapshot.coverage == PeMachineDataCoverage::complete)
            snapshot.coverage = PeMachineDataCoverage::partial_unknown_relocation_extent;
    }
    if (total_mapped_bytes > policy.maximum_materialized_bytes)
        return reject(Error::make(DiagnosticCode::resource_unavailable,
                                  "Exact PE machine-data bytes exceed the configured materialization budget",
                                  "Raise the explicit budget within its 256 MiB hard cap or use a provider-backed Global DFG store."),
                      "enforce_materialization_budget");

    std::size_t retained_region_count{};
    for (const auto& plan : module_plans)
        retained_region_count += static_cast<std::size_t>(std::ranges::count_if(
            plan.safe_region_sizes, [](std::uint64_t safe_size) { return safe_size != 0U; }));
    snapshot.regions.reserve(retained_region_count);
    for (std::size_t module_index = 0; module_index < module_plans.size(); ++module_index) {
        auto& plan = module_plans[module_index];
        const auto& loaded = plan.input->module.loaded.get();
        for (std::size_t region_index = 0; region_index < plan.regions.size(); ++region_index) {
            const auto& source_region = plan.regions[region_index];
            const auto safe_size = plan.safe_region_sizes[region_index];
            if (safe_size == 0U)
                continue;
            const auto relative_start = source_region.range.start.offset - loaded.details.image_base;
            if (plan.input->module.load_base.offset > std::numeric_limits<std::uint64_t>::max() - relative_start)
                return reject(Error::make(DiagnosticCode::invalid_argument,
                                          "PE mapped region start overflows its destination address space"),
                              "map_region_start");
            GlobalDfgMachineDataRegion region;
            region.start = Address{plan.input->module.load_base.space,
                                   plan.input->module.load_base.offset + relative_start};
            region.read_only = !source_region.permissions.writable;
            region.executable = source_region.permissions.executable;
            region.readable = source_region.permissions.readable;
            region.memory_big_endian = loaded.architecture.big_endian;
            region.bytes.reserve(static_cast<std::size_t>(safe_size));
            std::uint64_t consumed{};
            while (consumed < safe_size) {
                const auto count = static_cast<std::uint32_t>(std::min<std::uint64_t>(
                    safe_size - consumed, policy.read_chunk_bytes));
                const Address source_address{source_region.range.start.space,
                                             source_region.range.start.offset + consumed};
                auto bytes = plan.input->memory.get().read(source_address, count);
                if (!bytes)
                    return reject(bytes.error(), "read_exact_mapped_bytes");
                if (bytes->size() != count)
                    return reject(Error::make(DiagnosticCode::io_failure,
                                              "PE memory provider returned a short mapped-image read"),
                                  "validate_exact_provider_read");
                region.bytes.insert(region.bytes.end(), bytes->view().begin(), bytes->view().end());
                consumed += count;
            }
            output_region_indices[module_index][region_index] = snapshot.regions.size();
            snapshot.regions.push_back(std::move(region));
        }
    }

    snapshot.relocations.reserve(relocation_plans.size());
    for (const auto& plan : relocation_plans) {
        const auto& source = *plan.source;
        const auto output_index = output_region_indices[plan.module_index][plan.region_index];
        if (!output_index)
            return reject(Error::make(DiagnosticCode::conflict,
                                      "PE relocation has no retained destination byte range"),
                          "resolve_relocation_region");
        const auto& region = snapshot.regions[*output_index];
        const auto source_offset = source.target.offset -
                                  module_plans[plan.module_index].regions[plan.region_index].range.start.offset;
        if (source_offset > region.bytes.size() || source.width > region.bytes.size() - source_offset)
            return reject(Error::make(DiagnosticCode::conflict,
                                      "PE relocation bytes are not fully present in the materialized region"),
                          "resolve_relocation_bytes");

        const auto type = machine_data_detail::pe_base_relocation_type(source);
        const bool highlow = type == 3U && source.width == 4U;
        const bool dir64 = type == 10U && source.width == 8U;
        std::optional<Address> target;
        GlobalDfgRelocationKind kind = GlobalDfgRelocationKind::unknown;
        std::int64_t addend = source.addend;
        if (highlow || dir64) {
            const auto slot = std::span<const std::uint8_t>{region.bytes}.subspan(
                static_cast<std::size_t>(source_offset), source.width);
            const auto raw_target = machine_data_detail::decode_pe_relocation_target(slot);
            // PE HIGHLOW/DIR64 fixups add the containing image's base delta to the stored word, regardless of
            // whether the word points back into this image. Use unsigned modular arithmetic at the exact fixup
            // width to match the loader, then publish the effective address for this mapped image generation.
            const auto& loaded = module_plans[plan.module_index].input->module.loaded.get();
            const auto base_delta = plan.mapped_place.space ==
                                            module_plans[plan.module_index].input->module.load_base.space
                                        ? module_plans[plan.module_index].input->module.load_base.offset -
                                              loaded.details.image_base
                                        : 0U;
            const auto pointer_mask = source.width == 8U
                                          ? std::numeric_limits<std::uint64_t>::max()
                                          : ((std::uint64_t{1U} << (source.width * 8U)) - 1U);
            const auto relocated_target = (raw_target + base_delta) & pointer_mask;
            target = Address{plan.mapped_place.space, relocated_target};
            kind = GlobalDfgRelocationKind::absolute;
            addend = 0;
        }
        snapshot.relocations.push_back(GlobalDfgMachineDataRelocation{
            plan.mapped_place, static_cast<std::uint8_t>(source.width), std::move(target), addend, kind});
    }

    std::ranges::sort(snapshot.relocations, [](const auto& left, const auto& right) {
        return std::tie(left.place.space, left.place.offset) < std::tie(right.place.space, right.place.offset);
    });
    for (std::size_t index = 1U; index < snapshot.relocations.size(); ++index) {
        const auto& previous = snapshot.relocations[index - 1U];
        const auto& current = snapshot.relocations[index];
        if (previous.place.space == current.place.space &&
            current.place.offset < previous.place.offset + previous.width_bytes)
            return reject(Error::make(DiagnosticCode::conflict,
                                      "PE modules contribute overlapping relocation expressions"),
                          "validate_relocation_overlap");
    }

    snapshot.materialized_byte_count = total_mapped_bytes;
    span.attribute("class_recovery.pe_machine_data.region_count", static_cast<std::int64_t>(snapshot.regions.size()));
    span.attribute("class_recovery.pe_machine_data.relocation_count",
                   static_cast<std::int64_t>(snapshot.relocations.size()));
    span.attribute("class_recovery.pe_machine_data.materialized_bytes",
                   static_cast<std::int64_t>(snapshot.materialized_byte_count));
    span.attribute("class_recovery.pe_machine_data.omitted_unknown_extent_bytes",
                   static_cast<std::int64_t>(snapshot.omitted_unknown_extent_byte_count));
    span.attribute("class_recovery.pe_machine_data.unknown_extent_relocation_count",
                   static_cast<std::int64_t>(snapshot.unknown_extent_relocation_count));
    const bool complete = snapshot.coverage == PeMachineDataCoverage::complete;
    span.result(complete ? "complete" : "partial_unknown_relocation_extent");
    telemetry::log(complete ? telemetry::Severity::info : telemetry::Severity::warning, "class_recovery",
                   "pe_machine_data_snapshot_built",
                   std::array{telemetry::Field{"module_count", static_cast<std::int64_t>(modules.size())},
                              telemetry::Field{"region_count", static_cast<std::int64_t>(snapshot.regions.size())},
                              telemetry::Field{"relocation_count", static_cast<std::int64_t>(snapshot.relocations.size())},
                              telemetry::Field{"materialized_bytes",
                                               static_cast<std::int64_t>(snapshot.materialized_byte_count)},
                              telemetry::Field{"coverage_complete", complete}});
    return snapshot;
}

} // namespace recode::services::class_recovery

namespace recode::services::class_recovery {

using recode::core::DiagnosticCode;
using recode::core::Error;
using recode::core::Result;
using recode::core::contracts::SemanticModuleImageMapping;
using recode::core::contracts::SemanticProgramSourceManifest;
namespace telemetry = recode::runtime::telemetry;
namespace source_manifest_detail = recode::services::class_recovery::semantic_source_manifest_detail;

Result<SemanticProgramSourceManifest> build_pe_source_manifest(std::span<const PeModuleSourceInput> modules,
                                                               PeModuleInventoryCoverage coverage) {
    telemetry::Span span{"class_recovery.pe_source_manifest.build", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "class_recovery"};
    const bool exhaustive = coverage == PeModuleInventoryCoverage::exhaustive;
    span.attribute("class_recovery.source_manifest.input_module_count", static_cast<std::int64_t>(modules.size()));
    span.attribute("class_recovery.source_manifest.inventory_is_exhaustive", exhaustive);

    const auto reject = [&](Error error, std::string_view stage) -> Result<SemanticProgramSourceManifest> {
        span.fail(error, stage);
        telemetry::log_diagnostic(telemetry::Severity::warning, "class_recovery", "pe_source_manifest", error);
        return std::unexpected(std::move(error));
    };
    if (modules.empty() || modules.size() > 4096U)
        return reject(Error::make(DiagnosticCode::invalid_argument,
                                  "The PE source manifest requires between one and 4096 module rows"),
                      "validate_module_count");
    if (coverage != PeModuleInventoryCoverage::partial && !exhaustive)
        return reject(Error::make(DiagnosticCode::invalid_argument, "The PE module inventory coverage value is invalid"),
                      "validate_inventory_coverage");

    try {
        SemanticProgramSourceManifest manifest;
        manifest.module_mapping_is_complete = exhaustive;
        manifest.modules.reserve(modules.size());
        std::optional<std::string> architecture_identity;
        for (const auto& input : modules) {
            const auto& loaded = input.loaded.get();
            const auto& architecture = loaded.architecture;
            if (input.module_identity.empty() || input.module_identity.size() > 256U ||
                !source_manifest_detail::is_lowercase_sha256(loaded.artifact.sha256) ||
                loaded.artifact.byte_size == 0U || loaded.details.image_size == 0U || architecture.pointer_size == 0U ||
                architecture.language_id.empty() || architecture.compiler_spec_id.empty() ||
                architecture.architecture_id.empty() || architecture.code_space.name().empty() ||
                loaded.details.machine.empty() || input.load_base.space != architecture.code_space ||
                input.load_base.offset > std::numeric_limits<std::uint64_t>::max() - loaded.details.image_size) {
                return reject(Error::make(
                                  DiagnosticCode::invalid_argument,
                                  "A PE source module is missing a valid digest, architecture, extent, or mapping"),
                              "validate_module_facts");
            }

            auto module_architecture_identity = source_manifest_detail::pe_architecture_identity(loaded);
            if (architecture_identity && *architecture_identity != module_architecture_identity)
                return reject(Error::make(
                                  DiagnosticCode::conflict,
                                  "PE modules in one PSM source manifest have incompatible target architectures"),
                              "validate_architecture_consistency");
            architecture_identity = std::move(module_architecture_identity);
            manifest.modules.push_back(SemanticModuleImageMapping{
                input.module_identity,
                "pe-file-sha256-v1-" + loaded.artifact.sha256,
                input.load_base,
                loaded.details.image_size,
            });
        }

        manifest.target_architecture_identity = std::move(architecture_identity);
        std::ranges::sort(manifest.modules, [](const auto& left, const auto& right) {
            return std::tuple{left.load_base.space.name(), left.load_base.offset, left.module_identity} <
                   std::tuple{right.load_base.space.name(), right.load_base.offset, right.module_identity};
        });
        if (exhaustive)
            manifest.image_set_content_id = source_manifest_detail::pe_image_set_identity(manifest);

        if (!recode::core::contracts::semantic_program_source_manifest_is_valid(manifest))
            return reject(Error::make(
                              DiagnosticCode::invalid_argument,
                              "PE loader facts do not form a canonical, non-overlapping source module manifest"),
                          "validate_canonical_manifest");

        span.attribute("class_recovery.source_manifest.module_count", static_cast<std::int64_t>(manifest.modules.size()));
        span.attribute("class_recovery.source_manifest.image_set_identity_available",
                       manifest.image_set_content_id.has_value());
        span.result(exhaustive ? "built_exhaustive" : "built_partial");
        const std::array log_fields{
            telemetry::Field{"module_count", static_cast<std::int64_t>(manifest.modules.size())},
            telemetry::Field{"inventory_is_exhaustive", exhaustive},
            telemetry::Field{"image_set_identity_available", manifest.image_set_content_id.has_value()},
        };
        telemetry::log(telemetry::Severity::info, "class_recovery", "pe_source_manifest_built", log_fields);
        return manifest;
    } catch (const std::runtime_error&) {
        const auto error = Error::make(DiagnosticCode::unknown, "PE source-manifest identity hashing failed");
        span.exception("std.exception", "PE source-manifest identity hashing failed");
        return reject(error, "hash_identity");
    }
}

} // namespace recode::services::class_recovery
