// Module purpose: This module renders independently assemblable MASM companions from bounded instruction and
// initializer snapshots. Runtime owns indexed capture, symbol lookup, freshness, and publication.
export module recode.source_materialization.masm;

import std;
import recode.source_materialization.masm.data_sections;
import recode.core.address;
import recode.core.diagnostics;

export namespace recode::source_materialization::masm {

/// Defines how a captured target can appear in an assembler operand and external declaration.
enum class ReferenceKind : std::uint8_t {
    function,       ///< A code symbol with a real function or local implementation owner.
    global,         ///< A named data object with a known storage owner.
    import_pointer, ///< An IAT slot defined by the matching DLL import library.
    external,      ///< A generic link-time dependency with no more specific operand type.
    local_label,   ///< An instruction label in the current assembly object.
    local_data,    ///< A private copied data blob or a local table owned by this object.
    section_offset ///< An exact mapped address without an owning data symbol; usable only in brackets.
};

/// One already-resolved project reference used for MASM declarations and readable address annotations.
struct ResolvedReference final {
    core::Address target;
    ReferenceKind kind{ReferenceKind::external};
    std::string display_name;
    /// Exact COFF identity or local label. Empty references remain visible as diagnostics.
    std::string link_name;
    /// Byte offset from the proven global or mapped-section start.
    std::uint64_t addend{};
};

/// One captured instruction boundary. Assembly text is the source for MASM instruction emission; bytes validate
/// the captured boundary and remain available for diagnostics, but are never emitted as instruction DB data.
struct Instruction final {
    core::Address address;
    std::vector<std::uint8_t> bytes;
    std::string assembly;
    std::optional<core::Address> branch_target;
    std::vector<ResolvedReference> references;
};

/// Definition member owned by one generated implementation file.
struct Function final {
    std::string entity_id;
    std::string display_name;
    std::string msvc_link_name;
    std::vector<Instruction> instructions;
    /// Public source definitions participate in the MSVC link-name ABI; synthetic stubs remain local to this object.
    bool public_definition{true};
};

/// How the linker must encode a proven embedded address in copied storage.
enum class MemoryRelocationEncoding : std::uint8_t {
    pointer,          ///< Full virtual address (`OFFSET`).
    image_relative,   ///< RVA from the PE image base (`IMAGEREL`).
    section_relative  ///< Offset from the beginning of the destination section (`SECTIONREL`).
};

/// One field in a private memory copy. An empty unresolved target reserves zero bytes instead of publishing a stale VA/RVA.
struct MemoryRelocation final {
    std::size_t offset{}; ///< Byte position in the copy, not an image offset.
    std::size_t width{}; ///< Number of original bytes owned by this field, including an ambiguous overlapping span.
    MemoryRelocationEncoding encoding{MemoryRelocationEncoding::pointer}; ///< Proven field representation.
    ResolvedReference target; ///< Link identity or exact local address; unresolved fields are diagnosed.
};

/// One bounded private snapshot of image storage, including data read out of executable sections.
struct ReadOnlyData final {
    core::Address source_address; ///< First byte in the imported image.
    std::string label; ///< Private assembly identity referenced by the original operands.
    std::vector<std::uint8_t> bytes; ///< Original storage; relocation slots override these bytes.
    std::uint32_t alignment{1U}; ///< Power-of-two alignment of the private label.
    std::vector<MemoryRelocation> relocations; ///< Non-overlapping fields ordered by byte offset.
    bool switch_table{}; ///< Proven DWORD dispatch table, rather than a byte-typed storage label.
    std::string global_alias_link_name; ///< Generated global identity when this range is only a private fallback.
    std::uint64_t global_alias_addend{}; ///< Offset from the generated global to this range's source address.
};

/// Exact numeric token that names a referenced memory base in decoded x86 operands.
struct MemoryOperand final {
    std::size_t literal_start{}; ///< Offset in the original assembly string.
    std::size_t literal_length{}; ///< Length of the address token to replace, excluding the operand expression.
    std::size_t width{}; ///< Explicit Listing operand width in bytes; zero when unavailable.
    std::size_t operand_index{}; ///< Zero-based Listing operand position.
    bool indexed{}; ///< Other registers participate in the effective address.
    bool image_relative{}; ///< A register expression contains the referenced address minus the PE image base.
};

/// Finds the memory displacement that agrees with the projected target, ignoring immediates and scale factors.
/// @param assembly Decoded x86 instruction with bracketed memory expressions.
/// @param address Exact projected or independently verified base VA.
/// @param image_base Preferred PE image base, or zero if unavailable.
/// @return The unique matching memory operand, or no result when absent or ambiguous.
[[nodiscard]] inline std::optional<MemoryOperand> memory_operand(std::string_view assembly, std::uint64_t address,
                                                                std::uint64_t image_base) {
    assembly = assembly.substr(0U, assembly.find_first_of(";#"));
    std::optional<MemoryOperand> match;
    std::size_t operand_index{};
    std::size_t operand_start{};
    for (std::size_t cursor{}; cursor < assembly.size(); ++cursor) {
        if (assembly[cursor] == ',') {
            ++operand_index;
            operand_start = cursor + 1U;
        }
        if (assembly[cursor] != '[')
            continue;
        const auto end = assembly.find(']', cursor + 1U);
        if (end == std::string_view::npos)
            break;
        std::optional<MemoryOperand> absolute;
        std::optional<MemoryOperand> relative;
        bool register_term{};
        bool unscaled_register{};
        for (auto token = cursor + 1U; token < end;) {
            if (!std::isalnum(static_cast<unsigned char>(assembly[token])) && assembly[token] != '_') {
                ++token;
                continue;
            }
            auto next = token + 1U;
            while (next < end && (std::isalnum(static_cast<unsigned char>(assembly[next])) || assembly[next] == '_'))
                ++next;
            auto digits = assembly.substr(token, next - token);
            const auto left = assembly.find_last_not_of(" \t", token - 1U);
            const auto right = assembly.find_first_not_of(" \t", next);
            const bool scale = assembly[left] == '*' || (right < end && assembly[right] == '*');
            int radix{10};
            if (digits.starts_with("0x") || digits.starts_with("0X")) {
                radix = 16;
                digits.remove_prefix(2U);
            } else if (digits.ends_with('h') || digits.ends_with('H')) {
                radix = 16;
                digits.remove_suffix(1U);
            }
            std::uint64_t value{};
            const auto [tail, error] = std::from_chars(digits.data(), digits.data() + digits.size(), value, radix);
            if (error == std::errc{} && tail == digits.data() + digits.size()) {
                if (!scale && assembly[left] != '-') {
                    const MemoryOperand field{token, next - token, 0U, operand_index};
                    if (value == address) {
                        if (absolute)
                            return std::nullopt;
                        absolute = field;
                    } else if (image_base != 0U && address >= image_base && value == address - image_base) {
                        if (relative)
                            return std::nullopt;
                        relative = field;
                    }
                }
            } else {
                register_term = true;
                unscaled_register |= !scale;
            }
            token = next;
        }
        if (auto candidate = absolute ? absolute : (unscaled_register ? relative : std::nullopt)) {
            if (match)
                return std::nullopt;
            candidate->indexed = register_term;
            candidate->image_relative = !absolute;
            auto prefix = std::string{assembly.substr(operand_start, cursor - operand_start)};
            std::ranges::transform(prefix, prefix.begin(), [](unsigned char c) {
                return static_cast<char>(std::toupper(c));
            });
            constexpr std::array<std::pair<std::string_view, std::size_t>, 10U> widths{{
                {"ZMMWORD PTR", 64U}, {"YMMWORD PTR", 32U}, {"XMMWORD PTR", 16U}, {"OWORD PTR", 16U},
                {"TBYTE PTR", 10U}, {"FWORD PTR", 6U}, {"QWORD PTR", 8U}, {"DWORD PTR", 4U},
                {"WORD PTR", 2U}, {"BYTE PTR", 1U},
            }};
            for (const auto& [spelling, width] : widths)
                if (prefix.find(spelling) != std::string::npos) {
                    candidate->width = width;
                    break;
                }
            match = candidate;
        }
        cursor = end;
    }
    return match;
}

/// All bounded source facts needed to materialize one `.cpp` file's `.asm` companion.
struct Input final {
    std::string implementation_relative_path;
    /// Preferred VA base from the imported PE metadata; zero means unavailable.
    std::uint64_t preferred_image_base{};
    std::vector<Function> functions;
    std::vector<ReadOnlyData> read_only_data;
    std::size_t maximum_output_bytes{96U * 1024U * 1024U};
};

/// Complete MASM text and compileability diagnostics for one source file.
struct Output final {
    std::string relative_path;
    std::string content;
    std::vector<std::string> diagnostics;
    std::size_t instruction_count{};
    bool compile_ready{};
};

/// Database-free deterministic renderer for MSVC MASM source companions.
class MaterializationService final {
public:
    /// Renders one bounded MASM implementation file without performing queries or file I/O.
    [[nodiscard]] core::Result<Output> materialize(const Input& input) const {
        if (input.implementation_relative_path.empty() ||
            std::filesystem::path{input.implementation_relative_path}.extension() != ".cpp" ||
            input.maximum_output_bytes == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                      "MASM input requires a .cpp path and a positive output budget"));
        Output output;
        auto relative_path = std::filesystem::path{input.implementation_relative_path};
        relative_path.replace_extension(".asm");
        output.relative_path = relative_path.generic_string();
        std::set<std::string, std::less<>> public_names;
        std::map<std::string, ReferenceKind, std::less<>> external_names;
        std::size_t read_only_data_bytes{};
        std::map<std::string, core::Address, std::less<>> read_only_data_addresses;
        std::map<core::Address, std::string> switch_table_labels;
        std::map<std::string, std::pair<std::string, std::uint64_t>, std::less<>> global_aliases;
        std::set<core::Address> exported_instruction_labels;
        for (const auto& blob : input.read_only_data) {
            if (!valid_assembler_identifier(blob.label) || blob.bytes.empty() || blob.alignment == 0U ||
                blob.alignment > 4096U || !std::has_single_bit(blob.alignment) ||
                blob.bytes.size() > maximum_read_only_data_bytes -
                                        std::min(maximum_read_only_data_bytes, read_only_data_bytes) ||
                !read_only_data_addresses.emplace(blob.label, blob.source_address).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "A MASM read-only data range has an invalid label, alignment, extent, or duplicate identity"));
            read_only_data_bytes += blob.bytes.size();
            if (blob.switch_table && !switch_table_labels.emplace(blob.source_address, blob.label).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Multiple captured MASM switch tables share one source address"));
            if (!blob.global_alias_link_name.empty()) {
                if (!valid_symbol(blob.global_alias_link_name) ||
                    !global_aliases.emplace(blob.label,
                                            std::pair{blob.global_alias_link_name, blob.global_alias_addend}).second)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "A MASM copied range has an invalid or duplicate generated-global alias identity"));
            }
            std::size_t previous_end{};
            for (const auto& relocation : blob.relocations) {
                if (relocation.width == 0U || relocation.offset < previous_end ||
                    relocation.offset > blob.bytes.size() || relocation.width > blob.bytes.size() - relocation.offset)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                              "A copied MASM address field overlaps or exceeds its range"));
                previous_end = relocation.offset + relocation.width;
                if (relocation.target.kind == ReferenceKind::local_label)
                    exported_instruction_labels.emplace(relocation.target.target);
            }
        }
        for (const auto& function : input.functions)
            for (const auto& instruction : function.instructions)
                for (const auto& reference : instruction.references)
                    if (reference.kind == ReferenceKind::local_data) {
                        const auto label = read_only_data_addresses.find(reference.link_name);
                        if (label == read_only_data_addresses.end() || label->second != reference.target)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::invalid_argument,
                                "A MASM local-data reference has no matching copied read-only data label"));
                    }
        const auto valid_definition_name = [](std::string_view name, bool public_definition) {
            return public_definition ? valid_symbol(name) : valid_assembler_identifier(name);
        };
        std::ostringstream code;
        code << ".code\n";
        // Render source-owned bodies first. Private fallback procedures are held until the actual instruction
        // operands have been rendered, so only a stub whose decorated name was inserted into emitted code remains.
        std::vector<const Function*> ordered_functions;
        ordered_functions.reserve(input.functions.size());
        for (const auto& function : input.functions)
            if (function.public_definition)
                ordered_functions.push_back(std::addressof(function));
        for (const auto& function : input.functions)
            if (!function.public_definition)
                ordered_functions.push_back(std::addressof(function));
        std::set<std::string, std::less<>> used_operand_symbols;
        auto remaining_instruction_labels = exported_instruction_labels;
        for (const auto* function_pointer : ordered_functions) {
            const auto& function = *function_pointer;
            if (!function.public_definition && !used_operand_symbols.contains(function.msvc_link_name))
                continue;
            if (!valid_definition_name(function.msvc_link_name, function.public_definition))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "A function definition has no valid MSVC decorated linker name: " + function.entity_id));
            const auto assembler_link_name = assembler_name(function.msvc_link_name);
            if (!public_names.emplace(assembler_link_name).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Multiple definitions resolve to the same MSVC decorated name: " + function.msvc_link_name));

            code << "ALIGN 16\n";
            if (function.public_definition)
                code << "PUBLIC " << assembler_link_name << '\n';
            code << assembler_link_name << " PROC";
            if (!function.public_definition)
                code << " PRIVATE";
            code << '\n';
            if (function.instructions.empty()) {
                // The initial fallback prioritizes object-file compileability. Empty capture still gets a valid,
                // intentionally non-equivalent body so one unavailable listing range cannot suppress the file.
                code << "RET\n";
                ++output.instruction_count;
            }
            std::vector<core::Address> instruction_addresses;
            instruction_addresses.reserve(function.instructions.size());
            for (const auto& instruction : function.instructions)
                instruction_addresses.push_back(instruction.address);
            std::ranges::sort(instruction_addresses);
            instruction_addresses.erase(std::unique(instruction_addresses.begin(), instruction_addresses.end()),
                                        instruction_addresses.end());
            for (const auto& instruction : function.instructions) {
                if (instruction.bytes.empty() || instruction.bytes.size() > 15U)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::unsupported,
                        "An instruction has an invalid x86 encoding length in " + function.entity_id));
                // A field emitted outside PROC needs file scope. Ordinary labels remain scoped so overlapping
                // Listing bodies do not each try to define the same file-scope identity.
                code << label_for(instruction.address)
                     << (remaining_instruction_labels.erase(instruction.address) != 0U ? "::\n" : ":\n");
                const bool local_branch_target = instruction.branch_target &&
                    std::ranges::binary_search(instruction_addresses, *instruction.branch_target);
                std::optional<Instruction> alias_adjusted_instruction;
                for (std::size_t reference_index{}; reference_index < instruction.references.size();
                     ++reference_index) {
                    const auto& reference = instruction.references[reference_index];
                    if (reference.kind == ReferenceKind::local_data) {
                        const auto alias = global_aliases.find(reference.link_name);
                        if (alias == global_aliases.end())
                            continue;
                        if (!alias_adjusted_instruction)
                            alias_adjusted_instruction = instruction;
                        auto& adjusted = alias_adjusted_instruction->references[reference_index];
                        adjusted.kind = ReferenceKind::global;
                        adjusted.link_name = alias->second.first;
                        if (alias->second.second > std::numeric_limits<std::uint64_t>::max() - adjusted.addend)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::invalid_argument,
                                "A generated-global MASM alias addend overflows the address width"));
                        adjusted.addend += alias->second.second;
                        continue;
                    }
                    // A verified switch table is emitted as local data in this companion. Keep its instruction
                    // references bound to that emitted definition even when Listing also names a C++ global
                    // that is absent from an assembly-only build.
                    if (reference.kind == ReferenceKind::local_label || reference.kind == ReferenceKind::function ||
                        reference.kind == ReferenceKind::import_pointer)
                        continue;
                    if (const auto table = switch_table_labels.find(reference.target);
                        table != switch_table_labels.end()) {
                        if (!alias_adjusted_instruction)
                            alias_adjusted_instruction = instruction;
                        auto& adjusted = alias_adjusted_instruction->references[reference_index];
                        adjusted.kind = ReferenceKind::local_data;
                        adjusted.link_name = table->second;
                        adjusted.addend = 0U;
                    }
                }
                const auto& rendered_instruction = alias_adjusted_instruction
                    ? *alias_adjusted_instruction : instruction;
                std::vector<std::string_view> operand_symbols;
                std::vector<std::uint64_t> relocated_reference_targets;
                const auto rendered = render_instruction(rendered_instruction, local_branch_target,
                                                          input.preferred_image_base, operand_symbols,
                                                          relocated_reference_targets);
                for (const auto symbol : operand_symbols)
                    used_operand_symbols.emplace(symbol);
                if (std::ranges::contains(operand_symbols, std::string_view{"__ImageBase"}))
                    external_names.try_emplace("__ImageBase", ReferenceKind::global);
                std::set<std::string, std::less<>> annotations;
                std::set<std::string, std::less<>> fallback_warnings;
                for (const auto& reference : rendered_instruction.references) {
                    if (reference.kind == ReferenceKind::global && reference.addend != 0U)
                        fallback_warnings.emplace(
                            "; Warning: Exact generated global not found; using the nearest generated global plus offset.");
                    else if (reference.kind == ReferenceKind::section_offset)
                        fallback_warnings.emplace(
                            "; Warning: No generated global was found; using the mapped section start plus offset.");
                    if (reference.kind == ReferenceKind::local_label || reference.display_name.empty() ||
                        reference.display_name.find('?') != std::string::npos ||
                        reference.display_name.starts_with("Symbols:"))
                        continue;
                    annotations.emplace(safe_comment(reference.display_name));
                }
                for (const auto& warning : fallback_warnings)
                    code << warning << '\n';
                for (const auto& annotation : annotations)
                    code << "; " << annotation << '\n';
                if (!rendered) {
                    // Listing records can retain instruction boundaries without decoded text. Keep the companion
                    // assemblable and make the loss explicit rather than falling back to instruction DB bytes.
                    code << "NOP\n";
                    output.diagnostics.push_back("Missing decoded instruction text at " +
                                                 address_text(instruction.address) + " in " + function.entity_id +
                                                 "; emitted NOP for compileability.");
                } else {
                    code << *rendered << '\n';
                }
                for (const auto& reference : rendered_instruction.references) {
                    if (reference.kind == ReferenceKind::local_data)
                        continue;
                    // ml64 records even an unused EXTERN in COFF. Analysis-only edges (e.g. a switch table
                    // described by an indexed image-relative displacement) do not create linker dependencies.
                    if (!valid_symbol(reference.link_name) &&
                        std::ranges::contains(relocated_reference_targets, reference.target.offset))
                        continue;
                    if (!valid_symbol(reference.link_name) ||
                        std::ranges::contains(operand_symbols, std::string_view{reference.link_name}))
                        add_external(reference, external_names, output.diagnostics);
                }
                code << '\n';
                ++output.instruction_count;
            }
            code << assembler_link_name << " ENDP\n\n";
        }

        std::ostringstream read_only_data;
        const bool has_emitted_read_only_data = std::ranges::any_of(input.read_only_data, [](const auto& blob) {
            return blob.global_alias_link_name.empty();
        });
        if (has_emitted_read_only_data) {
            read_only_data << "recode_masm_rdata SEGMENT ALIGN(16) READ ALIAS(\".rdata\") 'CONST'\n";
            for (const auto& blob : input.read_only_data) {
                if (!blob.global_alias_link_name.empty())
                    continue;
                read_only_data << "ALIGN " << blob.alignment << '\n';
                read_only_data << blob.label << (blob.switch_table ? " LABEL DWORD\n" : " LABEL BYTE\n");
                const auto bytes = std::span<const std::uint8_t>{blob.bytes};
                std::size_t cursor{};
                for (const auto& field : blob.relocations) {
                    write_bytes(read_only_data, bytes.subspan(cursor, field.offset - cursor));
                    const auto& target = field.target;
                    std::string expression;
                    auto relocation_addend = target.addend;
                    auto relocation_kind = target.kind;
                    if (target.kind == ReferenceKind::local_label &&
                        !remaining_instruction_labels.contains(target.target)) {
                        expression = label_for(target.target);
                    } else if (target.kind == ReferenceKind::local_data) {
                        if (const auto alias = global_aliases.find(target.link_name);
                            alias != global_aliases.end()) {
                            expression = assembler_name(alias->second.first);
                            relocation_kind = ReferenceKind::global;
                            auto global_reference = target;
                            global_reference.kind = ReferenceKind::global;
                            global_reference.link_name = alias->second.first;
                            if (alias->second.second > std::numeric_limits<std::uint64_t>::max() - relocation_addend)
                                return std::unexpected(core::Error::make(
                                    core::DiagnosticCode::invalid_argument,
                                    "A copied MASM relocation alias addend overflows the address width"));
                            relocation_addend += alias->second.second;
                            global_reference.addend = relocation_addend;
                            add_external(global_reference, external_names, output.diagnostics);
                        } else if (read_only_data_addresses.contains(target.link_name)) {
                            expression = target.link_name;
                        }
                    } else if (target.kind != ReferenceKind::local_data && target.kind != ReferenceKind::local_label &&
                               valid_symbol(target.link_name) &&
                               (field.width == 4U || field.width == 8U)) {
                        expression = assembler_name(target.link_name);
                        add_external(target, external_names, output.diagnostics);
                    }
                    const bool pointer = field.encoding == MemoryRelocationEncoding::pointer;
                    if (expression.empty() || field.width != (pointer ? 8U : 4U)) {
                        const core::Address source{blob.source_address.space, blob.source_address.offset + field.offset};
                        const auto diagnostic = "Unresolved copied address field at " + address_text(source) +
                                                "; original bytes retained because no symbolic relocation was proven.";
                        output.diagnostics.push_back(diagnostic);
                        read_only_data << "; " << diagnostic << '\n';
                        if (field.width > bytes.size() - cursor)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::invalid_argument,
                                "A copied MASM address field extends beyond its source bytes"));
                        write_bytes(read_only_data, bytes.subspan(cursor, field.width));
                    } else {
                        if (relocation_addend != 0U &&
                            (relocation_kind == ReferenceKind::global ||
                             relocation_kind == ReferenceKind::section_offset)) {
                            read_only_data << (relocation_kind == ReferenceKind::global
                                ? "; Warning: Exact generated global not found; using the nearest generated global plus offset.\n"
                                : "; Warning: No generated global was found; using the mapped section start plus offset.\n");
                        }
                        read_only_data << (pointer ? "DQ OFFSET " :
                                           field.encoding == MemoryRelocationEncoding::image_relative
                                               ? "DD IMAGEREL " : "DD SECTIONREL ") << expression;
                        if (relocation_addend != 0U)
                            read_only_data << " + 0" << hex(relocation_addend) << 'h';
                        read_only_data << '\n';
                    }
                    cursor = field.offset + field.width;
                }
                write_bytes(read_only_data, bytes.subspan(cursor));
            }
            read_only_data << "recode_masm_rdata ENDS\n";
        }

        std::ostringstream assembly;
        assembly << "; Generated companion for " << safe_comment(input.implementation_relative_path) << ".\n";
        assembly << "; Function bodies use decoded MASM instructions; generated C++ globals remain in their C++ files.\n";
        // MSVC decorated names are case-sensitive; MASM otherwise folds identifiers to uppercase.
        assembly << "OPTION CASEMAP:NONE\n";
        for (const auto& [name, kind] : external_names) {
            if (public_names.contains(name))
                continue;
            assembly << "EXTERN " << name
                     << (kind == ReferenceKind::function ? ":PROC\n"
                         : kind == ReferenceKind::import_pointer ? ":QWORD\n"
                                                                 : ":BYTE\n");
        }
        assembly << "\n\n\n; Generated MASM companion from decoded instruction text; runtime equivalence is not asserted.\n";
        assembly << code.str();
        if (has_emitted_read_only_data)
            assembly << read_only_data.str();
        assembly << "END\n";
        output.content = assembly.str();
        if (output.content.size() > input.maximum_output_bytes)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                      "MASM output exceeds its per-file byte budget"));
        // Diagnostics report references whose database facts did not provide a linker identity. Their listing
        // operands remain as decoded numeric values; callers can inspect these diagnostics without hiding bytes in
        // an instruction DB fallback.
        output.compile_ready = std::ranges::none_of(output.diagnostics, [](const std::string& diagnostic) {
            return diagnostic.find("has no valid linker name") != std::string::npos ||
                   diagnostic.starts_with("Unresolved copied address field");
        });
        return output;
    }

private:
    static constexpr std::size_t maximum_read_only_data_bytes{16U * 1024U * 1024U};

    [[nodiscard]] static std::string assembler_name(std::string_view link_name) {
        return data_sections::assembler_link_name(link_name);
    }

    [[nodiscard]] static std::string_view mnemonic(std::string_view assembly) noexcept {
        const auto begin = assembly.find_first_not_of(" \t");
        if (begin == std::string_view::npos)
            return {};
        const auto end = assembly.find_first_of(" \t", begin);
        return assembly.substr(begin, end == std::string_view::npos ? std::string_view::npos : end - begin);
    }

    [[nodiscard]] static bool is_conditional_branch(std::string_view value) noexcept {
        static constexpr std::array branches{
            std::string_view{"JA"}, std::string_view{"JAE"}, std::string_view{"JB"}, std::string_view{"JBE"},
            std::string_view{"JC"}, std::string_view{"JCXZ"}, std::string_view{"JE"}, std::string_view{"JG"},
            std::string_view{"JGE"}, std::string_view{"JL"}, std::string_view{"JLE"}, std::string_view{"JNA"},
            std::string_view{"JNAE"}, std::string_view{"JNB"}, std::string_view{"JNBE"}, std::string_view{"JNC"},
            std::string_view{"JNE"}, std::string_view{"JNG"}, std::string_view{"JNGE"}, std::string_view{"JNL"},
            std::string_view{"JNLE"}, std::string_view{"JNO"}, std::string_view{"JNP"}, std::string_view{"JNS"},
            std::string_view{"JNZ"}, std::string_view{"JO"}, std::string_view{"JP"}, std::string_view{"JPE"},
            std::string_view{"JPO"}, std::string_view{"JS"}, std::string_view{"JZ"}, std::string_view{"JECXZ"},
            std::string_view{"JRCXZ"}};
        return std::ranges::find(branches, value) != branches.end();
    }

    /// Renders a decoded instruction and reports only the identities inserted into its actual operands.
    /// @param instruction Listing instruction and semantic reference candidates.
    /// @param local_branch_target Whether the exact flow target is an instruction in this procedure.
    /// @param preferred_image_base Imported PE base used to match proven RVA displacements.
    /// @param operand_symbols Receives views into `instruction` for linker identities used by rendered operands.
    /// @param relocated_reference_targets Receives addresses whose original operand literals were replaced.
    /// @return Assembler source, or no value for unavailable Listing text.
    [[nodiscard]] static std::optional<std::string> render_instruction(const Instruction& instruction,
                                                                        bool local_branch_target,
                                                                        std::uint64_t preferred_image_base,
                                                                        std::vector<std::string_view>& operand_symbols,
                                                                       std::vector<std::uint64_t>& relocated_reference_targets) {
        const auto first = instruction.assembly.find_first_not_of(" \t\r\n");
        if (first == std::string::npos)
            return std::nullopt;
        auto result = instruction.assembly.substr(first);
        const auto comment = result.find_first_of(";#");
        if (comment != std::string::npos)
            result.resize(comment);
        while (!result.empty() && std::isspace(static_cast<unsigned char>(result.back())) != 0)
            result.pop_back();
        if (result.empty())
            return std::nullopt;

        auto operation = mnemonic(result);
        std::string normalized_mnemonic{operation};
        std::ranges::transform(normalized_mnemonic, normalized_mnemonic.begin(), [](unsigned char character) {
            return static_cast<char>(std::toupper(character));
        });
        if (const auto suffix = normalized_mnemonic.find('.'); suffix != std::string::npos) {
            const auto prefix = normalized_mnemonic.substr(suffix + 1U);
            if (prefix == "LOCK" || prefix == "REP" || prefix == "REPE" || prefix == "REPNE") {
                const auto base = normalized_mnemonic.substr(0U, suffix);
                const bool string_instruction = prefix != "LOCK" &&
                    (base == "MOVSB" || base == "MOVSW" || base == "MOVSD" || base == "MOVSQ" ||
                     base == "STOSB" || base == "STOSW" || base == "STOSD" || base == "STOSQ" ||
                     base == "LODSB" || base == "LODSW" || base == "LODSD" || base == "LODSQ" ||
                     base == "SCASB" || base == "SCASW" || base == "SCASD" || base == "SCASQ" ||
                     base == "CMPSB" || base == "CMPSW" || base == "CMPSD" || base == "CMPSQ" ||
                     base == "INSB" || base == "INSW" || base == "INSD" || base == "OUTSB" ||
                     base == "OUTSW" || base == "OUTSD");
                const auto normalized_line = prefix + " " + base;
                result.replace(0U, string_instruction ? result.size() : operation.size(), normalized_line);
                operation = mnemonic(result);
                normalized_mnemonic = std::string{operation};
            }
        }
        // Disassemblers commonly spell the one-byte breakpoint opcode as INT3; MASM accepts it as INT 3.
        // Keeping the alias conversion here preserves the real instruction instead of emitting raw bytes.
        if (normalized_mnemonic == "INT3")
            return "INT 3";
        if (local_branch_target && instruction.branch_target) {
            // A direct local call (including recursion) needs a label even if Listing has no named edge.
            // Replace only a concrete direct address token; an indirect call must keep its operand intact.
            if (normalized_mnemonic == "CALL" || normalized_mnemonic == "CALLQ") {
                const auto operand_offset = operation.size();
                if (result.find_first_of("[]", operand_offset) == std::string::npos &&
                    replace_address_literal(result, instruction.branch_target->offset,
                                            label_for(*instruction.branch_target)))
                    return "CALL" + result.substr(operand_offset);
            } else if (normalized_mnemonic == "JMP" || normalized_mnemonic == "JMPQ" ||
                       is_conditional_branch(normalized_mnemonic)) {
                return normalized_mnemonic + " " + label_for(*instruction.branch_target);
            }
        }

        if (normalized_mnemonic == "LEA" && preferred_image_base != 0U &&
            std::ranges::any_of(instruction.references, [preferred_image_base](const ResolvedReference& reference) {
                return reference.target.offset == preferred_image_base;
            }) && replace_address_literal(result, preferred_image_base, "__ImageBase")) {
            operand_symbols.emplace_back("__ImageBase");
            relocated_reference_targets.push_back(preferred_image_base);
        }

        for (const auto& reference : instruction.references) {
            if (!valid_symbol(reference.link_name) || reference.kind == ReferenceKind::external)
                continue;
            auto expression = reference.kind == ReferenceKind::local_label ? label_for(reference.target)
                                                                          : assembler_name(reference.link_name);
            if (reference.addend != 0U) {
                const auto digits = hex(reference.addend);
                expression += digits.front() >= 'a' ? " + 0" : " + ";
                expression += digits + 'h';
            }
            if (const auto operand = memory_operand(result, reference.target.offset, preferred_image_base)) {
                if (reference.kind == ReferenceKind::section_offset && operand->indexed && !operand->image_relative)
                    continue; // A generic section edge does not prove the meaning of an absolute indexed term.
                // The projected VA and the displacement in this operand agree. Unlike a linear register tracker,
                // this evidence survives an unrelated conditional branch or a fragmented Listing body.
                if (operand->image_relative)
                    expression.insert(0U, "IMAGEREL ");
                result.replace(operand->literal_start, operand->literal_length, expression);
                if (reference.kind != ReferenceKind::local_data && reference.kind != ReferenceKind::local_label)
                    operand_symbols.emplace_back(reference.link_name);
                relocated_reference_targets.push_back(reference.target.offset);
            } else if (reference.kind != ReferenceKind::section_offset && reference.kind != ReferenceKind::local_data &&
                       result.find('[') == std::string::npos &&
                       replace_address_literal(result, reference.target.offset, expression)) {
                if (reference.kind != ReferenceKind::local_label)
                    operand_symbols.emplace_back(reference.link_name);
                relocated_reference_targets.push_back(reference.target.offset);
            }
        }

        // Ghidra listing uses C-style 0xNN literals. MASM requires H-suffix literals and a leading zero when
        // the first hexadecimal digit is A-F. Convert only complete numeric tokens, preserving other text.
        for (std::size_t cursor{}; (cursor = result.find("0x", cursor)) != std::string::npos;) {
            const auto begin = cursor + 2U;
            auto end = begin;
            while (end < result.size() && std::isxdigit(static_cast<unsigned char>(result[end])) != 0)
                ++end;
            if (end == begin) {
                cursor = begin;
                continue;
            }
            const bool token_end = end == result.size() ||
                !(std::isalnum(static_cast<unsigned char>(result[end])) != 0 || result[end] == '_');
            if (!token_end) {
                cursor = end;
                continue;
            }
            std::string literal = result.substr(begin, end - begin);
            std::ranges::transform(literal, literal.begin(), [](unsigned char character) {
                return static_cast<char>(std::toupper(character));
            });
            if (literal.front() >= 'A' && literal.front() <= 'F')
                literal.insert(literal.begin(), '0');
            literal.push_back('h');
            result.replace(cursor, end - cursor, literal);
            cursor += literal.size();
        }

        // Some listing providers already spell constants with MASM's H suffix. Make those literals legal too:
        // tokens such as f8h are parsed as identifiers unless prefixed with a zero. Restrict the rewrite to
        // complete hex-digit tokens so register, mnemonic, and decorated-symbol text is left untouched.
        for (std::size_t cursor{}; cursor < result.size();) {
            const auto is_hex_digit = [](unsigned char character) {
                return std::isxdigit(character) != 0;
            };
            const bool token_start = cursor == 0U ||
                !(std::isalnum(static_cast<unsigned char>(result[cursor - 1U])) != 0 ||
                  result[cursor - 1U] == '_' || result[cursor - 1U] == '?' || result[cursor - 1U] == '@');
            if (!token_start || ((result[cursor] < 'a' || result[cursor] > 'f') &&
                                 (result[cursor] < 'A' || result[cursor] > 'F'))) {
                ++cursor;
                continue;
            }
            auto digits_end = cursor;
            while (digits_end < result.size() &&
                   is_hex_digit(static_cast<unsigned char>(result[digits_end])))
                ++digits_end;
            if (digits_end == cursor || digits_end == result.size() ||
                (result[digits_end] != 'h' && result[digits_end] != 'H') ||
                (digits_end + 1U < result.size() &&
                 (std::isalnum(static_cast<unsigned char>(result[digits_end + 1U])) != 0 ||
                  result[digits_end + 1U] == '_'))) {
                cursor = std::max(cursor + 1U, digits_end);
                continue;
            }
            result.insert(cursor, 1U, '0');
            cursor = digits_end + 2U;
        }

        if (mnemonic(result).empty())
            return std::nullopt;
        return result;
    }

    /// Replaces an exact address token, leaving unrelated constants and register/memory syntax intact.
    /// @param text Decoded instruction text to update in place.
    /// @param address Target address supplied by the reference, not guessed from the instruction.
    /// @param symbol MASM spelling for that target.
    /// @return True only when a token was replaced and now refers to the symbol.
    static bool replace_address_literal(std::string& text, std::uint64_t address, std::string_view symbol) {
        const auto digits = hex(address);
        auto hex_value = digits;
        if (!hex_value.empty() && hex_value.front() >= 'a' && hex_value.front() <= 'f')
            hex_value.insert(hex_value.begin(), '0');
        const std::array spellings{std::string{"0x"} + digits, hex_value + "h"};
        bool replaced{};
        for (const auto& spelling : spellings) {
            std::size_t position{};
            while (position < text.size()) {
                const auto remaining = std::string_view{text}.substr(position);
                const auto match = std::ranges::search(remaining, spelling,
                    [](unsigned char left, unsigned char right) { return std::tolower(left) == right; });
                if (match.empty())
                    break;
                position += static_cast<std::size_t>(match.begin() - remaining.begin());
                const auto end = position + spelling.size();
                const bool left_boundary = position == 0U ||
                    !(std::isalnum(static_cast<unsigned char>(text[position - 1U])) != 0 || text[position - 1U] == '_');
                const bool right_boundary = end == text.size() ||
                    !(std::isalnum(static_cast<unsigned char>(text[end])) != 0 || text[end] == '_');
                if (left_boundary && right_boundary) {
                    text.replace(position, spelling.size(), symbol);
                    position += symbol.size();
                    replaced = true;
                } else {
                    position = end;
                }
            }
        }
        return replaced;
    }

    [[nodiscard]] static bool valid_symbol(std::string_view name) noexcept {
        if (name.empty() || name.size() > 4096U)
            return false;
        return std::ranges::all_of(name, [](unsigned char character) {
            return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                   (character >= '0' && character <= '9') || character == '_' || character == '@' ||
                   character == '?' || character == '$';
        });
    }

    [[nodiscard]] static bool valid_assembler_identifier(std::string_view name) noexcept {
        if (name.empty() || name.size() > 4096U)
            return false;
        const auto first = static_cast<unsigned char>(name.front());
        const bool valid_first = (first >= 'a' && first <= 'z') || (first >= 'A' && first <= 'Z') ||
                                 first == '_' || first == '@' || first == '?' || first == '$';
        if (!valid_first)
            return false;
        return std::ranges::all_of(name.substr(1U), [](unsigned char character) {
            return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                   (character >= '0' && character <= '9') || character == '_' || character == '@' ||
                   character == '?' || character == '$';
        });
    }

    [[nodiscard]] static std::string safe_comment(std::string_view value) {
        std::string result;
        result.reserve(std::min<std::size_t>(value.size(), 220U));
        for (const unsigned char character : value) {
            if (result.size() >= 220U)
                break;
            if (character == '\r' || character == '\n' || character == '\0' || character < 0x20U)
                result.push_back(' ');
            else
                result.push_back(static_cast<char>(character));
        }
        return result;
    }

    [[nodiscard]] static std::string hex(std::uint64_t value) {
        std::array<char, 16U> buffer{};
        const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 16);
        return error == std::errc{} ? std::string{buffer.data(), end} : std::string{"0"};
    }

    [[nodiscard]] static std::string address_text(const core::Address& address) {
        return address.space.name() + ":0x" + hex(address.offset);
    }

    [[nodiscard]] static std::string label_for(const core::Address& address) {
        std::string space;
        for (const unsigned char character : address.space.name())
            space.push_back(((character >= 'a' && character <= 'z') ||
                             (character >= 'A' && character <= 'Z') ||
                             (character >= '0' && character <= '9') || character == '_')
                                ? static_cast<char>(character)
                                : '_');
        if (space.empty())
            space = "unknown";
        return "L_" + space + "_" + hex(address.offset);
    }

    static void write_bytes(std::ostringstream& output, std::span<const std::uint8_t> bytes) {
        constexpr std::size_t bytes_per_line{16U};
        for (std::size_t offset{}; offset < bytes.size(); offset += bytes_per_line) {
            const auto count = std::min(bytes_per_line, bytes.size() - offset);
            output << "DB ";
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    output << ',';
                const auto byte = bytes[offset + index];
                // MASM reads an A-F leading character as an identifier, not a hexadecimal literal; its H-suffixed
                // numeric form therefore needs a zero prefix for both single-digit and A-F-leading bytes.
                if (byte < 0x10U || byte >= 0xA0U)
                    output << '0';
                output << std::uppercase << std::hex << static_cast<unsigned>(byte) << 'h' << std::dec;
            }
            output << '\n';
        }
    }

    static void add_external(const ResolvedReference& reference,
                             std::map<std::string, ReferenceKind, std::less<>>& external_names,
                             std::vector<std::string>& diagnostics) {
        if (reference.kind == ReferenceKind::local_label)
            return;
        if (!valid_symbol(reference.link_name)) {
            diagnostics.push_back("Reference at " + address_text(reference.target) +
                                  " has no valid linker name; its decoded listing operand remains numeric.");
            return;
        }
        const auto assembler_link_name = assembler_name(reference.link_name);
        const auto existing = external_names.find(assembler_link_name);
        if (existing != external_names.end() && existing->second != reference.kind) {
            if (existing->second == ReferenceKind::import_pointer || reference.kind == ReferenceKind::import_pointer) {
                diagnostics.push_back("Reference " + reference.link_name +
                                      " is used as an import address and another symbol kind; emitted as QWORD data.");
                existing->second = ReferenceKind::import_pointer;
                return;
            }
            diagnostics.push_back("Reference " + reference.link_name +
                                  " is used as both code and data; emitted as a generic external data symbol.");
            existing->second = ReferenceKind::external;
            return;
        }
        external_names.try_emplace(assembler_link_name, reference.kind);
    }
};

} // namespace recode::source_materialization::masm
