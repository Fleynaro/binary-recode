export module recode.service.pe_loader;

import std;
import recode.core;
import recode.runtime.telemetry;
import pe_loader;

export namespace recode::services::pe_loader {

namespace core = recode::core;
namespace telemetry = recode::runtime::telemetry;

/// Owns one immutable checked PE image for memory/provider consumers.
class PeImage final : public core::contracts::IMemoryProvider {
public:
    /// Takes ownership of one successfully parsed PE image and its core regions.
    PeImage(std::shared_ptr<const pe::LoadedPeImage> image, std::vector<core::MemoryRegion> regions)
        : image_(std::move(image)), regions_(std::move(regions)) {}

    /// Reads exactly `size` bytes from the preferred virtual image address.
    [[nodiscard]] core::Result<core::Bytes> read(core::Address address, std::size_t size) const override {
        if (!image_ || address.space.name() != "ram")
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "PE memory reads require the ram address space"));
        auto bytes = image_->read_memory(address.offset, size);
        if (!bytes)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure, bytes.error().message));
        return core::Bytes{std::move(*bytes)};
    }

    /// Returns the generic mapped region containing an address.
    [[nodiscard]] std::optional<core::MemoryRegion> region_at(core::Address address) const override {
        const auto iterator =
            std::ranges::find_if(regions_, [&](const auto& region) { return region.range.contains(address); });
        return iterator == regions_.end() ? std::nullopt : std::optional{*iterator};
    }

    /// Returns immutable generic memory-region snapshots.
    [[nodiscard]] std::vector<core::MemoryRegion> regions() const override {
        return regions_;
    }

    /// Returns the checked entry-point VA used to seed analysis.
    [[nodiscard]] core::Result<core::Address> entry_point() const {
        const auto address = image_->entry_point_va();
        if (!address)
            return std::unexpected(core::Error::make(core::DiagnosticCode::parse_failure, address.error().message));
        return core::Address{core::AddressSpaceId{"ram"}, *address};
    }

    /// Returns whether a complete range is executable according to PE permissions.
    [[nodiscard]] bool is_executable(core::Address address, std::uint64_t size = 1) const noexcept {
        return address.space.name() == "ram" && image_->is_executable(address.offset, size);
    }

    /// Returns the underlying read-only image for service-local PE metadata mapping.
    [[nodiscard]] const pe::LoadedPeImage& parsed_image() const noexcept {
        return *image_;
    }

private:
    std::shared_ptr<const pe::LoadedPeImage> image_;
    std::vector<core::MemoryRegion> regions_;
};

/// Adapts the checked PE parser into the core loader contract and immutable image provider.
class PeLoaderService final : public core::contracts::IPELoader {
public:
    /// Constructs a stateless loader; parsed images are owned by returned handles.
    PeLoaderService() = default;

    /// Parses an artifact and returns serializable generic load facts.
    [[nodiscard]] core::Result<core::contracts::PeLoadResult>
    load(const core::BinaryArtifact& artifact, const core::contracts::LoadOptions& options) override {
        telemetry::Span span{"pe_loader.load", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "pe_loader"};
        span.attribute("recode.program.id", artifact.id.value());
        auto image = parse(artifact.locator, options);
        if (!image) {
            span.fail("PE load failed validation");
            return std::unexpected(image.error());
        }
        auto result = make_result(artifact, **image);
        if (!result) {
            span.fail("PE facts could not be materialized");
            return result;
        }
        span.attribute("recode.pe.region_count", static_cast<std::int64_t>(result->memory_regions.size()));
        span.attribute("recode.pe.import_count", static_cast<std::int64_t>(result->details.imports.size()));
        span.attribute("recode.pe.export_count", static_cast<std::int64_t>(result->exported_symbols.size()));
        span.attribute("recode.pe.relocation_count", static_cast<std::int64_t>(result->relocations.size()));
        span.attribute("recode.pe.imported_symbol_count", static_cast<std::int64_t>(result->imported_symbols.size()));
        span.attribute("recode.pe.parse_status",
                       result->status == core::contracts::PeParseStatus::partial ? "partial" : "complete");
        span.attribute("recode.pe.entry_point_rva", hex_value(result->details.entry_point_rva));
        span.result("ok");
        if (result->status == core::contracts::PeParseStatus::partial) {
            telemetry::log(telemetry::Severity::warning, "pe_loader", "PE image was loaded with partial metadata",
                           std::array{telemetry::Field{"recode.program.id", result->artifact.id.value()},
                                      telemetry::Field{"recode.pe.region_count",
                                                       static_cast<std::int64_t>(result->memory_regions.size())},
                                      telemetry::Field{"recode.pe.import_count",
                                                       static_cast<std::int64_t>(result->details.imports.size())},
                                      telemetry::Field{"recode.pe.export_count",
                                                       static_cast<std::int64_t>(result->exported_symbols.size())}});
        }
        return result;
    }

    /// Opens an artifact as an immutable memory provider for decoder/decompiler services.
    [[nodiscard]] core::Result<std::shared_ptr<PeImage>> open(const std::filesystem::path& path,
                                                              const core::contracts::LoadOptions& options = {}) const {
        telemetry::Span span{"pe_loader.open_image", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "pe_loader"};
        auto image = parse(path, options);
        if (!image) {
            span.fail("PE image open failed validation");
            return std::unexpected(image.error());
        }
        auto regions = make_regions(**image);
        span.attribute("recode.pe.region_count", static_cast<std::int64_t>(regions.size()));
        span.attribute("recode.pe.image_bytes", static_cast<std::int64_t>((*image)->image_size()));
        span.result("ok");
        return std::make_shared<PeImage>(std::move(*image), std::move(regions));
    }

private:
    /// Parses one file through the existing checked PE implementation.
    [[nodiscard]] static core::Result<std::shared_ptr<pe::LoadedPeImage>>
    parse(const std::filesystem::path& path, const core::contracts::LoadOptions& options) {
        telemetry::Span span{"pe_loader.parse", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "pe_loader"};
        pe::LoadOptions parser_options;
        parser_options.strict = options.strict;
        parser_options.parse_directories = options.parse_directories;
        parser_options.maximum_image_size = options.maximum_image_size;
        auto image = pe::PeLoader::load_file(path, parser_options);
        if (!image) {
            span.fail("PE parser rejected the input image");
            telemetry::log(telemetry::Severity::error, "pe_loader", "PE parser rejected the input image",
                           std::array{telemetry::Field{"recode.error.code", std::string{"parse_failure"}}});
            return std::unexpected(core::Error::make(core::DiagnosticCode::parse_failure, image.error().message,
                                                     "Verify the executable path and PE format."));
        }
        span.attribute("recode.pe.image_bytes", static_cast<std::int64_t>(image->image_size()));
        span.attribute("recode.pe.region_count", static_cast<std::int64_t>(image->memory_regions().size()));
        span.attribute("recode.pe.import_module_count", static_cast<std::int64_t>(image->imports().size()));
        span.attribute("recode.pe.export_count", static_cast<std::int64_t>(image->exported_symbols().size()));
        span.result("ok");
        return std::make_shared<pe::LoadedPeImage>(std::move(*image));
    }

    /// Converts PE memory blocks to address-space-aware core regions.
    [[nodiscard]] static std::vector<core::MemoryRegion> make_regions(const pe::LoadedPeImage& image) {
        telemetry::Span span{"pe_loader.materialize_regions", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pe_loader"};
        std::vector<core::MemoryRegion> regions;
        std::size_t ordinal{};
        std::size_t skipped_empty{};
        std::size_t initialized_regions{};
        std::size_t executable_regions{};
        std::uint64_t mapped_bytes{};
        for (const auto& source : image.memory_regions()) {
            if (source.size == 0) {
                ++skipped_empty;
                continue;
            }
            const core::Address start{core::AddressSpaceId{"ram"}, source.start};
            const core::Address end{core::AddressSpaceId{"ram"}, source.start + source.size - 1};
            regions.push_back(core::MemoryRegion{
                core::EntityId{core::make_identifier("memory", ordinal++)}, core::AddressRange{start, end}, source.name,
                core::MemoryPermissions{source.readable, source.writable, source.executable}, source.initialized,
                source.headers, true, std::nullopt, "pe_loader"});
            initialized_regions += source.initialized ? 1U : 0U;
            executable_regions += source.executable ? 1U : 0U;
            mapped_bytes += source.size;
        }
        span.attribute("recode.pe.source_region_count", static_cast<std::int64_t>(image.memory_regions().size()));
        span.attribute("recode.pe.materialized_region_count", static_cast<std::int64_t>(regions.size()));
        span.attribute("recode.pe.skipped_empty_region_count", static_cast<std::int64_t>(skipped_empty));
        span.attribute("recode.pe.initialized_region_count", static_cast<std::int64_t>(initialized_regions));
        span.attribute("recode.pe.executable_region_count", static_cast<std::int64_t>(executable_regions));
        span.attribute("recode.pe.mapped_region_bytes", static_cast<std::int64_t>(mapped_bytes));
        span.result("materialized");
        return regions;
    }

    /// Builds the contract DTO while retaining all parser details behind the service boundary.
    [[nodiscard]] static core::Result<core::contracts::PeLoadResult> make_result(core::BinaryArtifact artifact,
                                                                                 const pe::LoadedPeImage& image) {
        telemetry::Span span{"pe_loader.materialize_facts", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pe_loader"};
        core::contracts::PeLoadResult result;
        result.artifact = std::move(artifact);
        result.memory_regions = make_regions(image);
        result.details.machine = std::string(pe::machine_name(image.coff_header().machine));
        result.details.image_base = image.optional_header().image_base;
        result.details.entry_point_rva = image.optional_header().address_of_entry_point;
        result.details.image_size = image.image_size();
        std::size_t forwarded_exports{};
        {
            telemetry::Span imports_span{"pe_loader.materialize_imports", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "pe_loader"};
            std::size_t named_imports{};
            std::size_t ordinal_imports{};
            std::size_t import_ordinal{};
            for (const auto& descriptor : image.imports()) {
                for (const auto& symbol : descriptor.symbols) {
                    result.details.imports.push_back(descriptor.dll_name + "!" + symbol.name);
                    ordinal_imports += symbol.imported_by_ordinal ? 1U : 0U;
                    named_imports += symbol.imported_by_ordinal ? 0U : 1U;
                    const auto name =
                        symbol.name.empty() ? "ordinal-" + std::to_string(symbol.ordinal.value_or(0)) : symbol.name;
                    result.imported_symbols.push_back(
                        core::Symbol{core::EntityId{core::make_identifier("import", import_ordinal++)},
                                     core::Address{core::AddressSpaceId{"ram"}, symbol.iat_slot_va},
                                     descriptor.dll_name + "!" + name, name, descriptor.dll_name,
                                     core::SymbolKind::external, true, core::SymbolSource::import, 0, std::nullopt});
                }
            }
            imports_span.attribute("recode.pe.import_module_count", static_cast<std::int64_t>(image.imports().size()));
            imports_span.attribute("recode.pe.import_symbol_count", static_cast<std::int64_t>(result.imported_symbols.size()));
            imports_span.attribute("recode.pe.import_named_symbol_count", static_cast<std::int64_t>(named_imports));
            imports_span.attribute("recode.pe.import_ordinal_symbol_count", static_cast<std::int64_t>(ordinal_imports));
            imports_span.result(result.imported_symbols.empty() ? "no_imports" : "materialized");
        }
        {
            telemetry::Span exports_span{"pe_loader.materialize_exports", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "pe_loader"};
            std::size_t named_exports{};
            std::size_t executable_exports{};
            std::size_t data_exports{};
            std::size_t ordinal_only_exports{};
            for (const auto& symbol : image.exported_symbols()) {
                forwarded_exports += symbol.forwarded ? 1U : 0U;
                if (!symbol.name) {
                    ++ordinal_only_exports;
                    continue;
                }
                ++named_exports;
                result.details.exports.push_back(*symbol.name);
                // PE export tables also contain data objects; the executable mapping identifies code while a
                // forwarder remains a function even though its target RVA points into the export-table string.
                const auto symbol_kind = symbol.forwarded || image.is_executable(symbol.address_va)
                                             ? core::SymbolKind::function
                                             : core::SymbolKind::data;
                executable_exports += symbol_kind == core::SymbolKind::function ? 1U : 0U;
                data_exports += symbol_kind == core::SymbolKind::data ? 1U : 0U;
                result.exported_symbols.push_back(
                    core::Symbol{core::EntityId{core::make_identifier("export", symbol.ordinal)},
                                 core::Address{core::AddressSpaceId{"ram"}, symbol.address_va}, {}, *symbol.name, {},
                                 symbol_kind, true, core::SymbolSource::default_name, 0, std::nullopt});
            }
            exports_span.attribute("recode.pe.export_count", static_cast<std::int64_t>(image.exported_symbols().size()));
            exports_span.attribute("recode.pe.export_named_count", static_cast<std::int64_t>(named_exports));
            exports_span.attribute("recode.pe.export_ordinal_only_count", static_cast<std::int64_t>(ordinal_only_exports));
            exports_span.attribute("recode.pe.export_forwarded_count", static_cast<std::int64_t>(forwarded_exports));
            exports_span.attribute("recode.pe.export_function_count", static_cast<std::int64_t>(executable_exports));
            exports_span.attribute("recode.pe.export_data_count", static_cast<std::int64_t>(data_exports));
            exports_span.result(named_exports == 0U ? "no_named_exports" : "materialized");
        }
        {
            telemetry::Span relocation_span{"pe_loader.materialize_relocations", telemetry::current_operation_id(),
                                            telemetry::SpanKind::internal, "pe_loader"};
            const auto relocation_width = image.optional_header().pe32_plus ? 8U : 4U;
            for (const auto& block : image.relocations()) {
                for (const auto& entry : block.entries) {
                    result.relocations.push_back(
                        core::Relocation{core::Address{core::AddressSpaceId{"ram"}, entry.target_va}, relocation_width,
                                         "IMAGE_REL_BASED_" + std::to_string(entry.type), 0, "pe_loader"});
                }
            }
            relocation_span.attribute("recode.pe.relocation_block_count",
                                      static_cast<std::int64_t>(image.relocations().size()));
            relocation_span.attribute("recode.pe.relocation_entry_count",
                                      static_cast<std::int64_t>(result.relocations.size()));
            relocation_span.attribute("recode.pe.relocation_pointer_width_bytes",
                                      static_cast<std::int64_t>(relocation_width));
            relocation_span.result(result.relocations.empty() ? "no_relocations" : "materialized");
        }
        // The display label is intentionally human-readable (`AMD64 / x86-64`), so select the SLA language from
        // the stable COFF machine enum rather than comparing display text to a canonical architecture token.
        telemetry::Span architecture_span{"pe_loader.materialize_architecture", telemetry::current_operation_id(),
                                           telemetry::SpanKind::internal, "pe_loader"};
        switch (image.coff_header().machine) {
            case pe::Machine::amd64:
                // AMD64 PE images use the little-endian 64-bit x86 Sleigh language used by the loaded decoder.
                result.architecture.language_id = "x86:LE:64:default";
                break;
            case pe::Machine::i386:
                // i386 PE images use the corresponding little-endian 32-bit x86 language.
                result.architecture.language_id = "x86:LE:32:default";
                break;
            default:
                // Unsupported PE machine families retain explicit unknown language metadata for later consumers.
                result.architecture.language_id = "unknown:LE:default";
                break;
        }
        result.architecture.compiler_spec_id = "windows";
        result.architecture.architecture_id = result.details.machine;
        result.architecture.pointer_size = image.optional_header().pe32_plus ? 8 : 4;
        result.architecture.code_space = core::AddressSpaceId{"ram"};
        result.architecture.data_space = core::AddressSpaceId{"ram"};
        result.architecture.spaces.push_back(
            core::AddressSpaceDescriptor{core::AddressSpaceId{"ram"}, core::AddressSpaceKind::ram,
                                         static_cast<std::uint32_t>(result.architecture.pointer_size * 8U), 1,
                                         result.architecture.pointer_size, false, false, true});
        architecture_span.attribute("recode.pe.machine", result.details.machine);
        architecture_span.attribute("recode.pe.sleigh_language", result.architecture.language_id);
        architecture_span.attribute("recode.pe.compiler_spec", result.architecture.compiler_spec_id);
        architecture_span.attribute("recode.pe.pointer_width_bytes", static_cast<std::int64_t>(result.architecture.pointer_size));
        architecture_span.result(result.architecture.language_id.starts_with("unknown") ? "unsupported_machine"
                                                                                         : "selected");
        result.status =
            image.is_partial() ? core::contracts::PeParseStatus::partial : core::contracts::PeParseStatus::complete;
        span.attribute("recode.pe.machine", result.details.machine);
        span.attribute("recode.pe.pointer_width_bytes", static_cast<std::int64_t>(result.architecture.pointer_size));
        span.attribute("recode.pe.import_module_count", static_cast<std::int64_t>(image.imports().size()));
        span.attribute("recode.pe.import_symbol_count", static_cast<std::int64_t>(result.imported_symbols.size()));
        span.attribute("recode.pe.export_count", static_cast<std::int64_t>(image.exported_symbols().size()));
        span.attribute("recode.pe.forwarded_export_count", static_cast<std::int64_t>(forwarded_exports));
        span.attribute("recode.pe.relocation_count", static_cast<std::int64_t>(result.relocations.size()));
        span.attribute("recode.pe.region_count", static_cast<std::int64_t>(result.memory_regions.size()));
        span.attribute("recode.pe.entry_point_rva", hex_value(result.details.entry_point_rva));
        span.result("materialized");
        return result;
    }

    /// Renders an address or relative virtual address in a readable stable form.
    /// @param value Unsigned value to render without exposing any file path or payload bytes.
    /// @return A lowercase `0x`-prefixed hexadecimal string.
    [[nodiscard]] static std::string hex_value(std::uint64_t value) {
        std::ostringstream stream;
        stream << "0x" << std::hex << std::nouppercase << value;
        return stream.str();
    }
};

} // namespace recode::services::pe_loader
