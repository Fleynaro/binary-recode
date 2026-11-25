module recode.runtime.rpc.service.backend_source_rpc;

import std;

namespace recode::runtime::rpc::service {
namespace {

namespace masm = recode::source_materialization::masm;
namespace data_sections = recode::source_materialization::masm::data_sections;

constexpr std::size_t maximum_masm_data_section_bytes{64U * 1024U * 1024U};
constexpr std::size_t maximum_masm_data_section_symbols{131'072U};
constexpr std::size_t maximum_masm_data_section_data_objects{131'072U};
constexpr std::size_t maximum_masm_data_section_references{262'144U};
constexpr std::size_t maximum_masm_data_section_type_descriptors{16'384U};
constexpr std::size_t maximum_masm_data_object_string_comment_bytes{512U};
constexpr std::size_t maximum_masm_data_object_display_comment_bytes{192U};

void truncate_masm_comment_text(std::string& value, std::size_t maximum_bytes) {
    if (value.size() <= maximum_bytes)
        return;
    value.resize(maximum_bytes);
    auto sequence_start = value.size();
    while (sequence_start > 0U &&
           (static_cast<unsigned char>(value[sequence_start - 1U]) & 0xC0U) == 0x80U)
        --sequence_start;
    if (sequence_start == 0U)
        return;
    const auto lead_index = sequence_start - 1U;
    const auto lead = static_cast<unsigned char>(value[lead_index]);
    const auto expected_bytes = lead >= 0xF0U && lead <= 0xF4U ? 4U
                                : lead >= 0xE0U && lead <= 0xEFU ? 3U
                                : lead >= 0xC2U && lead <= 0xDFU ? 2U
                                                                  : 1U;
    if (value.size() - lead_index < expected_bytes)
        value.resize(lead_index);
}

[[nodiscard]] bool valid_msvc_link_name(std::string_view value) noexcept {
    return value == "__security_cookie" || (!value.empty() && value.size() <= 240U && value.front() == '?' &&
                                            std::ranges::all_of(value, [](unsigned char character) {
                                                return (character >= 'a' && character <= 'z') ||
                                                       (character >= 'A' && character <= 'Z') ||
                                                       (character >= '0' && character <= '9') || character == '_' ||
                                                       character == '@' || character == '$' || character == '?';
                                            }));
}

[[nodiscard]] std::optional<std::string> section_pointer_return_spelling(std::string_view definition) {
    auto convention = definition.find("__thiscall");
    if (convention == std::string_view::npos)
        convention = definition.find("__cdecl");
    if (convention == std::string_view::npos)
        convention = definition.find("__fastcall");
    if (convention == std::string_view::npos || convention > 4096U)
        return std::nullopt;
    auto return_type = definition.substr(0U, convention);
    if (return_type.starts_with("extern \"C\" "))
        return_type.remove_prefix(std::string_view{"extern \"C\" "}.size());
    if (return_type.find_first_of("*&") == std::string_view::npos ||
        return_type.find_first_of("\r\n{};") != std::string_view::npos)
        return std::nullopt;
    const auto first = return_type.find_first_not_of(" \t");
    const auto last = return_type.find_last_not_of(" \t");
    if (first == std::string_view::npos || last == std::string_view::npos)
        return std::nullopt;
    return std::string{return_type.substr(first, last - first + 1U)};
}

} // namespace
core::Result<void> BackendSourceRpcService::regenerate_masm_data_section(const core::MemoryRegion& region,
                                                                         std::string_view artifact_name,
                                                                         std::uint64_t requested_revision,
                                                                         std::string_view input_fingerprint,
                                                                         std::stop_token stop) {
    telemetry::Span span{"source.masm_data_section", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                         "source"};
    span.attribute("recode.program.id", context_.project_state.descriptor.id);
    span.attribute("recode.source.masm.section", artifact_name);
    span.attribute("recode.project.revision", static_cast<std::int64_t>(requested_revision));
    const auto fail = [&span](core::Error error, std::string_view stage) -> core::Result<void> {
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

    const auto live_query = context_.project_state.facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query || query->current_revision().value != requested_revision)
        return fail(
            core::Error::make(core::DiagnosticCode::conflict, "MASM data-section input revision is no longer current"),
            "pin_revision");
    const auto current_region = query->memory_region_at(region.range.start);
    if (!current_region)
        return fail(current_region.error(), "read_current_section");
    if (!current_region->has_value() || current_region->value().id != region.id ||
        current_region->value().range != region.range ||
        current_region->value().content_object_id != region.content_object_id || !region.initialized ||
        !region.file_backed || !region.permissions.readable || region.permissions.executable ||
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
    if (section_size_u64 > maximum_masm_data_section_bytes ||
        section_size_u64 > std::numeric_limits<std::size_t>::max())
        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "MASM data section exceeds its 64 MiB working-set limit"),
                    "validate_section_size");
    const auto section_size = static_cast<std::size_t>(section_size_u64);

    data_sections::Input input;
    input.section_name = std::string{artifact_name};
    input.kind =
        region.permissions.writable ? data_sections::SectionKind::writable : data_sections::SectionKind::read_only;
    input.start = region.range.start;
    input.section_size = section_size;
    input.pointer_size = static_cast<std::uint8_t>(target_pointer_size());

    telemetry::Span data_object_span{"source.masm_data_section.capture_data_objects", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
    constexpr std::size_t data_object_page_size{512U};
    std::optional<core::Address> data_object_cursor;
    for (;;) {
        if (stop.stop_requested())
            return fail(core::Error::make(core::DiagnosticCode::cancelled,
                                          "MASM data-section DataObject capture was cancelled"),
                        "capture_cancelled");
        const auto page = query->data_objects_in_range_page(region.range, data_object_cursor, data_object_page_size);
        if (!page)
            return fail(page.error(), "capture_section_data_objects");
        if (page->objects.size() > data_object_page_size || page->objects.size() >
                maximum_masm_data_section_data_objects - input.data_objects.size())
            return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                          "MASM data section exceeds its 131072-DataObject capture limit"),
                        "bound_data_objects");
        for (const auto& object : page->objects) {
            if (object.selection != core::CandidateSelectionState::selected ||
                object.range.start.space != region.range.start.space || object.range.end.space != region.range.start.space ||
                object.range.start.offset < region.range.start.offset || object.range.start.offset > region.range.end.offset ||
                object.range.end.offset < object.range.start.offset || object.range.end.offset > region.range.end.offset)
                return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "MASM DataObject page returned a root outside its selected section range"),
                            "validate_data_object_page");
            const auto byte_count = object.range.end.offset - object.range.start.offset + 1U;
            data_sections::DataObjectRoot root;
            root.offset = object.range.start.offset - region.range.start.offset;
            root.data_size = byte_count;
            if (object.type_state == core::FactState::present)
                root.data_type_id = object.type.value();
            root.string_value = object.string_value;
            if (!object.string_value) {
                root.display_type_name = object.display;
                truncate_masm_comment_text(root.display_type_name, maximum_masm_data_object_display_comment_bytes);
            }
            root.string_text = object.value_state == core::FactState::present && !object.value.empty()
                                   ? object.value
                                   : object.display;
            truncate_masm_comment_text(root.string_text, maximum_masm_data_object_string_comment_bytes);
            input.data_objects.push_back(std::move(root));
        }
        data_object_span.attribute("recode.source.masm.section.data_object_count",
                                   static_cast<std::int64_t>(input.data_objects.size()));
        if (!page->has_more)
            break;
        if (!page->next_cursor || (data_object_cursor && *page->next_cursor <= *data_object_cursor))
            return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                          "MASM DataObject range cursor did not advance"),
                        "validate_data_object_cursor");
        data_object_cursor = page->next_cursor;
    }
    data_object_span.result("captured_indexed_pages");

    telemetry::Span symbol_span{"source.masm_data_section.capture_symbols", telemetry::current_operation_id(),
                                telemetry::SpanKind::internal, "source"};
    constexpr std::size_t address_page_size{512U};
    std::vector<std::pair<std::string, core::Address>> section_symbols;
    std::optional<core::contracts::ProjectModelAddressCursor> symbol_cursor;
    bool first_symbol_page{true};
    for (;;) {
        core::contracts::ProjectModelAddressCursorPageRequest request;
        request.kind = core::contracts::ProjectModelAddressPageKind::symbols;
        request.start_address = first_symbol_page ? std::optional<core::Address>{region.range.start} : std::nullopt;
        request.cursor = first_symbol_page ? std::nullopt : symbol_cursor;
        request.limit = address_page_size;
        const auto page = query->project_model_address_cursor_page(request);
        if (!page)
            return fail(page.error(), "capture_section_symbols");
        const auto* symbols = std::get_if<std::vector<core::Symbol>>(&page->rows);
        if (!symbols)
            return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                          "Address cursor returned a non-symbol page for MASM data generation"),
                        "validate_symbol_page");
        bool reached_section_end{};
        for (const auto& symbol : *symbols) {
            if (!symbol.address)
                continue;
            if (symbol.address->space != region.range.start.space || symbol.address->offset > region.range.end.offset) {
                reached_section_end = true;
                break;
            }
            if (symbol.address->offset < region.range.start.offset ||
                (symbol.kind != core::SymbolKind::data && symbol.kind != core::SymbolKind::label))
                continue;
            section_symbols.emplace_back(symbol.id.value(), *symbol.address);
            if (section_symbols.size() > maximum_masm_data_section_symbols)
                return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                              "MASM data section exceeds its 131072-symbol capture limit"),
                            "bound_section_symbols");
        }
        if (reached_section_end || !page->has_more || !page->next_cursor)
            break;
        symbol_cursor = page->next_cursor;
        first_symbol_page = false;
    }
    std::ranges::sort(section_symbols, {}, &std::pair<std::string, core::Address>::first);
    section_symbols.erase(std::unique(section_symbols.begin(), section_symbols.end(),
                                      [](const auto& left, const auto& right) { return left.first == right.first; }),
                          section_symbols.end());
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
    symbol_span.result("captured_address_pages");

    struct ReferenceCandidate final {
        std::uint64_t source_offset{};
        std::optional<core::Address> target;
        std::string target_entity;
        std::string location_name;
        bool external{};
    };
    telemetry::Span reference_span{"source.masm_data_section.capture_references", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "source"};
    std::vector<ReferenceCandidate> reference_candidates;
    std::optional<core::ReferenceRangeCursor> reference_cursor;
    const core::AddressRange reference_range{region.range.start, region.range.end};
    constexpr std::size_t reference_page_size{8192U};
    for (;;) {
        if (stop.stop_requested())
            return fail(
                core::Error::make(core::DiagnosticCode::cancelled, "MASM data-section reference capture was cancelled"),
                "capture_cancelled");
        const auto page =
            query->references_from_range_page_checked(reference_range, reference_cursor, reference_page_size);
        if (!page)
            return fail(page.error(), "capture_section_references");
        for (const auto& reference : page->references) {
            const auto kind = core::effective_reference_kind(reference);
            if (reference.source.space != region.range.start.space ||
                reference.source.offset < region.range.start.offset ||
                reference.source.offset > region.range.end.offset || reference.source_reference ||
                kind == core::ReferenceKind::fallthrough || kind == core::ReferenceKind::scalar ||
                kind == core::ReferenceKind::stack || reference.location_kind == core::ReferenceLocationKind::stack ||
                reference.location_kind == core::ReferenceLocationKind::register_location)
                continue;
            if (!reference.target && !reference.target_entity)
                continue;
            const bool external =
                reference.external || reference.location_kind == core::ReferenceLocationKind::external;
            reference_candidates.push_back({reference.source.offset - region.range.start.offset, reference.target,
                                            reference.target_entity ? reference.target_entity->value() : std::string{},
                                            external ? reference.location_name : std::string{}, external});
            if (reference_candidates.size() > maximum_masm_data_section_references)
                return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                              "MASM data section exceeds its 262144-reference capture limit"),
                            "bound_section_references");
        }
        if (!page->next_cursor)
            break;
        reference_cursor = page->next_cursor;
    }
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
                query->function_prototypes_at(std::span<const core::Address>{addresses}.subspan(offset, count));
            if (!prototypes)
                return fail(prototypes.error(), "resolve_function_pointer_targets");
            for (const auto& prototype : *prototypes)
                functions_by_entry.insert_or_assign(prototype.entry, prototype);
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
        const auto owners = query->generated_source_member_owners(members);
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
            target.offset < locally_owned_global_addresses.front().offset || target.offset > region.range.end.offset)
            unresolved_global_targets.push_back(target);
    }
    constexpr std::size_t maximum_nearest_global_request{16'384U};
    for (std::size_t offset{}; offset < unresolved_global_targets.size(); offset += maximum_nearest_global_request) {
        const auto count = std::min(maximum_nearest_global_request, unresolved_global_targets.size() - offset);
        const auto owners = query->nearest_generated_global_symbols_at_or_before(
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
    const auto global_declarations =
        generated_masm_declarations(query, context_.project_state.descriptor.rootPath, global_identity_ids,
                                    core::GeneratedSourceEntityKind::global);

    std::vector<std::string> function_ids;
    function_ids.reserve(functions_by_entry.size());
    for (const auto& [entry, prototype] : functions_by_entry) {
        static_cast<void>(entry);
        if (!prototype.external)
            function_ids.push_back(prototype.identity.value());
    }
    std::ranges::sort(function_ids);
    function_ids.erase(std::unique(function_ids.begin(), function_ids.end()), function_ids.end());
    const auto function_declarations = generated_masm_declarations(
        query, context_.project_state.descriptor.rootPath, function_ids, core::GeneratedSourceEntityKind::function);

    struct FunctionLinkCandidate final {
        core::FunctionSnapshot snapshot;
        core::FunctionSignature signature;
        std::string declaration;
        std::string display_name;
    };
    std::map<core::Address, FunctionLinkCandidate> function_links;
    const auto source_text_context = generated_source_text_context(query, {}, false, false);
    std::vector<std::string> type_ids;
    std::unordered_set<std::string> visited_type_ids;
    const auto add_type_id = [&](std::string_view id) {
        if (!id.empty() && visited_type_ids.emplace(id).second)
            type_ids.emplace_back(id);
    };
    for (const auto& [id, global] : globals_by_id) {
        if (global_declarations.contains(id))
            add_type_id(global.type_id);
    }
    for (const auto& root : input.data_objects)
        add_type_id(root.data_type_id);
    for (const auto& [entry, prototype] : functions_by_entry) {
        if (prototype.external)
            continue;
        const auto id = prototype.identity.value();
        const auto declaration = function_declarations.find(id);
        if (declaration == function_declarations.end())
            continue;
        core::FunctionSnapshot function;
        function.key.entity = prototype.identity;
        function.key.entry = entry;
        function.name = prototype.name;
        function.namespace_name = prototype.namespace_name;
        function.signature = prototype.signature;
        std::optional<core::FunctionSignature> signature;
        auto source_signature = function_signature_for_source(function, declaration->second, query, nullptr, true);
        if (!source_signature)
            continue;
        signature = std::move(*source_signature);
        if (function.signature && signature->parameters.size() == function.signature->parameters.size())
            for (std::size_t index{}; index < signature->parameters.size(); ++index)
                signature->parameters[index].type = function.signature->parameters[index].type;
        if (const auto return_type = section_pointer_return_spelling(declaration->second))
            signature->return_type = core::DataTypeId{*return_type};
        if (!signature)
            continue;
        add_type_id(signature->return_type.value());
        for (const auto& parameter : signature->parameters)
            add_type_id(parameter.type.value());
        auto effective_name = function.name;
        if (const auto rename = context_.source_state.function_renames.find(id);
            rename != context_.source_state.function_renames.end())
            effective_name = rename->second.second;
        const auto qualified_name = source::TypeRendering::source_qualified_function_name(
            effective_name, function.namespace_name, source_text_context.source_namespace_name);
        function_links.emplace(entry, FunctionLinkCandidate{std::move(function), std::move(*signature),
                                                            declaration->second, qualified_name});
    }
    if (type_ids.size() > maximum_masm_data_section_type_descriptors)
        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "MASM data-section type closure exceeds its 16384-descriptor limit"),
                    "bound_type_closure");
    std::vector<core::DataTypeDescriptor> types;
    for (std::size_t cursor{}; cursor < type_ids.size();) {
        if (stop.stop_requested())
            return fail(
                core::Error::make(core::DiagnosticCode::cancelled, "MASM data-section type capture was cancelled"),
                "capture_cancelled");
        const auto count =
            std::min(core::contracts::maximum_project_model_type_descriptor_lookup_count, type_ids.size() - cursor);
        const auto page =
            query->data_types_by_identity_checked(std::span<const std::string>{type_ids}.subspan(cursor, count));
        if (!page)
            return fail(page.error(), "capture_mangler_types");
        types.insert(types.end(), page->begin(), page->end());
        for (const auto& type : *page) {
            add_type_id(type.element_type);
            for (const auto& field : type.fields)
                add_type_id(field.type_id);
            if (type.function_signature) {
                add_type_id(type.function_signature->return_type);
                for (const auto& parameter : type.function_signature->parameters)
                    add_type_id(parameter.type_id);
            }
        }
        if (type_ids.size() > maximum_masm_data_section_type_descriptors)
            return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                          "MASM data-section type closure exceeds its 16384-descriptor limit"),
                        "bound_type_closure");
        cursor += count;
    }
    std::ranges::sort(types, {}, &core::DataTypeDescriptor::id);
    types.erase(std::unique(types.begin(), types.end(),
                            [](const auto& left, const auto& right) { return left.id == right.id; }),
                types.end());
    const auto type_name_for_data_object = [&types](std::string_view id) -> std::string_view {
        const auto found = std::ranges::find(types, id, &core::DataTypeDescriptor::id);
        if (found == types.end())
            return {};
        return !found->source_name.empty() ? std::string_view{found->source_name} : std::string_view{found->name};
    };
    for (auto& root : input.data_objects) {
        const auto name = type_name_for_data_object(root.data_type_id);
        if (source::TypeRendering::is_string_type_name(name) && (root.string_value || !root.string_text.empty())) {
            root.string_value = true;
            root.unicode_string = source::TypeRendering::is_unicode_string_type_name(name);
            root.display_type_name.clear();
        }
    }
    input.data_types = types;

    const masm::MsvcNameMangler mangler;
    std::map<std::string, std::string, std::less<>> global_link_names;
    struct GlobalOwner final {
        std::string id;
        std::string link_name;
        std::string display_name;
        std::string space;
        std::uint64_t address{};
    };
    std::vector<GlobalOwner> global_owners;
    global_owners.reserve(globals_by_id.size());
    for (const auto& [id, global] : globals_by_id) {
        const auto declaration = global_declarations.find(id);
        if (declaration == global_declarations.end())
            continue;
        const auto qualified_name =
            source::TypeRendering::source_qualified_function_name(global.name, global.namespace_name);
        core::Result<std::string> link_name =
            qualified_name == "__security_cookie"
                ? core::Result<std::string>{qualified_name}
                : mangler.global(qualified_name, global.type_id, types, declaration->second);
        if (!link_name || !valid_msvc_link_name(*link_name))
            continue;
        global_link_names.insert_or_assign(id, *link_name);
        global_owners.push_back({id, *link_name, qualified_name, global.space, global.address});
        if (core::Address{core::AddressSpaceId{global.space}, global.address}.space == region.range.start.space &&
            global.address >= region.range.start.offset && global.address <= region.range.end.offset) {
            input.symbols.push_back({global.address - region.range.start.offset, *link_name,
                                     data_sections::SymbolKind::global, qualified_name, global.type_id, global.size});
        }
    }
    if (input.symbols.size() > maximum_masm_data_section_symbols)
        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "MASM data section exceeds its 131072 emitted-label limit"),
                    "bound_emitted_symbols");
    std::ranges::sort(global_owners, [](const auto& left, const auto& right) {
        if (left.space != right.space)
            return left.space < right.space;
        if (left.address != right.address)
            return left.address < right.address;
        return left.id < right.id;
    });

    std::map<core::Address, std::string> function_link_names;
    for (const auto& [entry, candidate] : function_links) {
        const auto declaration = std::string_view{candidate.declaration};
        std::string link_name;
        if (declaration.starts_with("extern \"C\" ") || candidate.display_name == "main") {
            const auto scope = candidate.display_name.rfind("::");
            link_name = candidate.display_name.substr(scope == std::string::npos ? 0U : scope + 2U);
        } else {
            const auto mangled = mangler.function(candidate.display_name, &candidate.signature, types);
            if (!mangled || !valid_msvc_link_name(*mangled))
                continue; // Keep the original pointer bytes when this ABI cannot be named safely.
            link_name = *mangled;
        }
        function_link_names.insert_or_assign(entry, std::move(link_name));
    }

    std::map<std::string, core::Symbol, std::less<>> external_symbols;
    for (std::size_t offset{}; offset < external_symbol_ids.size();
         offset += core::contracts::maximum_project_model_symbol_descriptor_lookup_count) {
        const auto count = std::min(core::contracts::maximum_project_model_symbol_descriptor_lookup_count,
                                    external_symbol_ids.size() - offset);
        const auto page = query->symbols_by_identity_checked(
            std::span<const std::string>{external_symbol_ids}.subspan(offset, count));
        if (!page)
            return fail(page.error(), "resolve_imported_api_names");
        for (const auto& symbol : *page)
            external_symbols.insert_or_assign(symbol.id.value(), symbol);
    }

    // References do not carry the width of the stored field. Read clustered source bytes in bounded windows and
    // accept a relocation only when the bytes prove an x64 VA pointer or a 32-bit PE RVA. This prevents an RVA
    // plus its adjacent 32-bit size field from being consumed as one 8-byte pointer.
    constexpr std::size_t reference_byte_window_limit{64U * 1024U};
    std::vector<std::uint8_t> reference_byte_window;
    std::uint64_t reference_byte_window_start{std::numeric_limits<std::uint64_t>::max()};
    const auto read_reference_encoding =
        [&](std::size_t candidate_index,
            std::uint64_t target_address) -> core::Result<std::optional<data_sections::ReferenceFieldEncoding>> {
        const auto source_offset = reference_candidates[candidate_index].source_offset;
        if (source_offset > section_size || section_size - static_cast<std::size_t>(source_offset) < 4U)
            return std::optional<data_sections::ReferenceFieldEncoding>{};

        const auto source_window_offset = source_offset - reference_byte_window_start;
        const bool cached = reference_byte_window_start != std::numeric_limits<std::uint64_t>::max() &&
                            source_offset >= reference_byte_window_start &&
                            source_window_offset <= reference_byte_window.size() &&
                            std::min<std::size_t>(8U, section_size - static_cast<std::size_t>(source_offset)) <=
                                reference_byte_window.size() - static_cast<std::size_t>(source_window_offset);
        if (!cached) {
            const auto maximum_end = std::min<std::uint64_t>(section_size, source_offset + reference_byte_window_limit);
            auto read_end = std::min<std::uint64_t>(section_size, source_offset + 8U);
            for (auto index = candidate_index; index < reference_candidates.size(); ++index) {
                const auto next_offset = reference_candidates[index].source_offset;
                if (next_offset < source_offset || next_offset > maximum_end ||
                    next_offset - source_offset > reference_byte_window_limit - 8U)
                    break;
                if (next_offset <= section_size && section_size - static_cast<std::size_t>(next_offset) >= 4U)
                    read_end = std::max(read_end, std::min<std::uint64_t>(section_size, next_offset + 8U));
            }
            reference_byte_window_start = source_offset;
            reference_byte_window.resize(static_cast<std::size_t>(read_end - source_offset));
            const core::Address address{region.range.start.space, region.range.start.offset + source_offset};
            const auto bytes =
                context_.project_state.facade->read_project_memory(address, reference_byte_window.size());
            if (!bytes)
                return std::unexpected(bytes.error());
            const auto values = bytes->values();
            if (values.size() != reference_byte_window.size())
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Project memory returned incomplete MASM reference bytes"));
            std::ranges::copy(values, reference_byte_window.begin());
        }
        const auto byte_offset = static_cast<std::size_t>(source_offset - reference_byte_window_start);
        const auto bytes = std::span<const std::uint8_t>{reference_byte_window}.subspan(byte_offset);
        return data_sections::match_reference_field_encoding(
            bytes, target_address, context_.query_state.preferred_image_base, input.pointer_size);
    };

    std::size_t candidate_cursor{};
    while (candidate_cursor < reference_candidates.size()) {
        const auto source_offset = reference_candidates[candidate_cursor].source_offset;
        auto group_end = candidate_cursor + 1U;
        while (group_end < reference_candidates.size() &&
               reference_candidates[group_end].source_offset == source_offset)
            ++group_end;
        const auto& first = reference_candidates[candidate_cursor];
        bool ambiguous{};
        for (auto index = candidate_cursor + 1U; index < group_end; ++index) {
            const auto& current = reference_candidates[index];
            if (current.target != first.target || current.target_entity != first.target_entity ||
                current.external != first.external) {
                ambiguous = true;
                break;
            }
        }
        if (!ambiguous && source_offset <= section_size && 4U <= section_size - source_offset) {
            const auto imported = external_symbols.find(first.target_entity);
            const auto prototype = first.target ? functions_by_entry.find(*first.target) : functions_by_entry.end();
            const bool imported_function = prototype != functions_by_entry.end() && prototype->second.external;
            if (first.external || imported_function ||
                (imported != external_symbols.end() && imported->second.kind == core::SymbolKind::external)) {
                std::string library =
                    imported == external_symbols.end() ? std::string{"external"} : imported->second.namespace_name;
                std::string api = imported == external_symbols.end() ? first.location_name : imported->second.name;
                if (imported_function) {
                    const auto& metadata = prototype->second;
                    library = metadata.namespace_name.empty() ? std::string{"external"} : metadata.namespace_name;
                    api = source::TypeRendering::source_qualified_function_name(metadata.name, metadata.namespace_name);
                }
                if (imported != external_symbols.end() && !imported->second.external_identity.empty()) {
                    const auto split = imported->second.external_identity.find('!');
                    if (split != std::string::npos) {
                        library = imported->second.external_identity.substr(0U, split);
                        api = imported->second.external_identity.substr(split + 1U);
                    }
                }
                if (api.empty())
                    api = first.location_name.empty() ? first.target_entity : first.location_name;
                if (input.pointer_size <= section_size - source_offset)
                    input.import_slots.push_back(
                        {source_offset, input.pointer_size, std::move(library), std::move(api)});
            } else if (first.target && !first.external) {
                const auto encoding = read_reference_encoding(candidate_cursor, first.target->offset);
                if (!encoding)
                    return fail(encoding.error(), "read_reference_field_bytes");
                if (!encoding->has_value()) {
                    candidate_cursor = group_end;
                    continue;
                }
                if (const auto function = function_link_names.find(*first.target);
                    function != function_link_names.end()) {
                    const auto metadata = functions_by_entry.find(*first.target);
                    const auto display = metadata == functions_by_entry.end()
                                             ? std::string{}
                                             : source::TypeRendering::source_qualified_function_name(
                                                   metadata->second.name, metadata->second.namespace_name,
                                                   source_text_context.source_namespace_name);
                    input.relocations.push_back({source_offset, encoding->value().width, encoding->value().encoding,
                                                 function->second, data_sections::SymbolKind::function, display, 0});
                } else if (prototype != functions_by_entry.end() && !prototype->second.external) {
                    auto display_name = prototype->second.name;
                    const auto identity = prototype->second.identity.value();
                    if (const auto rename = context_.source_state.function_renames.find(identity);
                        rename != context_.source_state.function_renames.end())
                        display_name = rename->second.second;
                    const auto qualified_name = source::TypeRendering::source_qualified_function_name(
                        display_name, prototype->second.namespace_name, source_text_context.source_namespace_name);
                    input.unresolved_reference_fields.push_back(
                        {source_offset, encoding->value().width,
                         "Function pointer to " + qualified_name + "; source declaration is not materialized"});
                } else {
                    const GlobalOwner* owner{};
                    const auto owner_end = std::upper_bound(global_owners.begin(), global_owners.end(),
                                                            std::pair{first.target->space.name(), first.target->offset},
                                                            [](const auto& address, const GlobalOwner& candidate) {
                                                                return address.first < candidate.space ||
                                                                       (address.first == candidate.space &&
                                                                        address.second < candidate.address);
                                                            });
                    if (owner_end != global_owners.begin()) {
                        const auto& possible = *std::prev(owner_end);
                        if (possible.space == first.target->space.name())
                            owner = std::addressof(possible);
                    }
                    if (owner && first.target->offset - owner->address <=
                                     static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
                        const auto addend = static_cast<std::int64_t>(first.target->offset - owner->address);
                        input.relocations.push_back({source_offset, encoding->value().width, encoding->value().encoding,
                                                     owner->link_name, data_sections::SymbolKind::global,
                                                     owner->display_name, addend});
                    }
                }
            }
        }
        candidate_cursor = group_end;
    }

    if (input.relocations.size() > input.maximum_relocations ||
        input.import_slots.size() > maximum_masm_data_section_symbols)
        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "MASM data-section relocation or import overlay exceeds its safety bound"),
                    "bound_section_overlays");

    telemetry::Span publication_span{"source.masm_data_section.publish", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
    const auto output_path = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" / "asm" /
                             (data_sections::safe_section_file_stem(artifact_name) + ".asm");
    std::error_code write_error;
    std::optional<core::Error> render_error;
    std::optional<data_sections::StreamSummary> summary;
    try {
        source::GeneratedSourceRepository::write_generated_stream(
            output_path,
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
                    const auto bytes = context_.project_state.facade->read_project_memory(address, destination.size());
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
                    return output.good();
                };
                auto rendered = data_sections::MaterializationService{}.materialize_to(input, read_bytes, write_text);
                if (!rendered) {
                    render_error = rendered.error();
                    throw RpcError{-32001, rendered.error().message};
                }
                summary = std::move(*rendered);
            },
            write_error, &publication_span);
    } catch (const RpcError& error) {
        if (render_error)
            return fail(std::move(*render_error), "render_section");
        return fail(core::Error::make(core::DiagnosticCode::io_failure, error.what()), "publish_section");
    } catch (const std::exception& error) {
        return fail(core::Error::make(core::DiagnosticCode::io_failure, error.what()), "publish_section");
    }
    if (write_error)
        return fail(core::Error::make(core::DiagnosticCode::io_failure,
                                      "Unable to publish MASM data section: " + write_error.message()),
                    "publish_section");
    if (!summary || !summary->compile_ready)
        return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                      "MASM data-section renderer did not produce a compile-ready artifact"),
                    "validate_render_result");
    publication_span.attribute("recode.source.masm.section.output_bytes",
                               static_cast<std::int64_t>(summary->output_byte_count));
    publication_span.attribute("recode.source.masm.section.relocations",
                               static_cast<std::int64_t>(summary->relocation_count));
    publication_span.attribute("recode.source.masm.section.raw_bytes",
                               static_cast<std::int64_t>(summary->raw_byte_count));
    publication_span.result("published");
    span.attribute("recode.source.masm.section.global_labels", static_cast<std::int64_t>(input.symbols.size()));
    span.attribute("recode.source.masm.section.reference_targets", static_cast<std::int64_t>(reference_targets.size()));
    span.attribute("recode.source.masm.section.input_fingerprint_bytes",
                   static_cast<std::int64_t>(input_fingerprint.size()));
    span.result("compile_ready");
    return {};
}

} // namespace recode::runtime::rpc::service
