// Module purpose: This module renders deterministic Markdown evidence for provider and machine-code decompiler
// integration cases. It preserves source input, ABI metadata, low and high P-Code, control flow, native provenance, and
// emitted C so behavioral changes remain reviewable through checked-in goldens.
module;

#include <gtest/gtest.h>

export module decompiler.report.generator;

import decompiler;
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

/// Writes the exact input byte image with instruction-address anchors for human review.
static void write_hex_input(std::ostream& output, const FunctionReport& report) {
    output << "### Exact function bytes\n\n"
           << "The bytes below are the bounded function image supplied to the decoder; read-ahead padding is "
              "excluded.\n\n";
    if (report.result.raw_instructions.empty()) {
        output << "_No decoded instructions were produced._\n\n";
        return;
    }
    for (std::size_t offset = 0; offset < report.bytes.size(); offset += 16U) {
        output << address_text(report.entry + offset) << "  ";
        const std::size_t end = std::min(report.bytes.size(), offset + 16U);
        for (std::size_t index = offset; index < end; ++index) {
            if (index != offset)
                output << ' ';
            output << std::format("{:02x}", report.bytes[index]);
        }
        output << '\n';
    }
    std::size_t consumed{};
    for (const auto& instruction : report.result.raw_instructions)
        consumed += instruction.bytes.size();
    if (consumed != report.bytes.size())
        output << "\n> Decoded instruction bytes cover " << consumed << " of " << report.bytes.size()
               << " supplied function bytes.\n";
    output << '\n';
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
static void write_direct_low_pcode_listing(std::ostream& output, const std::vector<Instruction>& instructions) {
    output << "### Direct Low P-Code listing\n\n"
           << "Each record below is submitted as canonical domain P-Code; no processor decoder translates it.\n\n";
    for (const Instruction& instruction : instructions) {
        output << "#### Source address `" << address_text(instruction.address) << "`\n\n```text\n";
        for (const PcodeOperation& operation : instruction.pcode) {
            if (operation.output)
                output << storage_text(*operation.output) << " = ";
            output << recode::core::pcode_opcode_name(operation.opcode);
            if (operation.memory_space)
                output << '<' << operation.memory_space->name() << '>';
            output << '(';
            for (std::size_t index = 0; index < operation.inputs.size(); ++index) {
                if (index != 0)
                    output << ", ";
                output << storage_text(operation.inputs[index]);
            }
            output << ")\n";
        }
        output << "```\n\n";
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
[[nodiscard]] static std::string varnode_label(const VarnodeProvenance& varnode, const VarnodeLocationLabels& labels) {
    std::string label = std::format("v{} В· {} В· {} bytes", varnode.create_index,
                                    stable_varnode_location(varnode, labels), varnode.size);
    if (!varnode.high_variable_name.empty())
        label += " В· " + varnode.high_variable_name;
    return label;
}

/// Writes the complete SSA operation graph with explicit input/output varnode edges.
static void write_high_pcode_graph(std::ostream& output, const DecompilationResult& result) {
    std::vector<const VarnodeProvenance*> ordered_varnodes;
    ordered_varnodes.reserve(result.varnode_provenance.size());
    for (const auto& varnode : result.varnode_provenance)
        ordered_varnodes.push_back(&varnode);
    std::ranges::sort(ordered_varnodes, {}, [](const VarnodeProvenance* varnode) { return varnode->create_index; });
    const VarnodeLocationLabels location_labels = build_varnode_location_labels(ordered_varnodes);

    std::vector<const PcodeOpProvenance*> ordered_operations;
    ordered_operations.reserve(result.pcode_provenance.size());
    for (const auto& operation : result.pcode_provenance)
        ordered_operations.push_back(&operation);
    std::ranges::sort(ordered_operations, {}, [](const PcodeOpProvenance* operation) { return operation->sequence; });

    std::unordered_map<std::uint32_t, const VarnodeProvenance*> varnodes;
    for (const auto& varnode : result.varnode_provenance)
        varnodes.emplace(varnode.create_index, &varnode);
    /// Formats a possibly unavailable graph-local identity without converting unknown into a numeric sentinel.
    /// @param value Optional block or edge identity to write into the readable regression report.
    const auto optional_id = [](const auto& value) { return value ? std::to_string(*value) : std::string{"unknown"}; };
    output << "#### Native High Control-Flow Graph\n\n"
           << "This is the transformed native graph that owns SSA operations. It is reported separately from the "
              "decoded machine CFG above because block boundaries and edge order can differ.\n\n"
           << "```mermaid\nflowchart TD\n";
    for (const auto& block : result.high_control_flow_blocks) {
        const auto label = std::format("High block {} В· {}", block.id,
                                       block.entry_address ? address_text(*block.entry_address) : "entry unknown");
        output << "  high_block_" << block.id << "[\"" << mermaid_label(label) << "\"]\n";
    }
    for (const auto& edge : result.high_control_flow_edges) {
        std::string label = std::format("out {} / in {}", edge.outgoing_ordinal, edge.incoming_ordinal);
        if (edge.back_edge)
            label += " В· back";
        if (edge.loop_edge)
            label += " В· loop";
        if (edge.irreducible)
            label += " В· irreducible";
        if (edge.goto_edge)
            label += " В· goto";
        if (edge.loop_exit)
            label += " В· loop exit";
        if (edge.default_switch)
            label += " В· switch default";
        output << "  high_block_" << edge.source_block << " -->|\"" << mermaid_label(label) << "\"| high_block_"
               << edge.target_block << '\n';
    }
    output << "```\n\n#### High CFG block inventory\n\n"
           << "| Block | Address space | Entry address |\n"
           << "| ---: | --- | --- |\n";
    for (const auto& block : result.high_control_flow_blocks)
        output << "| " << block.id << " | `" << markdown_cell(block.address_space) << "` | "
               << (block.entry_address ? "`" + address_text(*block.entry_address) + "`" : "_unknown_") << " |\n";
    if (result.high_control_flow_blocks.empty())
        output << "| _none_ |  |  |\n";
    output << "\n#### High CFG edge inventory\n\n"
           << "| Source | Target | Outgoing slot | Incoming slot | Native flags |\n"
           << "| ---: | ---: | ---: | ---: | --- |\n";
    for (const auto& edge : result.high_control_flow_edges) {
        std::vector<std::string_view> flags;
        if (edge.back_edge)
            flags.push_back("back");
        if (edge.loop_edge)
            flags.push_back("loop");
        if (edge.irreducible)
            flags.push_back("irreducible");
        if (edge.goto_edge)
            flags.push_back("goto");
        if (edge.loop_exit)
            flags.push_back("loop-exit");
        if (edge.default_switch)
            flags.push_back("switch-default");
        std::string flag_text;
        for (const auto flag : flags) {
            if (!flag_text.empty())
                flag_text += ", ";
            flag_text += flag;
        }
        output << "| " << edge.source_block << " | " << edge.target_block << " | " << edge.outgoing_ordinal << " | "
               << edge.incoming_ordinal << " | " << (flag_text.empty() ? "_none_" : flag_text) << " |\n";
    }
    if (result.high_control_flow_edges.empty())
        output << "| _none_ |  |  |  |  |\n";
    output << "\n";
    output << "### High P-Code SSA graph\n\n"
           << "Each operation is connected to its input and output Varnode. Node IDs are the native per-result "
              "creation/sequence IDs; addresses identify the source instruction.\n\n"
           << "```mermaid\nflowchart LR\n";
    for (const auto* varnode : ordered_varnodes) {
        output << "  vn_" << varnode->create_index << "[\"" << mermaid_label(varnode_label(*varnode, location_labels))
               << "\"]\n";
    }
    for (const auto* operation_pointer : ordered_operations) {
        const auto& operation = *operation_pointer;
        const std::string label =
            std::format("op {} В· {} В· {}", operation.sequence, operation.opcode, address_text(operation.address));
        output << "  op_" << operation.sequence << "{\"" << mermaid_label(label) << "\"}\n";
        for (std::size_t index = 0; index < operation.input_varnodes.size(); ++index) {
            const std::uint32_t input = operation.input_varnodes[index];
            if (varnodes.contains(input))
                output << "  vn_" << input << " -->|in " << index << "| op_" << operation.sequence << '\n';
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
    output << "```\n\n"
           << "- **Operations:** " << result.pcode_provenance.size() << "\n"
           << "- **Varnodes:** " << result.varnode_provenance.size() << "\n\n"
           << "#### Operation inventory\n\n"
           << "| Sequence | Origin address | Opcode | Parent block | Inputs / phi predecessor edges | Output |\n"
           << "| ---: | --- | --- | ---: | --- | --- |\n";
    for (const auto* operation_pointer : ordered_operations) {
        const auto& operation = *operation_pointer;
        std::string inputs;
        for (const auto input : operation.input_varnodes) {
            if (!inputs.empty())
                inputs += ", ";
            inputs += "v" + std::to_string(input);
        }
        std::string phi_routes;
        for (const auto& phi_input : operation.phi_inputs) {
            if (!phi_routes.empty())
                phi_routes += ", ";
            phi_routes += std::to_string(phi_input.operand_ordinal) + "<-b" + optional_id(phi_input.predecessor_block) +
                          "/out" + optional_id(phi_input.predecessor_outgoing_ordinal) + "/in" +
                          optional_id(phi_input.incoming_ordinal);
        }
        if (!phi_routes.empty())
            inputs += " (" + phi_routes + ")";
        output << "| " << operation.sequence << " | `" << address_text(operation.address) << "` | `"
               << markdown_cell(operation.opcode) << "` | " << optional_id(operation.parent_block) << " | "
               << (inputs.empty() ? "_none_" : inputs) << " | "
               << (operation.output_varnode ? "v" + std::to_string(*operation.output_varnode) : "_none_") << " |\n";
    }
    output << "\n#### Varnode inventory\n\n"
           << "| Varnode | Storage | Width | High variable | Defining operation |\n"
           << "| ---: | --- | ---: | --- | ---: |\n";
    for (const auto* varnode_pointer : ordered_varnodes) {
        const auto& varnode = *varnode_pointer;
        output << "| v" << varnode.create_index << " | `"
               << markdown_cell(stable_varnode_location(varnode, location_labels)) << "` | " << varnode.size
               << " bytes | "
               << (varnode.high_variable_name.empty() ? "_temporary / unnamed_"
                                                      : markdown_cell(varnode.high_variable_name))
               << " | " << (varnode.defining_op ? std::to_string(*varnode.defining_op) : "_input / undefined_")
               << " |\n";
    }
    output << '\n';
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
    std::ostringstream output;
    output
        << (report.direct_low_pcode ? "# Direct Low P-Code Decompiler Report\n\n"
                                    : "# Real-Binary Decompiler Function Report\n\n")
        << (report.direct_low_pcode
                ? "> Hand-authored Low P-Code records bypass processor decoding and run through the native decompiler. "
                  "This report preserves the operation input, control-flow structure, analyzed SSA graph, injected "
                  "ABI/type inputs, and emitted C for human inspection.\n\n"
                : "> Complete machine-code fixtures passed through the compiled x86-64 SLEIGH language and native "
                  "decompiler. This report preserves the decoder input, low P-Code, control-flow structure, analyzed "
                  "SSA "
                  "graph, injected ABI/type inputs, and emitted C for human inspection.\n\n")
        << "- **Function case:** `" << markdown_cell(report.test_name) << "`\n"
        << (report.direct_low_pcode
                ? "- **Input format:** direct Low P-Code provider records; Sleigh is bypassed\n"
                : "- **Input format:** bounded function bytes; mapped SLEIGH read-ahead padding is excluded\n")
        << "- **Normalization:** UTF-8 text, LF line endings, trailing line whitespace removed\n"
        << (report.direct_low_pcode
                ? "- **Native addresses:** process-owned object offsets are canonicalized; provider source addresses "
                  "and Low P-Code values remain exact\n"
                : "- **Native addresses:** process-owned object offsets are canonicalized; input bytes, decoded "
                  "addresses, "
                  "and low P-Code values remain exact\n")
        << "- **Native High P-Code and data-flow text:** dump rows are sorted for stable comparison; the structured "
           "graph and operation inventory retain their native sequence IDs\n"
        << "- **Graphs:** Mermaid flowcharts are embedded in this Markdown document\n\n";
    const auto& result = report.result;
    const std::uint64_t instruction_count = result.raw_instructions.size();
    std::uint64_t low_pcode_count{};
    for (const auto& instruction : result.raw_instructions)
        low_pcode_count += instruction.pcode.size();
    const auto cfg = build_cfg(result.raw_instructions);
    const std::uint64_t end_address =
        report.direct_low_pcode && !result.raw_instructions.empty()
            ? result.raw_instructions.back().address + result.raw_instructions.back().length
            : report.entry + report.bytes.size();

    output << "## " << report.test_name << "\n\n"
           << "> " << report.description << "\n\n"
           << "### Overview\n\n"
           << "| Fact | Value |\n| --- | --- |\n"
           << "| Function | `" << markdown_cell(report.test_name) << "` |\n"
           << "| Entry | `" << address_text(report.entry) << "` |\n"
           << "| Function interval (end exclusive) | `[" << address_text(report.entry) << ", "
           << address_text(end_address) << ")` |\n"
           << (report.direct_low_pcode ? "| Input size | " + std::to_string(low_pcode_count) + " P-Code operations |\n"
                                       : "| Input size | " + std::to_string(report.bytes.size()) + " bytes |\n")
           << (report.direct_low_pcode ? "| Provider source records | " : "| Decoded instructions | ")
           << instruction_count << " |\n"
           << (report.direct_low_pcode ? "| Direct Low P-Code operations | " : "| SLEIGH P-Code operations | ")
           << low_pcode_count << " |\n"
           << "| Native SSA operations / Varnodes | " << result.pcode_provenance.size() << " / "
           << result.varnode_provenance.size() << " |\n"
           << "| CFG blocks | " << cfg.size() << " |\n"
           << (report.direct_low_pcode ? "| Input context | " : "| Decoder context | ")
           << markdown_cell(report.decoder_context) << " |\n"
           << "| C output size | " << result.c_source.size() << " characters |\n\n"
           << "### INPUT\n\n";
    if (report.direct_low_pcode) {
        output << "#### Provider-supplied operation program\n\n"
               << "- **Input provider:** direct `PcodeProvider`; no SLEIGH language or machine bytes are involved\n"
               << "- **Function entry:** `" << address_text(report.entry) << "`\n"
               << "- **Function interval (end exclusive):** `[" << address_text(report.entry) << ", "
               << address_text(end_address) << ")`\n"
               << "- **Provider context:** " << markdown_cell(report.decoder_context) << "\n\n";
        write_direct_low_pcode_listing(output, result.raw_instructions);
    } else {
        output << "#### Decoder and bounded function image\n\n"
               << "- **Processor language:** `x86-64.sla`\n"
               << "- **SLEIGH context:** " << markdown_cell(report.decoder_context) << "\n"
               << "- **Code entry:** `" << address_text(report.entry) << "`\n"
               << "- **Mapped input bytes:** " << report.bytes.size() << " (the function's bounded range)\n\n";
        write_hex_input(output, report);
        write_assembly_listing(output, result.raw_instructions);
    }
    output << report.injected_inputs;

    output << (report.direct_low_pcode ? "## Low P-Code (direct provider input)\n\n"
                                       : "## Low P-Code (SLEIGH output)\n\n")
           << (report.direct_low_pcode ? "This is the canonical provider input before native high-level analysis.\n\n"
                                       : "This is the complete low-level P-Code materialized from the supplied "
                                         "instruction bytes before native "
                                         "high-level analysis.\n\n");
    write_code_block(output, "text", result.raw_pcode);

    output << "## Control-Flow Graph\n\n";
    write_cfg(output, result.raw_instructions, result.control_flow, report.direct_low_pcode);

    output << "## High P-Code (native SSA analysis)\n\n"
           << "The SSA graph below uses the structured operation and Varnode provenance captured from the native "
              "analysis. The full native Varnode inventory follows as text.\n\n";
    write_high_pcode_graph(output, result);
    output << "#### Native High P-Code listing\n\n";
    const std::vector<const VarnodeProvenance*> ordered_varnodes = [&] {
        std::vector<const VarnodeProvenance*> varnodes;
        varnodes.reserve(result.varnode_provenance.size());
        for (const auto& varnode : result.varnode_provenance)
            varnodes.push_back(&varnode);
        std::ranges::sort(varnodes, {}, [](const VarnodeProvenance* varnode) { return varnode->create_index; });
        return varnodes;
    }();
    const VarnodeLocationLabels native_location_labels = build_varnode_location_labels(ordered_varnodes);
    write_code_block(output, "text", canonical_native_listing(result.high_pcode, native_location_labels));

    output << "## Decompiled C\n\n"
           << "The following C text is the complete output of the native C printer for this fixture.\n\n";
    write_code_block(output, "c", result.c_source);

    output << "## Additional analysis artifacts\n\n"
           << "### Local range / native C-AST view\n\n";
    write_code_block(output, "text", result.ast);
    if (!result.data_flow.empty()) {
        output << "### Native data-flow view\n\n"
               << "The complete native data-flow dump supplements the structured SSA graph above.\n\n";
        write_code_block(output, "text", canonical_native_listing(result.data_flow, native_location_labels));
    }
    write_signature_summary(output, result);
    write_provenance(output, result);
    if (!result.clang_markup.empty()) {
        output << "#### Raw Clang markup\n\n";
        write_code_block(output, "xml", result.clang_markup);
    }
    output << "---\n\n";
    return canonical_text(output.str());
}

/// Reads a Markdown artifact as bytes and normalizes Windows line endings.
[[nodiscard]] static std::expected<std::string, std::string> read_text_file(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input)
        return std::unexpected("Unable to open Markdown artifact: " + path.string());
    std::ostringstream contents;
    contents << input.rdbuf();
    if (!input.good() && !input.eof())
        return std::unexpected("Unable to read Markdown artifact: " + path.string());
    std::string text = contents.str();
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    if (text.starts_with("\xef\xbb\xbf"))
        text.erase(0, 3);
    return text;
}

/// Writes one canonical report to the build's test-report directory.
[[nodiscard]] static std::expected<void, std::string> write_report_file(const std::filesystem::path& path,
                                                                        std::string_view report) {
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error)
        return std::unexpected("Unable to create report directory: " + error.message());
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output)
        return std::unexpected("Unable to create Markdown report: " + path.string());
    output.write(report.data(), static_cast<std::streamsize>(report.size()));
    output.flush();
    if (!output)
        return std::unexpected("Unable to flush Markdown report: " + path.string());
    return {};
}

/// Generates, persists, and golden-compares the complete report for one decompiler integration case.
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
    const auto write_result = write_report_file(generated_path, generated);
    ASSERT_TRUE(write_result) << write_result.error();
    const auto golden = read_text_file(golden_path);
    ASSERT_TRUE(golden) << golden.error();
    EXPECT_EQ(generated, *golden) << "Generated report: " << generated_path.string()
                                  << "\nGolden report: " << golden_path.string();
}

} // namespace recode::decompiler::report
