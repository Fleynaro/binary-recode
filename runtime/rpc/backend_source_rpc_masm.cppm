// Captures bounded, revision-pinned Listing and generated-source facts for MASM companion publication.
module recode.runtime.rpc.service.backend_source_rpc;

import std;
import recode.observability.telemetry;
import recode.runtime.source_materialization.providers;

namespace recode::runtime::rpc::service {
namespace {

namespace masm = recode::source_materialization::masm;
namespace data_sections = recode::source_materialization::masm::data_sections;
namespace telemetry = recode::observability::telemetry;

/// Identifies placeholder instruction text that cannot be emitted as valid MASM.
[[nodiscard]] bool has_unknown_masm_instruction_text(const core::Instruction& instruction) {
    const auto normalize = [](std::string_view text) {
        const auto first = text.find_first_not_of(" \t\r\n");
        if (first == std::string_view::npos)
            return std::string{};
        text.remove_prefix(first);
        const auto end = text.find_first_of(" \t\r\n");
        auto token = std::string{text.substr(0U, end)};
        std::ranges::transform(token, token.begin(), [](unsigned char character) {
            return static_cast<char>(std::toupper(character));
        });
        return token;
    };
    return normalize(instruction.mnemonic) == "UNKNOWN" || normalize(instruction.assembly) == "UNKNOWN";
}

/// Recovers placeholder Listing text from the exact bytes stored in the project's executable image.
[[nodiscard]] core::Result<core::Instruction> decode_unknown_masm_instruction(
    const source_materialization::ProjectSourceMaterializationQueryProvider& provider,
    const core::Instruction& stored_instruction) {
    const auto& address = stored_instruction.key.address;
    const auto region = provider.memory_region_at(address);
    if (!region)
        return std::unexpected(region.error());
    if (!*region || !(**region).initialized || !(**region).permissions.executable ||
        !(**region).range.contains(address))
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported,
            "An UNKNOWN MASM instruction is not in initialized executable memory."));

    // x86 instructions are at most 15 bytes; stay inside the containing executable region at its end.
    const auto bytes_after_start = (**region).range.end.offset - address.offset;
    const auto read_size = static_cast<std::size_t>(bytes_after_start >= 14U ? 15U : bytes_after_start + 1U);
    const auto image_bytes = provider.read_project_memory(address, read_size);
    if (!image_bytes || image_bytes->size() != read_size)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::projection_failure,
            "Unable to read the executable bytes for an UNKNOWN MASM instruction."));

    const core::ProcessorContext processor_context{{
        {"addrsize", 2U}, {"opsize", 1U}, {"rexprefix", 0U}, {"longMode", 1U}}};
    const auto decoded = provider.decode_instruction(core::contracts::DecodeRequest{
        address, core::Bytes{image_bytes->values()}, processor_context});
    if (!decoded)
        return std::unexpected(decoded.error());
    if (decoded->length == 0U || decoded->length > read_size || decoded->length != decoded->bytes.size() ||
        decoded->assembly.empty() || decoded->mnemonic.empty())
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported,
            "The executable bytes did not decode to a complete MASM instruction."));

    auto recovered = core::materialize_decoded_instruction(*decoded, address);
    if (has_unknown_masm_instruction_text(recovered))
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported,
            "The executable bytes still decode to UNKNOWN MASM instruction text."));
    recovered.provenance = "masm unknown-instruction recovery from original image bytes";
    return recovered;
}

/// Adds address references omitted by Listing for statically addressable decoded memory operands.
[[nodiscard]] core::Result<void> append_decoded_operand_references(
    source_materialization::ProjectSourceMaterializationQueryProvider& provider,
    const core::DecodedInstruction& decoded, const core::Instruction& instruction,
    std::uint64_t preferred_image_base, std::string_view provenance,
    std::vector<core::Reference>& references) {
    for (std::size_t operand_index{}; operand_index < decoded.operands.size(); ++operand_index) {
        const auto& operand = decoded.operands[operand_index];
        std::optional<std::uint64_t> target_offset;
        if (operand.kind == core::OperandKind::address)
            target_offset = operand.value;
        else if (operand.kind == core::OperandKind::memory)
            target_offset = masm::references::parse_static_memory_operand_value(operand.text);
        if (!target_offset || operand_index > std::numeric_limits<std::uint32_t>::max())
            continue;

        core::Address target{instruction.key.address.space, *target_offset};
        if (operand.kind == core::OperandKind::memory && preferred_image_base != 0U) {
            const auto direct_region = provider.memory_region_at(target);
            if (!direct_region)
                return std::unexpected(direct_region.error());
            const bool direct_mapped = *direct_region && (**direct_region).range.contains(target);
            if (!direct_mapped && *target_offset <=
                                       std::numeric_limits<std::uint64_t>::max() - preferred_image_base) {
                const core::Address rva_target{target.space, preferred_image_base + *target_offset};
                const auto rva_region = provider.memory_region_at(rva_target);
                if (!rva_region)
                    return std::unexpected(rva_region.error());
                if (*rva_region && (**rva_region).range.contains(rva_target))
                    target = rva_target;
            }
        }
        if (instruction.flow.target == target)
            continue;

        core::Reference reference;
        reference.source = instruction.key.address;
        reference.target = target;
        reference.operand_index = static_cast<std::uint32_t>(operand_index);
        reference.kind = core::ReferenceKind::data;
        reference.location_name = operand.text;
        reference.provenance = provenance;
        references.push_back(std::move(reference));
    }
    return {};
}

} // namespace

core::Result<detail::AddressTakenCodeTargetListingCapture> detail::capture_address_taken_code_target_listing(
    source_materialization::ProjectSourceMaterializationQueryProvider& provider, const core::Address& address,
    const core::MemoryRegion& region, std::stop_token stop, std::optional<core::Address> end_exclusive,
    std::uint64_t preferred_image_base) {
    if (!region.initialized || !region.permissions.executable || address.space != region.range.start.space ||
        address.offset < region.range.start.offset || address.offset > region.range.end.offset)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "An address-taken MASM code target must lie in initialized executable memory."));

    const auto available = region.range.end.offset - address.offset;
    if (end_exclusive && (end_exclusive->space != address.space || end_exclusive->offset <= address.offset ||
                         end_exclusive->offset - address.offset > masm::capture_limits.code_gap_bytes ||
                         end_exclusive->offset - 1U > region.range.end.offset))
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "A bounded MASM code gap must end within its executable memory region."));

    const auto capture_bytes = end_exclusive ? end_exclusive->offset - address.offset :
        std::min<std::uint64_t>(masm::capture_limits.address_taken_code_target_bytes - 1U, available) + 1U;
    const auto maximum_records = end_exclusive ? masm::capture_limits.code_gap_instructions
                                               : masm::capture_limits.address_taken_code_target_instructions;
    detail::AddressTakenCodeTargetListingCapture capture;
    if (!end_exclusive) {
        core::contracts::ListingQueryRange range;
        range.address_space = address.space;
        range.start_offset = address.offset;
        range.end_offset_inclusive = address.offset + capture_bytes - 1U;
        range.limit = maximum_records;
        range.direction = core::contracts::ListingQueryDirection::forward;
        range.include_instructions_overlapping_start = false;
        const auto listing = provider.listing_range_page(
            range, stop, core::contracts::QueryAccessPattern::sequential_scan);
        if (!listing)
            return std::unexpected(listing.error());
        capture.records = std::move(listing->records);
    }
    const bool listing_starts_at_target = !capture.records.empty() &&
        capture.records.front().instruction.key.address == address;
    if (listing_starts_at_target && masm::address_taken_code_target_listing_has_terminal(capture.records, address))
        return capture;

    capture.missing_listing_start = !listing_starts_at_target;
    const auto code = provider.read_project_memory(address, static_cast<std::size_t>(capture_bytes));
    if (!code || code->size() != capture_bytes) {
        if (end_exclusive)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Unable to read the executable bytes for a bounded MASM code gap."));
        capture.rejected_decode = true;
        capture.decode_failure_address = address;
        capture.decode_failure_reason = "unable_to_read_complete_executable_target_bytes";
        capture.records.clear();
        return capture;
    }

    const core::ProcessorContext processor_context{{
        {"addrsize", 2U}, {"opsize", 1U}, {"rexprefix", 0U}, {"longMode", 1U}}};
    const auto bytes = std::span<const std::uint8_t>{code->values()};
    std::vector<core::contracts::ListingQueryRecord> decoded_records;
    decoded_records.reserve(std::min(maximum_records, bytes.size()));
    const auto record_failure = [&](const core::Address& failure_address,
                                    std::span<const std::uint8_t> probe, std::string reason) {
        capture.rejected_decode = true;
        capture.decode_failure_address = failure_address;
        capture.decode_failure_reason = std::move(reason);
        capture.decode_failure_bytes.clear();
        for (const auto byte : probe)
            capture.decode_failure_bytes += std::format("{:02X}", static_cast<unsigned int>(byte));
    };
    std::size_t offset{};
    while (offset < bytes.size() && decoded_records.size() < maximum_records) {
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::cancelled, "MASM executable range recovery was cancelled."));
        const core::Address instruction_address{address.space, address.offset + offset};
        const auto probe = bytes.subspan(offset, std::min<std::size_t>(15U, bytes.size() - offset));
        const auto decoded = provider.decode_instruction(
            core::contracts::DecodeRequest{instruction_address, core::Bytes{probe}, processor_context});
        if (!decoded) {
            record_failure(instruction_address, probe, decoded.error().message);
            break;
        }
        if (decoded->length == 0U || decoded->length > probe.size() ||
            decoded->length != decoded->bytes.size() ||
            (decoded->assembly.empty() && decoded->mnemonic.empty()) ||
            !std::ranges::equal(decoded->bytes, probe.first(decoded->length))) {
            const auto reason = decoded->length == 0U ? "decoder_returned_zero_length"
                : decoded->length > probe.size() ? "decoded_length_exceeds_probe"
                : decoded->length != decoded->bytes.size() ? "decoded_byte_count_mismatch"
                : (decoded->assembly.empty() && decoded->mnemonic.empty()) ? "decoded_text_is_empty"
                : "decoded_bytes_disagree_with_image";
            record_failure(instruction_address, probe, reason);
            break;
        }

        auto instruction = core::materialize_decoded_instruction(*decoded, instruction_address);
        const auto decoded_references = append_decoded_operand_references(
            provider, *decoded, instruction, preferred_image_base,
            end_exclusive ? "masm bounded code-gap SLEIGH decode" : "masm address-taken code SLEIGH decode",
            capture.decoded_operand_references);
        if (!decoded_references)
            return std::unexpected(decoded_references.error());
        core::contracts::ListingQueryRecord record;
        record.instruction = std::move(instruction);
        decoded_records.push_back(std::move(record));
        offset += decoded->length;
        if (!end_exclusive && masm::classify_address_taken_code_target_flow(
                decoded->flow.kind, decoded->flow.target.has_value(), decoded->flow.has_fallthrough,
                decoded->mnemonic) != masm::AddressTakenCodeTargetFlowDisposition::continue_fallthrough)
            break;
    }

    if (end_exclusive) {
        if (offset != bytes.size() && !capture.rejected_decode)
            record_failure({address.space, address.offset + offset},
                           bytes.subspan(offset, std::min<std::size_t>(15U, bytes.size() - offset)),
                           "bounded_gap_instruction_limit_reached");
        capture.records = std::move(decoded_records);
        capture.decoded = offset == bytes.size() && !capture.rejected_decode;
        return capture;
    }

    const auto& first_unowned_listing = capture.records.empty()
        ? std::optional<core::Address>{}
        : std::optional<core::Address>{capture.records.front().instruction.key.address};
    const auto last_decoded = decoded_records.empty() ? decoded_records.end() : std::prev(decoded_records.end());
    const bool overlaps_listing = !decoded_records.empty() && first_unowned_listing &&
        last_decoded->instruction.key.address.offset <=
            std::numeric_limits<std::uint64_t>::max() - last_decoded->instruction.length &&
        last_decoded->instruction.key.address.offset + last_decoded->instruction.length >
            first_unowned_listing->offset;
    const bool matched_existing_listing_prefix = overlaps_listing && first_unowned_listing == address &&
        masm::address_taken_code_target_listing_matches_decoded_prefix(capture.records, decoded_records, address);
    if (decoded_records.empty() || (overlaps_listing && !matched_existing_listing_prefix)) {
        capture.rejected_decode = true;
        if (capture.decode_failure_reason.empty()) {
            capture.decode_failure_address = decoded_records.empty()
                ? std::optional<core::Address>{address}
                : std::optional<core::Address>{decoded_records.back().instruction.key.address};
            capture.decode_failure_reason = decoded_records.empty()
                ? "no_instruction_decoded_from_image_bytes"
                : "decoded_body_overlaps_listing_with_different_bytes";
        }
        capture.decoded_operand_references.clear();
        capture.records.clear();
        return capture;
    }
    capture.records = std::move(decoded_records);
    capture.decoded = masm::address_taken_code_target_listing_has_terminal(capture.records, address);
    capture.rejected_decode = !capture.decoded;
    capture.matched_existing_listing_prefix = matched_existing_listing_prefix;
    if (capture.rejected_decode && capture.decode_failure_reason.empty()) {
        capture.decode_failure_address = capture.records.empty()
            ? std::optional<core::Address>{address}
            : std::optional<core::Address>{capture.records.back().instruction.key.address};
        capture.decode_failure_reason = "address_taken_target_instruction_limit_reached_without_terminal_flow";
    }
    return capture;
}

void BackendSourceRpcService::publish_masm_companion(const core::SourceMaterializedFile& source_file,
                                                      bool schedule_missing_dependencies) const {
    if (source_file.file_kind != core::GeneratedSourceFileKind::implementation ||
        std::filesystem::path{source_file.relative_path}.extension() != ".cpp")
        return;

    auto companion_path = std::filesystem::path{source_file.relative_path};
    companion_path.replace_extension(".asm");
    if (!context_.project_state.facade)
        throw RpcError{-32001, "A project must be open before publishing a MASM companion."};
    const recode::runtime::source_materialization::ProjectGeneratedArtifactProvider artifact_provider{
        context_.project_state.descriptor.rootPath};
    const auto remove_companion = [&] {
        static_cast<void>(artifact_provider.remove(companion_path.generic_string()));
    };

    const auto live_query = context_.project_state.facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "Unable to pin the generated source layout for its MASM companion."};
    source_materialization::ProjectSourceMaterializationQueryProvider project_provider{query, context_.project_state.facade};
    const auto selection = project_provider.select_masm_file_layout(
        source_file.file_id, source_file.relative_path, masm::capture_limits.functions);
    if (!selection)
        throw RpcError{-32001, "Unable to select the source layout for its MASM companion: " +
                                   selection.error().message};
    if (!selection->has_value()) {
        remove_companion();
        return;
    }
    const auto& function_ids = selection->value().function_ids;
    std::vector<std::string> definition_global_ids;
    for (const auto& member : selection->value().layout.members)
        if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
            member.role == core::GeneratedSourceEntityRole::definition)
            definition_global_ids.push_back(member.entity_id);
    std::ranges::sort(definition_global_ids);
    definition_global_ids.erase(std::unique(definition_global_ids.begin(), definition_global_ids.end()),
                                definition_global_ids.end());

    // Data-section artifacts own initialized non-executable globals. Globals backed by executable PE regions are
    // not part of those artifacts, so their defining MASM companion must provide the COFF symbol and bytes.
    // Extend such a label to the next address-bearing boundary when the declared scalar size is only a start label
    // for an indexed table (a common representation for switch dispatch data).
    const auto capture_executable_global_definitions = [&]() {
        telemetry::Span span{"source.file.masm.global_definition_capture", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        constexpr std::size_t maximum_memory_region_range_page_size{512U};
        span.attribute("recode.source.masm.path", source_file.relative_path);
        span.attribute("recode.source.masm.global_definition_candidate_count",
                       static_cast<std::int64_t>(definition_global_ids.size()));
        std::vector<masm::GlobalDefinition> definitions;
        if (definition_global_ids.empty()) {
            span.result("no_global_definitions");
            return definitions;
        }

        std::map<std::string, GeneratedGlobalSymbol, std::less<>> globals_by_id;
        for (std::size_t offset{}; offset < definition_global_ids.size();
             offset += core::contracts::maximum_project_model_symbol_descriptor_lookup_count) {
            const auto count = std::min(core::contracts::maximum_project_model_symbol_descriptor_lookup_count,
                                        definition_global_ids.size() - offset);
            auto globals = project_global_symbols_by_identity(
                query, std::span<const std::string>{definition_global_ids}.subspan(offset, count));
            apply_global_symbol_overlays(globals);
            globals_by_id.insert(std::make_move_iterator(globals.begin()),
                                 std::make_move_iterator(globals.end()));
        }

        struct CapturedGlobal final {
            std::string id;
            GeneratedGlobalSymbol symbol;
            core::Address address;
            core::MemoryRegion region;
        };
        std::vector<CapturedGlobal> candidates;
        candidates.reserve(globals_by_id.size());
        std::vector<core::Address> addresses;
        addresses.reserve(globals_by_id.size());
        for (const auto& id : definition_global_ids) {
            const auto symbol = globals_by_id.find(id);
            if (symbol == globals_by_id.end() || symbol->second.space.empty())
                continue;
            const core::Address address{core::AddressSpaceId{symbol->second.space}, symbol->second.address};
            addresses.push_back(address);
        }
        std::map<core::AddressSpaceId, std::vector<core::Address>> addresses_by_space;
        for (const auto& address : addresses)
            addresses_by_space[address.space].push_back(address);
        std::map<core::Address, core::MemoryRegion> regions_by_address;
        for (const auto& [space, space_addresses] : addresses_by_space) {
            const auto [first, last] = std::ranges::minmax_element(space_addresses);
            const auto regions = project_provider.memory_regions_in_range(
                core::AddressRange{*first, *last}, maximum_memory_region_range_page_size);
            if (!regions)
                throw RpcError{-32001, "Unable to resolve generated global memory regions for MASM: " +
                                           regions.error().message};
            for (const auto& address : space_addresses) {
                const auto found = std::ranges::find_if(*regions, [&](const core::MemoryRegion& region) {
                    return region.range.contains(address);
                });
                if (found != regions->end())
                    regions_by_address.emplace(address, *found);
            }
            static_cast<void>(space);
        }
        for (const auto& id : definition_global_ids) {
            const auto symbol = globals_by_id.find(id);
            if (symbol == globals_by_id.end() || symbol->second.space.empty())
                continue;
            const core::Address address{core::AddressSpaceId{symbol->second.space}, symbol->second.address};
            const auto region = regions_by_address.find(address);
            if (region != regions_by_address.end() && region->second.permissions.executable)
                candidates.push_back({id, symbol->second, address, region->second});
        }
        span.attribute("recode.source.masm.executable_global_candidate_count",
                       static_cast<std::int64_t>(candidates.size()));
        if (candidates.empty()) {
            span.result("globals_owned_by_data_sections");
            return definitions;
        }

        std::map<std::string, core::SourceMaterializationGlobalLinkage, std::less<>> linkages_by_id;
        constexpr std::size_t linkage_batch_size{500U};
        std::vector<std::string> executable_global_ids;
        executable_global_ids.reserve(candidates.size());
        for (const auto& candidate : candidates)
            executable_global_ids.push_back(candidate.id);
        std::ranges::sort(executable_global_ids);
        executable_global_ids.erase(std::unique(executable_global_ids.begin(), executable_global_ids.end()),
                                    executable_global_ids.end());
        for (std::size_t offset{}; offset < executable_global_ids.size(); offset += linkage_batch_size) {
            const auto count = std::min(linkage_batch_size, executable_global_ids.size() - offset);
            const auto linkages = project_provider.source_global_linkages(
                std::span<const std::string>{executable_global_ids}.subspan(offset, count));
            if (!linkages)
                throw RpcError{-32001, "Unable to resolve executable global linker identities for MASM: " +
                                           linkages.error().message};
            for (const auto& linkage : *linkages) {
                if (linkage.link_name.empty() || !masm::valid_msvc_link_name(linkage.link_name))
                    throw RpcError{-32001, "Executable global has no valid generated MASM linker identity: " +
                                               linkage.global_id + ": " + linkage.diagnostic};
                linkages_by_id.emplace(linkage.global_id, linkage);
            }
        }

        std::map<core::Address, std::uint64_t> minimum_extents_by_address;
        for (const auto& candidate : candidates)
            minimum_extents_by_address[candidate.address] = std::max<std::uint64_t>(
                minimum_extents_by_address[candidate.address], std::max<std::uint32_t>(1U, candidate.symbol.size));
        std::map<core::Address, std::vector<std::uint8_t>> bytes_by_address;
        std::map<core::Address, std::uint64_t> section_end_by_start;
        std::size_t captured_byte_count{};
        constexpr std::size_t maximum_global_definition_bytes{16U * 1024U * 1024U};
        std::size_t extended_extent_count{};
        for (const auto& [address, minimum_extent] : minimum_extents_by_address) {
            const auto region_entry = regions_by_address.find(address);
            if (region_entry == regions_by_address.end() || !region_entry->second.initialized ||
                !region_entry->second.permissions.readable || !region_entry->second.permissions.executable)
                throw RpcError{-32001, "An executable MASM global is outside initialized readable image storage: " +
                                           address.space.name() + ":0x" + std::format("{:x}", address.offset)};
            const auto& region = region_entry->second;
            auto section_end = region.range.end.offset;
            if (const auto cached = section_end_by_start.find(region.range.start);
                cached != section_end_by_start.end()) {
                section_end = cached->second;
            } else {
                // GZF may represent one PE section as adjacent memory regions. Extend the available section
                // boundary over only contiguous, same-named executable regions.
                auto cursor = section_end;
                for (std::size_t adjacent{}; adjacent < 16U && cursor != std::numeric_limits<std::uint64_t>::max();
                     ++adjacent) {
                    const core::Address next{address.space, cursor + 1U};
                    const auto next_regions =
                        project_provider.memory_regions_in_range(core::AddressRange{next, next}, 8U);
                    if (!next_regions)
                        throw RpcError{-32001, "Unable to inspect an adjacent executable MASM region: " +
                                                   next_regions.error().message};
                    const auto next_region =
                        std::ranges::find_if(*next_regions, [&](const core::MemoryRegion& candidate) {
                            return candidate.range.contains(next) && candidate.name == region.name &&
                                   candidate.initialized && candidate.permissions.readable &&
                                   candidate.permissions.executable;
                        });
                    if (next_region == next_regions->end())
                        break;
                    cursor = next_region->range.end.offset;
                    section_end = cursor;
                }
                section_end_by_start.emplace(region.range.start, section_end);
            }
            if (address.offset > section_end || minimum_extent - 1U > section_end - address.offset)
                throw RpcError{-32001, "Executable global extent exceeds its mapped region at " +
                                           address.space.name() + ":0x" + std::format("{:x}", address.offset)};
            auto extent = minimum_extent;
            const auto available = section_end - address.offset + 1U;
            const auto next_offset = address.offset + extent;
            if (next_offset > address.offset && next_offset <= section_end) {
                const core::Address next{address.space, next_offset};
                std::optional<std::uint64_t> next_boundary;
                using AddressKind = core::contracts::ProjectModelAddressPageKind;
                const auto bound_from_symbols = [&](AddressKind kind) {
                    const auto page = project_provider.project_model_address_cursor_page({kind, next, {}, 1U});
                    if (!page)
                        throw RpcError{-32001, "Unable to resolve the next MASM global data boundary: " +
                                                   page.error().message};
                    if (kind == AddressKind::symbols) {
                        for (const auto& symbol : std::get<std::vector<core::Symbol>>(page->rows))
                            if (symbol.address && symbol.address->space == address.space &&
                                symbol.address->offset >= next_offset && symbol.address->offset <= section_end)
                                next_boundary = std::min(next_boundary.value_or(symbol.address->offset),
                                                         symbol.address->offset);
                    } else if (kind == AddressKind::function_entries) {
                        for (const auto& function : std::get<std::vector<core::FunctionSnapshot>>(page->rows))
                            if (function.key.entry.space == address.space &&
                                function.key.entry.offset >= next_offset && function.key.entry.offset <= section_end)
                                next_boundary = std::min(next_boundary.value_or(function.key.entry.offset),
                                                         function.key.entry.offset);
                    }
                };
                bound_from_symbols(AddressKind::symbols);
                bound_from_symbols(AddressKind::function_entries);
                for (const auto& candidate : candidates)
                    if (candidate.address.space == address.space && candidate.address.offset > address.offset)
                        next_boundary = std::min(next_boundary.value_or(candidate.address.offset),
                                                 candidate.address.offset);
                constexpr std::uint64_t maximum_inferred_global_extent{1024U * 1024U};
                if (next_boundary && *next_boundary > next_offset) {
                    const auto inferred = std::min<std::uint64_t>(*next_boundary - address.offset,
                                                                  maximum_inferred_global_extent);
                    if (inferred > extent) {
                        extent = inferred;
                        ++extended_extent_count;
                    }
                }
            }
            extent = std::min<std::uint64_t>(extent, available);
            if (extent > maximum_global_definition_bytes - captured_byte_count)
                throw RpcError{-32001, "Executable MASM global snapshots exceed the per-file byte budget."};
            const auto bytes = project_provider.read_project_memory(address, static_cast<std::size_t>(extent));
            if (!bytes || bytes->size() != extent)
                throw RpcError{-32001, "Unable to read executable global initializer bytes at " +
                                           address.space.name() + ":0x" + std::format("{:x}", address.offset)};
            bytes_by_address.emplace(address, bytes->values());
            captured_byte_count += static_cast<std::size_t>(extent);
        }

        definitions.reserve(candidates.size());
        for (const auto& candidate : candidates) {
            const auto linkage = linkages_by_id.find(candidate.id);
            const auto bytes = bytes_by_address.find(candidate.address);
            if (linkage == linkages_by_id.end() || bytes == bytes_by_address.end())
                throw RpcError{-32001, "Executable MASM global definition metadata is incomplete for " + candidate.id};
            const auto alignment = static_cast<std::uint32_t>(std::bit_floor(
                std::min<std::size_t>(16U, bytes->second.size())));
            definitions.push_back({candidate.address, linkage->second.link_name, bytes->second,
                                   std::max(1U, alignment), candidate.region.permissions.writable});
        }
        span.attribute("recode.source.masm.global_definition_count", static_cast<std::int64_t>(definitions.size()));
        span.attribute("recode.source.masm.global_definition_bytes", static_cast<std::int64_t>(captured_byte_count));
        span.attribute("recode.source.masm.global_definition_extended_extent_count",
                       static_cast<std::int64_t>(extended_extent_count));
        span.result("executable_global_definitions_captured");
        return definitions;
    };
    // Remove an older generation before capture so a failed regeneration cannot leave a stale sidecar selected by
    // materialized_sources.json.
    remove_companion();
    auto global_definitions = capture_executable_global_definitions();
    if (target_pointer_size() != 8U)
        throw RpcError{-32001, "MSVC MASM materialization currently supports only x64 implementation files."};

    if (function_ids.empty()) {
        // Global-only translation units still own executable-section linker symbols in an assembly-only build.
        masm::Input empty_input;
        empty_input.implementation_relative_path = source_file.relative_path;
        empty_input.preferred_image_base = context_.query_state.preferred_image_base;
        empty_input.non_strict_errors = context_.masm_non_strict_errors;
        empty_input.global_definitions = std::move(global_definitions);
        const auto empty_output = masm::MaterializationService{}.materialize(empty_input);
        if (!empty_output)
            throw RpcError{-32001, "Unable to render empty MASM companion: " + empty_output.error().message};
        const auto published = artifact_provider.publish(companion_path.generic_string(), empty_output->content);
        if (!published)
            throw RpcError{-32001, "Unable to publish the MASM companion: " + published.error().message};
        return;
    }

    auto selected_functions = project_provider.load_masm_functions(function_ids);
    if (!selected_functions)
        throw RpcError{-32001, "Unable to resolve MASM function members: " +
                                   selected_functions.error().message};
    auto functions = std::move(*selected_functions);

    auto function_linkages = source_file.function_linkages;
    if (function_linkages.empty() && !source_file.assembly_only) {
        const auto persisted = project_provider.source_file_function_linkages(source_file.source_identity);
        if (!persisted)
            throw RpcError{-32001, "Unable to read generated function linker metadata: " + persisted.error().message};
        function_linkages = *persisted;
    }
    if (source_file.assembly_only) {
        // No C++ source or ABI declaration is emitted in this mode. Use deterministic private procedure labels
        // derived from analyzed function entry addresses so references remain local to each assembly object.
        function_linkages.reserve(functions.size());
        for (const auto& function : functions)
            function_linkages.push_back({function.key.entity.value(), {},
                                         masm::local_function_link_name(function.key.entry, "function-asm"), false, {}});
    }
    telemetry::Span masm_span{"source.file.masm", telemetry::current_operation_id(),
                              telemetry::SpanKind::internal, "source"};
    masm_span.attribute("recode.source.masm.path", source_file.relative_path);
    std::optional<telemetry::Span> capture_span{std::in_place, "source.file.masm.capture",
                                                telemetry::current_operation_id(),
                                                telemetry::SpanKind::internal, "source"};
    capture_span->attribute("recode.source.masm.path", source_file.relative_path);
    masm::Input input;
    input.implementation_relative_path = source_file.relative_path;
    input.preferred_image_base = context_.query_state.preferred_image_base;
    input.non_strict_errors = context_.masm_non_strict_errors;
    input.global_definitions = std::move(global_definitions);
    std::map<core::Address, std::vector<core::Reference>> references_by_address;
    std::vector<core::Address> reference_addresses;
    masm::InstructionLocationIndex instruction_locations;
    std::size_t instruction_count{};
    std::size_t instruction_bytes{};
    const auto source_text_context = generated_source_text_context(query, {}, false, false);
    const auto function_name = [&](const core::FunctionSnapshot& function) {
        auto effective_name = function.name;
        if (const auto rename = context_.source_state.function_renames.find(function.key.entity.value());
            rename != context_.source_state.function_renames.end())
            effective_name = rename->second.second;
        return source::TypeRendering::source_qualified_function_name(
            effective_name, function.namespace_name, source_text_context.source_namespace_name);
    };
    std::optional<telemetry::Span> instruction_capture_span{std::in_place,
        "source.file.masm.instruction_capture", telemetry::current_operation_id(),
        telemetry::SpanKind::internal, "source"};
    instruction_capture_span->attribute("recode.source.masm.path", source_file.relative_path);
    const masm::MaterializationService materialization_service;
    std::size_t unknown_instruction_count{};
    std::size_t unknown_instruction_redecoded_count{};
    std::size_t unknown_instruction_redecode_failure_count{};
    std::size_t unknown_instruction_event_count{};
    input.functions.reserve(functions.size());
    for (const auto& function : functions) {
        masm::Function masm_function;
        masm_function.entity_id = function.key.entity.value();
        masm_function.display_name = function_name(function);
        // Snapshot ranges are inclusive. Preserve each exclusive end identity separately so cold
        // or split code ranges never inherit a stale offset from the hot function entry.
        for (const auto& range : function.body.ranges()) {
            masm_function.code_start_boundaries.push_back(range.start);
            if (range.end.offset != std::numeric_limits<std::uint64_t>::max())
                masm_function.code_end_boundaries.push_back({range.end.space, range.end.offset + 1U});
        }
        input.functions.push_back(std::move(masm_function));
    }

    const auto listing_capture = project_provider.capture_function_listing(
        functions, masm::capture_limits.instructions, masm::capture_limits.instruction_bytes,
        [&](std::size_t function_index, const core::FunctionSnapshot&,
            const core::contracts::ListingQueryRecord& record) -> core::Result<void> {
            const auto* effective_record = std::addressof(record);
            std::optional<core::contracts::ListingQueryRecord> recovered_record;
            if (has_unknown_masm_instruction_text(record.instruction)) {
                ++unknown_instruction_count;
                const auto decoded = decode_unknown_masm_instruction(project_provider, record.instruction);
                const auto& address = record.instruction.key.address;
                const auto address_text = std::format("{}:0x{:x}", address.space.name(), address.offset);
                if (!decoded) {
                    ++unknown_instruction_redecode_failure_count;
                    const auto message = "Unable to recover UNKNOWN MASM instruction at " + address_text +
                                         " from project image bytes: " + decoded.error().message;
                    if (unknown_instruction_event_count < masm::capture_limits.diagnostic_events) {
                        const std::array fields{
                            telemetry::Field{"recode.source.masm.address", address_text},
                            telemetry::Field{"recode.source.masm.original_instruction_bytes",
                                             static_cast<std::int64_t>(record.instruction.bytes.size())},
                            telemetry::Field{"recode.error.message", decoded.error().message}};
                        instruction_capture_span->event("unknown_instruction_redecode_failed", fields);
                        ++unknown_instruction_event_count;
                    }
                    instruction_capture_span->attribute(
                        "recode.source.masm.unknown_instruction_count",
                        static_cast<std::int64_t>(unknown_instruction_count));
                    instruction_capture_span->attribute(
                        "recode.source.masm.unknown_instruction_redecoded_count",
                        static_cast<std::int64_t>(unknown_instruction_redecoded_count));
                    instruction_capture_span->attribute(
                        "recode.source.masm.unknown_instruction_redecode_failure_count",
                        static_cast<std::int64_t>(unknown_instruction_redecode_failure_count));
                    instruction_capture_span->fail(
                        core::Error::make(core::DiagnosticCode::unsupported, message),
                        "unknown_instruction_redecode_failed");
                    return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported, message));
                }

                recovered_record.emplace(record);
                recovered_record->instruction = *decoded;
                effective_record = std::addressof(*recovered_record);
                ++unknown_instruction_redecoded_count;
                if (unknown_instruction_event_count < masm::capture_limits.diagnostic_events) {
                    const std::array fields{
                        telemetry::Field{"recode.source.masm.address", address_text},
                        telemetry::Field{"recode.source.masm.original_instruction_bytes",
                                         static_cast<std::int64_t>(record.instruction.bytes.size())},
                        telemetry::Field{"recode.source.masm.recovered_instruction_bytes",
                                         static_cast<std::int64_t>(decoded->bytes.size())},
                        telemetry::Field{"recode.source.masm.recovered_mnemonic", decoded->mnemonic}};
                    instruction_capture_span->event("unknown_instruction_redecoded", fields);
                    ++unknown_instruction_event_count;
                }
            }
            return materialization_service.append_listing_instruction(
                input, functions, function_index, *effective_record, instruction_locations, reference_addresses);
        });
    if (!listing_capture)
        throw RpcError{-32001, "Unable to capture bounded MASM function instructions: " +
                                   listing_capture.error().message};
    instruction_count = listing_capture->instruction_count;
    instruction_bytes = listing_capture->instruction_byte_count;
    std::ranges::sort(reference_addresses);
    reference_addresses.erase(std::unique(reference_addresses.begin(), reference_addresses.end()),
                              reference_addresses.end());
    const auto initially_captured_reference_addresses = reference_addresses;
    const auto initial_reference_capture = recode::runtime::source_materialization::capture_masm_references(
        query, initially_captured_reference_addresses, source_file.relative_path);
    if (!initial_reference_capture)
        throw RpcError{-32001, "Unable to capture bounded MASM references: " +
                                   initial_reference_capture.error().message};
    references_by_address = initial_reference_capture->references_by_address;
    auto reference_target_ids = initial_reference_capture->target_entity_ids;
    // Capture mapped-region facts for already-listed operands before gap decoding. Guarded byte lookup
    // tables can occupy executable gaps, so their bounded reference evidence must be available before
    // the instruction decoder tries to interpret table bytes as code.
    std::vector<core::MemoryRegion> section_region_catalog;
    const auto capture_regions = [&](std::span<const core::Address> addresses) {
        std::map<core::AddressSpaceId, std::vector<core::Address>> by_space;
        for (const auto& address : addresses)
            by_space[address.space].push_back(address);
        std::map<core::Address, core::MemoryRegion> mapped;
        for (const auto& [space, selected_addresses] : by_space) {
            const auto [first, last] = std::ranges::minmax_element(selected_addresses);
            const auto regions = project_provider.memory_regions_in_range(core::AddressRange{*first, *last}, 512U);
            if (!regions)
                throw RpcError{-32001, "Unable to resolve MASM reference memory regions: " + regions.error().message};
            for (const auto& region : *regions)
                if (std::ranges::none_of(section_region_catalog, [&](const core::MemoryRegion& captured) {
                        return captured.id == region.id;
                    }))
                    section_region_catalog.push_back(region);
            for (const auto& address : selected_addresses) {
                const auto selected = std::ranges::find_if(*regions, [&](const core::MemoryRegion& region) {
                    return region.range.contains(address);
                });
                if (selected != regions->end())
                    mapped.emplace(address, *selected);
            }
            static_cast<void>(space);
        }
        return mapped;
    };
    std::vector<core::Address> initial_reference_target_addresses;
    for (const auto& [source, references] : references_by_address) {
        static_cast<void>(source);
        for (const auto& reference : references)
            if (reference.target)
                initial_reference_target_addresses.push_back(*reference.target);
    }
    std::ranges::sort(initial_reference_target_addresses);
    initial_reference_target_addresses.erase(
        std::unique(initial_reference_target_addresses.begin(), initial_reference_target_addresses.end()),
        initial_reference_target_addresses.end());
    auto target_memory_regions = capture_regions(initial_reference_target_addresses);
    // Runtime-function intervals are authoritative code extents and may include alignment
    // bytes outside the Listing body. Capture them before gap recovery so those bytes are
    // decoded and emitted instead of rejecting otherwise complete functions.
    const auto unwind_layout = detail::capture_masm_unwind_layout_constraints(project_provider, input, functions);
    if (!unwind_layout)
        throw RpcError{-32001, "Unable to capture MASM unwind layout: " + unwind_layout.error().message};
    std::vector<core::Reference> recovered_layout_references;
    std::size_t layout_gap_byte_count{};
    std::size_t layout_gap_instruction_count{};
    std::size_t layout_gap_event_count{};
    std::size_t layout_inline_data_byte_count{};
    std::size_t layout_inline_data_range_count{};
    std::optional<telemetry::Span> layout_span{std::in_place,
        "source.file.masm.instruction_layout_recovery", telemetry::current_operation_id(),
        telemetry::SpanKind::internal, "source"};
    layout_span->attribute("recode.source.masm.path", source_file.relative_path);
    auto instruction_gaps = materialization_service.find_instruction_gaps(input, functions);
    std::vector<masm::InstructionGap> normalized_gaps;
    for (const auto& gap : instruction_gaps) {
        if (!normalized_gaps.empty() && normalized_gaps.back().function_index == gap.function_index &&
            normalized_gaps.back().start.space == gap.start.space &&
            gap.start.offset <= normalized_gaps.back().end_exclusive.offset) {
            normalized_gaps.back().end_exclusive.offset =
                std::max(normalized_gaps.back().end_exclusive.offset, gap.end_exclusive.offset);
        } else {
            normalized_gaps.push_back(gap);
        }
    }
    instruction_gaps = std::move(normalized_gaps);
    const auto guarded_executable_read_ranges = masm::detect_guarded_executable_read_ranges(
        input, instruction_locations, references_by_address, target_memory_regions);
    std::size_t inline_guarded_read_range_count{};
    std::size_t inline_guarded_read_byte_count{};
    layout_span->attribute("recode.source.masm.gap_candidate_count",
                           static_cast<std::int64_t>(instruction_gaps.size()));
    layout_span->attribute("recode.source.masm.guarded_executable_read_candidate_count",
                           static_cast<std::int64_t>(guarded_executable_read_ranges.size()));
    struct ProvenInlineSwitchTable final {
        std::size_t function_index{};
        core::Address start;
        std::uint64_t end_exclusive{};
    };
    std::vector<ProvenInlineSwitchTable> proven_inline_switch_tables;
    std::set<std::tuple<std::size_t, core::Address, std::uint64_t>> inline_switch_table_identities;
    std::size_t inline_switch_table_candidate_count{};
    std::size_t inline_switch_table_byte_count{};
    std::size_t inline_switch_table_event_count{};
    std::size_t inline_switch_table_discovery_count{};
    std::size_t inline_switch_table_discovery_scan_count{};
    std::size_t inline_switch_table_slot_resolution_count{};
    std::size_t inline_switch_table_dispatch_edge_count{};
    std::size_t inline_switch_table_gap_probe_target_count{};
    std::size_t inline_switch_table_gap_probe_instruction_count{};
    std::size_t inline_switch_table_gap_probe_candidate_count{};
    std::size_t inline_switch_table_gap_probe_event_count{};
    std::set<std::pair<std::size_t, core::Address>> probed_instruction_addresses;
    std::size_t probed_instruction_bytes{};
    std::set<core::Address> attempted_dispatch_target_probes;
    bool dispatch_target_gap_probe_pass_completed{};
    const auto fail_layout_recovery = [&](std::string message) -> void {
        layout_span->attribute("recode.source.masm.gap_recovered_count",
                               static_cast<std::int64_t>(layout_gap_event_count));
        layout_span->attribute("recode.source.masm.gap_recovered_bytes",
                               static_cast<std::int64_t>(layout_gap_byte_count));
        layout_span->attribute("recode.source.masm.gap_recovered_instruction_count",
                               static_cast<std::int64_t>(layout_gap_instruction_count));
        layout_span->attribute("recode.source.masm.inline_data_range_count",
                               static_cast<std::int64_t>(layout_inline_data_range_count));
        layout_span->attribute("recode.source.masm.inline_data_bytes",
                               static_cast<std::int64_t>(layout_inline_data_byte_count));
        layout_span->attribute("recode.source.masm.guarded_executable_read_candidate_count",
                               static_cast<std::int64_t>(guarded_executable_read_ranges.size()));
        layout_span->attribute("recode.source.masm.guarded_executable_read_inline_count",
                               static_cast<std::int64_t>(inline_guarded_read_range_count));
        layout_span->attribute("recode.source.masm.guarded_executable_read_inline_bytes",
                               static_cast<std::int64_t>(inline_guarded_read_byte_count));
        layout_span->attribute("recode.source.masm.inline_switch_table_count",
                               static_cast<std::int64_t>(inline_switch_table_candidate_count));
        layout_span->attribute("recode.source.masm.inline_switch_table_bytes",
                               static_cast<std::int64_t>(inline_switch_table_byte_count));
        layout_span->attribute("recode.source.masm.inline_switch_table_discovery_count",
                               static_cast<std::int64_t>(inline_switch_table_discovery_count));
        layout_span->attribute("recode.source.masm.inline_switch_table_discovery_scan_count",
                               static_cast<std::int64_t>(inline_switch_table_discovery_scan_count));
        layout_span->attribute("recode.source.masm.inline_switch_table_slot_resolution_count",
                               static_cast<std::int64_t>(inline_switch_table_slot_resolution_count));
        layout_span->attribute("recode.source.masm.inline_switch_table_dispatch_edge_count",
                               static_cast<std::int64_t>(inline_switch_table_dispatch_edge_count));
        layout_span->attribute("recode.source.masm.inline_switch_table_gap_probe_target_count",
                               static_cast<std::int64_t>(inline_switch_table_gap_probe_target_count));
        layout_span->attribute("recode.source.masm.inline_switch_table_gap_probe_instruction_count",
                               static_cast<std::int64_t>(inline_switch_table_gap_probe_instruction_count));
        layout_span->attribute("recode.source.masm.inline_switch_table_gap_probe_candidate_count",
                               static_cast<std::int64_t>(inline_switch_table_gap_probe_candidate_count));
        layout_span->fail(core::Error::make(core::DiagnosticCode::unsupported, message),
                          "instruction_layout_gap_recovery_failed");
        throw RpcError{-32001, std::move(message)};
    };
    if (!instruction_gaps.empty()) {
        std::set<masm::SwitchTableDispatchIdentity> discovered_dispatches;
        auto switch_candidates = materialization_service.discover_unseen_switch_table_dispatches(
            input, instruction_locations, references_by_address, discovered_dispatches);
        std::set<core::Address> table_starts;
        while (!switch_candidates.empty() || !dispatch_target_gap_probe_pass_completed) {
            ++inline_switch_table_discovery_scan_count;
            if (switch_candidates.size() > masm::capture_limits.instructions -
                                               std::min(inline_switch_table_discovery_count,
                                                        masm::capture_limits.instructions))
                throw RpcError{-32001,
                    "Nested inline MASM switch-table discovery exceeded its bounded instruction budget."};
            inline_switch_table_discovery_count += switch_candidates.size();
            for (const auto& candidate : switch_candidates)
                table_starts.emplace(candidate.table);

            bool discovered_dispatch_edges{};
            for (const auto& candidate : switch_candidates) {
                if (candidate.function_index >= input.functions.size() ||
                    candidate.function_index >= functions.size())
                    continue;
                const auto region = project_provider.memory_region_at(candidate.table);
                if (!region || !*region || !(**region).initialized || !(**region).permissions.readable ||
                    !(**region).range.contains(candidate.table))
                    continue;
                const auto bytes_after_table = (**region).range.end.offset - candidate.table.offset;
                const auto available_bytes = static_cast<std::size_t>(
                    std::min<std::uint64_t>(bytes_after_table, 256U * sizeof(std::uint32_t) - 1U) + 1U);
                std::optional<std::size_t> next_table_distance;
                if (const auto next = table_starts.upper_bound(candidate.table);
                    next != table_starts.end() && next->space == candidate.table.space)
                    next_table_distance = static_cast<std::size_t>(next->offset - candidate.table.offset);
                std::optional<std::size_t> symbol_boundary_distance;
                if (!candidate.slot_count && available_bytes > 1U &&
                    candidate.table.offset < std::numeric_limits<std::uint64_t>::max()) {
                    const core::Address next{candidate.table.space, candidate.table.offset + 1U};
                    const auto symbols = project_provider.project_model_address_cursor_page(
                        {core::contracts::ProjectModelAddressPageKind::symbols, next, {}, 1U});
                    if (symbols)
                        for (const auto& symbol : std::get<std::vector<core::Symbol>>(symbols->rows))
                            if (symbol.address && symbol.address->space == candidate.table.space &&
                                symbol.address->offset > candidate.table.offset)
                                symbol_boundary_distance = static_cast<std::size_t>(
                                    symbol.address->offset - candidate.table.offset);
                }
                const auto capture_extent = materialization_service.switch_table_capture_extent(
                    candidate, available_bytes, next_table_distance, symbol_boundary_distance);
                if (!capture_extent)
                    continue;
                const auto bytes = project_provider.read_project_memory(candidate.table, *capture_extent);
                if (!bytes || bytes->values().size() != *capture_extent)
                    continue;
                const auto slots = materialization_service.resolve_switch_table_slots(
                    input, functions, candidate, bytes->values(), instruction_locations);
                if (!slots || !*slots || (**slots).slots.empty())
                    continue;
                ++inline_switch_table_slot_resolution_count;

                // Validated table slots are control-flow evidence. Feed them back into bounded
                // discovery so switches reached through an indirect case are found before gap
                // recovery tries to decode their adjacent inline tables as instructions.
                if (candidate.dispatch) {
                    auto& targets = input.verified_dispatch_targets[*candidate.dispatch];
                    const auto old_size = targets.size();
                    targets.insert(targets.end(), (**slots).slots.begin(), (**slots).slots.end());
                    std::ranges::sort(targets);
                    targets.erase(std::unique(targets.begin(), targets.end()), targets.end());
                    if (targets.size() != old_size) {
                        discovered_dispatch_edges = true;
                        inline_switch_table_dispatch_edge_count += targets.size() - old_size;
                    }
                }

                const auto proven_table_bytes = (**slots).slots.size() * sizeof(std::uint32_t);
                if (proven_table_bytes > std::numeric_limits<std::uint64_t>::max() - candidate.table.offset)
                    continue;
                const auto table_end_exclusive = candidate.table.offset + proven_table_bytes;
                const bool intersects_layout_gap = std::ranges::any_of(instruction_gaps, [&](const auto& gap) {
                    return gap.function_index == candidate.function_index && gap.start.space == candidate.table.space &&
                           candidate.table.offset < gap.end_exclusive.offset && gap.start.offset < table_end_exclusive;
                });
                if (intersects_layout_gap && inline_switch_table_identities.emplace(
                        candidate.function_index, candidate.table, table_end_exclusive).second) {
                    proven_inline_switch_tables.push_back(
                        {candidate.function_index, candidate.table, table_end_exclusive});
                    ++inline_switch_table_candidate_count;
                    inline_switch_table_byte_count += proven_table_bytes;
                    if (inline_switch_table_event_count < masm::capture_limits.diagnostic_events) {
                        const auto table_address = candidate.table.space.name() + ":0x" +
                                                   std::format("{:x}", candidate.table.offset);
                        const std::array fields{
                            telemetry::Field{"recode.source.masm.table", table_address},
                            telemetry::Field{"recode.source.masm.function_index",
                                             static_cast<std::int64_t>(candidate.function_index)},
                            telemetry::Field{"recode.source.masm.slot_count",
                                             static_cast<std::int64_t>((**slots).slots.size())},
                            telemetry::Field{"recode.source.masm.inline_bytes",
                                             static_cast<std::int64_t>(proven_table_bytes)}};
                        layout_span->event("switch_table_preserved_inline", fields);
                        ++inline_switch_table_event_count;
                    }
                }
            }

            if (!discovered_dispatch_edges) {
                // Validated table destinations can lead to basic blocks that Listing omitted. Decode only those
                // exact addresses, and only when they fall in a known gap owned by this function. The bounded
                // terminal capture temporarily augments the input so the ordinary switch recognizer can find a
                // nested dispatch; these probe instructions are removed before final gap recovery emits the body.
                std::size_t newly_probed_instruction_count{};
                for (const auto& [dispatch, targets] : input.verified_dispatch_targets) {
                    static_cast<void>(dispatch);
                    for (const auto& target : targets) {
                        if (attempted_dispatch_target_probes.contains(target))
                            continue;
                        const auto gap = std::ranges::find_if(instruction_gaps, [&](const auto& candidate) {
                            return candidate.start.space == target.space &&
                                   candidate.start.offset <= target.offset &&
                                   target.offset < candidate.end_exclusive.offset;
                        });
                        if (gap == instruction_gaps.end())
                            continue;
                        attempted_dispatch_target_probes.emplace(target);
                        if (gap->function_index >= input.functions.size() ||
                            gap->function_index >= functions.size() ||
                            instruction_locations.contains(target) ||
                            std::ranges::any_of(proven_inline_switch_tables, [&](const auto& table) {
                                return table.function_index == gap->function_index &&
                                       table.start.space == target.space && table.start.offset <= target.offset &&
                                       target.offset < table.end_exclusive;
                            }))
                            continue;
                        if (inline_switch_table_gap_probe_target_count >= masm::capture_limits.instructions)
                            fail_layout_recovery("Validated switch destinations exceeded the bounded MASM gap-probe budget.");
                        ++inline_switch_table_gap_probe_target_count;

                        const auto region = project_provider.memory_region_at(target);
                        if (!region || !*region || !(**region).initialized || !(**region).permissions.executable ||
                            !(**region).range.contains(target))
                            continue;
                        const auto probe = detail::capture_address_taken_code_target_listing(
                            project_provider, target, **region, {}, std::nullopt, input.preferred_image_base);
                        if (!probe || !probe->decoded || probe->rejected_decode || probe->records.empty())
                            continue;

                        std::vector<core::contracts::ListingQueryRecord> terminal_records;
                        terminal_records.reserve(std::min(probe->records.size(),
                            masm::capture_limits.address_taken_code_target_instructions));
                        bool reached_terminal{};
                        for (const auto& row : probe->records) {
                            const auto& decoded = row.instruction;
                            if (has_unknown_masm_instruction_text(decoded) || decoded.length == 0U ||
                                decoded.length > 15U || decoded.length != decoded.bytes.size() ||
                                decoded.key.address.space != target.space ||
                                decoded.key.address.offset > std::numeric_limits<std::uint64_t>::max() -
                                                                 decoded.length)
                                break;
                            const auto end_exclusive = decoded.key.address.offset + decoded.length;
                            const bool owned = gap->start.space == target.space &&
                                               gap->start.offset <= decoded.key.address.offset &&
                                               end_exclusive <= gap->end_exclusive.offset;
                            if (!owned)
                                break;
                            terminal_records.push_back(row);
                            if (masm::classify_address_taken_code_target_flow(
                                    decoded.flow.kind, decoded.flow.target.has_value(),
                                    decoded.flow.has_fallthrough, decoded.mnemonic) ==
                                masm::AddressTakenCodeTargetFlowDisposition::terminal) {
                                reached_terminal = true;
                                break;
                            }
                        }
                        if (!reached_terminal || terminal_records.empty())
                            continue;
                        const auto& last = terminal_records.back().instruction;
                        const core::Address probe_end{target.space,
                            last.key.address.offset + last.length};
                        auto validated_probe = materialization_service.capture_function_instruction_gap(
                            terminal_records, target, probe_end,
                            input.functions[gap->function_index].entity_id,
                            masm::local_function_link_name(target, "switch-gap-probe"));
                        if (!validated_probe)
                            continue;

                        // The validated prefix is one contiguous interval. Check it once against
                        // existing instructions (including earlier probes), rather than comparing
                        // every decoded row against every instruction in the function.
                        auto& probe_owner = input.functions[gap->function_index];
                        const bool overlaps_captured = std::ranges::any_of(
                            probe_owner.instructions, [&](const auto& current) {
                                if (current.address.space != target.space || current.bytes.empty() ||
                                    current.address.offset > std::numeric_limits<std::uint64_t>::max() -
                                                                 current.bytes.size())
                                    return false;
                                const auto current_end = current.address.offset + current.bytes.size();
                                return current.address.offset < probe_end.offset && target.offset < current_end;
                            });
                        if (overlaps_captured)
                            continue;

                        // Probes are temporary, but still participate in CFG analysis and memory
                        // consumption. Keep them within the same aggregate capture budget as
                        // actual instructions. Exhausting a speculative budget does not prove
                        // that the ordinary gap recovery will fail.
                        const auto available_instructions = masm::capture_limits.instructions -
                            std::min(instruction_count, masm::capture_limits.instructions);
                        const auto available_bytes = masm::capture_limits.instruction_bytes -
                            std::min(instruction_bytes, masm::capture_limits.instruction_bytes);
                        const auto probe_bytes = static_cast<std::size_t>(probe_end.offset - target.offset);
                        if (validated_probe->function.instructions.size() > available_instructions -
                                std::min(inline_switch_table_gap_probe_instruction_count, available_instructions) ||
                            probe_bytes > available_bytes - std::min(probed_instruction_bytes, available_bytes))
                            continue;
                        probed_instruction_bytes += probe_bytes;

                        // Reuse the validated conversion, including its direct-flow classification.
                        // An indirect JMP/CALL may carry a decoded memory operand address; that is
                        // not an executable CFG destination and must not become branch_target.
                        const auto& owner = functions[gap->function_index];
                        for (auto& converted : validated_probe->function.instructions) {
                            if (converted.branch_target) {
                                const auto& branch_target = *converted.branch_target;
                                const bool in_runtime_interval = std::ranges::any_of(
                                    probe_owner.runtime_code_intervals,
                                    [&](const auto& interval) {
                                        return interval.begin.space == branch_target.space &&
                                               interval.end_exclusive.space == branch_target.space &&
                                               interval.begin.offset <= branch_target.offset &&
                                               branch_target.offset < interval.end_exclusive.offset;
                                    });
                                if (!owner.body.contains(branch_target) &&
                                    !instruction_locations.contains(branch_target) && !in_runtime_interval)
                                    converted.branch_target.reset();
                            }
                            probed_instruction_addresses.emplace(gap->function_index, converted.address);
                            probe_owner.instructions.push_back(std::move(converted));
                            ++inline_switch_table_gap_probe_instruction_count;
                            ++newly_probed_instruction_count;
                        }
                        if (inline_switch_table_gap_probe_event_count < masm::capture_limits.diagnostic_events) {
                            const auto target_address = target.space.name() + ":0x" +
                                                        std::format("{:x}", target.offset);
                            const std::array fields{
                                telemetry::Field{"recode.source.masm.target", target_address},
                                telemetry::Field{"recode.source.masm.function_index",
                                                 static_cast<std::int64_t>(gap->function_index)},
                                telemetry::Field{"recode.source.masm.instruction_count",
                                                 static_cast<std::int64_t>(terminal_records.size())}};
                            layout_span->event("switch_dispatch_gap_target_probed", fields);
                            ++inline_switch_table_gap_probe_event_count;
                        }
                    }
                }

                dispatch_target_gap_probe_pass_completed = true;
                if (newly_probed_instruction_count == 0U)
                    break;
                materialization_service.order_captured_instructions(input, instruction_locations);
                switch_candidates = materialization_service.discover_unseen_switch_table_dispatches(
                    input, instruction_locations, references_by_address, discovered_dispatches);
                inline_switch_table_gap_probe_candidate_count += switch_candidates.size();
                if (switch_candidates.empty())
                    break;
                continue;
            }
            switch_candidates = materialization_service.discover_unseen_switch_table_dispatches(
                input, instruction_locations, references_by_address, discovered_dispatches);
            dispatch_target_gap_probe_pass_completed = false;
        }

        if (!probed_instruction_addresses.empty()) {
            // Remove all speculative rows in one pass per function, preserving the
            // original captured rows even when many probe destinations share an owner.
            for (std::size_t function_index{}; function_index < input.functions.size(); ++function_index) {
                auto& instructions = input.functions[function_index].instructions;
                std::erase_if(instructions, [&](const auto& instruction) {
                    return probed_instruction_addresses.contains({function_index, instruction.address});
                });
            }
            materialization_service.order_captured_instructions(input, instruction_locations);
        }
    }
    std::vector<core::MemoryRegion> cached_executable_regions;
    // A PE runtime-function range may contain a selected switch/data table after a RET.
    // Preserve those proven data extents in-place, and ask the decoder to handle only the
    // remaining executable bytes. This keeps runtime offsets stable without treating data
    // as instructions or adding address-specific exceptions.
    for (const auto& gap : instruction_gaps) {
        if (gap.function_index >= input.functions.size() || gap.start.space != gap.end_exclusive.space ||
            gap.start.offset >= gap.end_exclusive.offset)
            fail_layout_recovery("A captured MASM instruction gap has invalid function or address bounds.");
        const auto gap_bytes = static_cast<std::size_t>(gap.end_exclusive.offset - gap.start.offset);
        if (gap_bytes > masm::capture_limits.code_gap_bytes)
            continue; // The ordinary bounded decoder reports the relevant size error below.
        const core::AddressRange gap_range{gap.start,
            {gap.start.space, gap.end_exclusive.offset - 1U}};
        std::vector<core::DataObject> data_objects;
        std::set<std::string, std::less<>> data_object_ids;
        const auto append_unique_data_objects = [&](std::span<const core::DataObject> objects) {
            for (const auto& object : objects)
                if (data_object_ids.emplace(object.id.value()).second)
                    data_objects.push_back(object);
        };
        const std::array first_address{gap.start};
        const auto covering = project_provider.data_objects_covering_addresses(first_address);
        if (!covering)
            fail_layout_recovery("Unable to query selected data covering MASM gap at " +
                                 gap.start.space.name() + ":0x" + std::format("{:x}", gap.start.offset) +
                                 ": " + covering.error().message);
        append_unique_data_objects(*covering);

        std::optional<core::Address> cursor;
        constexpr std::size_t data_object_page_size{512U};
        for (;;) {
            const auto page = project_provider.data_objects_in_range_page(gap_range, cursor, data_object_page_size);
            if (!page)
                fail_layout_recovery("Unable to page selected data roots in MASM gap at " +
                                     gap.start.space.name() + ":0x" + std::format("{:x}", gap.start.offset) +
                                     ": " + page.error().message);
            append_unique_data_objects(page->objects);
            if (data_objects.size() > gap_bytes)
                fail_layout_recovery("Selected data roots exceed the bounded byte-sized MASM gap candidate count.");
            if (!page->has_more)
                break;
            if (!page->next_cursor || (cursor && *page->next_cursor <= *cursor))
                fail_layout_recovery("Selected data root pagination did not advance within the MASM gap.");
            cursor = page->next_cursor;
        }

        std::vector<std::pair<std::uint64_t, std::uint64_t>> selected_data_ranges;
        const auto gap_last = gap.end_exclusive.offset - 1U;
        for (const auto& object : data_objects) {
            if (object.range.start.space != gap.start.space || object.range.end.space != gap.start.space ||
                object.range.start.offset > gap_last || object.range.end.offset < gap.start.offset)
                continue;
            const auto begin = std::max(gap.start.offset, object.range.start.offset);
            const auto end_exclusive = object.range.end.offset >= gap_last
                ? gap.end_exclusive.offset : object.range.end.offset + 1U;
            if (begin < end_exclusive)
                selected_data_ranges.emplace_back(begin, end_exclusive);
        }
        for (const auto& table : proven_inline_switch_tables) {
            if (table.function_index != gap.function_index || table.start.space != gap.start.space ||
                table.start.offset >= gap.end_exclusive.offset || gap.start.offset >= table.end_exclusive)
                continue;
            selected_data_ranges.emplace_back(std::max(gap.start.offset, table.start.offset),
                std::min(gap.end_exclusive.offset, table.end_exclusive));
        }
        for (const auto& read : guarded_executable_read_ranges) {
            if (read.function_index != gap.function_index || read.target.space != gap.start.space ||
                read.target.offset < gap.start.offset || read.target.offset >= gap.end_exclusive.offset ||
                read.byte_count > gap.end_exclusive.offset - read.target.offset)
                continue;
            selected_data_ranges.emplace_back(read.target.offset, read.target.offset + read.byte_count);
            ++inline_guarded_read_range_count;
            inline_guarded_read_byte_count += read.byte_count;
        }
        std::ranges::sort(selected_data_ranges);
        std::vector<std::pair<std::uint64_t, std::uint64_t>> merged_data_ranges;
        for (const auto& range : selected_data_ranges) {
            if (!merged_data_ranges.empty() && range.first <= merged_data_ranges.back().second)
                merged_data_ranges.back().second = std::max(merged_data_ranges.back().second, range.second);
            else
                merged_data_ranges.push_back(range);
        }
        for (const auto& [begin, end_exclusive] : merged_data_ranges) {
            const auto byte_count = static_cast<std::size_t>(end_exclusive - begin);
            if (byte_count > masm::capture_limits.read_only_data_bytes -
                                 std::min(layout_inline_data_byte_count,
                                          masm::capture_limits.read_only_data_bytes))
                fail_layout_recovery("Embedded selected data exceeds the per-file MASM inline-data byte budget.");
            const auto address = core::Address{gap.start.space, begin};
            const auto bytes = project_provider.read_project_memory(address, byte_count);
            if (!bytes || bytes->values().size() != byte_count)
                fail_layout_recovery("Unable to capture bytes for selected data embedded in executable MASM range at " +
                                     address.space.name() + ":0x" + std::format("{:x}", address.offset) +
                                     (bytes ? "." : ": " + bytes.error().message));
            const auto values = bytes->values();
            input.functions[gap.function_index].embedded_data.push_back(
                {address, std::vector<std::uint8_t>{values.begin(), values.end()}});
            layout_inline_data_byte_count += byte_count;
            ++layout_inline_data_range_count;
        }
    }
    instruction_gaps = materialization_service.find_instruction_gaps(input, functions);
    std::vector<masm::InstructionGap> remaining_gaps;
    for (const auto& gap : instruction_gaps) {
        if (!remaining_gaps.empty() && remaining_gaps.back().function_index == gap.function_index &&
            remaining_gaps.back().start.space == gap.start.space &&
            gap.start.offset <= remaining_gaps.back().end_exclusive.offset) {
            remaining_gaps.back().end_exclusive.offset =
                std::max(remaining_gaps.back().end_exclusive.offset, gap.end_exclusive.offset);
        } else {
            remaining_gaps.push_back(gap);
        }
    }
    instruction_gaps = std::move(remaining_gaps);
    layout_span->attribute("recode.source.masm.inline_data_range_count",
                           static_cast<std::int64_t>(layout_inline_data_range_count));
    layout_span->attribute("recode.source.masm.inline_data_bytes",
                           static_cast<std::int64_t>(layout_inline_data_byte_count));
    layout_span->attribute("recode.source.masm.guarded_executable_read_candidate_count",
                           static_cast<std::int64_t>(guarded_executable_read_ranges.size()));
    layout_span->attribute("recode.source.masm.guarded_executable_read_inline_count",
                           static_cast<std::int64_t>(inline_guarded_read_range_count));
    layout_span->attribute("recode.source.masm.guarded_executable_read_inline_bytes",
                           static_cast<std::int64_t>(inline_guarded_read_byte_count));
    layout_span->attribute("recode.source.masm.inline_switch_table_count",
                           static_cast<std::int64_t>(inline_switch_table_candidate_count));
    layout_span->attribute("recode.source.masm.inline_switch_table_bytes",
                           static_cast<std::int64_t>(inline_switch_table_byte_count));
    layout_span->attribute("recode.source.masm.inline_switch_table_discovery_count",
                           static_cast<std::int64_t>(inline_switch_table_discovery_count));
    layout_span->attribute("recode.source.masm.inline_switch_table_discovery_scan_count",
                           static_cast<std::int64_t>(inline_switch_table_discovery_scan_count));
    layout_span->attribute("recode.source.masm.inline_switch_table_slot_resolution_count",
                           static_cast<std::int64_t>(inline_switch_table_slot_resolution_count));
    layout_span->attribute("recode.source.masm.inline_switch_table_dispatch_edge_count",
                           static_cast<std::int64_t>(inline_switch_table_dispatch_edge_count));
    layout_span->attribute("recode.source.masm.inline_switch_table_gap_probe_target_count",
                           static_cast<std::int64_t>(inline_switch_table_gap_probe_target_count));
    layout_span->attribute("recode.source.masm.inline_switch_table_gap_probe_instruction_count",
                           static_cast<std::int64_t>(inline_switch_table_gap_probe_instruction_count));
    layout_span->attribute("recode.source.masm.inline_switch_table_gap_probe_candidate_count",
                           static_cast<std::int64_t>(inline_switch_table_gap_probe_candidate_count));
    for (const auto& gap : instruction_gaps) {
        if (gap.function_index >= input.functions.size() || gap.function_index >= functions.size() ||
            gap.start.space != gap.end_exclusive.space || gap.start.offset >= gap.end_exclusive.offset)
            fail_layout_recovery("A captured MASM instruction gap has invalid function or address bounds.");
        const auto gap_bytes = static_cast<std::size_t>(gap.end_exclusive.offset - gap.start.offset);
        if (gap_bytes > masm::capture_limits.code_gap_bytes)
            fail_layout_recovery(std::format(
                "Cannot preserve MASM instruction layout for {}: uncovered executable interval {}:0x{:x}-0x{:x} "
                "exceeds the {}-byte bounded decoder budget.",
                input.functions[gap.function_index].entity_id, gap.start.space.name(), gap.start.offset,
                gap.end_exclusive.offset, masm::capture_limits.code_gap_bytes));

        auto region = std::ranges::find_if(cached_executable_regions, [&](const core::MemoryRegion& candidate) {
            return candidate.range.start.space == gap.start.space && candidate.range.contains(gap.start) &&
                   candidate.range.contains(core::Address{gap.end_exclusive.space, gap.end_exclusive.offset - 1U});
        });
        if (region == cached_executable_regions.end()) {
            const auto mapped = project_provider.memory_region_at(gap.start);
            if (!mapped)
                fail_layout_recovery("Unable to resolve the mapped region for MASM instruction gap at " +
                                     gap.start.space.name() + ":0x" + std::format("{:x}", gap.start.offset) +
                                     ": " + mapped.error().message);
            if (!*mapped || !(**mapped).initialized || !(**mapped).permissions.executable ||
                !(**mapped).range.contains(
                    core::Address{gap.end_exclusive.space, gap.end_exclusive.offset - 1U}))
                fail_layout_recovery("Cannot preserve MASM instruction layout across an unmapped or non-executable "
                                     "gap at " + gap.start.space.name() + ":0x" +
                                     std::format("{:x}", gap.start.offset));
            cached_executable_regions.push_back(**mapped);
            region = std::prev(cached_executable_regions.end());
        }

        const auto decoded_gap = detail::capture_address_taken_code_target_listing(
            project_provider, gap.start, *region, {}, gap.end_exclusive, input.preferred_image_base);
        if (!decoded_gap)
            fail_layout_recovery("Unable to decode the original executable bytes in MASM instruction gap at " +
                                 gap.start.space.name() + ":0x" + std::format("{:x}", gap.start.offset) +
                                 ": " + decoded_gap.error().message);
        if (!decoded_gap->decoded || decoded_gap->rejected_decode) {
            const auto failure_address = decoded_gap->decode_failure_address
                ? decoded_gap->decode_failure_address->space.name() + ":0x" +
                      std::format("{:x}", decoded_gap->decode_failure_address->offset)
                : std::string{"none"};
            const std::array fields{
                telemetry::Field{"recode.source.masm.function",
                                 input.functions[gap.function_index].entity_id},
                telemetry::Field{"recode.source.masm.gap_start",
                                 gap.start.space.name() + ":0x" + std::format("{:x}", gap.start.offset)},
                telemetry::Field{"recode.source.masm.gap_end_exclusive",
                                 gap.end_exclusive.space.name() + ":0x" +
                                     std::format("{:x}", gap.end_exclusive.offset)},
                telemetry::Field{"recode.source.masm.gap_bytes", static_cast<std::int64_t>(gap_bytes)},
                telemetry::Field{"recode.source.masm.decoded_instruction_count",
                                 static_cast<std::int64_t>(decoded_gap->records.size())},
                telemetry::Field{"recode.source.masm.decode_failure_address", failure_address},
                telemetry::Field{"recode.source.masm.decode_failure_reason", decoded_gap->decode_failure_reason},
                telemetry::Field{"recode.source.masm.switch_dispatch_count",
                                 static_cast<std::int64_t>(inline_switch_table_discovery_count)},
                telemetry::Field{"recode.source.masm.switch_slot_resolution_count",
                                 static_cast<std::int64_t>(inline_switch_table_slot_resolution_count)},
                telemetry::Field{"recode.source.masm.inline_switch_table_count",
                                 static_cast<std::int64_t>(inline_switch_table_candidate_count)}};
            layout_span->event("instruction_gap_decode_rejected", fields);
            fail_layout_recovery("Cannot preserve MASM instruction layout because executable bytes at " +
                                 gap.start.space.name() + ":0x" + std::format("{:x}", gap.start.offset) +
                                 " do not decode completely to the next captured instruction (gap ends at " +
                                 gap.end_exclusive.space.name() + ":0x" +
                                 std::format("{:x}", gap.end_exclusive.offset) + ", decoded " +
                                 std::to_string(decoded_gap->records.size()) + " instructions; failure at " +
                                 failure_address + ", reason: " + decoded_gap->decode_failure_reason + ").");
        }
        const auto validated_gap = materialization_service.capture_function_instruction_gap(
            decoded_gap->records, gap.start, gap.end_exclusive,
            "masm.instruction_layout_gap." + gap.start.space.name() + ":" +
                std::format("{:x}", gap.start.offset),
            masm::local_function_link_name(gap.start, "instruction-layout-gap"));
        if (!validated_gap)
            fail_layout_recovery("Decoded MASM instruction gap at " + gap.start.space.name() + ":0x" +
                                 std::format("{:x}", gap.start.offset) +
                                 " is not a complete, supported instruction sequence.");
        if (decoded_gap->records.size() > masm::capture_limits.instructions -
                                               std::min(instruction_count, masm::capture_limits.instructions))
            fail_layout_recovery("Recovered MASM instruction gaps exceed the per-file instruction budget.");
        if (gap_bytes > masm::capture_limits.instruction_bytes -
                            std::min(instruction_bytes, masm::capture_limits.instruction_bytes))
            fail_layout_recovery("Recovered MASM instruction gaps exceed the per-file byte budget.");

        for (const auto& row : decoded_gap->records) {
            if (has_unknown_masm_instruction_text(row.instruction))
                fail_layout_recovery("The decoder returned UNKNOWN MASM text inside instruction gap at " +
                                     row.instruction.key.address.space.name() + ":0x" +
                                     std::format("{:x}", row.instruction.key.address.offset));
            const auto appended = materialization_service.append_listing_instruction(
                input, functions, gap.function_index, row, instruction_locations, reference_addresses);
            if (!appended)
                fail_layout_recovery("Unable to add a decoded MASM instruction gap to its function: " +
                                     appended.error().message);
        }
        for (const auto& reference : decoded_gap->decoded_operand_references)
            recovered_layout_references.push_back(reference);
        recovered_layout_references.insert(recovered_layout_references.end(),
                                           validated_gap->control_references.begin(),
                                           validated_gap->control_references.end());
        instruction_count += decoded_gap->records.size();
        instruction_bytes += gap_bytes;
        layout_gap_byte_count += gap_bytes;
        layout_gap_instruction_count += decoded_gap->records.size();
        ++layout_gap_event_count;
        if (layout_span && layout_gap_event_count <= masm::capture_limits.diagnostic_events) {
            const std::array fields{
                telemetry::Field{"recode.source.masm.gap_start", std::format("{}:0x{:x}", gap.start.space.name(),
                                                                               gap.start.offset)},
                telemetry::Field{"recode.source.masm.gap_end_exclusive",
                                 std::format("{}:0x{:x}", gap.end_exclusive.space.name(),
                                             gap.end_exclusive.offset)},
                telemetry::Field{"recode.source.masm.gap_bytes", static_cast<std::int64_t>(gap_bytes)},
                telemetry::Field{"recode.source.masm.gap_instruction_count",
                                 static_cast<std::int64_t>(decoded_gap->records.size())}};
            layout_span->event("instruction_gap_decoded", fields);
        }
    }
    if (!instruction_gaps.empty())
        materialization_service.order_captured_instructions(input, instruction_locations);
    std::ranges::sort(reference_addresses);
    reference_addresses.erase(std::unique(reference_addresses.begin(), reference_addresses.end()),
                              reference_addresses.end());
    layout_span->attribute("recode.source.masm.gap_recovered_count",
                           static_cast<std::int64_t>(layout_gap_event_count));
    layout_span->attribute("recode.source.masm.gap_recovered_bytes",
                           static_cast<std::int64_t>(layout_gap_byte_count));
    layout_span->attribute("recode.source.masm.gap_recovered_instruction_count",
                           static_cast<std::int64_t>(layout_gap_instruction_count));
    layout_span->attribute("recode.source.masm.inline_data_range_count",
                           static_cast<std::int64_t>(layout_inline_data_range_count));
    layout_span->attribute("recode.source.masm.inline_data_bytes",
                           static_cast<std::int64_t>(layout_inline_data_byte_count));
    layout_span->result(instruction_gaps.empty()
        ? (layout_inline_data_range_count == 0U ? "no_instruction_gaps" : "inline_data_preserved")
        : "instruction_gaps_decoded");
    layout_span.reset();
    instruction_capture_span->attribute("recode.source.masm.function_count", static_cast<std::int64_t>(functions.size()));
    instruction_capture_span->attribute("recode.source.masm.body_range_count",
                                        static_cast<std::int64_t>(listing_capture->body_range_count));
    instruction_capture_span->attribute("recode.source.masm.listing_page_count",
                                        static_cast<std::int64_t>(listing_capture->page_count));
    instruction_capture_span->attribute("recode.source.masm.instruction_count", static_cast<std::int64_t>(instruction_count));
    instruction_capture_span->attribute("recode.source.masm.instruction_bytes", static_cast<std::int64_t>(instruction_bytes));
    instruction_capture_span->attribute("recode.source.masm.unknown_instruction_count",
                                        static_cast<std::int64_t>(unknown_instruction_count));
    instruction_capture_span->attribute("recode.source.masm.unknown_instruction_redecoded_count",
                                        static_cast<std::int64_t>(unknown_instruction_redecoded_count));
    instruction_capture_span->attribute("recode.source.masm.unknown_instruction_redecode_failure_count",
                                        static_cast<std::int64_t>(unknown_instruction_redecode_failure_count));
    instruction_capture_span->result("instructions_captured");
    instruction_capture_span.reset();

    // Function link identities were produced with the exact emitted C++ ABI and persisted with this source
    // generation. MASM must not rediscover them by parsing the generated declaration.
    telemetry::Span linkage_span{"source.file.masm.linkage_metadata", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "source"};
    linkage_span.attribute("recode.source.masm.path", source_file.relative_path);
    linkage_span.attribute("recode.source.masm.file_generation",
                           static_cast<std::int64_t>(source_file.generation));
    linkage_span.attribute("recode.source.masm.function_count", static_cast<std::int64_t>(functions.size()));
    linkage_span.attribute("recode.source.masm.linkage_row_count",
                           static_cast<std::int64_t>(function_linkages.size()));
    std::optional<telemetry::Span> linker_identity_span{std::in_place, "source.file.masm.linker_identity",
        telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
    linker_identity_span->attribute("recode.source.masm.path", source_file.relative_path);
    std::vector<core::DataTypeDescriptor> types;

    const auto linked_functions = materialization_service.apply_function_linkages(input, function_linkages);
    if (!linked_functions) {
        linkage_span.fail(linked_functions.error(), "function_linkage_assignment_failed");
        throw RpcError{-32001, linked_functions.error().message};
    }
    linkage_span.attribute("recode.source.masm.linkage_diagnostic_count", std::int64_t{0});
    linkage_span.result("same_generation_linker_identities_applied");
    std::unordered_map<std::string, std::string> link_names_by_entity;
    link_names_by_entity.reserve(input.functions.size());
    for (const auto& function : input.functions)
        link_names_by_entity.emplace(function.entity_id, function.msvc_link_name);
    if (source_file.assembly_only)
        for (auto& function : input.functions) {
            function.public_definition = false;
            function.emit_private_definition = true;
        }
    linker_identity_span->attribute("recode.source.masm.type_closure_count", static_cast<std::int64_t>(types.size()));
    linker_identity_span->attribute("recode.source.masm.function_link_name_count",
                                    static_cast<std::int64_t>(input.functions.size()));
    linker_identity_span->result("function_identities_built");
    linker_identity_span.reset();

    std::ranges::sort(reference_addresses);
    reference_addresses.erase(std::unique(reference_addresses.begin(), reference_addresses.end()),
                              reference_addresses.end());
    std::vector<core::Address> supplemental_reference_addresses;
    std::ranges::set_difference(reference_addresses, initially_captured_reference_addresses,
                                std::back_inserter(supplemental_reference_addresses));
    std::size_t supplemental_reference_count{};
    if (!supplemental_reference_addresses.empty()) {
        const auto supplemental_capture = recode::runtime::source_materialization::capture_masm_references(
            query, supplemental_reference_addresses, source_file.relative_path);
        if (!supplemental_capture)
            throw RpcError{-32001, "Unable to capture bounded references in recovered MASM instructions: " +
                                       supplemental_capture.error().message};
        supplemental_reference_count = supplemental_capture->reference_count;
        if (initial_reference_capture->reference_count > masm::capture_limits.references -
                std::min(supplemental_reference_count, masm::capture_limits.references))
            throw RpcError{-32001, "Recovered MASM instructions exceed the per-file reference budget"};
        for (auto& [source, references] : supplemental_capture->references_by_address) {
            auto& destination = references_by_address[source];
            for (auto& reference : references)
                if (std::ranges::none_of(destination, [&](const auto& existing) {
                        return existing.target == reference.target && existing.kind == reference.kind &&
                               existing.operand_index == reference.operand_index;
                    }))
                    destination.push_back(std::move(reference));
        }
        reference_target_ids.insert(reference_target_ids.end(), supplemental_capture->target_entity_ids.begin(),
                                    supplemental_capture->target_entity_ids.end());
    }
    for (auto& reference : recovered_layout_references) {
        auto& destination = references_by_address[reference.source];
        if (std::ranges::none_of(destination, [&](const core::Reference& existing) {
                return existing.target == reference.target && existing.kind == reference.kind &&
                       existing.operand_index == reference.operand_index;
            }))
            destination.push_back(std::move(reference));
    }
    std::size_t synthesized_direct_branch_reference_count{};
    const auto append_direct_branch_references = [&](std::span<const masm::Function> functions) {
        std::vector<core::Address> targets;
        for (const auto& function : functions) {
            for (auto& reference : masm::direct_branch_references(function)) {
                auto& destination = references_by_address[reference.source];
                if (std::ranges::any_of(destination, [&](const core::Reference& existing) {
                        return !existing.external && existing.target == reference.target &&
                               existing.kind == reference.kind;
                    }))
                    continue;
                targets.push_back(*reference.target);
                destination.push_back(std::move(reference));
                ++synthesized_direct_branch_reference_count;
            }
        }
        std::ranges::sort(targets);
        targets.erase(std::unique(targets.begin(), targets.end()), targets.end());
        return targets;
    };
    static_cast<void>(append_direct_branch_references(input.functions));
    std::size_t captured_references = initial_reference_capture->reference_count + supplemental_reference_count +
                                      recovered_layout_references.size() +
                                      synthesized_direct_branch_reference_count;

    // Imported and analyzed references often store only a target address. Resolve those addresses through the
    // indexed symbol projection so absolute listing operands such as [140017AB4h] become linker symbols instead of
    // unassemblable 64-bit absolute memory operands. This remains bounded by references captured for this file.
    std::map<core::Address, std::vector<std::string>> reference_symbol_ids_by_address;
    std::unordered_set<std::string> reference_global_symbol_ids;
    std::vector<core::Address> reference_target_addresses;
    reference_target_addresses.reserve(captured_references);
    for (const auto& [source_address, references] : references_by_address) {
        static_cast<void>(source_address);
        for (const auto& reference : references)
            if (reference.target)
                reference_target_addresses.push_back(*reference.target);
    }
    std::ranges::sort(reference_target_addresses);
    reference_target_addresses.erase(std::unique(reference_target_addresses.begin(), reference_target_addresses.end()),
                                     reference_target_addresses.end());
    // Switch recognition is materialization policy. Runtime supplies only the bounded captured instruction and
    // reference indexes used by the service to recognize exact x64 dispatch chains.
    std::set<masm::SwitchTableDispatchIdentity> discovered_switch_dispatches;
    masm::SwitchTableDiscoveryStats switch_discovery_stats;
    std::vector<masm::SwitchTableDispatchCandidate> switch_candidates =
        materialization_service.discover_unseen_switch_table_dispatches(
            input, instruction_locations, references_by_address, discovered_switch_dispatches,
            &switch_discovery_stats);
    std::set<core::Address> switch_starts;
    std::map<core::Address, std::vector<core::Address>> switch_slots;
    std::map<core::Address, std::vector<core::Address>> switch_table_loads;
    std::optional<telemetry::Span> switch_table_span{std::in_place,
        "source.file.masm.switch_table_resolution", telemetry::current_operation_id(),
        telemetry::SpanKind::internal, "source"};
    switch_table_span->attribute("recode.source.masm.path", source_file.relative_path);
    for (const auto& candidate : switch_candidates)
        switch_starts.emplace(candidate.table);
    switch_table_span->attribute("recode.source.masm.candidate_count",
                                 static_cast<std::int64_t>(switch_candidates.size()));
    switch_table_span->attribute("recode.source.masm.table_base_count", static_cast<std::int64_t>(switch_starts.size()));
    std::size_t switch_table_diagnostic_event_count{};
    const auto record_switch_candidate = [&](const masm::SwitchTableDispatchCandidate& candidate,
                                             std::string_view outcome, std::size_t slot_count = 0U,
                                             std::size_t missing_count = 0U,
                                             std::optional<std::size_t> capture_extent = std::nullopt,
                                             std::optional<std::size_t> symbol_boundary_distance = std::nullopt) {
        if (switch_table_diagnostic_event_count >= masm::capture_limits.diagnostic_events)
            return;
        const auto address_text = [](const core::Address& address) {
            return address.space.name() + ":0x" + std::format("{:x}", address.offset);
        };
        const std::array fields{
            telemetry::Field{"recode.source.masm.table", address_text(candidate.table)},
            telemetry::Field{"recode.source.masm.load", address_text(candidate.load)},
            telemetry::Field{"recode.source.masm.outcome", std::string{outcome}},
            telemetry::Field{"recode.source.masm.allowed_target_count",
                             static_cast<std::int64_t>(candidate.allowed.size())},
            telemetry::Field{"recode.source.masm.uses_reloaded_image_base", candidate.uses_reloaded_image_base},
            telemetry::Field{"recode.source.masm.slot_count", static_cast<std::int64_t>(slot_count)},
            telemetry::Field{"recode.source.masm.missing_instruction_count",
                             static_cast<std::int64_t>(missing_count)},
            telemetry::Field{"recode.source.masm.capture_extent_bytes",
                             static_cast<std::int64_t>(capture_extent.value_or(0U))},
            telemetry::Field{"recode.source.masm.symbol_boundary_distance",
                             static_cast<std::int64_t>(symbol_boundary_distance.value_or(0U))}};
        switch_table_span->event("switch_table_candidate", fields);
        ++switch_table_diagnostic_event_count;
    };

    auto region_addresses = reference_target_addresses;
    region_addresses.insert(region_addresses.end(), switch_starts.begin(), switch_starts.end());
    std::ranges::sort(region_addresses);
    region_addresses.erase(std::unique(region_addresses.begin(), region_addresses.end()), region_addresses.end());
    std::erase_if(region_addresses, [&](const core::Address& address) {
        return target_memory_regions.contains(address);
    });
    auto additional_memory_regions = capture_regions(region_addresses);
    target_memory_regions.merge(additional_memory_regions);
    std::map<core::Address, std::string> address_taken_code_entity_ids;
    std::size_t supplemental_switch_instruction_count{};
    std::size_t switch_table_read_count{};
    std::size_t switch_table_capture_bytes{};
    std::size_t switch_table_resolved_count{};
    std::size_t switch_table_relocated_base_reload_count{}; // Counts accepted reload candidates, not raw tables.
    std::size_t switch_table_slot_count{};
    std::size_t switch_table_discovery_scan_count{};
    std::size_t recursive_switch_table_candidate_count{};
    std::size_t next_switch_candidate{};
    while (next_switch_candidate < switch_candidates.size()) {
        const auto candidate_batch_end = switch_candidates.size();
        bool captured_new_case_instructions{};
        bool discovered_new_dispatch_edges{};
        while (next_switch_candidate < candidate_batch_end) {
        const auto candidate = switch_candidates[next_switch_candidate++];
        input.required_switch_tables.emplace(candidate.load, candidate.table);
        const auto region = target_memory_regions.find(candidate.table);
        if (region == target_memory_regions.end() || !region->second.initialized || !region->second.permissions.readable) {
            record_switch_candidate(candidate, "unmapped_or_unreadable");
            continue;
        }
        const auto bytes_before_region_end = region->second.range.end.offset - candidate.table.offset;
        const auto available_bytes = static_cast<std::size_t>(
            std::min<std::uint64_t>(bytes_before_region_end, 256U * 4U - 1U) + 1U);
        std::optional<std::size_t> next_table_distance;
        if (const auto next = switch_starts.upper_bound(candidate.table);
            next != switch_starts.end() && next->space == candidate.table.space)
            next_table_distance = static_cast<std::size_t>(next->offset - candidate.table.offset);
        using AddressKind = core::contracts::ProjectModelAddressPageKind;
        std::optional<std::size_t> symbol_boundary_distance;
        if (!candidate.slot_count && available_bytes > 1U) {
            const core::Address next{candidate.table.space, candidate.table.offset + 1U};
            const auto symbols = project_provider.project_model_address_cursor_page(
                {AddressKind::symbols, next, {}, 1U});
            if (symbols)
                for (const auto& symbol : std::get<std::vector<core::Symbol>>(symbols->rows))
                    if (symbol.address && symbol.address->space == candidate.table.space)
                        symbol_boundary_distance = static_cast<std::size_t>(
                            symbol.address->offset - candidate.table.offset);
        }
        const auto capture_extent = materialization_service.switch_table_capture_extent(
            candidate, available_bytes, next_table_distance, symbol_boundary_distance);
        if (!capture_extent) {
            record_switch_candidate(candidate, "capture_extent_unavailable", 0U, 0U,
                                    std::nullopt, symbol_boundary_distance);
            continue;
        }
        const auto bytes = project_provider.read_project_memory(candidate.table, *capture_extent);
        if (!bytes || bytes->size() != *capture_extent) {
            record_switch_candidate(candidate, "memory_read_failed", 0U, 0U,
                                    capture_extent, symbol_boundary_distance);
            continue;
        }
        ++switch_table_read_count;
        switch_table_capture_bytes += *capture_extent;
        auto slot_resolution = materialization_service.resolve_switch_table_slots(
            input, functions, candidate, bytes->view(), instruction_locations);
        if (!slot_resolution) {
            record_switch_candidate(candidate, "slot_resolution_error");
            throw RpcError{-32001, "Unable to resolve a MASM switch table: " + slot_resolution.error().message};
        }
        if (!slot_resolution->has_value()) {
            record_switch_candidate(candidate, "no_complete_slot_resolution", 0U, 0U,
                                    capture_extent, symbol_boundary_distance);
            continue;
        }
        ++switch_table_resolved_count;
        auto slots = std::move(slot_resolution->value().slots);
        auto missing = std::move(slot_resolution->value().missing_function_instructions);
        switch_table_slot_count += slots.size();
        if (!missing.empty()) {
            // Computed-jump xrefs can omit targets even when the image-relative dispatch is structurally proven.
            // Capture each missing destination as a bounded terminal body and keep it with its existing owner (or
            // the dispatching function when the image has no recorded owner). Refuse cross-function and byte overlap.
            const auto target_owners = project_provider.function_candidates_containing_batch(missing);
            if (!target_owners)
                throw RpcError{-32001, "Unable to resolve MASM switch target owners: " +
                                           target_owners.error().message};
            std::map<core::Address, core::FunctionSnapshot> owners_by_target;
            for (const auto& owner : *target_owners)
                if (owner.address_index < missing.size())
                    owners_by_target.insert_or_assign(missing[owner.address_index], owner.function);

            const auto overlaps_existing_instruction = [&](const masm::Instruction& candidate_instruction) {
                if (candidate_instruction.bytes.empty() ||
                    candidate_instruction.address.offset > std::numeric_limits<std::uint64_t>::max() -
                                                               candidate_instruction.bytes.size())
                    return true;
                const auto candidate_end = candidate_instruction.address.offset + candidate_instruction.bytes.size();
                const auto check_locations = [&](const auto& locations) {
                    for (const auto& [function_index, instruction_index] : locations) {
                        if (function_index >= input.functions.size() ||
                            instruction_index >= input.functions[function_index].instructions.size())
                            continue;
                        const auto& existing = input.functions[function_index].instructions[instruction_index];
                        if (!existing.bytes.empty() && existing.address.offset <=
                                std::numeric_limits<std::uint64_t>::max() - existing.bytes.size() &&
                            existing.address.offset + existing.bytes.size() > candidate_instruction.address.offset)
                            return true;
                    }
                    return false;
                };
                auto next = instruction_locations.lower_bound(candidate_instruction.address);
                for (auto previous = next; previous != instruction_locations.begin();) {
                    --previous;
                    if (previous->first.space != candidate_instruction.address.space ||
                        candidate_instruction.address.offset - previous->first.offset > 15U)
                        break;
                    if (check_locations(previous->second))
                        return true;
                }
                for (auto current = next; current != instruction_locations.end() &&
                     current->first.space == candidate_instruction.address.space &&
                     current->first.offset < candidate_end; ++current)
                    if (!current->second.empty())
                        return true;
                return false;
            };

            std::vector<core::Address> recovered_instruction_addresses;
            std::vector<core::Reference> recovered_manual_references;
            std::vector<std::pair<std::size_t, masm::Instruction>> staged_instructions;
            masm::InstructionRangeIndex staged_instruction_ranges;
            std::size_t staged_instruction_bytes{};
            bool recovered_all_missing_targets{true};
            for (const auto& target : missing) {
                if (masm::switch_case_target_already_materialized(
                        target, instruction_locations, staged_instruction_ranges))
                    continue;
                std::size_t target_function_index = candidate.function_index;
                auto expected_owner_id = input.functions[target_function_index].entity_id;
                bool selected_owner{};
                if (const auto owner = owners_by_target.find(target); owner != owners_by_target.end()) {
                    expected_owner_id = owner->second.key.entity.value();
                    const auto selected_owner_function = std::ranges::find(input.functions, expected_owner_id,
                                                                           &masm::Function::entity_id);
                    if (selected_owner_function == input.functions.end()) {
                        record_switch_candidate(candidate, "rejected_external_case_owner", slots.size(), missing.size(),
                                                capture_extent, symbol_boundary_distance);
                        recovered_all_missing_targets = false;
                        break;
                    }
                    target_function_index = static_cast<std::size_t>(selected_owner_function - input.functions.begin());
                    selected_owner = true;
                }

                const auto region = project_provider.memory_region_at(target);
                if (!region || !*region || !(**region).initialized || !(**region).permissions.executable ||
                    !(**region).range.contains(target)) {
                    record_switch_candidate(candidate, "rejected_non_executable_case_target", slots.size(), missing.size(),
                                            capture_extent, symbol_boundary_distance);
                    recovered_all_missing_targets = false;
                    break;
                }
                std::optional<core::Address> next_owner_instruction;
                // When analysis has no owner for a switch destination, it is materialized into the dispatching
                // function. Bound that missing gap by the next known instruction in whichever function owns the
                // recovered body; requiring an indexed owner here would force valid multi-block gaps back to the
                // terminal-body fallback precisely when the owner record is missing.
                for (auto next = instruction_locations.upper_bound(target);
                     next != instruction_locations.end() && next->first.space == target.space; ++next)
                    if (std::ranges::any_of(next->second, [&](const auto& location) {
                            return location.first == target_function_index;
                        })) {
                        next_owner_instruction = next->first;
                        break;
                    }
                const bool bounded_function_gap = next_owner_instruction &&
                    next_owner_instruction->offset - target.offset <= masm::capture_limits.code_gap_bytes;
                const auto listing = detail::capture_address_taken_code_target_listing(
                    project_provider, target, **region, {},
                    bounded_function_gap ? next_owner_instruction : std::optional<core::Address>{},
                    input.preferred_image_base);
                if (!listing)
                    throw RpcError{-32001, "Unable to inspect a MASM switch case target: " +
                                               listing.error().message};
                const auto code_identity = "masm.switch_case." + target.space.name() + ":" +
                                           std::format("{:x}", target.offset);
                auto body_capture = materialization_service.capture_switch_table_case_body(
                    listing->records, target,
                    bounded_function_gap ? next_owner_instruction : std::optional<core::Address>{},
                    code_identity, masm::local_function_link_name(target, "switch-case"));
                if (!body_capture || body_capture->body.function.instructions.size() >
                                     masm::capture_limits.instructions - instruction_count - staged_instructions.size()) {
                    if (!body_capture && switch_table_span &&
                        switch_table_diagnostic_event_count < masm::capture_limits.diagnostic_events) {
                        const auto address_text = [](const core::Address& address) {
                            return address.space.name() + ":0x" + std::format("{:x}", address.offset);
                        };
                        const auto decoded_prefix_bytes = std::ranges::fold_left(
                            listing->records, std::size_t{}, [](std::size_t total, const auto& row) {
                                return total + row.instruction.length;
                            });
                        const auto rejection_reason = listing->records.empty()
                            ? std::string{"empty_instruction_prefix"}
                            : bounded_function_gap && !listing->decoded
                                ? std::string{"incomplete_bounded_gap_without_terminal_body"}
                                : std::string{"no_complete_gap_or_terminal_body"};
                        const auto failure_address = listing->decode_failure_address
                            ? address_text(*listing->decode_failure_address) : std::string{};
                        const std::array fields{
                            telemetry::Field{"recode.source.masm.table", address_text(candidate.table)},
                            telemetry::Field{"recode.source.masm.case_target", address_text(target)},
                            telemetry::Field{"recode.source.masm.case_gap_end",
                                             bounded_function_gap ? address_text(*next_owner_instruction) : std::string{}},
                            telemetry::Field{"recode.source.masm.case_capture_rejection", rejection_reason},
                            telemetry::Field{"recode.source.masm.case_listing_rows",
                                             static_cast<std::int64_t>(listing->records.size())},
                            telemetry::Field{"recode.source.masm.case_decoded_prefix_bytes",
                                             static_cast<std::int64_t>(decoded_prefix_bytes)},
                            telemetry::Field{"recode.source.masm.case_gap_decode_complete", listing->decoded},
                            telemetry::Field{"recode.source.masm.case_gap_decode_rejected", listing->rejected_decode},
                            telemetry::Field{"recode.source.masm.case_listing_prefix_redecoded",
                                             listing->matched_existing_listing_prefix},
                            telemetry::Field{"recode.source.masm.case_decode_failure_address", failure_address},
                            telemetry::Field{"recode.source.masm.case_decode_failure_bytes",
                                             listing->decode_failure_bytes},
                            telemetry::Field{"recode.source.masm.case_decode_failure_reason",
                                             listing->decode_failure_reason},
                            telemetry::Field{"recode.source.masm.case_bounded_function_gap", bounded_function_gap}};
                        switch_table_span->event("switch_case_body_capture_rejected", fields);
                        ++switch_table_diagnostic_event_count;
                    }
                    record_switch_candidate(candidate, "rejected_unbounded_case_body", slots.size(), missing.size(),
                                            capture_extent, symbol_boundary_distance);
                    recovered_all_missing_targets = false;
                    break;
                }
                auto captured = std::move(body_capture->body);
                const auto new_instruction_bytes = std::ranges::fold_left(
                    captured.function.instructions, std::size_t{}, [](std::size_t total, const masm::Instruction& item) {
                        return total + item.bytes.size();
                    });
                if (new_instruction_bytes > masm::capture_limits.instruction_bytes - instruction_bytes -
                                                staged_instruction_bytes) {
                    record_switch_candidate(candidate, "rejected_case_body_budget", slots.size(), missing.size());
                    recovered_all_missing_targets = false;
                    break;
                }

                std::vector<core::Address> body_addresses;
                body_addresses.reserve(captured.function.instructions.size());
                bool overlaps{};
                for (const auto& decoded : captured.function.instructions) {
                    const bool invalid_byte_range = decoded.bytes.empty() ||
                        decoded.address.offset > std::numeric_limits<std::uint64_t>::max() - decoded.bytes.size();
                    const auto decoded_end = invalid_byte_range
                        ? decoded.address.offset : decoded.address.offset + decoded.bytes.size();
                    const auto next_staged = staged_instruction_ranges.lower_bound(decoded.address);
                    const bool overlaps_staged_next = next_staged != staged_instruction_ranges.end() &&
                        next_staged->first.space == decoded.address.space &&
                        next_staged->first.offset < decoded_end;
                    const bool overlaps_staged_previous = next_staged != staged_instruction_ranges.begin() &&
                        std::prev(next_staged)->first.space == decoded.address.space &&
                        std::prev(next_staged)->second > decoded.address.offset;
                    if (!(*region)->range.contains(decoded.address) || overlaps_existing_instruction(decoded) ||
                        overlaps_staged_next || overlaps_staged_previous) {
                        overlaps = true;
                        break;
                    }
                    body_addresses.push_back(decoded.address);
                    staged_instruction_ranges.emplace(decoded.address, decoded_end);
                }
                if (overlaps) {
                    record_switch_candidate(candidate, "rejected_overlapping_case_body", slots.size(), missing.size());
                    recovered_all_missing_targets = false;
                    break;
                }
                const auto body_owners = project_provider.function_candidates_containing_batch(body_addresses);
                if (!body_owners)
                    throw RpcError{-32001, "Unable to validate MASM switch case body ownership: " +
                                               body_owners.error().message};
                const bool crosses_function_owner = std::ranges::any_of(*body_owners, [&](const auto& owner) {
                    return owner.address_index >= body_addresses.size() ||
                           owner.function.key.entity.value() != expected_owner_id;
                });
                if (crosses_function_owner) {
                    record_switch_candidate(candidate, "rejected_cross_function_case_body", slots.size(), missing.size());
                    recovered_all_missing_targets = false;
                    break;
                }

                for (auto& decoded : captured.function.instructions) {
                    recovered_instruction_addresses.push_back(decoded.address);
                    staged_instructions.emplace_back(target_function_index, std::move(decoded));
                }
                staged_instruction_bytes += new_instruction_bytes;
                recovered_manual_references.insert(recovered_manual_references.end(),
                    listing->decoded_operand_references.begin(), listing->decoded_operand_references.end());
                recovered_manual_references.insert(recovered_manual_references.end(),
                    captured.control_references.begin(), captured.control_references.end());
                if (switch_table_diagnostic_event_count < masm::capture_limits.diagnostic_events) {
                    const auto address_text = [](const core::Address& address) {
                        return address.space.name() + ":0x" + std::format("{:x}", address.offset);
                    };
                    const std::array fields{
                        telemetry::Field{"recode.source.masm.table", address_text(candidate.table)},
                        telemetry::Field{"recode.source.masm.case_target", address_text(target)},
                        telemetry::Field{"recode.source.masm.case_owner", expected_owner_id},
                        telemetry::Field{"recode.source.masm.case_instruction_count",
                                         static_cast<std::int64_t>(body_addresses.size())},
                        telemetry::Field{"recode.source.masm.case_listing_rows",
                                         static_cast<std::int64_t>(listing->records.size())},
                        telemetry::Field{"recode.source.masm.case_decoded_from_image", listing->decoded},
                        telemetry::Field{"recode.source.masm.case_gap_decode_complete", listing->decoded},
                        telemetry::Field{"recode.source.masm.case_gap_decode_rejected", listing->rejected_decode},
                        telemetry::Field{"recode.source.masm.case_listing_prefix_redecoded",
                                         listing->matched_existing_listing_prefix},
                        telemetry::Field{"recode.source.masm.case_bounded_function_gap", bounded_function_gap},
                        telemetry::Field{"recode.source.masm.case_capture_path",
                                         body_capture->path == masm::SwitchTableCaseCapturePath::bounded_function_gap
                                             ? std::string{"bounded_function_gap"}
                                             : std::string{"terminal_body"}}};
                    switch_table_span->event("switch_case_body_captured", fields);
                    ++switch_table_diagnostic_event_count;
                }
            }

            if (!recovered_all_missing_targets)
                continue;
            if (!std::ranges::all_of(slots, [&](const core::Address& slot) {
                    return instruction_locations.contains(slot) || staged_instruction_ranges.contains(slot);
                })) {
                record_switch_candidate(candidate, "rejected_unresolved_case_target", slots.size(), missing.size());
                continue;
            }
            for (auto& [function_index, decoded] : staged_instructions) {
                auto& body = input.functions[function_index].instructions;
                instruction_locations[decoded.address].emplace_back(function_index, body.size());
                body.push_back(std::move(decoded));
                ++instruction_count;
                ++supplemental_switch_instruction_count;
            }
            instruction_bytes += staged_instruction_bytes;
            captured_new_case_instructions |= !recovered_instruction_addresses.empty();

            std::ranges::sort(recovered_instruction_addresses);
            recovered_instruction_addresses.erase(
                std::unique(recovered_instruction_addresses.begin(), recovered_instruction_addresses.end()),
                recovered_instruction_addresses.end());
            if (!recovered_instruction_addresses.empty()) {
                const auto recovered_references = recode::runtime::source_materialization::capture_masm_references(
                    query, recovered_instruction_addresses, source_file.relative_path);
                if (!recovered_references)
                    throw RpcError{-32001, "Unable to capture references in recovered MASM switch case blocks: " +
                                               recovered_references.error().message};
                for (auto& [source, references] : recovered_references->references_by_address) {
                    auto& destination = references_by_address[source];
                    for (auto& reference : references) {
                        if (reference.target)
                            reference_target_addresses.push_back(*reference.target);
                        if (std::ranges::none_of(destination, [&](const auto& existing) {
                                return existing.target == reference.target && existing.kind == reference.kind &&
                                       existing.operand_index == reference.operand_index;
                            }))
                            destination.push_back(std::move(reference));
                    }
                }
                reference_target_ids.insert(reference_target_ids.end(),
                    recovered_references->target_entity_ids.begin(), recovered_references->target_entity_ids.end());
                for (auto& reference : recovered_manual_references) {
                    if (reference.target)
                        reference_target_addresses.push_back(*reference.target);
                    auto& destination = references_by_address[reference.source];
                    if (std::ranges::none_of(destination, [&](const auto& existing) {
                            return existing.target == reference.target && existing.kind == reference.kind &&
                                   existing.operand_index == reference.operand_index;
                        }))
                        destination.push_back(std::move(reference));
                }
                std::ranges::sort(reference_target_addresses);
                reference_target_addresses.erase(
                    std::unique(reference_target_addresses.begin(), reference_target_addresses.end()),
                    reference_target_addresses.end());
                auto recovered_regions = capture_regions(reference_target_addresses);
                target_memory_regions.merge(recovered_regions);
            }
        }
        const auto [table, inserted] = switch_slots.try_emplace(candidate.table, std::move(slots));
        if (!inserted && table->second != slots) {
            record_switch_candidate(candidate, "rejected_conflicting_slots", slots.size());
            continue;
        }
        if (candidate.dispatch) {
            auto& destinations = input.verified_dispatch_targets[*candidate.dispatch];
            const auto before = destinations.size();
            destinations.insert(destinations.end(), table->second.begin(), table->second.end());
            std::ranges::sort(destinations);
            destinations.erase(std::unique(destinations.begin(), destinations.end()), destinations.end());
            discovered_new_dispatch_edges |= destinations.size() != before;
        }
        auto& table_loads = switch_table_loads[candidate.table];
        if (!std::ranges::contains(table_loads, candidate.load))
            table_loads.push_back(candidate.load);
        auto& references = references_by_address[candidate.load];
        if (std::ranges::none_of(references, [&](const auto& reference) {
                return reference.target == candidate.table && !masm::is_function_reference(reference.kind);
            })) {
            core::Reference reference;
            reference.source = candidate.load;
            reference.target = candidate.table;
            reference.kind = core::ReferenceKind::read_indirect;
            references.push_back(std::move(reference));
        }
        record_switch_candidate(candidate, "accepted", table->second.size(), 0U,
                                capture_extent, symbol_boundary_distance);
        switch_table_relocated_base_reload_count += candidate.uses_reloaded_image_base ? 1U : 0U;
        }
        if (!captured_new_case_instructions && !discovered_new_dispatch_edges)
            continue;

        if (captured_new_case_instructions)
            materialization_service.order_captured_instructions(input, instruction_locations);
        ++switch_table_discovery_scan_count;
        auto nested_candidates = materialization_service.discover_unseen_switch_table_dispatches(
            input, instruction_locations, references_by_address, discovered_switch_dispatches,
            &switch_discovery_stats);
        std::vector<core::Address> nested_table_addresses;
        for (auto& nested : nested_candidates) {
            if (switch_candidates.size() >= masm::capture_limits.instructions)
                throw RpcError{-32001, "Nested MASM switch-table candidates exceeded the bounded instruction budget"};
            ++recursive_switch_table_candidate_count;
            if (switch_starts.emplace(nested.table).second && !target_memory_regions.contains(nested.table))
                nested_table_addresses.push_back(nested.table);
            switch_candidates.push_back(std::move(nested));
        }
        if (!nested_table_addresses.empty()) {
            auto nested_regions = capture_regions(nested_table_addresses);
            target_memory_regions.merge(nested_regions);
        }
    }
    switch_table_span->attribute("recode.source.masm.candidate_count",
                                 static_cast<std::int64_t>(switch_candidates.size()));
    switch_table_span->attribute("recode.source.masm.table_base_count",
                                 static_cast<std::int64_t>(switch_starts.size()));
    switch_table_span->attribute("recode.source.masm.table_read_count",
                                 static_cast<std::int64_t>(switch_table_read_count));
    switch_table_span->attribute("recode.source.masm.capture_bytes",
                                 static_cast<std::int64_t>(switch_table_capture_bytes));
    switch_table_span->attribute("recode.source.masm.resolved_table_count",
                                 static_cast<std::int64_t>(switch_table_resolved_count));
    switch_table_span->attribute("recode.source.masm.slot_count", static_cast<std::int64_t>(switch_table_slot_count));
    switch_table_span->attribute("recode.source.masm.supplemental_instruction_count",
                                 static_cast<std::int64_t>(supplemental_switch_instruction_count));
    switch_table_span->attribute("recode.source.masm.discovery_scan_count",
                                 static_cast<std::int64_t>(switch_table_discovery_scan_count));
    switch_table_span->attribute("recode.source.masm.recursive_candidate_count",
                                 static_cast<std::int64_t>(recursive_switch_table_candidate_count));
    switch_table_span->attribute("recode.source.masm.discovery.image_base_anchor_count",
                                 static_cast<std::int64_t>(switch_discovery_stats.image_base_anchor_count));
    switch_table_span->attribute("recode.source.masm.discovery.parsed_table_load_count",
                                 static_cast<std::int64_t>(switch_discovery_stats.parsed_table_load_count));
    switch_table_span->attribute("recode.source.masm.discovery.load_without_image_base_count",
                                 static_cast<std::int64_t>(switch_discovery_stats.load_without_image_base_count));
    switch_table_span->attribute("recode.source.masm.discovery.suffix_start_missing_count",
                                 static_cast<std::int64_t>(switch_discovery_stats.suffix_start_missing_count));
    switch_table_span->attribute("recode.source.masm.discovery.suffix_instruction_count",
                                 static_cast<std::int64_t>(switch_discovery_stats.suffix_instruction_count));
    switch_table_span->attribute("recode.source.masm.discovery.suffix_control_flow_stop_count",
                                 static_cast<std::int64_t>(switch_discovery_stats.suffix_control_flow_stop_count));
    switch_table_span->attribute("recode.source.masm.discovery.suffix_lost_value_stop_count",
                                 static_cast<std::int64_t>(switch_discovery_stats.suffix_lost_value_stop_count));
    switch_table_span->attribute("recode.source.masm.discovery.suffix_path_end_count",
                                 static_cast<std::int64_t>(switch_discovery_stats.suffix_path_end_count));
    switch_table_span->attribute("recode.source.masm.discovery.suffix_indirect_jump_count",
                                 static_cast<std::int64_t>(switch_discovery_stats.suffix_indirect_jump_count));
    switch_table_span->attribute("recode.source.masm.discovery.suffix_unmatched_jump_count",
                                 static_cast<std::int64_t>(switch_discovery_stats.suffix_unmatched_jump_count));
    switch_table_span->attribute("recode.source.masm.discovery.candidate_count",
                                 static_cast<std::int64_t>(switch_discovery_stats.candidate_count));
    switch_table_span->attribute("recode.source.masm.relocated_base_reload_count",
                                 static_cast<std::int64_t>(switch_table_relocated_base_reload_count));
    if (switch_table_relocated_base_reload_count != 0U)
        telemetry::log(telemetry::Severity::debug, "source", "Resolved MASM switch dispatches with image-base reloads",
                       std::array{telemetry::Field{"recode.source.masm.relocated_base_reload_count",
                           static_cast<std::int64_t>(switch_table_relocated_base_reload_count)}});
    switch_table_span->result("switch_tables_resolved");
    switch_table_span.reset();
    const auto previous_synthesized_branch_reference_count = synthesized_direct_branch_reference_count;
    auto newly_referenced_branch_targets = append_direct_branch_references(input.functions);
    captured_references += synthesized_direct_branch_reference_count - previous_synthesized_branch_reference_count;
    if (!newly_referenced_branch_targets.empty()) {
        reference_target_addresses.insert(reference_target_addresses.end(), newly_referenced_branch_targets.begin(),
                                          newly_referenced_branch_targets.end());
        auto recovered_regions = capture_regions(newly_referenced_branch_targets);
        target_memory_regions.merge(recovered_regions);
    }
    // Include direct branches from every captured body in the same bounded target-closure walk. A switch-case
    // block can branch to another unowned basic block that is neither a table entry nor an LEA-addressed target.
    std::set<core::Address> address_taken_code_candidates;
    const auto unmaterialized_branch_targets = masm::unmaterialized_direct_branch_targets(input);
    address_taken_code_candidates.insert(unmaterialized_branch_targets.begin(), unmaterialized_branch_targets.end());
    for (const auto& [source_address, references] : references_by_address) {
        const auto locations = instruction_locations.find(source_address);
        if (locations == instruction_locations.end())
            continue;
        for (const auto& reference : references) {
            if (!reference.target || reference.external || masm::is_function_reference(reference.kind))
                continue;
            const auto target_region = target_memory_regions.find(*reference.target);
            if (target_region == target_memory_regions.end() || !target_region->second.initialized ||
                !target_region->second.permissions.executable)
                continue;
            for (const auto& [function_index, instruction_index] : locations->second) {
                if (function_index >= input.functions.size() ||
                    instruction_index >= input.functions[function_index].instructions.size())
                    continue;
                const auto& instruction = input.functions[function_index].instructions[instruction_index];
                const auto first_token = std::string_view{instruction.assembly}.substr(
                    0U, instruction.assembly.find_first_of(" \t"));
                if (!std::ranges::equal(first_token, std::string_view{"LEA"},
                                        [](unsigned char left, unsigned char right) {
                                            return std::toupper(left) == std::toupper(right);
                                        }))
                    continue;
                const auto literal_target = masm::references::resolve_static_memory_operand_target(
                    instruction.assembly, reference.target->space, target_region->second,
                    input.preferred_image_base);
                if (literal_target == reference.target)
                    address_taken_code_candidates.emplace(*reference.target);
            }
        }
    }
    telemetry::Span address_taken_code_span{"source.file.masm.address_taken_code_targets",
                                             telemetry::current_operation_id(),
                                             telemetry::SpanKind::internal, "source"};
    address_taken_code_span.attribute("recode.source.masm.path", source_file.relative_path);
    address_taken_code_span.attribute("recode.source.masm.candidate_count",
                                      static_cast<std::int64_t>(address_taken_code_candidates.size()));
    std::vector<core::Address> address_taken_code_addresses(address_taken_code_candidates.begin(),
                                                            address_taken_code_candidates.end());
    std::string address_taken_code_candidate_sample;
    constexpr std::size_t address_taken_code_telemetry_sample_limit{16U};
    for (std::size_t index{}; index < std::min(address_taken_code_addresses.size(),
                                               address_taken_code_telemetry_sample_limit); ++index) {
        if (!address_taken_code_candidate_sample.empty())
            address_taken_code_candidate_sample.push_back(',');
        address_taken_code_candidate_sample += address_taken_code_addresses[index].space.name() + ":" +
            std::format("{:x}", address_taken_code_addresses[index].offset);
    }
    address_taken_code_span.attribute("recode.source.masm.candidate_address_sample",
                                      std::move(address_taken_code_candidate_sample));
    std::set<core::Address> function_owned_code_targets;
    constexpr std::size_t code_target_owner_batch_size{256U};
    for (std::size_t offset{}; offset < address_taken_code_addresses.size(); offset += code_target_owner_batch_size) {
        const auto count = std::min(code_target_owner_batch_size, address_taken_code_addresses.size() - offset);
        const auto owners = project_provider.function_candidates_containing_batch(
            std::span<const core::Address>{address_taken_code_addresses}.subspan(offset, count));
        if (!owners)
            throw RpcError{-32001, "Unable to resolve address-taken MASM code owners: " + owners.error().message};
        for (const auto& owner : *owners)
            if (owner.address_index < count && owner.function.body.contains(
                    address_taken_code_addresses[offset + owner.address_index]))
                function_owned_code_targets.emplace(address_taken_code_addresses[offset + owner.address_index]);
    }

    std::size_t captured_address_taken_code_target_count{};
    std::size_t captured_address_taken_code_instruction_count{};
    std::size_t captured_address_taken_code_reference_count{};
    std::size_t missing_address_taken_code_listing_start_count{};
    std::size_t decoded_address_taken_code_target_count{};
    std::size_t rejected_address_taken_code_decode_count{};
    std::size_t function_owned_address_taken_code_target_count{};
    std::size_t transitive_address_taken_code_target_count{};
    std::string rejected_address_taken_code_target_sample;
    std::set<core::Address> scheduled_address_taken_code_targets(address_taken_code_candidates);
    for (std::size_t address_index{}; address_index < address_taken_code_addresses.size(); ++address_index) {
        const auto address = address_taken_code_addresses[address_index];
        if (function_owned_code_targets.contains(address)) {
            ++function_owned_address_taken_code_target_count;
            continue;
        }
        const auto region = target_memory_regions.find(address);
        if (region == target_memory_regions.end() || !region->second.initialized ||
            !region->second.permissions.executable || address.offset > region->second.range.end.offset)
            continue;
        auto listing = detail::capture_address_taken_code_target_listing(
            project_provider, address, region->second, {}, {}, input.preferred_image_base);
        if (!listing)
            throw RpcError{-32001, "Unable to inspect an address-taken MASM code target: " + listing.error().message};
        if (listing->missing_listing_start)
            ++missing_address_taken_code_listing_start_count;
        if (listing->decoded)
            ++decoded_address_taken_code_target_count;
        if (listing->rejected_decode)
            ++rejected_address_taken_code_decode_count;

        const auto entity_id = "masm.address_taken_code." + address.space.name() + ":" +
                               std::format("{:x}", address.offset);
        const auto link_name = masm::local_function_link_name(address, "address-taken-code");
        auto captured = materialization_service.capture_address_taken_code_target(
            listing->records, address, entity_id, link_name);
        if (!captured) {
            if (rejected_address_taken_code_target_sample.empty() ||
                std::ranges::count(rejected_address_taken_code_target_sample, ',') + 1U < 4U) {
                if (!rejected_address_taken_code_target_sample.empty())
                    rejected_address_taken_code_target_sample.push_back(',');
                rejected_address_taken_code_target_sample += address.space.name() + ":" +
                    std::format("{:x}", address.offset) + ":rows=" + std::to_string(listing->records.size()) +
                    ":missing=" + (listing->missing_listing_start ? "1" : "0") +
                    ":decoded=" + (listing->decoded ? "1" : "0");
                std::size_t flow_sample_count{};
                for (const auto& row : listing->records) {
                    if (flow_sample_count++ >= 6U)
                        break;
                    const auto& instruction = row.instruction;
                    rejected_address_taken_code_target_sample += std::format(
                        ":{:x}/{}/{}/{}/{}", instruction.key.address.offset, instruction.mnemonic,
                        std::to_underlying(instruction.flow.kind), instruction.flow.has_fallthrough ? 1U : 0U,
                        instruction.flow.target ? std::format("{:x}", instruction.flow.target->offset) : "-");
                }
            }
            telemetry::log(telemetry::Severity::warning, "source",
                           "MASM could not prove a bounded terminal body for an address-taken executable target",
                           std::array{telemetry::Field{"recode.source.file.relative_path", source_file.relative_path},
                                      telemetry::Field{"recode.source.masm.code_target_address",
                                                       static_cast<std::int64_t>(address.offset)}});
            continue;
        }
        if (input.functions.size() >= masm::capture_limits.functions ||
            captured->function.instructions.size() > masm::capture_limits.instructions - instruction_count)
            throw RpcError{-32001, "Address-taken MASM code targets exceed the bounded per-file function/instruction budget."};
        const auto new_instruction_bytes = std::ranges::fold_left(
            captured->function.instructions, std::size_t{}, [](std::size_t total, const masm::Instruction& instruction) {
                return total + instruction.bytes.size();
            });
        if (new_instruction_bytes > masm::capture_limits.instruction_bytes - instruction_bytes)
            throw RpcError{-32001, "Address-taken MASM code targets exceed the bounded per-file byte budget."};
        const auto function_index = input.functions.size();
        const auto function_entity_id = captured->function.entity_id;
        const auto function_link_name = captured->function.msvc_link_name;
        std::vector<core::Address> target_references;
        for (std::size_t instruction_index{}; instruction_index < captured->function.instructions.size();
             ++instruction_index) {
            const auto& instruction = captured->function.instructions[instruction_index];
            instruction_locations[instruction.address].emplace_back(function_index, instruction_index);
        }
        const auto& last_instruction = captured->function.instructions.back();
        if (last_instruction.bytes.empty() ||
            last_instruction.address.offset > std::numeric_limits<std::uint64_t>::max() -
                                                  (last_instruction.bytes.size() - 1U))
            throw RpcError{-32001, "An address-taken MASM code target has an invalid terminal instruction range."};
        const core::AddressRange code_range{
            address, core::Address{address.space, last_instruction.address.offset + last_instruction.bytes.size() - 1U}};
        std::vector<core::Reference> code_references;
        const auto code_reference_capture = project_provider.capture_masm_references_in_range(
            code_range, {}, [&](const core::Reference& reference) -> core::Result<void> {
                if (code_references.size() >= masm::capture_limits.references)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "An address-taken MASM code target exceeds the reference capture budget"));
                code_references.push_back(reference);
                return {};
            }, 256U);
        if (!code_reference_capture)
            throw RpcError{-32001, "Unable to capture references in an address-taken MASM code target: " +
                                       code_reference_capture.error().message};
        for (const auto& reference : listing->decoded_operand_references)
            if (std::ranges::none_of(code_references, [&](const core::Reference& existing) {
                    return existing.source == reference.source && existing.target == reference.target;
                }))
                code_references.push_back(reference);
        for (const auto& reference : captured->control_references)
            if (std::ranges::none_of(code_references, [&](const core::Reference& existing) {
                    return existing.source == reference.source && existing.target == reference.target &&
                           existing.kind == reference.kind;
                }))
                code_references.push_back(reference);
        for (auto& reference : masm::direct_branch_references(captured->function))
            if (std::ranges::none_of(code_references, [&](const core::Reference& existing) {
                    return existing.source == reference.source && existing.target == reference.target &&
                           existing.kind == reference.kind;
                }))
                code_references.push_back(std::move(reference));
        for (const auto& reference : code_references) {
            references_by_address[reference.source].push_back(reference);
            if (reference.target) {
                reference_target_addresses.push_back(*reference.target);
                target_references.push_back(*reference.target);
            }
        }
        if (!target_references.empty()) {
            auto added_regions = capture_regions(target_references);
            target_memory_regions.merge(added_regions);
        }
        // Keep address-taken bodies complete when their terminal transfer reaches another unowned executable
        // block. This is the same bounded closure used for data-section references; without it the later local
        // reference fallback emits a RET for the missing target and changes tail-call behavior.
        auto discovered_targets = materialization_service.address_taken_code_target_reference_targets(
            *captured, code_references);
        std::erase_if(discovered_targets, [&](const core::Address& target) {
            return scheduled_address_taken_code_targets.contains(target) ||
                   function_owned_code_targets.contains(target) || instruction_locations.contains(target);
        });
        std::ranges::sort(discovered_targets);
        discovered_targets.erase(std::unique(discovered_targets.begin(), discovered_targets.end()),
                                 discovered_targets.end());
        if (discovered_targets.size() > masm::capture_limits.functions -
                                            std::min(scheduled_address_taken_code_targets.size(),
                                                     masm::capture_limits.functions))
            throw RpcError{-32001, "Address-taken MASM code target closure exceeds the bounded per-file function budget."};
        std::set<core::Address> newly_function_owned_targets;
        for (std::size_t offset{}; offset < discovered_targets.size(); offset += code_target_owner_batch_size) {
            const auto count = std::min(code_target_owner_batch_size, discovered_targets.size() - offset);
            const auto owners = project_provider.function_candidates_containing_batch(
                std::span<const core::Address>{discovered_targets}.subspan(offset, count));
            if (!owners)
                throw RpcError{-32001, "Unable to resolve transitive MASM code target owners: " +
                                           owners.error().message};
            for (const auto& owner : *owners)
                if (owner.address_index < count && owner.function.body.contains(discovered_targets[offset + owner.address_index]))
                    newly_function_owned_targets.emplace(discovered_targets[offset + owner.address_index]);
        }
        function_owned_code_targets.insert(newly_function_owned_targets.begin(), newly_function_owned_targets.end());
        function_owned_address_taken_code_target_count += newly_function_owned_targets.size();
        std::vector<core::Address> unmapped_targets;
        for (const auto& target : discovered_targets)
            if (!target_memory_regions.contains(target))
                unmapped_targets.push_back(target);
        auto added_target_regions = capture_regions(unmapped_targets);
        target_memory_regions.merge(added_target_regions);
        for (const auto& target : discovered_targets) {
            if (newly_function_owned_targets.contains(target))
                continue;
            const auto target_region = target_memory_regions.find(target);
            if (target_region == target_memory_regions.end() || !target_region->second.initialized ||
                !target_region->second.permissions.executable)
                continue;
            if (scheduled_address_taken_code_targets.emplace(target).second) {
                address_taken_code_addresses.push_back(target);
                ++transitive_address_taken_code_target_count;
            }
        }
        link_names_by_entity.emplace(function_entity_id, function_link_name);
        address_taken_code_entity_ids.emplace(address, function_entity_id);
        captured_address_taken_code_instruction_count += captured->function.instructions.size();
        instruction_count += captured->function.instructions.size();
        instruction_bytes += new_instruction_bytes;
        input.functions.push_back(std::move(captured->function));
        ++captured_address_taken_code_target_count;
        captured_address_taken_code_reference_count += code_references.size();
    }
    address_taken_code_span.attribute("recode.source.masm.captured_target_count",
                                      static_cast<std::int64_t>(captured_address_taken_code_target_count));
    address_taken_code_span.attribute("recode.source.masm.captured_instruction_count",
                                      static_cast<std::int64_t>(captured_address_taken_code_instruction_count));
    address_taken_code_span.attribute("recode.source.masm.captured_reference_count",
                                      static_cast<std::int64_t>(captured_address_taken_code_reference_count));
    address_taken_code_span.attribute("recode.source.masm.missing_listing_start_count",
                                      static_cast<std::int64_t>(missing_address_taken_code_listing_start_count));
    address_taken_code_span.attribute("recode.source.masm.decoded_target_count",
                                      static_cast<std::int64_t>(decoded_address_taken_code_target_count));
    address_taken_code_span.attribute("recode.source.masm.rejected_decode_count",
                                      static_cast<std::int64_t>(rejected_address_taken_code_decode_count));
    address_taken_code_span.attribute("recode.source.masm.function_owned_target_count",
                                      static_cast<std::int64_t>(function_owned_address_taken_code_target_count));
    address_taken_code_span.attribute("recode.source.masm.transitive_target_count",
                                      static_cast<std::int64_t>(transitive_address_taken_code_target_count));
    address_taken_code_span.attribute("recode.source.masm.rejected_target_sample",
                                      std::move(rejected_address_taken_code_target_sample));
    address_taken_code_span.result("address_taken_targets_resolved");

    std::optional<telemetry::Span> read_only_capture_span{std::in_place, "source.file.masm.read_only_capture",
        telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
    read_only_capture_span->attribute("recode.source.masm.path", source_file.relative_path);
    std::map<core::Address, masm::MemoryReadRequirements> memory_reads;
    std::set<std::pair<core::Address, core::Address>> copy_read_edges;
    std::size_t guarded_indexed_read_count{};
    std::size_t guarded_indexed_read_bytes{};
    // A verified dispatch table is data even when the PE section carrying it is marked executable. The ordinary
    // reference scanner intentionally skips executable bytes, so add these evidence-backed reads explicitly.
    for (const auto& [table, loads] : switch_table_loads) {
        memory_reads[table].include(masm::MemoryReadRequirements{sizeof(std::uint32_t), true, false});
        for (const auto& load : loads)
            copy_read_edges.emplace(load, table);
    }
    for (const auto& [source_address, references] : references_by_address) {
        const auto locations = instruction_locations.find(source_address);
        if (locations == instruction_locations.end())
            continue;
        for (const auto& reference : references) {
            if (!reference.target)
                continue;
            const auto region = target_memory_regions.find(*reference.target);
            if (region == target_memory_regions.end() ||
                data_sections::can_emit_section_address_anchor(region->second))
                continue;
            for (const auto& [function_index, instruction_index] : locations->second) {
                const auto& instruction = input.functions[function_index].instructions[instruction_index];
                const auto requirements = masm::classify_read_only_memory_read(
                    instruction, reference, region->second, input.preferred_image_base,
                    input.functions[function_index].instructions, instruction_index);
                if (!requirements)
                    continue;
                if (requirements->bounded_indexed_bytes) {
                    ++guarded_indexed_read_count;
                    guarded_indexed_read_bytes += *requirements->bounded_indexed_bytes;
                }
                memory_reads[*reference.target].include(*requirements);
                copy_read_edges.emplace(source_address, *reference.target);
            }
        }
    }
    read_only_capture_span->attribute("recode.source.masm.memory_read_candidate_count",
                                      static_cast<std::int64_t>(memory_reads.size()));
    read_only_capture_span->attribute("recode.source.masm.guarded_indexed_read_count",
                                      static_cast<std::int64_t>(guarded_indexed_read_count));
    read_only_capture_span->attribute("recode.source.masm.guarded_indexed_read_bytes",
                                      static_cast<std::int64_t>(guarded_indexed_read_bytes));

    std::vector<core::Address> embedded_region_addresses;
    std::size_t copied_bytes{};
    std::size_t embedded_reference_count{};
    std::size_t embedded_reference_page_count{};
    std::size_t heuristic_range_count{};
    std::size_t read_only_memory_read_failure_count{};
    std::size_t read_only_range_count{};
    std::size_t copied_relocation_count{};
    std::size_t overlapping_relocation_count{};
    for (const auto& [address, read] : memory_reads) {
        const auto& region = target_memory_regions.at(address);
        auto size = read.width;
        const auto section_remaining = std::min<std::uint64_t>(masm::capture_limits.read_only_data_range_bytes - 1U,
                                                               region.range.end.offset - address.offset) + 1U;
        const auto table = switch_slots.find(address);
        if (table != switch_slots.end()) {
            size = std::max(size, table->second.size() * 4U);
        } else if (read.bounded_indexed_bytes) {
            // A proven range guard supplies an exact finite span. Do not truncate it at interior Listing symbols.
            size = std::max(read.width, *read.bounded_indexed_bytes);
        } else if (read.indexed || read.address_only) {
            // Prefer explicit Listing extents. Otherwise seek once to each nearest real boundary; these indexed
            // first-row lookups do not hydrate a list of unrelated symbols, functions, or data objects.
            size = std::max<std::size_t>(size, 1U);
            const auto objects = project_provider.data_objects_covering_addresses(
                std::span<const core::Address>{&address, 1U});
            const auto object = objects ? std::ranges::find_if(*objects, [&](const auto& item) {
                // Indexed data often arrives as adjacent scalar Listing rows, not as an array root. One slot
                // is not evidence that the indexed object ends there. A typed string already knows its extent.
                return item.range.contains(address) && (item.string_value || !read.indexed ||
                       item.range.end.offset - address.offset >= read.width);
            }) : std::vector<core::DataObject>::const_iterator{};
            if (objects && object != objects->end()) {
                size = static_cast<std::size_t>(std::min(section_remaining - 1U,
                    object->range.end.offset - address.offset) + 1U);
            } else if (section_remaining > size) {
                ++heuristic_range_count;
                const core::Address next{address.space, address.offset + 1U};
                const core::Address last{address.space, address.offset + section_remaining - 1U};
                auto end = section_remaining;
                const auto bound = [&](const core::Address& boundary) {
                    if (boundary.space == address.space && boundary.offset > address.offset)
                        end = std::min(end, boundary.offset - address.offset);
                };
                using AddressKind = core::contracts::ProjectModelAddressPageKind;
                const auto symbols = project_provider.project_model_address_cursor_page(
                    {AddressKind::symbols, next, {}, 1U});
                if (symbols)
                    for (const auto& symbol : std::get<std::vector<core::Symbol>>(symbols->rows))
                        if (symbol.address)
                            bound(*symbol.address);
                const auto entries = project_provider.project_model_address_cursor_page(
                    {AddressKind::function_entries, next, {}, 1U});
                if (entries)
                    for (const auto& function : std::get<std::vector<core::FunctionSnapshot>>(entries->rows))
                        bound(function.key.entry);
                const auto next_objects = project_provider.data_objects_in_range_page({next, last}, {}, 1U);
                if (next_objects && !next_objects->objects.empty()) {
                    const auto& next_object = next_objects->objects.front();
                    if (next_object.string_value || (!read.indexed && next_object.range.start.offset > address.offset) ||
                        next_object.range.end.offset - next_object.range.start.offset >= read.width)
                        bound(next_object.range.start);
                }
                size = static_cast<std::size_t>(end);
            }
            size = std::max(size, read.width);
        }
        if (size == 0U || size > section_remaining || size > masm::capture_limits.read_only_data_bytes - copied_bytes)
            continue;

        // A fixed read may overlap only part of an address field. Read a short halo to recognize the full
        // field, but never extend the bytes published for a fixed operand to include that halo.
        const auto before = std::min<std::uint64_t>(7U, address.offset - region.range.start.offset);
        const auto after = std::min<std::uint64_t>(7U, region.range.end.offset - address.offset - (size - 1U));
        const core::Address capture_start{address.space, address.offset - before};
            const auto bytes = project_provider.read_project_memory(capture_start, before + size + after);
        if (!bytes || bytes->size() != before + size + after) {
            ++read_only_memory_read_failure_count;
            continue;
        }
        const auto raw = bytes->values();
        auto label = table != switch_slots.end() ? "_recode_jt_" + address.space.name() + '_' +
                                                    std::format("{:x}", address.offset)
                                                  : masm::local_read_only_data_label(address);
        masm::ReadOnlyData copy{address, std::move(label),
            {raw.begin() + before, raw.begin() + before + size},
            static_cast<std::uint32_t>(std::bit_floor(std::min<std::size_t>(16U, size))), {},
            table != switch_slots.end()};
        std::vector<core::Address> switch_targets;
        if (table != switch_slots.end())
            switch_targets = table->second;
        std::vector<core::Reference> copied_references;
        const core::Address capture_end{address.space, address.offset + size - 1U};
        const auto reference_capture = project_provider.capture_masm_references_in_range(
            {capture_start, capture_end}, {}, [&](const core::Reference& edge) -> core::Result<void> {
                if (++embedded_reference_count > masm::capture_limits.references)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "MASM copied storage exceeds its 8192-reference working-set bound"));
                copied_references.push_back(edge);
                return {};
            }, 256U);
        if (!reference_capture)
            throw RpcError{-32001, "Unable to inspect references in a MASM memory copy: " +
                                       reference_capture.error().message};
        embedded_reference_page_count += reference_capture->page_count;
        telemetry::Span relocation_plan_span{"source.file.masm.relocation_planning",
            telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
        relocation_plan_span.attribute("recode.source.masm.copied_bytes", static_cast<std::int64_t>(size));
        relocation_plan_span.attribute("recode.source.masm.reference_row_count",
                                       static_cast<std::int64_t>(copied_references.size()));
        relocation_plan_span.attribute("recode.source.masm.switch_table_slot_count",
                                       static_cast<std::int64_t>(switch_targets.size()));
        const auto relocation_plan = materialization_service.plan_memory_copy_relocations(
            copy, capture_start, before, raw, copied_references, switch_targets, input.preferred_image_base,
            instruction_locations);
        if (!relocation_plan) {
            relocation_plan_span.attribute("recode.source.masm.error", relocation_plan.error().message);
            relocation_plan_span.result("failed");
            throw RpcError{-32001, "Unable to plan MASM memory-copy relocations: " +
                                       relocation_plan.error().message};
        }
        relocation_plan_span.attribute("recode.source.masm.relocation_count",
                                       static_cast<std::int64_t>(relocation_plan->relocations.size()));
        relocation_plan_span.attribute("recode.source.masm.overlapping_field_count",
                                       static_cast<std::int64_t>(relocation_plan->overlapping_field_count));
        relocation_plan_span.result("planned");
        copy.relocations = relocation_plan->relocations;
        embedded_region_addresses.insert(embedded_region_addresses.end(), relocation_plan->target_addresses.begin(),
                                         relocation_plan->target_addresses.end());
        reference_target_addresses.insert(reference_target_addresses.end(), relocation_plan->target_addresses.begin(),
                                          relocation_plan->target_addresses.end());
        reference_target_ids.insert(reference_target_ids.end(), relocation_plan->target_entity_ids.begin(),
                                    relocation_plan->target_entity_ids.end());
        copied_relocation_count += copy.relocations.size();
        overlapping_relocation_count += relocation_plan->overlapping_field_count;
        copied_bytes += size;
        input.read_only_data.push_back(std::move(copy));
        ++read_only_range_count;
    }
    read_only_capture_span->attribute("recode.source.masm.memory_read_failure_count",
                                      static_cast<std::int64_t>(read_only_memory_read_failure_count));
    read_only_capture_span->attribute("recode.source.masm.copied_range_count",
                                      static_cast<std::int64_t>(read_only_range_count));
    read_only_capture_span->attribute("recode.source.masm.copied_bytes", static_cast<std::int64_t>(copied_bytes));
    read_only_capture_span->attribute("recode.source.masm.embedded_reference_count",
                                      static_cast<std::int64_t>(embedded_reference_count));
    read_only_capture_span->attribute("recode.source.masm.embedded_reference_page_count",
                                      static_cast<std::int64_t>(embedded_reference_page_count));
    read_only_capture_span->attribute("recode.source.masm.relocation_count",
                                      static_cast<std::int64_t>(copied_relocation_count));
    read_only_capture_span->attribute("recode.source.masm.overlapping_relocation_count",
                                      static_cast<std::int64_t>(overlapping_relocation_count));
    read_only_capture_span->attribute("recode.source.masm.heuristic_range_count",
                                      static_cast<std::int64_t>(heuristic_range_count));
    read_only_capture_span->result("read_only_ranges_captured");
    read_only_capture_span.reset();
    target_memory_regions.merge(capture_regions(embedded_region_addresses));
    std::ranges::sort(reference_target_addresses);
    reference_target_addresses.erase(std::unique(reference_target_addresses.begin(), reference_target_addresses.end()),
                                     reference_target_addresses.end());
    capture_span->attribute("recode.source.masm.function_count", static_cast<std::int64_t>(functions.size()));
    capture_span->attribute("recode.source.masm.instruction_count", static_cast<std::int64_t>(instruction_count));
    capture_span->attribute("recode.source.masm.reference_count", static_cast<std::int64_t>(captured_references));
    capture_span->attribute("recode.source.masm.read_only_range_count",
                             static_cast<std::int64_t>(input.read_only_data.size()));
    capture_span->attribute("recode.source.masm.captured_data_bytes", static_cast<std::int64_t>(copied_bytes));
    capture_span->result("captured");
    capture_span.reset();
    std::optional<telemetry::Span> global_resolution_span{std::in_place,
        "source.file.masm.global_resolution", telemetry::current_operation_id(),
        telemetry::SpanKind::internal, "source"};
    global_resolution_span->attribute("recode.source.masm.path", source_file.relative_path);
    global_resolution_span->attribute("recode.source.masm.address_target_count",
                                      static_cast<std::int64_t>(reference_target_addresses.size()));
    // Load bounded ownership candidates. A preceding candidate only owns a reference inside its declared storage.
    // Addresses in the gaps use the emitted section's checked offset instead.
    const auto nearest_globals = project_provider.nearest_generated_global_symbols_at_or_before(
        reference_target_addresses);
    if (!nearest_globals)
        throw RpcError{-32001, "Unable to resolve nearest generated MASM global owners: " +
                                   nearest_globals.error().message};
    global_resolution_span->attribute("recode.source.masm.nearest_global_count",
                                      static_cast<std::int64_t>(nearest_globals->size()));
    for (const auto& symbol : *nearest_globals)
        if (!symbol.id.value().empty())
            reference_global_symbol_ids.insert(symbol.id.value());

    std::vector<core::AddressRange> reference_target_ranges;
    reference_target_ranges.reserve(reference_target_addresses.size());
    for (const auto& address : reference_target_addresses)
        reference_target_ranges.emplace_back(address, address);
    constexpr std::size_t reference_symbol_range_batch_size{
        core::contracts::maximum_project_model_symbol_address_ranges};
    for (std::size_t offset{}; offset < reference_target_ranges.size(); offset += reference_symbol_range_batch_size) {
        const auto count = std::min(reference_symbol_range_batch_size, reference_target_ranges.size() - offset);
        const auto ranges = std::span<const core::AddressRange>{reference_target_ranges}.subspan(offset, count);
        for (const auto kind : {core::SymbolKind::data, core::SymbolKind::label, core::SymbolKind::external}) {
            const auto symbols = project_provider.symbols_of_kind_in_address_ranges(kind, ranges);
            if (!symbols)
                throw RpcError{-32001, "Unable to resolve address-backed MASM symbols: " + symbols.error().message};
            for (const auto& symbol : *symbols) {
                if (!symbol.address || symbol.id.value().empty())
                    continue;
                reference_symbol_ids_by_address[*symbol.address].push_back(symbol.id.value());
                reference_target_ids.push_back(symbol.id.value());
                if (kind != core::SymbolKind::external)
                    reference_global_symbol_ids.emplace(symbol.id.value());
            }
        }
    }
    for (auto& [address, ids] : reference_symbol_ids_by_address) {
        static_cast<void>(address);
        std::ranges::sort(ids);
        ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    }

    std::map<core::Address, std::string> function_ids_by_reference_address;
    std::map<core::AddressSpaceId, std::vector<core::Address>> function_addresses_by_space;
    for (const auto& address : reference_target_addresses)
        function_addresses_by_space[address.space].push_back(address);
    for (const auto& [space, addresses] : function_addresses_by_space) {
        static_cast<void>(space);
        for (std::size_t offset{}; offset < addresses.size();
             offset += core::contracts::maximum_function_prototype_lookup_batch_size) {
            const auto count = std::min(core::contracts::maximum_function_prototype_lookup_batch_size,
                                        addresses.size() - offset);
            const auto selected = project_provider.function_prototypes_at(
                std::span<const core::Address>{addresses}.subspan(offset, count));
            if (!selected)
                throw RpcError{-32001, "Unable to resolve address-backed MASM function references: " +
                                           selected.error().message};
            for (const auto& function : *selected) {
                function_ids_by_reference_address.emplace(function.entry, function.identity.value());
                reference_target_ids.push_back(function.identity.value());
            }
        }
    }

    std::ranges::sort(reference_target_ids);
    reference_target_ids.erase(std::unique(reference_target_ids.begin(), reference_target_ids.end()),
                               reference_target_ids.end());
    if (reference_target_ids.size() > 4096U)
        throw RpcError{-32001, "MASM reference target set exceeds the bounded 4096-identity resolver limit."};
    auto selected_referenced_functions = project_provider.load_referenced_masm_functions(reference_target_ids);
    if (!selected_referenced_functions)
        throw RpcError{-32001, "Unable to resolve MASM function reference targets: " +
                                   selected_referenced_functions.error().message};
    auto referenced_functions = std::move(*selected_referenced_functions);
    std::vector<core::Symbol> referenced_symbols;
    constexpr std::size_t symbol_batch_size{core::contracts::maximum_project_model_symbol_descriptor_lookup_count};
    for (std::size_t offset{}; offset < reference_target_ids.size(); offset += symbol_batch_size) {
        const auto count = std::min(symbol_batch_size, reference_target_ids.size() - offset);
        const auto selected_symbols = project_provider.symbols_by_identity_checked(
            std::span<const std::string>{reference_target_ids}.subspan(offset, count));
        if (!selected_symbols)
            throw RpcError{-32001, "Unable to resolve MASM symbol reference targets: " +
                                       selected_symbols.error().message};
        referenced_symbols.insert(referenced_symbols.end(), selected_symbols->begin(), selected_symbols->end());
    }
    // Definitions reuse ABI identities produced by the same source generation. A stored external_identity can name
    // the original binary symbol rather than the generated C++ definition, so generated identities take precedence.
    std::vector<std::string> referenced_function_ids;
    for (const auto& function : referenced_functions)
        if (!link_names_by_entity.contains(function.key.entity.value()) && !function.external &&
            !function.body.ranges().empty())
            referenced_function_ids.push_back(function.key.entity.value());
    std::ranges::sort(referenced_function_ids);
    referenced_function_ids.erase(std::unique(referenced_function_ids.begin(), referenced_function_ids.end()),
                                  referenced_function_ids.end());
    std::size_t referenced_function_linkage_count{};
    telemetry::Span referenced_linkage_span{"source.file.masm.referenced_linkage_resolution",
                                             telemetry::current_operation_id(),
                                             telemetry::SpanKind::internal, "source"};
    referenced_linkage_span.attribute("recode.source.masm.path", source_file.relative_path);
    referenced_linkage_span.attribute("recode.source.masm.referenced_function_count",
                                      static_cast<std::int64_t>(referenced_function_ids.size()));
    constexpr std::size_t function_linkage_batch_size{500U};
    for (std::size_t offset{}; !source_file.assembly_only && offset < referenced_function_ids.size();
         offset += function_linkage_batch_size) {
        const auto count = std::min(function_linkage_batch_size, referenced_function_ids.size() - offset);
        const auto linkages = project_provider.source_function_linkages(
            std::span<const std::string>{referenced_function_ids}.subspan(offset, count));
        if (!linkages)
            throw RpcError{-32001, "Unable to resolve generated linker identities for MASM references: " +
                                       linkages.error().message};
        referenced_function_linkage_count += linkages->size();
        for (const auto& linkage : *linkages) {
            if (linkage.link_name.empty())
                throw RpcError{-32001, "Unable to resolve the generated ABI linker identity for " +
                                           linkage.function_id + ": " + linkage.diagnostic};
            link_names_by_entity.insert_or_assign(linkage.function_id, linkage.link_name);
        }
    }
    if (source_file.assembly_only)
        for (const auto& function : referenced_functions)
            if (!function.external && !function.body.ranges().empty())
                link_names_by_entity.try_emplace(function.key.entity.value(),
                    masm::local_function_link_name(function.key.entry, "function-asm"));
    std::vector<std::string> missing_function_linkages;
    for (const auto& function_id : referenced_function_ids)
        if (!link_names_by_entity.contains(function_id))
            missing_function_linkages.push_back(function_id);
    referenced_linkage_span.attribute("recode.source.masm.current_linkage_count",
                                      static_cast<std::int64_t>(referenced_function_linkage_count));
    referenced_linkage_span.attribute("recode.source.masm.missing_linkage_count",
                                      static_cast<std::int64_t>(missing_function_linkages.size()));
    if (!missing_function_linkages.empty()) {
        // Link names must come from the generation that emits each C++ definition. A referenced function without a
        // current row has not finished C++ source materialization yet. First publish the bounded referenced-function
        // source closure, then let that coordinator generate its MASM companions after all of those C++ linkage rows
        // are current. This avoids retry cycles while still producing companions for every called function.
        if (schedule_missing_dependencies) {
            const auto queued = context_.project_state.facade->enqueue_decompilation_refresh(
                {}, missing_function_linkages, false, 0, {}, true, 0U, {}, {}, true, false);
            if (!queued) {
                const core::Error diagnostic = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "MASM companion is waiting for referenced function linker metadata", queued.error().message);
                referenced_linkage_span.fail(diagnostic, "referenced_source_refresh_enqueue");
                throw RpcError{-32001, diagnostic.message + ": " + diagnostic.remediation};
            }
            referenced_linkage_span.attribute("recode.source.masm.refresh_coordinator_queued", true);
            telemetry::log(
                telemetry::Severity::warning, "source",
                "MASM companion is waiting for current linker metadata from referenced functions",
                std::array{telemetry::Field{"recode.source.file.identity", source_file.source_identity.id},
                           telemetry::Field{"recode.source.file.relative_path", source_file.relative_path},
                           telemetry::Field{"recode.source.masm.missing_linkage_count",
                                            static_cast<std::int64_t>(missing_function_linkages.size())}});
            referenced_linkage_span.result("referenced_source_materialization_queued");
        } else {
            referenced_linkage_span.attribute("recode.source.masm.refresh_coordinator_queued", false);
            referenced_linkage_span.result("referenced_source_materialization_still_pending");
        }
        throw RpcError{masm_dependency_pending_error_code,
                       "MASM companion regeneration is waiting for source materialization of " +
                           std::to_string(missing_function_linkages.size()) + " referenced function(s)."};
    }
    referenced_linkage_span.result("current_linker_identities_loaded");
    std::vector<std::string> referenced_type_ids;
    for (const auto& symbol : referenced_symbols)
        if (symbol.data_type)
            referenced_type_ids.push_back(symbol.data_type->value());
    std::ranges::sort(referenced_type_ids);
    referenced_type_ids.erase(std::unique(referenced_type_ids.begin(), referenced_type_ids.end()),
                              referenced_type_ids.end());
    std::unordered_set<std::string> known_type_ids;
    known_type_ids.reserve(types.size() + referenced_type_ids.size());
    for (const auto& type : types)
        known_type_ids.emplace(type.id);
    for (std::size_t cursor{}; cursor < referenced_type_ids.size();) {
        if (types.size() >= masm::capture_limits.types)
            throw RpcError{-32001, "MASM reference type closure exceeds its 16384-descriptor bound."};
        const auto remaining = std::min(core::contracts::maximum_project_model_type_descriptor_lookup_count,
                                        referenced_type_ids.size() - cursor);
        std::vector<std::string> batch;
        batch.reserve(remaining);
        for (const auto& id : std::span<const std::string>{referenced_type_ids}.subspan(cursor, remaining))
            if (!id.empty() && !known_type_ids.contains(id))
                batch.push_back(id);
        cursor += remaining;
        if (batch.empty())
            continue;
        const auto selected_types = project_provider.data_types_by_identity_checked(batch);
        if (!selected_types)
            throw RpcError{-32001, "Unable to read MASM reference type descriptors: " +
                                       selected_types.error().message};
        for (const auto& type : *selected_types) {
            if (known_type_ids.emplace(type.id).second)
                types.push_back(type);
            if (!type.element_type.empty() && !known_type_ids.contains(type.element_type))
                referenced_type_ids.push_back(type.element_type);
            if (type.function_signature) {
                const auto& signature = *type.function_signature;
                if (!signature.return_type.empty() && !known_type_ids.contains(signature.return_type))
                    referenced_type_ids.push_back(signature.return_type);
                for (const auto& parameter : signature.parameters)
                    if (!parameter.type_id.empty() && !known_type_ids.contains(parameter.type_id))
                        referenced_type_ids.push_back(parameter.type_id);
            }
        }
    }
    std::ranges::sort(types, {}, &core::DataTypeDescriptor::id);
    types.erase(std::unique(types.begin(), types.end(), [](const auto& left, const auto& right) {
                    return left.id == right.id;
                }),
                types.end());

    std::vector<std::string> referenced_global_ids(reference_global_symbol_ids.begin(),
                                                    reference_global_symbol_ids.end());
    for (const auto& symbol : referenced_symbols)
        if (symbol.kind == core::SymbolKind::data || symbol.kind == core::SymbolKind::label)
            referenced_global_ids.push_back(symbol.id.value());
    std::ranges::sort(referenced_global_ids);
    referenced_global_ids.erase(std::unique(referenced_global_ids.begin(), referenced_global_ids.end()),
                                referenced_global_ids.end());
    std::map<std::string, GeneratedGlobalSymbol, std::less<>> referenced_globals_by_id;
    for (std::size_t offset{}; offset < referenced_global_ids.size();
         offset += core::contracts::maximum_project_model_symbol_descriptor_lookup_count) {
        const auto count = std::min(core::contracts::maximum_project_model_symbol_descriptor_lookup_count,
                                    referenced_global_ids.size() - offset);
        auto globals = project_global_symbols_by_identity(
            query, std::span<const std::string>{referenced_global_ids}.subspan(offset, count));
        apply_global_symbol_overlays(globals);
        referenced_globals_by_id.insert(std::make_move_iterator(globals.begin()),
                                        std::make_move_iterator(globals.end()));
    }
    std::map<std::string, core::SourceMaterializationGlobalLinkage, std::less<>> global_linkages_by_id;
    constexpr std::size_t global_linkage_batch_size{500U};
    for (std::size_t offset{}; offset < referenced_global_ids.size(); offset += global_linkage_batch_size) {
        const auto count = std::min(global_linkage_batch_size, referenced_global_ids.size() - offset);
        const auto linkages = project_provider.source_global_linkages(
            std::span<const std::string>{referenced_global_ids}.subspan(offset, count));
        if (!linkages)
            throw RpcError{-32001, "Unable to resolve generated global linker identities for MASM references: " +
                                       linkages.error().message};
        for (const auto& linkage : *linkages) {
            if (linkage.link_name.empty())
                throw RpcError{-32001, "Unable to resolve the generated ABI linker identity for " +
                                           linkage.global_id + ": " + linkage.diagnostic};
            link_names_by_entity.insert_or_assign(linkage.global_id, linkage.link_name);
            global_linkages_by_id.emplace(linkage.global_id, linkage);
        }
    }
    const auto is_import_symbol = [](const core::Symbol& symbol) {
        return symbol.source == core::SymbolSource::import &&
               (symbol.kind == core::SymbolKind::external ||
                (symbol.kind == core::SymbolKind::data && symbol.name.starts_with("__imp_")));
    };
    const auto import_link_name = [](const core::Symbol& symbol) -> std::optional<std::string> {
        if (symbol.source != core::SymbolSource::import || symbol.name.empty())
            return std::nullopt;
        if (symbol.kind == core::SymbolKind::data && symbol.name.starts_with("__imp_"))
            return symbol.name;
        if (symbol.kind != core::SymbolKind::external)
            return std::nullopt;
        if (symbol.name.starts_with("__imp_"))
            return symbol.name;
        return "__imp_" + symbol.name;
    };
    std::unordered_set<std::string> external_function_ids;
    for (const auto& function : referenced_functions)
        if (function.external || function.body.ranges().empty())
            external_function_ids.emplace(function.key.entity.value());
    std::size_t mapped_import_symbol_count{};
    for (const auto& symbol : referenced_symbols)
        if (const auto link_name = import_link_name(symbol)) {
            link_names_by_entity.try_emplace(symbol.id.value(), *link_name);
            ++mapped_import_symbol_count;
        } else if (!external_function_ids.contains(symbol.id.value()) &&
                   symbol.kind != core::SymbolKind::label && symbol.kind != core::SymbolKind::data &&
                   masm::valid_msvc_link_name(symbol.external_identity)) {
            link_names_by_entity.try_emplace(symbol.id.value(), symbol.external_identity);
        }
    masm_span.attribute("recode.source.masm.import_symbol_count",
                        static_cast<std::int64_t>(mapped_import_symbol_count));
    std::unordered_map<std::string, const core::Symbol*> referenced_symbols_by_id;
    referenced_symbols_by_id.reserve(referenced_symbols.size());
    for (const auto& symbol : referenced_symbols)
        referenced_symbols_by_id.emplace(symbol.id.value(), std::addressof(symbol));
    const auto has_import_symbol_at = [&](const core::Address& address) {
        const auto ids = reference_symbol_ids_by_address.find(address);
        if (ids == reference_symbol_ids_by_address.end())
            return false;
        return std::ranges::any_of(ids->second, [&](const std::string& id) {
            const auto symbol = referenced_symbols_by_id.find(id);
            return symbol != referenced_symbols_by_id.end() && is_import_symbol(*symbol->second);
        });
    };
    const auto unique_import_symbol_at = [&](const core::Address& address) -> const core::Symbol* {
        const auto ids = reference_symbol_ids_by_address.find(address);
        if (ids == reference_symbol_ids_by_address.end())
            return nullptr;
        const core::Symbol* result{};
        for (const auto& id : ids->second) {
            const auto symbol = referenced_symbols_by_id.find(id);
            if (symbol == referenced_symbols_by_id.end() || !is_import_symbol(*symbol->second))
                continue;
            if (result != nullptr)
                return nullptr;
            result = symbol->second;
        }
        return result;
    };

    std::unordered_map<std::string, std::string> readable_reference_names_by_id;
    for (const auto& function : referenced_functions)
        readable_reference_names_by_id.emplace(function.key.entity.value(), function_name(function));
    const auto add_readable_global_name = [&](const GeneratedGlobalSymbol& global) {
        readable_reference_names_by_id.insert_or_assign(
            global.id, source::TypeRendering::source_qualified_function_name(global.name, global.namespace_name));
    };
    for (const auto& [id, global] : referenced_globals_by_id) {
        static_cast<void>(id);
        add_readable_global_name(global);
    }
    global_resolution_span->attribute("recode.source.masm.global_symbol_count",
                                      static_cast<std::int64_t>(referenced_globals_by_id.size()));
    global_resolution_span->attribute("recode.source.masm.global_declaration_count",
                                      static_cast<std::int64_t>(global_linkages_by_id.size()));

    std::vector<masm::GlobalOwnerCandidate> global_owner_candidates;
    global_owner_candidates.reserve(referenced_globals_by_id.size());
    for (const auto& [id, global] : referenced_globals_by_id)
        if (link_names_by_entity.contains(id) && global_linkages_by_id.contains(id))
            global_owner_candidates.push_back(
                {id, core::Address{core::AddressSpaceId{global.space}, global.address}, global.size});
    const auto global_owner_candidate_count = global_owner_candidates.size();
    std::vector<core::Address> global_owner_addresses;
    global_owner_addresses.reserve(global_owner_candidates.size());
    for (const auto& candidate : global_owner_candidates)
        global_owner_addresses.push_back(candidate.address);
    target_memory_regions.merge(capture_regions(global_owner_addresses));
    global_resolution_span->attribute("recode.source.masm.global_owner_candidate_count",
                                      static_cast<std::int64_t>(global_owner_candidate_count));
    std::size_t exact_address_symbol_count{};
    for (const auto& [address, ids] : reference_symbol_ids_by_address) {
        static_cast<void>(address);
        exact_address_symbol_count += ids.size();
    }
    std::size_t address_targets_without_exact_symbol{};
    for (const auto& address : reference_target_addresses)
        if (!reference_symbol_ids_by_address.contains(address) &&
            !function_ids_by_reference_address.contains(address))
            ++address_targets_without_exact_symbol;
    global_resolution_span->attribute("recode.source.masm.exact_address_symbol_count",
                                      static_cast<std::int64_t>(exact_address_symbol_count));
    global_resolution_span->attribute("recode.source.masm.address_targets_without_exact_symbol",
                                      static_cast<std::int64_t>(address_targets_without_exact_symbol));
    global_resolution_span->attribute("recode.source.masm.function_target_count",
                                      static_cast<std::int64_t>(referenced_functions.size()));
    global_resolution_span->attribute("recode.source.masm.symbol_target_count",
                                      static_cast<std::int64_t>(referenced_symbols.size()));
    global_resolution_span->attribute("recode.source.masm.linker_identity_count",
                                      static_cast<std::int64_t>(link_names_by_entity.size()));
    global_resolution_span->result("candidates_built");
    global_resolution_span.reset();
    telemetry::Span global_owner_resolution_span{"source.file.masm.global_owner_resolution",
                                                 telemetry::current_operation_id(),
                                                 telemetry::SpanKind::internal, "source"};
    global_owner_resolution_span.attribute("recode.source.masm.path", source_file.relative_path);
    std::size_t global_owner_lookup_count{};
    std::size_t global_owner_exact_match_count{};
    std::size_t global_owner_interior_match_count{};
    std::size_t global_owner_outside_storage_count{};
    std::size_t global_owner_ambiguous_alias_count{};
    std::size_t global_owner_no_preceding_candidate_count{};
    std::size_t global_owner_cross_section_rejection_count{};
    std::size_t global_owner_split_section_match_count{};
    const masm::GlobalOwnerResolver global_owner_resolver{std::move(global_owner_candidates)};
    const auto find_global_owner = [&](const core::Address& target) {
        ++global_owner_lookup_count;
        const auto match = global_owner_resolver.resolve(target, target_memory_regions, section_region_catalog);
        if (match.crosses_split_regions)
            ++global_owner_split_section_match_count;
        switch (match.kind) {
        case masm::GlobalOwnerMatchKind::none:
            ++global_owner_no_preceding_candidate_count;
            break;
        case masm::GlobalOwnerMatchKind::cross_section:
            ++global_owner_cross_section_rejection_count;
            break;
        case masm::GlobalOwnerMatchKind::exact:
            ++global_owner_exact_match_count;
            break;
        case masm::GlobalOwnerMatchKind::interior:
            ++global_owner_interior_match_count;
            break;
        case masm::GlobalOwnerMatchKind::outside_storage:
            ++global_owner_outside_storage_count;
            break;
        case masm::GlobalOwnerMatchKind::ambiguous_alias:
            ++global_owner_ambiguous_alias_count;
            break;
        }
        return match.owner;
    };

    telemetry::Span copied_data_span{"source.file.masm.copied_data_ownership", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
    copied_data_span.attribute("recode.source.masm.path", source_file.relative_path);
    std::map<core::Address, std::string> local_read_only_labels;
    std::erase_if(input.read_only_data, [&](const masm::ReadOnlyData& copy) {
        if (has_import_symbol_at(copy.source_address))
            return true;
        // A switch table contains relocated code destinations. A guarded byte map in executable memory is
        // private only when no emitted global owns the full read range.
        if (!copy.switch_table)
            if (const auto owner = find_global_owner(copy.source_address)) {
                const auto size = referenced_globals_by_id.at(owner->first).size;
                if (owner->second <= size && copy.bytes.size() <= size - owner->second)
                    return true;
            }
        local_read_only_labels.emplace(copy.source_address, copy.label);
        return false;
    });
    copied_data_span.attribute("recode.source.masm.copied_range_count",
                               static_cast<std::int64_t>(input.read_only_data.size()));
    copied_data_span.result("ownership_resolved");
    for (auto& copy : input.read_only_data) {
        for (auto& field : copy.relocations) {
            auto& target = field.target;
            if (target.kind != masm::ReferenceKind::external)
                continue; // Verified local labels and suppressed partial/ambiguous fields are already final.
            auto entity = std::exchange(target.link_name, {});
            const auto region = target_memory_regions.find(target.target);
            if (field.encoding == masm::MemoryRelocationEncoding::section_relative) {
                if (region == target_memory_regions.end() || !region->second.range.contains(target.target) ||
                    target.target.offset - region->second.range.start.offset != target.addend)
                    continue;
                target.addend = 0U;
            }
            if (const auto image_base = masm::resolve_preferred_image_base(target.target,
                                                                            input.preferred_image_base)) {
                target = *image_base;
                continue;
            } else if (const auto imported = unique_import_symbol_at(target.target)) {
                entity = imported->id.value();
            } else if (instruction_locations.contains(target.target)) {
                target.kind = masm::ReferenceKind::local_label;
                continue;
            } else if (const auto local = local_read_only_labels.find(target.target);
                       local != local_read_only_labels.end()) {
                target.kind = masm::ReferenceKind::local_data;
                target.link_name = local->second;
                continue;
            } else if (const auto function = function_ids_by_reference_address.find(target.target);
                       function != function_ids_by_reference_address.end()) {
                entity = function->second;
            } else if (const auto owner = find_global_owner(target.target)) {
                entity = owner->first;
                target.addend = owner->second;
            } else if (referenced_globals_by_id.contains(entity)) {
                entity.clear();
            }
            if (const auto link = link_names_by_entity.find(entity); link != link_names_by_entity.end()) {
                target.link_name = link->second;
                target.kind = target.link_name.starts_with("__imp_") ? masm::ReferenceKind::import_pointer :
                    (function_ids_by_reference_address.contains(target.target) ? masm::ReferenceKind::function :
                                                                                masm::ReferenceKind::global);
            } else if (auto section = masm::resolve_mapped_section_address(target.target, target_memory_regions)) {
                target = std::move(*section);
            }
        }
    }

    std::size_t mapped_section_reference_count{};
    std::vector<masm::InstructionReferenceBinding> reference_bindings;
    reference_bindings.reserve(captured_references);
    for (const auto& [address, references] : references_by_address) {
        const auto instruction = instruction_locations.find(address);
        for (const auto& reference : references) {
            // A stack-frame reference is already fully represented by the decoded register-plus-offset operand.
            // It is not an addressable program global and must never acquire a MASM data definition.
            if (source_materialization::is_stack_or_register_masm_reference(reference))
                continue;
            const auto target_address = reference.target.value_or(address);
            const bool local_branch = reference.target && masm::is_function_reference(reference.kind) &&
                (masm::MaterializationService::is_local_branch_target(
                     input, instruction_locations, address, *reference.target) ||
                 ((reference.kind == core::ReferenceKind::unconditional_jump ||
                   reference.kind == core::ReferenceKind::conditional_jump) &&
                  instruction_locations.contains(*reference.target)));
            const auto local_read_only = !local_branch && reference.target &&
                    copy_read_edges.contains({address, *reference.target})
                ? local_read_only_labels.find(*reference.target)
                : local_read_only_labels.end();
            const bool local_read_only_reference = local_read_only != local_read_only_labels.end();
            const auto image_base_reference = reference.target
                ? masm::resolve_preferred_image_base(*reference.target, input.preferred_image_base)
                : std::nullopt;
            auto target_id = reference.target_entity ? reference.target_entity->value() : std::string{};
            if (target_id.empty() && reference.target) {
                const auto symbols = reference_symbol_ids_by_address.find(*reference.target);
                if (symbols != reference_symbol_ids_by_address.end() && !symbols->second.empty())
                    target_id = symbols->second.front();
            }
            bool exact_function_owner{};
            if (!local_branch && !image_base_reference && reference.target) {
                if (const auto code_target = address_taken_code_entity_ids.find(*reference.target);
                    code_target != address_taken_code_entity_ids.end()) {
                    target_id = code_target->second;
                    exact_function_owner = true;
                }
                // Listing also uses data references for address-taken functions. An exact internal function
                // entry supplies its own relocation, regardless of how the caller uses the resulting address.
                else if (const auto function = function_ids_by_reference_address.find(*reference.target);
                         function != function_ids_by_reference_address.end() &&
                         link_names_by_entity.contains(function->second)) {
                    target_id = function->second;
                    exact_function_owner = true;
                }
                if (const auto imported_symbol = unique_import_symbol_at(*reference.target)) {
                    target_id = imported_symbol->id.value();
                    exact_function_owner = false;
                }
            }
            std::uint64_t reference_addend{};
            if (!local_branch && !local_read_only_reference && !image_base_reference && !exact_function_owner && reference.target &&
                !masm::is_function_reference(reference.kind) && !has_import_symbol_at(*reference.target)) {
                if (const auto owner = find_global_owner(*reference.target)) {
                    target_id = owner->first;
                    reference_addend = owner->second;
                } else if (referenced_globals_by_id.contains(target_id)) {
                    // The projected entity does not own this address. An unrelated symbol must not mask
                    // the section-relative fallback or change the address recorded by the instruction.
                    target_id.clear();
                }
            }
            const auto target_link = link_names_by_entity.find(target_id);
            // A mapped data section can own shared storage outside declared objects. The renderer still requires
            // the displacement in the actual bracket expression to agree with the projected address.
            const auto section = !local_branch && !local_read_only_reference && reference.target &&
                !image_base_reference && !reference.external &&
                reference.location_kind == core::ReferenceLocationKind::memory &&
                !masm::is_function_reference(reference.kind) && !has_import_symbol_at(target_address) &&
                target_link == link_names_by_entity.end()
                ? masm::resolve_mapped_section_address(target_address, target_memory_regions) : std::nullopt;
            const bool use_section_offset = section.has_value();
            std::string effective_link_name;
            if (image_base_reference) {
                effective_link_name = image_base_reference->link_name;
            } else if (target_link != link_names_by_entity.end()) {
                effective_link_name = target_link->second;
            } else if (use_section_offset) {
                effective_link_name = section->link_name;
                reference_addend = section->addend;
                ++mapped_section_reference_count;
            }
            masm::ResolvedReference converted;
            converted.target = target_address;
            if (local_branch)
                converted.kind = masm::ReferenceKind::local_label;
            else if (local_read_only_reference)
                converted.kind = masm::ReferenceKind::local_data;
            else if (image_base_reference)
                converted.kind = image_base_reference->kind;
            else if (use_section_offset)
                converted.kind = masm::ReferenceKind::section_offset;
            else if (effective_link_name.starts_with("__imp_"))
                converted.kind = masm::ReferenceKind::import_pointer;
            else if (exact_function_owner || masm::is_function_reference(reference.kind))
                converted.kind = masm::ReferenceKind::function;
            else
                converted.kind = masm::ReferenceKind::global;
            if (image_base_reference)
                converted.display_name = image_base_reference->display_name;
            else if (const auto readable = readable_reference_names_by_id.find(target_id);
                readable != readable_reference_names_by_id.end())
                converted.display_name = readable->second;
            else if (!reference.location_name.empty() && reference.location_name.find('?') == std::string::npos &&
                     !reference.location_name.starts_with("Symbols:"))
                converted.display_name = reference.location_name;
            if (local_read_only_reference)
                converted.link_name = local_read_only->second;
            else if (target_link != link_names_by_entity.end())
                converted.link_name = target_link->second;
            else
                converted.link_name = std::move(effective_link_name);
            converted.addend = reference_addend;
            reference_bindings.push_back(masm::InstructionReferenceBinding{
                .source_address = address,
                .reference = std::move(converted),
                .local_branch = local_branch,
            });
        }
    }
    const auto reference_attachment = materialization_service.attach_instruction_references(
        input, instruction_locations, reference_bindings);
    if (!reference_attachment)
        throw RpcError{-32001, "Unable to attach MASM instruction references: " +
                                   reference_attachment.error().message};
    global_owner_resolution_span.attribute("recode.source.masm.attached_reference_count",
                                           static_cast<std::int64_t>(reference_attachment->attached_reference_count));
    global_owner_resolution_span.attribute("recode.source.masm.local_branch_reference_count",
                                           static_cast<std::int64_t>(reference_attachment->local_branch_count));
    global_owner_resolution_span.attribute("recode.source.masm.global_owner_lookup_count",
                                           static_cast<std::int64_t>(global_owner_lookup_count));
    global_owner_resolution_span.attribute("recode.source.masm.global_owner_exact_match_count",
                                           static_cast<std::int64_t>(global_owner_exact_match_count));
    global_owner_resolution_span.attribute("recode.source.masm.global_owner_interior_match_count",
                                           static_cast<std::int64_t>(global_owner_interior_match_count));
    global_owner_resolution_span.attribute("recode.source.masm.global_owner_outside_storage_count",
                                           static_cast<std::int64_t>(global_owner_outside_storage_count));
    global_owner_resolution_span.attribute("recode.source.masm.global_owner_no_preceding_candidate_count",
                                           static_cast<std::int64_t>(global_owner_no_preceding_candidate_count));
    global_owner_resolution_span.attribute("recode.source.masm.global_owner_cross_section_rejection_count",
                                           static_cast<std::int64_t>(global_owner_cross_section_rejection_count));
    global_owner_resolution_span.attribute("recode.source.masm.global_owner_split_section_match_count",
                                           static_cast<std::int64_t>(global_owner_split_section_match_count));
    global_owner_resolution_span.attribute("recode.source.masm.global_owner_ambiguous_alias_count",
                                           static_cast<std::int64_t>(global_owner_ambiguous_alias_count));
    global_owner_resolution_span.result("references_resolved");
    telemetry::Span render_span{"source.file.masm.render", telemetry::current_operation_id(),
                                telemetry::SpanKind::internal, "source"};
    render_span.attribute("recode.source.masm.path", source_file.relative_path);
    render_span.attribute("recode.source.masm.function_count", static_cast<std::int64_t>(input.functions.size()));
    render_span.attribute("recode.source.masm.instruction_count", static_cast<std::int64_t>(instruction_count));
    render_span.attribute("recode.source.masm.read_only_range_count",
                          static_cast<std::int64_t>(input.read_only_data.size()));
    // Unwind metadata is kept in a separate data object, so the code companion enforces
    // original prolog instruction offsets after recovering complete runtime intervals.
    const auto output = materialization_service.materialize(input);
    if (!output)
        throw RpcError{-32001, "Unable to render MASM companion: " + output.error().message};
    const auto unresolved_address_fields = std::ranges::count_if(output->diagnostics, [](const auto& diagnostic) {
        return diagnostic.starts_with("Unresolved copied address field");
    });
    std::size_t unresolved_address_event_count{};
    for (const auto& diagnostic : output->diagnostics) {
        if (unresolved_address_event_count == 16U)
            break;
        if (!diagnostic.starts_with("Unresolved copied address field"))
            continue;
        const auto address_begin = diagnostic.find(" at ");
        const auto address_end = diagnostic.find(';', address_begin == std::string::npos ? 0U : address_begin + 4U);
        if (address_begin == std::string::npos || address_end == std::string::npos)
            continue;
        const std::array fields{
            telemetry::Field{"recode.source.masm.path", source_file.relative_path},
            telemetry::Field{"recode.source.masm.source_address",
                             diagnostic.substr(address_begin + 4U, address_end - address_begin - 4U)}};
        render_span.event("copied_address_unresolved", fields);
        ++unresolved_address_event_count;
    }
    if (unresolved_address_fields != 0)
        telemetry::log(telemetry::Severity::warning, "source", "MASM retained unresolved copied address fields",
                       std::array{telemetry::Field{"recode.source.masm.path", source_file.relative_path},
                                  telemetry::Field{"recode.source.masm.unresolved_address_field_count",
                                                   static_cast<std::int64_t>(unresolved_address_fields)}});
    const auto diagnostic_event_count = std::min(output->diagnostics.size(), masm::capture_limits.diagnostic_events);
    for (std::size_t index{}; index < diagnostic_event_count; ++index) {
        const auto& diagnostic = output->diagnostics[index];
        const auto bounded_diagnostic = std::string{std::string_view{diagnostic}.substr(0U,
            masm::capture_limits.diagnostic_bytes)};
        const std::array fields{
            telemetry::Field{"recode.source.masm.path", std::string{source_file.relative_path}},
            telemetry::Field{"recode.source.masm.diagnostic_index", static_cast<std::int64_t>(index)},
            telemetry::Field{"recode.source.masm.diagnostic", bounded_diagnostic},
            telemetry::Field{"recode.source.masm.diagnostic_truncated",
                             diagnostic.size() > masm::capture_limits.diagnostic_bytes}};
        render_span.event("materialization_diagnostic", fields);
    }
    render_span.attribute("recode.source.masm.diagnostic_event_count",
                          static_cast<std::int64_t>(diagnostic_event_count));
    render_span.attribute("recode.source.masm.diagnostic_events_truncated",
                          output->diagnostics.size() > diagnostic_event_count);
    render_span.attribute("recode.source.masm.diagnostic_count", static_cast<std::int64_t>(output->diagnostics.size()));
    render_span.attribute("recode.source.masm.switch_table_reference_count",
                          static_cast<std::int64_t>(output->switch_table_reference_count));
    render_span.attribute("recode.source.masm.propagated_image_base_reference_count",
                          static_cast<std::int64_t>(output->propagated_image_base_reference_count));
    render_span.attribute("recode.source.masm.compile_ready", output->compile_ready);
    render_span.attribute("recode.source.masm.has_materialization_errors", output->has_materialization_errors);
    render_span.attribute("recode.source.masm.widened_branch_count",
                          static_cast<std::int64_t>(output->widened_branch_count));
    render_span.result("rendered");
    telemetry::Span publish_span{"source.file.masm.publish", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "source"};
    publish_span.attribute("recode.source.masm.path", output->relative_path);
    publish_span.attribute("recode.source.masm.output_bytes", static_cast<std::int64_t>(output->content.size()));
    const auto published = artifact_provider.publish(companion_path.generic_string(), output->content);
    if (!published)
        throw RpcError{-32001, "Unable to publish the MASM companion: " + published.error().message};
    publish_span.attribute("recode.source.masm.file_changed", *published);
    publish_span.result("published");
    masm_span.attribute("recode.source.masm.function_count", static_cast<std::int64_t>(functions.size()));
    masm_span.attribute("recode.source.masm.reference_count", static_cast<std::int64_t>(captured_references));
    masm_span.attribute("recode.source.masm.referenced_function_linkage_count",
                        static_cast<std::int64_t>(referenced_function_linkage_count));
    masm_span.attribute("recode.source.masm.mapped_section_reference_candidates",
                        static_cast<std::int64_t>(mapped_section_reference_count));
    masm_span.attribute("recode.source.masm.copied_range_count", static_cast<std::int64_t>(input.read_only_data.size()));
    masm_span.attribute("recode.source.masm.captured_data_bytes", static_cast<std::int64_t>(copied_bytes));
    masm_span.attribute("recode.source.masm.heuristic_range_count", static_cast<std::int64_t>(heuristic_range_count));
    masm_span.attribute("recode.source.masm.switch_table_count", static_cast<std::int64_t>(switch_slots.size()));
    masm_span.attribute("recode.source.masm.supplemental_switch_instruction_count",
                        static_cast<std::int64_t>(supplemental_switch_instruction_count));
    masm_span.attribute("recode.source.masm.embedded_reference_count", static_cast<std::int64_t>(embedded_reference_count));
    masm_span.attribute("recode.source.masm.embedded_reference_page_count",
                        static_cast<std::int64_t>(embedded_reference_page_count));
    masm_span.attribute("recode.source.masm.diagnostic_count", static_cast<std::int64_t>(output->diagnostics.size()));
    masm_span.attribute("recode.source.masm.unresolved_address_field_count",
                        static_cast<std::int64_t>(unresolved_address_fields));
    masm_span.attribute("recode.source.masm.global_owner_lookup_count",
                        static_cast<std::int64_t>(global_owner_lookup_count));
    masm_span.attribute("recode.source.masm.global_owner_exact_match_count",
                        static_cast<std::int64_t>(global_owner_exact_match_count));
    masm_span.attribute("recode.source.masm.global_owner_interior_match_count",
                        static_cast<std::int64_t>(global_owner_interior_match_count));
    masm_span.attribute("recode.source.masm.global_owner_no_preceding_candidate_count",
                        static_cast<std::int64_t>(global_owner_no_preceding_candidate_count));
    masm_span.attribute("recode.source.masm.global_owner_cross_section_rejection_count",
                        static_cast<std::int64_t>(global_owner_cross_section_rejection_count));
    masm_span.attribute("recode.source.masm.global_owner_split_section_match_count",
                        static_cast<std::int64_t>(global_owner_split_section_match_count));
    masm_span.attribute("recode.source.masm.global_owner_ambiguous_alias_count",
                        static_cast<std::int64_t>(global_owner_ambiguous_alias_count));
    masm_span.result("published");
}

} // namespace recode::runtime::rpc::service
