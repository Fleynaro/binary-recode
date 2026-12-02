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
                                          "MASM root finalization requires its current-plan gate"),
                        "validate_root_publication_gate");
        const auto current_plan = publication_gate();
        if (!current_plan)
            return fail(current_plan.error(), "validate_root_publication_gate");
        if (!*current_plan) {
            span.result("root_plan_superseded_before_publication");
            return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
        }
        const auto safe_section = data_sections::safe_section_file_stem(artifact_name);
        const auto root_path = "asm/" + safe_section + ".asm";
        constexpr std::uint32_t maximum_parts{16'384U};
        source_materialization::ProjectSourceMaterializationFileIndexProvider source_index_provider{
            context_.project_state.facade->source_materialization_file_index_provider()};
        std::uint32_t retire_through{};
        const auto previous_root = artifact_provider.read_bounded(root_path, 2U * 1024U * 1024U);
        if (!previous_root)
            return fail(previous_root.error(), "read_previous_masm_section_root");
        if (previous_root->has_value()) {
            const auto root_text = std::string_view{previous_root->value()};
            for (std::size_t line_start{}; line_start < root_text.size();) {
                const auto line_end = root_text.find('\n', line_start);
                const auto line = root_text.substr(
                    line_start, (line_end == std::string_view::npos ? root_text.size() : line_end) - line_start);
                for (const auto prefix : {std::string_view{"; Parts: "}, std::string_view{"; RetireThrough: "}}) {
                    if (!line.starts_with(prefix))
                        continue;
                    std::uint32_t count{};
                    const auto digits = line.substr(prefix.size());
                    const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), count);
                    if (error == std::errc{} && end == digits.data() + digits.size() && count <= maximum_parts)
                        retire_through = std::max(retire_through, count);
                }
                if (line_end == std::string_view::npos)
                    break;
                line_start = line_end + 1U;
            }
        }
        const auto staged_root = data_sections::make_section_root_assembly(artifact_name, part_count, retire_through);
        if (!staged_root)
            return fail(staged_root.error(), "build_masm_section_root");
        const auto root_published = artifact_provider.publish_stream(
            root_path,
            [&](std::ostream& output) {
                output.write(staged_root->data(), static_cast<std::streamsize>(staged_root->size()));
            },
            publication_gate);
        if (!root_published)
            return fail(root_published.error(), "publish_masm_section_root");
        const auto root_plan_still_current = publication_gate();
        if (!root_plan_still_current)
            return fail(root_plan_still_current.error(), "revalidate_root_publication_gate");
        if (!*root_plan_still_current) {
            span.result("root_plan_superseded_after_publication");
            return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
        }
        span.attribute("recode.source.masm.section.part_count", static_cast<std::int64_t>(part_count));
        if (retire_through > part_count) {
            for (std::uint32_t stale_index = part_count + 1U; stale_index <= retire_through; ++stale_index) {
                const auto cleanup_plan_current = publication_gate();
                if (!cleanup_plan_current)
                    return fail(cleanup_plan_current.error(), "revalidate_stale_part_cleanup_gate");
                if (!*cleanup_plan_current) {
                    span.result("stale_part_cleanup_superseded");
                    return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
                }
                const auto removed = artifact_provider.remove(
                    "asm/" + safe_section + "_part_" + std::to_string(stale_index) + ".inc");
                if (!removed)
                    return fail(removed.error(), "remove_stale_masm_section_part");
                const auto source_identity = data_sections::section_part_source_identity(region.id.value(), stale_index);
                if (!source_identity)
                    return fail(source_identity.error(), "build_stale_part_source_identity");
                if (source_index_provider.available()) {
                    const auto removed_index = source_index_provider.remove_file(*source_identity);
                    if (!removed_index)
                        return fail(removed_index.error(), "remove_stale_masm_section_part_index");
                }
            }
            const auto clean_root = data_sections::make_section_root_assembly(artifact_name, part_count);
            if (!clean_root)
                return fail(clean_root.error(), "build_clean_masm_section_root");
            const auto republished = artifact_provider.publish_stream(
                root_path,
                [&](std::ostream& output) {
                    output.write(clean_root->data(), static_cast<std::streamsize>(clean_root->size()));
                },
                publication_gate);
            if (!republished)
                return fail(republished.error(), "clear_masm_section_retirement_marker");
            const auto clean_root_current = publication_gate();
            if (!clean_root_current)
                return fail(clean_root_current.error(), "revalidate_clean_root_publication_gate");
            if (!*clean_root_current) {
                span.result("clean_root_publication_superseded");
                return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
            }
        }
        if (!source_index_provider.available())
            return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                          "MASM root finalization has no source dependency index"),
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
                stale_record.relative_path != "asm/" + safe_section + "_part_" +
                                                 std::to_string(metadata->part_index) + ".inc")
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
        span.result("root_published");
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
    input.section_file_backed = region.file_backed;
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
                kind == core::ReferenceKind::stack || reference.location_kind == core::ReferenceLocationKind::stack ||
                reference.location_kind == core::ReferenceLocationKind::register_location)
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
    std::ranges::sort(reference_candidates, [](const auto& left, const auto& right) {
        if (left.source_offset != right.source_offset)
            return left.source_offset < right.source_offset;
        if (left.target != right.target)
            return left.target < right.target;
        if (left.target_entity != right.target_entity)
            return left.target_entity < right.target_entity;
        return left.external < right.external;
    });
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
    std::vector<std::string> interior_function_ids;
    for (const auto& [target, owners] : containing_functions_by_target) {
        static_cast<void>(target);
        if (owners.size() == 1U)
            interior_function_ids.push_back(owners.front().key.entity.value());
    }
    std::ranges::sort(interior_function_ids);
    interior_function_ids.erase(std::unique(interior_function_ids.begin(), interior_function_ids.end()),
                                interior_function_ids.end());
    std::map<std::string, core::SourceMaterializationFunctionLinkage, std::less<>> interior_function_linkages;
    constexpr std::size_t interior_linkage_batch_size{500U};
    for (std::size_t offset{}; offset < interior_function_ids.size(); offset += interior_linkage_batch_size) {
        const auto count = std::min(interior_linkage_batch_size, interior_function_ids.size() - offset);
        const auto linkages = project_provider.source_function_linkages(
            std::span<const std::string>{interior_function_ids}.subspan(offset, count));
        if (!linkages)
            return fail(linkages.error(), "resolve_interior_function_linkages");
        for (const auto& linkage : *linkages)
            if (!linkage.link_name.empty())
                interior_function_linkages.insert_or_assign(linkage.function_id, linkage);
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
    std::map<std::string, core::SourceMaterializationGlobalLinkage, std::less<>> global_linkages;
    constexpr std::size_t global_linkage_batch_size{500U};
    for (std::size_t offset{}; offset < global_identity_ids.size(); offset += global_linkage_batch_size) {
        const auto count = std::min(global_linkage_batch_size, global_identity_ids.size() - offset);
        const auto batch = project_provider.source_global_linkages(
            std::span<const std::string>{global_identity_ids}.subspan(offset, count));
        if (!batch)
            return fail(batch.error(), "resolve_global_linkage_metadata");
        for (const auto& linkage : *batch) {
            if (linkage.link_name.empty())
                return fail(core::Error::make(core::DiagnosticCode::unsupported,
                                              "Generated global ABI cannot be represented for " +
                                                  linkage.global_id + ": " + linkage.diagnostic),
                            "resolve_global_linkage_metadata");
            global_linkages.emplace(linkage.global_id, linkage);
        }
    }

    std::vector<std::string> function_ids;
    function_ids.reserve(functions_by_entry.size());
    for (const auto& [entry, prototype] : functions_by_entry) {
        static_cast<void>(entry);
        if (!prototype.external)
            function_ids.push_back(prototype.identity.value());
    }
    std::ranges::sort(function_ids);
    function_ids.erase(std::unique(function_ids.begin(), function_ids.end()), function_ids.end());
    std::map<std::string, core::SourceMaterializationFunctionLinkage, std::less<>> function_linkages;
    constexpr std::size_t function_linkage_batch_size{500U};
    for (std::size_t offset{}; offset < function_ids.size(); offset += function_linkage_batch_size) {
        const auto count = std::min(function_linkage_batch_size, function_ids.size() - offset);
        const auto batch = project_provider.source_function_linkages(
            std::span<const std::string>{function_ids}.subspan(offset, count));
        if (!batch)
            return fail(batch.error(), "resolve_function_linkage_metadata");
        for (const auto& linkage : *batch) {
            if (linkage.link_name.empty())
                return fail(core::Error::make(core::DiagnosticCode::unsupported,
                                              "Generated function ABI cannot be represented for " +
                                                  linkage.function_id + ": " + linkage.diagnostic),
                            "resolve_function_linkage_metadata");
            function_linkages.emplace(linkage.function_id, linkage);
        }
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
        if (global_linkages.contains(id))
            add_type_id(global.type_id);
    }
    for (const auto& root : input.data_objects)
        add_type_id(root.data_type_id);
    for (const auto& [entry, prototype] : functions_by_entry) {
        if (prototype.external)
            continue;
        const auto id = prototype.identity.value();
        const auto linkage = function_linkages.find(id);
        if (linkage == function_linkages.end())
            continue;
        function_links.emplace(entry,
                               masm::DataSectionFunctionTarget{entry, false, prototype.namespace_name,
                                                               linkage->second.link_name,
                                                               linkage->second.qualified_name, 0U, id});
    }
    std::vector<masm::DataSectionFunctionTarget> function_targets;
    function_targets.reserve(functions_by_entry.size());
    for (const auto& [entry, prototype] : functions_by_entry) {
        if (const auto linked = function_links.find(entry); linked != function_links.end()) {
            function_targets.push_back(linked->second);
            continue;
        }
        auto display_name = prototype.name;
        if (!prototype.external) {
            if (const auto rename = context_.source_state.function_renames.find(prototype.identity.value());
                rename != context_.source_state.function_renames.end())
                display_name = rename->second.second;
        }
        const auto qualified_name = prototype.external
                                        ? source::TypeRendering::source_qualified_function_name(
                                              display_name, prototype.namespace_name)
                                        : source::TypeRendering::source_qualified_function_name(
                                              display_name, prototype.namespace_name,
                                              source_text_context.source_namespace_name);
        function_targets.push_back({entry, prototype.external, prototype.namespace_name, {}, qualified_name, 0U,
                                    prototype.identity.value()});
    }
    for (const auto& [target, owners] : containing_functions_by_target) {
        if (owners.size() != 1U)
            continue;
        const auto& owner = owners.front();
        const auto linkage = interior_function_linkages.find(owner.key.entity.value());
        if (linkage == interior_function_linkages.end() || target.space != owner.key.entry.space ||
            target.offset < owner.key.entry.offset)
            continue;
        function_targets.push_back({target, false, owner.namespace_name, linkage->second.link_name,
                                    linkage->second.qualified_name, target.offset - owner.key.entry.offset,
                                    owner.key.entity.value()});
    }
    std::ranges::sort(function_targets, {}, &masm::DataSectionFunctionTarget::entry);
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
        if (core::Address{core::AddressSpaceId{global.space}, global.address}.space == region.range.start.space &&
            global.address >= capture_range.start.offset && global.address <= capture_range.end.offset) {
            input.symbols.push_back({global.address - region.range.start.offset,
                                     data_sections::assembler_link_name(linkage->second.link_name),
                                     data_sections::SymbolKind::global, linkage->second.qualified_name,
                                     global.type_id, global.size, id});
        }
    }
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

    std::map<core::Address, core::MemoryRegion> target_memory_regions;
    std::map<core::AddressSpaceId, std::vector<core::Address>> target_regions_by_space;
    for (const auto& target : reference_targets)
        target_regions_by_space[target.space].push_back(target);
    constexpr std::size_t target_region_batch_size{256U};
    for (const auto& [space, targets] : target_regions_by_space) {
        static_cast<void>(space);
        for (std::size_t offset{}; offset < targets.size(); offset += target_region_batch_size) {
            const auto count = std::min(target_region_batch_size, targets.size() - offset);
            const auto batch = std::span<const core::Address>{targets}.subspan(offset, count);
            const auto regions = project_provider.memory_regions_in_range(
                core::AddressRange{batch.front(), batch.back()}, target_region_batch_size);
            if (!regions)
                return fail(regions.error(), "resolve_reference_target_regions");
            for (const auto& target : batch) {
                const auto region = std::ranges::find_if(*regions, [&](const core::MemoryRegion& candidate) {
                    return candidate.range.contains(target);
                });
                if (region != regions->end())
                    target_memory_regions.emplace(target, *region);
            }
        }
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
        });
    if (!overlays)
        return fail(overlays.error(), "plan_section_relocations");
    input.relocations = std::move(overlays->relocations);
    input.import_slots = std::move(overlays->import_slots);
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
        if (const auto name_space = target_namespaces.find(id); name_space != target_namespaces.end())
            add_namespace_dependency(name_space->second);
    };

    const auto part_begin = part_range->first;
    const auto part_end = part_range->second;
    std::vector<std::string> part_type_roots;
    part_type_roots.reserve(input.symbols.size() + input.data_objects.size());
    add_dependency(core::SourceDependencyEntityKind::memory_region, region.id.value());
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
    const auto output_relative_path = std::string{"asm/"} + data_sections::safe_section_file_stem(artifact_name) +
                                      "_part_" + std::to_string(part_index) + ".inc";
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
    publication_span.result(summary->compile_ready ? "published_compile_ready" : "published_with_compile_errors");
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
    span.result("compile_ready");
    return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
}

} // namespace recode::runtime::rpc::service
