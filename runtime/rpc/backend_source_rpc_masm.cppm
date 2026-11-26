// Captures bounded, revision-pinned Listing and generated-source facts for MASM companion publication.
module recode.runtime.rpc.service.backend_source_rpc;

import std;

namespace recode::runtime::rpc::service {
namespace {

namespace masm = recode::source_materialization::masm;
namespace data_sections = recode::source_materialization::masm::data_sections;

constexpr std::size_t maximum_masm_functions_per_file{9'000U};
constexpr std::size_t maximum_masm_instructions_per_file{25'000U};
constexpr std::size_t maximum_masm_instruction_bytes_per_file{2U * 1024U * 1024U};
constexpr std::size_t maximum_masm_references_per_file{8'192U};
constexpr std::size_t maximum_masm_references_per_address{256U};
constexpr std::size_t maximum_masm_types_per_file{16'384U};
constexpr std::size_t maximum_masm_read_only_data_bytes_per_file{16U * 1024U * 1024U};
constexpr std::size_t maximum_masm_read_only_data_range_bytes{64U * 1024U};
constexpr std::size_t maximum_masm_global_declaration_file_bytes{128U * 1024U * 1024U};
constexpr std::size_t maximum_masm_global_declaration_bytes{64U * 1024U};

[[nodiscard]] std::string local_masm_function_name(const core::Address& address,
                                                    std::string_view database_name = {}) {
    // Function stubs belong only to this assembly object. The MASM renderer validates their PROC definitions
    // against the same MSVC decorated identity grammar, so keep the private stub's linker spelling valid.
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

[[nodiscard]] bool valid_msvc_link_name(std::string_view value) noexcept {
    return !value.empty() && value.size() <= 4096U && value.front() == '?' &&
           std::ranges::all_of(value, [](unsigned char character) {
               return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                      (character >= '0' && character <= '9') || character == '_' || character == '@' ||
                      character == '$' || character == '?';
           });
}

[[nodiscard]] bool is_read_only_data_section(std::string_view name) noexcept {
    return name == ".rdata" || name.starts_with(".rdata$");
}

[[nodiscard]] std::string local_read_only_data_label(const core::Address& address) {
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

[[nodiscard]] std::size_t memory_operand_access_size(std::string_view assembly) noexcept {
    std::string upper{assembly};
    std::ranges::transform(upper, upper.begin(), [](unsigned char character) {
        return static_cast<char>(std::toupper(character));
    });
    constexpr std::array<std::pair<std::string_view, std::size_t>, 9U> access_sizes{{
        {"ZMMWORD PTR", 64U}, {"YMMWORD PTR", 32U}, {"XMMWORD PTR", 16U}, {"TBYTE PTR", 10U},
        {"FWORD PTR", 6U}, {"QWORD PTR", 8U}, {"DWORD PTR", 4U}, {"WORD PTR", 2U}, {"BYTE PTR", 1U},
    }};
    for (const auto& [spelling, size] : access_sizes)
        if (upper.find(spelling) != std::string::npos)
            return size;
    return 1U;
}

[[nodiscard]] std::string_view strip_leading_cpp_line_comments(std::string_view declaration) noexcept {
    while (true) {
        const auto first = declaration.find_first_not_of(" \t\r\n");
        if (first == std::string_view::npos)
            return {};
        declaration.remove_prefix(first);
        if (!declaration.starts_with("//"))
            return declaration;
        const auto line_end = declaration.find('\n');
        if (line_end == std::string_view::npos)
            return {};
        declaration.remove_prefix(line_end + 1U);
    }
}

[[nodiscard]] bool is_function_reference(core::ReferenceKind kind) noexcept {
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

/// Looks up only the selected generated member blocks, grouping indexed owner lookups and disk reads by file.
/// @param query Pinned project query used to resolve current member ownership.
/// @param project_root Root containing the managed `recode` directory.
/// @param ids Stable identities of the members referenced by one companion.
/// @param kind Selects the marker grammar and physical definition/declaration needed for the ABI.
/// @return Bounded source spelling by stable identity; missing or not-yet-published blocks are omitted.
[[nodiscard]] std::map<std::string, std::string, std::less<>> collect_generated_masm_declarations(
    const std::shared_ptr<const core::contracts::IProjectQuery>& query, std::string_view project_root,
    std::span<const std::string> ids, core::GeneratedSourceEntityKind kind) {
    std::map<std::string, std::string, std::less<>> declarations;
    if (!query || ids.empty())
        return declarations;

    const bool is_function = kind == core::GeneratedSourceEntityKind::function;
    const auto marker_prefix = is_function ? std::string_view{"// <recode-function id=\""}
                                           : std::string_view{"// <recode-global id=\""};
    const auto end_marker = is_function ? std::string_view{"// </recode-function>"}
                                        : std::string_view{"// </recode-global>"};
    std::map<std::string, std::vector<std::string>, std::less<>> ids_by_path;
    constexpr std::size_t batch_size{core::contracts::maximum_generated_source_member_owner_batch_size};
    for (std::size_t offset{}; offset < ids.size(); offset += batch_size) {
        const auto count = std::min(batch_size, ids.size() - offset);
        std::vector<core::GeneratedSourceFileMember> members;
        members.reserve(count);
        for (const auto& id : ids.subspan(offset, count))
            members.push_back({kind, id, core::GeneratedSourceEntityRole::definition});
        const auto owners = query->generated_source_member_owners(members);
        if (!owners)
            continue;
        for (const auto& owner : *owners) {
            const auto relative = std::filesystem::path{owner.relative_path};
            if (relative.empty() || relative.is_absolute() ||
                std::ranges::any_of(relative, [](const auto& component) { return component == ".."; }))
                continue;
            ids_by_path[relative.generic_string()].push_back(owner.member.entity_id);
        }
    }

    std::size_t total_file_bytes{};
    for (const auto& [relative_path, ids] : ids_by_path) {
        const auto path = (std::filesystem::path{project_root} / "recode" / relative_path).lexically_normal();
        std::error_code file_size_error;
        const auto file_size = std::filesystem::file_size(path, file_size_error);
        if (file_size_error || file_size > maximum_masm_global_declaration_file_bytes ||
            file_size > maximum_masm_global_declaration_file_bytes -
                            std::min(maximum_masm_global_declaration_file_bytes, total_file_bytes))
            continue;
        total_file_bytes += static_cast<std::size_t>(file_size);

        std::unordered_set<std::string> pending_ids(ids.begin(), ids.end());
        std::ifstream source{path, std::ios::binary};
        if (!source)
            continue;
        std::string current_id;
        std::string declaration;
        std::string line;
        std::size_t scanned_bytes{};
        while (!pending_ids.empty() && std::getline(source, line)) {
            scanned_bytes += line.size() + 1U;
            if (scanned_bytes > maximum_masm_global_declaration_file_bytes)
                break;
            if (line.starts_with(marker_prefix)) {
                const auto end = line.find("\">", marker_prefix.size());
                current_id = end == std::string::npos ? std::string{} :
                    line.substr(marker_prefix.size(), end - marker_prefix.size());
                if (!pending_ids.contains(current_id))
                    current_id.clear();
                declaration.clear();
                continue;
            }
            if (current_id.empty())
                continue;
            // The signature parser needs the opening brace, not the function body. Keeping the body out of
            // the map bounds retained source even for a file with large decompiled definitions.
            if (is_function) {
                if (const auto brace = line.find('{'); brace != std::string::npos) {
                    if (declaration.size() + brace + 1U <= maximum_masm_global_declaration_bytes) {
                        declaration.append(line, 0U, brace + 1U);
                        declarations.insert_or_assign(current_id, std::move(declaration));
                        pending_ids.erase(current_id);
                    }
                    current_id.clear();
                    declaration.clear();
                    continue;
                }
            }
            if (!is_function) {
                if (line == end_marker) {
                    const auto source_declaration = strip_leading_cpp_line_comments(declaration);
                    if (!source_declaration.empty())
                        declarations.insert_or_assign(current_id, std::string{source_declaration});
                    pending_ids.erase(current_id);
                    current_id.clear();
                    declaration.clear();
                    continue;
                }
                declaration.append(line);
                declaration.push_back('\n');
                const auto source_declaration = strip_leading_cpp_line_comments(declaration);
                const auto terminator = source_declaration.find_first_of("={;");
                if (terminator != std::string_view::npos) {
                    const auto prefix = source_declaration.substr(0U, terminator);
                    if (!prefix.empty())
                        declarations.insert_or_assign(current_id, std::string{prefix});
                    pending_ids.erase(current_id);
                    current_id.clear();
                    declaration.clear();
                    continue;
                }
                if (declaration.size() > maximum_masm_global_declaration_bytes) {
                    current_id.clear();
                    declaration.clear();
                }
                continue;
            }
            if (line == end_marker) {
                if (!declaration.empty()) {
                    const auto source_declaration = is_function
                        ? std::string_view{declaration}
                        : strip_leading_cpp_line_comments(declaration);
                    if (!source_declaration.empty())
                        declarations.insert_or_assign(current_id, source_declaration);
                }
                pending_ids.erase(current_id);
                current_id.clear();
                declaration.clear();
                continue;
            }
            if (declaration.size() + line.size() + 1U > maximum_masm_global_declaration_bytes) {
                current_id.clear();
                declaration.clear();
                continue;
            }
            declaration.append(line);
            declaration.push_back('\n');
        }
    }
    return declarations;
}

/// Returns the ABI-relevant prefix of the managed definition for a single function.
/// @param source Exact bytes of the companion C++ translation unit.
/// @param entity_id Stable identity used in the member marker.
/// @return The declaration through its opening brace, or an empty view when unavailable.
[[nodiscard]] std::string_view masm_function_declaration(std::string_view source, std::string_view entity_id) {
    if (entity_id.empty() || entity_id.size() > 4096U)
        return {};
    const std::string marker = "// <recode-function id=\"" + std::string{entity_id} + "\">";
    const auto begin = source.find(marker);
    if (begin == std::string_view::npos)
        return {};
    const auto declaration_line = source.find('\n', begin + marker.size());
    if (declaration_line == std::string_view::npos)
        return {};
    const auto definition = source.substr(declaration_line + 1U, maximum_masm_global_declaration_bytes);
    const auto brace = definition.find_first_of("{;");
    return brace == std::string_view::npos || definition[brace] != '{' ? std::string_view{}
                                                                     : definition.substr(0U, brace + 1U);
}

/// Extracts an explicit pointer return when the recovered signature lost the emitted alias spelling.
/// @param definition A single managed C++ function declarator, not its body.
/// @return The trimmed C++ return-type spelling when it is a pointer or reference.
[[nodiscard]] std::optional<std::string> source_pointer_return_spelling(std::string_view definition) {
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

std::map<std::string, std::string, std::less<>>
BackendSourceRpcService::generated_masm_declarations(
    const std::shared_ptr<const core::contracts::IProjectQuery>& query, std::string_view project_root,
    std::span<const std::string> ids, core::GeneratedSourceEntityKind kind) const {
    return collect_generated_masm_declarations(query, project_root, ids, kind);
}

std::optional<BackendSourceRpcService::MasmFunctionSignature>
BackendSourceRpcService::recover_masm_function_signature(
    const core::FunctionSnapshot& function, std::string_view declaration,
    const std::shared_ptr<const core::contracts::IProjectQuery>& query) const {
    MasmFunctionSignature recovered;
    auto signature = function_signature_for_source(function, declaration, query, nullptr, true, false,
                                                    &recovered.declaration_name, &recovered.c_linkage);
    if (!signature)
        return std::nullopt;
    // Keep pointer aliases and emitted array extents; canonical analyzer IDs are needed for callback aliases
    // when the recovered transient C++ spelling alone cannot expose the nested calling convention.
    if (const auto return_type = source_pointer_return_spelling(declaration))
        signature->return_type = core::DataTypeId{*return_type};
    if (function.signature && signature->parameters.size() == function.signature->parameters.size())
        for (std::size_t index{}; index < signature->parameters.size(); ++index)
            if (signature->parameters[index].type.value().find("(*)[") == std::string::npos)
                signature->parameters[index].type = function.signature->parameters[index].type;
    recovered.signature = std::move(*signature);
    return recovered;
}

std::string BackendSourceRpcService::masm_function_link_name(
    const core::Address& entry, std::string_view qualified_name, const MasmFunctionSignature* recovered,
    std::span<const core::DataTypeDescriptor> types) {
    if ((recovered && recovered->c_linkage) || qualified_name == "main") {
        const auto name = recovered && recovered->c_linkage && !recovered->declaration_name.empty()
                              ? std::string_view{recovered->declaration_name} : qualified_name;
        const auto scope = name.rfind("::");
        return std::string{name.substr(scope == std::string_view::npos ? 0U : scope + 2U)};
    }
    auto mangled = masm::MsvcNameMangler{}.function(qualified_name, recovered ? &recovered->signature : nullptr, types);
    if (mangled && valid_msvc_link_name(*mangled))
        return std::move(*mangled);
    return local_masm_function_name(entry);
}

core::Result<std::string> BackendSourceRpcService::masm_global_link_name(
    std::string_view qualified_name, std::string_view type_id, std::span<const core::DataTypeDescriptor> types,
    std::string_view declaration) {
    // Real import-address slots are supplied by the generated DLL import libraries, not by recovered image bytes.
    if (qualified_name.starts_with("__imp_"))
        return std::string{qualified_name};
    // The selected CRT owns its reserved, undecorated __security_cookie. Ordinary data decoration reserves
    // a separate name for the original image's captured slot and all of its recovered-code references.
    return masm::MsvcNameMangler{}.global(qualified_name, type_id, types, declaration);
}

void BackendSourceRpcService::publish_masm_companion(const core::SourceMaterializedFile& source_file) const {
    if (source_file.file_kind != core::GeneratedSourceFileKind::implementation ||
        std::filesystem::path{source_file.relative_path}.extension() != ".cpp")
        return;

    auto companion_path = std::filesystem::path{source_file.relative_path};
    companion_path.replace_extension(".asm");
    const auto absolute_companion_path = std::filesystem::path{context_.project_state.descriptor.rootPath} /
                                         "recode" / companion_path;
    const auto remove_companion = [&] {
        static_cast<void>(source::GeneratedSourceRepository::remove_generated_file(absolute_companion_path));
    };
    if (!context_.project_state.facade)
        throw RpcError{-32001, "A project must be open before publishing a MASM companion."};

    const auto live_query = context_.project_state.facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "Unable to pin the generated source layout for its MASM companion."};
    const auto selected = query->generated_source_file(source_file.file_id);
    if (!selected)
        throw RpcError{-32001, "Unable to read the source layout for its MASM companion: " +
                                   selected.error().message};
    if (!selected->has_value() || selected->value().relative_path != source_file.relative_path ||
        !core::generated_source_file_generates_masm(selected->value())) {
        remove_companion();
        return;
    }
    const auto& layout = selected->value();
    // Remove an older generation before capture so a failed regeneration cannot leave a stale sidecar selected by
    // materialized_sources.json.
    remove_companion();
    if (target_pointer_size() != 8U)
        throw RpcError{-32001, "MSVC MASM materialization currently supports only x64 implementation files."};

    std::vector<std::string> function_ids;
    function_ids.reserve(layout.members.size());
    for (const auto& member : layout.members) {
        if (member.role != core::GeneratedSourceEntityRole::definition)
            continue;
        if (member.entity_kind == core::GeneratedSourceEntityKind::function)
            function_ids.push_back(member.entity_id);
    }
    if (function_ids.size() > maximum_masm_functions_per_file)
        throw RpcError{-32001, "MASM source-file membership exceeds its bounded definition count."};
    if (function_ids.empty()) {
        // Keep the requested companion artifact for global-only C++ translation units, but do not emit any global
        // storage definitions in MASM. Their definitions stay in the C++ translation unit.
        masm::Input empty_input;
        empty_input.implementation_relative_path = source_file.relative_path;
        empty_input.preferred_image_base = context_.query_state.preferred_image_base;
        const auto empty_output = masm::MaterializationService{}.materialize(empty_input);
        if (!empty_output)
            throw RpcError{-32001, "Unable to render empty MASM companion: " + empty_output.error().message};
        std::error_code write_error;
        source::GeneratedSourceRepository::write_generated(absolute_companion_path, empty_output->content, write_error);
        if (write_error)
            throw RpcError{-32001, "Unable to publish the MASM companion: " + write_error.message()};
        return;
    }

    std::vector<core::FunctionSnapshot> functions;
    functions.reserve(function_ids.size());
    constexpr std::size_t function_batch_size{core::contracts::maximum_function_snapshot_identity_batch_size};
    for (std::size_t offset{}; offset < function_ids.size(); offset += function_batch_size) {
        const auto count = std::min(function_batch_size, function_ids.size() - offset);
        const auto selected_functions = query->function_snapshots_by_identity(
            std::span<const std::string>{function_ids}.subspan(offset, count));
        if (!selected_functions)
            throw RpcError{-32001, "Unable to resolve MASM function members: " +
                                       selected_functions.error().message};
        functions.insert(functions.end(), selected_functions->begin(), selected_functions->end());
    }
    if (functions.size() != function_ids.size())
        throw RpcError{-32001, "A function definition in the MASM file layout no longer exists."};

    telemetry::Span masm_span{"source.file.masm", telemetry::current_operation_id(),
                              telemetry::SpanKind::internal, "source"};
    // Both sides of an assembly reference must go through the same recovery. Using the raw archive signature
    // for the caller and the emitted declaration for the callee drops reconstructed ABI parameters such as this.
    std::vector<MasmFunctionSignature> signatures;
    signatures.reserve(functions.size());
    for (const auto& function : functions) {
        const auto declaration = masm_function_declaration(source_file.content, function.key.entity.value());
        auto signature = recover_masm_function_signature(function, declaration, query);
        if (!signature)
            throw RpcError{-32001, "Unable to recover a compilable ABI signature for MASM function " +
                                       function.key.entity.value()};
        signatures.push_back(std::move(*signature));
    }

    masm::Input input;
    input.implementation_relative_path = source_file.relative_path;
    input.preferred_image_base = context_.query_state.preferred_image_base;
    std::unordered_map<std::string, std::string> link_names_by_entity;
    std::map<core::Address, std::vector<core::Reference>> references_by_address;
    std::vector<core::Address> reference_addresses;
    std::map<core::Address, std::vector<std::pair<std::size_t, std::size_t>>> instruction_locations;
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
    for (std::size_t function_index{}; function_index < functions.size(); ++function_index) {
        const auto& function = functions[function_index];
        masm::Function masm_function;
        masm_function.entity_id = function.key.entity.value();
        masm_function.display_name = function_name(function);

        for (const auto& body_range : function.body.ranges()) {
            std::size_t offset{};
            std::optional<std::size_t> expected_total;
            do {
                core::contracts::ListingQueryRange range;
                range.address_space = body_range.start.space;
                range.start_offset = body_range.start.offset;
                range.end_offset_inclusive = body_range.end.offset;
                range.offset = offset;
                range.limit = core::contracts::maximum_listing_query_page_size;
                range.direction = core::contracts::ListingQueryDirection::forward;
                range.include_instructions_overlapping_start = false;
                const auto page = query->listing_range_page(
                    range, {}, core::contracts::QueryAccessPattern::bounded_transient);
                if (!page)
                    throw RpcError{-32001, "Unable to read MASM function instructions: " + page.error().message};
                const auto page_valid = core::contracts::validate_listing_query_page(
                    *page, offset, range.limit, expected_total);
                if (!page_valid)
                    throw RpcError{-32001, "MASM Listing range returned an inconsistent page: " +
                                               page_valid.error().message};
                expected_total = page->total_count;
                if (page->records.size() > maximum_masm_instructions_per_file -
                                               std::min(maximum_masm_instructions_per_file, instruction_count))
                    throw RpcError{-32001, "MASM file exceeds its 25000-instruction working-set bound."};
                for (const auto& record : page->records) {
                    const auto& instruction = record.instruction;
                    if (instruction.key.address.space != body_range.start.space ||
                        instruction.key.address.offset < body_range.start.offset ||
                        instruction.key.address.offset > body_range.end.offset || instruction.bytes.empty() ||
                        instruction.bytes.size() > 15U || instruction.length != instruction.bytes.size())
                        throw RpcError{-32001, "A MASM function range contains an incomplete instruction snapshot."};
                    if (instruction.bytes.size() > maximum_masm_instruction_bytes_per_file -
                                                       std::min(maximum_masm_instruction_bytes_per_file,
                                                                instruction_bytes))
                        throw RpcError{-32001, "MASM file exceeds its 2 MiB instruction-byte working-set bound."};
                    masm::Instruction converted;
                    converted.address = instruction.key.address;
                    converted.bytes = instruction.bytes.values();
                    converted.assembly = instruction.assembly;
                    // Native providers can store the mnemonic separately and put only operands in assembly.
                    // GZF rows may already include it; prefix only when the first token is different.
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
                    const auto converted_index = masm_function.instructions.size();
                    instruction_locations[instruction.key.address].emplace_back(function_index, converted_index);
                    reference_addresses.push_back(instruction.key.address);
                    instruction_bytes += instruction.bytes.size();
                    ++instruction_count;
                    masm_function.instructions.push_back(std::move(converted));
                }
                offset += page->records.size();
                if (offset < page->total_count && page->records.empty())
                    throw RpcError{-32001, "MASM Listing pagination stopped before the function range ended."};
            } while (expected_total && offset < *expected_total);
        }
        input.functions.push_back(std::move(masm_function));
    }

    std::vector<std::string> type_ids;
    const auto append_type_id = [&type_ids](std::string_view type_id) {
        if (!type_id.empty())
            type_ids.emplace_back(type_id);
    };
    for (const auto& signature : signatures) {
        append_type_id(signature.signature.return_type.value());
        for (const auto& parameter : signature.signature.parameters)
            append_type_id(parameter.type.value());
    }
    std::ranges::sort(type_ids);
    type_ids.erase(std::unique(type_ids.begin(), type_ids.end()), type_ids.end());
    std::vector<core::DataTypeDescriptor> types;
    std::unordered_set<std::string> visited_type_ids(type_ids.begin(), type_ids.end());
    for (std::size_t cursor{}; cursor < type_ids.size();) {
        if (type_ids.size() > maximum_masm_types_per_file)
            throw RpcError{-32001, "MASM type closure exceeds its 16384-descriptor working-set bound."};
        const auto count = std::min(core::contracts::maximum_project_model_type_descriptor_lookup_count,
                                    type_ids.size() - cursor);
        const auto selected_types = query->data_types_by_identity_checked(
            std::span<const std::string>{type_ids}.subspan(cursor, count));
        if (!selected_types)
            throw RpcError{-32001, "Unable to read MASM type descriptors: " + selected_types.error().message};
        types.insert(types.end(), selected_types->begin(), selected_types->end());
        for (const auto& type : *selected_types) {
            if (!type.element_type.empty() && visited_type_ids.emplace(type.element_type).second)
                type_ids.push_back(type.element_type);
            if (type.function_signature) {
                const auto& signature = *type.function_signature;
                if (!signature.return_type.empty() && visited_type_ids.emplace(signature.return_type).second)
                    type_ids.push_back(signature.return_type);
                for (const auto& parameter : signature.parameters)
                    if (!parameter.type_id.empty() && visited_type_ids.emplace(parameter.type_id).second)
                        type_ids.push_back(parameter.type_id);
            }
        }
        cursor += count;
    }
    std::ranges::sort(types, {}, &core::DataTypeDescriptor::id);
    types.erase(std::unique(types.begin(), types.end(), [](const auto& left, const auto& right) {
                    return left.id == right.id;
                }),
                types.end());

    const auto global_link_name = [&](const GeneratedGlobalSymbol& global, std::string_view declaration) {
        const auto name = source::TypeRendering::source_qualified_function_name(global.name, global.namespace_name);
        return masm_global_link_name(name, global.type_id, types, declaration);
    };
    for (std::size_t index{}; index < functions.size(); ++index) {
        auto link_name = masm_function_link_name(functions[index].key.entry, input.functions[index].display_name,
                                                  std::addressof(signatures[index]), types);
        input.functions[index].msvc_link_name = link_name;
        link_names_by_entity.emplace(input.functions[index].entity_id, std::move(link_name));
    }

    std::ranges::sort(reference_addresses);
    reference_addresses.erase(std::unique(reference_addresses.begin(), reference_addresses.end()),
                              reference_addresses.end());
    if (reference_addresses.size() > maximum_masm_instructions_per_file)
        throw RpcError{-32001, "MASM reference capture exceeds its per-file source-address bound."};
    std::vector<std::string> reference_target_ids;
    std::size_t captured_references{};
    constexpr std::size_t reference_source_batch_size{64U};
    for (std::size_t batch_offset{}; batch_offset < reference_addresses.size();
         batch_offset += reference_source_batch_size) {
        const auto batch_count = std::min(reference_source_batch_size, reference_addresses.size() - batch_offset);
        const auto batch = std::span<const core::Address>{reference_addresses}.subspan(batch_offset, batch_count);
        for (std::size_t page_offset{};; page_offset += 64U) {
            const auto pages = query->references_from_pages(batch, page_offset, 64U);
            if (!pages)
                throw RpcError{-32001, "Unable to resolve MASM references from the indexed project database: " +
                                           pages.error().message};
            if (pages->size() != batch_count)
                throw RpcError{-32001, "MASM reference batch returned an inconsistent page count."};
            bool has_more{};
            for (std::size_t index{}; index < batch_count; ++index) {
                const auto& page = (*pages)[index];
                if (page.offset != page_offset || page.references.size() > 64U)
                    throw RpcError{-32001, "MASM reference page violates its bounded query contract."};
                if (page.total_count > page_offset + page.references.size())
                    has_more = true;
                for (const auto& reference : page.references) {
                    if (reference.source != batch[index] || reference.source_reference)
                        continue;
                    if (++captured_references > maximum_masm_references_per_file)
                        throw RpcError{-32001, "MASM file exceeds its 8192-reference working-set bound."};
                    references_by_address[reference.source].push_back(reference);
                    if (reference.target_entity)
                        reference_target_ids.push_back(reference.target_entity->value());
                }
            }
            if (!has_more)
                break;
            if (page_offset + 64U >= maximum_masm_references_per_address)
                throw RpcError{-32001, "One MASM instruction has more than 256 indexed references."};
        }
    }

    std::ranges::sort(reference_target_ids);
    reference_target_ids.erase(std::unique(reference_target_ids.begin(), reference_target_ids.end()),
                               reference_target_ids.end());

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
    // For address-backed references without an exact generated symbol, pick the closest preceding emitted C++
    // global by identity. Follow address identity even for addends beyond the declared size: references can name
    // fields or array elements, and compileability takes priority over runtime layout equivalence here.
    const auto nearest_globals = query->nearest_generated_global_symbols_at_or_before(reference_target_addresses);
    if (!nearest_globals)
        throw RpcError{-32001, "Unable to resolve nearest generated MASM global owners: " +
                                   nearest_globals.error().message};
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
            const auto symbols = query->symbols_of_kind_in_address_ranges(kind, ranges);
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
            const auto selected = query->function_prototypes_at(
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
    std::vector<core::FunctionSnapshot> referenced_functions;
    for (std::size_t offset{}; offset < reference_target_ids.size(); offset += function_batch_size) {
        const auto count = std::min(function_batch_size, reference_target_ids.size() - offset);
        const auto selected_functions = query->function_snapshots_by_identity(
            std::span<const std::string>{reference_target_ids}.subspan(offset, count));
        if (!selected_functions)
            throw RpcError{-32001, "Unable to resolve MASM function reference targets: " +
                                       selected_functions.error().message};
        referenced_functions.insert(referenced_functions.end(), selected_functions->begin(),
                                    selected_functions->end());
    }
    std::vector<core::Symbol> referenced_symbols;
    constexpr std::size_t symbol_batch_size{core::contracts::maximum_project_model_symbol_descriptor_lookup_count};
    for (std::size_t offset{}; offset < reference_target_ids.size(); offset += symbol_batch_size) {
        const auto count = std::min(symbol_batch_size, reference_target_ids.size() - offset);
        const auto selected_symbols = query->symbols_by_identity_checked(
            std::span<const std::string>{reference_target_ids}.subspan(offset, count));
        if (!selected_symbols)
            throw RpcError{-32001, "Unable to resolve MASM symbol reference targets: " +
                                       selected_symbols.error().message};
        referenced_symbols.insert(referenced_symbols.end(), selected_symbols->begin(), selected_symbols->end());
    }
    // Definitions use the same mangler and declarations as the materialized C++ translation units. A stored
    // external_identity can represent an original binary symbol whose recovered type does not match the current
    // C++ declaration (for example, unsigned long may be recovered as uint32); overriding the generated identity
    // makes MASM references fail to link against the actual C++ object symbol.
    std::vector<std::string> referenced_function_ids;
    for (const auto& function : referenced_functions)
        if (!link_names_by_entity.contains(function.key.entity.value()) && !function.external &&
            !function.body.ranges().empty())
            referenced_function_ids.push_back(function.key.entity.value());
    const auto referenced_function_declarations = generated_masm_declarations(
        query, context_.project_state.descriptor.rootPath, referenced_function_ids,
        core::GeneratedSourceEntityKind::function);
    std::map<std::string, MasmFunctionSignature, std::less<>> referenced_signatures;
    std::vector<std::string> referenced_type_ids;
    for (const auto& function : referenced_functions) {
        const auto& id = function.key.entity.value();
        if (link_names_by_entity.contains(id) || function.external || function.body.ranges().empty())
            continue;
        const auto source = referenced_function_declarations.find(id);
        const auto declaration = source == referenced_function_declarations.end() ? std::string_view{} : source->second;
        if (auto signature = recover_masm_function_signature(function, declaration, query)) {
            referenced_type_ids.push_back(signature->signature.return_type.value());
            for (const auto& parameter : signature->signature.parameters)
                referenced_type_ids.push_back(parameter.type.value());
            referenced_signatures.emplace(id, std::move(*signature));
        }
    }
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
        if (types.size() >= maximum_masm_types_per_file)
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
        const auto selected_types = query->data_types_by_identity_checked(batch);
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
    const auto global_declarations = generated_masm_declarations(
        query, context_.project_state.descriptor.rootPath, referenced_global_ids, core::GeneratedSourceEntityKind::global);
    for (const auto& function : referenced_functions) {
        const auto& id = function.key.entity.value();
        if (link_names_by_entity.contains(id) || function.external || function.body.ranges().empty())
            continue;
        const auto signature = referenced_signatures.find(id);
        link_names_by_entity.emplace(id, masm_function_link_name(
            function.key.entry, function_name(function),
            signature == referenced_signatures.end() ? nullptr : std::addressof(signature->second), types));
    }
    std::unordered_set<std::string> external_function_ids;
    for (const auto& function : referenced_functions)
        if (function.external || function.body.ranges().empty())
            external_function_ids.emplace(function.key.entity.value());
    for (const auto& symbol : referenced_symbols)
        if (!external_function_ids.contains(symbol.id.value())) {
            if (symbol.kind == core::SymbolKind::external && symbol.source == core::SymbolSource::import &&
                !symbol.name.empty()) {
                std::string import_link_name{"__imp_"};
                import_link_name += symbol.name;
                link_names_by_entity.try_emplace(symbol.id.value(), std::move(import_link_name));
            } else if (symbol.kind != core::SymbolKind::label && symbol.kind != core::SymbolKind::data &&
                       valid_msvc_link_name(symbol.external_identity))
                link_names_by_entity.try_emplace(symbol.id.value(), symbol.external_identity);
        }
    std::unordered_map<std::string, core::SymbolKind> referenced_symbol_kinds_by_id;
    std::unordered_map<std::string, const core::Symbol*> referenced_symbols_by_id;
    referenced_symbol_kinds_by_id.reserve(referenced_symbols.size());
    referenced_symbols_by_id.reserve(referenced_symbols.size());
    for (const auto& symbol : referenced_symbols) {
        referenced_symbol_kinds_by_id.emplace(symbol.id.value(), symbol.kind);
        referenced_symbols_by_id.emplace(symbol.id.value(), std::addressof(symbol));
    }
    const auto is_import_symbol = [](const core::Symbol& symbol) {
        return symbol.source == core::SymbolSource::import &&
               (symbol.kind == core::SymbolKind::external ||
                (symbol.kind == core::SymbolKind::data && symbol.name.starts_with("__imp_")));
    };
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

    std::map<core::Address, std::string> owned_global_ids_by_address;
    // A section-anchor label and a semantic global can occupy the same bytes. Only a source definition makes
    // an address candidate a linker provider; redecorating every raw label creates undefined externals.
    for (const auto& [id, global] : referenced_globals_by_id) {
        const auto declaration = global_declarations.find(id);
        // A global can be resolved by its DB symbol/address even when its generated definition block is not
        // available yet (for example, the file-owner projection has not been published). The canonical type
        // descriptor still gives MSVC mangling enough information for ordinary globals such as engine_state.
        auto mangled = global_link_name(global, declaration == global_declarations.end()
                                                     ? std::string_view{}
                                                     : std::string_view{declaration->second});
        if (!mangled)
            continue;
        link_names_by_entity.try_emplace(id, std::move(*mangled));
        if (declaration != global_declarations.end()) {
            const core::Address address{core::AddressSpaceId{global.space}, global.address};
            owned_global_ids_by_address.try_emplace(address, id);
        }
    }

    std::map<core::Address, masm::Function> unresolved_function_stubs;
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

    struct GlobalOwnerCandidate final {
        std::string entity_id;
        const GeneratedGlobalSymbol* symbol{};
    };
    std::vector<GlobalOwnerCandidate> global_owner_candidates;
    global_owner_candidates.reserve(referenced_globals_by_id.size());
    for (const auto& [id, global] : referenced_globals_by_id)
        if (link_names_by_entity.contains(id) && global_declarations.contains(id))
            global_owner_candidates.push_back({id, std::addressof(global)});
    std::ranges::sort(global_owner_candidates, [](const auto& left, const auto& right) {
        if (left.symbol->space != right.symbol->space)
            return left.symbol->space < right.symbol->space;
        if (left.symbol->address != right.symbol->address)
            return left.symbol->address < right.symbol->address;
        return left.entity_id < right.entity_id;
    });
    global_owner_candidates.erase(
        std::unique(global_owner_candidates.begin(), global_owner_candidates.end(), [](const auto& left,
                                                                                       const auto& right) {
            return left.entity_id == right.entity_id;
        }),
        global_owner_candidates.end());
    const auto find_global_owner = [&](const core::Address& target)
        -> std::optional<std::pair<std::string, std::uint64_t>> {
        const auto after = std::upper_bound(
            global_owner_candidates.begin(), global_owner_candidates.end(),
            std::pair{target.space.name(), target.offset}, [](const auto& key, const GlobalOwnerCandidate& candidate) {
                return key.first < candidate.symbol->space ||
                       (key.first == candidate.symbol->space && key.second < candidate.symbol->address);
            });
        if (after == global_owner_candidates.begin())
            return std::nullopt;
        const auto nearest = std::prev(after);
        const auto nearest_space = nearest->symbol->space;
        const auto nearest_address = nearest->symbol->address;
        if (nearest_space != target.space.name())
            return std::nullopt;
        // An exact symbol start establishes ownership by identity; aliases at the same address do not make
        // that exact identity ambiguous. The ambiguity matters only when assigning an interior offset.
        if (target.offset == nearest_address)
            return std::pair{nearest->entity_id, std::uint64_t{0U}};
        // Numerically preceding is not storage ownership: a switch table cannot own addresses in later code.
        const auto addend = target.offset - nearest_address;
        if (addend >= nearest->symbol->size)
            return std::nullopt;
        if (nearest != global_owner_candidates.begin()) {
            const auto previous = std::prev(nearest);
            // Same-address aliases have no canonical linker identity in the available source metadata.
            if (previous->symbol->space == nearest_space && previous->symbol->address == nearest_address)
                return std::nullopt;
        }
        return std::pair{nearest->entity_id, addend};
    };

    // Collect read-only ranges in section-sized batches. References to unmaterialized `.rdata` symbols are copied
    // into this object and receive private labels; no symbol from the preceding C++ global is borrowed for them.
    std::map<core::AddressSpaceId, std::vector<core::Address>> target_addresses_by_space;
    std::vector<core::Address> memory_region_candidate_addresses = reference_target_addresses;
    std::ranges::sort(memory_region_candidate_addresses);
    memory_region_candidate_addresses.erase(
        std::unique(memory_region_candidate_addresses.begin(), memory_region_candidate_addresses.end()),
        memory_region_candidate_addresses.end());
    for (const auto& address : memory_region_candidate_addresses)
        target_addresses_by_space[address.space].push_back(address);
    std::map<core::Address, core::MemoryRegion> target_memory_regions;
    for (const auto& [space, addresses] : target_addresses_by_space) {
        if (addresses.empty())
            continue;
        const core::AddressRange requested_range{addresses.front(), addresses.back()};
        const auto regions = query->memory_regions_in_range(requested_range, 512U);
        if (!regions)
            throw RpcError{-32001, "Unable to resolve MASM reference memory regions: " + regions.error().message};
        for (const auto& address : addresses) {
            const auto selected = std::ranges::find_if(*regions, [&](const core::MemoryRegion& region) {
                return region.range.contains(address);
            });
            if (selected != regions->end())
                target_memory_regions.emplace(address, *selected);
        }
        static_cast<void>(space);
    }

    std::set<core::Address> exact_unmaterialized_read_only_symbols;
    for (const auto& [id, global] : referenced_globals_by_id) {
        const auto kind = referenced_symbol_kinds_by_id.find(id);
        if (kind == referenced_symbol_kinds_by_id.end() || global_declarations.contains(id) ||
            (kind->second != core::SymbolKind::data && kind->second != core::SymbolKind::label))
            continue;
        exact_unmaterialized_read_only_symbols.emplace(core::Address{core::AddressSpaceId{global.space},
                                                                       global.address});
    }

    std::map<core::Address, std::size_t> read_only_copy_sizes;
    for (const auto& [source_address, references] : references_by_address) {
        const auto locations = instruction_locations.find(source_address);
        if (locations == instruction_locations.end())
            continue;
        for (const auto& reference : references) {
            if (!reference.target || is_function_reference(reference.kind) ||
                owned_global_ids_by_address.contains(*reference.target) ||
                function_ids_by_reference_address.contains(*reference.target))
                continue;
            if (reference.target_entity && global_declarations.contains(reference.target_entity->value()))
                continue;
            const auto region = target_memory_regions.find(*reference.target);
            if (region == target_memory_regions.end() || !is_read_only_data_section(region->second.name) ||
                !region->second.permissions.readable || region->second.permissions.writable ||
                region->second.permissions.executable || !region->second.initialized ||
                reference.location_name.find("switchdata") != std::string::npos)
                continue;
            const auto exact_symbol_ids = reference_symbol_ids_by_address.find(*reference.target);
            // PE import slots can reside in a read-only region and also have data/label symbols there. Their exact
            // import identity must win over the private byte-copy fallback used for ordinary unmaterialized rdata.
            if (has_import_symbol_at(*reference.target))
                continue;
            const bool is_switch_table = exact_symbol_ids != reference_symbol_ids_by_address.end() &&
                std::ranges::any_of(exact_symbol_ids->second, [&](const std::string& id) {
                    const auto global = referenced_globals_by_id.find(id);
                    return global != referenced_globals_by_id.end() &&
                           global->second.name.find("switchdata") != std::string::npos;
                });
            if (is_switch_table)
                continue;
            const bool has_exact_unmaterialized_read_only_symbol =
                exact_unmaterialized_read_only_symbols.contains(*reference.target);
            if (!has_exact_unmaterialized_read_only_symbol && find_global_owner(*reference.target))
                continue;

            std::size_t copy_size{};
            for (const auto& [function_index, instruction_index] : locations->second) {
                const auto& instruction = input.functions[function_index].instructions[instruction_index];
                copy_size = std::max(copy_size, memory_operand_access_size(instruction.assembly));
            }
            for (const auto& [id, global] : referenced_globals_by_id) {
                static_cast<void>(id);
                if (global.space == reference.target->space.name() && global.address == reference.target->offset)
                    copy_size = std::max(copy_size, static_cast<std::size_t>(global.size));
            }
            if (copy_size == 0U)
                copy_size = 1U;
            copy_size = std::min(copy_size, maximum_masm_read_only_data_range_bytes);
            const auto bytes_after_target = region->second.range.end.offset - reference.target->offset;
            const auto remaining_region_bytes = bytes_after_target == std::numeric_limits<std::uint64_t>::max()
                                                    ? bytes_after_target
                                                    : bytes_after_target + 1U;
            copy_size = std::min(copy_size, static_cast<std::size_t>(std::min<std::uint64_t>(
                                                  remaining_region_bytes, maximum_masm_read_only_data_range_bytes)));
            auto& selected_size = read_only_copy_sizes[*reference.target];
            selected_size = std::max(selected_size, copy_size);
        }
    }

    std::map<core::Address, std::string> local_read_only_labels;
    std::size_t copied_read_only_bytes{};
    for (const auto& [address, requested_size] : read_only_copy_sizes) {
        if (requested_size == 0U || requested_size > maximum_masm_read_only_data_bytes_per_file -
                                                        std::min(maximum_masm_read_only_data_bytes_per_file,
                                                                 copied_read_only_bytes))
            continue;
        const auto bytes = context_.project_state.facade->read_project_memory(address, requested_size);
        if (!bytes || bytes->size() != requested_size)
            continue;
        auto label = local_read_only_data_label(address);
        const auto alignment = static_cast<std::uint32_t>(std::bit_floor(std::min<std::size_t>(16U, requested_size)));
        input.read_only_data.push_back({address, label, bytes->values(), alignment});
        local_read_only_labels.emplace(address, std::move(label));
        copied_read_only_bytes += requested_size;
    }

    std::size_t mapped_section_reference_count{};
    for (const auto& [address, references] : references_by_address) {
        const auto instruction = instruction_locations.find(address);
        for (const auto& reference : references) {
            // A stack-frame reference is already fully represented by the decoded register-plus-offset operand.
            // It is not an addressable program global and must never acquire a MASM data definition.
            if (reference.location_kind == core::ReferenceLocationKind::stack ||
                reference.location_kind == core::ReferenceLocationKind::register_location)
                continue;
            const auto target_address = reference.target.value_or(address);
            const bool local_branch = is_function_reference(reference.kind) && reference.target &&
                instruction != instruction_locations.end() &&
                std::ranges::all_of(instruction->second, [&](const auto& location) {
                    const auto [function_index, instruction_index] = location;
                    return input.functions[function_index].instructions[instruction_index].branch_target ==
                           reference.target;
                });
            const auto local_read_only = !local_branch && reference.target &&
                    !is_function_reference(reference.kind)
                ? local_read_only_labels.find(*reference.target)
                : local_read_only_labels.end();
            const bool local_read_only_reference = local_read_only != local_read_only_labels.end();
            auto target_id = reference.target_entity ? reference.target_entity->value() : std::string{};
            if (reference.target && !local_branch && !is_function_reference(reference.kind)) {
                if (const auto owner = owned_global_ids_by_address.find(*reference.target);
                    owner != owned_global_ids_by_address.end())
                    target_id = owner->second;
            }
            if (target_id.empty() && reference.target) {
                const auto symbols = reference_symbol_ids_by_address.find(*reference.target);
                if (symbols != reference_symbol_ids_by_address.end() && !symbols->second.empty())
                    target_id = symbols->second.front();
            }
            bool exact_function_owner{};
            if (!local_branch && reference.target) {
                // Listing also uses data references for address-taken functions. An exact internal function
                // entry supplies its own relocation, regardless of how the caller uses the resulting address.
                if (const auto function = function_ids_by_reference_address.find(*reference.target);
                    function != function_ids_by_reference_address.end() && link_names_by_entity.contains(function->second)) {
                    target_id = function->second;
                    exact_function_owner = true;
                }
                if (const auto imported_symbol = unique_import_symbol_at(*reference.target)) {
                    target_id = imported_symbol->id.value();
                    exact_function_owner = false;
                }
            }
            std::uint64_t reference_addend{};
            if (!local_branch && !local_read_only_reference && !exact_function_owner && reference.target &&
                !is_function_reference(reference.kind) && !has_import_symbol_at(*reference.target)) {
                if (const auto owner = find_global_owner(*reference.target)) {
                    target_id = owner->first;
                    reference_addend = owner->second;
                }
            }
            const auto target_link = link_names_by_entity.find(target_id);
            // A real mapped PE section can own indexed memory operands that fall outside all declared objects.
            // The renderer additionally requires a standalone bracketed address before using this fallback.
            const auto region = target_memory_regions.find(target_address);
            const bool use_section_offset = !local_branch && !local_read_only_reference && reference.target &&
                !reference.external && reference.location_kind == core::ReferenceLocationKind::memory &&
                !is_function_reference(reference.kind) && !has_import_symbol_at(target_address) &&
                target_link == link_names_by_entity.end() && region != target_memory_regions.end() &&
                region->second.file_backed && region->second.initialized && region->second.permissions.readable &&
                !region->second.permissions.executable && !region->second.name.empty() &&
                region->second.range.end.offset - region->second.range.start.offset < data_sections::maximum_section_bytes;
            std::string effective_link_name;
            if (target_link != link_names_by_entity.end()) {
                effective_link_name = target_link->second;
            } else if (use_section_offset) {
                effective_link_name = data_sections::section_address_anchor(region->second.range.start);
                reference_addend = target_address.offset - region->second.range.start.offset;
                ++mapped_section_reference_count;
            } else if (!local_branch && reference.target && is_function_reference(reference.kind)) {
                const auto [stub, inserted] = unresolved_function_stubs.try_emplace(*reference.target);
                if (inserted) {
                    stub->second.entity_id = "masm.local.function." + reference.target->space.name() + ":" +
                                             std::format("{:x}", reference.target->offset);
                    stub->second.display_name = reference.location_name;
                    stub->second.msvc_link_name = local_masm_function_name(*reference.target,
                                                                            reference.location_name);
                    stub->second.public_definition = false;
                    stub->second.instructions.push_back(
                        {*reference.target, {0xC3U}, "RET", std::nullopt, {}});
                }
                effective_link_name = stub->second.msvc_link_name;
            }
            masm::ResolvedReference converted;
            converted.target = target_address;
            if (local_branch)
                converted.kind = masm::ReferenceKind::local_label;
            else if (local_read_only_reference)
                converted.kind = masm::ReferenceKind::local_data;
            else if (use_section_offset)
                converted.kind = masm::ReferenceKind::section_offset;
            else if (exact_function_owner || is_function_reference(reference.kind))
                converted.kind = masm::ReferenceKind::function;
            else if (effective_link_name.starts_with("__imp_"))
                converted.kind = masm::ReferenceKind::import_pointer;
            else
                converted.kind = masm::ReferenceKind::global;
            if (const auto readable = readable_reference_names_by_id.find(target_id);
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
            if (instruction != instruction_locations.end())
                for (const auto& [function_index, instruction_index] : instruction->second)
                    input.functions[function_index].instructions[instruction_index].references.push_back(converted);
        }
    }

    std::set<core::Address> emitted_jump_table_addresses;
    for (const auto& function : input.functions) {
        std::set<core::Address> local_instruction_addresses;
        for (const auto& instruction : function.instructions)
            local_instruction_addresses.emplace(instruction.address);
        for (const auto& instruction : function.instructions) {
            if (!instruction.assembly.starts_with("JMP "))
                continue;
            std::vector<core::Address> referenced_local_targets;
            for (const auto& reference : instruction.references)
                if (local_instruction_addresses.contains(reference.target))
                    referenced_local_targets.push_back(reference.target);
            if (referenced_local_targets.empty() || referenced_local_targets.size() > 256U)
                continue;
            const std::set<core::Address> allowed_targets{referenced_local_targets.begin(),
                                                          referenced_local_targets.end()};

            for (const auto& candidate_instruction : function.instructions) {
                for (const auto& table_reference : candidate_instruction.references) {
                    if (table_reference.display_name.find("switchdata") == std::string::npos ||
                        table_reference.target.offset < context_.query_state.preferred_image_base ||
                        emitted_jump_table_addresses.contains(table_reference.target))
                        continue;
                    const auto byte_count = referenced_local_targets.size() * 4U;
                    const auto bytes = context_.project_state.facade->read_project_memory(
                        table_reference.target, byte_count);
                    if (!bytes || bytes->size() != byte_count)
                        continue;
                    const auto raw = bytes->values();
                    masm::JumpTable table;
                    table.source_address = table_reference.target;
                    bool valid_table = true;
                    for (std::size_t slot{}; slot < referenced_local_targets.size(); ++slot) {
                        const auto offset = slot * 4U;
                        const auto rva = static_cast<std::uint32_t>(raw[offset]) |
                                         (static_cast<std::uint32_t>(raw[offset + 1U]) << 8U) |
                                         (static_cast<std::uint32_t>(raw[offset + 2U]) << 16U) |
                                         (static_cast<std::uint32_t>(raw[offset + 3U]) << 24U);
                        if (rva > std::numeric_limits<std::uint64_t>::max() -
                                      context_.query_state.preferred_image_base) {
                            valid_table = false;
                            break;
                        }
                        const core::Address target{table.source_address.space,
                                                   context_.query_state.preferred_image_base + rva};
                        if (!allowed_targets.contains(target)) {
                            valid_table = false;
                            break;
                        }
                        table.targets.push_back(target);
                    }
                    if (valid_table && table.targets.size() == referenced_local_targets.size()) {
                        input.jump_tables.push_back(std::move(table));
                        emitted_jump_table_addresses.emplace(table_reference.target);
                    }
                }
            }
        }
    }

    for (auto& [address, stub] : unresolved_function_stubs) {
        static_cast<void>(address);
        input.functions.push_back(std::move(stub));
    }
    const auto output = masm::MaterializationService{}.materialize(input);
    if (!output)
        throw RpcError{-32001, "Unable to render MASM companion: " + output.error().message};
    std::error_code write_error;
    source::GeneratedSourceRepository::write_generated(absolute_companion_path, output->content, write_error);
    if (write_error)
        throw RpcError{-32001, "Unable to publish the MASM companion: " + write_error.message()};
    masm_span.attribute("recode.source.masm.function_count", static_cast<std::int64_t>(functions.size()));
    masm_span.attribute("recode.source.masm.reference_count", static_cast<std::int64_t>(captured_references));
    masm_span.attribute("recode.source.masm.function_declaration_count",
                        static_cast<std::int64_t>(referenced_function_declarations.size()));
    masm_span.attribute("recode.source.masm.mapped_section_reference_candidates",
                        static_cast<std::int64_t>(mapped_section_reference_count));
    masm_span.result("published");
}

} // namespace recode::runtime::rpc::service
