module;

#include <openssl/evp.h>

// Captures indexed section bytes, symbols and relocation evidence for the standalone MASM PE data artifacts.
module recode.runtime.rpc.service.backend_source_rpc;

import std;
import recode.runtime.source_materialization.providers;

namespace recode::runtime::rpc::service {
namespace {

namespace masm = recode::source_materialization::masm;
namespace data_sections = recode::source_materialization::masm::data_sections;
namespace source_materialization = recode::runtime::source_materialization;

constexpr std::size_t maximum_masm_data_section_symbols{131'072U};
constexpr std::size_t maximum_masm_data_section_type_descriptors{16'384U};
constexpr std::size_t maximum_pe_relocation_directory_bytes{64U * 1024U * 1024U};
constexpr std::size_t pe_relocation_read_chunk_bytes{64U * 1024U};
constexpr std::size_t pe_relocation_pointer_window_bytes{64U * 1024U};

struct PeRelocationSourceField final {
    std::uint64_t section_offset{};
    std::uint8_t width{};
};

struct PeRelocationCapture final {
    std::uint64_t image_base{};
    std::uint32_t image_size{};
    std::uint32_t resource_directory_rva{};
    std::uint32_t resource_directory_size{};
    std::uint32_t exception_directory_rva{};
    std::uint32_t exception_directory_size{};
    std::uint32_t tls_directory_rva{};
    std::uint32_t tls_directory_structure_size{};
    std::uint32_t directory_rva{};
    std::uint32_t directory_size{};
    std::size_t entry_count{};
    std::vector<PeRelocationSourceField> fields;
};

[[nodiscard]] std::uint16_t read_u16(std::span<const std::uint8_t> bytes, std::size_t offset) noexcept {
    return static_cast<std::uint16_t>(bytes[offset]) |
           static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes[offset + 1U]) << 8U);
}

[[nodiscard]] std::uint32_t read_u32(std::span<const std::uint8_t> bytes, std::size_t offset) noexcept {
    return static_cast<std::uint32_t>(bytes[offset]) |
           (static_cast<std::uint32_t>(bytes[offset + 1U]) << 8U) |
           (static_cast<std::uint32_t>(bytes[offset + 2U]) << 16U) |
           (static_cast<std::uint32_t>(bytes[offset + 3U]) << 24U);
}

[[nodiscard]] std::uint64_t read_u64(std::span<const std::uint8_t> bytes, std::size_t offset) noexcept {
    std::uint64_t value{};
    for (std::size_t index{}; index < sizeof(std::uint64_t); ++index)
        value |= static_cast<std::uint64_t>(bytes[offset + index]) << (index * 8U);
    return value;
}

[[nodiscard]] core::Result<core::Bytes> read_masm_image_bytes(
    const source_materialization::ProjectSourceMaterializationQueryProvider& provider, core::Address address,
    std::size_t size, std::string_view description) {
    if (size == 0U || address.offset > std::numeric_limits<std::uint64_t>::max() - (size - 1U))
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "MASM PE metadata read has an invalid address range"));
    auto bytes = provider.read_project_memory(std::move(address), size);
    if (!bytes)
        return std::unexpected(bytes.error());
    if (bytes->size() != size)
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Project memory returned incomplete " + std::string{description}));
    return *bytes;
}

/// Reads validated PE base-relocation cells from the mapped image and retains only cells in the current data-section
/// capture. Relocations are loader evidence for absolute pointer fields even when Listing has no indexed reference.
[[nodiscard]] core::Result<PeRelocationCapture> capture_pe_relocation_fields(
    const source_materialization::ProjectSourceMaterializationQueryProvider& provider,
    const core::Address& section_start, const core::AddressRange& capture_range, std::uint64_t preferred_image_base,
    std::uint8_t pointer_size, std::stop_token stop, bool exception_metadata_only = false) {
    telemetry::Span span{"source.masm_data_section.capture_pe_relocations", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    PeRelocationCapture capture;
    const auto fail = [&span](core::Error error, std::string_view stage)
        -> core::Result<PeRelocationCapture> {
        span.fail(error, stage);
        return std::unexpected(std::move(error));
    };
    if (preferred_image_base == 0U || (pointer_size != 4U && pointer_size != 8U)) {
        span.result("unavailable_image_mapping");
        return capture;
    }
    const core::Address image_base{section_start.space, preferred_image_base};
    const auto header_regions = provider.memory_regions_in_range(core::AddressRange{image_base, image_base}, 1U);
    if (!header_regions)
        return fail(header_regions.error(), "resolve_mapped_header_region");
    if (header_regions->empty() || !header_regions->front().initialized ||
        !header_regions->front().permissions.readable) {
        span.result("unavailable_mapped_headers");
        return capture;
    }
    const auto dos = read_masm_image_bytes(provider, image_base, 0x40U, "PE DOS header");
    if (!dos)
        return fail(dos.error(), "read_dos_header");
    const auto dos_bytes = dos->view();
    if (dos_bytes[0] != 'M' || dos_bytes[1] != 'Z') {
        span.result("not_a_pe_image");
        return capture;
    }
    constexpr std::uint32_t maximum_nt_header_offset{16U * 1024U * 1024U};
    const auto nt_header_offset = read_u32(dos_bytes, 0x3cU);
    if (nt_header_offset == 0U || nt_header_offset > maximum_nt_header_offset)
        return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                      "PE DOS header contains an invalid NT-header offset"),
                    "validate_nt_header_offset");
    if (preferred_image_base > std::numeric_limits<std::uint64_t>::max() - nt_header_offset)
        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "PE NT-header address overflows image addressing"),
                    "validate_nt_header_address");
    const auto coff_address = core::Address{section_start.space, preferred_image_base + nt_header_offset};
    const auto coff = read_masm_image_bytes(provider, coff_address, 24U, "PE COFF header");
    if (!coff)
        return fail(coff.error(), "read_coff_header");
    const auto coff_bytes = coff->view();
    if (coff_bytes[0] != 'P' || coff_bytes[1] != 'E' || coff_bytes[2] != 0U || coff_bytes[3] != 0U)
        return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                      "PE DOS header does not point to a valid PE signature"),
                    "validate_pe_signature");
    const auto optional_header_size = static_cast<std::size_t>(read_u16(coff_bytes, 20U));
    constexpr std::size_t maximum_optional_header_bytes{64U * 1024U};
    if (optional_header_size < 64U || optional_header_size > maximum_optional_header_bytes ||
        preferred_image_base + nt_header_offset >
            std::numeric_limits<std::uint64_t>::max() - coff_bytes.size())
        return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                      "PE optional-header size is outside the supported bound"),
                    "validate_optional_header_size");
    const auto optional_address = core::Address{section_start.space,
                                                 preferred_image_base + nt_header_offset + coff_bytes.size()};
    const auto optional = read_masm_image_bytes(provider, optional_address, optional_header_size,
                                                "PE optional header");
    if (!optional)
        return fail(optional.error(), "read_optional_header");
    const auto optional_bytes = optional->view();
    const auto magic = read_u16(optional_bytes, 0U);
    const bool pe32_plus = magic == 0x20bU;
    if (!pe32_plus && magic != 0x10bU)
        return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                      "PE optional header has an unsupported magic value"),
                    "validate_optional_header_magic");
    const std::size_t directory_count_offset = pe32_plus ? 108U : 92U;
    const std::size_t directory_table_offset = pe32_plus ? 112U : 96U;
    constexpr std::size_t resource_directory_index{2U};
    constexpr std::size_t exception_directory_index{3U};
    constexpr std::size_t base_relocation_directory_index{5U};
    constexpr std::size_t tls_directory_index{9U};
    if (optional_bytes.size() < directory_table_offset || optional_bytes.size() < directory_count_offset + 4U)
        return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                      "PE optional header does not contain the data-directory table"),
                    "validate_data_directory_extent");
    const auto directory_count = read_u32(optional_bytes, directory_count_offset);
    const auto available_directory_count = (optional_bytes.size() - directory_table_offset) / 8U;
    if (directory_count > available_directory_count)
        return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                      "PE optional header declares directories beyond its mapped extent"),
                    "validate_data_directory_extent");
    capture.image_size = read_u32(optional_bytes, 56U);
    capture.image_base = pe32_plus ? read_u64(optional_bytes, 24U) : read_u32(optional_bytes, 28U);
    if (capture.image_base != preferred_image_base || capture.image_size == 0U ||
        capture.image_base > std::numeric_limits<std::uint64_t>::max() - capture.image_size)
        return fail(core::Error::make(core::DiagnosticCode::conflict,
                                      "PE header mapping does not match the project's preferred image mapping"),
                    "validate_image_mapping");
    if (directory_count > resource_directory_index) {
        const auto resource_entry_offset = directory_table_offset + resource_directory_index * 8U;
        capture.resource_directory_rva = read_u32(optional_bytes, resource_entry_offset);
        capture.resource_directory_size = read_u32(optional_bytes, resource_entry_offset + 4U);
        if ((capture.resource_directory_rva == 0U) != (capture.resource_directory_size == 0U) ||
            capture.resource_directory_rva >= capture.image_size ||
            capture.resource_directory_size > capture.image_size - capture.resource_directory_rva ||
            capture.resource_directory_size > data_sections::maximum_section_bytes ||
            capture.image_base > std::numeric_limits<std::uint64_t>::max() - capture.resource_directory_rva)
            return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                          "PE resource directory has an invalid mapped-image extent"),
                        "validate_resource_directory");
    }
    // AMD64 uses three DWORD RVAs per runtime-function entry. ARM64 has a different
    // exception format; do not interpret it using the x64 schema merely because it is PE32+.
    if (pe32_plus && read_u16(coff_bytes, 4U) == 0x8664U && directory_count > exception_directory_index) {
        const auto offset = directory_table_offset + exception_directory_index * 8U;
        capture.exception_directory_rva = read_u32(optional_bytes, offset);
        capture.exception_directory_size = read_u32(optional_bytes, offset + 4U);
        if ((capture.exception_directory_rva == 0U) != (capture.exception_directory_size == 0U) ||
            (capture.exception_directory_rva != 0U &&
             (capture.exception_directory_rva >= capture.image_size ||
              capture.exception_directory_size > capture.image_size - capture.exception_directory_rva ||
              capture.exception_directory_size > data_sections::maximum_section_bytes ||
              capture.exception_directory_size % 12U != 0U)))
            return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                "Invalid AMD64 exception-directory extent"), "validate_exception_directory");
    }
    // Code companions need only the exception directory header, not the base-relocation
    // blocks or TLS metadata. Reuse the PE validation path without rescanning unrelated tables.
    if (exception_metadata_only) {
        span.result("exception_directory_metadata");
        return capture;
    }
    if (directory_count > tls_directory_index) {
        const auto tls_entry_offset = directory_table_offset + tls_directory_index * 8U;
        const auto tls_directory_rva = read_u32(optional_bytes, tls_entry_offset);
        const auto tls_directory_size = read_u32(optional_bytes, tls_entry_offset + 4U);
        const auto tls_structure_size = static_cast<std::uint32_t>(pe32_plus ? 40U : 24U);
        if ((tls_directory_rva == 0U) != (tls_directory_size == 0U) ||
            (tls_directory_rva != 0U &&
             (tls_directory_rva >= capture.image_size || tls_directory_size < tls_structure_size ||
              tls_directory_size > capture.image_size - tls_directory_rva ||
              capture.image_base > std::numeric_limits<std::uint64_t>::max() - tls_directory_rva)))
            return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                          "PE TLS directory has an invalid mapped-image extent"),
                        "validate_tls_directory");
        if (tls_directory_rva != 0U) {
            capture.tls_directory_rva = tls_directory_rva;
            capture.tls_directory_structure_size = tls_structure_size;
            const auto tls_address = core::Address{section_start.space, capture.image_base + tls_directory_rva};
            const auto tls_end = core::Address{section_start.space,
                                               tls_address.offset + tls_structure_size - 1U};
            const auto tls_regions = provider.memory_regions_in_range(core::AddressRange{tls_address, tls_end}, 2U);
            if (!tls_regions)
                return fail(tls_regions.error(), "resolve_tls_directory_region");
            const auto tls_region = std::ranges::find_if(*tls_regions, [&](const core::MemoryRegion& candidate) {
                return candidate.range.contains(tls_address) && candidate.range.contains(tls_end);
            });
            if (tls_region == tls_regions->end() || !tls_region->initialized || !tls_region->file_backed ||
                !tls_region->permissions.readable)
                return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                              "PE TLS directory is not fully contained in initialized file-backed memory"),
                            "validate_tls_directory_region");
        }
    }
    if (directory_count <= base_relocation_directory_index) {
        span.result("no_base_relocation_directory");
        return capture;
    }
    const auto directory_entry_offset = directory_table_offset + base_relocation_directory_index * 8U;
    capture.directory_rva = read_u32(optional_bytes, directory_entry_offset);
    capture.directory_size = read_u32(optional_bytes, directory_entry_offset + 4U);
    if (capture.directory_rva == 0U || capture.directory_size == 0U) {
        span.result("empty_base_relocation_directory");
        return capture;
    }
    if (capture.directory_size > maximum_pe_relocation_directory_bytes ||
        capture.directory_rva >= capture.image_size ||
        capture.directory_size > capture.image_size - capture.directory_rva ||
        capture.image_base > std::numeric_limits<std::uint64_t>::max() - capture.directory_rva)
        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "PE base-relocation directory exceeds its mapped-image or 64 MiB bound"),
                    "validate_base_relocation_directory");

    std::uint32_t directory_offset{};
    while (directory_offset < capture.directory_size) {
        if (stop.stop_requested())
            return fail(core::Error::make(core::DiagnosticCode::cancelled,
                                          "MASM PE relocation capture was cancelled"),
                        "cancelled");
        const auto remaining = capture.directory_size - directory_offset;
        if (remaining < 8U)
            return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                          "PE base-relocation directory ends with a truncated block header"),
                        "read_relocation_block_header");
        const auto block_address = core::Address{section_start.space,
                                                  capture.image_base + capture.directory_rva + directory_offset};
        const auto block_header = read_masm_image_bytes(provider, block_address, 8U,
                                                        "PE base-relocation block header");
        if (!block_header)
            return fail(block_header.error(), "read_relocation_block_header");
        const auto block_bytes = block_header->view();
        const auto page_rva = read_u32(block_bytes, 0U);
        const auto block_size = read_u32(block_bytes, 4U);
        if (page_rva == 0U && block_size == 0U)
            break;
        if (block_size < 8U || (block_size & 1U) != 0U || block_size > remaining || page_rva >= capture.image_size)
            return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                          "PE base-relocation block has invalid bounds"),
                        "validate_relocation_block");
        const auto entry_bytes = block_size - 8U;
        std::uint32_t entry_offset{};
        while (entry_offset < entry_bytes) {
            if (stop.stop_requested())
                return fail(core::Error::make(core::DiagnosticCode::cancelled,
                                              "MASM PE relocation capture was cancelled"),
                            "cancelled");
            const auto chunk_size = static_cast<std::size_t>(std::min<std::uint32_t>(
                static_cast<std::uint32_t>(pe_relocation_read_chunk_bytes), entry_bytes - entry_offset));
            const auto entries_address = core::Address{section_start.space,
                capture.image_base + capture.directory_rva + directory_offset + 8U + entry_offset};
            const auto entries = read_masm_image_bytes(provider, entries_address, chunk_size,
                                                       "PE base-relocation entries");
            if (!entries)
                return fail(entries.error(), "read_relocation_entries");
            const auto entry_values = entries->view();
            for (std::size_t index{}; index < entry_values.size(); index += 2U) {
                ++capture.entry_count;
                const auto entry = read_u16(entry_values, index);
                const auto type = static_cast<std::uint16_t>(entry >> 12U);
                const auto target_rva = static_cast<std::uint64_t>(page_rva) + (entry & 0x0fffU);
                if (target_rva >= capture.image_size)
                    return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                                  "PE base-relocation target lies outside the mapped image"),
                                "validate_relocation_target");
                const std::uint8_t width = pe32_plus && type == 10U ? 8U : !pe32_plus && type == 3U ? 4U : 0U;
                if (width == 0U || target_rva + width > capture.image_size ||
                    capture.image_base > std::numeric_limits<std::uint64_t>::max() - target_rva)
                    continue;
                const auto field_address = capture.image_base + target_rva;
                if (field_address < capture_range.start.offset || field_address > capture_range.end.offset ||
                    width - 1U > capture_range.end.offset - field_address ||
                    field_address < section_start.offset ||
                    field_address - section_start.offset > std::numeric_limits<std::uint64_t>::max() - width)
                    continue;
                capture.fields.push_back({field_address - section_start.offset, width});
                if (capture.fields.size() > data_sections::maximum_reference_candidates)
                    return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                  "MASM data section exceeds its base-relocation capture limit"),
                                "bound_relocation_fields");
            }
            entry_offset += static_cast<std::uint32_t>(chunk_size);
        }
        directory_offset += block_size;
    }
    std::ranges::sort(capture.fields, {}, &PeRelocationSourceField::section_offset);
    capture.fields.erase(std::unique(capture.fields.begin(), capture.fields.end(), [](const auto& left, const auto& right) {
        return left.section_offset == right.section_offset && left.width == right.width;
    }), capture.fields.end());
    span.attribute("recode.source.masm.section.relocation_directory_rva",
                   static_cast<std::int64_t>(capture.directory_rva));
    span.attribute("recode.source.masm.section.relocation_directory_size",
                   static_cast<std::int64_t>(capture.directory_size));
    span.attribute("recode.source.masm.section.relocation_entry_count",
                   static_cast<std::int64_t>(capture.entry_count));
    span.attribute("recode.source.masm.section.relocation_field_count",
                   static_cast<std::int64_t>(capture.fields.size()));
    span.result(capture.fields.empty() ? "no_relocation_fields_in_section" : "captured_relocation_fields");
    return capture;
}

/// Converts mapped relocation fields to candidates by reading fixed, bounded windows of the current data section.
[[nodiscard]] core::Result<std::vector<masm::DataSectionReferenceCandidate>> relocation_reference_candidates(
    const source_materialization::ProjectSourceMaterializationQueryProvider& provider,
    const core::MemoryRegion& region, std::size_t section_size, std::stop_token stop,
    const PeRelocationCapture& capture) {
    std::vector<masm::DataSectionReferenceCandidate> candidates;
    if (capture.fields.empty())
        return candidates;
    const auto image_end = capture.image_base + capture.image_size;
    const data_sections::ByteReader reader = [&](std::uint64_t offset,
                                                 std::span<std::uint8_t> destination) -> core::Result<void> {
        const core::Address address{region.range.start.space, region.range.start.offset + offset};
        const auto bytes = read_masm_image_bytes(provider, address, destination.size(),
                                                 "relocation-backed section data");
        if (!bytes)
            return std::unexpected(bytes.error());
        const auto values = bytes->view();
        if (values.size() != destination.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Incomplete PE relocation byte window"));
        std::ranges::copy(values, destination.begin());
        return {};
    };
    data_sections::BoundedByteWindow window{section_size, pe_relocation_pointer_window_bytes, reader};
    for (const auto& field : capture.fields) {
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "MASM relocation target capture was cancelled"));
        const auto bytes = window.read(field.section_offset, field.width, pe_relocation_pointer_window_bytes);
        if (!bytes)
            return std::unexpected(bytes.error());
        std::uint64_t target_address{};
        for (std::size_t index{}; index < bytes->size(); ++index)
            target_address |= static_cast<std::uint64_t>((*bytes)[index]) << (index * 8U);
        std::optional<core::Address> target;
        if (target_address >= capture.image_base && target_address < image_end)
            target = core::Address{region.range.start.space, target_address};
        candidates.push_back({field.section_offset, target, {}, {}, false,
                              data_sections::ReferenceFieldEncoding{
                                  field.width, data_sections::RelocationEncoding::pointer}});
    }
    return candidates;
}

/// Reconstructs image-relative resource payload references that are absent from the project's reference index.
[[nodiscard]] core::Result<std::vector<masm::DataSectionReferenceCandidate>> resource_reference_candidates(
    const source_materialization::ProjectSourceMaterializationQueryProvider& provider,
    const core::MemoryRegion& region, const core::AddressRange& capture_range, std::size_t section_size,
    const PeRelocationCapture& capture, std::stop_token stop) {
    std::vector<masm::DataSectionReferenceCandidate> candidates;
    if (capture.resource_directory_rva == 0U || capture.resource_directory_size == 0U ||
        capture_range.start.offset < capture.image_base || capture_range.end.offset < capture.image_base)
        return candidates;
    const auto directory_begin = static_cast<std::uint64_t>(capture.resource_directory_rva);
    const auto directory_end = directory_begin + capture.resource_directory_size;
    const auto section_begin = capture_range.start.offset - capture.image_base;
    const auto section_end = capture_range.end.offset - capture.image_base + 1U;
    if (section_begin >= directory_end || directory_begin >= section_end)
        return candidates;

    telemetry::Span span{"source.masm_data_section.capture_resource_rvas", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    constexpr std::size_t read_window_bytes{64U * 1024U};
    std::vector<std::uint8_t> read_window;
    std::uint64_t read_window_start{std::numeric_limits<std::uint64_t>::max()};
    const data_sections::ByteReader read_resource_bytes =
        [&](std::uint64_t offset, std::span<std::uint8_t> destination) -> core::Result<void> {
        if (offset > capture.resource_directory_size ||
            destination.size() > capture.resource_directory_size - offset)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "PE resource metadata read exceeds its directory"));
        std::size_t written{};
        while (written < destination.size()) {
            if (stop.stop_requested())
                return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                         "PE resource metadata capture was cancelled"));
            const auto absolute_offset = offset + written;
            const auto window_start = (absolute_offset / read_window_bytes) * read_window_bytes;
            if (read_window_start != window_start) {
                read_window_start = window_start;
                const auto window_size = static_cast<std::size_t>(std::min<std::uint64_t>(
                    read_window_bytes, capture.resource_directory_size - window_start));
                const core::Address window_address{
                    region.range.start.space, capture.image_base + capture.resource_directory_rva + window_start};
                const auto bytes = read_masm_image_bytes(provider, window_address, window_size,
                                                         "PE resource-directory metadata");
                if (!bytes)
                    return std::unexpected(bytes.error());
                const auto values = bytes->values();
                read_window.assign(values.begin(), values.end());
            }
            const auto local_offset = static_cast<std::size_t>(absolute_offset - read_window_start);
            const auto count = std::min(destination.size() - written, read_window.size() - local_offset);
            std::ranges::copy(std::span<const std::uint8_t>{read_window}.subspan(local_offset, count),
                              destination.begin() + static_cast<std::ptrdiff_t>(written));
            written += count;
        }
        return {};
    };
    const auto fields = data_sections::capture_resource_data_rva_fields(
        capture.resource_directory_size, capture.image_size, read_resource_bytes, stop);
    if (!fields) {
        span.fail(fields.error(), "walk_resource_tree");
        return std::unexpected(fields.error());
    }
    for (const auto& field : *fields) {
        const auto field_rva = directory_begin + field.field_offset;
        if (field_rva >= directory_end || sizeof(std::uint32_t) > directory_end - field_rva ||
            field_rva > std::numeric_limits<std::uint64_t>::max() - capture.image_base)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "PE resource RVA field exceeds its directory extent"));
        const auto field_address = capture.image_base + field_rva;
        if (field_address < capture_range.start.offset || field_address > capture_range.end.offset ||
            sizeof(std::uint32_t) - 1U > capture_range.end.offset - field_address ||
            field_address < region.range.start.offset ||
            field_address - region.range.start.offset >= section_size ||
            sizeof(std::uint32_t) > section_size - (field_address - region.range.start.offset))
            continue;
        candidates.push_back({field_address - region.range.start.offset,
                              core::Address{region.range.start.space, capture.image_base + field.target_rva},
                              {}, {}, false,
                              data_sections::ReferenceFieldEncoding{
                                  4U, data_sections::RelocationEncoding::image_relative}});
    }
    span.attribute("recode.source.masm.section.resource_directory_rva",
                   static_cast<std::int64_t>(capture.resource_directory_rva));
    span.attribute("recode.source.masm.section.resource_directory_size",
                   static_cast<std::int64_t>(capture.resource_directory_size));
    span.attribute("recode.source.masm.section.resource_leaf_count", static_cast<std::int64_t>(fields->size()));
    span.attribute("recode.source.masm.section.resource_rva_candidate_count",
                   static_cast<std::int64_t>(candidates.size()));
    span.result(candidates.empty() ? "no_resource_rva_fields_in_section_part" : "captured_resource_rva_fields");
    return candidates;
}

/// Recover all runtime-function RVAs directly from the PE directory, even if Listing
/// did not create any xrefs. The section name is irrelevant; the data directory is authoritative.
[[nodiscard]] core::Result<std::vector<masm::DataSectionReferenceCandidate>> exception_reference_candidates(
    const source_materialization::ProjectSourceMaterializationQueryProvider& provider,
    const core::MemoryRegion& region, const core::AddressRange& capture_range,
    const PeRelocationCapture& capture, std::stop_token stop) {
    std::vector<masm::DataSectionReferenceCandidate> candidates;
    if (capture.exception_directory_size == 0U)
        return candidates;
    const auto directory_begin = capture.image_base + capture.exception_directory_rva;
    const auto directory_end = directory_begin + capture.exception_directory_size;
    const auto image_end = capture.image_base + capture.image_size;
    if (capture_range.start.offset >= image_end || capture_range.end.offset < capture.image_base)
        return candidates;
    const data_sections::ByteReader reader = [&](std::uint64_t offset,
                                                 std::span<std::uint8_t> destination) -> core::Result<void> {
        const auto bytes = read_masm_image_bytes(provider,
            {region.range.start.space, directory_begin + offset}, destination.size(), "PE exception directory");
        if (!bytes)
            return std::unexpected(bytes.error());
        std::ranges::copy(bytes->view(), destination.begin());
        return {};
    };
    const auto append_fields = [&](const auto& fields, std::uint64_t source_base) -> core::Result<void> {
        for (const auto& field : fields) {
            if (candidates.size() >= data_sections::maximum_reference_candidates)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                    "MASM exception reference capture exceeds its candidate budget"));
            std::optional<core::Address> range_begin;
            std::optional<core::Address> range_end;
            if (field.range_begin_rva)
                range_begin = core::Address{region.range.start.space, capture.image_base + *field.range_begin_rva};
            if (field.range_end_rva)
                range_end = core::Address{region.range.start.space, capture.image_base + *field.range_end_rva};
            candidates.push_back({source_base + field.field_offset - region.range.start.offset,
                core::Address{region.range.start.space, capture.image_base + field.target_rva},
                {}, {}, false, data_sections::ReferenceFieldEncoding{4U, data_sections::RelocationEncoding::image_relative},
                range_begin, range_end});
        }
        return {};
    };
    if (capture_range.start.offset < directory_end && capture_range.end.offset >= directory_begin) {
        const auto begin = std::max(directory_begin, capture_range.start.offset) - directory_begin;
        const auto end = std::min(directory_end - 1U, capture_range.end.offset) - directory_begin + 1U;
        const auto fields = data_sections::capture_runtime_function_rva_fields(
            capture.exception_directory_size, capture.image_size, begin, end, reader, stop);
        if (!fields)
            return std::unexpected(fields.error());
        if (const auto appended = append_fields(*fields, directory_begin); !appended)
            return std::unexpected(appended.error());
    }

    // Follow unwind roots by RVA, not by section name: MSVC frequently merges .xdata into .rdata.
    // Cache one mapped byte window, shared by dense sorted roots, and never read across a mapping
    // boundary or assume the complete preferred-image extent is initialized.
    std::optional<core::MemoryRegion> mapped;
    std::vector<std::uint8_t> cached;
    std::uint64_t cached_start{};
    const data_sections::ByteReader read_image = [&](std::uint64_t rva,
                                                     std::span<std::uint8_t> destination) -> core::Result<void> {
        if (destination.empty() || rva >= capture.image_size || destination.size() > capture.image_size - rva)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                "AMD64 unwind metadata read exceeds the mapped image"));
        const core::Address address{region.range.start.space, capture.image_base + rva};
        const core::Address last{address.space, address.offset + destination.size() - 1U};
        if (!mapped || !mapped->range.contains(address) || !mapped->range.contains(last)) {
            const auto found = provider.memory_region_at(address);
            if (!found)
                return std::unexpected(found.error());
            if (!*found || !(**found).initialized || !(**found).permissions.readable ||
                !(**found).range.contains(last))
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                    "AMD64 unwind metadata is not fully mapped in readable initialized memory"));
            mapped = **found;
            cached.clear();
        }
        if (rva < cached_start || rva - cached_start > cached.size() ||
            destination.size() > cached.size() - static_cast<std::size_t>(rva - cached_start)) {
            const auto available = std::min(image_end - address.offset,
                                            mapped->range.end.offset - address.offset + 1U);
            const auto count = static_cast<std::size_t>(std::min<std::uint64_t>(available, 64U * 1024U));
            const auto bytes = read_masm_image_bytes(provider, address, count, "PE unwind information");
            if (!bytes)
                return std::unexpected(bytes.error());
            const auto view = bytes->view();
            cached.assign(view.begin(), view.end());
            cached_start = rva;
        }
        std::ranges::copy(std::span<const std::uint8_t>{cached}.subspan(
            static_cast<std::size_t>(rva - cached_start), destination.size()), destination.begin());
        return {};
    };
    const auto begin_rva = std::max(capture_range.start.offset, capture.image_base) - capture.image_base;
    const auto end_rva = std::min(capture_range.end.offset, image_end - 1U) - capture.image_base + 1U;
    const auto unwind_fields = data_sections::capture_unwind_rva_fields(
        capture.exception_directory_size, capture.image_size, begin_rva, end_rva, reader, read_image, stop);
    if (!unwind_fields)
        return std::unexpected(unwind_fields.error());
    if (const auto appended = append_fields(*unwind_fields, capture.image_base); !appended)
        return std::unexpected(appended.error());
    return candidates;
}

/// Builds the address-backed global identity exposed by Global Search for reverse source-dependency lookup.
[[nodiscard]] std::string global_symbol_dependency_id(std::string_view space, std::uint64_t offset) {
    return "global." + std::string{space} + ".0x" + std::format("{:X}", offset);
}

[[nodiscard]] std::string digest_hex(std::span<const unsigned char> bytes) {
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string result;
    result.reserve(bytes.size() * 2U);
    for (const auto value : bytes) {
        result.push_back(digits[value >> 4U]);
        result.push_back(digits[value & 0x0fU]);
    }
    return result;
}

} // namespace

core::Result<void> detail::capture_masm_unwind_layout_constraints(
    const source_materialization::ProjectSourceMaterializationQueryProvider& provider,
    masm::Input& input, std::span<const core::FunctionSnapshot> functions) {
    if (functions.empty() || input.preferred_image_base == 0U)
        return {};
    const auto image_base = input.preferred_image_base;
    const auto& image_space = functions.front().key.entry.space;
    const core::Address base_address{image_space, image_base};
    const auto metadata = capture_pe_relocation_fields(provider, base_address,
        core::AddressRange{base_address, base_address}, image_base, 8U, {}, true);
    if (!metadata)
        return std::unexpected(metadata.error());
    if (metadata->exception_directory_size == 0U)
        return {};

    // Listing body ownership and PE runtime intervals are independent partitions. Query
    // each owned range once and attach its contained PE records, including interior ones.
    std::map<std::uint32_t, std::vector<std::pair<std::size_t, std::uint32_t>>> owners;
    for (std::size_t i{}; i < std::min(functions.size(), input.functions.size()); ++i)
        for (const auto& range : functions[i].body.ranges()) {
            if (range.start.space != image_space || range.end.space != image_space ||
                range.start.offset < image_base || range.end.offset < range.start.offset ||
                range.end.offset - image_base >= metadata->image_size)
                continue;
            const auto begin = static_cast<std::uint32_t>(range.start.offset - image_base);
            const auto end = static_cast<std::uint32_t>(range.end.offset - image_base + 1U);
            owners[begin].emplace_back(i, end);
        }
    const data_sections::ByteReader read_image = [&](std::uint64_t rva,
                                                     std::span<std::uint8_t> destination) -> core::Result<void> {
        if (rva >= metadata->image_size || destination.size() > metadata->image_size - rva)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                "Unwind layout read exceeds original image"));
        const auto bytes = read_masm_image_bytes(provider, {image_space, image_base + rva},
                                                 destination.size(), "unwind layout metadata");
        if (!bytes)
            return std::unexpected(bytes.error());
        std::ranges::copy(bytes->view(), destination.begin());
        return {};
    };
    const data_sections::ByteReader read_directory = [&](std::uint64_t offset,
                                                         std::span<std::uint8_t> destination) {
        return read_image(static_cast<std::uint64_t>(metadata->exception_directory_rva) + offset, destination);
    };
    std::map<std::uint64_t, data_sections::RuntimeFunctionRecord> probes;
    using RecordKey = std::tuple<std::uint32_t, std::uint32_t, std::uint32_t>;
    struct WorkItem final {
        std::size_t function_index{};
        data_sections::RuntimeFunctionRecord record;
    };
    std::vector<WorkItem> pending;
    for (const auto& [begin, ranges] : owners)
        for (const auto& [index, end] : ranges) {
            std::optional<std::uint32_t> function_entry;
            const auto entry = functions[index].key.entry;
            if (entry.space == image_space && entry.offset >= image_base &&
                entry.offset - image_base < metadata->image_size)
                function_entry = static_cast<std::uint32_t>(entry.offset - image_base);
            const auto found = data_sections::runtime_function_records_owned_by_range(
                metadata->exception_directory_size, metadata->image_size, begin, end,
                function_entry, read_directory, probes);
            if (!found)
                return std::unexpected(found.error());
            for (const auto& record : *found)
                pending.push_back({index, record});
        }
    // Cache layout facts by runtime record rather than source function. Chained records
    // may be reached from several secondary records but should be decoded only once.
    std::map<RecordKey, data_sections::UnwindLayoutFacts> layout_facts;
    std::set<std::pair<std::size_t, RecordKey>> visited;
    for (std::size_t next{}; next < pending.size(); ++next) {
        const auto item = pending[next];
        const auto& record = item.record;
        const RecordKey key{record.begin, record.end, record.unwind};
        if (!visited.emplace(item.function_index, key).second)
            continue;
        auto found = layout_facts.find(key);
        if (found == layout_facts.end()) {
            const auto facts = data_sections::capture_unwind_layout_facts(record, metadata->image_size, read_image);
            if (!facts)
                return std::unexpected(facts.error());
            found = layout_facts.emplace(key, *facts).first;
        }
        const auto& facts = found->second;
        auto& function = input.functions[item.function_index];
        const core::Address begin{image_space, image_base + record.begin};
        const core::Address end{image_space, image_base + record.end};
        // These extra labels use the same identity as the data-side resolver. They
        // are validated against actual captured instruction starts/ends by the renderer.
        function.code_start_boundaries.push_back(begin);
        function.code_end_boundaries.push_back(end);
        // Keep full interval coverage separate from exact unwind offset constraints.
        // A zero-length prolog does not make it safe to omit bytes from the body.
        function.runtime_code_intervals.push_back({begin, end});
        const auto protected_end = facts.preserve_entire_range
            ? record.end : record.begin + facts.prolog_size;
        if (protected_end != record.begin || !facts.operation_end_offsets.empty())
            function.unwind_layout_constraints.push_back({
                begin, {image_space, image_base + protected_end}, facts.operation_end_offsets});
        if (facts.chained_record) {
            const auto& chain = *facts.chained_record;
            // A chained primary interval can extend beyond its Listing owner because
            // the runtime interval may include trailing executable alignment bytes.
            // Assign it by BeginAddress ownership, then let bounded gap capture verify
            // the bytes before the renderer accepts the complete interval.
            for (auto owner = owners.begin(); owner != owners.end() && owner->first <= chain.begin; ++owner)
                for (const auto& [index, owner_end] : owner->second) {
                    const auto entry = functions[index].key.entry;
                    const bool entry_owns_interval = entry.space == image_space && entry.offset >= image_base &&
                        entry.offset - image_base == chain.begin;
                    if (chain.begin < owner_end || entry_owns_interval)
                        pending.push_back({index, chain});
                }
        }
        if (pending.size() > data_sections::maximum_reference_candidates)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                "Unwind layout closure exceeds its record budget"));
    }
    return {};
}

core::Result<std::vector<std::pair<std::uint64_t, std::uint64_t>>>
BackendSourceRpcService::regenerate_masm_data_section(
    const core::MemoryRegion& region, std::string_view artifact_name, std::uint64_t requested_revision,
    std::string_view input_fingerprint, std::uint32_t part_index, std::uint32_t part_count,
    std::optional<std::pair<std::uint64_t, std::uint64_t>> part_range,
    const std::function<core::Result<bool>()>& publication_gate, std::stop_token stop) {
    telemetry::Span span{"source.masm_data_section", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                         "source"};
    span.attribute("recode.program.id", context_.project_state.descriptor.id);
    span.attribute("recode.source.masm.section", artifact_name);
    span.attribute("recode.project.revision", static_cast<std::int64_t>(requested_revision));
    const auto fail = [&span](core::Error error, std::string_view stage)
        -> core::Result<std::vector<std::pair<std::uint64_t, std::uint64_t>>> {
        span.fail(error, stage);
        return std::unexpected(std::move(error));
    };
    if (stop.stop_requested())
        return fail(
            core::Error::make(core::DiagnosticCode::cancelled, "MASM data-section generation stopped before capture"),
            "cancelled");
    if (!context_.project_state.facade || artifact_name.empty() || artifact_name.size() > 128U ||
        target_pointer_size() != 8U)
        return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                      "MASM data-section generation requires a valid x64 project section"),
                    "validate_input");

    const bool planning = part_index == 0U && part_count == 0U && !part_range;
    const bool finalizing = part_index == 0U && part_count != 0U && !part_range;
    const bool rendering_part = part_index != 0U && part_count != 0U && part_index <= part_count && part_range;
    if ((!planning && !finalizing && !rendering_part) || part_count > 16'384U)
        return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                      "MASM section task has an invalid part phase or range"),
                    "validate_part_phase");
    if (rendering_part) {
        if (!publication_gate)
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "MASM part publication requires its current-plan gate"),
                        "validate_part_publication_gate");
        const auto current_plan = publication_gate();
        if (!current_plan)
            return fail(current_plan.error(), "validate_part_publication_gate");
        if (!*current_plan) {
            span.result("part_plan_superseded_before_capture");
            return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
        }
    }

    const source_materialization::ProjectGeneratedArtifactProvider artifact_provider{
        context_.project_state.descriptor.rootPath};
    if (finalizing) {
        if (!publication_gate)
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "MASM section-chain cleanup requires its current-plan gate"),
                        "validate_chain_cleanup_gate");
        const auto current_plan = publication_gate();
        if (!current_plan)
            return fail(current_plan.error(), "validate_chain_cleanup_gate");
        if (!*current_plan) {
            span.result("chain_cleanup_superseded_before_run");
            return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
        }
        const auto safe_section = data_sections::safe_section_file_stem(artifact_name);
        source_materialization::ProjectSourceMaterializationFileIndexProvider source_index_provider{
            context_.project_state.facade->source_materialization_file_index_provider()};
        const auto cleanup_plan_current = publication_gate();
        if (!cleanup_plan_current)
            return fail(cleanup_plan_current.error(), "revalidate_section_chain_cleanup_gate");
        if (!*cleanup_plan_current) {
            span.result("chain_cleanup_superseded");
            return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
        }
        // Part one used to be a same-level include. Remove that obsolete physical path after
        // its stable source identity has been republished at <section>.asm.
        const auto obsolete_first_part = artifact_provider.remove("asm/" + safe_section + "_part_1.inc");
        if (!obsolete_first_part)
            return fail(obsolete_first_part.error(), "remove_obsolete_first_section_part");
        span.attribute("recode.source.masm.section.part_count", static_cast<std::int64_t>(part_count));
        if (!source_index_provider.available())
            return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                          "MASM chain cleanup has no source dependency index"),
                        "resolve_stale_part_index");
        const auto stale_records = source_index_provider.source_file_records_for_artifact_owner_after_part(
            region.id.value(), part_count);
        if (!stale_records)
            return fail(stale_records.error(), "query_stale_section_part_records");
        std::vector<core::SourceFileIdentity> stale_identities;
        stale_identities.reserve(stale_records->size());
        constexpr std::size_t stale_index_batch_size{500U};
        for (const auto& stale_record : *stale_records) {
            const auto cleanup_plan_current = publication_gate();
            if (!cleanup_plan_current)
                return fail(cleanup_plan_current.error(), "revalidate_indexed_stale_part_cleanup_gate");
            if (!*cleanup_plan_current) {
                span.result("indexed_stale_part_cleanup_superseded");
                return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
            }
            const auto& metadata = stale_record.artifact_metadata;
            if (!metadata || metadata->kind != "masm_data_section_part" ||
                metadata->owner_id != region.id.value() || metadata->artifact_name != artifact_name ||
                metadata->part_index <= part_count || metadata->part_count < metadata->part_index ||
                stale_record.relative_path != data_sections::section_part_relative_path(
                                                  artifact_name, metadata->part_index))
                return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                              "Indexed stale MASM part metadata does not match its owner path"),
                            "validate_stale_section_part_record");
            const auto expected_identity = data_sections::section_part_source_identity(
                region.id.value(), metadata->part_index);
            if (!expected_identity || expected_identity->id != stale_record.identity.id)
                return fail(expected_identity ? core::Error::make(
                                                    core::DiagnosticCode::projection_failure,
                                                    "Indexed stale MASM part has an invalid stable source identity")
                                              : expected_identity.error(),
                            "validate_stale_section_part_identity");
            const auto removed = artifact_provider.remove(stale_record.relative_path);
            if (!removed)
                return fail(removed.error(), "remove_stale_indexed_masm_section_part");
            stale_identities.push_back(stale_record.identity);
            if (stale_identities.size() == stale_index_batch_size) {
                const auto removed_index = source_index_provider.remove_files(stale_identities);
                if (!removed_index)
                    return fail(removed_index.error(), "remove_stale_masm_section_part_index_batch");
                stale_identities.clear();
            }
        }
        if (!stale_identities.empty()) {
            const auto removed_index = source_index_provider.remove_files(stale_identities);
            if (!removed_index)
                return fail(removed_index.error(), "remove_stale_masm_section_part_index_batch");
        }
        span.result("section_chain_cleaned");
        return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
    }

    const auto live_query = context_.project_state.facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query || source_materialization::ProjectSourceMaterializationQueryProvider{query}.current_revision().value != requested_revision)
        return fail(
            core::Error::make(core::DiagnosticCode::conflict, "MASM data-section input revision is no longer current"),
            "pin_revision");
    source_materialization::ProjectSourceMaterializationQueryProvider project_provider{query, context_.project_state.facade};
    const auto current_region = project_provider.memory_region_at(region.range.start);
    if (!current_region)
        return fail(current_region.error(), "read_current_section");
    if (!current_region->has_value() || current_region->value().id != region.id ||
        current_region->value().range != region.range ||
        current_region->value().content_object_id != region.content_object_id || !region.initialized ||
        !region.permissions.readable || region.permissions.executable ||
        region.range.start.space != region.range.end.space || region.range.start.offset > region.range.end.offset)
        return fail(core::Error::make(core::DiagnosticCode::conflict,
                                      "MASM data-section task no longer matches an initialized data-like region"),
                    "validate_current_section");
    const auto section_byte_delta = region.range.end.offset - region.range.start.offset;
    if (section_byte_delta == std::numeric_limits<std::uint64_t>::max())
        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "MASM data section byte extent overflows 64-bit addressing"),
                    "validate_section_size");
    const auto section_size_u64 = section_byte_delta + 1U;
    if (section_size_u64 > data_sections::maximum_section_bytes ||
        section_size_u64 > std::numeric_limits<std::size_t>::max())
        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "MASM data section exceeds its 64 MiB working-set limit"),
                    "validate_section_size");
    const auto section_size = static_cast<std::size_t>(section_size_u64);
    if (rendering_part && (part_range->first >= part_range->second || part_range->second > section_size_u64))
        return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                      "MASM section part range is outside its original section"),
                    "validate_part_range");
    const core::AddressRange capture_range{
        core::Address{region.range.start.space,
                      region.range.start.offset + (rendering_part ? part_range->first : 0U)},
        core::Address{region.range.start.space,
                      region.range.start.offset +
                          (rendering_part ? part_range->second - 1U : section_size_u64 - 1U)}};
    span.attribute("recode.source.masm.section.file_backed", region.file_backed);

    data_sections::Input input;
    input.section_name = region.name;
    input.artifact_name = std::string{artifact_name};
    input.section_file_backed = region.file_backed;
    input.non_strict_errors = context_.masm_non_strict_errors;
    input.kind =
        region.permissions.writable ? data_sections::SectionKind::writable : data_sections::SectionKind::read_only;
    input.start = region.range.start;
    input.section_size = section_size;
    input.pointer_size = static_cast<std::uint8_t>(target_pointer_size());

    telemetry::Span data_object_span{"source.masm_data_section.capture_data_objects", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
    const auto object_capture = project_provider.capture_masm_data_objects(
        capture_range, stop, [&](const core::DataObject& object, std::uint64_t annotation_end) -> core::Result<void> {
            // The indexed query promises only that a root starts in this region. A recovered type can run past the
            // mapped boundary; clamp its annotation, not the independently streamed section bytes.
            if (rendering_part && annotation_end > capture_range.end.offset)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "MASM part boundary splits a captured typed or string data object"));
            data_sections::DataObjectRoot root;
            root.offset = object.range.start.offset - region.range.start.offset;
            root.data_size = annotation_end - object.range.start.offset + 1U;
            if (object.type_state == core::FactState::present)
                root.data_type_id = object.type.value();
            root.string_value = object.string_value;
            if (!object.string_value) {
                root.display_type_name = object.display;
                data_sections::truncate_comment_text(root.display_type_name,
                                                     data_sections::maximum_data_object_display_comment_bytes);
            }
            root.string_text = object.value_state == core::FactState::present && !object.value.empty()
                                   ? object.value
                                   : object.display;
            data_sections::truncate_comment_text(root.string_text,
                                                 data_sections::maximum_data_object_string_comment_bytes);
            input.data_objects.push_back(std::move(root));
            return {};
        });
    if (!object_capture)
        return fail(object_capture.error(), "capture_section_data_objects");
    data_object_span.attribute("recode.source.masm.section.data_object_count",
                               static_cast<std::int64_t>(object_capture->object_count));
    data_object_span.attribute("recode.source.masm.section.clipped_data_objects",
                               static_cast<std::int64_t>(object_capture->clipped_object_count));
    data_object_span.result("captured_indexed_pages");

    telemetry::Span symbol_span{"source.masm_data_section.capture_symbols", telemetry::current_operation_id(),
                                telemetry::SpanKind::internal, "source"};
    auto symbol_capture = project_provider.capture_masm_section_symbols(capture_range, stop);
    if (!symbol_capture)
        return fail(symbol_capture.error(), "capture_section_symbols");
    std::map<std::uint64_t, const source_materialization::SourceMasmImportedGlobal*> imported_globals_by_offset;
    std::set<std::uint64_t> ambiguous_import_offsets;
    for (const auto& imported : symbol_capture->imported_globals) {
        if (imported.address.space != region.range.start.space ||
            imported.address.offset < capture_range.start.offset ||
            imported.address.offset > capture_range.end.offset ||
            !imported.symbol_name.starts_with("__imp_") || imported.symbol_name.size() <= 6U)
            continue;
        const auto relative_offset = imported.address.offset - region.range.start.offset;
        if (ambiguous_import_offsets.contains(relative_offset))
            continue;
        const auto [existing, inserted] = imported_globals_by_offset.try_emplace(relative_offset, &imported);
        if (!inserted && (existing->second->entity_id != imported.entity_id ||
                          existing->second->symbol_name != imported.symbol_name)) {
            imported_globals_by_offset.erase(existing);
            ambiguous_import_offsets.insert(relative_offset);
        }
    }
    for (const auto& [offset, imported] : imported_globals_by_offset) {
        input.import_slots.push_back({offset, input.pointer_size, {}, imported->symbol_name.substr(6U),
                                      imported->entity_id});
    }
    auto section_symbols = std::move(symbol_capture->symbols_by_identity);
    std::vector<std::string> section_global_ids;
    std::vector<core::Address> section_symbol_addresses;
    section_global_ids.reserve(section_symbols.size());
    section_symbol_addresses.reserve(section_symbols.size());
    for (const auto& [id, address] : section_symbols) {
        section_global_ids.push_back(id);
        section_symbol_addresses.push_back(address);
    }
    symbol_span.attribute("recode.source.masm.section.global_symbol_id_count",
                          static_cast<std::int64_t>(section_global_ids.size()));
    symbol_span.attribute("recode.source.masm.section.symbol_page_count",
                          static_cast<std::int64_t>(symbol_capture->page_count));
    symbol_span.result("captured_address_pages");

    telemetry::Span reference_span{"source.masm_data_section.capture_references", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "source"};
    std::vector<masm::DataSectionReferenceCandidate> reference_candidates;
    const auto reference_capture = project_provider.capture_masm_references_in_range(
        capture_range, stop, [&](const core::Reference& reference) -> core::Result<void> {
            const auto kind = core::effective_reference_kind(reference);
            if (reference.source_reference ||
                kind == core::ReferenceKind::fallthrough || kind == core::ReferenceKind::scalar ||
                source_materialization::is_stack_or_register_masm_reference(reference))
                return {};
            if (!reference.target && !reference.target_entity)
                return {};
            if (reference_candidates.size() >= data_sections::maximum_reference_candidates)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "MASM data section exceeds its 262144-reference capture limit"));
            const bool external =
                reference.external || reference.location_kind == core::ReferenceLocationKind::external;
            reference_candidates.push_back(
                {reference.source.offset - region.range.start.offset, reference.target,
                 reference.target_entity ? reference.target_entity->value() : std::string{},
                 external ? reference.location_name : std::string{}, external});
            return {};
        });
    if (!reference_capture)
        return fail(reference_capture.error(), "capture_section_references");
    const auto pe_relocations = capture_pe_relocation_fields(
        project_provider, region.range.start, capture_range, context_.query_state.preferred_image_base,
        input.pointer_size, stop);
    if (!pe_relocations)
        return fail(pe_relocations.error(), "capture_pe_base_relocations");
    if (pe_relocations->tls_directory_structure_size != 0U) {
        const core::Address tls_address{region.range.start.space,
                                        pe_relocations->image_base + pe_relocations->tls_directory_rva};
        if (region.range.contains(tls_address)) {
            const auto tls_size = static_cast<std::uint64_t>(pe_relocations->tls_directory_structure_size);
            if (!region.file_backed || tls_size == 0U || tls_size - 1U > region.range.end.offset - tls_address.offset)
                return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                              "PE TLS directory does not fit in one file-backed section"),
                            "validate_tls_section_extent");
            const auto tls_offset = tls_address.offset - region.range.start.offset;
            if (tls_offset >= capture_range.start.offset - region.range.start.offset &&
                tls_offset <= capture_range.end.offset - region.range.start.offset) {
                if (tls_size - 1U > capture_range.end.offset - tls_address.offset)
                    return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                                  "MASM section chunk splits the PE TLS directory"),
                                "validate_tls_part_extent");
                constexpr std::string_view tls_link_name{"_tls_used"};
                const auto conflicting_symbol = std::ranges::find_if(input.symbols, [](const auto& symbol) {
                    return symbol.link_name == "_tls_used";
                });
                if (conflicting_symbol != input.symbols.end() && conflicting_symbol->offset != tls_offset)
                    return fail(core::Error::make(core::DiagnosticCode::conflict,
                                                  "PE TLS linker symbol conflicts with an existing section symbol"),
                                "validate_tls_linker_symbol");
                if (conflicting_symbol == input.symbols.end())
                    input.symbols.push_back({tls_offset, std::string{tls_link_name},
                                             data_sections::SymbolKind::linker, "PE TLS directory", {},
                                             pe_relocations->tls_directory_structure_size, {}});
            }
        }
    }
    const auto relocation_candidates = relocation_reference_candidates(
        project_provider, region, section_size, stop, *pe_relocations);
    if (!relocation_candidates)
        return fail(relocation_candidates.error(), "resolve_pe_base_relocation_targets");
    const auto resource_candidates = resource_reference_candidates(
        project_provider, region, capture_range, section_size, *pe_relocations, stop);
    if (!resource_candidates)
        return fail(resource_candidates.error(), "resolve_pe_resource_rva_targets");
    const auto exception_candidates = exception_reference_candidates(
        project_provider, region, capture_range, *pe_relocations, stop);
    if (!exception_candidates)
        return fail(exception_candidates.error(), "resolve_pe_exception_rva_targets");
    const auto additional_candidate_count =
        relocation_candidates->size() + resource_candidates->size() + exception_candidates->size();
    if (additional_candidate_count > data_sections::maximum_reference_candidates -
                                         std::min(reference_candidates.size(),
                                                  data_sections::maximum_reference_candidates))
        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "MASM data section exceeds its combined reference capture limit"),
                    "bound_section_references");
    reference_candidates.insert(reference_candidates.end(), relocation_candidates->begin(),
                                 relocation_candidates->end());
    reference_candidates.insert(reference_candidates.end(), resource_candidates->begin(),
                                 resource_candidates->end());
    reference_candidates.insert(reference_candidates.end(), exception_candidates->begin(),
                                 exception_candidates->end());
    reference_span.attribute("recode.source.masm.section.pe_exception_rva_candidates",
                             static_cast<std::int64_t>(exception_candidates->size()));
    reference_span.attribute("recode.source.masm.section.pe_relocation_candidates",
                             static_cast<std::int64_t>(relocation_candidates->size()));
    reference_span.attribute("recode.source.masm.section.pe_resource_rva_candidates",
                             static_cast<std::int64_t>(resource_candidates->size()));
    std::ranges::sort(reference_candidates, [](const auto& left, const auto& right) {
        if (left.source_offset != right.source_offset)
            return left.source_offset < right.source_offset;
        if (left.target != right.target)
            return left.target < right.target;
        if (left.target_entity != right.target_entity)
            return left.target_entity < right.target_entity;
        if (left.location_name != right.location_name)
            return left.location_name < right.location_name;
        return left.external < right.external;
    });
    reference_candidates.erase(std::unique(reference_candidates.begin(), reference_candidates.end(),
        [](const auto& left, const auto& right) {
            return left.source_offset == right.source_offset && left.target == right.target &&
                   left.target_entity == right.target_entity && left.location_name == right.location_name &&
                   left.external == right.external && left.required_encoding == right.required_encoding &&
                   left.runtime_function_begin == right.runtime_function_begin &&
                   left.runtime_function_end == right.runtime_function_end;
        }), reference_candidates.end());
    reference_span.attribute("recode.source.masm.section.reference_count",
                             static_cast<std::int64_t>(reference_candidates.size()));
    reference_span.attribute("recode.source.masm.section.reference_row_count",
                             static_cast<std::int64_t>(reference_capture->reference_row_count));
    reference_span.attribute("recode.source.masm.section.reference_page_count",
                             static_cast<std::int64_t>(reference_capture->page_count));
    reference_span.result("captured_reference_pages");

    std::vector<core::Address> reference_targets;
    std::vector<std::string> external_symbol_ids;
    for (const auto& candidate : reference_candidates) {
        if (candidate.target && !candidate.external)
            reference_targets.push_back(*candidate.target);
        if (candidate.external && !candidate.target_entity.empty())
            external_symbol_ids.push_back(candidate.target_entity);
    }
    std::ranges::sort(reference_targets);
    reference_targets.erase(std::unique(reference_targets.begin(), reference_targets.end()), reference_targets.end());

    std::map<core::Address, core::MemoryRegion> target_memory_regions;
    constexpr std::size_t target_region_batch_size{256U};
    const auto capture_target_regions = [&](std::span<const core::Address> addresses) -> core::Result<void> {
        std::map<core::AddressSpaceId, std::vector<core::Address>> targets_by_space;
        for (const auto& address : addresses)
            if (!target_memory_regions.contains(address))
                targets_by_space[address.space].push_back(address);
        for (const auto& [space, targets] : targets_by_space) {
            static_cast<void>(space);
            for (std::size_t offset{}; offset < targets.size(); offset += target_region_batch_size) {
                const auto count = std::min(target_region_batch_size, targets.size() - offset);
                const auto batch = std::span<const core::Address>{targets}.subspan(offset, count);
                const auto regions = project_provider.memory_regions_in_range(
                    core::AddressRange{batch.front(), batch.back()}, target_region_batch_size);
                if (!regions)
                    return std::unexpected(regions.error());
                for (const auto& address : batch) {
                    const auto found = std::ranges::find_if(*regions, [&](const core::MemoryRegion& candidate) {
                        return candidate.range.contains(address);
                    });
                    if (found != regions->end())
                        target_memory_regions.emplace(address, *found);
                }
            }
        }
        return {};
    };
    if (!planning) {
        const auto initial_region_capture = capture_target_regions(reference_targets);
        if (!initial_region_capture)
            return fail(initial_region_capture.error(), "resolve_reference_target_regions");
    }

    const auto& function_lookup_targets = reference_targets;
    std::ranges::sort(external_symbol_ids);
    external_symbol_ids.erase(std::unique(external_symbol_ids.begin(), external_symbol_ids.end()),
                              external_symbol_ids.end());

    std::map<core::Address, core::contracts::FunctionPrototypeMetadata> functions_by_entry;
    std::map<core::AddressSpaceId, std::vector<core::Address>> targets_by_space;
    for (const auto& target : function_lookup_targets)
        targets_by_space[target.space].push_back(target);
    for (const auto& [space, addresses] : targets_by_space) {
        static_cast<void>(space);
        for (std::size_t offset{}; offset < addresses.size();
             offset += core::contracts::maximum_function_prototype_lookup_batch_size) {
            const auto count =
                std::min(core::contracts::maximum_function_prototype_lookup_batch_size, addresses.size() - offset);
            const auto prototypes =
                project_provider.function_prototypes_at(
                    std::span<const core::Address>{addresses}.subspan(offset, count));
            if (!prototypes)
                return fail(prototypes.error(), "resolve_function_pointer_targets");
            for (const auto& prototype : *prototypes)
                functions_by_entry.insert_or_assign(prototype.entry, prototype);
        }
    }

    // Exact function-entry lookup does not cover pointers into a function body. Resolve only the bounded
    // addresses actually referenced by this section, and accept an interior owner only when containment is
    // unambiguous and that function already has a generated linker identity.
    std::map<core::Address, std::vector<core::FunctionSnapshot>> containing_functions_by_target;
    std::vector<core::Address> interior_function_targets;
    for (const auto& target : reference_targets)
        if (!functions_by_entry.contains(target))
            interior_function_targets.push_back(target);
    constexpr std::size_t function_containment_batch_size{512U};
    for (std::size_t offset{}; offset < interior_function_targets.size();
         offset += function_containment_batch_size) {
        const auto count = std::min(function_containment_batch_size, interior_function_targets.size() - offset);
        const auto batch = std::span<const core::Address>{interior_function_targets}.subspan(offset, count);
        const auto owners = project_provider.function_candidates_containing_batch(batch);
        if (!owners)
            return fail(owners.error(), "resolve_interior_function_pointer_targets");
        for (const auto& owner : *owners) {
            if (owner.address_index >= batch.size() || owner.function.external)
                continue;
            auto& candidates = containing_functions_by_target[batch[owner.address_index]];
            if (std::ranges::none_of(candidates, [&](const auto& candidate) {
                    return candidate.key.entity == owner.function.key.entity;
                }))
                candidates.push_back(owner.function);
        }
    }

    // A data pointer can legitimately target the exclusive successor of a function body range, for example a
    // table end or runtime boundary marker. Query the preceding byte through the same bounded containment index,
    // then accept the owner only when the shared MASM policy confirms an exact body-end boundary.
    std::map<core::Address, core::Address> function_end_target_by_predecessor;
    std::set<core::Address> ordinary_end_targets;
    for (const auto& target : reference_targets) {
        if (target.offset == 0U || functions_by_entry.contains(target) ||
            containing_functions_by_target.contains(target))
            continue;
        auto predecessor = target;
        --predecessor.offset;
        function_end_target_by_predecessor.emplace(predecessor, target);
        ordinary_end_targets.emplace(target);
    }
    // EndAddress can coincide with the next function's entry. Keep its owner separate from
    // ordinary address lookup and use the preceding byte plus BeginAddress to identify it.
    std::map<core::Address, std::vector<std::pair<std::uint64_t, core::Address>>> runtime_boundary_fields;
    std::map<std::uint64_t, std::vector<core::FunctionSnapshot>> runtime_boundary_owners;
    std::set<core::Address> function_end_boundary_targets;
    // Resolve both fields through the same interval owner lookup, including when the
    // companion field is outside the current section chunk.
    for (const auto& candidate : *exception_candidates) {
        if (!candidate.is_runtime_function_boundary() || !candidate.target)
            continue;
        const auto begin = candidate.runtime_function_begin.value_or(*candidate.target);
        const auto end = candidate.runtime_function_end.value_or(*candidate.target);
        if (begin.space != end.space || begin.offset >= end.offset)
            continue;
        runtime_boundary_fields[end].emplace_back(candidate.source_offset, begin);
        auto predecessor = end;
        --predecessor.offset;
        function_end_target_by_predecessor.try_emplace(predecessor, end);
    }
    std::vector<core::Address> function_end_predecessors;
    function_end_predecessors.reserve(function_end_target_by_predecessor.size());
    for (const auto& [predecessor, target] : function_end_target_by_predecessor) {
        static_cast<void>(target);
        function_end_predecessors.push_back(predecessor);
    }
    std::size_t function_end_boundary_owner_count{};
    for (std::size_t offset{}; offset < function_end_predecessors.size(); offset += function_containment_batch_size) {
        const auto count = std::min(function_containment_batch_size, function_end_predecessors.size() - offset);
        const auto batch = std::span<const core::Address>{function_end_predecessors}.subspan(offset, count);
        const auto owners = project_provider.function_candidates_containing_batch(batch);
        if (!owners)
            return fail(owners.error(), "resolve_function_end_boundary_targets");
        for (const auto& owner : *owners) {
            if (owner.address_index >= batch.size() || owner.function.external)
                continue;
            const auto target = function_end_target_by_predecessor.find(batch[owner.address_index]);
            if (target == function_end_target_by_predecessor.end())
                continue;
            if (const auto fields = runtime_boundary_fields.find(target->second); fields != runtime_boundary_fields.end())
                for (const auto& [source_offset, begin] : fields->second) {
                    if (!masm::owns_runtime_function_interval(owner.function, begin, target->second))
                        continue;
                    auto& candidates = runtime_boundary_owners[source_offset];
                    if (std::ranges::none_of(candidates, [&](const auto& candidate) {
                            return candidate.key.entity == owner.function.key.entity;
                        }))
                        candidates.push_back(owner.function);
                }
            // Ordinary pointers retain exact-entry precedence; only an EndAddress field may
            // refer to the preceding range when that address is also a function entry.
            if (!ordinary_end_targets.contains(target->second) ||
                !masm::is_function_body_end_boundary(owner.function, target->second))
                continue;
            auto& candidates = containing_functions_by_target[target->second];
            if (std::ranges::none_of(candidates, [&](const auto& candidate) {
                    return candidate.key.entity == owner.function.key.entity;
                })) {
                candidates.push_back(owner.function);
                ++function_end_boundary_owner_count;
            }
            if (candidates.size() == 1U)
                function_end_boundary_targets.emplace(target->second);
            else
                function_end_boundary_targets.erase(target->second);
        }
    }

    struct CapturedSectionCodeTarget final {
        core::Address address;
        std::string entity_id;
        std::string link_name;
        std::string display_name;
        std::string executable_region_id;
        masm::AddressTakenCodeTargetCapture capture;
        std::vector<core::Reference> references;
    };
    std::set<core::Address> address_taken_code_candidates;
    std::set<core::Address> runtime_function_entry_targets;
    std::set<core::Address> runtime_function_end_targets;
    for (const auto& candidate : *exception_candidates)
        if (candidate.target) {
            if (candidate.is_runtime_function_begin())
                runtime_function_entry_targets.emplace(*candidate.target);
            if (candidate.is_runtime_function_end())
                runtime_function_end_targets.emplace(*candidate.target);
        }
    std::size_t rejected_code_target_owner_count{};
    std::set<core::Address> recovered_runtime_function_end_targets;
    std::array<std::size_t, 5U> runtime_function_entry_owner_counts{};
    std::size_t runtime_function_entry_encoding_match_count{};
    std::size_t runtime_function_entry_executable_count{};
    std::vector<std::uint8_t> field_byte_window;
    std::uint64_t field_window_start{std::numeric_limits<std::uint64_t>::max()};
    const auto reference_field_matches_target = [&](const masm::DataSectionReferenceCandidate& candidate) {
        if (!candidate.target || candidate.external || candidate.source_offset >= section_size_u64 ||
            section_size_u64 - candidate.source_offset < sizeof(std::uint32_t))
            return false;
        const auto available = static_cast<std::size_t>(std::min<std::uint64_t>(
            field_byte_window.capacity() == 0U ? 64U * 1024U : field_byte_window.capacity(),
            section_size_u64 - candidate.source_offset));
        if (field_window_start == std::numeric_limits<std::uint64_t>::max() ||
            candidate.source_offset < field_window_start ||
            candidate.source_offset - field_window_start > field_byte_window.size() ||
            available > field_byte_window.size() -
                            static_cast<std::size_t>(candidate.source_offset - field_window_start)) {
            field_window_start = candidate.source_offset;
            field_byte_window.resize(available);
            const core::Address read_address{region.range.start.space,
                                             region.range.start.offset + field_window_start};
            const auto bytes = project_provider.read_project_memory(read_address, field_byte_window.size());
            if (!bytes || bytes->size() != field_byte_window.size())
                return false;
            const auto values = bytes->values();
            std::ranges::copy(values, field_byte_window.begin());
        }
        const auto local_offset = static_cast<std::size_t>(candidate.source_offset - field_window_start);
        return data_sections::match_reference_field_encoding(
                   std::span<const std::uint8_t>{field_byte_window}.subspan(local_offset), candidate.target->offset,
                   context_.query_state.preferred_image_base, input.pointer_size)
            .has_value();
    };
    for (const auto& candidate : reference_candidates) {
        if (!candidate.target || candidate.external)
            continue;
        const bool runtime_function_entry = runtime_function_entry_targets.contains(*candidate.target);
        const auto containing = containing_functions_by_target.find(*candidate.target);
        const auto owner = masm::classify_address_taken_code_target_owner(
            functions_by_entry.contains(*candidate.target),
            containing == containing_functions_by_target.end() ? 0U : containing->second.size(),
            function_end_boundary_targets.contains(*candidate.target),
            runtime_function_end_targets.contains(*candidate.target), runtime_function_entry);
        if (runtime_function_entry) {
            ++runtime_function_entry_owner_counts[std::to_underlying(owner)];
            if (reference_field_matches_target(candidate))
                ++runtime_function_entry_encoding_match_count;
            const auto target_region = target_memory_regions.find(*candidate.target);
            if (target_region != target_memory_regions.end() && target_region->second.initialized &&
                target_region->second.permissions.executable)
                ++runtime_function_entry_executable_count;
        }
        if (!masm::should_capture_address_taken_code_target(owner, runtime_function_entry)) {
            ++rejected_code_target_owner_count;
            continue;
        }
        if (!reference_field_matches_target(candidate))
            continue;
        const auto target_region = target_memory_regions.find(*candidate.target);
        if (target_region != target_memory_regions.end() && target_region->second.initialized &&
            target_region->second.permissions.executable) {
            address_taken_code_candidates.emplace(*candidate.target);
            if (runtime_function_entry && owner == masm::AddressTakenCodeTargetOwner::exclusive_function_end)
                recovered_runtime_function_end_targets.emplace(*candidate.target);
        }
    }
    telemetry::Span code_target_span{"source.masm_data_section.address_taken_code_targets",
                                     telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
    code_target_span.attribute("recode.source.masm.section.candidate_count",
                               static_cast<std::int64_t>(address_taken_code_candidates.size()));
    code_target_span.attribute("recode.source.masm.section.function_end_boundary_owner_count",
                               static_cast<std::int64_t>(function_end_boundary_owner_count));
    code_target_span.attribute("recode.source.masm.section.runtime_function_entry_target_count",
                               static_cast<std::int64_t>(runtime_function_entry_targets.size()));
    code_target_span.attribute("recode.source.masm.section.runtime_entry_owner.none",
                               static_cast<std::int64_t>(runtime_function_entry_owner_counts[0U]));
    code_target_span.attribute("recode.source.masm.section.runtime_entry_owner.exact_function_entry",
                               static_cast<std::int64_t>(runtime_function_entry_owner_counts[1U]));
    code_target_span.attribute("recode.source.masm.section.runtime_entry_owner.function_body",
                               static_cast<std::int64_t>(runtime_function_entry_owner_counts[2U]));
    code_target_span.attribute("recode.source.masm.section.runtime_entry_owner.exclusive_function_end",
                               static_cast<std::int64_t>(runtime_function_entry_owner_counts[3U]));
    code_target_span.attribute("recode.source.masm.section.runtime_entry_owner.ambiguous",
                               static_cast<std::int64_t>(runtime_function_entry_owner_counts[4U]));
    code_target_span.attribute("recode.source.masm.section.runtime_entry_encoding_match_count",
                               static_cast<std::int64_t>(runtime_function_entry_encoding_match_count));
    code_target_span.attribute("recode.source.masm.section.runtime_entry_executable_count",
                               static_cast<std::int64_t>(runtime_function_entry_executable_count));
    code_target_span.attribute("recode.source.masm.section.rejected_code_target_owner_count",
                               static_cast<std::int64_t>(rejected_code_target_owner_count));
    code_target_span.attribute("recode.source.masm.section.recovered_runtime_function_end_target_count",
                               static_cast<std::int64_t>(recovered_runtime_function_end_targets.size()));
    std::string recovered_runtime_function_end_target_sample;
    for (const auto& target : recovered_runtime_function_end_targets) {
        if (std::ranges::count(recovered_runtime_function_end_target_sample, ',') >= 11)
            break;
        if (!recovered_runtime_function_end_target_sample.empty())
            recovered_runtime_function_end_target_sample.push_back(',');
        recovered_runtime_function_end_target_sample +=
            target.space.name() + ":" + std::format("{:x}", target.offset);
    }
    if (!recovered_runtime_function_end_target_sample.empty())
        code_target_span.attribute("recode.source.masm.section.recovered_runtime_function_end_target_sample",
                                   std::move(recovered_runtime_function_end_target_sample));
    std::vector<core::Address> pending_code_targets{address_taken_code_candidates.begin(),
                                                    address_taken_code_candidates.end()};
    code_target_span.attribute("recode.source.masm.section.pending_target_count",
                               static_cast<std::int64_t>(pending_code_targets.size()));
    std::set<core::Address> scheduled_code_targets{address_taken_code_candidates};
    std::vector<CapturedSectionCodeTarget> captured_code_targets;
    captured_code_targets.reserve(address_taken_code_candidates.size());
    const masm::MaterializationService materialization_service;
    std::size_t missing_listing_start_count{};
    std::size_t decoded_code_target_count{};
    std::size_t rejected_decoded_code_target_count{};
    std::size_t rejected_code_target_capture_count{};
    std::size_t transitive_code_target_count{};
    std::string rejected_code_target_sample;
    std::string captured_code_target_sample;
    std::string transitive_code_target_sample;
    std::set<core::Address> captured_code_instruction_addresses;
    if (pending_code_targets.size() > masm::capture_limits.functions)
        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "Address-taken MASM code target closure exceeds the per-file function budget"),
                    "bound_address_taken_code_target_closure");
    for (std::size_t code_target_index{}; code_target_index < pending_code_targets.size(); ++code_target_index) {
        const auto address = pending_code_targets[code_target_index];
        if (address.offset > std::numeric_limits<std::uint64_t>::max() - 1U)
            continue;
        const auto target_region = target_memory_regions.find(address);
        if (target_region == target_memory_regions.end() || !target_region->second.initialized ||
            !target_region->second.permissions.executable || address.offset > target_region->second.range.end.offset)
            continue;
        auto listing = detail::capture_address_taken_code_target_listing(
            project_provider, address, target_region->second, stop, {}, context_.query_state.preferred_image_base);
        if (!listing)
            return fail(listing.error(), "capture_address_taken_code_target_listing");
        if (listing->missing_listing_start)
            ++missing_listing_start_count;
        if (listing->decoded)
            ++decoded_code_target_count;
        if (listing->rejected_decode)
            ++rejected_decoded_code_target_count;
        const auto code_entity_id = "masm.data_section_code_target." + region.id.value() + ".part." +
                                    std::to_string(part_index) + "." + address.space.name() + "." +
                                    std::format("{:x}", address.offset);
        const auto code_link_name = masm::local_function_link_name(
            address, data_sections::safe_section_file_stem(artifact_name) + "_part_" +
                         std::to_string(part_index) + "_data_reference");
        auto captured = materialization_service.capture_address_taken_code_target(
            listing->records, address, code_entity_id, code_link_name);
        if (!captured) {
            ++rejected_code_target_capture_count;
            if (rejected_code_target_sample.empty() ||
                std::ranges::count(rejected_code_target_sample, ',') + 1U < 4U) {
                if (!rejected_code_target_sample.empty())
                    rejected_code_target_sample.push_back(',');
                rejected_code_target_sample += address.space.name() + ":" +
                    std::format("{:x}", address.offset) + ":rows=" + std::to_string(listing->records.size()) +
                    ":missing=" + (listing->missing_listing_start ? "1" : "0") +
                    ":decoded=" + (listing->decoded ? "1" : "0");
                if (listing->decode_failure_address)
                    rejected_code_target_sample += ":failure=" + listing->decode_failure_address->space.name() + ":" +
                        std::format("{:x}", listing->decode_failure_address->offset);
                if (!listing->decode_failure_reason.empty())
                    rejected_code_target_sample += ":reason=" + listing->decode_failure_reason;
                std::size_t flow_sample_count{};
                for (const auto& row : listing->records) {
                    if (flow_sample_count++ >= 6U)
                        break;
                    const auto& instruction = row.instruction;
                    rejected_code_target_sample += std::format(
                        ":{:x}/{}/{}/{}/{}", instruction.key.address.offset, instruction.mnemonic,
                        std::to_underlying(instruction.flow.kind), instruction.flow.has_fallthrough ? 1U : 0U,
                        instruction.flow.target ? std::format("{:x}", instruction.flow.target->offset) : "-");
                }
            }
            continue;
        }
        const auto& last_instruction = captured->function.instructions.back();
        if (last_instruction.bytes.empty() ||
            last_instruction.address.offset > std::numeric_limits<std::uint64_t>::max() -
                                                  (last_instruction.bytes.size() - 1U))
            continue;
        const core::AddressRange code_range{
            address, core::Address{address.space,
                                   last_instruction.address.offset + last_instruction.bytes.size() - 1U}};
        std::vector<core::Reference> code_references;
        const auto code_reference_capture = project_provider.capture_masm_references_in_range(
            code_range, stop, [&](const core::Reference& reference) -> core::Result<void> {
                if (reference.source_reference ||
                    source_materialization::is_stack_or_register_masm_reference(reference))
                    return {};
                code_references.push_back(reference);
                return {};
            }, 256U);
        if (!code_reference_capture)
            return fail(code_reference_capture.error(), "capture_address_taken_code_target_references");
        for (const auto& reference : listing->decoded_operand_references)
            if (std::ranges::none_of(code_references, [&](const core::Reference& existing) {
                    return existing.source == reference.source && existing.target == reference.target;
                }))
                code_references.push_back(reference);
        for (const auto& control_reference : captured->control_references)
            if (std::ranges::none_of(code_references, [&](const core::Reference& existing) {
                    return existing.source == control_reference.source &&
                           existing.target == control_reference.target && existing.kind == control_reference.kind;
                }))
                code_references.push_back(control_reference);
        for (const auto& reference : code_references) {
            if (reference.target && !reference.external)
                reference_targets.push_back(*reference.target);
            if (reference.target_entity &&
                (reference.external || reference.location_kind == core::ReferenceLocationKind::external))
                external_symbol_ids.push_back(reference.target_entity->value());
        }
        captured_code_targets.push_back({address, code_entity_id, code_link_name,
                                         captured->function.display_name, target_region->second.id.value(),
                                         std::move(*captured), std::move(code_references)});
        if (captured_code_target_sample.empty() ||
            std::ranges::count(captured_code_target_sample, ',') + 1U < 12U) {
            if (!captured_code_target_sample.empty())
                captured_code_target_sample.push_back(',');
            captured_code_target_sample += address.space.name() + ":" + std::format("{:x}", address.offset);
        }
        const auto& captured_target = captured_code_targets.back();
        for (const auto& instruction : captured_target.capture.function.instructions)
            captured_code_instruction_addresses.emplace(instruction.address);

        // A captured body can itself reference executable addresses, including address-taken blocks that are not
        // function entries. Follow unresolved references through the same bounded region and body validation.
        std::vector<core::Address> discovered_targets =
            materialization_service.address_taken_code_target_reference_targets(
                captured_target.capture, captured_target.references);
        std::erase_if(discovered_targets, [&](const core::Address& target) {
            return functions_by_entry.contains(target) || containing_functions_by_target.contains(target) ||
                   captured_code_instruction_addresses.contains(target) || scheduled_code_targets.contains(target);
        });
        std::ranges::sort(discovered_targets);
        discovered_targets.erase(std::unique(discovered_targets.begin(), discovered_targets.end()),
                                 discovered_targets.end());
        for (const auto& target : discovered_targets) {
            if (transitive_code_target_sample.empty() ||
                std::ranges::count(transitive_code_target_sample, ',') + 1U < 12U) {
                if (!transitive_code_target_sample.empty())
                    transitive_code_target_sample.push_back(',');
                transitive_code_target_sample += target.space.name() + ":" + std::format("{:x}", target.offset);
            }
        }
        if (!discovered_targets.empty()) {
            if (discovered_targets.size() > masm::capture_limits.functions - pending_code_targets.size())
                return fail(core::Error::make(
                                core::DiagnosticCode::resource_unavailable,
                                "Address-taken MASM code target closure exceeds the per-file function budget"),
                            "bound_address_taken_code_target_closure");
            const auto region_capture = capture_target_regions(discovered_targets);
            if (!region_capture)
                return fail(region_capture.error(), "resolve_transitive_code_target_regions");
            for (const auto& target : discovered_targets) {
                const auto resolved_region = target_memory_regions.find(target);
                if (resolved_region == target_memory_regions.end() || !resolved_region->second.initialized ||
                    !resolved_region->second.permissions.executable)
                    continue;
                scheduled_code_targets.emplace(target);
                pending_code_targets.push_back(target);
                reference_targets.push_back(target);
                ++transitive_code_target_count;
            }
        }
    }
    code_target_span.attribute("recode.source.masm.section.captured_target_count",
                               static_cast<std::int64_t>(captured_code_targets.size()));
    code_target_span.attribute("recode.source.masm.section.transitive_target_count",
                               static_cast<std::int64_t>(transitive_code_target_count));
    code_target_span.attribute("recode.source.masm.section.rejected_capture_count",
                               static_cast<std::int64_t>(rejected_code_target_capture_count));
    code_target_span.attribute("recode.source.masm.section.missing_listing_start_count",
                               static_cast<std::int64_t>(missing_listing_start_count));
    code_target_span.attribute("recode.source.masm.section.decoded_code_target_count",
                               static_cast<std::int64_t>(decoded_code_target_count));
    code_target_span.attribute("recode.source.masm.section.rejected_decoded_code_target_count",
                               static_cast<std::int64_t>(rejected_decoded_code_target_count));
    code_target_span.attribute("recode.source.masm.section.rejected_target_sample",
                               std::move(rejected_code_target_sample));
    code_target_span.attribute("recode.source.masm.section.captured_target_sample",
                               std::move(captured_code_target_sample));
    code_target_span.attribute("recode.source.masm.section.transitive_target_sample",
                               std::move(transitive_code_target_sample));
    code_target_span.result("address_taken_targets_captured");

    std::ranges::sort(reference_targets);
    reference_targets.erase(std::unique(reference_targets.begin(), reference_targets.end()), reference_targets.end());
    std::ranges::sort(external_symbol_ids);
    external_symbol_ids.erase(std::unique(external_symbol_ids.begin(), external_symbol_ids.end()),
                              external_symbol_ids.end());
    if (!planning) {
        const auto expanded_region_capture = capture_target_regions(reference_targets);
        if (!expanded_region_capture)
            return fail(expanded_region_capture.error(), "resolve_code_target_reference_regions");
    }
    std::vector<core::Address> additional_function_targets;
    for (const auto& target : reference_targets)
        if (!functions_by_entry.contains(target))
            additional_function_targets.push_back(target);
    for (std::size_t offset{}; offset < additional_function_targets.size();
         offset += core::contracts::maximum_function_prototype_lookup_batch_size) {
        const auto count = std::min(core::contracts::maximum_function_prototype_lookup_batch_size,
                                    additional_function_targets.size() - offset);
        const auto prototypes = project_provider.function_prototypes_at(
            std::span<const core::Address>{additional_function_targets}.subspan(offset, count));
        if (!prototypes)
            return fail(prototypes.error(), "resolve_code_target_function_prototypes");
        for (const auto& prototype : *prototypes)
            functions_by_entry.insert_or_assign(prototype.entry, prototype);
    }
    interior_function_targets.clear();
    for (const auto& target : additional_function_targets)
        if (!functions_by_entry.contains(target) && !containing_functions_by_target.contains(target))
            interior_function_targets.push_back(target);
    for (std::size_t offset{}; offset < interior_function_targets.size();
         offset += function_containment_batch_size) {
        const auto count = std::min(function_containment_batch_size, interior_function_targets.size() - offset);
        const auto batch = std::span<const core::Address>{interior_function_targets}.subspan(offset, count);
        const auto owners = project_provider.function_candidates_containing_batch(batch);
        if (!owners)
            return fail(owners.error(), "resolve_code_target_interior_functions");
        for (const auto& owner : *owners) {
            if (owner.address_index >= batch.size() || owner.function.external)
                continue;
            auto& candidates = containing_functions_by_target[batch[owner.address_index]];
            if (std::ranges::none_of(candidates, [&](const auto& candidate) {
                    return candidate.key.entity == owner.function.key.entity;
                }))
                candidates.push_back(owner.function);
        }
    }
    std::vector<core::Address> global_targets;
    global_targets.reserve(reference_targets.size());
    for (const auto& target : reference_targets)
        if (!functions_by_entry.contains(target))
            global_targets.push_back(target);
    std::vector<std::string> global_identity_ids = section_global_ids;
    std::vector<std::string> nearest_global_ids;

    // Targets at or after a generated global already present in this section can be resolved from the section-local
    // address set. Probe SQLite only for targets outside that covered interval (or before its first generated global).
    // This keeps large pointer tables from issuing one indexed nearest-owner lookup for every local cell.
    std::unordered_set<std::string> section_global_definitions;
    constexpr std::size_t generated_member_owner_batch_size{
        core::contracts::maximum_generated_source_member_owner_batch_size};
    for (std::size_t offset{}; offset < section_global_ids.size(); offset += generated_member_owner_batch_size) {
        const auto count = std::min(generated_member_owner_batch_size, section_global_ids.size() - offset);
        std::vector<core::GeneratedSourceFileMember> members;
        members.reserve(count);
        for (const auto& id : std::span<const std::string>{section_global_ids}.subspan(offset, count))
            members.push_back(
                {core::GeneratedSourceEntityKind::global, id, core::GeneratedSourceEntityRole::definition});
        const auto owners = project_provider.generated_source_member_owners(members);
        if (!owners)
            return fail(owners.error(), "resolve_section_global_definitions");
        for (const auto& owner : *owners)
            section_global_definitions.emplace(owner.member.entity_id);
    }
    std::vector<core::Address> locally_owned_global_addresses;
    locally_owned_global_addresses.reserve(section_symbol_addresses.size());
    for (std::size_t index{}; index < section_symbol_addresses.size(); ++index)
        if (section_global_definitions.contains(section_global_ids[index]))
            locally_owned_global_addresses.push_back(section_symbol_addresses[index]);
    std::ranges::sort(locally_owned_global_addresses);
    locally_owned_global_addresses.erase(
        std::unique(locally_owned_global_addresses.begin(), locally_owned_global_addresses.end()),
        locally_owned_global_addresses.end());

    std::vector<core::Address> unresolved_global_targets;
    unresolved_global_targets.reserve(global_targets.size());
    for (const auto& target : global_targets) {
        if (target.space != region.range.start.space || locally_owned_global_addresses.empty() ||
            target.offset < locally_owned_global_addresses.front().offset || target.offset > capture_range.end.offset)
            unresolved_global_targets.push_back(target);
    }
    constexpr std::size_t maximum_nearest_global_request{16'384U};
    for (std::size_t offset{}; offset < unresolved_global_targets.size(); offset += maximum_nearest_global_request) {
        const auto count = std::min(maximum_nearest_global_request, unresolved_global_targets.size() - offset);
        const auto owners = project_provider.nearest_generated_global_symbols_at_or_before(
            std::span<const core::Address>{unresolved_global_targets}.subspan(offset, count));
        if (!owners)
            return fail(owners.error(), "resolve_global_pointer_targets");
        for (const auto& owner : *owners)
            nearest_global_ids.push_back(owner.id.value());
    }
    global_identity_ids.insert(global_identity_ids.end(), nearest_global_ids.begin(), nearest_global_ids.end());
    std::ranges::sort(global_identity_ids);
    global_identity_ids.erase(std::unique(global_identity_ids.begin(), global_identity_ids.end()),
                              global_identity_ids.end());

    std::map<std::string, GeneratedGlobalSymbol, std::less<>> globals_by_id;
    for (std::size_t offset{}; offset < global_identity_ids.size();
         offset += core::contracts::maximum_project_model_symbol_descriptor_lookup_count) {
        const auto count = std::min(core::contracts::maximum_project_model_symbol_descriptor_lookup_count,
                                    global_identity_ids.size() - offset);
        auto globals = project_global_symbols_by_identity(
            query, std::span<const std::string>{global_identity_ids}.subspan(offset, count));
        apply_global_symbol_overlays(globals);
        globals_by_id.insert(std::make_move_iterator(globals.begin()), std::make_move_iterator(globals.end()));
    }
    /// Bounded handoff from generation metadata to relocation rendering.
    std::map<core::Address, masm::DataSectionFunctionTarget> function_links;
    // This snapshot resolves current namespace renames for diagnostics only; generated source files are not loaded.
    const auto source_text_context = generated_source_text_context(query, {}, false, false);
    std::vector<std::string> type_ids;
    std::unordered_set<std::string> visited_type_ids;
    const auto add_type_id = [&](std::string_view id) {
        if (!id.empty() && visited_type_ids.emplace(id).second)
            type_ids.emplace_back(id);
    };
    for (const auto& [id, global] : globals_by_id) {
        static_cast<void>(id);
        add_type_id(global.type_id);
    }
    for (const auto& root : input.data_objects)
        add_type_id(root.data_type_id);
    for (const auto& [entry, prototype] : functions_by_entry) {
        static_cast<void>(entry);
        if (!prototype.external && prototype.signature) {
            add_type_id(prototype.signature->return_type.value());
            for (const auto& parameter : prototype.signature->parameters)
                add_type_id(parameter.type.value());
        }
    }
    for (const auto& [target, owners] : containing_functions_by_target) {
        static_cast<void>(target);
        if (owners.size() == 1U && owners.front().signature) {
            add_type_id(owners.front().signature->return_type.value());
            for (const auto& parameter : owners.front().signature->parameters)
                add_type_id(parameter.type.value());
        }
    }
    for (const auto& [source_offset, owners] : runtime_boundary_owners) {
        static_cast<void>(source_offset);
        if (owners.size() == 1U && owners.front().signature) {
            add_type_id(owners.front().signature->return_type.value());
            for (const auto& parameter : owners.front().signature->parameters)
                add_type_id(parameter.type.value());
        }
    }
    std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> type_cache;
    recode::services::source_materialization::TypeDependencyClosureOptions type_closure_options;
    type_closure_options.maximum_type_count = maximum_masm_data_section_type_descriptors;
    type_closure_options.expand_all_aggregate_fields = true;
    type_closure_options.stop_token = stop;
    type_closure_options.limit_error_code = core::DiagnosticCode::resource_unavailable;
    const auto type_closure = TypeDependencyClosure::resolve(
        visited_type_ids, std::move(type_ids), type_cache,
        [&project_provider](std::span<const std::string> ids) {
            return project_provider.data_types_by_identity_checked(ids);
        },
        {}, {}, type_closure_options);
    if (!type_closure)
        return fail(type_closure.error(), type_closure.error().code == core::DiagnosticCode::cancelled
                                             ? "capture_cancelled"
                                             : "capture_mangler_types");
    span.attribute("recode.source.masm.section.type_lookup_batches",
                   static_cast<std::int64_t>(type_closure->batch_count));
    std::vector<core::DataTypeDescriptor> types;
    types.reserve(type_cache.size());
    for (auto& [id, descriptor] : type_cache) {
        static_cast<void>(id);
        if (descriptor)
            types.push_back(std::move(*descriptor));
    }
    std::ranges::sort(types, {}, &core::DataTypeDescriptor::id);
    types.erase(std::unique(types.begin(), types.end(),
                            [](const auto& left, const auto& right) { return left.id == right.id; }),
                types.end());

    const auto resolve_function_linkage = [&](std::string_view id, std::string_view name,
                                              std::string_view name_space,
                                              const core::FunctionSignature* signature)
        -> core::Result<core::SourceMaterializationFunctionLinkage> {
        auto effective_name = std::string{name};
        if (const auto rename = context_.source_state.function_renames.find(std::string{id});
            rename != context_.source_state.function_renames.end())
            effective_name = rename->second.second;
        const auto qualified_name = source::TypeRendering::source_qualified_function_name(
            effective_name, name_space, source_text_context.source_namespace_name);
        return context_.materialization_service->resolve_function_linkage(
            core::SourceMaterializationFunctionLinkageRequest{std::string{id}, qualified_name, false, signature}, types);
    };
    std::map<std::string, core::SourceMaterializationFunctionLinkage, std::less<>> function_linkages;
    for (const auto& [entry, prototype] : functions_by_entry) {
        if (prototype.external)
            continue;
        const auto linkage = resolve_function_linkage(prototype.identity.value(), prototype.name,
                                                      prototype.namespace_name,
                                                      prototype.signature ? std::addressof(*prototype.signature) : nullptr);
        if (!linkage || linkage->link_name.empty())
            return fail(linkage ? core::Error::make(core::DiagnosticCode::unsupported,
                                                    "Structured function linkage is empty for " +
                                                        prototype.identity.value())
                                : linkage.error(),
                        "resolve_structured_function_linkage");
        function_linkages.emplace(prototype.identity.value(), *linkage);
        function_links.emplace(entry, masm::DataSectionFunctionTarget{
            entry, false, prototype.namespace_name, linkage->link_name, linkage->qualified_name, 0U,
            prototype.identity.value()});
    }
    std::map<std::string, core::SourceMaterializationFunctionLinkage, std::less<>> interior_function_linkages;
    std::vector<const core::FunctionSnapshot*> interior_linkage_owners;
    for (const auto& [target, owners] : containing_functions_by_target) {
        static_cast<void>(target);
        if (owners.size() != 1U)
            continue;
        interior_linkage_owners.push_back(std::addressof(owners.front()));
    }
    for (const auto& [source_offset, owners] : runtime_boundary_owners) {
        static_cast<void>(source_offset);
        if (owners.size() == 1U)
            interior_linkage_owners.push_back(std::addressof(owners.front()));
    }
    std::ranges::sort(interior_linkage_owners, [](const auto* left, const auto* right) {
        return left->key.entity.value() < right->key.entity.value();
    });
    interior_linkage_owners.erase(
        std::unique(interior_linkage_owners.begin(), interior_linkage_owners.end(),
                    [](const auto* left, const auto* right) {
                        return left->key.entity == right->key.entity;
                    }),
        interior_linkage_owners.end());
    for (const auto* owner : interior_linkage_owners) {
        const auto id = owner->key.entity.value();
        auto linkage = function_linkages.find(id);
        if (linkage == function_linkages.end()) {
            const auto resolved = resolve_function_linkage(id, owner->name, owner->namespace_name,
                                                           owner->signature ? std::addressof(*owner->signature)
                                                                            : nullptr);
            if (!resolved || resolved->link_name.empty())
                return fail(resolved ? core::Error::make(core::DiagnosticCode::unsupported,
                                                         "Structured interior-function linkage is empty for " + id)
                                     : resolved.error(),
                            "resolve_structured_interior_function_linkage");
            linkage = function_linkages.emplace(id, *resolved).first;
        }
        interior_function_linkages.emplace(id, linkage->second);
    }
    std::map<std::string, core::SourceMaterializationGlobalLinkage, std::less<>> global_linkages;
    for (const auto& [id, global] : globals_by_id) {
        const auto qualified_name = source::TypeRendering::source_global_qualified_name(
            global.name, global.namespace_name, global.id, source_text_context.source_namespace_name);
        const auto linkage = context_.materialization_service->resolve_global_linkage(
            core::SourceMaterializationGlobalLinkageRequest{
                id, qualified_name, global.type_id, {}, {}, false, 0U, global.size}, types);
        if (!linkage && linkage.error().code == core::DiagnosticCode::unsupported)
            continue; // Raw section bytes and section-relative relocations preserve opaque local data exactly.
        if (!linkage || linkage->link_name.empty())
            return fail(linkage ? core::Error::make(core::DiagnosticCode::unsupported,
                                                    "Structured global linkage is empty for " + id)
                                : linkage.error(),
                        "resolve_structured_global_linkage");
        global_linkages.emplace(id, *linkage);
    }

    std::vector<masm::DataSectionFunctionTarget> function_targets;
    function_targets.reserve(functions_by_entry.size() + containing_functions_by_target.size() +
                             captured_code_targets.size());
    for (const auto& [entry, prototype] : functions_by_entry) {
        if (const auto linked = function_links.find(entry); linked != function_links.end()) {
            function_targets.push_back(linked->second);
            continue;
        }
        const auto qualified_name = prototype.external
            ? source::TypeRendering::source_qualified_function_name(prototype.name, prototype.namespace_name)
            : source::TypeRendering::source_qualified_function_name(
                  prototype.name, prototype.namespace_name, source_text_context.source_namespace_name);
        function_targets.push_back({entry, prototype.external, prototype.namespace_name, {}, qualified_name, 0U,
                                    prototype.identity.value()});
    }
    for (const auto& [target, owners] : containing_functions_by_target) {
        if (owners.size() != 1U)
            continue;
        const auto& owner = owners.front();
        const auto linkage = interior_function_linkages.find(owner.key.entity.value());
        if (linkage == interior_function_linkages.end() || target.space != owner.key.entry.space)
            continue;
        // An exclusive code end is an independent linker symbol. Using the old entry-relative
        // length here would corrupt runtime-function ranges when MASM relaxes a branch.
        if (const auto boundary = masm::resolve_function_body_end_reference(
                owner, target, linkage->second.link_name)) {
            function_targets.push_back({target, false, owner.namespace_name, boundary->link_name,
                                        boundary->display_name, 0U, owner.key.entity.value()});
        } else if (target.offset >= owner.key.entry.offset) {
            function_targets.push_back({target, false, owner.namespace_name, linkage->second.link_name,
                                        linkage->second.qualified_name, target.offset - owner.key.entry.offset,
                                        owner.key.entity.value()});
        }
    }
    for (const auto& code_target : captured_code_targets)
        function_targets.push_back({code_target.address, false, {}, code_target.link_name,
                                    code_target.display_name, 0U, {}});
    std::ranges::sort(function_targets, {}, &masm::DataSectionFunctionTarget::entry);
    std::map<std::uint64_t, masm::DataSectionFunctionTarget> runtime_boundary_targets;
    for (const auto& candidate : *exception_candidates) {
        if (!candidate.is_runtime_function_boundary() || !candidate.target)
            continue;
        const auto owners = runtime_boundary_owners.find(candidate.source_offset);
        if (owners == runtime_boundary_owners.end() || owners->second.size() != 1U)
            continue;
        const auto& owner = owners->second.front();
        const auto linkage = interior_function_linkages.find(owner.key.entity.value());
        if (linkage == interior_function_linkages.end())
            continue;
        const auto boundary = masm::resolve_runtime_function_boundary(owner,
            candidate.runtime_function_begin.value_or(*candidate.target),
            candidate.runtime_function_end.value_or(*candidate.target),
            candidate.runtime_function_begin.has_value(), linkage->second.link_name);
        if (boundary)
            runtime_boundary_targets.emplace(candidate.source_offset, masm::DataSectionFunctionTarget{
                *candidate.target, false, owner.namespace_name, boundary->link_name,
                boundary->display_name, 0U, owner.key.entity.value()});
    }

    const auto object_summary = data_sections::classify_data_object_strings(input.data_objects, types);
    span.attribute("recode.source.masm.section.string_objects",
                   static_cast<std::int64_t>(object_summary.string_count));
    span.attribute("recode.source.masm.section.unicode_string_objects",
                   static_cast<std::int64_t>(object_summary.unicode_string_count));
    input.data_types = types;

    std::vector<masm::DataGlobalOwnerCandidate> global_owner_candidates;
    global_owner_candidates.reserve(globals_by_id.size());
    for (const auto& [id, global] : globals_by_id) {
        const auto linkage = global_linkages.find(id);
        if (linkage == global_linkages.end())
            continue;
        if (!masm::valid_msvc_link_name(linkage->second.link_name))
            continue;
        global_owner_candidates.push_back(
            {id, linkage->second.link_name, linkage->second.qualified_name,
             core::Address{core::AddressSpaceId{global.space}, global.address}, global.size});
        const core::Address global_address{core::AddressSpaceId{global.space}, global.address};
        const bool belongs_to_current_section = global_address.space == region.range.start.space &&
                                                global_address.offset >= region.range.start.offset &&
                                                global_address.offset <= region.range.end.offset;
        if (belongs_to_current_section) {
            const auto assembler_link_name = data_sections::assembler_link_name(linkage->second.link_name);
            if (global.address >= capture_range.start.offset && global.address <= capture_range.end.offset) {
                input.symbols.push_back({global.address - region.range.start.offset, assembler_link_name,
                                         data_sections::SymbolKind::global, linkage->second.qualified_name,
                                         global.type_id, global.size, id});
            } else {
                // Parts are rendered independently but assembled through a shared INCLUDE chain. Tell the renderer
                // that this label is owned by a sibling part without treating its extent as local layout input.
                input.sibling_part_symbol_link_names.push_back(assembler_link_name);
            }
        }
    }
    std::vector<masm::GlobalOwnerCandidate> code_global_candidates;
    code_global_candidates.reserve(global_owner_candidates.size());
    for (const auto& owner : global_owner_candidates) {
        const auto& global = globals_by_id.at(owner.entity_id);
        code_global_candidates.push_back({owner.entity_id,
                                          core::Address{core::AddressSpaceId{global.space}, global.address},
                                          owner.storage_size});
    }
    const masm::GlobalOwnerResolver code_global_owner_resolver{std::move(code_global_candidates)};
    if (input.symbols.size() > maximum_masm_data_section_symbols)
        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "MASM data section exceeds its 131072 emitted-label limit"),
                    "bound_emitted_symbols");
    if (planning) {
        std::vector<data_sections::SectionChunkBoundary> reference_boundaries;
        reference_boundaries.reserve(reference_candidates.size());
        for (const auto& candidate : reference_candidates) {
            if (candidate.source_offset >= section_size_u64)
                continue;
            const auto width = std::min<std::uint64_t>(input.pointer_size,
                                                       section_size_u64 - candidate.source_offset);
            if (width != 0U)
                reference_boundaries.push_back({candidate.source_offset, candidate.source_offset + width});
        }
        const auto plan = data_sections::plan_input_chunks(input, reference_boundaries);
        if (!plan)
            return fail(plan.error(), "plan_safe_masm_section_chunks");
        std::vector<std::pair<std::uint64_t, std::uint64_t>> ranges;
        ranges.reserve(plan->size());
        for (const auto& range : *plan)
            ranges.emplace_back(range.begin_offset, range.end_offset);
        span.attribute("recode.source.masm.section.part_count", static_cast<std::int64_t>(ranges.size()));
        span.attribute("recode.source.masm.section.planned_boundary_count",
                       static_cast<std::int64_t>(reference_boundaries.size()));
        span.result("chunks_planned");
        return ranges;
    }
    std::map<std::string, core::Symbol, std::less<>> external_symbols;
    for (std::size_t offset{}; offset < external_symbol_ids.size();
         offset += core::contracts::maximum_project_model_symbol_descriptor_lookup_count) {
        const auto count = std::min(core::contracts::maximum_project_model_symbol_descriptor_lookup_count,
                                    external_symbol_ids.size() - offset);
        const auto page = project_provider.symbols_by_identity_checked(
            std::span<const std::string>{external_symbol_ids}.subspan(offset, count));
        if (!page)
            return fail(page.error(), "resolve_imported_api_names");
        for (const auto& symbol : *page)
            external_symbols.insert_or_assign(symbol.id.value(), symbol);
    }
    std::vector<masm::DataSectionExternalTarget> external_targets;
    external_targets.reserve(external_symbols.size());
    for (const auto& [id, symbol] : external_symbols)
        external_targets.push_back({id, symbol.kind == core::SymbolKind::external, symbol.namespace_name,
                                    symbol.name, symbol.external_identity});

    if (!captured_code_targets.empty()) {
        telemetry::Span code_materialization_span{
            "source.masm_data_section.materialize_address_taken_code_targets", telemetry::current_operation_id(),
            telemetry::SpanKind::internal, "source"};
        masm::Input code_input;
        code_input.implementation_relative_path =
            "sections/" + data_sections::safe_section_file_stem(artifact_name) + "_part_" +
            std::to_string(part_index) + "_address_taken.cpp";
        code_input.preferred_image_base = context_.query_state.preferred_image_base;
        code_input.non_strict_errors = context_.masm_non_strict_errors;
        code_input.functions.reserve(captured_code_targets.size());
        std::map<core::Address, std::string> code_target_links;
        std::map<core::Address, std::pair<core::Address, std::string>> code_instruction_owners;
        for (const auto& code_target : captured_code_targets) {
            auto function = code_target.capture.function;
            function.public_definition = true;
            code_input.functions.push_back(std::move(function));
            code_target_links.emplace(code_target.address, code_target.link_name);
            for (const auto& instruction : code_target.capture.function.instructions)
                code_instruction_owners.emplace(instruction.address,
                                                std::pair{code_target.address, code_target.link_name});
        }
        masm::InstructionLocationIndex code_instruction_locations;
        for (std::size_t function_index{}; function_index < code_input.functions.size(); ++function_index)
            for (std::size_t instruction_index{};
                 instruction_index < code_input.functions[function_index].instructions.size(); ++instruction_index)
                code_instruction_locations[code_input.functions[function_index].instructions[instruction_index].address]
                    .emplace_back(function_index, instruction_index);

        const auto external_link_name = [&](std::string_view entity_id,
                                            std::string_view fallback_name) -> std::optional<std::string> {
            if (!entity_id.empty()) {
                if (const auto symbol = external_symbols.find(entity_id); symbol != external_symbols.end()) {
                    if (const auto imported = masm::references::import_symbol_link_name(symbol->second))
                        return imported;
                    if (masm::valid_msvc_link_name(symbol->second.external_identity))
                        return symbol->second.external_identity;
                    if (!symbol->second.name.empty())
                        return "__imp_" + symbol->second.name;
                }
            }
            if (!fallback_name.empty() && fallback_name.find('?') == std::string_view::npos &&
                !fallback_name.starts_with("Symbols:"))
                return "__imp_" + std::string{fallback_name};
            return std::nullopt;
        };
        std::vector<masm::InstructionReferenceBinding> code_reference_bindings;
        std::size_t captured_code_reference_count{};
        std::size_t unresolved_direct_code_reference_count{};
        std::string unresolved_direct_code_reference_sample;
        for (const auto& code_target : captured_code_targets) {
            for (const auto& reference : code_target.references) {
                if (reference.source_reference ||
                    source_materialization::is_stack_or_register_masm_reference(reference) || !reference.target)
                    continue;
                const auto target = *reference.target;
                const bool local_branch = masm::is_function_reference(reference.kind) &&
                    masm::MaterializationService::is_local_branch_target(
                        code_input, code_instruction_locations, reference.source, target);
                masm::ResolvedReference resolved;
                resolved.target = target;
                if (local_branch) {
                    resolved.kind = masm::ReferenceKind::local_label;
                } else if (const auto image_base = masm::resolve_preferred_image_base(
                               target, context_.query_state.preferred_image_base)) {
                    resolved = *image_base;
                } else if (const auto imported = external_link_name(
                               reference.target_entity ? reference.target_entity->value() : std::string_view{},
                               reference.location_name);
                           reference.external || reference.location_kind == core::ReferenceLocationKind::external) {
                    if (imported) {
                        resolved.kind = masm::ReferenceKind::import_pointer;
                        resolved.link_name = *imported;
                    }
                } else if (const auto code_link = code_target_links.find(target);
                           code_link != code_target_links.end()) {
                    resolved.kind = masm::ReferenceKind::function;
                    resolved.link_name = code_link->second;
                } else if (const auto code_instruction = code_instruction_owners.find(target);
                           code_instruction != code_instruction_owners.end()) {
                    if (code_instruction->second.first == code_target.address) {
                        resolved.kind = masm::ReferenceKind::local_label;
                    } else {
                        resolved.kind = masm::ReferenceKind::function;
                        resolved.link_name = code_instruction->second.second;
                        resolved.addend = target.offset - code_instruction->second.first.offset;
                    }
                } else if (const auto function = function_links.find(target); function != function_links.end()) {
                    resolved.kind = masm::ReferenceKind::function;
                    resolved.link_name = function->second.link_name;
                    resolved.display_name = function->second.display_name;
                } else if (const auto function = functions_by_entry.find(target);
                           function != functions_by_entry.end() && function->second.external) {
                    if (const auto imported = external_link_name(function->second.identity.value(),
                                                                 function->second.name)) {
                        resolved.kind = masm::ReferenceKind::import_pointer;
                        resolved.link_name = *imported;
                        resolved.display_name = function->second.name;
                    }
                } else if (const auto owners = containing_functions_by_target.find(target);
                           owners != containing_functions_by_target.end() && owners->second.size() == 1U) {
                    const auto& owner = owners->second.front();
                    const auto linkage = interior_function_linkages.find(owner.key.entity.value());
                    if (linkage != interior_function_linkages.end()) {
                        if (const auto boundary = masm::resolve_function_body_end_reference(
                                owner, target, linkage->second.link_name)) {
                            resolved = *boundary;
                        } else if (target.space == owner.key.entry.space && target.offset >= owner.key.entry.offset) {
                            resolved.kind = masm::ReferenceKind::function;
                            resolved.link_name = linkage->second.link_name;
                            resolved.display_name = linkage->second.qualified_name;
                            resolved.addend = target.offset - owner.key.entry.offset;
                        }
                    }
                } else if (reference.target_entity &&
                           external_symbols.contains(reference.target_entity->value())) {
                    const auto& symbol = external_symbols.at(reference.target_entity->value());
                    if (const auto imported = masm::references::import_symbol_link_name(symbol)) {
                        resolved.kind = masm::ReferenceKind::import_pointer;
                        resolved.link_name = *imported;
                        resolved.display_name = symbol.name;
                    } else if (masm::valid_msvc_link_name(symbol.external_identity)) {
                        resolved.kind = masm::ReferenceKind::external;
                        resolved.link_name = symbol.external_identity;
                        resolved.display_name = symbol.name;
                    }
                }
                if (resolved.link_name.empty() && !masm::is_function_reference(reference.kind)) {
                    const auto owner = code_global_owner_resolver.resolve(target);
                    if (owner.owner) {
                        const auto linkage = global_linkages.find(owner.owner->first);
                        if (linkage != global_linkages.end()) {
                            resolved.kind = masm::ReferenceKind::global;
                            resolved.link_name = linkage->second.link_name;
                            resolved.display_name = linkage->second.qualified_name;
                            resolved.addend = owner.owner->second;
                        }
                    }
                    if (resolved.link_name.empty()) {
                        if (auto section = masm::resolve_mapped_section_address(target, target_memory_regions))
                            resolved = std::move(*section);
                    }
                }
                if (resolved.display_name.empty())
                    resolved.display_name = reference.location_name;
                if (masm::is_function_reference(reference.kind) && resolved.link_name.empty()) {
                    ++unresolved_direct_code_reference_count;
                    if (unresolved_direct_code_reference_sample.empty() ||
                        std::ranges::count(unresolved_direct_code_reference_sample, ',') + 1U < 12U) {
                        if (!unresolved_direct_code_reference_sample.empty())
                            unresolved_direct_code_reference_sample.push_back(',');
                        unresolved_direct_code_reference_sample +=
                            reference.source.space.name() + ":" + std::format("{:x}", reference.source.offset) +
                            "->" + target.space.name() + ":" + std::format("{:x}", target.offset) +
                            ":captured=" + (code_instruction_owners.contains(target) ? "1" : "0") +
                            ":scheduled=" + (scheduled_code_targets.contains(target) ? "1" : "0") +
                            ":region=" + (target_memory_regions.contains(target) ? "1" : "0");
                    }
                }
                code_reference_bindings.push_back({reference.source, std::move(resolved), local_branch});
                ++captured_code_reference_count;
            }
        }
        const auto attached_code_references = materialization_service.attach_instruction_references(
            code_input, code_instruction_locations, code_reference_bindings);
        if (!attached_code_references)
            return fail(attached_code_references.error(), "attach_address_taken_code_target_references");
        const auto materialized_code = materialization_service.materialize(code_input);
        if (!materialized_code)
            return fail(materialized_code.error(), "render_address_taken_code_targets");
        std::size_t active_unresolved_error_count{};
        std::string first_active_unresolved_error;
        for (std::size_t line_begin{}; line_begin < materialized_code->content.size();) {
            const auto line_end = materialized_code->content.find('\n', line_begin);
            auto line = std::string_view{materialized_code->content}.substr(
                line_begin, (line_end == std::string::npos ? materialized_code->content.size() : line_end) - line_begin);
            while (!line.empty() && (line.front() == ' ' || line.front() == '\t'))
                line.remove_prefix(1U);
            if (line.starts_with(".ERR <")) {
                ++active_unresolved_error_count;
                if (first_active_unresolved_error.empty())
                    first_active_unresolved_error.assign(line);
            }
            if (line_end == std::string::npos)
                break;
            line_begin = line_end + 1U;
        }
        code_materialization_span.attribute("recode.source.masm.section.instruction_count",
                                            static_cast<std::int64_t>(materialized_code->instruction_count));
        code_materialization_span.attribute("recode.source.masm.section.diagnostic_count",
                                            static_cast<std::int64_t>(materialized_code->diagnostics.size()));
        code_materialization_span.attribute("recode.source.masm.section.active_unresolved_error_count",
                                            static_cast<std::int64_t>(active_unresolved_error_count));
        if (!first_active_unresolved_error.empty())
            code_materialization_span.attribute("recode.source.masm.section.first_active_unresolved_error",
                                                first_active_unresolved_error);
        const auto code_start = materialized_code->content.find(".code\n");
        const auto end_marker = materialized_code->content.rfind("\nEND\n");
        if (!materialized_code->compile_ready || code_start == std::string::npos || end_marker == std::string::npos ||
            end_marker <= code_start || active_unresolved_error_count != 0U) {
            std::string diagnostic = "Address-taken code target assembly is not linkable";
            if (!first_active_unresolved_error.empty()) {
                diagnostic += "; first unresolved directive: ";
                diagnostic += first_active_unresolved_error;
            } else if (!materialized_code->diagnostics.empty()) {
                diagnostic += "; first renderer diagnostic: ";
                diagnostic += materialized_code->diagnostics.front();
            } else if (!materialized_code->compile_ready) {
                diagnostic += "; MASM renderer marked it not compile-ready";
            } else {
                diagnostic += "; generated assembly is missing its code or END section";
            }
            return fail(core::Error::make(
                            core::DiagnosticCode::projection_failure,
                            std::move(diagnostic)),
                        "validate_address_taken_code_targets");
        }
        input.supporting_code_definitions =
            materialized_code->content.substr(code_start, end_marker - code_start);
        std::size_t line_begin{};
        while (line_begin < code_start) {
            const auto line_end = materialized_code->content.find('\n', line_begin);
            const auto line = std::string_view{materialized_code->content}.substr(
                line_begin, (line_end == std::string::npos ? code_start : line_end) - line_begin);
            if (line.starts_with("EXTERN "))
                input.supporting_code_extern_declarations.emplace_back(line);
            if (line_end == std::string::npos || line_end >= code_start)
                break;
            line_begin = line_end + 1U;
        }
        for (const auto& code_target : captured_code_targets)
            input.local_code_target_link_names.push_back(code_target.link_name);
        code_materialization_span.attribute("recode.source.masm.section.captured_target_count",
                                            static_cast<std::int64_t>(captured_code_targets.size()));
        code_materialization_span.attribute("recode.source.masm.section.reference_count",
                                            static_cast<std::int64_t>(captured_code_reference_count));
        code_materialization_span.attribute("recode.source.masm.section.unresolved_direct_reference_count",
                                            static_cast<std::int64_t>(unresolved_direct_code_reference_count));
        if (!unresolved_direct_code_reference_sample.empty())
            code_materialization_span.attribute(
                "recode.source.masm.section.unresolved_direct_reference_sample",
                std::move(unresolved_direct_code_reference_sample));
        code_materialization_span.attribute(
            "recode.source.masm.section.attached_reference_count",
            static_cast<std::int64_t>(attached_code_references->attached_reference_count));
        code_materialization_span.attribute("recode.source.masm.section.extern_count",
                                            static_cast<std::int64_t>(input.supporting_code_extern_declarations.size()));
        code_materialization_span.result("address_taken_code_materialized");
    }

    const auto overlays = masm::plan_data_section_reference_overlays(
        reference_candidates, function_targets, external_targets, std::move(global_owner_candidates),
        target_memory_regions, section_size, input.pointer_size, context_.query_state.preferred_image_base,
        [&](std::uint64_t offset, std::span<std::uint8_t> destination) -> core::Result<void> {
            if (stop.stop_requested())
                return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                         "MASM data-section reference capture was cancelled"));
            if (destination.size() > 64U * 1024U || offset > section_size ||
                destination.size() > section_size - static_cast<std::size_t>(offset))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "MASM reference-byte read exceeds its bounded section"));
            const core::Address address{region.range.start.space, region.range.start.offset + offset};
            const auto bytes = project_provider.read_project_memory(address, destination.size());
            if (!bytes)
                return std::unexpected(bytes.error());
            const auto values = bytes->values();
            if (values.size() != destination.size())
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Project memory returned incomplete MASM reference bytes"));
            std::ranges::copy(values, destination.begin());
            return {};
        }, runtime_boundary_targets);
    if (!overlays)
        return fail(overlays.error(), "plan_section_relocations");
    input.relocations = std::move(overlays->relocations);
    for (auto& slot : overlays->import_slots) {
        const auto existing = std::ranges::find(input.import_slots, slot.offset, &data_sections::ImportSlot::offset);
        if (existing == input.import_slots.end() && !slot.api_name.empty())
            input.import_slots.push_back(std::move(slot));
    }
    std::ranges::sort(input.import_slots, {}, &data_sections::ImportSlot::offset);
    input.unresolved_reference_fields = std::move(overlays->unresolved_fields);

    if (input.relocations.size() > input.maximum_relocations ||
        input.import_slots.size() > maximum_masm_data_section_symbols)
        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "MASM data-section relocation or import overlay exceeds its safety bound"),
                    "bound_section_overlays");

    std::set<core::SourceEntityDependency> source_dependencies;
    auto dependency_coverage = core::SourceDependencyCoverage::complete;
    const auto add_dependency = [&](core::SourceDependencyEntityKind kind, std::string_view id) {
        if (!id.empty())
            source_dependencies.emplace(kind, std::string{id}, std::string{});
    };
    const auto add_namespace_dependency = [&](const core::NamespaceId& id) {
        if (!id.empty())
            add_dependency(core::SourceDependencyEntityKind::namespace_id, id.value());
    };
    std::map<std::string, core::SourceDependencyEntityKind, std::less<>> target_kinds;
    std::map<std::string, core::NamespaceId, std::less<>> target_namespaces;
    for (const auto& [id, global] : globals_by_id) {
        target_kinds.insert_or_assign(id, core::SourceDependencyEntityKind::global_symbol);
        target_namespaces.insert_or_assign(id, global.namespace_id);
    }
    for (const auto& [entry, prototype] : functions_by_entry) {
        static_cast<void>(entry);
        const auto id = prototype.identity.value();
        target_kinds.insert_or_assign(id, core::SourceDependencyEntityKind::function);
        target_namespaces.insert_or_assign(id, prototype.namespace_id);
    }
    for (const auto& [id, symbol] : external_symbols) {
        target_kinds.insert_or_assign(id, core::SourceDependencyEntityKind::other);
        target_namespaces.insert_or_assign(id, symbol.namespace_id);
    }
    std::unordered_set<std::string_view> address_backed_globals_added;
    const auto add_target_dependency = [&](std::string_view id) {
        if (id.empty())
            return;
        const auto kind = target_kinds.find(id);
        if (kind == target_kinds.end()) {
            add_dependency(core::SourceDependencyEntityKind::other, id);
            dependency_coverage = core::SourceDependencyCoverage::partial;
            return;
        }
        add_dependency(kind->second, id);
        if (kind->second == core::SourceDependencyEntityKind::global_symbol)
            if (address_backed_globals_added.emplace(id).second)
                if (const auto global = globals_by_id.find(id); global != globals_by_id.end())
                    add_dependency(kind->second,
                                   global_symbol_dependency_id(global->second.space, global->second.address));
        if (const auto name_space = target_namespaces.find(id); name_space != target_namespaces.end())
            add_namespace_dependency(name_space->second);
    };

    for (const auto& code_target : captured_code_targets) {
        add_dependency(core::SourceDependencyEntityKind::memory_region, code_target.executable_region_id);
        for (const auto& reference : code_target.references) {
            if (reference.source_reference ||
                source_materialization::is_stack_or_register_masm_reference(reference))
                continue;
            if (reference.target_entity)
                add_target_dependency(reference.target_entity->value());
            if (!reference.target)
                continue;
            if (const auto target_region = target_memory_regions.find(*reference.target);
                target_region != target_memory_regions.end())
                add_dependency(core::SourceDependencyEntityKind::memory_region, target_region->second.id.value());
            if (const auto function = functions_by_entry.find(*reference.target);
                function != functions_by_entry.end()) {
                add_target_dependency(function->second.identity.value());
            } else if (const auto owners = containing_functions_by_target.find(*reference.target);
                       owners != containing_functions_by_target.end() && owners->second.size() == 1U) {
                add_target_dependency(owners->second.front().key.entity.value());
            } else if (!masm::is_function_reference(reference.kind)) {
                const auto owner = code_global_owner_resolver.resolve(*reference.target);
                if (owner.owner)
                    add_target_dependency(owner.owner->first);
            }
        }
    }

    const auto part_begin = part_range->first;
    const auto part_end = part_range->second;
    std::vector<std::string> part_type_roots;
    part_type_roots.reserve(input.symbols.size() + input.data_objects.size());
    add_dependency(core::SourceDependencyEntityKind::memory_region, region.id.value());
    for (const auto& [id, global] : globals_by_id) {
        static_cast<void>(id);
        if (global.space != region.range.start.space.name() ||
            global.address < region.range.start.offset)
            continue;
        const auto section_offset = global.address - region.range.start.offset;
        if (section_offset < part_begin || section_offset >= part_end)
            continue;
        // The data-section symbol inventory and the source declaration can resolve different partial type facts.
        // Preserve the canonical symbol type as a direct reverse dependency even if descriptor closure is incomplete.
        auto source_type_id = global.type_id.empty() ? GlobalSymbolPolicy::primitive_type_id(global.size)
                                                      : global.type_id;
        // Generated global headers use uint1 even when an imported untyped symbol has no known extent.
        // Keep the MASM section's reverse dependency aligned with that declaration fallback.
        if (source_type_id.empty())
            source_type_id = "type.uint1";
        add_dependency(core::SourceDependencyEntityKind::data_type, source_type_id);
    }
    for (const auto& symbol : input.symbols) {
        if (symbol.offset < part_begin || symbol.offset >= part_end)
            continue;
        add_target_dependency(symbol.entity_id);
        if (symbol.entity_id.empty())
            dependency_coverage = core::SourceDependencyCoverage::partial;
        if (!symbol.data_type_id.empty())
            part_type_roots.push_back(symbol.data_type_id);
    }
    for (const auto& root : input.data_objects)
        if (root.offset >= part_begin && root.offset < part_end && !root.data_type_id.empty())
            part_type_roots.push_back(root.data_type_id);
    for (const auto& reference : reference_candidates)
        if (reference.source_offset >= part_begin && reference.source_offset < part_end &&
            !reference.target_entity.empty())
            add_target_dependency(reference.target_entity);
    for (const auto& relocation : input.relocations)
        if (relocation.offset >= part_begin && relocation.offset < part_end)
            add_target_dependency(relocation.target_entity_id);
    for (const auto& slot : input.import_slots)
        if (slot.offset >= part_begin && slot.offset < part_end)
            add_target_dependency(slot.target_entity_id);
    for (const auto& unresolved : input.unresolved_reference_fields) {
        if (unresolved.offset < part_begin || unresolved.offset >= part_end)
            continue;
        if (unresolved.target_entity_id.empty())
            dependency_coverage = core::SourceDependencyCoverage::partial;
        else
            add_target_dependency(unresolved.target_entity_id);
    }

    std::map<std::string, const core::DataTypeDescriptor*, std::less<>> types_by_id;
    for (const auto& type : input.data_types)
        types_by_id.try_emplace(type.id, std::addressof(type));
    std::set<std::string, std::less<>> part_visited_type_ids;
    while (!part_type_roots.empty()) {
        auto type_id = std::move(part_type_roots.back());
        part_type_roots.pop_back();
        if (type_id.empty() || !part_visited_type_ids.emplace(type_id).second)
            continue;
        // Keep the direct source dependency even when a built-in or partially imported descriptor is unavailable.
        // Coverage remains marked partial below, but reverse lookups must still find the section that names the type.
        add_dependency(core::SourceDependencyEntityKind::data_type, type_id);
        const auto found = types_by_id.find(type_id);
        if (found == types_by_id.end()) {
            dependency_coverage = core::SourceDependencyCoverage::partial;
            continue;
        }
        const auto& type = *found->second;
        add_dependency(core::SourceDependencyEntityKind::data_type, type.id);
        add_namespace_dependency(type.namespace_id);
        if (!type.element_type.empty())
            part_type_roots.push_back(type.element_type);
        for (const auto& field : type.fields) {
            add_dependency(core::SourceDependencyEntityKind::structure_field, field.id);
            if (!field.type_id.empty())
                part_type_roots.push_back(field.type_id);
        }
        for (const auto& value : type.enum_values)
            add_dependency(core::SourceDependencyEntityKind::enum_value, value.id);
        if (type.function_signature) {
            if (!type.function_signature->return_type.empty())
                part_type_roots.push_back(type.function_signature->return_type);
            for (const auto& parameter : type.function_signature->parameters) {
                add_dependency(core::SourceDependencyEntityKind::function_parameter, parameter.id);
                if (!parameter.type_id.empty())
                    part_type_roots.push_back(parameter.type_id);
            }
        }
    }

    telemetry::Span publication_span{"source.masm_data_section.publish", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
    const auto output_relative_path = data_sections::section_part_relative_path(artifact_name, part_index);
    const auto source_identity = data_sections::section_part_source_identity(region.id.value(), part_index);
    if (!source_identity)
        return fail(source_identity.error(), "build_source_file_identity");
    source_materialization::ProjectSourceMaterializationFileIndexProvider source_index_provider{
        context_.project_state.facade->source_materialization_file_index_provider()};
    if (!source_index_provider.available())
        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "MASM section publication has no source dependency index"),
                    "resolve_source_file_index");
    const auto plan_current_before_index_prepare = publication_gate();
    if (!plan_current_before_index_prepare)
        return fail(plan_current_before_index_prepare.error(), "validate_part_publication_gate");
    if (!*plan_current_before_index_prepare) {
        span.result("part_plan_superseded_before_index_prepare");
        return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
    }
    const auto publication = source_index_provider.prepare_publication(
        *source_identity, output_relative_path, 1U, requested_revision);
    if (!publication)
        return fail(publication.error(), "prepare_source_file_index_publication");

    core::SourceMaterializedFile source_file;
    source_file.file_id = source_identity->id;
    source_file.source_identity = *source_identity;
    source_file.relative_path = output_relative_path;
    source_file.generation = publication->generation;
    source_file.project_revision = requested_revision;
    source_file.dependency_coverage = dependency_coverage;
    source_file.dependencies.assign(source_dependencies.begin(), source_dependencies.end());
    source_file.artifact_metadata = core::SourceFileArtifactMetadata{
        "masm_data_section_part", region.id.value(), std::string{artifact_name}, region.range.start.space.name(),
        region.range.start.offset, part_begin, part_end, part_index, part_count};
    using DigestContext = std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>;
    DigestContext output_digest{EVP_MD_CTX_new(), &EVP_MD_CTX_free};
    if (!output_digest || EVP_DigestInit_ex(output_digest.get(), EVP_sha256(), nullptr) != 1)
        return fail(core::Error::make(core::DiagnosticCode::unknown,
                                      "OpenSSL could not initialize MASM part content hashing"),
                    "initialize_output_digest");
    std::optional<core::Error> render_error;
    std::optional<data_sections::StreamSummary> summary;
    try {
        const auto published = artifact_provider.publish_stream(
            output_relative_path,
            [&](std::ostream& output) {
                const data_sections::ByteReader read_bytes =
                    [&](std::uint64_t offset, std::span<std::uint8_t> destination) -> core::Result<void> {
                    if (stop.stop_requested())
                        return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                                 "MASM section byte streaming was cancelled"));
                    if (destination.size() > 64U * 1024U || offset > section_size ||
                        destination.size() > section_size - static_cast<std::size_t>(offset))
                        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                                 "MASM section byte read exceeds its bounded range"));
                    const core::Address address{region.range.start.space, region.range.start.offset + offset};
                    const auto bytes = project_provider.read_project_memory(address, destination.size());
                    if (!bytes)
                        return std::unexpected(bytes.error());
                    const auto values = bytes->values();
                    if (values.size() != destination.size())
                        return std::unexpected(
                            core::Error::make(core::DiagnosticCode::projection_failure,
                                              "Project memory returned an incomplete MASM section window"));
                    std::ranges::copy(values, destination.begin());
                    return {};
                };
                const data_sections::TextSink write_text = [&](std::string_view fragment) {
                    output.write(fragment.data(), static_cast<std::streamsize>(fragment.size()));
                    if (!output.good())
                        return false;
                    if (!fragment.empty() &&
                        EVP_DigestUpdate(output_digest.get(), fragment.data(), fragment.size()) != 1) {
                        render_error = core::Error::make(core::DiagnosticCode::unknown,
                                                         "OpenSSL could not update MASM part content hashing");
                        return false;
                    }
                    return true;
                };
                const data_sections::SectionChunkRange chunk{part_index, part_range->first, part_range->second};
                auto rendered = data_sections::MaterializationService{}.materialize_to(
                    input, read_bytes, write_text, chunk, part_count);
                if (!rendered) {
                    render_error = rendered.error();
                    throw RpcError{-32001, rendered.error().message};
                }
                summary = std::move(*rendered);
            },
            publication_gate);
        const auto plan_current_after_file_write = publication_gate();
        if (!plan_current_after_file_write)
            return fail(plan_current_after_file_write.error(), "revalidate_part_publication_gate");
        if (!*plan_current_after_file_write) {
            span.result("part_plan_superseded_after_file_write");
            return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
        }
        if (!published) {
            if (render_error)
                return fail(std::move(*render_error), "render_section");
            return fail(published.error(), "publish_section");
        }
        publication_span.attribute("recode.source.masm.section.file_changed", *published);
    } catch (const RpcError& error) {
        if (render_error)
            return fail(std::move(*render_error), "render_section");
        return fail(core::Error::make(core::DiagnosticCode::io_failure, error.what()), "publish_section");
    } catch (const std::exception& error) {
        return fail(core::Error::make(core::DiagnosticCode::io_failure, error.what()), "publish_section");
    }
    if (!summary)
        return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                      "MASM data-section renderer did not produce a render summary"),
                    "validate_render_result");
    std::array<unsigned char, EVP_MAX_MD_SIZE> raw_digest{};
    unsigned int raw_digest_size{};
    if (EVP_DigestFinal_ex(output_digest.get(), raw_digest.data(), &raw_digest_size) != 1 || raw_digest_size != 32U)
        return fail(core::Error::make(core::DiagnosticCode::unknown,
                                      "OpenSSL could not finalize MASM part content hashing"),
                    "finalize_output_digest");
    source_file.content_digest = "sha256:" + digest_hex(std::span<const unsigned char>{raw_digest}.first(raw_digest_size));
    const auto plan_current_before_index_commit = publication_gate();
    if (!plan_current_before_index_commit)
        return fail(plan_current_before_index_commit.error(), "revalidate_part_index_publication_gate");
    if (!*plan_current_before_index_commit) {
        span.result("part_plan_superseded_before_index_commit");
        return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
    }
    const auto indexed = source_index_provider.commit_publication(source_file, publication->generation);
    if (!indexed)
        return fail(indexed.error(), "commit_source_file_index_publication");
    publication_span.attribute("recode.source.masm.section.output_bytes",
                               static_cast<std::int64_t>(summary->output_byte_count));
    publication_span.attribute("recode.source.masm.section.relocations",
                               static_cast<std::int64_t>(summary->relocation_count));
    publication_span.attribute("recode.source.masm.section.raw_bytes",
                               static_cast<std::int64_t>(summary->raw_byte_count));
    publication_span.attribute("recode.source.masm.section.has_materialization_errors",
                               summary->has_materialization_errors);
    publication_span.result(!summary->compile_ready ? "published_with_compile_errors" :
                            summary->has_materialization_errors ? "published_incomplete" : "published_compile_ready");
    span.attribute("recode.source.masm.section.global_labels", static_cast<std::int64_t>(input.symbols.size()));
    span.attribute("recode.source.masm.section.reference_targets", static_cast<std::int64_t>(reference_targets.size()));
    span.attribute("recode.source.masm.section.exact_global_owner_matches",
                   static_cast<std::int64_t>(overlays->exact_global_owner_matches));
    span.attribute("recode.source.masm.section.interior_global_owner_matches",
                   static_cast<std::int64_t>(overlays->interior_global_owner_matches));
    span.attribute("recode.source.masm.section.outside_global_owner_extent",
                   static_cast<std::int64_t>(overlays->outside_global_owner_extents));
    span.attribute("recode.source.masm.section.input_fingerprint_bytes",
                   static_cast<std::int64_t>(input_fingerprint.size()));
    if (!summary->compile_ready)
        return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                      "MASM data-section renderer did not produce a compile-ready artifact"),
                    "validate_render_result");
    span.result(summary->has_materialization_errors ? "incomplete_materialization" : "compile_ready");
    return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
}

} // namespace recode::runtime::rpc::service
