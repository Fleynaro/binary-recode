// Module purpose: This module renders independently assemblable MASM companions from bounded instruction and
// initializer snapshots. Runtime owns indexed capture, symbol lookup, freshness, and publication.
export module recode.source_materialization.masm;

import std;
import recode.core.address;
import recode.core.diagnostics;

export namespace recode::source_materialization::masm {

enum class ReferenceKind : std::uint8_t { function, global, external, local_label };

/// One already-resolved project reference used for MASM declarations and readable address annotations.
struct ResolvedReference final {
    core::Address target;
    ReferenceKind kind{ReferenceKind::external};
    std::string display_name;
    /// Exact MSVC decorated linker identity. Empty references remain visible as diagnostics.
    std::string link_name;
};

/// One captured instruction boundary. Bytes are retained as the fallback for syntax not safely rewritten to MASM.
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
};

/// Initialized global definition owned by one generated implementation file.
struct Global final {
    std::string entity_id;
    std::string display_name;
    std::string msvc_link_name;
    core::Address address;
    std::uint32_t alignment{1U};
    std::vector<std::uint8_t> bytes;
    std::size_t storage_size{};
    bool zero_fill{};
    std::vector<ResolvedReference> references;
};

/// All bounded source facts needed to materialize one `.cpp` file's `.asm` companion.
struct Input final {
    std::string implementation_relative_path;
    std::vector<Function> functions;
    std::vector<Global> globals;
    std::size_t maximum_output_bytes{96U * 1024U * 1024U};
};

/// Complete MASM text and compileability diagnostics for one source file.
struct Output final {
    std::string relative_path;
    std::string content;
    std::vector<std::string> diagnostics;
    std::size_t instruction_count{};
    std::size_t global_count{};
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
        if (input.functions.empty() && input.globals.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                      "MASM input contains no function or global definitions"));

        Output output;
        auto relative_path = std::filesystem::path{input.implementation_relative_path};
        relative_path.replace_extension(".asm");
        output.relative_path = relative_path.generic_string();
        std::set<std::string, std::less<>> public_names;
        std::map<std::string, ReferenceKind, std::less<>> external_names;
        std::map<std::string, std::string, std::less<>> long_name_aliases;
        const auto register_assembler_name = [&long_name_aliases](std::string_view link_name) {
            auto name = assembler_name(link_name);
            if (name != link_name)
                long_name_aliases.try_emplace(std::string{link_name}, name);
            return name;
        };
        std::ostringstream code;
        std::ostringstream data;
        code << "; Generated MASM companion. Unresolved instruction encodings remain verbatim; runtime equivalence is not asserted.\n";
        code << ".code\n";
        for (const auto& function : input.functions) {
            if (!valid_symbol(function.msvc_link_name))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "A function definition has no valid MSVC decorated linker name: " + function.entity_id));
            const auto assembler_link_name = register_assembler_name(function.msvc_link_name);
            if (!public_names.emplace(assembler_link_name).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Multiple definitions resolve to the same MSVC decorated name: " + function.msvc_link_name));

            code << "ALIGN 16\nPUBLIC " << assembler_link_name << '\n'
                 << assembler_link_name << " PROC\n";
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
                code << label_for(instruction.address) << ":\n";
                const bool local_branch_target = instruction.branch_target &&
                    std::ranges::binary_search(instruction_addresses, *instruction.branch_target);
                const auto symbolic = symbolic_instruction(instruction, local_branch_target);
                if (symbolic.empty())
                    write_bytes(code, instruction.bytes);
                else
                    code << symbolic << '\n';
                code << "; " << safe_comment(instruction.assembly) << '\n';
                if (instruction.branch_target)
                    code << "; branch target " << label_for(*instruction.branch_target) << '\n';
                for (const auto& reference : instruction.references) {
                    code << "; " << safe_comment(reference_annotation(reference)) << '\n';
                    add_external(reference, external_names, long_name_aliases, output.diagnostics);
                }
                ++output.instruction_count;
            }
            code << assembler_link_name << " ENDP\n\n";
        }

        if (!input.globals.empty()) {
            data << ".data\n";
            for (const auto& global : input.globals) {
                if (!valid_symbol(global.msvc_link_name))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::unsupported,
                        "A global definition has no valid MSVC decorated linker name: " + global.entity_id));
                const auto assembler_link_name = register_assembler_name(global.msvc_link_name);
                if (!public_names.emplace(assembler_link_name).second)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict,
                        "Multiple definitions resolve to the same MSVC decorated name: " + global.msvc_link_name));
                if (global.alignment == 0U || global.alignment > 4096U || !std::has_single_bit(global.alignment))
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                              "A global has an invalid MASM alignment"));
                if (global.storage_size == 0U || (!global.zero_fill && global.bytes.size() != global.storage_size))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::unsupported,
                        "A global initializer is incomplete or has an unknown storage extent: " + global.entity_id));
                data << "ALIGN " << global.alignment << "\nPUBLIC " << assembler_link_name << '\n'
                     << assembler_link_name << " LABEL BYTE\n";
                if (global.zero_fill)
                    write_zero_fill(data, global.storage_size);
                else
                    write_bytes(data, global.bytes);
                data << "; " << safe_comment(global.display_name) << " at " << address_text(global.address) << '\n';
                for (const auto& reference : global.references) {
                    data << "; " << safe_comment(reference_annotation(reference)) << '\n';
                    add_external(reference, external_names, long_name_aliases, output.diagnostics);
                }
                ++output.global_count;
            }
        }

        std::ostringstream assembly;
        assembly << "; Generated companion for " << safe_comment(input.implementation_relative_path) << ".\n";
        assembly << "; Known direct references use MSVC symbols; other analyzed bytes are preserved with DB directives.\n";
        // MSVC decorated names are case-sensitive; MASM otherwise folds identifiers to uppercase.
        assembly << "OPTION CASEMAP:NONE\n";
        if (!long_name_aliases.empty()) {
            assembly << "OPTION DOTNAME\n.drectve SEGMENT INFO\n";
            for (const auto& [long_name, short_name] : long_name_aliases) {
                write_linker_alias(assembly, long_name, short_name);
                write_linker_alias(assembly, short_name, long_name);
            }
            assembly << ".drectve ENDS\n";
        }
        for (const auto& [name, kind] : external_names) {
            if (public_names.contains(name))
                continue;
            assembly << "EXTERN " << name << (kind == ReferenceKind::function ? ":PROC\n" : ":BYTE\n");
        }
        assembly << code.str();
        if (!input.globals.empty())
            assembly << data.str();
        assembly << "END\n";
        output.content = assembly.str();
        if (output.content.size() > input.maximum_output_bytes)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                      "MASM output exceeds its per-file byte budget"));
        // Diagnostics describe unresolved symbolization; those sites retain their original DB bytes, so they do
        // not introduce unresolved assembler/linker symbols and do not make the generated source unassemblable.
        output.compile_ready = true;
        return output;
    }

private:
    static constexpr std::size_t maximum_masm_identifier_bytes{240U};

    [[nodiscard]] static std::string assembler_name(std::string_view link_name) {
        if (link_name.size() <= maximum_masm_identifier_bytes)
            return std::string{link_name};

        // Stable FNV-1a keeps independent `.asm` files in one build using the same short linker-facing name.
        std::uint64_t hash{14695981039346656037ULL};
        for (const unsigned char character : link_name) {
            hash ^= character;
            hash *= 1099511628211ULL;
        }
        std::ostringstream result;
        result << "recode_masm_" << std::uppercase << std::hex << std::setfill('0') << std::setw(16) << hash;
        return result.str();
    }

    static void write_linker_alias(std::ostringstream& output, std::string_view alias, std::string_view actual) {
        constexpr std::size_t bytes_per_string{96U};
        std::string directive{" /alternatename:"};
        directive.append(alias);
        directive.push_back('=');
        directive.append(actual);
        for (std::size_t offset{}; offset < directive.size(); offset += bytes_per_string) {
            const auto count = std::min(bytes_per_string, directive.size() - offset);
            output << "DB \"" << directive.substr(offset, count) << "\"\n";
        }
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

    [[nodiscard]] static std::string symbolic_instruction(const Instruction& instruction,
                                                          bool local_branch_target) {
        auto operation = mnemonic(instruction.assembly);
        std::string normalized_mnemonic{operation};
        std::ranges::transform(normalized_mnemonic, normalized_mnemonic.begin(), [](unsigned char character) {
            return static_cast<char>(std::toupper(character));
        });
        if (local_branch_target && instruction.branch_target &&
            (normalized_mnemonic == "JMP" || normalized_mnemonic == "JMPQ" ||
             is_conditional_branch(normalized_mnemonic)))
            return normalized_mnemonic + " " + label_for(*instruction.branch_target);

        const auto function = std::ranges::find_if(instruction.references, [](const auto& reference) {
            return reference.kind == ReferenceKind::function && valid_symbol(reference.link_name);
        });
        if ((normalized_mnemonic == "CALL" || normalized_mnemonic == "CALLQ") &&
            function != instruction.references.end())
            return "CALL " + assembler_name(function->link_name);

        const auto global = std::ranges::find_if(instruction.references, [](const auto& reference) {
            return reference.kind == ReferenceKind::global && valid_symbol(reference.link_name);
        });
        if (global != instruction.references.end()) {
            const auto open = instruction.assembly.find('[');
            const auto close = open == std::string::npos ? std::string::npos : instruction.assembly.find(']', open + 1U);
            if (open != std::string::npos && close != std::string::npos) {
                const auto expression = std::string_view{instruction.assembly}.substr(open + 1U, close - open - 1U);
                if (expression.find_first_of("+-*,") == std::string_view::npos) {
                    std::string result{instruction.assembly};
                    result.replace(open + 1U, close - open - 1U, assembler_name(global->link_name));
                    return result;
                }
            }
        }
        return {};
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

    static void write_zero_fill(std::ostringstream& output, std::size_t size) {
        constexpr std::size_t maximum_dup_count{4096U};
        while (size != 0U) {
            const auto count = std::min(size, maximum_dup_count);
            output << "DB " << count << " DUP (0)\n";
            size -= count;
        }
    }

    [[nodiscard]] static std::string reference_annotation(const ResolvedReference& reference) {
        if (!reference.link_name.empty())
            return std::string{reference.display_name.empty() ? reference.link_name : reference.display_name} +
                   " => " + reference.link_name;
        return std::string{reference.display_name.empty() ? "unresolved reference" : reference.display_name} +
               " => " + address_text(reference.target);
    }

    static void add_external(const ResolvedReference& reference,
                             std::map<std::string, ReferenceKind, std::less<>>& external_names,
                             std::map<std::string, std::string, std::less<>>& long_name_aliases,
                             std::vector<std::string>& diagnostics) {
        if (reference.kind == ReferenceKind::local_label)
            return;
        if (!valid_symbol(reference.link_name)) {
            diagnostics.push_back("Reference at " + address_text(reference.target) +
                                  " has no valid MSVC decorated name; its analyzed bytes remain unchanged.");
            return;
        }
        const auto assembler_link_name = assembler_name(reference.link_name);
        if (assembler_link_name != reference.link_name)
            long_name_aliases.try_emplace(reference.link_name, assembler_link_name);
        const auto existing = external_names.find(assembler_link_name);
        if (existing != external_names.end() && existing->second != reference.kind) {
            diagnostics.push_back("Reference " + reference.link_name +
                                  " is used as both code and data; emitted as a generic external data symbol.");
            existing->second = ReferenceKind::external;
            return;
        }
        external_names.try_emplace(assembler_link_name, reference.kind);
    }
};

} // namespace recode::source_materialization::masm
