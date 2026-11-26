// Captures bounded, revision-pinned Listing and generated-source facts for MASM companion publication.
module recode.runtime.rpc.service.backend_source_rpc;

import std;
import recode.observability.telemetry;

namespace recode::runtime::rpc::service {
namespace {

namespace masm = recode::source_materialization::masm;
namespace data_sections = recode::source_materialization::masm::data_sections;
namespace telemetry = recode::observability::telemetry;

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

/// Names a private copy independently of the original region name.
/// @param address Exact original range start in the projected image.
/// @return A MASM identifier in the companion's private data namespace.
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

/// Reads a little-endian DWORD without depending on the host's alignment or byte order.
/// @param bytes At least four bytes starting at the encoded field.
/// @return The unsigned DWORD represented by the first four bytes.
[[nodiscard]] std::uint32_t masm_dword(std::span<const std::uint8_t> bytes) noexcept {
    return static_cast<std::uint32_t>(bytes[0]) | (static_cast<std::uint32_t>(bytes[1]) << 8U) |
           (static_cast<std::uint32_t>(bytes[2]) << 16U) | (static_cast<std::uint32_t>(bytes[3]) << 24U);
}

/// Extracts an RVA only from the x64 load/add/indirect-jump idiom with matching registers.
/// @param load DWORD load from an image-relative indexed address.
/// @param add Immediately following addition of the base to the zero-extended value.
/// @param jump Immediately following register jump with projected computed destinations.
/// @param image_base Preferred image base used to verify the Listing displacement.
/// @return The candidate table base and the register that supplies the preferred image base.
[[nodiscard]] std::optional<std::pair<core::Address, std::string>> masm_switch_base(
    const masm::Instruction& load, const masm::Instruction& add, const masm::Instruction& jump,
    std::uint64_t image_base) {
    if (image_base == 0U || load.bytes.size() < 6U)
        return std::nullopt;
    const auto canonical = [](std::string_view text) {
        std::string value;
        for (const unsigned char c : text.substr(0U, text.find_first_of(";#")))
            if (!std::isspace(c))
                value.push_back(static_cast<char>(std::toupper(c)));
        return value;
    };
    const auto transfer = canonical(jump.assembly);
    if (!transfer.starts_with("JMPR"))
        return std::nullopt;
    const auto result = transfer.substr(3U);
    const auto sum = canonical(add.assembly);
    const auto prefix = "ADD" + result + ',';
    if (!sum.starts_with(prefix) || sum.size() == prefix.size())
        return std::nullopt;
    const auto base_register = sum.substr(prefix.size());
    const auto assembly = canonical(load.assembly);
    const auto destination = result.size() == 3U && std::isalpha(static_cast<unsigned char>(result[1]))
        ? "E" + result.substr(1U) : result + 'D';
    if (!assembly.starts_with("MOV" + destination + ",DWORDPTR[") || !assembly.contains('*'))
        return std::nullopt;
    const auto memory = std::string_view{assembly}.substr(assembly.find('[') + 1U);
    // Require the unscaled base term, not a substring of the destination or scaled index register.
    if (!memory.starts_with(base_register + '+') && !memory.contains('+' + base_register + '+') &&
        !memory.ends_with('+' + base_register + ']'))
        return std::nullopt;
    const auto rva = masm_dword(std::span<const std::uint8_t>{load.bytes}.last(4U));
    if (rva > std::numeric_limits<std::uint64_t>::max() - image_base)
        return std::nullopt;
    const core::Address address{load.address.space, image_base + rva};
    const auto operand = masm::memory_operand(load.assembly, address.offset, image_base);
    if (!operand || !operand->image_relative || operand->width != 4U)
        return std::nullopt;
    return std::pair{address, base_register};
}

/// Describes the union of compatible reads that start at one original image address.
struct MasmMemoryRead final {
    std::size_t width{}; ///< Largest proven operand width among fixed reads at this base.
    bool indexed{}; ///< At least one read has a runtime index and needs an object extent.
    bool address_only{}; ///< A LEA or untyped address-taking operand needs an addressable object, not a scalar.
};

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
    masm_span.attribute("recode.source.masm.path", source_file.relative_path);
    std::optional<telemetry::Span> capture_span{std::in_place, "source.file.masm.capture",
                                                telemetry::current_operation_id(),
                                                telemetry::SpanKind::internal, "source"};
    capture_span->attribute("recode.source.masm.path", source_file.relative_path);
    // Both sides of an assembly reference must go through the same recovery. Using the raw archive signature
    // for the caller and the emitted declaration for the callee drops reconstructed ABI parameters such as this.
    std::vector<MasmFunctionSignature> signatures;
    signatures.reserve(functions.size());
    std::optional<telemetry::Span> signature_span{std::in_place, "source.file.masm.signature_recovery",
                                                  telemetry::current_operation_id(),
                                                  telemetry::SpanKind::internal, "source"};
    signature_span->attribute("recode.source.masm.path", source_file.relative_path);
    std::size_t recovered_signature_declaration_count{};
    for (const auto& function : functions) {
        const auto declaration = masm_function_declaration(source_file.content, function.key.entity.value());
        if (!declaration.empty())
            ++recovered_signature_declaration_count;
        auto signature = recover_masm_function_signature(function, declaration, query);
        if (!signature)
            throw RpcError{-32001, "Unable to recover a compilable ABI signature for MASM function " +
                                       function.key.entity.value()};
        signatures.push_back(std::move(*signature));
    }
    signature_span->attribute("recode.source.masm.function_count", static_cast<std::int64_t>(functions.size()));
    signature_span->attribute("recode.source.masm.source_declaration_count",
                              static_cast<std::int64_t>(recovered_signature_declaration_count));
    signature_span->attribute("recode.source.masm.recovered_signature_count",
                              static_cast<std::int64_t>(signatures.size()));
    signature_span->result("signatures_recovered");
    signature_span.reset();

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
    std::optional<telemetry::Span> instruction_capture_span{std::in_place,
        "source.file.masm.instruction_capture", telemetry::current_operation_id(),
        telemetry::SpanKind::internal, "source"};
    instruction_capture_span->attribute("recode.source.masm.path", source_file.relative_path);
    std::size_t body_range_count{};
    std::size_t listing_page_count{};
    for (std::size_t function_index{}; function_index < functions.size(); ++function_index) {
        const auto& function = functions[function_index];
        masm::Function masm_function;
        masm_function.entity_id = function.key.entity.value();
        masm_function.display_name = function_name(function);

        for (const auto& body_range : function.body.ranges()) {
            ++body_range_count;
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
                ++listing_page_count;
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
    instruction_capture_span->attribute("recode.source.masm.function_count", static_cast<std::int64_t>(functions.size()));
    instruction_capture_span->attribute("recode.source.masm.body_range_count", static_cast<std::int64_t>(body_range_count));
    instruction_capture_span->attribute("recode.source.masm.listing_page_count", static_cast<std::int64_t>(listing_page_count));
    instruction_capture_span->attribute("recode.source.masm.instruction_count", static_cast<std::int64_t>(instruction_count));
    instruction_capture_span->attribute("recode.source.masm.instruction_bytes", static_cast<std::int64_t>(instruction_bytes));
    instruction_capture_span->result("instructions_captured");
    instruction_capture_span.reset();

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
    std::optional<telemetry::Span> linker_identity_span{std::in_place, "source.file.masm.linker_identity",
        telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
    linker_identity_span->attribute("recode.source.masm.path", source_file.relative_path);
    linker_identity_span->attribute("recode.source.masm.initial_type_count",
                                    static_cast<std::int64_t>(type_ids.size()));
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
    linker_identity_span->attribute("recode.source.masm.type_closure_count", static_cast<std::int64_t>(types.size()));
    linker_identity_span->attribute("recode.source.masm.function_link_name_count",
                                    static_cast<std::int64_t>(input.functions.size()));
    linker_identity_span->result("function_identities_built");
    linker_identity_span.reset();

    std::ranges::sort(reference_addresses);
    reference_addresses.erase(std::unique(reference_addresses.begin(), reference_addresses.end()),
                              reference_addresses.end());
    if (reference_addresses.size() > maximum_masm_instructions_per_file)
        throw RpcError{-32001, "MASM reference capture exceeds its per-file source-address bound."};
    std::vector<std::string> reference_target_ids;
    std::size_t captured_references{};
    std::optional<telemetry::Span> reference_capture_span{std::in_place, "source.file.masm.reference_capture",
        telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
    reference_capture_span->attribute("recode.source.masm.path", source_file.relative_path);
    std::size_t reference_page_count{};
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
            ++reference_page_count;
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
    reference_capture_span->attribute("recode.source.masm.instruction_address_count",
                                      static_cast<std::int64_t>(reference_addresses.size()));
    reference_capture_span->attribute("recode.source.masm.reference_page_count",
                                      static_cast<std::int64_t>(reference_page_count));
    reference_capture_span->attribute("recode.source.masm.reference_count",
                                      static_cast<std::int64_t>(captured_references));
    reference_capture_span->attribute("recode.source.masm.target_entity_count",
                                      static_cast<std::int64_t>(reference_target_ids.size()));
    reference_capture_span->result("references_captured");
    reference_capture_span.reset();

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
    // Recognize dispatch without depending on a Ghidra-generated name or a transient linear register state.
    // A candidate must prove its load/add/JMP register chain and cover the projected computed destinations.
    struct SwitchCandidate final {
        std::size_t function_index{}; ///< Owner of the projected dispatch instruction.
        core::Address load; ///< Instruction whose displacement must be rewritten.
        core::Address table; ///< Original DWORD table base.
        std::set<core::Address> allowed; ///< Projected destinations, empty when imported dispatch edges are absent.
    };
    std::vector<SwitchCandidate> switch_candidates;
    std::set<core::Address> switch_starts;
    std::map<core::Address, std::vector<core::Address>> switch_slots;
    std::map<core::Address, std::vector<core::Address>> switch_table_loads;
    std::optional<telemetry::Span> switch_table_span{std::in_place,
        "source.file.masm.switch_table_resolution", telemetry::current_operation_id(),
        telemetry::SpanKind::internal, "source"};
    switch_table_span->attribute("recode.source.masm.path", source_file.relative_path);
    for (std::size_t function_index{}; function_index < input.functions.size(); ++function_index) {
        const auto& function = input.functions[function_index];
        const auto next_instruction = [&](const masm::Instruction& current) -> const masm::Instruction* {
            if (current.address.offset > std::numeric_limits<std::uint64_t>::max() - current.bytes.size())
                return nullptr;
            const auto location = instruction_locations.find(
                core::Address{current.address.space, current.address.offset + current.bytes.size()});
            if (location == instruction_locations.end())
                return nullptr;
            const auto owner = std::ranges::find(location->second, function_index, &std::pair<std::size_t, std::size_t>::first);
            return owner == location->second.end() ? nullptr : std::addressof(function.instructions[owner->second]);
        };
        std::set<std::string, std::less<>> image_base_registers;
        for (const auto& load : function.instructions) {
            if (input.preferred_image_base != 0U && load.assembly.starts_with("LEA ")) {
                if (const auto anchor = masm::memory_operand(load.assembly, input.preferred_image_base, 0U);
                    anchor && !anchor->indexed) {
                    const auto first = load.assembly.find_first_not_of(" \t", 4U);
                    const auto last = load.assembly.find_first_of(" \t,", first);
                    if (first < last)
                        image_base_registers.emplace(load.assembly.substr(first, last - first));
                }
            }
            if (!load.assembly.starts_with("MOV ") || !load.assembly.contains('['))
                continue;
            const auto* add = next_instruction(load);
            const auto* jump = add ? next_instruction(*add) : nullptr;
            if (!jump)
                continue;
            const auto base = masm_switch_base(load, *add, *jump, input.preferred_image_base);
            if (!base || !image_base_registers.contains(base->second))
                continue;
            SwitchCandidate candidate{function_index, load.address, base->first, {}};
            if (const auto dispatch = references_by_address.find(jump->address); dispatch != references_by_address.end())
                for (const auto& edge : dispatch->second)
                    if (edge.target && (edge.kind == core::ReferenceKind::computed_jump ||
                                        edge.kind == core::ReferenceKind::conditional_computed_jump))
                        candidate.allowed.emplace(*edge.target);
            const auto load_references = references_by_address.find(load.address);
            const bool projected_table = load_references != references_by_address.end() &&
                std::ranges::any_of(load_references->second, [&](const auto& edge) {
                    return edge.target == candidate.table && !is_function_reference(edge.kind);
                });
            if (!candidate.allowed.empty() || projected_table) {
                switch_starts.emplace(candidate.table);
                switch_candidates.push_back(std::move(candidate));
            }
        }
    }
    switch_table_span->attribute("recode.source.masm.candidate_count",
                                 static_cast<std::int64_t>(switch_candidates.size()));
    switch_table_span->attribute("recode.source.masm.table_base_count", static_cast<std::int64_t>(switch_starts.size()));

    /// Resolves a bounded batch of capture bases and embedded-reference targets to their mapped regions.
    std::vector<core::MemoryRegion> section_region_catalog;
    const auto capture_regions = [&](std::span<const core::Address> addresses) {
        std::map<core::AddressSpaceId, std::vector<core::Address>> by_space;
        for (const auto& address : addresses)
            by_space[address.space].push_back(address);
        std::map<core::Address, core::MemoryRegion> mapped;
        for (const auto& [space, selected_addresses] : by_space) {
            const auto [first, last] = std::ranges::minmax_element(selected_addresses);
            const auto regions = query->memory_regions_in_range(core::AddressRange{*first, *last}, 512U);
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
    auto region_addresses = reference_target_addresses;
    region_addresses.insert(region_addresses.end(), switch_starts.begin(), switch_starts.end());
    auto target_memory_regions = capture_regions(region_addresses);
    std::size_t supplemental_switch_instruction_count{};
    std::size_t switch_table_read_count{};
    std::size_t switch_table_resolved_count{};
    std::size_t switch_table_slot_count{};
    for (const auto& candidate : switch_candidates) {
        const auto region = target_memory_regions.find(candidate.table);
        if (region == target_memory_regions.end() || !region->second.initialized || !region->second.permissions.readable)
            continue;
        auto extent = std::min<std::uint64_t>(256U * 4U - 1U,
                                              region->second.range.end.offset - candidate.table.offset) + 1U;
        if (const auto next = switch_starts.upper_bound(candidate.table);
            next != switch_starts.end() && next->space == candidate.table.space)
            extent = std::min(extent, next->offset - candidate.table.offset);
        using AddressKind = core::contracts::ProjectModelAddressPageKind;
        if (extent > 1U) {
            const core::Address next{candidate.table.space, candidate.table.offset + 1U};
            const auto symbols = query->project_model_address_cursor_page({AddressKind::symbols, next, {}, 1U});
            if (symbols)
                for (const auto& symbol : std::get<std::vector<core::Symbol>>(symbols->rows))
                    if (symbol.address && symbol.address->space == candidate.table.space)
                        extent = std::min(extent, symbol.address->offset - candidate.table.offset);
        }
        const auto bytes = context_.project_state.facade->read_project_memory(candidate.table, extent);
        if (!bytes || bytes->size() != extent)
            continue;
        ++switch_table_read_count;
        const auto raw = bytes->values();
        std::set<core::Address> seen;
        std::vector<core::Address> slots;
        for (std::size_t offset{}; offset + 4U <= raw.size(); offset += 4U) {
            const auto rva = masm_dword(std::span<const std::uint8_t>{raw}.subspan(offset));
            if (rva == 0U || rva > std::numeric_limits<std::uint64_t>::max() - input.preferred_image_base)
                break;
            const core::Address target{candidate.table.space, input.preferred_image_base + rva};
            if (!candidate.allowed.empty() && !candidate.allowed.contains(target))
                break;
            // Without computed edges, the XREF and dispatch idiom establish the element format, but the
            // entries still need exact nearby code boundaries rather than merely plausible-looking integers.
            if (candidate.allowed.empty() && (target.offset < functions[candidate.function_index].key.entry.offset ||
                (target.offset > candidate.load.offset && target.offset - candidate.load.offset > 4096U)))
                break;
            seen.emplace(target);
            slots.push_back(target);
        }
        if (slots.empty() || (!candidate.allowed.empty() && seen != candidate.allowed))
            continue;
        ++switch_table_resolved_count;
        switch_table_slot_count += slots.size();
        std::vector<core::Address> missing;
        for (const auto& target : seen) {
            const auto location = instruction_locations.find(target);
            if (location == instruction_locations.end() ||
                std::ranges::none_of(location->second, [&](const auto& item) { return item.first == candidate.function_index; }))
                missing.push_back(target);
        }
        if (!missing.empty()) {
            std::vector<core::AddressRange> exact_targets;
            for (const auto& target : missing)
                exact_targets.emplace_back(target, target);
            std::set<core::Address> labelled;
            constexpr auto batch_limit = core::contracts::maximum_project_model_symbol_address_ranges;
            for (std::size_t offset{}; offset < exact_targets.size(); offset += batch_limit) {
                const auto count = std::min(batch_limit, exact_targets.size() - offset);
                const auto labels = query->symbols_of_kind_in_address_ranges(core::SymbolKind::label,
                    std::span<const core::AddressRange>{exact_targets}.subspan(offset, count));
                if (labels)
                    for (const auto& symbol : *labels)
                        if (symbol.address)
                            labelled.emplace(*symbol.address);
            }
            if (candidate.allowed.empty() && !std::ranges::all_of(missing, [&](const auto& target) {
                    return labelled.contains(target);
                }))
                continue;

            // Imported function bodies can omit symbolized fallthrough case tails. Recover only one bounded
            // contiguous Listing tail ending in RET; never take code from a different function or invent bytes.
            const auto first = missing.front();
            const auto last = missing.back();
            if (last.offset - first.offset <= 240U && last.offset <= std::numeric_limits<std::uint64_t>::max() - 15U) {
                core::contracts::ListingQueryRange range;
                range.address_space = first.space;
                range.start_offset = first.offset;
                range.end_offset_inclusive = last.offset + 15U;
                range.limit = 256U;
                range.direction = core::contracts::ListingQueryDirection::forward;
                range.include_instructions_overlapping_start = false;
                const auto page = query->listing_range_page(range, {}, core::contracts::QueryAccessPattern::bounded_transient);
                std::vector<masm::Instruction> tail;
                std::vector<core::Address> tail_addresses;
                auto cursor_offset = first.offset;
                bool returned{};
                if (page)
                    for (const auto& row : page->records) {
                        const auto& decoded = row.instruction;
                        if (decoded.key.address.offset != cursor_offset || decoded.length == 0U || decoded.length > 15U ||
                            decoded.length != decoded.bytes.size() ||
                            (decoded.flow.kind != core::FlowKind::none && decoded.flow.kind != core::FlowKind::return_op) ||
                            decoded.assembly.empty())
                            break;
                        std::string assembly = decoded.assembly;
                        if (!decoded.mnemonic.empty() && !assembly.starts_with(decoded.mnemonic))
                            assembly = decoded.mnemonic + ' ' + assembly;
                        tail_addresses.push_back(decoded.key.address);
                        tail.push_back({decoded.key.address, decoded.bytes.values(), std::move(assembly), {}, {}});
                        if (decoded.flow.kind == core::FlowKind::return_op || decoded.mnemonic == "RET") {
                            returned = true;
                            break;
                        }
                        cursor_offset += decoded.length;
                    }
                if (!returned && tail.empty() && page) {
                    // Some archives preserve named case entries but no decoded instructions there. Decode at
                    // most one bounded straight-line image slice, and require no conflict with saved Listing.
                    const auto owner_region = query->memory_region_at(first);
                    if (owner_region && *owner_region && (*owner_region)->initialized &&
                        (*owner_region)->permissions.executable && (*owner_region)->range.contains(last)) {
                        const auto end = std::min(range.end_offset_inclusive, (*owner_region)->range.end.offset);
                        const auto code = context_.project_state.facade->read_project_memory(first, end - first.offset + 1U);
                        if (code) {
                            const core::ProcessorContext processor_context{{
                                {"addrsize", 2U}, {"opsize", 1U}, {"rexprefix", 0U}, {"longMode", 1U}}};
                            const auto data = std::span<const std::uint8_t>{code->values()};
                            for (std::size_t offset{}; offset < data.size();) {
                                const core::Address address{first.space, first.offset + offset};
                                const auto probe = data.subspan(offset, std::min<std::size_t>(15U, data.size() - offset));
                                const auto decoded = context_.project_state.facade->decode_instruction(
                                    core::contracts::DecodeRequest{address, core::Bytes{probe},
                                                                   processor_context});
                                if (!decoded || decoded->length == 0U || decoded->length > probe.size() ||
                                    (decoded->flow.kind != core::FlowKind::none &&
                                     decoded->flow.kind != core::FlowKind::return_op) || decoded->assembly.empty() ||
                                    std::ranges::any_of(decoded->operands, [](const auto& operand) {
                                        return operand.kind == core::OperandKind::address;
                                    }))
                                    break;
                                // Native probe may be wider than the decoded instruction. Retain only its exact bytes.
                                auto assembly = decoded->assembly;
                                if (!decoded->mnemonic.empty() && !assembly.starts_with(decoded->mnemonic))
                                    assembly = decoded->mnemonic + ' ' + assembly;
                                tail_addresses.push_back(address);
                                tail.push_back({address, {probe.begin(), probe.begin() + decoded->length},
                                                std::move(assembly), {}, {}});
                                offset += decoded->length;
                                if (decoded->flow.kind == core::FlowKind::return_op || decoded->mnemonic == "RET") {
                                    returned = page->records.empty() ||
                                        page->records.front().instruction.key.address.offset >= first.offset + offset;
                                    break;
                                }
                            }
                        }
                    }
                }
                if (returned && std::ranges::includes(tail_addresses, missing) &&
                    tail.size() <= maximum_masm_instructions_per_file - instruction_count) {
                    const auto owners = query->function_candidates_containing_batch(tail_addresses);
                    const auto code_refs = query->references_from_range_page_checked(
                        {first, tail_addresses.back()}, {}, 1U);
                    // A recovered tail has no existing byte ownership or address references to resolve.
                    if (owners && owners->empty() && code_refs && code_refs->references.empty()) {
                        auto& body = input.functions[candidate.function_index].instructions;
                        for (auto& decoded : tail) {
                            instruction_locations[decoded.address].emplace_back(candidate.function_index, body.size());
                            body.push_back(std::move(decoded));
                            ++instruction_count;
                            ++supplemental_switch_instruction_count;
                        }
                    }
                }
            }
        }
        const auto [table, inserted] = switch_slots.try_emplace(candidate.table, std::move(slots));
        if (!inserted && table->second != slots)
            continue;
        auto& table_loads = switch_table_loads[candidate.table];
        if (!std::ranges::contains(table_loads, candidate.load))
            table_loads.push_back(candidate.load);
        auto& references = references_by_address[candidate.load];
        if (std::ranges::none_of(references, [&](const auto& reference) {
                return reference.target == candidate.table && !is_function_reference(reference.kind);
            })) {
            core::Reference reference;
            reference.source = candidate.load;
            reference.target = candidate.table;
            reference.kind = core::ReferenceKind::read_indirect;
            references.push_back(std::move(reference));
        }
    }
    switch_table_span->attribute("recode.source.masm.table_read_count",
                                 static_cast<std::int64_t>(switch_table_read_count));
    switch_table_span->attribute("recode.source.masm.resolved_table_count",
                                 static_cast<std::int64_t>(switch_table_resolved_count));
    switch_table_span->attribute("recode.source.masm.slot_count", static_cast<std::int64_t>(switch_table_slot_count));
    switch_table_span->attribute("recode.source.masm.supplemental_instruction_count",
                                 static_cast<std::int64_t>(supplemental_switch_instruction_count));
    switch_table_span->result("switch_tables_resolved");
    switch_table_span.reset();

    std::optional<telemetry::Span> read_only_capture_span{std::in_place, "source.file.masm.read_only_capture",
        telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
    read_only_capture_span->attribute("recode.source.masm.path", source_file.relative_path);
    std::map<core::Address, MasmMemoryRead> memory_reads;
    std::set<std::pair<core::Address, core::Address>> copy_read_edges;
    // A verified dispatch table is data even when the PE section carrying it is marked executable. The ordinary
    // reference scanner intentionally skips executable bytes, so add these evidence-backed reads explicitly.
    for (const auto& [table, loads] : switch_table_loads) {
        auto& read = memory_reads[table];
        read.width = std::max<std::size_t>(read.width, sizeof(std::uint32_t));
        read.indexed = true;
        for (const auto& load : loads)
            copy_read_edges.emplace(load, table);
    }
    for (const auto& [source_address, references] : references_by_address) {
        const auto locations = instruction_locations.find(source_address);
        if (locations == instruction_locations.end())
            continue;
        for (const auto& reference : references) {
            if (!reference.target || reference.external || is_function_reference(reference.kind) ||
                reference.kind == core::ReferenceKind::scalar || reference.kind == core::ReferenceKind::fallthrough ||
                reference.location_kind == core::ReferenceLocationKind::stack ||
                reference.location_kind == core::ReferenceLocationKind::register_location)
                continue;
            const auto kind = core::effective_reference_kind(reference);
            if (kind == core::ReferenceKind::write || kind == core::ReferenceKind::write_indirect ||
                kind == core::ReferenceKind::read_write || kind == core::ReferenceKind::read_write_indirect)
                continue; // Never turn writable or read-modify-write storage into a private constant.
            const auto region = target_memory_regions.find(*reference.target);
            if (region == target_memory_regions.end() || !region->second.initialized ||
                !region->second.permissions.readable || region->second.permissions.writable)
                continue;
            for (const auto& [function_index, instruction_index] : locations->second) {
                const auto& instruction = input.functions[function_index].instructions[instruction_index];
                const auto operand = masm::memory_operand(instruction.assembly, reference.target->offset,
                                                          input.preferred_image_base);
                if (!operand || (reference.operand_index && *reference.operand_index < 4U &&
                                 *reference.operand_index != operand->operand_index))
                    continue;
                const bool address_only = instruction.assembly.starts_with("LEA ");
                // Executable references used merely as addresses stay code identities, not copied instructions.
                if (address_only || region->second.permissions.executable ||
                    reference.target->offset == input.preferred_image_base || operand->width == 0U)
                    continue;
                auto& read = memory_reads[*reference.target];
                read.width = std::max(read.width, operand->width);
                read.indexed |= operand->indexed;
                read.address_only |= address_only;
                copy_read_edges.emplace(source_address, *reference.target);
            }
        }
    }
    read_only_capture_span->attribute("recode.source.masm.memory_read_candidate_count",
                                      static_cast<std::int64_t>(memory_reads.size()));

    std::vector<core::Address> embedded_region_addresses;
    std::size_t copied_bytes{};
    std::size_t embedded_reference_count{};
    std::size_t heuristic_range_count{};
    std::size_t read_only_memory_read_failure_count{};
    std::size_t read_only_range_count{};
    std::size_t copied_relocation_count{};
    std::size_t overlapping_relocation_count{};
    for (const auto& [address, read] : memory_reads) {
        const auto& region = target_memory_regions.at(address);
        auto size = read.width;
        const auto section_remaining = std::min<std::uint64_t>(maximum_masm_read_only_data_range_bytes - 1U,
                                                               region.range.end.offset - address.offset) + 1U;
        const auto table = switch_slots.find(address);
        if (table != switch_slots.end()) {
            size = std::max(size, table->second.size() * 4U);
        } else if (read.indexed || read.address_only) {
            // Prefer explicit Listing extents. Otherwise seek once to each nearest real boundary; these indexed
            // first-row lookups do not hydrate a list of unrelated symbols, functions, or data objects.
            size = std::max<std::size_t>(size, 1U);
            const auto objects = query->data_objects_covering_addresses(std::span<const core::Address>{&address, 1U});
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
                const auto symbols = query->project_model_address_cursor_page({AddressKind::symbols, next, {}, 1U});
                if (symbols)
                    for (const auto& symbol : std::get<std::vector<core::Symbol>>(symbols->rows))
                        if (symbol.address)
                            bound(*symbol.address);
                const auto entries = query->project_model_address_cursor_page({AddressKind::function_entries, next, {}, 1U});
                if (entries)
                    for (const auto& function : std::get<std::vector<core::FunctionSnapshot>>(entries->rows))
                        bound(function.key.entry);
                const auto next_objects = query->data_objects_in_range_page({next, last}, {}, 1U);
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
        if (size == 0U || size > section_remaining || size > maximum_masm_read_only_data_bytes_per_file - copied_bytes)
            continue;

        // A fixed read may overlap only part of an address field. Read a short halo to recognize the full
        // field, but never extend the bytes published for a fixed operand to include that halo.
        const auto before = std::min<std::uint64_t>(7U, address.offset - region.range.start.offset);
        const auto after = std::min<std::uint64_t>(7U, region.range.end.offset - address.offset - (size - 1U));
        const core::Address capture_start{address.space, address.offset - before};
        const auto bytes = context_.project_state.facade->read_project_memory(capture_start, before + size + after);
        if (!bytes || bytes->size() != before + size + after) {
            ++read_only_memory_read_failure_count;
            continue;
        }
        const auto raw = bytes->values();
        auto label = table != switch_slots.end() ? "_recode_jt_" + address.space.name() + '_' +
                                                    std::format("{:x}", address.offset)
                                                  : local_read_only_data_label(address);
        masm::ReadOnlyData copy{address, std::move(label),
            {raw.begin() + before, raw.begin() + before + size},
            static_cast<std::uint32_t>(std::bit_floor(std::min<std::size_t>(16U, size))), {},
            table != switch_slots.end()};
        std::map<std::size_t, masm::MemoryRelocation> fields;
        if (table != switch_slots.end())
            for (std::size_t slot{}; slot < table->second.size(); ++slot) {
                const auto& target = table->second[slot];
                const auto kind = instruction_locations.contains(target) ? masm::ReferenceKind::local_label
                                                                         : masm::ReferenceKind::external;
                fields.emplace(slot * 4U, masm::MemoryRelocation{slot * 4U, 4U,
                    masm::MemoryRelocationEncoding::image_relative, {target, kind}});
            }
        const core::Address capture_end{address.space, address.offset + size - 1U};
        std::optional<core::ReferenceRangeCursor> cursor;
        do {
            const auto page = query->references_from_range_page_checked({capture_start, capture_end}, cursor, 256U);
            if (!page)
                throw RpcError{-32001, "Unable to inspect references in a MASM memory copy: " + page.error().message};
            cursor = page->next_cursor;
            for (const auto& edge : page->references) {
                if (++embedded_reference_count > maximum_masm_references_per_file)
                    throw RpcError{-32001, "MASM copied storage exceeds its 8192-reference working-set bound."};
                if (!edge.target || edge.source_reference || edge.target->space != address.space ||
                    edge.kind == core::ReferenceKind::fallthrough || edge.kind == core::ReferenceKind::scalar ||
                    edge.location_kind == core::ReferenceLocationKind::stack ||
                    edge.location_kind == core::ReferenceLocationKind::register_location)
                    continue;
                const auto source_offset = static_cast<std::size_t>(edge.source.offset - capture_start.offset);
                const auto field_bytes = std::span<const std::uint8_t>{raw}.subspan(source_offset);
                const auto encoding = data_sections::match_reference_field_encoding(field_bytes, edge.target->offset,
                                                                                     input.preferred_image_base, 8U);
                auto width = encoding ? encoding->width : std::uint8_t{};
                auto format = encoding && encoding->encoding == data_sections::RelocationEncoding::image_relative
                    ? masm::MemoryRelocationEncoding::image_relative : masm::MemoryRelocationEncoding::pointer;
                if (!encoding && edge.location_kind == core::ReferenceLocationKind::offset_memory && edge.offset &&
                    *edge.offset > 0 && field_bytes.size() >= 4U && masm_dword(field_bytes) ==
                        static_cast<std::uint64_t>(*edge.offset)) {
                    width = 4U;
                    format = masm::MemoryRelocationEncoding::section_relative;
                }
                if (width == 0U || source_offset + width <= before)
                    continue;
                const auto start = std::max<std::size_t>(source_offset, before) - before;
                const auto end = std::min<std::size_t>(source_offset + width, before + size) - before;
                masm::ResolvedReference target{*edge.target, masm::ReferenceKind::external};
                if (source_offset >= before && end - start == width) {
                    target.link_name = edge.target_entity ? edge.target_entity->value() : std::string{};
                    embedded_region_addresses.push_back(*edge.target);
                    reference_target_addresses.push_back(*edge.target);
                    if (edge.target_entity)
                        reference_target_ids.push_back(edge.target_entity->value());
                    // A section-relative reference is accepted only if its recorded offset later agrees with
                    // the mapped destination's start. Before resolution addend temporarily holds that evidence.
                    if (format == masm::MemoryRelocationEncoding::section_relative)
                        target.addend = static_cast<std::uint64_t>(*edge.offset);
                } else {
                    // Partial fields cannot be represented as a COFF relocation of the original width.
                    target.kind = masm::ReferenceKind::local_data;
                }
                const auto [selected, inserted] = fields.try_emplace(start,
                    masm::MemoryRelocation{start, end - start, format, std::move(target)});
                if (!inserted && (selected->second.target.target != *edge.target ||
                                  selected->second.width != end - start || selected->second.encoding != format)) {
                    selected->second.width = std::max(selected->second.width, end - start);
                    selected->second.target = {*edge.target, masm::ReferenceKind::local_data};
                }
            }
        } while (cursor);
        for (auto& [offset, field] : fields) {
            if (!copy.relocations.empty()) {
                auto& previous = copy.relocations.back();
                if (offset < previous.offset + previous.width) {
                    previous.width = std::max(previous.offset + previous.width, offset + field.width) - previous.offset;
                    previous.target.kind = masm::ReferenceKind::local_data;
                    previous.target.link_name.clear();
                    ++overlapping_relocation_count;
                    continue;
                }
            }
            copy.relocations.push_back(std::move(field));
            ++copied_relocation_count;
        }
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
    // For address-backed references without an exact generated symbol, pick the closest preceding emitted C++
    // global by identity. Follow address identity even for addends beyond the declared size: references can name
    // fields or array elements, and compileability takes priority over runtime layout equivalence here.
    const auto nearest_globals = query->nearest_generated_global_symbols_at_or_before(reference_target_addresses);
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
    std::unordered_map<std::string, const core::Symbol*> referenced_symbols_by_id;
    referenced_symbols_by_id.reserve(referenced_symbols.size());
    for (const auto& symbol : referenced_symbols)
        referenced_symbols_by_id.emplace(symbol.id.value(), std::addressof(symbol));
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
    global_resolution_span->attribute("recode.source.masm.global_symbol_count",
                                      static_cast<std::int64_t>(referenced_globals_by_id.size()));
    global_resolution_span->attribute("recode.source.masm.global_declaration_count",
                                      static_cast<std::int64_t>(global_declarations.size()));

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
    std::vector<core::Address> global_owner_addresses;
    global_owner_addresses.reserve(global_owner_candidates.size());
    for (const auto& candidate : global_owner_candidates)
        global_owner_addresses.emplace_back(core::AddressSpaceId{candidate.symbol->space}, candidate.symbol->address);
    target_memory_regions.merge(capture_regions(global_owner_addresses));
    global_resolution_span->attribute("recode.source.masm.global_owner_candidate_count",
                                      static_cast<std::int64_t>(global_owner_candidates.size()));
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
    std::size_t global_owner_ambiguous_alias_count{};
    std::size_t global_owner_no_preceding_candidate_count{};
    std::size_t global_owner_cross_section_rejection_count{};
    std::size_t global_owner_split_section_match_count{};
    const auto find_global_owner = [&](const core::Address& target)
        -> std::optional<std::pair<std::string, std::uint64_t>> {
        ++global_owner_lookup_count;
        const auto after = std::upper_bound(
            global_owner_candidates.begin(), global_owner_candidates.end(),
            std::pair{target.space.name(), target.offset}, [](const auto& key, const GlobalOwnerCandidate& candidate) {
                return key.first < candidate.symbol->space ||
                       (key.first == candidate.symbol->space && key.second < candidate.symbol->address);
            });
        if (after == global_owner_candidates.begin()) {
            ++global_owner_no_preceding_candidate_count;
            return std::nullopt;
        }
        const auto nearest = std::prev(after);
        const auto nearest_space = nearest->symbol->space;
        const auto nearest_address = nearest->symbol->address;
        if (nearest_space != target.space.name()) {
            ++global_owner_no_preceding_candidate_count;
            return std::nullopt;
        }
        const core::Address owner_address{core::AddressSpaceId{nearest_space}, nearest_address};
        const auto target_region = target_memory_regions.find(target);
        const auto owner_region = target_memory_regions.find(owner_address);
        if (target_region == target_memory_regions.end() || owner_region == target_memory_regions.end() ||
            !data_sections::share_contiguous_pe_section(section_region_catalog, owner_address, target)) {
            ++global_owner_cross_section_rejection_count;
            return std::nullopt;
        }
        if (target_region->second.id != owner_region->second.id)
            ++global_owner_split_section_match_count;
        // An exact symbol start establishes ownership by identity; aliases at the same address do not make
        // that exact identity ambiguous. The ambiguity matters only when assigning an interior offset.
        if (target.offset == nearest_address) {
            ++global_owner_exact_match_count;
            return std::pair{nearest->entity_id, std::uint64_t{0U}};
        }
        // The nearest generated global is the best source identity available for an interior/ambiguous address.
        // Its declared C++ extent may be incomplete, so retain the byte addend instead of rejecting that identity.
        const auto addend = target.offset - nearest_address;
        if (nearest != global_owner_candidates.begin()) {
            const auto previous = std::prev(nearest);
            // Same-address aliases have no canonical linker identity in the available source metadata.
            if (previous->symbol->space == nearest_space && previous->symbol->address == nearest_address) {
                ++global_owner_ambiguous_alias_count;
                return std::nullopt;
            }
        }
        ++global_owner_interior_match_count;
        return std::pair{nearest->entity_id, addend};
    };

    std::map<core::Address, std::string> local_read_only_labels;
    std::size_t copied_ranges_suppressed_for_global_owner_count{};
    std::size_t copied_ranges_retained_without_global_owner_count{};
    std::size_t copied_ranges_retained_outside_global_extent_count{};
    std::size_t copied_ranges_redirected_to_global_alias_count{};
    telemetry::Span copied_data_span{"source.file.masm.copied_data_ownership", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
    copied_data_span.attribute("recode.source.masm.path", source_file.relative_path);
    std::map<core::Address, std::optional<std::pair<std::string, std::uint64_t>>> copy_global_owners;
    std::size_t copied_data_event_count{};
    for (auto& copy : input.read_only_data) {
        if (has_import_symbol_at(copy.source_address) || copy.switch_table ||
            target_memory_regions.at(copy.source_address).permissions.executable)
            continue;
        auto owner = find_global_owner(copy.source_address);
        copy_global_owners.insert_or_assign(copy.source_address, owner);
        if (!owner) {
            ++copied_ranges_retained_without_global_owner_count;
            if (copied_data_event_count < 16U) {
                const std::array fields{
                    telemetry::Field{"recode.source.masm.path", std::string{source_file.relative_path}},
                    telemetry::Field{"recode.source.masm.source_address",
                                     std::format("{}:{:x}", copy.source_address.space.name(),
                                                 copy.source_address.offset)},
                    telemetry::Field{"recode.source.masm.owner_candidate_count",
                                     static_cast<std::int64_t>(global_owner_candidates.size())},
                    telemetry::Field{"recode.source.masm.copy_bytes", static_cast<std::int64_t>(copy.bytes.size())}};
                copied_data_span.event("no_global_owner_for_copied_range", fields);
                ++copied_data_event_count;
            }
            continue;
        }
        const auto& global = referenced_globals_by_id.at(owner->first);
        const auto linker_name = link_names_by_entity.find(owner->first);
        const bool within_extent = owner->second < global.size && copy.bytes.size() <= global.size - owner->second;
        if (within_extent || linker_name == link_names_by_entity.end())
            continue;
        // The copy is only a fallback for an address already owned by a generated global. Preserve the nearest
        // symbol identity and interior offset; the database-free MASM materializer redirects its users and omits
        // the duplicate private bytes.
        copy.global_alias_link_name = linker_name->second;
        copy.global_alias_addend = owner->second;
        ++copied_ranges_redirected_to_global_alias_count;
        if (copied_data_event_count < 16U) {
            const std::array fields{
                telemetry::Field{"recode.source.masm.path", std::string{source_file.relative_path}},
                telemetry::Field{"recode.source.masm.source_address",
                                 std::format("{}:{:x}", copy.source_address.space.name(),
                                             copy.source_address.offset)},
                telemetry::Field{"recode.source.masm.global_entity_id", owner->first},
                telemetry::Field{"recode.source.masm.global_link_name", linker_name->second},
                telemetry::Field{"recode.source.masm.global_addend", static_cast<std::int64_t>(owner->second)},
                telemetry::Field{"recode.source.masm.global_size", static_cast<std::int64_t>(global.size)},
                telemetry::Field{"recode.source.masm.copy_bytes", static_cast<std::int64_t>(copy.bytes.size())}};
            copied_data_span.event("nearest_global_alias_for_copied_range", fields);
            ++copied_data_event_count;
        }
    }
    std::erase_if(input.read_only_data, [&](const masm::ReadOnlyData& copy) {
        if (has_import_symbol_at(copy.source_address))
            return true;
        // Executable bytes used as data and verified dispatch storage are never aliases of generated C++ globals.
        if (!copy.switch_table && !target_memory_regions.at(copy.source_address).permissions.executable) {
            const auto owner_entry = copy_global_owners.find(copy.source_address);
            if (owner_entry != copy_global_owners.end() && owner_entry->second) {
                const auto& owner = *owner_entry->second;
                const auto& global = referenced_globals_by_id.at(owner.first);
                if (owner.second < global.size && copy.bytes.size() <= global.size - owner.second) {
                    ++copied_ranges_suppressed_for_global_owner_count;
                    return true;
                }
                ++copied_ranges_retained_outside_global_extent_count;
            }
        }
        local_read_only_labels.emplace(copy.source_address, copy.label);
        return false;
    });
    copied_data_span.attribute("recode.source.masm.global_owner_lookup_count",
                               static_cast<std::int64_t>(global_owner_lookup_count));
    copied_data_span.attribute("recode.source.masm.copied_range_count",
                               static_cast<std::int64_t>(input.read_only_data.size()));
    copied_data_span.attribute("recode.source.masm.redirected_global_alias_count",
                               static_cast<std::int64_t>(copied_ranges_redirected_to_global_alias_count));
    copied_data_span.attribute("recode.source.masm.retained_outside_global_extent_count",
                               static_cast<std::int64_t>(copied_ranges_retained_outside_global_extent_count));
    copied_data_span.result("ownership_resolved");
    for (auto& copy : input.read_only_data) {
        for (auto& field : copy.relocations) {
            auto& target = field.target;
            if (target.kind != masm::ReferenceKind::external)
                continue; // Verified local labels and suppressed partial/ambiguous fields are already final.
            auto entity = std::exchange(target.link_name, {});
            const auto region = target_memory_regions.find(target.target);
            if (field.encoding == masm::MemoryRelocationEncoding::section_relative) {
                if (region == target_memory_regions.end() ||
                    target.target.offset - region->second.range.start.offset != target.addend)
                    continue;
                target.addend = 0U;
            }
            if (const auto imported = unique_import_symbol_at(target.target)) {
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
            }
            if (const auto link = link_names_by_entity.find(entity); link != link_names_by_entity.end()) {
                target.link_name = link->second;
                target.kind = target.link_name.starts_with("__imp_") ? masm::ReferenceKind::import_pointer :
                    (function_ids_by_reference_address.contains(target.target) ? masm::ReferenceKind::function :
                                                                                masm::ReferenceKind::global);
            } else if (region != target_memory_regions.end() &&
                       data_sections::can_emit_section_address_anchor(region->second)) {
                target.link_name = data_sections::section_address_anchor(region->second.range.start);
                target.kind = masm::ReferenceKind::section_offset;
                target.addend = target.target.offset - region->second.range.start.offset;
            }
        }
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
                    copy_read_edges.contains({address, *reference.target})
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
            // A mapped data section can own shared storage outside declared objects. The renderer still requires
            // the displacement in the actual bracket expression to agree with the projected address.
            const auto region = target_memory_regions.find(target_address);
            const bool use_section_offset = !local_branch && !local_read_only_reference && reference.target &&
                !reference.external && reference.location_kind == core::ReferenceLocationKind::memory &&
                !is_function_reference(reference.kind) && !has_import_symbol_at(target_address) &&
                target_link == link_names_by_entity.end() && region != target_memory_regions.end() &&
                data_sections::can_emit_section_address_anchor(region->second);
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

    for (auto& [address, stub] : unresolved_function_stubs) {
        static_cast<void>(address);
        input.functions.push_back(std::move(stub));
    }
    // Supplemental case code was appended during capture so recorded operand indices remain valid. Restore
    // address order only after all instruction references have been attached to their captured instructions.
    if (supplemental_switch_instruction_count != 0U)
        for (auto& function : input.functions)
            std::ranges::sort(function.instructions, {}, &masm::Instruction::address);
    global_owner_resolution_span.attribute("recode.source.masm.global_owner_lookup_count",
                                           static_cast<std::int64_t>(global_owner_lookup_count));
    global_owner_resolution_span.attribute("recode.source.masm.global_owner_exact_match_count",
                                           static_cast<std::int64_t>(global_owner_exact_match_count));
    global_owner_resolution_span.attribute("recode.source.masm.global_owner_interior_match_count",
                                           static_cast<std::int64_t>(global_owner_interior_match_count));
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
    const auto output = masm::MaterializationService{}.materialize(input);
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
    constexpr std::size_t maximum_masm_diagnostic_events{16U};
    constexpr std::size_t maximum_masm_diagnostic_bytes{512U};
    const auto diagnostic_event_count = std::min(output->diagnostics.size(), maximum_masm_diagnostic_events);
    for (std::size_t index{}; index < diagnostic_event_count; ++index) {
        const auto& diagnostic = output->diagnostics[index];
        const auto bounded_diagnostic = std::string{std::string_view{diagnostic}.substr(0U,
            maximum_masm_diagnostic_bytes)};
        const std::array fields{
            telemetry::Field{"recode.source.masm.path", std::string{source_file.relative_path}},
            telemetry::Field{"recode.source.masm.diagnostic_index", static_cast<std::int64_t>(index)},
            telemetry::Field{"recode.source.masm.diagnostic", bounded_diagnostic},
            telemetry::Field{"recode.source.masm.diagnostic_truncated",
                             diagnostic.size() > maximum_masm_diagnostic_bytes}};
        render_span.event("materialization_diagnostic", fields);
    }
    render_span.attribute("recode.source.masm.diagnostic_event_count",
                          static_cast<std::int64_t>(diagnostic_event_count));
    render_span.attribute("recode.source.masm.diagnostic_events_truncated",
                          output->diagnostics.size() > diagnostic_event_count);
    render_span.attribute("recode.source.masm.diagnostic_count", static_cast<std::int64_t>(output->diagnostics.size()));
    render_span.attribute("recode.source.masm.compile_ready", output->compile_ready);
    render_span.result("rendered");
    telemetry::Span publish_span{"source.file.masm.publish", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "source"};
    publish_span.attribute("recode.source.masm.path", output->relative_path);
    publish_span.attribute("recode.source.masm.output_bytes", static_cast<std::int64_t>(output->content.size()));
    std::error_code write_error;
    source::GeneratedSourceRepository::write_generated(absolute_companion_path, output->content, write_error);
    if (write_error)
        throw RpcError{-32001, "Unable to publish the MASM companion: " + write_error.message()};
    publish_span.result("published");
    masm_span.attribute("recode.source.masm.function_count", static_cast<std::int64_t>(functions.size()));
    masm_span.attribute("recode.source.masm.reference_count", static_cast<std::int64_t>(captured_references));
    masm_span.attribute("recode.source.masm.function_declaration_count",
                        static_cast<std::int64_t>(referenced_function_declarations.size()));
    masm_span.attribute("recode.source.masm.mapped_section_reference_candidates",
                        static_cast<std::int64_t>(mapped_section_reference_count));
    masm_span.attribute("recode.source.masm.copied_range_count", static_cast<std::int64_t>(input.read_only_data.size()));
    masm_span.attribute("recode.source.masm.captured_data_bytes", static_cast<std::int64_t>(copied_bytes));
    masm_span.attribute("recode.source.masm.heuristic_range_count", static_cast<std::int64_t>(heuristic_range_count));
    masm_span.attribute("recode.source.masm.switch_table_count", static_cast<std::int64_t>(switch_slots.size()));
    masm_span.attribute("recode.source.masm.supplemental_switch_instruction_count",
                        static_cast<std::int64_t>(supplemental_switch_instruction_count));
    masm_span.attribute("recode.source.masm.embedded_reference_count", static_cast<std::int64_t>(embedded_reference_count));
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
    masm_span.attribute("recode.source.masm.copied_ranges_suppressed_for_global_owner_count",
                        static_cast<std::int64_t>(copied_ranges_suppressed_for_global_owner_count));
    masm_span.attribute("recode.source.masm.copied_ranges_retained_without_global_owner_count",
                        static_cast<std::int64_t>(copied_ranges_retained_without_global_owner_count));
    masm_span.attribute("recode.source.masm.copied_ranges_retained_outside_global_extent_count",
                        static_cast<std::int64_t>(copied_ranges_retained_outside_global_extent_count));
    masm_span.attribute("recode.source.masm.copied_ranges_redirected_to_global_alias_count",
                        static_cast<std::int64_t>(copied_ranges_redirected_to_global_alias_count));
    masm_span.result("published");
}

} // namespace recode::runtime::rpc::service
