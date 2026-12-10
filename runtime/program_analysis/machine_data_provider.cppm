// Module purpose: Provide Global DFG with a revision-pinned, metadata-only view of project image regions and bounded
// ObjectStore range reads. The provider never hydrates a complete memory region into RAM.
export module recode.runtime.program_analysis.machine_data_provider;

import std;
import recode.core;
import recode.core.contracts.global_dfg;
import recode.core.contracts.project_query;
import recode.observability.telemetry;
import recode.runtime.storage.objects.store;
import recode.service.class_recovery.source_manifest;
import pe_loader;

namespace recode::runtime::program_analysis {
namespace core = recode::core;
namespace contracts = recode::core::contracts;
namespace objects = recode::runtime::storage::objects;
namespace telemetry = recode::observability::telemetry;
namespace pe = ::pe;

/// Captures one checked PE module as a partial runtime inventory for semantic source provenance.
/// @param module Loaded PE facts whose artifact digest, architecture, and image extent came from one parse.
/// @param module_identity Stable project-local identity for this one module instance.
/// @param load_base Address-space-qualified mapping base used by the current project generation.
/// @return Canonical manifest that maps primary-image evidence without claiming imported modules are absent.
/// @errors Returns the same checked source-identity and mapping diagnostics as the Class Recovery PE manifest builder.
export [[nodiscard]] core::Result<core::contracts::SemanticProgramSourceManifest>
capture_primary_pe_source_manifest(const core::contracts::PeLoadResult& module, std::string module_identity,
                                  core::Address load_base) {
    telemetry::Span span{"program_analysis.source_manifest.capture_primary_pe", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "program_analysis"};
    if (module_identity.empty() || module_identity.size() > 256U) {
        const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                             "Primary PE semantic module identity is empty or oversized");
        span.fail(error, "validate_module_identity");
        return std::unexpected(error);
    }
    const std::array inputs{recode::services::class_recovery::PeModuleSourceInput{
        std::move(module_identity), std::cref(module), std::move(load_base)}};
    const auto manifest = recode::services::class_recovery::build_pe_source_manifest(
        inputs, recode::services::class_recovery::PeModuleInventoryCoverage::partial);
    if (!manifest) {
        span.fail(manifest.error(), "build_partial_pe_inventory");
        return std::unexpected(manifest.error());
    }
    span.attribute("recode.program_analysis.source_manifest.module_count",
                   static_cast<std::int64_t>(manifest->modules.size()));
    span.attribute("recode.program_analysis.source_manifest.inventory_complete",
                   manifest->module_mapping_is_complete);
    span.attribute("recode.program_analysis.source_manifest.image_set_identity_available",
                   manifest->image_set_content_id.has_value());
    span.attribute("recode.program_analysis.source_manifest.architecture_available",
                   manifest->target_architecture_identity.has_value());
    span.result("captured_partial_primary_pe");
    telemetry::log(telemetry::Severity::info, "program_analysis",
                   "Captured a content-qualified primary PE mapping for semantic source provenance",
                   std::array{telemetry::Field{"recode.program_analysis.source_manifest.module_count",
                                                static_cast<std::int64_t>(manifest->modules.size())},
                              telemetry::Field{"recode.program_analysis.source_manifest.inventory_complete", false},
                              telemetry::Field{"recode.program_analysis.source_manifest.image_set_identity_available",
                                               manifest->image_set_content_id.has_value()}});
    return *manifest;
}

namespace detail {

/// Adds one length-prefixed identity component using Global DFG's canonical manifest encoding.
inline void append_machine_data_component(std::string& destination, std::string_view value) {
    destination.append(std::to_string(value.size()));
    destination.push_back(':');
    destination.append(value);
}

/// Folds normalized image bytes through bounded 64 KiB chunks, matching Global DFG's stable digest contract.
class MachineDataDigestChain final {
public:
    MachineDataDigestChain() : state_{"recode.global_dfg.machine_data_normalized_bytes.v1"} {
        buffer_.reserve(chunk_capacity);
    }

    void append(std::string_view bytes) {
        append(std::span<const std::uint8_t>{reinterpret_cast<const std::uint8_t*>(bytes.data()), bytes.size()});
    }

    void append(std::span<const std::uint8_t> bytes) {
        while (!bytes.empty()) {
            const auto count = std::min(chunk_capacity - buffer_.size(), bytes.size());
            buffer_.insert(buffer_.end(), bytes.begin(), bytes.begin() + static_cast<std::ptrdiff_t>(count));
            bytes = bytes.subspan(count);
            byte_count_ += count;
            if (buffer_.size() == chunk_capacity)
                flush_chunk();
        }
    }

    void append_zeroes(std::size_t count) {
        while (count != 0U) {
            const auto appended = std::min(chunk_capacity - buffer_.size(), count);
            buffer_.insert(buffer_.end(), appended, 0U);
            count -= appended;
            byte_count_ += appended;
            if (buffer_.size() == chunk_capacity)
                flush_chunk();
        }
    }

    [[nodiscard]] std::string finish() {
        if (!buffer_.empty())
            flush_chunk();
        std::string material{"recode.global_dfg.machine_data_normalized_finish.v1"};
        append_machine_data_component(material, state_);
        append_machine_data_component(material, std::to_string(chunk_count_));
        append_machine_data_component(material, std::to_string(byte_count_));
        return core::sha256_digest_hex(material);
    }

private:
    static constexpr std::size_t chunk_capacity{64U * 1024U};

    void flush_chunk() {
        const auto digest = core::sha256_digest_hex(std::span<const std::uint8_t>{buffer_});
        std::string material{"recode.global_dfg.machine_data_normalized_step.v1"};
        append_machine_data_component(material, state_);
        append_machine_data_component(material, digest);
        append_machine_data_component(material, std::to_string(chunk_count_));
        state_ = core::sha256_digest_hex(material);
        ++chunk_count_;
        buffer_.clear();
    }

    std::string state_;
    std::vector<std::uint8_t> buffer_;
    std::uint64_t byte_count_{};
    std::uint64_t chunk_count_{};
};

/// Streams only the regions with relocations and masks their known slots without retaining complete image bytes.
[[nodiscard]] core::Result<std::string> normalized_region_digest(
    const std::shared_ptr<objects::ObjectStore>& store, const objects::ObjectReference& object,
    std::string_view address_space, std::uint64_t region_start, std::uint64_t region_size,
    std::span<const contracts::GlobalDfgMachineDataRelocation> relocations) {
    const auto region_end = region_start + region_size;
    std::vector<const contracts::GlobalDfgMachineDataRelocation*> selected;
    for (const auto& relocation : relocations) {
        if (relocation.place.space.name() == address_space && relocation.place.offset >= region_start &&
            relocation.place.offset < region_end)
            selected.push_back(&relocation);
    }
    if (selected.empty())
        return std::string{"gdf-machine-data-region-relocation-normalized-sha256-v1-"} +
               object.object_id.value();

    MachineDataDigestChain digest;
    constexpr std::uint64_t read_chunk_size{64U * 1024U};
    const auto append_object_range = [&](std::uint64_t begin, std::uint64_t end) -> core::Result<void> {
        auto offset = begin;
        while (offset < end) {
            const auto count = std::min(read_chunk_size, end - offset);
            auto bytes = store->read_range(object, offset, count);
            if (!bytes)
                return std::unexpected(bytes.error());
            digest.append(*bytes);
            offset += count;
        }
        return {};
    };

    std::uint64_t cursor = region_start;
    for (const auto* relocation : selected) {
        if (relocation->place.offset < cursor || relocation->width_bytes == 0U ||
            relocation->width_bytes > region_end - relocation->place.offset)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                      "Relocation slots overlap or escape their mapped region"));
        if (const auto appended = append_object_range(cursor - region_start,
                                                       relocation->place.offset - region_start);
            !appended)
            return std::unexpected(appended.error());
        digest.append_zeroes(relocation->width_bytes);
        cursor = relocation->place.offset + relocation->width_bytes;
    }
    if (const auto appended = append_object_range(cursor - region_start, region_size); !appended)
        return std::unexpected(appended.error());
    return std::string{"gdf-machine-data-region-relocation-normalized-sha256-v1-"} + digest.finish();
}

/// Extracts the supported PE base-relocation sites and their preferred-base absolute targets.
[[nodiscard]] std::pair<std::vector<contracts::GlobalDfgMachineDataRelocation>, bool>
pe_relocations(const pe::LoadedPeImage* image) {
    std::vector<contracts::GlobalDfgMachineDataRelocation> result;
    if (!image)
        return {std::move(result), false};
    bool complete = true;
    const auto pointer_width = image->optional_header().pe32_plus ? 8U : 4U;
    for (const auto& block : image->relocations()) {
        for (const auto& entry : block.entries) {
            if (entry.type == 0U) // IMAGE_REL_BASED_ABSOLUTE is page padding, not a relocation.
                continue;
            std::uint32_t width{};
            switch (entry.type) {
                case 1U: // IMAGE_REL_BASED_HIGH
                case 2U: // IMAGE_REL_BASED_LOW
                case 4U: // IMAGE_REL_BASED_HIGHADJ
                    width = 2U;
                    break;
                case 3U: // IMAGE_REL_BASED_HIGHLOW
                    width = 4U;
                    break;
                case 10U: // IMAGE_REL_BASED_DIR64
                    width = 8U;
                    break;
                default:
                    complete = false;
                    continue;
            }
            const core::Address place{core::AddressSpaceId{"ram"}, entry.target_va};
            contracts::GlobalDfgMachineDataRelocation relocation;
            relocation.place = place;
            relocation.width_bytes = static_cast<std::uint8_t>(width);
            relocation.kind = contracts::GlobalDfgRelocationKind::unknown;
            const bool absolute_pointer_form = (entry.type == 3U && pointer_width == 4U) ||
                                              (entry.type == 10U && pointer_width == 8U);
            if (absolute_pointer_form) {
                const auto bytes = image->read_memory_window(entry.target_va, width);
                if (bytes && bytes->size() == width) {
                    std::uint64_t target{};
                    for (std::uint32_t index = 0U; index < width; ++index)
                        target |= static_cast<std::uint64_t>((*bytes)[index]) << (index * 8U);
                    relocation.target = core::Address{core::AddressSpaceId{"ram"}, target};
                    relocation.kind = contracts::GlobalDfgRelocationKind::absolute;
                }
            }
            result.push_back(std::move(relocation));
        }
    }
    std::ranges::sort(result, [](const auto& left, const auto& right) {
        return std::tuple{left.place.space.name(), left.place.offset, left.width_bytes} <
               std::tuple{right.place.space.name(), right.place.offset, right.width_bytes};
    });
    return {std::move(result), complete};
}

} // namespace detail

/// Supplies one immutable project-memory catalog and loads only requested byte ranges from ObjectStore.
/// The catalog is bounded by the existing project-model enumeration contract and contains region metadata only.
export class ProjectGlobalDfgMachineDataProvider final : public contracts::IGlobalDfgMachineDataProvider {
public:
    /// Captures a stable, bounded memory-region inventory from a revisioned project query.
    /// @param query Project query whose model enumeration and revision checkpoint are authoritative.
    /// @param object_store Checked content-addressed store holding initialized memory bytes.
    /// @return Immutable provider whose version equals the captured project revision.
    /// @errors Returns conflict if project state changes during capture, resource_unavailable when the memory catalog
    ///         exceeds its bounded contract or initialized bytes are unavailable, and corruption diagnostics for
    ///         invalid or overlapping ranges.
    [[nodiscard]] static core::Result<std::shared_ptr<ProjectGlobalDfgMachineDataProvider>> capture(
        std::shared_ptr<const contracts::IProjectQuery> query,
        std::shared_ptr<objects::ObjectStore> object_store, const pe::LoadedPeImage* loaded_image = nullptr,
        bool relocation_inventory_current = false) {
        telemetry::Span span{"program_analysis.machine_data.capture", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!query || !object_store) {
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Project machine-data query or ObjectStore is unavailable");
            span.fail(error, "validate_dependencies");
            return std::unexpected(error);
        }

        const auto captured_revision = query->current_revision();
        const contracts::ProjectModelEnumeration enumeration{
            contracts::ProjectModelEnumerationKind::memory_regions};
        std::vector<core::MemoryRegion> rows;
        std::optional<std::size_t> expected_total;
        std::size_t offset{};
        constexpr std::size_t page_size{contracts::maximum_project_model_enumeration_page_size};
        do {
            const auto page = query->project_model_enumeration_page(enumeration, offset, page_size);
            if (!page) {
                span.fail(page.error(), "read_region_page");
                return std::unexpected(page.error());
            }
            if (const auto valid = contracts::validate_project_model_enumeration_page(
                    *page, contracts::ProjectModelEnumerationKind::memory_regions, offset, page_size, expected_total);
                !valid) {
                span.fail(valid.error(), "validate_region_page");
                return std::unexpected(valid.error());
            }
            expected_total = page->total_count;
            if (*expected_total > contracts::maximum_project_model_enumeration_rows) {
                auto error = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Project memory-region inventory exceeds the bounded semantic-analysis catalog",
                    "Reduce the mapped-region catalog or extend the indexed paging contract before enabling this image view.");
                span.attribute("recode.program_analysis.machine_data.region_count",
                               static_cast<std::int64_t>(*expected_total));
                span.fail(error, "enforce_region_catalog_bound");
                return std::unexpected(error);
            }
            const auto* typed_rows = std::get_if<std::vector<core::MemoryRegion>>(&page->rows);
            if (typed_rows == nullptr) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Project memory-region page returned the wrong row family");
                span.fail(error, "validate_region_row_family");
                return std::unexpected(error);
            }
            rows.insert(rows.end(), typed_rows->begin(), typed_rows->end());
            offset += typed_rows->size();
        } while (expected_total && offset < *expected_total);

        if (query->current_revision() != captured_revision) {
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Project changed while the machine-data inventory was being captured");
            span.fail(error, "validate_capture_revision");
            return std::unexpected(error);
        }
        auto [relocations, relocation_inventory_complete] = detail::pe_relocations(loaded_image);
        relocation_inventory_complete = relocation_inventory_complete && relocation_inventory_current;
        if (!relocation_inventory_complete)
            relocations.clear();
        auto provider = create(std::move(rows), std::move(object_store), captured_revision.value,
                               std::move(relocations), relocation_inventory_complete,
                               loaded_image ? std::optional<bool>{false} : std::nullopt);
        if (!provider) {
            span.fail(provider.error(), "validate_region_catalog");
            return std::unexpected(provider.error());
        }
        span.attribute("recode.program_analysis.machine_data.source_revision",
                       static_cast<std::int64_t>(captured_revision.value));
        span.attribute("recode.program_analysis.machine_data.region_count",
                       static_cast<std::int64_t>((*provider)->manifest_.regions.size()));
        span.attribute("recode.program_analysis.machine_data.mapped_byte_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(
                           (*provider)->manifest_.mapped_byte_count,
                           static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        span.result("captured");
        return provider;
    }

    /// Builds an immutable provider from an already captured page set; intended for focused contract tests.
    /// @param regions Revision-pinned mapped-memory records.
    /// @param object_store Checked store containing initialized region payloads.
    /// @param snapshot_version Source revision that owns these rows and bytes.
    /// @return Bounded metadata provider with no copied image bytes.
    /// @errors Returns invalid_argument for invalid revisions and resource/corruption errors for malformed records.
    [[nodiscard]] static core::Result<std::shared_ptr<ProjectGlobalDfgMachineDataProvider>> create(
        std::vector<core::MemoryRegion> regions, std::shared_ptr<objects::ObjectStore> object_store,
        std::uint64_t snapshot_version,
        std::vector<contracts::GlobalDfgMachineDataRelocation> relocations = {},
        bool relocation_inventory_complete = true, std::optional<bool> memory_big_endian = std::nullopt) {
        telemetry::Span span{"program_analysis.machine_data.create", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!object_store) {
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Project memory ObjectStore is unavailable");
            span.fail(error, "validate_object_store");
            return std::unexpected(error);
        }

        auto provider = std::shared_ptr<ProjectGlobalDfgMachineDataProvider>(
            new ProjectGlobalDfgMachineDataProvider{std::move(object_store), snapshot_version});
        provider->manifest_.relocation_inventory_complete = relocation_inventory_complete;
        std::ranges::sort(relocations, [](const auto& left, const auto& right) {
            return std::tuple{left.place.space.name(), left.place.offset, left.width_bytes} <
                   std::tuple{right.place.space.name(), right.place.offset, right.width_bytes};
        });
        std::ranges::sort(regions, [](const core::MemoryRegion& left, const core::MemoryRegion& right) {
            if (left.range.start.space.name() != right.range.start.space.name())
                return left.range.start.space.name() < right.range.start.space.name();
            if (left.range.start.offset != right.range.start.offset)
                return left.range.start.offset < right.range.start.offset;
            return left.id.value() < right.id.value();
        });

        std::optional<std::pair<std::string, std::uint64_t>> previous_end;
        std::string identity_material{"recode.global_dfg.machine_data_manifest.v3"};
        for (auto& region : regions) {
            if (region.range.start.space.name().empty() || region.range.end.space != region.range.start.space ||
                region.range.end.offset < region.range.start.offset) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Project memory region has an invalid address range");
                span.fail(error, "validate_region_range");
                return std::unexpected(error);
            }
            const auto range_size = region.range.end.offset - region.range.start.offset;
            if (range_size == std::numeric_limits<std::uint64_t>::max()) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Project memory region byte length overflows its address range");
                span.fail(error, "validate_region_size");
                return std::unexpected(error);
            }
            const auto size_bytes = range_size + 1U;
            const auto space_name = region.range.start.space.name();
            if (previous_end && previous_end->first == space_name && previous_end->second >= region.range.start.offset) {
                auto error = core::Error::make(core::DiagnosticCode::conflict,
                                               "Project machine-data regions overlap ambiguously");
                span.attribute("recode.program_analysis.machine_data.overlap_space", space_name);
                span.fail(error, "reject_overlapping_regions");
                return std::unexpected(error);
            }
            previous_end = std::pair{space_name, region.range.end.offset};

            // Uninitialized mappings have no image-byte evidence and remain gaps in Global DFG reads.
            if (!region.initialized)
                continue;
            if (region.content_object_id.empty() || region.content_object_namespace.empty() ||
                region.content_object_schema_version == 0U || region.content_object_byte_length != size_bytes) {
                auto error = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Initialized project memory has no exact ObjectStore byte object",
                    "Reimport the binary so every initialized memory mapping is stored as a content-addressed object.");
                span.attribute("recode.program_analysis.machine_data.region_id", region.id.value());
                span.fail(error, "validate_region_object_reference");
                return std::unexpected(error);
            }
            if (size_bytes > std::numeric_limits<std::uint64_t>::max() - provider->manifest_.mapped_byte_count) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Project machine-data byte total overflows its portable count");
                span.fail(error, "validate_mapped_byte_total");
                return std::unexpected(error);
            }

            const auto exact_digest = region.content_object_id;
            const auto content_id = std::string{"gdf-machine-data-region-sha256-v1-"} + exact_digest;
            const objects::ObjectReference object{
                objects::ObjectId{region.content_object_id}, region.content_object_namespace,
                region.content_object_schema_version, region.content_object_byte_length};
            std::vector<contracts::GlobalDfgMachineDataRelocation> region_relocations;
            for (const auto& relocation : relocations)
                if (relocation.place.space == region.range.start.space &&
                    relocation.place.offset >= region.range.start.offset &&
                    relocation.place.offset <= region.range.end.offset)
                    region_relocations.push_back(relocation);
            const auto normalized = detail::normalized_region_digest(
                provider->object_store_, object, space_name, region.range.start.offset, size_bytes,
                region_relocations);
            if (!normalized) {
                span.fail(normalized.error(), "digest_relocation_normalized_region");
                return std::unexpected(normalized.error());
            }
            const auto normalized_id = *normalized;
            const bool read_only = !region.permissions.writable;
            provider->manifest_.regions.push_back(contracts::GlobalDfgMachineDataRegionIdentity{
                region.range.start, size_bytes, content_id, normalized_id, read_only, region.permissions.executable,
                memory_big_endian, region.permissions.readable});
            provider->manifest_.mapped_byte_count += size_bytes;

            append_component(identity_material, space_name);
            append_integer(identity_material, region.range.start.offset);
            append_integer(identity_material, size_bytes);
            append_component(identity_material, content_id);
            append_component(identity_material, normalized_id);
            append_integer(identity_material, read_only ? 1U : 0U);
            append_integer(identity_material, region.permissions.executable ? 1U : 0U);
            append_integer(identity_material, memory_big_endian ? (*memory_big_endian ? 2U : 1U) : 0U);
            append_integer(identity_material, region.permissions.readable ? 1U : 0U);

            StoredRegion stored;
            stored.start = region.range.start;
            stored.end_offset = region.range.end.offset;
            stored.object = objects::ObjectReference{
                objects::ObjectId{std::move(region.content_object_id)}, std::move(region.content_object_namespace),
                region.content_object_schema_version, region.content_object_byte_length};
            stored.read_only = read_only;
            stored.executable = region.permissions.executable;
            stored.readable = region.permissions.readable;
            stored.memory_big_endian = memory_big_endian;
            provider->regions_by_space_[space_name].push_back(std::move(stored));
        }
        std::optional<std::pair<std::string, std::uint64_t>> previous_relocation_end;
        for (const auto& relocation : relocations) {
            if (relocation.place.space.name().empty() || relocation.width_bytes == 0U ||
                relocation.width_bytes > 16U ||
                relocation.place.offset > std::numeric_limits<std::uint64_t>::max() - relocation.width_bytes ||
                std::to_underlying(relocation.kind) >
                    std::to_underlying(contracts::GlobalDfgRelocationKind::unknown)) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Project image relocation has invalid coordinates or semantics");
                span.fail(error, "validate_relocation_inventory");
                return std::unexpected(error);
            }
            const auto relocation_end = relocation.place.offset + relocation.width_bytes;
            if (previous_relocation_end && previous_relocation_end->first == relocation.place.space.name() &&
                previous_relocation_end->second > relocation.place.offset) {
                auto error = core::Error::make(core::DiagnosticCode::conflict,
                                               "Project image relocation slots overlap ambiguously");
                span.fail(error, "reject_overlapping_relocations");
                return std::unexpected(error);
            }
            previous_relocation_end = std::pair{relocation.place.space.name(), relocation_end};
            const auto address_space = provider->regions_by_space_.find(relocation.place.space.name());
            bool place_is_mapped{};
            if (address_space != provider->regions_by_space_.end()) {
                const auto candidate = std::upper_bound(
                    address_space->second.begin(), address_space->second.end(), relocation.place.offset,
                    [](std::uint64_t offset, const StoredRegion& row) { return offset < row.start.offset; });
                if (candidate != address_space->second.begin()) {
                    const auto& row = *std::prev(candidate);
                    place_is_mapped = relocation.place.offset >= row.start.offset &&
                        relocation.place.offset <= row.end_offset &&
                        relocation.width_bytes - 1U <= row.end_offset - relocation.place.offset;
                }
            }
            if (!place_is_mapped) {
                provider->manifest_.relocation_inventory_complete = false;
                continue;
            }
            provider->manifest_.relocations.push_back(relocation);
            append_component(identity_material, relocation.place.space.name());
            append_integer(identity_material, relocation.place.offset);
            append_integer(identity_material, relocation.width_bytes);
            append_integer(identity_material, std::to_underlying(relocation.kind));
            append_integer(identity_material, relocation.target ? 1U : 0U);
            if (relocation.target) {
                append_component(identity_material, relocation.target->space.name());
                append_integer(identity_material, relocation.target->offset);
            }
            append_component(identity_material, std::to_string(relocation.addend));
        }
        if (!provider->manifest_.relocation_inventory_complete)
            append_integer(identity_material, 0U);
        provider->manifest_.content_id = std::string{"gdf-machine-data-inventory-sha256-v3-"} +
                                         core::sha256_digest_hex(identity_material);
        provider->manifest_.snapshot_version = snapshot_version;
        span.attribute("recode.program_analysis.machine_data.source_revision",
                       static_cast<std::int64_t>(snapshot_version));
        span.attribute("recode.program_analysis.machine_data.region_count",
                       static_cast<std::int64_t>(provider->manifest_.regions.size()));
        span.result("created");
        return provider;
    }

    /// Returns the source projection revision used to capture this immutable metadata catalog.
    [[nodiscard]] std::uint64_t snapshot_version() const noexcept override {
        return snapshot_version_;
    }

    /// Returns all initialized mapped-region identities without opening their byte objects.
    [[nodiscard]] core::Result<contracts::GlobalDfgMachineDataManifest> get_machine_data_manifest(
        std::optional<std::uint64_t> expected_snapshot_version = {}) const override {
        telemetry::Span span{"program_analysis.machine_data.get_manifest", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (expected_snapshot_version && *expected_snapshot_version != snapshot_version_) {
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Project machine-data manifest pin is stale");
            span.fail(error, "validate_snapshot_pin");
            return std::unexpected(error);
        }
        span.attribute("recode.program_analysis.machine_data.source_revision",
                       static_cast<std::int64_t>(snapshot_version_));
        span.attribute("recode.program_analysis.machine_data.region_count",
                       static_cast<std::int64_t>(manifest_.regions.size()));
        span.result("ok");
        return manifest_;
    }

    /// Loads only the requested bytes from each overlapping initialized memory object.
    [[nodiscard]] core::Result<contracts::GlobalDfgMachineDataReadResult> read_machine_data(
        const core::Address& start, std::uint32_t size, contracts::GlobalDfgMachineDataReadPolicy policy = {})
        const override {
        telemetry::Span span{"program_analysis.machine_data.read_range", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        constexpr std::uint32_t maximum_read_size{1U << 20U};
        if (start.space.name().empty() || size == 0U || policy.maximum_bytes == 0U || size > policy.maximum_bytes ||
            size > maximum_read_size || size - 1U > std::numeric_limits<std::uint64_t>::max() - start.offset) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Project machine-data read is outside its bounded contract");
            span.fail(error, "validate_read_bounds");
            return std::unexpected(error);
        }
        if (policy.expected_snapshot_version && *policy.expected_snapshot_version != snapshot_version_) {
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Project machine-data read pin is stale");
            span.fail(error, "validate_snapshot_pin");
            return std::unexpected(error);
        }
        const auto selected_space = regions_by_space_.find(start.space.name());
        if (selected_space == regions_by_space_.end()) {
            auto result = empty_read_result(start, size);
            span.result("unmapped");
            return result;
        }

        contracts::GlobalDfgMachineDataReadResult result;
        result.start = start;
        result.requested_size = size;
        result.snapshot_version = snapshot_version_;
        result.relocation_inventory_complete = manifest_.relocation_inventory_complete;
        const auto request_end = start.offset + size - 1U;
        bool all_readable = true;
        const auto& regions = selected_space->second;
        auto candidate = std::lower_bound(regions.begin(), regions.end(), start.offset,
                                          [](const StoredRegion& region, std::uint64_t offset) {
                                              return region.start.offset < offset;
                                          });
        if (candidate != regions.begin())
            --candidate;
        for (; candidate != regions.end(); ++candidate) {
            if (candidate->start.offset > request_end)
                break;
            if (candidate->end_offset < start.offset)
                continue;
            const auto chunk_start = std::max(start.offset, candidate->start.offset);
            const auto chunk_end = std::min(request_end, candidate->end_offset);
            const auto source_offset = chunk_start - candidate->start.offset;
            const auto chunk_size = chunk_end - chunk_start + 1U;
            const auto bytes = object_store_->read_range(candidate->object, source_offset, chunk_size);
            if (!bytes) {
                span.attribute("recode.program_analysis.machine_data.object_namespace",
                               candidate->object.object_namespace);
                span.fail(bytes.error(), "read_object_range");
                return std::unexpected(bytes.error());
            }
            if (bytes->size() != chunk_size) {
                auto error = core::Error::make(core::DiagnosticCode::resource_mismatch,
                                               "ObjectStore returned an incomplete project memory range");
                span.fail(error, "validate_object_range_size");
                return std::unexpected(error);
            }
            contracts::GlobalDfgMachineDataChunk chunk;
            chunk.request_offset = static_cast<std::uint32_t>(chunk_start - start.offset);
            chunk.bytes.resize(bytes->size());
            std::ranges::transform(*bytes, chunk.bytes.begin(), [](char value) {
                return static_cast<std::uint8_t>(static_cast<unsigned char>(value));
            });
            chunk.read_only = candidate->read_only;
            chunk.executable = candidate->executable;
            chunk.memory_big_endian = candidate->memory_big_endian;
            chunk.readable = candidate->readable;
            all_readable = all_readable && chunk.readable;
            result.mapped_byte_count += static_cast<std::uint32_t>(chunk_size);
            result.chunks.push_back(std::move(chunk));
        }
        for (const auto& relocation : manifest_.relocations) {
            if (relocation.place.space != start.space)
                continue;
            if (relocation.place.offset > request_end)
                break;
            const auto relocation_end = relocation.place.offset + relocation.width_bytes;
            if (relocation_end > start.offset)
                result.relocations.push_back(relocation);
        }
        result.complete = result.mapped_byte_count == size && all_readable;
        span.attribute("recode.program_analysis.machine_data.requested_bytes", static_cast<std::int64_t>(size));
        span.attribute("recode.program_analysis.machine_data.mapped_bytes",
                       static_cast<std::int64_t>(result.mapped_byte_count));
        span.attribute("recode.program_analysis.machine_data.chunk_count",
                       static_cast<std::int64_t>(result.chunks.size()));
        span.attribute("recode.program_analysis.machine_data.relocation_count",
                       static_cast<std::int64_t>(result.relocations.size()));
        span.attribute("recode.program_analysis.machine_data.relocation_inventory_complete",
                       result.relocation_inventory_complete);
        span.result(result.complete ? "complete" : (result.mapped_byte_count == 0U ? "unmapped" : "partial"));
        return result;
    }

private:
    /// Stores just a region's address, checked ObjectStore reference, and mapping access flags.
    struct StoredRegion final {
        core::Address start;
        std::uint64_t end_offset{};
        objects::ObjectReference object;
        bool read_only{};
        bool executable{};
        bool readable{};
        std::optional<bool> memory_big_endian;
    };

    ProjectGlobalDfgMachineDataProvider(std::shared_ptr<objects::ObjectStore> object_store,
                                        std::uint64_t snapshot_version)
        : object_store_{std::move(object_store)}, snapshot_version_{snapshot_version} {}

    /// Adds one length-prefixed identity field matching Global DFG's canonical manifest digest encoding.
    static void append_component(std::string& destination, std::string_view value) {
        destination.append(std::to_string(value.size()));
        destination.push_back(':');
        destination.append(value);
    }

    /// Adds one decimal integer using the canonical component encoding.
    static void append_integer(std::string& destination, std::uint64_t value) {
        append_component(destination, std::to_string(value));
    }

    /// Creates an exact no-coverage response while preserving the provider's pinned version.
    [[nodiscard]] contracts::GlobalDfgMachineDataReadResult empty_read_result(const core::Address& start,
                                                                              std::uint32_t size) const {
        contracts::GlobalDfgMachineDataReadResult result;
        result.start = start;
        result.requested_size = size;
        result.snapshot_version = snapshot_version_;
        result.relocation_inventory_complete = manifest_.relocation_inventory_complete;
        return result;
    }

    /// Verified immutable byte store; bytes are read only for explicit bounded requests.
    std::shared_ptr<objects::ObjectStore> object_store_;
    /// Project projection revision that owns both the metadata catalog and referenced object identities.
    std::uint64_t snapshot_version_{};
    /// Address-sorted, metadata-only view used by binary search for bounded reads.
    std::map<std::string, std::vector<StoredRegion>, std::less<>> regions_by_space_;
    /// Stable digest-only manifest returned to PSM and dispatch resolution.
    contracts::GlobalDfgMachineDataManifest manifest_;
};

} // namespace recode::runtime::program_analysis
