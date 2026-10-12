// Module purpose: This module renders complete, deterministic Markdown evidence for Global DFG integration tests.
// It presents raw Low P-code beside stable local DFG/CFG records, per-edge PHIs, local entry facts, call boundaries,
// memory effects, guards, and query observations so graph behavior can be reviewed without relying on printer text.
module;

#include <gtest/gtest.h>

export module global_dfg.report_generator;

import std;
import recode.core.pcode_opcode;
import recode.core.contracts.global_dfg;

export namespace recode::services::global_dfg::report {

/// Couples one raw input snapshot to the exact immutable graph produced from it.
struct GlobalDfgReportFunction final {
    /// Function input whose Low P-code and flow facts appear in the report.
    recode::core::contracts::GlobalDfgFunctionInput input;
    /// Graph built from the exact input above.
    std::shared_ptr<const recode::core::contracts::GlobalDfgLocalGraph> graph;
    /// Fixture-specific names for exact register byte ranges, including deliberately named subregister slices.
    std::map<std::string, std::string> register_names;
    /// Explanatory C-like source hard-coded by the integration fixture; it is never parsed into the graph.
    std::string c_source;
};

/// Couples a named integration query to the typed context-search envelope that the service actually returned.
struct GlobalDfgContextReportObservation final {
    /// Human-readable query purpose shown above its machine-derived context rows.
    std::string label;
    /// Completeness, budget cost, revisions, and context alternatives returned by the service.
    recode::core::contracts::GlobalDfgContextSearchResult result;
};

/// Escapes Markdown table syntax while keeping each row on one physical line.
/// @param value Arbitrary fixture text to place in a Markdown table cell.
/// @return Escaped one-line cell text.
[[nodiscard]] std::string markdown_cell(std::string_view value) {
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

/// Escapes labels and line breaks for Mermaid flowchart node text.
/// @param value Readable graph label that may contain punctuation from Low P-code.
/// @return Mermaid-safe label with explicit HTML line breaks.
[[nodiscard]] std::string mermaid_label(std::string_view value) {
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

/// Formats one machine address without assuming a single global address space.
/// @param address Address retained by the instruction snapshot.
/// @return Stable hexadecimal offset prefixed by its code-space name.
[[nodiscard]] std::string address_text(const recode::core::Address& address) {
    return address.space.name() + ":0x" + std::format("{:x}", address.offset);
}

/// Formats a storage slice using readable conventions for registers, constants, and unique temporaries.
/// @param storage Machine storage or constant varnode.
/// @param register_names Optional fixture aliases keyed by exact register-space byte ranges.
/// @return Stable human-readable byte-slice identity.
[[nodiscard]] std::string storage_text(const recode::core::StorageLocation& storage,
                                       const std::map<std::string, std::string>& register_names = {}) {
    const auto space_name = storage.space.name();
    const auto offset = std::format("{:x}", storage.offset);
    const auto width = std::to_string(storage.size);
    const auto identity = space_name + ":0x" + offset + ":" + width;
    const auto name = register_names.find(identity);
    if (name != register_names.end())
        return name->second;
    // Constants represent literal values, while unique offsets are temporary IDs; their space tags obscure that role.
    if (space_name == "const")
        return "0x" + offset + ":" + width;
    if (space_name == "unique")
        return "u_" + offset + ":" + width;
    return identity;
}

/// Normalizes constant and unique storage tokens embedded in service-generated predicate text.
/// @param expression Guard expression containing tagged storage identities in hexadecimal or decimal form.
/// @return Guard text with constants and unique temporaries using the same notation as graph and table storage.
[[nodiscard]] std::string normalize_storage_tokens(std::string expression) {
    std::size_t search_position = 0;
    while (search_position < expression.size()) {
        const auto constant_position = expression.find("const:", search_position);
        const auto unique_position = expression.find("unique:", search_position);
        const auto token_position = std::min(constant_position, unique_position);
        if (token_position == std::string::npos)
            break;

        const bool is_constant = token_position == constant_position;
        const auto offset_start = token_position + (is_constant ? 6U : 7U);
        const auto width_separator = expression.find(':', offset_start);
        if (width_separator == std::string::npos) {
            // Leave malformed or unrelated prose untouched instead of consuming the rest of the guard text.
            search_position = offset_start;
            continue;
        }
        const auto width_end = expression.find_first_not_of("0123456789", width_separator + 1U);
        const auto token_end = width_end == std::string::npos ? expression.size() : width_end;
        const auto raw_offset = std::string_view{expression}.substr(offset_start, width_separator - offset_start);
        const auto raw_width = std::string_view{expression}.substr(width_separator + 1U, token_end - width_separator - 1U);
        if (raw_offset.empty() || raw_width.empty()) {
            // Predicate text is diagnostic data; an incomplete token must not make report generation fail.
            search_position = offset_start;
            continue;
        }

        // Guard predicates can serialize offsets as decimal even though report storage identities use hexadecimal.
        const bool has_hex_prefix = raw_offset.starts_with("0x") || raw_offset.starts_with("0X");
        const auto digits = has_hex_prefix ? raw_offset.substr(2U) : raw_offset;
        std::uint64_t offset = 0;
        const auto [parsed_end, parse_error] =
            std::from_chars(digits.data(), digits.data() + digits.size(), offset, has_hex_prefix ? 16 : 10);
        if (parse_error != std::errc{} || parsed_end != digits.data() + digits.size()) {
            // Only complete numeric storage IDs are rewritten; preserve any malformed token for diagnosis.
            search_position = offset_start;
            continue;
        }
        const auto replacement = is_constant ? "0x" + std::format("{:x}", offset) + ":" + std::string{raw_width}
                                             : "u_" + std::format("{:x}", offset) + ":" + std::string{raw_width};
        expression.replace(token_position, token_end - token_position, replacement);
        search_position = token_position + replacement.size();
    }
    return expression;
}

/// Replaces storage identities embedded in service-generated predicate text with fixture aliases and normalized forms.
/// @param expression Guard text whose numeric storage locations should use the report's declared names.
/// @param register_names Exact register-range aliases declared by the integration fixture.
/// @return Guard text with matching register aliases and normalized constants/unique temporaries.
[[nodiscard]] std::string named_expression(std::string expression,
                                           const std::map<std::string, std::string>& register_names) {
    for (const auto& [identity, name] : register_names) {
        if (!identity.starts_with("register:0x"))
            continue;
        const auto separator = identity.find(':', 9U);
        if (separator == std::string::npos)
            continue;
        const auto offset = std::stoull(identity.substr(9U, separator - 9U), nullptr, 16);
        const auto decimal_identity = "register:" + std::to_string(offset) + identity.substr(separator);
        const auto replace_all = [&](std::string_view token) {
            std::size_t position = 0;
            while ((position = expression.find(token, position)) != std::string::npos) {
                expression.replace(position, token.size(), name);
                position += name.size();
            }
        };
        replace_all(identity);
        replace_all(decimal_identity);
    }
    return normalize_storage_tokens(std::move(expression));
}

/// Formats an optional local value identity for graph and operation tables.
/// @param value Optional value ID retained by an operation or access.
/// @return A stable V-prefixed identity or an em dash when absent.
[[nodiscard]] std::string value_id_text(std::optional<std::uint64_t> value) {
    return value ? "V" + std::to_string(*value) : "—";
}

/// Returns a readable spelling for every portable SSA value category.
/// @param kind Machine, entry, PHI, effect, or unknown value classification.
/// @return Stable report category name.
[[nodiscard]] std::string_view value_kind_text(
    recode::core::contracts::GlobalDfgValueKind kind) {
    using recode::core::contracts::GlobalDfgValueKind;
    switch (kind) {
        case GlobalDfgValueKind::constant:
            return "constant";
        case GlobalDfgValueKind::operation_output:
            return "SSA output";
        case GlobalDfgValueKind::local_entry:
            return "local entry";
        case GlobalDfgValueKind::phi:
            return "PHI";
        case GlobalDfgValueKind::call_effect:
            return "call effect";
        case GlobalDfgValueKind::register_composition:
            return "register composition";
        case GlobalDfgValueKind::memory_result:
            return "memory result";
        case GlobalDfgValueKind::unknown:
            return "unknown";
    }
    return "unknown";
}

/// Returns a stable readable spelling for one local CFG edge predicate.
/// @param predicate Edge polarity retained from the instruction flow facts.
/// @return Stable branch category used in report tables.
[[nodiscard]] std::string_view predicate_text(
    recode::core::contracts::GlobalDfgEdgePredicate predicate) {
    using recode::core::contracts::GlobalDfgEdgePredicate;
    switch (predicate) {
        case GlobalDfgEdgePredicate::unconditional:
            return "unconditional";
        case GlobalDfgEdgePredicate::branch_taken:
            return "taken";
        case GlobalDfgEdgePredicate::branch_not_taken:
            return "fallthrough";
        case GlobalDfgEdgePredicate::switch_case:
            return "switch case";
        case GlobalDfgEdgePredicate::switch_default:
            return "switch default";
        case GlobalDfgEdgePredicate::unknown:
            return "unknown";
    }
    return "unknown";
}

/// Formats proof strength in words so report readers do not need to decode the core enum ordinal.
/// @param state Local or effective input-consumption certainty retained by the graph.
/// @return Stable readable name for proven absence, may, must, or unknown.
[[nodiscard]] std::string_view proof_state_text(
    recode::core::contracts::GlobalDfgProofState state) {
    using recode::core::contracts::GlobalDfgProofState;
    switch (state) {
        case GlobalDfgProofState::proven_no:
            return "proven no";
        case GlobalDfgProofState::may:
            return "may read";
        case GlobalDfgProofState::must:
            return "must read";
        case GlobalDfgProofState::unknown:
            return "unknown";
    }
    return "unknown";
}

/// Writes one complete function section with input facts, graph tables, and Mermaid DFG/CFG views.
/// @param output Markdown stream receiving this function's deterministic report section.
/// @param record Exact input and local graph pair under test.
/// @param function_index Stable ordinal that separates Mermaid IDs across multiple functions.
/// @return No value; the output is deterministic for the same input graph.
void write_function_section(std::ostream& output, const GlobalDfgReportFunction& record,
                                   std::size_t function_index) {
    using namespace recode::core::contracts;
    const auto& graph = *record.graph;
    const auto& function = record.input.function;
    const auto& register_names = record.register_names;
    output << "## Function " << function.name << "\n\n";
    output << "Entry: " << address_text(function.key.entry) << "; local graph revision: " << graph.graph_version
           << "; incomplete CFG: " << (graph.cfg_incomplete ? "yes" : "no") << ".\n\n";
    output << "### C source sketch (fixture explanation)\n\n";
    output << "This commented C sketch explains the fixture's intended behavior; the graph is built only from the "
              "Low P-code shown below.\n\n";
    output << std::string(3, static_cast<char>(96)) << "c\n" << record.c_source;
    if (record.c_source.empty() || record.c_source.back() != '\n')
        output << '\n';
    output << std::string(3, static_cast<char>(96)) << "\n\n";
    output << "### Input Low P-code\n\n";
    output << "| Address | Ordinal | Operation | Output | Inputs |\n|---|---:|---|---|---|\n";
    for (const auto& instruction : record.input.instructions) {
        for (std::size_t ordinal = 0; ordinal < instruction.pcode.operations.size(); ++ordinal) {
            const auto& operation = instruction.pcode.operations[ordinal];
            std::string inputs;
            for (std::size_t input_index = 0; input_index < operation.inputs.size(); ++input_index) {
                if (input_index != 0U)
                    inputs += ", ";
                inputs += storage_text(operation.inputs[input_index], register_names);
            }
            output << "| " << markdown_cell(address_text(instruction.key.address)) << " | " << ordinal << " | "
                   << recode::core::pcode_opcode_name(operation.opcode) << " | "
                   << (operation.output ? markdown_cell(storage_text(*operation.output, register_names)) : "—")
                   << " | "
                   << markdown_cell(inputs) << " |\n";
        }
    }
    output << "\n### CFG and exact incoming-edge slots\n\n";
    output << std::string(3, static_cast<char>(96)) << "mermaid\nflowchart TD\n";
    output << "F" << function_index << "_ENTRY([function entry])\n";
    for (const auto& block : graph.blocks) {
        std::string label = "B" + std::to_string(block.id);
        if (!block.instructions.empty())
            label += "\\n" + address_text(block.instructions.front()) + " … " +
                     address_text(block.instructions.back());
        label += "\\nops=" + std::to_string(block.operations.size());
        if (block.is_loop_header)
            label += "\\nloop header";
        output << "F" << function_index << "_B" << block.id << "[\"" << mermaid_label(label) << "\"]\n";
    }
    for (const auto& edge : graph.cfg_edges) {
        if (edge.source == 0U && edge.destination) {
            output << "F" << function_index << "_ENTRY -->|entry e" << edge.id << "| F" << function_index << "_B"
                   << *edge.destination << "\n";
        } else if (edge.destination) {
            auto predicate = std::string{predicate_text(edge.predicate)};
            if (edge.case_value)
                predicate += " " + std::to_string(*edge.case_value);
            output << "F" << function_index << "_B" << edge.source << " -->|e" << edge.id << " "
                   << predicate << " / in-slot " << edge.incoming_ordinal.value_or(0U) << "| F"
                   << function_index << "_B" << *edge.destination << "\n";
        } else if (edge.external_target) {
            output << "F" << function_index << "_EXT" << edge.id << "[\"external "
                   << mermaid_label(address_text(*edge.external_target)) << "\"]\n";
            output << "F" << function_index << "_B" << edge.source << " -->|e" << edge.id << " "
                   << predicate_text(edge.predicate) << "| F" << function_index << "_EXT" << edge.id << "\n";
        } else {
            output << "F" << function_index << "_B" << edge.source << " -->|e" << edge.id
                   << " unresolved target| F" << function_index << "_UNKNOWN([unknown successor])\n";
        }
    }
    output << std::string(3, static_cast<char>(96)) << "\n\n";
    output << "<details>\n<summary>CFG edge table</summary>\n\n";
    output << "| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |\n"
              "|---:|---:|---:|---:|---:|---|---|---|\n";
    for (const auto& edge : graph.cfg_edges) {
        auto predicate = std::string{predicate_text(edge.predicate)};
        if (edge.case_value)
            predicate += " " + std::to_string(*edge.case_value);
        output << "| e" << edge.id << " | " << (edge.source == 0U ? "entry" : "B" + std::to_string(edge.source))
               << " | " << edge.outgoing_ordinal << " | "
               << (edge.destination ? "B" + std::to_string(*edge.destination)
                                    : edge.external_target ? address_text(*edge.external_target) : "unknown")
               << " | "
               << (edge.incoming_ordinal ? std::to_string(*edge.incoming_ordinal) : "—") << " | "
               << predicate << " | " << markdown_cell(named_expression(edge.guard_expression, register_names))
               << " | "
               << (edge.is_back_edge ? "yes" : "no") << " |\n";
    }
    output << "</details>\n";
    output << "\n### Local DFG\n\n";
    output << std::string(3, static_cast<char>(96)) << "mermaid\nflowchart LR\n";
    std::unordered_map<std::uint64_t, const GlobalDfgValue*> values_by_id;
    values_by_id.reserve(graph.values.size());
    for (const auto& value : graph.values) {
        values_by_id.emplace(value.id, &value);
    }
    std::unordered_set<std::uint64_t> consumed_values;
    for (const auto& operation : graph.operations)
        consumed_values.insert(operation.inputs.begin(), operation.inputs.end());
    for (const auto& value : graph.values)
        consumed_values.insert(value.inputs.begin(), value.inputs.end());
    // Only intermediate outputs with consumers can be replaced by edges; sink outputs remain visible as graph leaves.
    const auto is_collapsed_storage_value = [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage && value.defining_operation &&
               consumed_values.contains(value.id);
    };
    // Every dependency keeps the operation/value ID while attaching a collapsed result's machine destination.
    const auto source_endpoint = [&](std::uint64_t value_id) {
        const auto& value = *values_by_id.at(value_id);
        if (is_collapsed_storage_value(value))
            return std::pair{"F" + std::to_string(function_index) + "_O" +
                                 std::to_string(*value.defining_operation),
                             "writes " + storage_text(*value.storage, register_names)};
        return std::pair{"F" + std::to_string(function_index) + "_V" + std::to_string(value.id), std::string{}};
    };
    for (const auto& value : graph.values) {
        if (is_collapsed_storage_value(value))
            continue;
        std::string label = "V" + std::to_string(value.id) + " " + std::string{value_kind_text(value.kind)};
        if (value.storage)
            label += "\\n" + storage_text(*value.storage, register_names);
        if (value.constant_value)
            label += "\\n0x" + std::format("{:x}", *value.constant_value);
        output << "F" << function_index << "_V" << value.id << "[\"" << mermaid_label(label) << "\"]\n";
    }
    for (const auto& operation : graph.operations) {
        const auto operation_label = "O" + std::to_string(operation.id) + " " +
                                     std::string{recode::core::pcode_opcode_name(operation.low_pcode.opcode)} +
                                     "\\nB" + std::to_string(operation.parent_block);
        output << "F" << function_index << "_O" << operation.id << "[\"" << mermaid_label(operation_label)
               << "\"]\n";
    }
    for (const auto& operation : graph.operations) {
        for (std::size_t input_index = 0; input_index < operation.inputs.size(); ++input_index) {
            const auto [source, result_label] = source_endpoint(operation.inputs[input_index]);
            std::string edge_label = result_label;
            if (!edge_label.empty())
                edge_label += " / ";
            edge_label += "input " + std::to_string(input_index);
            output << source << " -->|" << edge_label << "| F" << function_index << "_O" << operation.id << "\n";
        }
        if (operation.output) {
            const auto& result = *values_by_id.at(*operation.output);
            if (!is_collapsed_storage_value(result)) {
                const auto result_label = result.storage ? "writes " + storage_text(*result.storage, register_names)
                                                         : "result";
                output << "F" << function_index << "_O" << operation.id << " -->|" << result_label << "| F"
                       << function_index << "_V" << result.id << "\n";
            }
        }
    }
    for (const auto& value : graph.values) {
        for (std::size_t slot = 0; slot < value.inputs.size(); ++slot) {
            const auto [source, result_label] = source_endpoint(value.inputs[slot]);
            std::string relation;
            // A PHI edge is identified by its predecessor edge and slot, so keep both when bypassing storage values.
            if (value.kind == GlobalDfgValueKind::phi) {
                const auto incoming_edge = slot < value.phi_incoming_edges.size()
                                               ? value.phi_incoming_edges[slot]
                                               : 0U;
                relation = "phi e" + std::to_string(incoming_edge) + " slot " + std::to_string(slot);
            } else if (value.kind == GlobalDfgValueKind::register_composition && value.register_composition) {
                // Preserve the old full-width bits separately from the operation that supplies the new slice.
                if (slot == 0U && value.register_composition->mode ==
                                      GlobalDfgRegisterWriteMode::preserve_unwritten_bits)
                    relation = "preserved prior bits";
                else
                    relation = result_label.empty()
                                   ? "written " + storage_text(value.register_composition->written_storage,
                                                               register_names)
                                   : "newly written bits";
            } else {
                relation = "input " + std::to_string(slot);
            }
            std::string edge_label = result_label;
            if (!edge_label.empty())
                edge_label += " / ";
            edge_label += relation;
            output << source << " -->|" << edge_label << "| F" << function_index << "_V" << value.id << "\n";
        }
    }
    output << std::string(3, static_cast<char>(96)) << "\n\n";
    output << "<details>\n<summary>Local DFG operation table</summary>\n\n";
    output << "| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |\n"
              "|---:|---:|---|---|---|---|---|---|\n";
    for (const auto& operation : graph.operations) {
        std::string inputs;
        for (std::size_t input_index = 0; input_index < operation.inputs.size(); ++input_index) {
            if (input_index != 0U)
                inputs += ", ";
            inputs += "V" + std::to_string(operation.inputs[input_index]);
        }
        const auto guard = graph.operation_guards.find(operation.id);
        output << "| O" << operation.id << " | B" << operation.parent_block << " | "
               << address_text(operation.instruction_address) << " + " << operation.pcode_ordinal << " | "
               << recode::core::pcode_opcode_name(operation.low_pcode.opcode) << " | " << inputs << " | "
               << value_id_text(operation.output) << " | "
               << (guard == graph.operation_guards.end()
                       ? "unknown"
                       : markdown_cell(named_expression(guard->second.expression, register_names)))
               << " | "
               << (guard == graph.operation_guards.end() ? "unknown"
                                                          : (guard->second.complete ? "exact under CFG" : "incomplete"))
               << " |\n";
    }
    output << "</details>\n";
    output << "\n### SSA values and sparse entries\n\n";
    output << "<details>\n<summary>SSA values and sparse entries table</summary>\n\n";
    output << "| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |\n"
              "|---:|---|---|---:|---:|---|---|\n";
    for (const auto& value : graph.values) {
        std::string inputs;
        for (std::size_t index = 0; index < value.inputs.size(); ++index) {
            if (index != 0U)
                inputs += ", ";
            inputs += "V" + std::to_string(value.inputs[index]);
            if (index < value.phi_incoming_edges.size())
                inputs += " via e" + std::to_string(value.phi_incoming_edges[index]) + "[slot " +
                          std::to_string(index) + "]";
        }
        if (value.register_composition) {
            inputs += "; write " + storage_text(value.register_composition->written_storage, register_names);
            inputs += value.register_composition->mode ==
                              GlobalDfgRegisterWriteMode::preserve_unwritten_bits
                          ? "; preserve other bits"
                          : "; zero extend high bits";
        }
        output << "| V" << value.id << " | " << value_kind_text(value.kind) << " | "
               << (value.storage ? markdown_cell(storage_text(*value.storage, register_names)) : "—") << " | "
               << (value.defining_operation ? "O" + std::to_string(*value.defining_operation) : "—") << " | "
               << (value.constant_value ? "0x" + std::format("{:x}", *value.constant_value) : "—") << " | "
               << markdown_cell(inputs) << " | " << (value.persistent ? "yes" : "no") << " |\n";
    }
    output << "</details>\n";
    output << "\n### Actual local input reads\n\n";
    output << "| Storage | Operation | Input ordinal |\n|---|---:|---:|\n";
    for (const auto& read : graph.local_input_reads)
        output << "| " << markdown_cell(storage_text(read.storage, register_names)) << " | O" << read.operation
               << " | "
               << read.input_ordinal << " |\n";
    output << "\n| Input storage | Local read certainty |\n|---|---|\n";
    for (const auto& summary : graph.input_summaries)
        output << "| " << markdown_cell(storage_text(summary.storage, register_names)) << " | "
               << proof_state_text(summary.state) << " |\n";
    output << "\n### Call boundaries\n\n";
    output << "| Call site | Kind | Operation | Target value | Direct target | Effect contract |\n"
              "|---|---|---:|---:|---|---|\n";
    for (const auto& call : graph.call_boundaries)
        output << "| " << markdown_cell(call.id) << " | " << static_cast<unsigned>(call.kind) << " | O"
               << call.operation << " | " << value_id_text(call.target_value) << " | "
               << (call.direct_target ? "0x" + std::format("{:x}", *call.direct_target) : "unresolved")
               << " | virtual target/effect relation resolved at query time |\n";
    output << "\n### Memory accesses\n\n";
    output << "| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |\n"
              "|---:|---:|---|---:|---:|---:|---|---|\n";
    for (const auto& access : graph.memory_accesses) {
        std::string may_reach;
        for (const auto prior : access.may_reach_accesses) {
            if (!may_reach.empty())
                may_reach += ", ";
            may_reach += "M" + std::to_string(prior);
        }
        output << "| M" << access.id << " | O" << access.operation << " | "
               << (access.is_write ? "STORE" : "LOAD") << " | " << value_id_text(access.address_value) << " | "
               << value_id_text(access.content_value) << " | " << access.size_bytes << " | "
               << (may_reach.empty() ? "none observed" : may_reach) << " | "
               << (access.has_unknown_effect ? "yes" : "no") << " |\n";
    }
    output << "\n";
}

/// Produces the complete deterministic Markdown report for one or more local graphs.
/// @param test_name Stable report and integration-case identity.
/// @param description Behavior represented by the input functions.
/// @param functions Exact input/graph pairs to visualize in order.
/// @param observations Query traces and expected semantics asserted by the integration case.
/// @param context_observations Typed context-query envelopes rendered as rows with revisions and completeness.
/// @return Complete Markdown text with raw input, tables, and visual graph diagrams.
[[nodiscard]] std::string generate_report(
    std::string_view test_name, std::string_view description,
    std::span<const GlobalDfgReportFunction> functions, std::span<const std::string> observations,
    std::span<const GlobalDfgContextReportObservation> context_observations) {
    using recode::core::contracts::GlobalDfgRegisterWriteMode;
    std::ostringstream output;
    output << "# Global DFG Integration Report: " << test_name << "\n\n" << description << "\n\n";
    output << "## Analysis boundary\n\n";
    output << "Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches "
              "are explanatory fixture context only; they do not participate in graph construction. No decompiler "
              "High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are "
              "rendered separately; call relations remain query-time links.\n\n";
    output << "## Machine and ABI assumptions\n\n";
    output << "Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come "
              "from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets "
              "come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input "
              "supplies an exact write-slice rule; labels do not imply source types or write behavior.\n\n";
    output << "| Function | Effect profile | Convention established | Partial-register rules |\n"
              "|---|---|---|---|\n";
    for (const auto& record : functions) {
        const auto& profile = record.input.effect_profile;
        std::string register_rules;
        if (profile) {
            for (const auto& rule : profile->register_write_rules) {
                if (!register_rules.empty())
                    register_rules += "; ";
                register_rules += storage_text(rule.written_storage, record.register_names) + " -> " +
                                  storage_text(rule.full_storage, record.register_names);
                register_rules += rule.mode == GlobalDfgRegisterWriteMode::preserve_unwritten_bits
                                      ? " (preserve other bits)"
                                      : " (zero extend high bits)";
            }
        }
        output << "| " << markdown_cell(record.input.function.name) << " | "
               << (profile ? markdown_cell(profile->id) : "none") << " | "
               << (profile && profile->convention_is_established ? "yes" : "no") << " | "
               << (register_rules.empty() ? "none" : markdown_cell(register_rules)) << " |\n";
    }
    output << "\n";
    output << "## Function inventory\n\n";
    output << "| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |\n"
              "|---|---|---:|---:|---:|---:|---:|---|\n";
    for (const auto& record : functions) {
        const auto& graph = *record.graph;
        output << "| " << markdown_cell(record.input.function.name) << " | "
               << address_text(record.input.function.key.entry) << " | " << graph.blocks.size() << " | "
               << graph.operations.size() << " | " << graph.values.size() << " | " << graph.call_boundaries.size()
               << " | " << graph.memory_accesses.size() << " | " << (graph.cfg_incomplete ? "no" : "yes")
               << " |\n";
    }
    output << "\n## Query observations\n\n";
    if (observations.empty() && context_observations.empty())
        output << "No interprocedural query was required for this report.\n\n";
    else {
        for (const auto& observation : observations)
            output << "- " << observation << "\n";
        for (const auto& observation : context_observations) {
            const auto& result = observation.result;
            output << "\n### " << observation.label << "\n\n";
            output << "Completeness: **" << (result.incomplete ? "incomplete" : "complete") << "**; "
                   << "reason: `" << markdown_cell(result.incomplete_reason.empty() ? "none" : result.incomplete_reason)
                   << "`; visited states: **" << result.visited_states << "**; target snapshot: **"
                   << result.target_snapshot_version << "**; filtered incompatible contexts: **"
                   << result.filtered_incompatible_contexts << "**; recursive context edges widened: **"
                   << result.cycle_edges_widened << "**.\n\n";
            output << "| Context | Call-site chain | Caller guard | Callee-local guard | Predicate compatibility | "
                      "Object binding | Context status | "
                      "Graph revision | Target snapshot |\n"
                      "|---:|---|---|---|---|---|---|---:|---:|\n";
            if (result.contexts.empty())
                output << "| - | No compatible caller context discovered | - | - | - | - | - | - | - |\n";
            for (std::size_t context_index = 0; context_index < result.contexts.size(); ++context_index) {
                const auto& context = result.contexts[context_index];
                const auto compatibility = context.compatibility ==
                                                   recode::core::contracts::GlobalDfgContextCompatibility::compatible
                                               ? "compatible"
                                           : context.compatibility ==
                                                     recode::core::contracts::GlobalDfgContextCompatibility::incompatible
                                               ? "incompatible"
                                               : "unknown";
                std::string call_chain;
                for (const auto& call_site : context.call_chain) {
                    if (!call_chain.empty())
                        call_chain += "<br/>";
                    call_chain += markdown_cell(call_site);
                }
                output << "| " << context_index + 1U << " | "
                       << (call_chain.empty() ? "Entry context" : call_chain) << " | "
                       << markdown_cell(context.caller_guard) << " | "
                       << markdown_cell(context.local_guard.expression) << " ("
                       << (context.local_guard.complete ? "complete" : "incomplete") << ") | "
                       << compatibility << " | "
                       << (context.object_binding_proven ? "proven" : "unproven") << " | "
                       << (context.unresolved_context ? "unresolved alternatives remain" : "resolved context") << " | "
                       << context.graph_version << " | " << context.target_snapshot_version << " |\n";
            }
            output << "\n";
        }
    }
    output << "\n";
    for (std::size_t index = 0; index < functions.size(); ++index)
        write_function_section(output, functions[index], index);
    return output.str();
}

/// Writes complete report bytes and returns a diagnostic rather than silently truncating a baseline.
/// @param path Output location for the generated or explicitly updated golden report.
/// @param contents Complete deterministic Markdown to persist.
/// @return Empty success or a readable filesystem failure.
[[nodiscard]] std::expected<void, std::string> write_report(const std::filesystem::path& path,
                                                                   std::string_view contents) {
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error)
        return std::unexpected("Unable to create report directory: " + error.message());
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output)
        return std::unexpected("Unable to create report file: " + path.string());
    output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    output.flush();
    if (!output)
        return std::unexpected("Unable to write complete report file: " + path.string());
    return {};
}

/// Reads a complete golden report without normalizing whitespace or line endings.
/// @param path Checked-in report location.
/// @return Exact file bytes or a diagnostic when the report cannot be read.
[[nodiscard]] std::expected<std::string, std::string> read_report(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input)
        return std::unexpected("Unable to read golden report: " + path.string());
    return std::string{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
}

/// Generates, saves, and complete-text-compares a multi-function Global DFG report.
/// @param test_name Stable filename stem for the generated Markdown report.
/// @param description Human-readable behavior covered by the fixture.
/// @param functions Exact input/graph pairs and explanatory C source sketches that must appear in the report.
/// @param observations Selected query traces and expected semantic observations.
/// @param update_golden Explicit request to replace the checked-in baseline after review.
/// @param context_observations Typed context results whose complete envelopes are rendered and reviewed.
/// @return No value; GoogleTest records write, read, or full-text comparison failures.
export void verify_function_report(std::string test_name, std::string description,
                                   std::vector<GlobalDfgReportFunction> functions,
                                   std::vector<std::string> observations = {}, bool update_golden = false,
                                   std::vector<GlobalDfgContextReportObservation> context_observations = {}) {
    ASSERT_FALSE(test_name.empty());
    ASSERT_FALSE(functions.empty());
    ASSERT_TRUE(std::ranges::all_of(functions, [](const auto& function) {
        return function.graph != nullptr && !function.c_source.empty();
    }));
    const auto generated = generate_report(test_name, description, functions, observations, context_observations);
    // Intermediate results must be edges, while unconsumed function outputs must remain terminal value vertices.
    using recode::core::contracts::GlobalDfgValueKind;
    for (std::size_t function_index = 0; function_index < functions.size(); ++function_index) {
        const auto& graph = *functions[function_index].graph;
        // Reports act as the human-readable boundary of the portable graph contract, so reject malformed adjacency
        // and PHI slot records before a byte-exact golden can make the same defect look stable.
        for (const auto& block : graph.blocks) {
            for (std::size_t ordinal = 0; ordinal < block.successors.size(); ++ordinal) {
                const auto edge = std::ranges::find(graph.cfg_edges, block.successors[ordinal],
                                                    &recode::core::contracts::GlobalDfgCfgEdge::id);
                ASSERT_NE(edge, graph.cfg_edges.end()) << "Block successor index must reference a stored CFG edge.";
                EXPECT_EQ(edge->source, block.id);
                EXPECT_EQ(edge->outgoing_ordinal, ordinal);
            }
        }
        for (const auto& value : graph.values) {
            if (value.kind != GlobalDfgValueKind::phi)
                continue;
            ASSERT_EQ(value.inputs.size(), value.phi_incoming_edges.size())
                << "Every PHI input must retain the exact incoming edge that supplies its slot.";
            for (std::size_t ordinal = 0; ordinal < value.phi_incoming_edges.size(); ++ordinal) {
                const auto edge = std::ranges::find(graph.cfg_edges, value.phi_incoming_edges[ordinal],
                                                    &recode::core::contracts::GlobalDfgCfgEdge::id);
                ASSERT_NE(edge, graph.cfg_edges.end()) << "PHI slot must reference a stored CFG edge.";
                ASSERT_TRUE(edge->destination.has_value());
                EXPECT_EQ(edge->incoming_ordinal, ordinal);
            }
        }
        std::set<std::string> declared_aliases;
        for (const auto& [storage_identity, alias] : functions[function_index].register_names) {
            static_cast<void>(storage_identity);
            EXPECT_TRUE(declared_aliases.insert(alias).second)
                << "One report alias must name exactly one storage slice: " << alias;
        }
        std::unordered_set<std::uint64_t> consumed_values;
        for (const auto& operation : graph.operations)
            consumed_values.insert(operation.inputs.begin(), operation.inputs.end());
        for (const auto& value : graph.values)
            consumed_values.insert(value.inputs.begin(), value.inputs.end());
        for (const auto& value : graph.values) {
            if (value.kind != GlobalDfgValueKind::operation_output || !value.storage || !value.defining_operation)
                continue;
            const auto vertex = "F" + std::to_string(function_index) + "_V" + std::to_string(value.id) +
                                "[\"V" + std::to_string(value.id) + " SSA output\\n";
            if (consumed_values.contains(value.id))
                EXPECT_EQ(generated.find(vertex), std::string::npos)
                    << "Intermediate SSA storage must be folded into labeled edges.";
            else
                EXPECT_NE(generated.find(vertex), std::string::npos)
                    << "Terminal SSA storage must remain visible as a result vertex.";
        }
    }
    ASSERT_NE(generated.find("-->|writes "), std::string::npos)
        << "At least one operation result must expose its destination on a DFG edge.";
    const auto generated_path = std::filesystem::path{RECODE_GLOBAL_DFG_REPORT_PATH} / (test_name + ".md");
    const auto golden_path = std::filesystem::path{RECODE_GLOBAL_DFG_GOLDEN_REPORT_PATH} / (test_name + ".md");
    const auto generated_write = write_report(generated_path, generated);
    ASSERT_TRUE(generated_write) << generated_write.error();
    if (update_golden) {
        const auto golden_write = write_report(golden_path, generated);
        ASSERT_TRUE(golden_write) << golden_write.error();
        SUCCEED() << "Updated explicit Global DFG golden: " << golden_path.string();
        return;
    }
    const auto golden = read_report(golden_path);
    ASSERT_TRUE(golden) << golden.error();
    EXPECT_EQ(generated, *golden) << "Generated report: " << generated_path.string()
                                  << "\nGolden report: " << golden_path.string();
}

} // namespace recode::services::global_dfg::report
