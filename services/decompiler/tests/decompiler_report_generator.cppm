// Module purpose: This module renders deterministic Markdown evidence for provider and machine-code decompiler
// integration cases. It preserves source input, ABI metadata, low and high P-Code, control flow, native provenance, and
// emitted C so behavioral changes remain reviewable through checked-in goldens.
module;

#include <gtest/gtest.h>

export module decompiler.report.generator;

import decompiler;
import recode.test_report_snapshots;
import std;

namespace recode::decompiler::report {

/// Owns the complete deterministic evidence captured for one decompiler integration fixture.
struct FunctionReport {
    /// Stable test case name used for generated and checked-in report filenames.
    std::string test_name;
    /// Human-readable description of the behavior covered by the fixture.
    std::string description;
    /// Processor context or direct-provider mode supplied to the decompiler.
    std::string decoder_context;
    /// Rendered ABI and type metadata installed before native analysis.
    std::string injected_inputs;
    /// Enumerated symbols passed through the input provider, including a callback lookup for the root symbol.
    std::string input_symbols;
    /// Symbol records available to simplify P-Code and SSA labels.
    std::vector<SymbolDescription> input_symbol_records;
    /// Numeric entry used to anchor the native function and its source input.
    std::uint64_t entry{};
    /// Complete bounded input image for machine-byte fixtures; empty for direct P-Code cases.
    std::vector<std::uint8_t> bytes;
    /// Distinguishes hand-authored Low P-Code input from machine bytes decoded by Sleigh.
    bool direct_low_pcode{};
    /// Complete native result, including normalized output and optional provenance snapshots.
    DecompilationResult result;
};

/// Formats an address as a stable sixteen-digit hexadecimal value.
[[nodiscard]] static std::string address_text(std::uint64_t address) {
    return std::format("0x{:016x}", address);
}

using VarnodeLocationKey = std::pair<std::string, std::uint64_t>;
using VarnodeLocationLabels = std::map<VarnodeLocationKey, std::string>;

/// Identifies native-analysis locations whose numeric offsets are process addresses rather than binary facts.
[[nodiscard]] static bool is_native_object_location(const VarnodeProvenance& varnode) {
    constexpr std::uint64_t lowest_process_address = 0x10000000000ULL;
    constexpr std::uint64_t highest_process_address = 0x800000000000ULL;
    return varnode.space == "fspec" || varnode.space == "iop" ||
           (varnode.space == "const" && varnode.offset >= lowest_process_address &&
            varnode.offset < highest_process_address);
}

/// Assigns stable labels to process-owned Varnode addresses in creation order.
[[nodiscard]] static VarnodeLocationLabels
build_varnode_location_labels(const std::vector<const VarnodeProvenance*>& varnodes) {
    VarnodeLocationLabels labels;
    std::size_t next_label = 1U;
    for (const auto* varnode : varnodes) {
        if (!is_native_object_location(*varnode))
            continue;
        const VarnodeLocationKey key{varnode->space, varnode->offset};
        if (!labels.contains(key))
            labels.emplace(key, "native_object_" + std::to_string(next_label++));
    }
    return labels;
}

/// Returns either an exact binary-relevant offset or a stable process-object label for one Varnode.
[[nodiscard]] static std::string stable_varnode_location(const VarnodeProvenance& varnode,
                                                         const VarnodeLocationLabels& labels) {
    const VarnodeLocationKey key{varnode.space, varnode.offset};
    const auto label = labels.find(key);
    return varnode.space + ":" + (label == labels.end() ? address_text(varnode.offset) : label->second);
}

/// Replaces every copy of one textual Varnode location with its process-stable label.
static void replace_all(std::string& text, std::string_view original, std::string_view replacement) {
    if (original.empty())
        return;
    std::size_t position{};
    while ((position = text.find(original, position)) != std::string::npos) {
        text.replace(position, original.size(), replacement);
        position += replacement.size();
    }
}

/// Canonicalizes native object pointers and orders the native's unordered text dump for reproducible review.
[[nodiscard]] static std::string canonical_native_listing(std::string_view listing,
                                                          const VarnodeLocationLabels& labels) {
    std::string result(listing);
    for (const auto& [key, stable_label] : labels) {
        replace_all(result, address_text(key.second), stable_label);
        replace_all(result, "0x" + std::format("{:x}", key.second), stable_label);
    }

    constexpr std::string_view internal_address_marker = "internal=";
    constexpr std::string_view stable_internal_address = "<native-object-address>";
    std::size_t search_position{};
    while ((search_position = result.find(internal_address_marker, search_position)) != std::string::npos) {
        const std::size_t value_start = search_position + internal_address_marker.size();
        std::size_t value_end = value_start;
        while (value_end < result.size() && std::isxdigit(static_cast<unsigned char>(result[value_end])))
            ++value_end;
        if (value_end == value_start) {
            search_position = value_start;
            continue;
        }
        result.replace(value_start, value_end - value_start, stable_internal_address);
        search_position = value_start + stable_internal_address.size();
    }

    const bool has_trailing_newline = result.ends_with('\n');
    std::vector<std::string> lines;
    std::istringstream listing_lines(result);
    std::string line;
    while (std::getline(listing_lines, line))
        lines.push_back(std::move(line));
    std::ranges::sort(lines);
    std::ostringstream ordered;
    for (const auto& listing_line : lines)
        ordered << listing_line << '\n';
    std::string normalized = ordered.str();
    if (!has_trailing_newline && !normalized.empty())
        normalized.pop_back();
    return normalized;
}

/// Formats one provider storage location with its address space and byte width.
[[nodiscard]] static std::string storage_text(const Storage& storage) {
    return std::format("{}:{}:{}", storage.space.name(), address_text(storage.offset), storage.size);
}

/// Escapes a value for safe use inside a Markdown table cell.
[[nodiscard]] static std::string markdown_cell(std::string_view value) {
    std::string result;
    result.reserve(value.size());
    for (const char character : value) {
        if (character == '|')
            result += "\\|";
        else if (character == '\n' || character == '\r')
            result.push_back(' ');
        else
            result.push_back(character);
    }
    return result;
}

/// Escapes a compact label for a Mermaid node while preserving readable line breaks.
[[nodiscard]] static std::string mermaid_label(std::string_view value) {
    std::string result;
    result.reserve(value.size());
    for (const char character : value) {
        if (character == '"')
            result += "&quot;";
        else if (character == '&')
            result += "&amp;";
        else if (character == '<')
            result += "&lt;";
        else if (character == '>')
            result += "&gt;";
        else if (character == '\n' || character == '\r')
            result += "<br/>";
        else
            result.push_back(character);
    }
    return result;
}

/// Selects a Markdown code fence longer than every backtick run in the content.
[[nodiscard]] static std::string code_fence(std::string_view content) {
    std::size_t longest_run{};
    std::size_t current_run{};
    for (const char character : content) {
        if (character == '`') {
            ++current_run;
            longest_run = std::max(longest_run, current_run);
        } else {
            current_run = 0;
        }
    }
    return std::string(std::max<std::size_t>(3U, longest_run + 1U), '`');
}

/// Writes one fenced Markdown block without changing the artifact text.
static void write_code_block(std::ostream& output, std::string_view language, std::string_view content) {
    const std::string fence = code_fence(content);
    output << fence << language << '\n' << content;
    if (content.empty() || content.back() != '\n')
        output << '\n';
    output << fence << "\n\n";
}

/// Converts native type categories into stable user-facing names.
[[nodiscard]] static std::string_view type_kind_text(TypeKind kind) {
    switch (kind) {
        case TypeKind::void_type:
            return "void";
        case TypeKind::unknown:
            return "unknown-width";
        case TypeKind::boolean:
            return "boolean";
        case TypeKind::signed_integer:
            return "signed integer";
        case TypeKind::unsigned_integer:
            return "unsigned integer";
        case TypeKind::floating_point:
            return "floating point";
        case TypeKind::unicode_character:
            return "Unicode character";
        case TypeKind::pointer:
            return "pointer";
        case TypeKind::array:
            return "array";
        case TypeKind::structure:
            return "structure";
        case TypeKind::union_type:
            return "union";
        case TypeKind::typedef_type:
            return "typedef";
        case TypeKind::enumeration:
            return "enumeration";
    }
    return "unclassified";
}

/// Adds a type name and its referenced element or field types to a deterministic work list.
static void queue_type_name(std::string_view type_name, std::set<std::string>& seen,
                            std::vector<std::string>& pending) {
    if (type_name.empty() || !seen.insert(std::string(type_name)).second)
        return;
    pending.emplace_back(type_name);
}

/// Formats return and parameter ABI facts supplied for one function.
[[nodiscard]] static std::string prototype_text(const PrototypeDescription& prototype) {
    std::string result = prototype.return_type + " " + prototype.calling_convention + " (";
    for (std::size_t index = 0; index < prototype.parameters.size(); ++index) {
        if (index != 0)
            result += ", ";
        const auto& parameter = prototype.parameters[index];
        result += parameter.type_name + " " + parameter.name;
        if (parameter.storage)
            result += " @ " + storage_text(*parameter.storage);
        for (const auto& piece : parameter.storage_pieces)
            result += " @ piece " + storage_text(piece);
    }
    result += ")";
    if (prototype.return_storage)
        result += " в†’ " + storage_text(*prototype.return_storage);
    for (const auto& piece : prototype.return_storage_pieces)
        result += " в†’ piece " + storage_text(piece);
    if (prototype.hidden_return_storage)
        result += " [hidden return @ " + storage_text(*prototype.hidden_return_storage) + "]";
    if (prototype.no_return)
        result += " [no-return]";
    if (prototype.inline_function)
        result += " [inline]";
    if (prototype.call_fixup)
        result += " [fixup=" + *prototype.call_fixup + "]";
    return result;
}

/// Formats explicit parameter, local-variable, and reachable type metadata supplied to the decompiler.
[[nodiscard]] static std::string describe_injected_inputs(const ProviderContext& providers, std::uint64_t entry) {
    std::ostringstream output;
    std::set<std::string> type_names;
    std::vector<std::string> pending_types;
    if (providers.prototypes) {
        const auto prototype = providers.prototypes->prototype_at(entry);
        if (prototype) {
            output << "### Function prototype\n\n"
                   << "| Role | Type and ABI details |\n| --- | --- |\n"
                   << "| Return | " << markdown_cell(prototype->return_type) << " |\n"
                   << "| Calling convention | " << markdown_cell(prototype->calling_convention) << " |\n"
                   << "| Full prototype | " << markdown_cell(prototype_text(*prototype)) << " |\n\n"
                   << "| Parameter | Injected type | Storage |\n| --- | --- | --- |\n";
            queue_type_name(prototype->return_type, type_names, pending_types);
            for (const auto& parameter : prototype->parameters) {
                output << "| " << markdown_cell(parameter.name) << " | " << markdown_cell(parameter.type_name) << " | ";
                if (parameter.storage)
                    output << '`' << markdown_cell(storage_text(*parameter.storage)) << '`';
                else
                    output << "_ABI assigned by compiler specification_";
                for (const auto& piece : parameter.storage_pieces)
                    output << "<br/>`" << markdown_cell(storage_text(piece)) << '`';
                output << " |\n";
                queue_type_name(parameter.type_name, type_names, pending_types);
            }
            output << '\n';
        } else {
            output << "### Function prototype\n\n_No prototype was injected; the native engine inferred the function "
                      "signature._\n\n";
        }
    } else {
        output << "### Function prototype\n\n_No prototype provider was attached._\n\n";
    }

    const std::vector<VariableDescription> variables =
        providers.variables ? providers.variables->variables_at(entry) : std::vector<VariableDescription>{};
    output << "### Explicit local-variable inputs\n\n"
           << "| Variable | Injected type | Storage | Identity | Isolated |\n"
           << "| --- | --- | --- | --- | --- |\n";
    if (variables.empty()) {
        output << "| _none_ |  |  |  |  |\n\n";
    } else {
        for (const auto& variable : variables) {
            output << "| " << markdown_cell(variable.name) << " | " << markdown_cell(variable.type_name) << " | `"
                   << markdown_cell(storage_text(variable.storage)) << "` | " << variable.identity << " | "
                   << (variable.isolated ? "yes" : "no") << " |\n";
            queue_type_name(variable.type_name, type_names, pending_types);
        }
        output << '\n';
    }

    output << "### Reachable injected type definitions\n\n"
           << "The table expands types referenced by the injected prototype and local-variable records.\n\n"
           << "| Type | Size | Category | signed_value (provider) | Definition / members |\n"
           << "| --- | ---: | --- | --- | --- |\n";
    std::vector<TypeDescription> resolved_types;
    for (std::size_t index = 0; index < pending_types.size(); ++index) {
        if (!providers.types)
            break;
        const auto description = providers.types->type_named(pending_types[index]);
        if (!description)
            continue;
        resolved_types.push_back(*description);
        queue_type_name(description->element_type, type_names, pending_types);
        for (const auto& field : description->fields)
            queue_type_name(field.type_name, type_names, pending_types);
        for (const auto& bitfield : description->bitfields)
            queue_type_name(bitfield.type_name, type_names, pending_types);
    }
    if (resolved_types.empty() && type_names.empty()) {
        output << "| _none_ |  |  |  |  |\n";
    } else {
        std::ranges::sort(resolved_types, {}, &TypeDescription::name);
        std::set<std::string> resolved_names;
        for (const auto& description : resolved_types) {
            resolved_names.insert(description.name);
            std::string details = description.declaration;
            if (!description.element_type.empty())
                details += std::format("{}Element type: {}", details.empty() ? "" : "<br/>", description.element_type);
            if (description.element_count != 0)
                details +=
                    std::format("{}Element count: {}", details.empty() ? "" : "<br/>", description.element_count);
            for (const auto& field : description.fields)
                details += std::format("{}{} @ +0x{:x}; ", details.empty() ? "" : "<br/>", field.name, field.offset) +
                           field.type_name;
            for (const auto& bitfield : description.bitfields)
                details += std::format("{}{}: {} bits ({})", details.empty() ? "" : "<br/>", bitfield.name,
                                       bitfield.bit_count, bitfield.type_name);
            for (const auto& value : description.enum_values)
                details += std::format("{}{} = {}", details.empty() ? "" : "<br/>", value.name, value.value);
            if (details.empty())
                details = "_no additional definition_";
            output << "| " << markdown_cell(description.name) << " | " << description.size << " bytes | "
                   << type_kind_text(description.kind) << " | " << (description.signed_value ? "true" : "false")
                   << " | " << markdown_cell(details) << " |\n";
        }
        for (const auto& type_name : type_names) {
            if (!resolved_names.contains(type_name))
                output << "| " << markdown_cell(type_name)
                       << " | _description unavailable_ | _unclassified_ |  | _Type provider returned no matching "
                          "record._ |\n";
        }
    }
    output << '\n';
    return output.str();
}

/// Describes a single basic block derived from the instruction-level flow metadata.
struct BasicBlock {
    std::size_t id{};
    std::size_t first_instruction{};
    std::size_t last_instruction{};
    std::vector<std::pair<std::size_t, std::string>> successors;
};

/// Returns true when the instruction ends a basic block in the report CFG.
[[nodiscard]] static bool ends_basic_block(const Instruction& instruction) {
    using recode::core::FlowKind;
    return instruction.flow.terminal || instruction.flow.kind == FlowKind::branch ||
           instruction.flow.kind == FlowKind::conditional_branch ||
           instruction.flow.kind == FlowKind::indirect_branch || instruction.flow.kind == FlowKind::return_op;
}

/// Builds stable basic-block boundaries and successor edges from SLEIGH flow facts.
[[nodiscard]] static std::vector<BasicBlock> build_cfg(const std::vector<Instruction>& instructions) {
    if (instructions.empty())
        return {};
    std::set<std::size_t> leaders{0U};
    std::unordered_map<std::uint64_t, std::size_t> instruction_indexes;
    for (std::size_t index = 0; index < instructions.size(); ++index)
        instruction_indexes.emplace(instructions[index].address, index);
    for (std::size_t index = 0; index < instructions.size(); ++index) {
        const auto& instruction = instructions[index];
        const bool has_direct_branch = instruction.flow.kind == recode::core::FlowKind::branch ||
                                       instruction.flow.kind == recode::core::FlowKind::conditional_branch;
        if (has_direct_branch && instruction.flow.target) {
            const auto target = instruction_indexes.find(instruction.flow.target->offset);
            if (target != instruction_indexes.end())
                leaders.insert(target->second);
        }
        if (ends_basic_block(instruction) && index + 1U < instructions.size())
            leaders.insert(index + 1U);
    }

    std::vector<std::size_t> starts(leaders.begin(), leaders.end());
    std::vector<BasicBlock> blocks;
    blocks.reserve(starts.size());
    for (std::size_t index = 0; index < starts.size(); ++index) {
        const std::size_t end = index + 1U < starts.size() ? starts[index + 1U] - 1U : instructions.size() - 1U;
        blocks.push_back(BasicBlock{index, starts[index], end, {}});
    }
    std::unordered_map<std::size_t, std::size_t> block_by_instruction;
    std::unordered_map<std::uint64_t, std::size_t> block_by_address;
    for (const auto& block : blocks) {
        for (std::size_t index = block.first_instruction; index <= block.last_instruction; ++index) {
            block_by_instruction.emplace(index, block.id);
            block_by_address.emplace(instructions[index].address, block.id);
        }
    }
    for (auto& block : blocks) {
        const std::size_t end = block.last_instruction;
        const auto& instruction = instructions[end];
        using recode::core::FlowKind;
        if (instruction.flow.target &&
            (instruction.flow.kind == FlowKind::branch || instruction.flow.kind == FlowKind::conditional_branch)) {
            const auto target = block_by_address.find(instruction.flow.target->offset);
            if (target != block_by_address.end())
                block.successors.emplace_back(target->second, "taken");
        }
        const bool has_branch_target =
            instruction.flow.target.has_value() &&
            (instruction.flow.kind == FlowKind::branch || instruction.flow.kind == FlowKind::conditional_branch);
        if (instruction.flow.has_fallthrough && end + 1U < instructions.size()) {
            const auto next = block_by_instruction.find(end + 1U);
            if (next != block_by_instruction.end())
                block.successors.emplace_back(next->second, instruction.flow.kind == FlowKind::conditional_branch
                                                                ? "fall-through"
                                                                : (has_branch_target ? "" : "next"));
        }
        block.successors.erase(std::unique(block.successors.begin(), block.successors.end()), block.successors.end());
    }
    return blocks;
}

/// Returns the terminal instruction text that identifies a basic block's outgoing behavior.
[[nodiscard]] static std::string block_terminator(const BasicBlock& block,
                                                  const std::vector<Instruction>& instructions) {
    const auto& instruction = instructions[block.last_instruction];
    return instruction.mnemonic + (instruction.assembly.empty() ? "" : " " + instruction.assembly);
}

/// Returns the hexadecimal bytes belonging to one decoded instruction.
[[nodiscard]] static std::string instruction_bytes(const Instruction& instruction) {
    std::string result;
    for (std::size_t index = 0; index < instruction.bytes.size(); ++index) {
        if (index != 0)
            result.push_back(' ');
        result += std::format("{:02x}", instruction.bytes[index]);
    }
    return result;
}

/// Returns one code-flow classification for an instruction row.
[[nodiscard]] static std::string flow_text(const Instruction& instruction) {
    using recode::core::FlowKind;
    std::string result;
    switch (instruction.flow.kind) {
        case FlowKind::none:
            result = "sequential";
            break;
        case FlowKind::branch:
            result = "branch";
            break;
        case FlowKind::conditional_branch:
            result = "conditional branch";
            break;
        case FlowKind::conditional_call:
            result = "conditional call";
            break;
        case FlowKind::call:
            result = "call";
            break;
        case FlowKind::indirect_branch:
            result = "indirect branch";
            break;
        case FlowKind::indirect_call:
            result = "indirect call";
            break;
        case FlowKind::return_op:
            result = "return";
            break;
    }
    if (instruction.flow.target &&
        (instruction.flow.kind == FlowKind::branch || instruction.flow.kind == FlowKind::conditional_branch ||
         instruction.flow.kind == FlowKind::call || instruction.flow.kind == FlowKind::conditional_call))
        result += " в†’ " + address_text(instruction.flow.target->offset);
    else if (instruction.flow.kind == FlowKind::indirect_branch || instruction.flow.kind == FlowKind::indirect_call)
        result += " (target unresolved)";
    if (instruction.flow.terminal)
        result += "; terminal";
    return result;
}

/// Writes only the exact input byte image, grouped into readable sixteen-byte lines.
static void write_hex_input(std::ostream& output, const FunctionReport& report) {
    if (report.result.raw_instructions.empty()) {
        output << "_No decoded instructions were produced._\n\n";
        return;
    }
    output << "```text\n";
    for (std::size_t offset = 0; offset < report.bytes.size(); offset += 16U) {
        const std::size_t end = std::min(report.bytes.size(), offset + 16U);
        for (std::size_t index = offset; index < end; ++index) {
            if (index != offset)
                output << ' ';
            output << std::format("{:02x}", static_cast<unsigned int>(report.bytes[index]));
        }
        output << '\n';
    }
    output << "```\n\n";
}

/// Formats numeric values without the confusing address-width zero padding used in native diagnostic dumps.
[[nodiscard]] static std::string compact_hex(std::uint64_t value) {
    return std::format("0x{:x}", value);
}

/// Holds readable aliases while one function's Low-P-Code and SSA labels are rendered.
struct PcodeFormatContext {
    std::map<std::uint64_t, std::string> symbols;
    std::map<std::uint64_t, std::string> functions;
    std::map<std::uint64_t, std::string> unique_values;
    bool use_x64_register_names{true};

    [[nodiscard]] std::string symbol_name(std::uint64_t address) const {
        const auto found = symbols.find(address);
        return found == symbols.end() ? std::string{} : found->second;
    }

    [[nodiscard]] std::string function_name(std::uint64_t address) const {
        const auto found = functions.find(address);
        return found == functions.end() ? std::string{} : found->second;
    }

    [[nodiscard]] std::string unique_name(std::uint64_t offset) {
        const auto [found, inserted] = unique_values.try_emplace(offset, "unique_" + std::to_string(unique_values.size() + 1U));
        static_cast<void>(inserted);
        return found->second;
    }
};

/// Resolves the general-purpose x86-64 register file, common aliases, flags, and XMM rows.
[[nodiscard]] static std::optional<std::string> x64_register_name(const Storage& storage) {
    if (storage.space.name() != "register")
        return std::nullopt;

    static constexpr std::array<std::pair<std::string_view, std::uint64_t>, 16> general_registers{{
        {"RAX", 0x00}, {"RCX", 0x08}, {"RDX", 0x10}, {"RBX", 0x18},
        {"RSP", 0x20}, {"RBP", 0x28}, {"RSI", 0x30}, {"RDI", 0x38},
        {"R8", 0x80}, {"R9", 0x88}, {"R10", 0x90}, {"R11", 0x98},
        {"R12", 0xa0}, {"R13", 0xa8}, {"R14", 0xb0}, {"R15", 0xb8},
    }};
    for (std::size_t index = 0; index < general_registers.size(); ++index) {
        const auto [name, base] = general_registers[index];
        if (storage.offset != base && !(storage.size == 1U && index < 4U && storage.offset == base + 1U))
            continue;
        if (storage.size == 1U) {
            if (storage.offset == base + 1U)
                return std::string(std::array<std::string_view, 4>{"AH", "CH", "DH", "BH"}[index]);
            if (index < 4U)
                return std::string(std::array<std::string_view, 4>{"AL", "CL", "DL", "BL"}[index]);
            if (index < 8U)
                return std::string(std::array<std::string_view, 4>{"SPL", "BPL", "SIL", "DIL"}[index - 4U]);
            return std::string(name) + "B";
        }
        if (storage.offset != base)
            return std::nullopt;
        if (storage.size == 2U) {
            if (index < 4U)
                return std::string(std::array<std::string_view, 4>{"AX", "CX", "DX", "BX"}[index]);
            return std::string(name) + "W";
        }
        if (storage.size == 4U) {
            if (index < 8U)
                return std::string(
                    std::array<std::string_view, 8>{"EAX", "ECX", "EDX", "EBX", "ESP", "EBP", "ESI", "EDI"}[
                        index]);
            return std::string(name) + "D";
        }
        if (storage.size == 8U)
            return std::string(name);
    }

    if (storage.size == 1U) {
        static const std::map<std::uint64_t, std::string_view> flags{{0x200, "CF"}, {0x202, "PF"},
                                                                     {0x204, "AF"}, {0x206, "ZF"},
                                                                     {0x207, "SF"}, {0x20a, "DF"},
                                                                     {0x20b, "OF"}};
        const auto flag = flags.find(storage.offset);
        if (flag != flags.end())
            return std::string(flag->second);
    }
    if (storage.offset == 0x100U && storage.size == 8U)
        return "RIP";
    if (storage.offset == 0x118U && storage.size == 8U)
        return "GS_OFFSET";
    if (storage.offset == 0x1094U && storage.size == 4U)
        return "MXCSR";

    if (storage.offset >= 0x1200U && storage.offset <= 0x15c0U && (storage.offset - 0x1200U) % 0x40U == 0U) {
        const std::uint64_t index = (storage.offset - 0x1200U) / 0x40U;
        if (storage.size == 16U)
            return "XMM" + std::to_string(index);
        if (storage.size == 8U && index < 4U)
            return "XMM" + std::to_string(index) + "_Qa";
        return "XMM" + std::to_string(index) + "_low" + std::to_string(storage.size * 8U);
    }
    return std::nullopt;
}

/// Renders one input or output varnode using registers, symbols, and stable scratch names where available.
[[nodiscard]] static std::string format_pcode_storage(const Storage& storage, PcodeFormatContext& context) {
    const std::string space = storage.space.name();
    if (space == "const") {
        const std::string symbol = context.symbol_name(storage.offset);
        const std::string value = symbol.empty() ? compact_hex(storage.offset) : symbol;
        return value + ":" + std::to_string(storage.size);
    }
    if (space == "unique")
        return context.unique_name(storage.offset) + ":" + std::to_string(storage.size);
    if (context.use_x64_register_names) {
        if (const auto name = x64_register_name(storage))
            return *name;
    }
    if (space == "ram") {
        const std::string symbol = context.symbol_name(storage.offset);
        return symbol.empty() ? "ram_" + compact_hex(storage.offset) + ":" + std::to_string(storage.size) : symbol;
    }
    return space + "_" + compact_hex(storage.offset) + ":" + std::to_string(storage.size);
}

/// Uses code-location labels for branch destinations instead of presenting them as data-memory addresses.
[[nodiscard]] static std::string format_branch_target(const Storage& storage, PcodeFormatContext& context) {
    const std::string space = storage.space.name();
    if (space != "ram" && space != "program")
        return format_pcode_storage(storage, context);
    const std::string symbol = context.symbol_name(storage.offset);
    if (!symbol.empty())
        return symbol;
    return "loc_" + compact_hex(storage.offset);
}

/// Formats one canonical Low-P-Code operation without native sequence and address decorations.
[[nodiscard]] static std::string format_low_pcode_operation(const PcodeOperation& operation,
                                                            const Instruction& instruction,
                                                            PcodeFormatContext& context) {
    std::ostringstream output;
    if (operation.output)
        output << format_pcode_storage(*operation.output, context) << " = ";
    const std::string opcode(recode::core::pcode_opcode_name(operation.opcode));
    const bool is_call = operation.opcode == recode::core::PcodeOpcode::call ||
                         operation.opcode == recode::core::PcodeOpcode::call_ind;
    std::string call_target_name;
    if (is_call && !operation.inputs.empty()) {
        call_target_name = operation.opcode == recode::core::PcodeOpcode::call
                               ? context.function_name(operation.inputs.front().offset)
                               : context.symbol_name(operation.inputs.front().offset);
        if (call_target_name.empty() && instruction.flow.target)
            call_target_name = context.function_name(instruction.flow.target->offset);
    }
    output << opcode;
    if (operation.memory_space)
        output << '<' << operation.memory_space->name() << '>';
    output << '(';
    for (std::size_t index = 0; index < operation.inputs.size(); ++index) {
        if (index != 0U)
            output << ", ";
        const bool is_branch_target = index == 0U && !operation.inputs.empty() &&
                                      (operation.opcode == recode::core::PcodeOpcode::branch ||
                                       operation.opcode == recode::core::PcodeOpcode::cbranch);
        output << (is_branch_target ? format_branch_target(operation.inputs[index], context)
                                    : format_pcode_storage(operation.inputs[index], context));
    }
    output << ')';
    if (!call_target_name.empty() && operation.opcode == recode::core::PcodeOpcode::call_ind)
        output << " /* " << (context.function_name(instruction.flow.target ? instruction.flow.target->offset
                                                                          : operation.inputs.front().offset)
                                  .empty()
                              ? "indirect via "
                              : "resolves to ")
               << call_target_name << " */";
    return output.str();
}

/// Adds call names recovered by the C printer to the provider aliases when no input function symbol exists.
static void add_native_call_names(PcodeFormatContext& context, const DecompilationResult& result) {
    std::unordered_map<std::uint64_t, std::string> function_names_by_operation;
    std::size_t search{};
    while ((search = result.clang_markup.find("<funcname", search)) != std::string::npos) {
        const std::size_t tag_end = result.clang_markup.find('>', search);
        const std::size_t close_tag = tag_end == std::string::npos
                                          ? std::string::npos
                                          : result.clang_markup.find("</funcname>", tag_end + 1U);
        if (tag_end == std::string::npos || close_tag == std::string::npos) {
            search += std::string_view{"<funcname"}.size();
            continue;
        }
        const std::string_view tag{result.clang_markup.data() + search, tag_end - search + 1U};
        constexpr std::string_view opref_attribute{"opref=\""};
        const std::size_t opref = tag.find(opref_attribute);
        if (opref != std::string_view::npos) {
            const std::size_t value_start = opref + opref_attribute.size();
            const std::size_t value_end = tag.find('"', value_start);
            if (value_end != std::string_view::npos) {
                try {
                    const std::uint64_t sequence =
                        std::stoull(std::string(tag.substr(value_start, value_end - value_start)), nullptr, 0);
                    const std::string name{result.clang_markup.substr(tag_end + 1U, close_tag - tag_end - 1U)};
                    if (!name.empty())
                        function_names_by_operation.try_emplace(sequence, name);
                } catch (const std::exception&) {
                    // Ignore malformed optional markup metadata; native provenance still supplies stable addresses.
                }
            }
        }
        search = close_tag + std::string_view{"</funcname>"}.size();
    }

    for (const Instruction& instruction : result.raw_instructions) {
        for (const PcodeOperation& operation : instruction.pcode) {
            const bool is_call = operation.opcode == recode::core::PcodeOpcode::call ||
                                 operation.opcode == recode::core::PcodeOpcode::call_ind;
            if (!is_call || operation.inputs.empty())
                continue;
            const auto native_operation = std::ranges::find_if(
                result.pcode_provenance, [&](const PcodeOpProvenance& candidate) {
                    return candidate.address == instruction.address &&
                           std::ranges::equal(candidate.opcode, recode::core::pcode_opcode_name(operation.opcode),
                                              [](char left, char right) {
                                                  return std::tolower(static_cast<unsigned char>(left)) ==
                                                         std::tolower(static_cast<unsigned char>(right));
                                              });
                });
            if (native_operation == result.pcode_provenance.end())
                continue;
            if (native_operation->call_target_address) {
                const auto name = function_names_by_operation.find(native_operation->sequence);
                if (name != function_names_by_operation.end()) {
                    context.functions.try_emplace(*native_operation->call_target_address, name->second);
                    context.symbols.try_emplace(*native_operation->call_target_address, name->second);
                    if (operation.opcode == recode::core::PcodeOpcode::call) {
                        context.functions.try_emplace(operation.inputs.front().offset, name->second);
                        context.symbols.try_emplace(operation.inputs.front().offset, name->second);
                    }
                }
            }
            for (const ClangMarkupNodeProvenance& node : result.clang_nodes) {
                if (node.element != "funcname" || node.content.empty())
                    continue;
                const bool same_operation = node.primary_operation_ref == native_operation->sequence ||
                                            std::ranges::find(node.operation_refs, native_operation->sequence) !=
                                                node.operation_refs.end();
                const bool listed_by_operation = std::ranges::find(native_operation->clang_node_ids, node.id) !=
                                                 native_operation->clang_node_ids.end();
                if (!same_operation && !listed_by_operation)
                    continue;
                const std::uint64_t target = native_operation->call_target_address.value_or(
                    operation.inputs.front().offset);
                context.functions.try_emplace(target, node.content);
                context.symbols.try_emplace(target, node.content);
                break;
            }
        }
    }
}

/// Writes the complete SLEIGH instruction listing and its byte, length, p-code, and flow facts.
static void write_assembly_listing(std::ostream& output, const std::vector<Instruction>& instructions) {
    output << "### SLEIGH assembly listing\n\n"
           << "| Address | Length | Bytes | Instruction | Low P-Code ops | Flow |\n"
           << "| --- | ---: | --- | --- | ---: | --- |\n";
    for (const auto& instruction : instructions) {
        output << "| `" << address_text(instruction.address) << "` | " << instruction.length << " | `"
               << instruction_bytes(instruction) << "` | `" << markdown_cell(instruction.mnemonic)
               << (instruction.assembly.empty() ? "" : " " + markdown_cell(instruction.assembly)) << "` | "
               << instruction.pcode.size() << " | " << markdown_cell(flow_text(instruction)) << " |\n";
    }
    output << '\n';
}

/// Writes each supplied provider operation in a compact destination/opcode/inputs form.
/// @param output Markdown stream receiving the direct operation listing.
/// @param instructions Provider instruction records that carry the hand-authored P-Code.
static void write_direct_low_pcode_listing(std::ostream& output, const std::vector<Instruction>& instructions,
                                           PcodeFormatContext& context) {
    output << "### Direct Low P-Code listing\n\n"
           << "Each record below is submitted as canonical domain P-Code; no processor decoder translates it.\n\n";
    for (const Instruction& instruction : instructions) {
        output << "#### Source address `" << address_text(instruction.address) << "`\n\n```text\n";
        for (const PcodeOperation& operation : instruction.pcode)
            output << format_low_pcode_operation(operation, instruction, context) << '\n';
        output << "```\n\n";
    }
}

/// Writes SLEIGH assembly and its readable native Low P-Code together, one expandable instruction at a time.
static void write_instruction_low_pcode(std::ostream& output, const FunctionReport& report) {
    const auto& instructions = report.result.raw_instructions;
    PcodeFormatContext context;
    context.use_x64_register_names = !report.direct_low_pcode;
    for (const SymbolDescription& symbol : report.input_symbol_records) {
        const std::string name = symbol.namespace_name.empty() ? symbol.name
                                                               : symbol.namespace_name + "::" + symbol.name;
        context.symbols.try_emplace(symbol.address, name);
        if (symbol.kind == SymbolKind::function)
            context.functions.try_emplace(symbol.address, name);
    }
    add_native_call_names(context, report.result);
    if (report.direct_low_pcode) {
        output << "No machine bytes or decoded ASM were supplied; the direct provider operations are shown as input.\n\n";
        write_direct_low_pcode_listing(output, instructions, context);
        return;
    }

    for (const Instruction& instruction : instructions) {
        const std::string assembly = instruction.mnemonic +
                                     (instruction.assembly.empty() ? "" : " " + instruction.assembly);
        const std::size_t operation_count = instruction.pcode.size();
        output << "<details>\n<summary><code>" << address_text(instruction.address) << "</code> &nbsp; <code>"
               << markdown_cell(assembly) << "</code> &nbsp; &middot; &nbsp; " << operation_count
               << " Low P-Code ops</summary>\n\n";
        if (operation_count == 0U) {
            output << "_No Low P-Code operations were materialized for this instruction._\n\n";
        } else {
            output << "```text\n";
            for (const PcodeOperation& operation : instruction.pcode)
                output << format_low_pcode_operation(operation, instruction, context) << '\n';
            output << "```\n\n";
        }
        output << "</details>\n\n";
    }
}

/// Writes the Mermaid control-flow diagram and the complete per-block successor table.
/// @param output Markdown stream receiving the graph and successor table.
/// @param instructions Ordered decoder/provider records used to construct basic blocks.
/// @param native_control_flow Native engine control-flow listing captured for the function.
/// @param direct_low_pcode Whether the records came directly from a P-Code provider rather than Sleigh.
static void write_cfg(std::ostream& output, const std::vector<Instruction>& instructions,
                      const std::string& native_control_flow, bool direct_low_pcode) {
    const auto blocks = build_cfg(instructions);
    output
        << "### Control-flow graph\n\n"
        << (direct_low_pcode
                ? "The diagram groups direct Low P-Code source records into basic blocks and uses supplied flow facts. "
                  "Calls remain instruction-level facts; unresolved indirect branches are called out in the block "
                  "table.\n\n"
                : "The diagram groups the SLEIGH instruction stream into basic blocks and uses decoded direct branch "
                  "targets. Calls remain instruction-level facts; unresolved indirect branches are called out in the "
                  "block table.\n\n")
        << "```mermaid\nflowchart TD\n";
    for (const auto& block : blocks) {
        const auto& first = instructions[block.first_instruction];
        const auto& last = instructions[block.last_instruction];
        const std::string label =
            std::format("B{} В· {}вЂ“{} В· {} instructions<br/>{}", block.id, address_text(first.address),
                        address_text(last.address + last.length - 1U),
                        block.last_instruction - block.first_instruction + 1U, block_terminator(block, instructions));
        output << "  bb_" << block.id << "[\"" << mermaid_label(label) << "\"]\n";
    }
    for (const auto& block : blocks) {
        for (const auto& [target, label] : block.successors) {
            output << "  bb_" << block.id << " -->";
            if (!label.empty())
                output << '|' << mermaid_label(label) << '|';
            output << " bb_" << target << '\n';
        }
    }
    output << "  classDef basic fill:#e8f1ff,stroke:#315a8a,color:#172b4d\n"
           << "  classDef exit fill:#e9f7ef,stroke:#2e7d52,color:#153b2b\n";
    for (const auto& block : blocks)
        output << "  class bb_" << block.id << " basic\n";
    output << "```\n\n"
           << "| Block | Address range | Instructions | Terminator | Successors |\n"
           << "| ---: | --- | ---: | --- | --- |\n";
    for (const auto& block : blocks) {
        const auto& first = instructions[block.first_instruction];
        const auto& last = instructions[block.last_instruction];
        std::string successors;
        for (const auto& [target, label] : block.successors) {
            if (!successors.empty())
                successors += ", ";
            successors += std::format("B{}{}", target, label.empty() ? "" : " (" + label + ")");
        }
        if (successors.empty() && last.flow.target &&
            (last.flow.kind == recode::core::FlowKind::branch ||
             last.flow.kind == recode::core::FlowKind::conditional_branch))
            successors = "_external target_ `" + address_text(last.flow.target->offset) + "`";
        if (successors.empty() && !last.flow.has_fallthrough &&
            last.flow.kind == recode::core::FlowKind::indirect_branch)
            successors = "_indirect target unresolved_";
        if (successors.empty())
            successors = "_none / function exit_";
        output << "| B" << block.id << " | `" << address_text(first.address) << "вЂ“"
               << address_text(last.address + last.length - 1U) << "` | "
               << block.last_instruction - block.first_instruction + 1U << " | `"
               << markdown_cell(block_terminator(block, instructions)) << "` | " << markdown_cell(successors) << " |\n";
    }
    output << "\n#### Native structured control-flow view\n\n";
    write_code_block(output, "text", native_control_flow);
}

/// Returns a storage and high-variable label for one native varnode identity.
[[nodiscard]] static std::string varnode_label(const VarnodeProvenance& varnode,
                                                const VarnodeLocationLabels& labels,
                                                PcodeFormatContext& format_context) {
    const Storage storage{varnode.space, varnode.offset, varnode.size};
    std::string location;
    if (format_context.use_x64_register_names) {
        if (const auto register_name = x64_register_name(storage))
            location = *register_name;
    }
    if (location.empty() && (varnode.space == "const" || varnode.space == "ram")) {
        const std::string symbol = format_context.symbol_name(varnode.offset);
        if (!symbol.empty())
            location = symbol;
        else if (is_native_object_location(varnode))
            location = stable_varnode_location(varnode, labels);
        else
            location = compact_hex(varnode.offset);
    } else if (location.empty() && varnode.space == "unique") {
        location = format_context.unique_name(varnode.offset);
    } else if (location.empty() && is_native_object_location(varnode)) {
        location = stable_varnode_location(varnode, labels);
    } else if (location.empty()) {
        location = varnode.space + ":" + compact_hex(varnode.offset);
    }
    std::string label = std::format("v{} В· {} В· {} bytes", varnode.create_index, location, varnode.size);
    if (!varnode.high_variable_name.empty())
        label += " В· " + varnode.high_variable_name;
    return label;
}

/// Writes the complete SSA operation graph with explicit input/output varnode edges.
static void write_high_pcode_graph(std::ostream& output, const DecompilationResult& result,
                                   const std::vector<SymbolDescription>& symbols, bool use_x64_register_names) {
    std::vector<const VarnodeProvenance*> ordered_varnodes;
    ordered_varnodes.reserve(result.varnode_provenance.size());
    for (const auto& varnode : result.varnode_provenance)
        ordered_varnodes.push_back(&varnode);
    std::ranges::sort(ordered_varnodes, {}, [](const VarnodeProvenance* varnode) { return varnode->create_index; });
    const VarnodeLocationLabels location_labels = build_varnode_location_labels(ordered_varnodes);
    PcodeFormatContext format_context;
    format_context.use_x64_register_names = use_x64_register_names;
    for (const SymbolDescription& symbol : symbols) {
        const std::string name = symbol.namespace_name.empty() ? symbol.name
                                                               : symbol.namespace_name + "::" + symbol.name;
        format_context.symbols.try_emplace(symbol.address, name);
        if (symbol.kind == SymbolKind::function)
            format_context.functions.try_emplace(symbol.address, name);
    }
    add_native_call_names(format_context, result);

    std::vector<const PcodeOpProvenance*> ordered_operations;
    ordered_operations.reserve(result.pcode_provenance.size());
    for (const auto& operation : result.pcode_provenance)
        ordered_operations.push_back(&operation);
    std::ranges::sort(ordered_operations, {}, [](const PcodeOpProvenance* operation) { return operation->sequence; });

    std::unordered_map<std::uint32_t, const VarnodeProvenance*> varnodes;
    for (const auto& varnode : result.varnode_provenance)
        varnodes.emplace(varnode.create_index, &varnode);
    output << "```mermaid\nflowchart LR\n";
    for (const auto* varnode : ordered_varnodes) {
        output << "  vn_" << varnode->create_index << "[\""
               << mermaid_label(varnode_label(*varnode, location_labels, format_context)) << "\"]\n";
    }
    for (const auto* operation_pointer : ordered_operations) {
        const auto& operation = *operation_pointer;
        std::string label = std::format("op {} В· {} В· {}", operation.sequence, operation.opcode,
                                        address_text(operation.address));
        if (operation.call_target_address) {
            const std::string name = format_context.function_name(*operation.call_target_address);
            label += " В· calls " + (name.empty() ? compact_hex(*operation.call_target_address) : name);
        }
        if (operation.parent_block)
            label += std::format(" В· block {}", *operation.parent_block);
        output << "  op_" << operation.sequence << "{\"" << mermaid_label(label) << "\"}\n";
        for (std::size_t index = 0; index < operation.input_varnodes.size(); ++index) {
            const std::uint32_t input = operation.input_varnodes[index];
            if (!varnodes.contains(input))
                continue;
            std::string edge_label = "in " + std::to_string(index);
            for (const auto& phi_input : operation.phi_inputs) {
                if (phi_input.operand_ordinal != index)
                    continue;
                edge_label += std::format(" from block {} / out {} / in {}",
                                          phi_input.predecessor_block ? std::to_string(*phi_input.predecessor_block)
                                                                      : "unknown",
                                          phi_input.predecessor_outgoing_ordinal
                                              ? std::to_string(*phi_input.predecessor_outgoing_ordinal)
                                              : "unknown",
                                          phi_input.incoming_ordinal ? std::to_string(*phi_input.incoming_ordinal)
                                                                     : "unknown");
            }
            output << "  vn_" << input << " -->|\"" << mermaid_label(edge_label) << "\"| op_"
                   << operation.sequence << '\n';
        }
        if (operation.output_varnode && varnodes.contains(*operation.output_varnode))
            output << "  op_" << operation.sequence << " -->|out| vn_" << *operation.output_varnode << '\n';
    }
    output << "  classDef varnode fill:#fff5df,stroke:#9a6b17,color:#3f2d08\n"
           << "  classDef operation fill:#e9e2ff,stroke:#5b48a3,color:#241c4e\n";
    for (const auto* varnode : ordered_varnodes)
        output << "  class vn_" << varnode->create_index << " varnode\n";
    for (const auto* operation : ordered_operations)
        output << "  class op_" << operation->sequence << " operation\n";
    output << "```\n\n";
}

/// Describes the complete enumerable symbol input plus a point lookup for callback-only root symbols.
[[nodiscard]] static std::string describe_input_symbols(const ProviderContext& providers, std::uint64_t entry,
                                                        const DecompilationResult& result,
                                                        std::vector<SymbolDescription>& symbols) {
    if (providers.symbols)
        symbols = providers.symbols->symbols();
    const auto add_lookup = [&](std::uint64_t address) {
        if (!providers.symbols)
            return;
        const auto symbol = providers.symbols->symbol_at(address);
        if (symbol && std::ranges::none_of(symbols, [&](const SymbolDescription& candidate) {
                return candidate.address == symbol->address && candidate.name == symbol->name;
            }))
            symbols.push_back(*symbol);
    };
    if (providers.symbols) {
        add_lookup(entry);
        for (const Instruction& instruction : result.raw_instructions) {
            if (instruction.flow.target)
                add_lookup(instruction.flow.target->offset);
            for (const PcodeOperation& operation : instruction.pcode) {
                if ((operation.opcode == recode::core::PcodeOpcode::call ||
                     operation.opcode == recode::core::PcodeOpcode::call_ind) &&
                    !operation.inputs.empty() &&
                    (operation.inputs.front().space.name() == "const" ||
                     operation.inputs.front().space.name() == "ram"))
                    add_lookup(operation.inputs.front().offset);
            }
        }
        for (const PcodeOpProvenance& operation : result.pcode_provenance) {
            if (operation.call_target_address)
                add_lookup(*operation.call_target_address);
        }
    }
    std::ranges::sort(symbols, [](const SymbolDescription& left, const SymbolDescription& right) {
        return std::tie(left.address, left.name, left.kind, left.space) <
               std::tie(right.address, right.name, right.kind, right.space);
    });
    symbols.erase(std::unique(symbols.begin(), symbols.end(), [](const SymbolDescription& left,
                                                                  const SymbolDescription& right) {
                      return left.address == right.address && left.name == right.name && left.kind == right.kind &&
                             left.space == right.space;
                  }),
                  symbols.end());

    std::ostringstream output;
    output << "### Input symbols\n\n"
           << "| Address | Name | Namespace | Kind | Type / size | Attributes |\n"
           << "| --- | --- | --- | --- | --- | --- |\n";
    if (symbols.empty()) {
        output << "| _none enumerable from the attached provider_ |  |  |  |  |  |\n";
    } else {
        for (const SymbolDescription& symbol : symbols) {
            std::string attributes;
            if (symbol.read_only)
                attributes += "read-only; ";
            if (symbol.type_is_authoritative)
                attributes += "authoritative type; ";
            if (symbol.referenced_data_target)
                attributes += "referenced by function; ";
            if (symbol.string_data)
                attributes += "string data; ";
            if (symbol.identity != 0U)
                attributes += std::format("identity {}", symbol.identity);
            if (attributes.empty())
                attributes = "_none_";
            const std::string kind = symbol.kind == SymbolKind::function ? "function" : "data";
            std::string type_size = symbol.type_name.empty() ? "_unspecified_" : symbol.type_name;
            if (symbol.size != 0U)
                type_size += std::format(" ({} bytes)", symbol.size);
            output << "| `" << address_text(symbol.address) << "` | " << markdown_cell(symbol.name) << " | "
                   << (symbol.namespace_name.empty() ? "_global_" : markdown_cell(symbol.namespace_name)) << " | "
                   << kind << " | " << markdown_cell(type_size) << " | " << markdown_cell(attributes) << " |\n";
        }
    }
    output << '\n';
    return output.str();
}

/// Formats a list of numeric provenance identities in stable sorted order.
template <typename Integer> [[nodiscard]] static std::string join_integer_ids(const std::vector<Integer>& values) {
    std::vector<Integer> sorted_values = values;
    std::ranges::sort(sorted_values);
    std::string result;
    for (const Integer value : sorted_values) {
        if (!result.empty())
            result += ", ";
        result += std::to_string(value);
    }
    return result;
}

/// Formats an optional numeric identity or an explicit empty marker.
template <typename Integer> [[nodiscard]] static std::string optional_number(const std::optional<Integer>& value) {
    return value ? std::to_string(*value) : "_none_";
}

/// Formats machine addresses in a stable ascending list.
[[nodiscard]] static std::string join_machine_addresses(const std::vector<std::uint64_t>& addresses) {
    std::vector<std::uint64_t> sorted_addresses = addresses;
    std::ranges::sort(sorted_addresses);
    std::string result;
    for (const std::uint64_t address : sorted_addresses) {
        if (!result.empty())
            result += ", ";
        result += "`" + address_text(address) + "`";
    }
    return result;
}

/// Converts debugger instruction-mapping categories into readable report labels.
[[nodiscard]] static std::string_view debug_mapping_kind_text(recode::core::DecompilationDebugMappingKind kind) {
    using recode::core::DecompilationDebugMappingKind;
    switch (kind) {
        case DecompilationDebugMappingKind::semantic:
            return "semantic";
        case DecompilationDebugMappingKind::data_flow:
            return "data flow";
        case DecompilationDebugMappingKind::coverage:
            return "coverage";
    }
    return "unclassified";
}

/// Writes address-to-p-code and address-to-C-node provenance captured by the native printer.
static void write_provenance(std::ostream& output, const DecompilationResult& result) {
    output << "### Cross-representation provenance\n\n"
           << "| Machine address | Instruction length | P-Code operation IDs | C markup node IDs |\n"
           << "| --- | ---: | --- | --- |\n";
    std::vector<const InstructionProvenance*> instructions;
    instructions.reserve(result.instruction_provenance.size());
    for (const auto& instruction : result.instruction_provenance)
        instructions.push_back(&instruction);
    std::ranges::sort(instructions, {}, [](const InstructionProvenance* instruction) { return instruction->address; });
    for (const auto* instruction : instructions) {
        const std::string operations = join_integer_ids(instruction->pcode_operations);
        const std::string nodes = join_integer_ids(instruction->clang_node_ids);
        output << "| `" << address_text(instruction->address) << "` | " << instruction->length << " bytes | "
               << (operations.empty() ? "_none_" : operations) << " | " << (nodes.empty() ? "_none_" : nodes) << " |\n";
    }
    if (instructions.empty())
        output << "| _provenance capture unavailable_ |  |  |  |\n";
    output << "\n#### Debug instruction-to-C anchors\n\n"
           << "These debugger-oriented mappings associate each instruction with one source-line anchor; they are "
              "separate from the exact native Clang/P-Code provenance above.\n\n"
           << "| Machine address | Instruction length | C markup anchor | Mapping kind |\n"
           << "| --- | ---: | ---: | --- |\n";
    std::vector<const recode::core::DecompilationDebugInstructionMapping*> debug_mappings;
    debug_mappings.reserve(result.debug_instruction_mappings.size());
    for (const auto& mapping : result.debug_instruction_mappings)
        debug_mappings.push_back(&mapping);
    std::ranges::sort(debug_mappings, {}, [](const auto* mapping) { return mapping->address; });
    for (const auto* mapping : debug_mappings) {
        output << "| `" << address_text(mapping->address) << "` | " << mapping->length << " bytes | "
               << mapping->source_anchor_id << " | " << debug_mapping_kind_text(mapping->kind) << " |\n";
    }
    if (debug_mappings.empty())
        output << "| _debug mapping unavailable_ |  |  |  |\n";

    output << "\n#### Clang markup nodes\n\n"
           << "| Node | Parent | Statement | Element | Content | Selectable | Primary operation | Operation refs | "
              "Varnode | Field offset | Originating machine addresses |\n"
           << "| ---: | ---: | ---: | --- | --- | --- | ---: | --- | ---: | ---: | --- |\n";
    std::vector<const ClangMarkupNodeProvenance*> nodes;
    nodes.reserve(result.clang_nodes.size());
    for (const auto& node : result.clang_nodes)
        nodes.push_back(&node);
    std::ranges::sort(nodes, {}, [](const ClangMarkupNodeProvenance* node) { return node->id; });
    for (const auto* node : nodes) {
        const std::string origin_addresses = join_machine_addresses(node->originating_addresses);
        output << "| " << node->id << " | " << optional_number(node->parent_id) << " | "
               << optional_number(node->statement_id) << " | " << markdown_cell(node->element) << " | "
               << markdown_cell(node->content) << " | " << (node->selectable ? "yes" : "no") << " | "
               << optional_number(node->primary_operation_ref) << " | " << join_integer_ids(node->operation_refs)
               << " | " << optional_number(node->varnode_ref) << " | "
               << (node->field_offset ? std::to_string(*node->field_offset) + " bytes" : "") << " | "
               << (origin_addresses.empty() ? "_none_" : origin_addresses) << " |\n";
    }
    if (nodes.empty())
        output << "| _none_ |  |  |  |  |  |  |  |  |  |  |\n";
    output << '\n';
}

/// Writes the native signature-hash facts retained by the decompilation result.
static void write_signature_summary(std::ostream& output, const DecompilationResult& result) {
    output << "### Native signature-analysis summary\n\n"
           << "| Fact | Value |\n| --- | --- |\n"
           << "| Feature hashes | " << result.signature_features.size() << " |\n"
           << "| Overall feature hash | `0x" << std::format("{:016x}", result.signature_overall_hash) << "` |\n"
           << "| Direct call targets | "
           << (result.signature_call_addresses.empty() ? "_none_"
                                                       : join_machine_addresses(result.signature_call_addresses))
           << " |\n"
           << "| Contains unimplemented behavior | " << (result.signature_has_unimplemented ? "yes" : "no") << " |\n"
           << "| Contains bad data | " << (result.signature_has_bad_data ? "yes" : "no") << " |\n\n";
    output << "#### Individual signature feature hashes\n\n| Index | Hash |\n| ---: | --- |\n";
    if (result.signature_features.empty())
        output << "| _none_ |  |\n";
    for (std::size_t index = 0; index < result.signature_features.size(); ++index)
        output << "| " << index + 1U << " | `0x" << std::format("{:08x}", result.signature_features[index]) << "` |\n";
    output << '\n';
}

/// Removes carriage returns and trailing line whitespace for platform-independent golden text.
[[nodiscard]] static std::string canonical_text(std::string_view value) {
    std::string result;
    std::size_t line_start{};
    while (line_start < value.size()) {
        const auto line_end = value.find('\n', line_start);
        auto line = value.substr(line_start, line_end == std::string_view::npos ? value.size() - line_start
                                                                                : line_end - line_start);
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t'))
            line.remove_suffix(1U);
        result.append(line);
        result.push_back('\n');
        if (line_end == std::string_view::npos)
            break;
        line_start = line_end + 1U;
    }
    if (value.empty())
        return {};
    return result;
}

/// Generates the full human-readable Markdown report for exactly one decompiler integration fixture.
/// @param report Input facts and native results to render into deterministic Markdown.
[[nodiscard]] static std::string generate_report(const FunctionReport& report) {
    const auto& result = report.result;
    const std::uint64_t instruction_count = result.raw_instructions.size();
    std::uint64_t low_pcode_count{};
    for (const auto& instruction : result.raw_instructions)
        low_pcode_count += instruction.pcode.size();
    const std::uint64_t end_address =
        report.direct_low_pcode && !result.raw_instructions.empty()
            ? result.raw_instructions.back().address + result.raw_instructions.back().length
            : report.entry + report.bytes.size();

    std::ostringstream output;
    output << "# " << report.test_name << "\n\n"
           << "## Overview\n\n"
           << "> " << report.description << "\n\n"
           << "| Fact | Value |\n| --- | --- |\n"
           << "| Entry | `" << address_text(report.entry) << "` |\n"
           << "| Function interval (end exclusive) | `[" << address_text(report.entry) << ", "
           << address_text(end_address) << ")` |\n"
           << (report.direct_low_pcode ? "| Input size | " + std::to_string(low_pcode_count) + " P-Code operations |\n"
                                       : "| Input size | " + std::to_string(report.bytes.size()) + " bytes |\n")
           << (report.direct_low_pcode ? "| Input operations / provider records | "
                                       : "| Decoded instructions / Low P-Code operations | ")
           << instruction_count << " / " << low_pcode_count << " |\n"
           << "| Native SSA operations / varnodes | " << result.pcode_provenance.size() << " / "
           << result.varnode_provenance.size() << " |\n"
           << (report.direct_low_pcode ? "| Input mode | " : "| Decoder | ")
           << markdown_cell(report.decoder_context) << " |\n\n"
           << "## Exact function bytes\n\n<details>\n<summary>Show exact input bytes</summary>\n\n";
    if (report.direct_low_pcode)
        output << "_Not applicable: this fixture supplies Low P-Code directly and has no machine-code byte image._\n\n";
    else
        write_hex_input(output, report);
    output << "</details>\n\n"
           << "## Decompiler input\n\n<details>\n<summary>Show symbols, signature, variables, types, and decoder context</summary>\n\n"
           << "- **Input mode:** "
           << (report.direct_low_pcode ? "hand-authored Low P-Code provider; Sleigh bypassed\n"
                                       : "bounded x86-64 function bytes decoded with `x86-64.sla`\n")
           << "- **Entry:** `" << address_text(report.entry) << "`\n"
           << "- **Function end (exclusive):** `" << address_text(end_address) << "`\n"
           << "- **Context:** " << markdown_cell(report.decoder_context) << "\n\n"
           << report.input_symbols << report.injected_inputs;
    output << "</details>\n\n"
           << "## Low P-Code + ASM\n\n"
           << "Each instruction expands to its decoded ASM and corresponding readable Low P-Code.\n\n"
           << "<details>\n<summary>Show " << instruction_count << " instructions and " << low_pcode_count
           << " Low P-Code operations</summary>\n\n";
    write_instruction_low_pcode(output, report);
    output << "</details>\n\n"
           << "## Decompiled C\n\n";
    write_code_block(output, "c", result.c_source);
    output << "## High P-Code SSA graph\n\n"
           << "Operation nodes include sequence, opcode, source address, and block; varnode nodes include storage, width, and high-variable name. Edges show input slots and phi predecessor routing.\n\n"
           << "<details>\n<summary>Show Mermaid SSA graph</summary>\n\n";
    write_high_pcode_graph(output, result, report.input_symbol_records, !report.direct_low_pcode);
    output << "</details>\n\n"
           << "## Raw clang markup\n\n<details>\n<summary>Show original XML markup</summary>\n\n";
    if (result.clang_markup.empty())
        output << "_No raw Clang markup was returned._\n\n";
    else
        write_code_block(output, "xml", result.clang_markup);
    output << "</details>\n\n";
    output << "---\n";
    return canonical_text(output.str());
}

/// Generates and persists one decompiler report, then applies the shared snapshot policy to its complete text.
/// @param test_name Stable report filename stem and visible case name.
/// @param description Human-readable behavior covered by the integration case.
/// @param decoder_context Processor context or direct-provider description for the input.
/// @param entry Numeric function entry shared by its input and metadata providers.
/// @param bytes Complete bounded machine-code input; pass an empty span for direct Low P-Code.
/// @param providers Metadata context used to render supplied types and prototype details.
/// @param result Native decompilation result whose complete artifacts are included in the report.
/// @param direct_low_pcode Selects a direct-provider input listing and avoids claiming the input came from Sleigh.
export void verify_function_report(std::string test_name, std::string description, std::string decoder_context,
                                   std::uint64_t entry, std::span<const std::uint8_t> bytes,
                                   const ProviderContext& providers, const DecompilationResult& result,
                                   bool direct_low_pcode = false) {
    FunctionReport report;
    report.test_name = std::move(test_name);
    report.description = std::move(description);
    report.decoder_context = std::move(decoder_context);
    report.injected_inputs = describe_injected_inputs(providers, entry);
    report.input_symbols = describe_input_symbols(providers, entry, result, report.input_symbol_records);
    report.entry = entry;
    report.bytes.assign(bytes.begin(), bytes.end());
    report.direct_low_pcode = direct_low_pcode;
    report.result = result;

    const auto generated_path = std::filesystem::path(RECODE_DECOMPILER_REPORT_PATH) / (report.test_name + ".md");
    const auto golden_path = std::filesystem::path(RECODE_DECOMPILER_GOLDEN_REPORT_PATH) / (report.test_name + ".md");
    std::string generated;
    try {
        generated = generate_report(report);
    } catch (const std::exception& error) {
        generated = "# Report generation failed\n\n" + std::string(error.what()) + "\n";
    }
    const auto comparison = recode::tests::report_snapshots::verify_or_rewrite(generated_path, golden_path, generated);
    EXPECT_TRUE(comparison.success) << comparison.message;
    if (comparison.snapshot_written)
        std::cout << comparison.message << '\n';
}

} // namespace recode::decompiler::report
