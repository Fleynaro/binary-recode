// Module purpose: This module renders complete, deterministic Markdown evidence for Global DFG integration tests.
// It presents a report-level call graph, raw Low P-code beside stable local DFG/CFG records, per-edge PHIs, local entry
// facts, call boundaries, memory effects, guards, traversal paths, and query observations so graph behavior can be
// reviewed without relying on printer text.
// Its read tables retain byte-accurate provenance while translating provider-relative register offsets into readable
// fixture aliases where possible, making partial-register behavior auditable without guessing an ABI register map.
module;

#include <gtest/gtest.h>

export module global_dfg.report_generator;

import std;
import recode.core.abi_calling_convention;
import recode.core.pcode_opcode;
import recode.core.contracts.global_dfg;
import recode.service.global_dfg;
import recode.test_report_snapshots;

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
    /// Exact image bytes installed for the report's static machine-data queries.
    std::vector<recode::core::contracts::GlobalDfgMachineDataRegion> machine_data_regions;
    /// Loader formulas that replace placeholder bytes at relocated image sites.
    std::vector<recode::core::contracts::GlobalDfgMachineDataRelocation> machine_data_relocations;
    /// Upper bound for operations in a per-function Mermaid DFG; full operation/value tables remain available.
    std::size_t maximum_local_dfg_diagram_operations{std::numeric_limits<std::size_t>::max()};
};

/// Couples a named integration query to the typed context-search envelope that the service actually returned.
struct GlobalDfgContextReportObservation final {
    /// Human-readable query purpose shown above its machine-derived context rows.
    std::string label;
    /// Completeness, budget cost, revisions, and context alternatives returned by the service.
    recode::core::contracts::GlobalDfgContextSearchResult result;
};

/// Couples one demanded callee-entry storage query to its caller-side resolution envelope.
struct GlobalDfgCallInputReportObservation final {
    /// Stable call-site identity whose pre-call state supplied the query.
    std::string call_site;
    /// Fixture function name for the target whose incoming storage was requested.
    std::string callee_function;
    /// Exact register, stack, or memory location requested at callee entry.
    recode::core::contracts::GlobalDfgLocation requested_location;
    /// Bounded resolver alternatives, guards, provenance, and unresolved remainder.
    recode::core::contracts::GlobalDfgResolutionResult result;
    /// Optional operation reference for the callee LOAD whose contents the query follows.
    std::optional<recode::core::contracts::GlobalDfgNodeRef> callee_load;
};

/// Couples one selected data value to both bounded traversal directions used by the integration report.
struct GlobalDfgTraversalReportObservation final {
    /// Human-readable function, value-kind, and storage label for the selected traversal origin.
    std::string label;
    /// Function-qualified graph value where both traversals begin.
    recode::core::contracts::GlobalDfgSliceOrigin origin;
    /// Dependencies and call inputs reached by walking backward from the origin.
    recode::core::contracts::GlobalDfgSliceResult backward;
    /// Consumers, call inputs, and call effects reached by walking forward from the origin.
    recode::core::contracts::GlobalDfgSliceResult forward;
};

/// Couples one selected value-bit range to both operation-transparent traversal directions.
struct GlobalDfgValueFlowReportObservation final {
    /// Human-readable scenario and selected value range shown above the paired diagrams.
    std::string label;
    /// Function-owned value and bit intervals selected for both queries.
    recode::core::contracts::GlobalDfgValueFlowOrigin origin;
    /// Origins reached by following value dependencies backward through transformations.
    recode::core::contracts::GlobalDfgValueFlowResult backward;
    /// Consumers reached by following value dependencies forward through transformations.
    recode::core::contracts::GlobalDfgValueFlowResult forward;
};

/// Supplies non-default roots when an applied Global DFG example owns its own report baselines.
/// @field generated_root Build-tree location receiving the newly rendered Markdown reports.
/// @field golden_root Source-tree location containing reviewed report snapshots.
struct GlobalDfgReportRoots final {
    /// Root directory under which generated report category folders are created.
    std::filesystem::path generated_root;
    /// Root directory under which checked-in report category folders are compared.
    std::filesystem::path golden_root;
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

/// Escapes labels and line breaks for Mermaid flowchart text.
/// @param value Readable graph label that may contain punctuation from Low P-code.
/// @param escape_square_brackets True for unquoted link labels, where brackets can be consumed as Mermaid syntax.
/// @return Mermaid-safe label with explicit HTML line breaks and encoded flowchart delimiters.
[[nodiscard]] std::string mermaid_label(std::string_view value, bool escape_square_brackets = false) {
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
        else if (character == '|')
            result += "&#124;";
        // Square brackets are safe in quoted node labels but ambiguous inside unquoted edge labels.
        // Escape them only for links so bit intervals remain visible as [begin,end) after Mermaid rendering.
        else if (character == '[' && escape_square_brackets)
            result += "&#91;";
        else if (character == ']' && escape_square_brackets)
            result += "&#93;";
        // The flowchart lexer tokenizes parentheses as node-shape delimiters even inside an unquoted edge label.
        // Numeric entities preserve the visible guard syntax while ensuring those characters reach the renderer as text.
        else if (character == '(')
            result += "&#40;";
        else if (character == ')')
            result += "&#41;";
        else if (character == '\n' || character == '\r')
            result += "<br/>";
        else
            result.push_back(character);
    }
    return result;
}

/// Resolves normalized constant-base accesses to a safe half-open absolute range for global-memory report nodes.
/// @param access Low P-code LOAD or STORE metadata captured in its immutable local graph.
/// @return Absolute byte range, or no value for symbolic bases, missing spaces, zero widths, or overflow.
[[nodiscard]] std::optional<std::pair<std::uint64_t, std::uint64_t>> absolute_global_memory_range(
    const recode::core::contracts::GlobalDfgMemoryAccess& access) {
    if (!access.memory_space || !access.normalized_base || !access.normalized_offset ||
        access.normalized_base->space.name() != "const" || access.size_bytes == 0U)
        return std::nullopt;
    auto start = access.normalized_base->offset;
    const auto displacement = *access.normalized_offset;
    if (displacement >= 0) {
        const auto delta = static_cast<std::uint64_t>(displacement);
        if (start > std::numeric_limits<std::uint64_t>::max() - delta)
            return std::nullopt;
        start += delta;
    } else {
        // Avoid negating INT64_MIN directly while preserving the exact signed displacement.
        const auto delta = static_cast<std::uint64_t>(-(displacement + 1)) + 1U;
        if (start < delta)
            return std::nullopt;
        start -= delta;
    }
    if (start > std::numeric_limits<std::uint64_t>::max() - access.size_bytes)
        return std::nullopt;
    return std::pair{start, start + access.size_bytes};
}

/// Converts address-space text into a stable Mermaid identifier component.
/// @param value Original address-space name that may contain punctuation.
/// @return Alphanumeric/underscore identifier component with no Mermaid grammar characters.
[[nodiscard]] std::string mermaid_identifier_component(std::string_view value) {
    std::string result;
    result.reserve(value.size());
    for (const auto character : value)
        result.push_back(std::isalnum(static_cast<unsigned char>(character)) ? character : '_');
    return result.empty() ? "memory" : result;
}

/// Finds malformed or parser-ambiguous flowchart edge-label lines in generated Mermaid fences.
/// @param report Complete Markdown report whose Mermaid diagrams must keep link-label delimiters parseable.
/// @return One-based source line number for the first edge label with a missing delimiter or raw shape delimiter;
///         otherwise no value.
[[nodiscard]] std::optional<std::size_t> first_unsafe_mermaid_link_label_line(std::string_view report) {
    bool inside_mermaid = false;
    std::size_t line_number = 0U;
    while (!report.empty()) {
        ++line_number;
        const auto newline = report.find('\n');
        const auto line = report.substr(0U, newline == std::string_view::npos ? report.size() : newline);
        if (line == "```mermaid") {
            // Only Mermaid source has link-label grammar; Markdown prose may contain ordinary parentheses.
            inside_mermaid = true;
        } else if (inside_mermaid && line == "```") {
            inside_mermaid = false;
        } else if (inside_mermaid) {
            // Keep the scan limited to the flowchart links emitted by this report generator.
            auto marker_start = line.find("-.->|");
            std::size_t marker_width = 5U;
            if (marker_start == std::string_view::npos) {
                marker_start = line.find("-->|");
                // Solid links use a shorter marker than may/unknown dotted links.
                marker_width = 4U;
            }
            if (marker_start != std::string_view::npos) {
                const auto label_start = marker_start + marker_width;
                const auto label_end = line.find('|', label_start);
                // Reject a missing separator before any label scan could mistake a node name for link text.
                if (label_end == std::string_view::npos)
                    return line_number;
                const auto label = line.substr(label_start, label_end - label_start);
                // Raw parentheses and brackets overlap Mermaid's shape grammar instead of remaining display text.
                if (label.find_first_of("()[]") != std::string_view::npos)
                    return line_number;
            }
        }
        if (newline == std::string_view::npos)
            break;
        report.remove_prefix(newline + 1U);
    }
    return std::nullopt;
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

/// Parses a fixture alias key into its register-space byte offset and width.
/// @param identity Alias key using the stable `register:0x<offset>:<byte-width>` report spelling.
/// @return Offset and byte width when the entire key is well formed; otherwise no range.
[[nodiscard]] std::optional<std::pair<std::uint64_t, std::uint32_t>> register_alias_range(
    std::string_view identity) {
    constexpr std::string_view prefix = "register:0x";
    if (!identity.starts_with(prefix))
        return std::nullopt;
    const auto width_separator = identity.find(':', prefix.size());
    if (width_separator == std::string_view::npos || width_separator + 1U == identity.size())
        return std::nullopt;
    const auto offset_text = identity.substr(prefix.size(), width_separator - prefix.size());
    const auto width_text = identity.substr(width_separator + 1U);
    std::uint64_t offset = 0U;
    std::uint32_t width = 0U;
    const auto [offset_end, offset_error] =
        std::from_chars(offset_text.data(), offset_text.data() + offset_text.size(), offset, 16);
    const auto [width_end, width_error] =
        std::from_chars(width_text.data(), width_text.data() + width_text.size(), width, 10);
    if (offset_error != std::errc{} || offset_end != offset_text.data() + offset_text.size() ||
        width_error != std::errc{} || width_end != width_text.data() + width_text.size() || width == 0U)
        return std::nullopt;
    return std::pair{offset, width};
}

/// Describes a register range with its exact provider coordinate and any enclosing fixture alias.
/// @param storage Register byte slice to identify in an integration report.
/// @param register_names Fixture-declared aliases; these names are labels, not a service-inferred ABI map.
/// @return A readable alias-relative byte slice or an explicit unnamed register coordinate and width.
[[nodiscard]] std::string register_slice_text(
    const recode::core::StorageLocation& storage,
    const std::map<std::string, std::string>& register_names) {
    const auto width_text = std::to_string(storage.size) + (storage.size == 1U ? " byte" : " bytes");
    const auto location = "register offset 0x" + std::format("{:x}", storage.offset) + ", " + width_text;
    if (storage.size == 0U || storage.offset > std::numeric_limits<std::uint64_t>::max() - storage.size)
        return "unnamed register slice (" + location + ")";

    std::string_view enclosing_alias;
    std::uint64_t enclosing_offset = 0U;
    std::uint32_t enclosing_width = std::numeric_limits<std::uint32_t>::max();
    for (const auto& [identity, alias] : register_names) {
        const auto range = register_alias_range(identity);
        if (!range)
            continue;
        const auto [alias_offset, alias_width] = *range;
        if (alias_offset > std::numeric_limits<std::uint64_t>::max() - alias_width ||
            storage.offset < alias_offset || storage.offset + storage.size > alias_offset + alias_width)
            continue;
        // Prefer the narrowest declared range so an alias for a subregister wins over a broader containing alias.
        if (alias_width < enclosing_width) {
            enclosing_alias = alias;
            enclosing_offset = alias_offset;
            enclosing_width = alias_width;
        }
    }

    if (enclosing_alias.empty())
        return "unnamed register slice (" + location + ")";
    if (storage.offset == enclosing_offset && storage.size == enclosing_width)
        return std::string{enclosing_alias} + " (" + location + ")";
    // Keep the provider byte displacement visible without guessing architecture-specific names such as AL or AH.
    return std::string{enclosing_alias} + " slice at byte +" +
           std::to_string(storage.offset - enclosing_offset) + " (" + location + ")";
}

/// Formats a storage slice for read-evidence tables without hiding register widths or provider coordinates.
/// @param storage Machine storage or literal/temporary varnode listed by a read or summary fact.
/// @param register_names Fixture aliases available for this function's exact or enclosing register ranges.
/// @return Detailed register identification, or the existing readable spelling for other storage spaces.
[[nodiscard]] std::string read_storage_text(
    const recode::core::StorageLocation& storage,
    const std::map<std::string, std::string>& register_names) {
    if (storage.space.name() == "register")
        return register_slice_text(storage, register_names);
    return storage_text(storage, register_names);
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

/// Finds the report record that owns one query-time graph reference.
/// @param functions Local graphs included in the report.
/// @param function Stable function identity carried by the query result.
/// @param graph_version Graph revision carried by the query result.
/// @return The matching report record, or null when provenance refers outside the rendered set.
[[nodiscard]] const GlobalDfgReportFunction* find_report_function(
    std::span<const GlobalDfgReportFunction> functions, const recode::core::FunctionKey& function,
    std::uint64_t graph_version) {
    const auto found = std::ranges::find_if(functions, [&](const GlobalDfgReportFunction& candidate) {
        return candidate.graph && candidate.graph->function == function &&
               candidate.graph->graph_version == graph_version;
    });
    return found == functions.end() ? nullptr : &*found;
}

/// Formats one symbolic resolver value while preserving its concrete, graph-owned, or unresolved status.
/// @param value Symbolic value returned by the bounded Global DFG query.
/// @param functions Report records used to name graph-owned values and register ranges.
/// @return Stable readable value text suitable for one Markdown table cell.
[[nodiscard]] std::string call_input_value_text(
    const recode::core::contracts::GlobalDfgSymbolicValue& value,
    std::span<const GlobalDfgReportFunction> functions) {
    using recode::core::contracts::GlobalDfgValueKind;
    if (value.kind == GlobalDfgValueKind::constant && value.constant_value)
        return "constant `0x" + std::format("{:x}", *value.constant_value) + "`";

    std::string text{value_kind_text(value.kind)};
    const auto* owner = value.function && value.graph_version
                            ? find_report_function(functions, *value.function, *value.graph_version)
                            : nullptr;
    if (owner)
        text = owner->input.function.name + " " + text;
    if (value.value_id)
        text += " " + value_id_text(value.value_id);
    if (value.storage) {
        const auto storage = owner ? storage_text(*value.storage, owner->register_names)
                                   : storage_text(*value.storage);
        text += " (`" + storage + "`)";
    }
    if (value.memory_reaches_entry)
        text += "; incoming memory remains possible";
    if (!value.detail.empty())
        text += ": " + markdown_cell(value.detail);
    return text;
}

/// Formats a demanded callee location and retains the memory address space for content queries.
/// @param observation Call-input query envelope with its requested location.
/// @param functions Report records used to apply fixture aliases to the selected callee.
/// @return Readable storage range or memory-space/address expression.
[[nodiscard]] std::string call_input_location_text(
    const GlobalDfgCallInputReportObservation& observation,
    std::span<const GlobalDfgReportFunction> functions) {
    const auto callee = std::ranges::find_if(functions, [&](const GlobalDfgReportFunction& candidate) {
        return candidate.input.function.name == observation.callee_function;
    });
    const auto register_names = callee == functions.end()
                                    ? std::map<std::string, std::string>{}
                                    : callee->register_names;
    // Register/stack queries name machine storage directly; memory-content queries must retain their address space.
    if (!observation.requested_location.memory_contents)
        return storage_text(observation.requested_location.storage, register_names);

    std::string address = observation.requested_location.memory_base
                              ? storage_text(*observation.requested_location.memory_base, register_names)
                              : storage_text(observation.requested_location.storage, register_names);
    if (observation.requested_location.memory_base && observation.requested_location.memory_offset &&
        *observation.requested_location.memory_offset != 0) {
        const auto offset = *observation.requested_location.memory_offset;
        // This form also handles INT64_MIN without overflowing a signed negation.
        const auto magnitude = offset < 0 ? static_cast<std::uint64_t>(-(offset + 1)) + 1U
                                          : static_cast<std::uint64_t>(offset);
        address += offset < 0 ? " - 0x" : " + 0x";
        address += std::format("{:x}", magnitude);
    }
    const auto memory_space = observation.requested_location.memory_space
                                  ? observation.requested_location.memory_space->name()
                                  : "unspecified address space";
    return "memory " + memory_space + " at [" + address + "] (" +
           std::to_string(observation.requested_location.storage.size) + " bytes)";
}

/// Formats the callee LOAD that consumes a memory-backed call input.
/// @param observation Call-input query and optional local LOAD reference.
/// @param functions Report records used to resolve the operation and memory-access identities.
/// @return Stable `M# / O# LOAD` identity, or a note explaining why no local LOAD can be shown.
[[nodiscard]] std::string call_input_load_text(
    const GlobalDfgCallInputReportObservation& observation,
    std::span<const GlobalDfgReportFunction> functions) {
    if (!observation.callee_load)
        return "No direct callee LOAD supplied";
    if (!observation.callee_load->is_operation)
        return "Callee reference is not an operation";
    const auto* owner = find_report_function(functions, observation.callee_load->function,
                                            observation.callee_load->graph_version);
    if (!owner)
        return "Callee LOAD graph is outside this report";
    const auto operation = std::ranges::find(owner->graph->operations, observation.callee_load->id,
                                             &recode::core::contracts::GlobalDfgOperation::id);
    if (operation == owner->graph->operations.end())
        return "Callee LOAD operation is unavailable";
    const auto access = std::ranges::find_if(owner->graph->memory_accesses, [&](const auto& candidate) {
        return candidate.operation == operation->id && !candidate.is_write;
    });
    if (access == owner->graph->memory_accesses.end())
        return "Callee operation has no LOAD access record";
    return "M" + std::to_string(access->id) + " / " + owner->input.function.name + " O" +
           std::to_string(operation->id) + " LOAD";
}

/// Formats exact caller STORE operations retained in call-input query provenance.
/// @param observation Call-site query envelope whose alternatives contain operation provenance.
/// @param functions Report records used to find local memory accesses and fixture aliases.
/// @return De-duplicated caller STORE locations, or a note when no exact STORE was proven.
[[nodiscard]] std::string call_input_store_evidence_text(
    const GlobalDfgCallInputReportObservation& observation,
    std::span<const GlobalDfgReportFunction> functions) {
    std::set<std::string> stores;
    for (const auto& alternative : observation.result.alternatives) {
        for (const auto& reference : alternative.provenance) {
            // STORE evidence is an operation reference; value references cannot identify a memory write location.
            if (!reference.is_operation)
                continue;
            const auto* owner = find_report_function(functions, reference.function, reference.graph_version);
            // Keep references outside this report's selected function set out of the local evidence column.
            if (!owner)
                continue;
            const auto access = std::ranges::find_if(owner->graph->memory_accesses, [&](const auto& candidate) {
                return candidate.operation == reference.id && candidate.is_write;
            });
            if (access == owner->graph->memory_accesses.end())
                continue;

            std::string location = "address unresolved";
            if (access->normalized_base) {
                location = "[" + storage_text(*access->normalized_base, owner->register_names);
                if (access->normalized_offset && *access->normalized_offset != 0) {
                    const auto offset = *access->normalized_offset;
                    // This form also handles INT64_MIN without overflowing a signed negation.
                    const auto magnitude = offset < 0
                                               ? static_cast<std::uint64_t>(-(offset + 1)) + 1U
                                               : static_cast<std::uint64_t>(offset);
                    location += offset < 0 ? " - 0x" : " + 0x";
                    location += std::format("{:x}", magnitude);
                }
                location += "]";
            }
            const auto operation = std::ranges::find(owner->graph->operations, reference.id,
                                                     &recode::core::contracts::GlobalDfgOperation::id);
            const auto opcode = operation == owner->graph->operations.end()
                                    ? std::string{"STORE"}
                                    : std::string{recode::core::pcode_opcode_name(operation->low_pcode.opcode)};
            stores.insert(owner->input.function.name + " O" + std::to_string(reference.id) + " " + opcode +
                          " at " + location);
        }
    }
    // An empty store set is evidence that the result needs another explanation, not permission to guess a source.
    if (stores.empty())
        return "No exact caller STORE in query provenance";
    std::string text;
    for (const auto& store : stores) {
        if (!text.empty())
            text += "<br/>";
        text += markdown_cell(store);
    }
    return text;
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

/// Adds only non-normal transfer tags to CFG labels so ordinary historical report snapshots remain unchanged.
/// @param kind Typed control-transfer meaning retained by the Global DFG edge.
/// @return Empty text for normal flow, or a readable exceptional/non-returning route suffix.
[[nodiscard]] std::string_view transfer_kind_suffix(
    recode::core::contracts::GlobalDfgControlTransferKind kind) {
    using recode::core::contracts::GlobalDfgControlTransferKind;
    switch (kind) {
        case GlobalDfgControlTransferKind::normal:
            return {};
        case GlobalDfgControlTransferKind::exceptional:
            return " / exceptional";
        case GlobalDfgControlTransferKind::non_returning:
            return " / no return";
    }
    return " / unknown transfer";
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

/// Writes compact, numerically ordered local-entry read facts while retaining exact-range distinctions.
/// @param output Markdown stream receiving the per-function read-certainty table.
/// @param graph Function-local graph with exact-range and byte-slice summaries.
/// @param register_names Fixture aliases used to make register coordinates understandable.
/// @return No value; adjacent byte facts are grouped only when every byte has the same proof state.
void write_input_summary_table(
    std::ostream& output, const recode::core::contracts::GlobalDfgLocalGraph& graph,
    const std::map<std::string, std::string>& register_names) {
    using recode::core::contracts::GlobalDfgInputSummary;
    using recode::core::contracts::GlobalDfgProofState;
    std::vector<GlobalDfgInputSummary> byte_summaries;
    std::vector<std::pair<GlobalDfgInputSummary, std::string>> display_rows;
    for (const auto& summary : graph.input_summaries) {
        if (summary.storage.size == 1U) {
            byte_summaries.push_back(summary);
            continue;
        }
        // Wider facts remain visible because a whole-range query can have a different certainty than its bytes.
        display_rows.emplace_back(summary, "Exact tracked range");
    }
    const auto storage_order = [](const GlobalDfgInputSummary& left, const GlobalDfgInputSummary& right) {
        const auto left_space = left.storage.space.name();
        const auto right_space = right.storage.space.name();
        if (left_space != right_space)
            return left_space < right_space;
        if (left.storage.offset != right.storage.offset)
            return left.storage.offset < right.storage.offset;
        if (left.storage.size != right.storage.size)
            return left.storage.size < right.storage.size;
        return static_cast<std::uint8_t>(left.state) < static_cast<std::uint8_t>(right.state);
    };
    std::ranges::sort(byte_summaries, storage_order);
    const auto starts_alias_boundary = [&](const recode::core::StorageLocation& candidate) {
        if (candidate.space.name() != "register")
            return false;
        for (const auto& [identity, alias] : register_names) {
            static_cast<void>(alias);
            const auto range = register_alias_range(identity);
            if (!range)
                continue;
            const auto [alias_offset, alias_width] = *range;
            if (alias_offset > std::numeric_limits<std::uint64_t>::max() - alias_width)
                continue;
            // Keep adjacent architectural aliases such as R8 and R9 separate even when their proof states match.
            if (candidate.offset == alias_offset || candidate.offset == alias_offset + alias_width)
                return true;
        }
        return false;
    };

    // Coalesce only adjacent one-byte facts with equal states; the alias-boundary check preserves recognizable names.
    for (std::size_t first = 0U; first < byte_summaries.size();) {
        auto merged = byte_summaries[first];
        std::size_t next = first + 1U;
        std::uint32_t byte_count = 1U;
        while (next < byte_summaries.size()) {
            const auto& candidate = byte_summaries[next];
            const bool same_space = candidate.storage.space == merged.storage.space;
            const bool same_state = candidate.state == merged.state;
            const bool adjacent = merged.storage.offset <= std::numeric_limits<std::uint64_t>::max() - byte_count &&
                                  candidate.storage.offset == merged.storage.offset + byte_count;
            if (!same_space || !same_state || !adjacent || starts_alias_boundary(candidate.storage) ||
                candidate.storage.size != 1U ||
                byte_count == std::numeric_limits<std::uint32_t>::max())
                break;
            ++byte_count;
            ++next;
        }
        merged.storage.size = byte_count;

        auto exact_range = std::ranges::find_if(display_rows, [&](const auto& row) {
            return row.first.storage == merged.storage;
        });
        if (exact_range != display_rows.end() && exact_range->first.state == merged.state) {
            // Avoid duplicate rows only when both the full range and every constituent byte say the same thing.
            exact_range->second = "Exact range and " + std::to_string(byte_count) +
                                  (byte_count == 1U ? " byte fact agree" : " byte facts agree");
        } else {
            // A same-sized row with a different state is useful evidence of precision loss, so keep both results.
            const auto count_text = std::to_string(byte_count);
            std::string evidence = byte_count == 1U ? "Single byte-level fact" : count_text + " adjacent byte-level facts";
            if (exact_range != display_rows.end())
                evidence += "; every byte is " + std::string{proof_state_text(merged.state)};
            display_rows.emplace_back(merged, std::move(evidence));
        }
        first = next;
    }

    std::ranges::sort(display_rows, [&](const auto& left, const auto& right) {
        if (storage_order(left.first, right.first))
            return true;
        if (storage_order(right.first, left.first))
            return false;
        return left.second < right.second;
    });
    output << "### Local entry-read certainty by storage range\n\n";
    output << "| Entry storage range | Local entry-read certainty | Evidence granularity |\n"
              "|---|---|---|\n";
    for (const auto& [summary, evidence] : display_rows)
        output << "| " << markdown_cell(read_storage_text(summary.storage, register_names)) << " | "
               << proof_state_text(summary.state) << " | " << markdown_cell(evidence) << " |\n";
}

/// Writes the visual palette for semantic DFG node classes used by one Mermaid diagram.
/// @param output Destination stream containing the current Mermaid diagram.
/// @param classes Category classes actually assigned in that diagram.
/// @return No value; unrecognized classes are ignored so unrelated diagram node styles stay untouched.
void write_mermaid_dfg_node_styles(std::ostream& output, const std::set<std::string>& classes) {
    for (const auto& style : classes) {
        if (style == "constantValue")
            output << "classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;\n";
        else if (style == "constantValueOrigin")
            output << "classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;\n";
        else if (style == "entryPoint")
            output << "classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;\n";
        else if (style == "entryPointOrigin")
            output << "classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;\n";
        else if (style == "globalMemory")
            output << "classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;\n";
        else if (style == "globalMemoryOrigin")
            output << "classDef globalMemoryOrigin fill:#cfe2f3,stroke:#d98200,stroke-width:3px,color:#222;\n";
        else if (style == "loadStoreOperation")
            output << "classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;\n";
        else if (style == "loadStoreOperationOrigin")
            output << "classDef loadStoreOperationOrigin fill:#d9ead3,stroke:#d98200,stroke-width:3px,color:#222;\n";
        else if (style == "traversalOrigin" || style == "valueFlowOrigin")
            output << "classDef " << style << " fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;\n";
    }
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
           << "; incomplete CFG: " << (graph.cfg_incomplete ? "yes" : "no");
    if (record.input.memory_big_endian)
        output << "; data byte order: " << (*record.input.memory_big_endian ? "big endian" : "little endian");
    output << ".\n\n";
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
    if (!record.machine_data_regions.empty() || !record.machine_data_relocations.empty()) {
        output << "\n### Installed machine-image inputs\n\n"
                  "These exact bytes and relocation formulas were installed in the shared Global DFG image "
                  "snapshot. They are machine evidence consumed by bounded LOAD evaluation; the source sketch "
                  "does not supply their values.\n\n"
                  "| Start | Size | Bytes | Permissions | Byte order |\n"
                  "|---|---:|---|---|---|\n";
        for (const auto& region : record.machine_data_regions) {
            std::string bytes;
            bytes.reserve(region.bytes.size() * 2U);
            for (const auto byte : region.bytes)
                bytes += std::format("{:02x}", byte);
            const auto byte_order = !region.memory_big_endian ? "unspecified"
                : (*region.memory_big_endian ? "big-endian" : "little-endian");
            output << "| `" << address_text(region.start) << "` | " << region.bytes.size() << " | `"
                   << bytes << "` | " << (region.read_only ? "read-only" : "writable") << ", "
                   << (region.executable ? "executable" : "non-executable") << " | " << byte_order << " |\n";
        }
        if (!record.machine_data_relocations.empty()) {
            output << "\n| Relocation place | Width | Formula | Target | Addend |\n"
                      "|---|---:|---|---|---:|\n";
            for (const auto& relocation : record.machine_data_relocations) {
                std::string_view formula{"invalid"};
                switch (relocation.kind) {
                    case recode::core::contracts::GlobalDfgRelocationKind::absolute:
                        formula = "absolute";
                        break;
                    case recode::core::contracts::GlobalDfgRelocationKind::relative_to_place:
                        formula = "relative-to-place";
                        break;
                    case recode::core::contracts::GlobalDfgRelocationKind::image_relative:
                        formula = "image-relative";
                        break;
                    case recode::core::contracts::GlobalDfgRelocationKind::unknown:
                        formula = "unknown";
                        break;
                }
                output << "| `" << address_text(relocation.place) << "` | "
                       << static_cast<unsigned>(relocation.width_bytes) << " bytes | " << formula << " | ";
                if (relocation.target)
                    output << "`" << address_text(*relocation.target) << "`";
                else
                    output << "unresolved";
                output << " | " << relocation.addend << " |\n";
            }
        }
        output << "\n";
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
            predicate += transfer_kind_suffix(edge.transfer_kind);
            if (edge.case_value)
                predicate += " " + std::to_string(*edge.case_value);
            output << "F" << function_index << "_B" << edge.source << " -->|e" << edge.id << " "
                   << predicate << " / in-slot " << edge.incoming_ordinal.value_or(0U) << "| F"
                   << function_index << "_B" << *edge.destination << "\n";
        } else if (edge.external_target) {
            output << "F" << function_index << "_EXT" << edge.id << "[\"external "
                   << mermaid_label(address_text(*edge.external_target)) << "\"]\n";
            output << "F" << function_index << "_B" << edge.source << " -->|e" << edge.id << " "
                   << predicate_text(edge.predicate) << transfer_kind_suffix(edge.transfer_kind)
                   << "| F" << function_index << "_EXT" << edge.id << "\n";
        } else {
            output << "F" << function_index << "_B" << edge.source << " -->|e" << edge.id
                   << " unresolved target| F" << function_index << "_UNKNOWN([unknown successor])\n";
        }
    }
    const std::set<std::string> cfg_node_styles{"entryPoint"};
    output << "class F" << function_index << "_ENTRY entryPoint;\n";
    write_mermaid_dfg_node_styles(output, cfg_node_styles);
    output << std::string(3, static_cast<char>(96)) << "\n\n";
    output << "<details>\n<summary>CFG edge table</summary>\n\n";
    output << "| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |\n"
              "|---:|---:|---:|---:|---:|---|---|---|\n";
    for (const auto& edge : graph.cfg_edges) {
        auto predicate = std::string{predicate_text(edge.predicate)};
        predicate += transfer_kind_suffix(edge.transfer_kind);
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
    const auto write_local_dfg_diagram = [&] {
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
        std::set<std::string> local_dfg_node_styles;
        for (const auto& value : graph.values) {
            if (is_collapsed_storage_value(value))
                continue;
            std::string label = "V" + std::to_string(value.id) + " " + std::string{value_kind_text(value.kind)};
            if (value.storage)
                label += "\\n" + storage_text(*value.storage, register_names);
            if (value.constant_value)
                label += "\\n0x" + std::format("{:x}", *value.constant_value);
            const auto value_id = "F" + std::to_string(function_index) + "_V" + std::to_string(value.id);
            output << value_id << "[\"" << mermaid_label(label) << "\"]\n";
            if (value.kind == GlobalDfgValueKind::constant) {
                output << "class " << value_id << " constantValue;\n";
                local_dfg_node_styles.insert("constantValue");
            } else if (value.kind == GlobalDfgValueKind::local_entry) {
                output << "class " << value_id << " entryPoint;\n";
                local_dfg_node_styles.insert("entryPoint");
            }
        }
        for (const auto& operation : graph.operations) {
            const auto operation_label = "O" + std::to_string(operation.id) + " " +
                                         std::string{recode::core::pcode_opcode_name(operation.low_pcode.opcode)} +
                                         "\\nB" + std::to_string(operation.parent_block);
            const auto operation_id = "F" + std::to_string(function_index) + "_O" + std::to_string(operation.id);
            output << operation_id << "[\"" << mermaid_label(operation_label) << "\"]\n";
            if (operation.low_pcode.opcode == recode::core::PcodeOpcode::load ||
                operation.low_pcode.opcode == recode::core::PcodeOpcode::store) {
                output << "class " << operation_id << " loadStoreOperation;\n";
                local_dfg_node_styles.insert("loadStoreOperation");
            }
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
        // Absolute-address memory vertices make the shared location visible beside each local LOAD or STORE operation.
        std::set<std::string> emitted_global_memory_nodes;
        for (const auto& access : graph.memory_accesses) {
            const auto interval = absolute_global_memory_range(access);
            if (!interval || !access.memory_space)
                continue;
            const auto& [start, end] = *interval;
            const auto space_id = mermaid_identifier_component(access.memory_space->name());
            const auto memory_id = "F" + std::to_string(function_index) + "_GM_" + space_id + "_" +
                                   std::to_string(start) + "_" + std::to_string(end - start);
            if (emitted_global_memory_nodes.insert(memory_id).second) {
                const auto memory_label = "GLOBAL " + access.memory_space->name() + " [0x" +
                                          std::format("{:x}", start) + ", 0x" + std::format("{:x}", end) + ")";
                output << memory_id << "{{\"" << mermaid_label(memory_label) << "\"}}\n";
                output << "class " << memory_id << " globalMemory;\n";
                local_dfg_node_styles.insert("globalMemory");
            }
            const auto operation_id = "F" + std::to_string(function_index) + "_O" + std::to_string(access.operation);
            const auto edge_label = (access.is_write ? "STORE writes " : "LOAD reads ") +
                                    access.memory_space->name() + ":0x" + std::format("{:x}", start) + " (" +
                                    std::to_string(end - start) + " bytes)";
            if (access.is_write)
                output << operation_id << " -->|" << mermaid_label(edge_label, true) << "| " << memory_id << "\n";
            else
                output << memory_id << " -->|" << mermaid_label(edge_label, true) << "| " << operation_id << "\n";
        }
        write_mermaid_dfg_node_styles(output, local_dfg_node_styles);
        output << std::string(3, static_cast<char>(96)) << "\n\n";
    };
    if (graph.operations.size() > record.maximum_local_dfg_diagram_operations) {
        output << "The local graph has " << graph.operations.size()
               << " operations, above this report's Mermaid diagram limit of "
               << record.maximum_local_dfg_diagram_operations
               << ". The full P-code, operation, and SSA tables remain below; selected bounded traversal diagrams "
                  "at the end show representative dependency paths.\n\n";
    } else {
        write_local_dfg_diagram();
    }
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
        auto opcode_label = std::string{recode::core::pcode_opcode_name(operation.low_pcode.opcode)};
        if (operation.low_pcode.volatile_access || operation.low_pcode.atomic_access) {
            opcode_label += " [";
            if (operation.low_pcode.volatile_access)
                opcode_label += "volatile";
            if (operation.low_pcode.volatile_access && operation.low_pcode.atomic_access)
                opcode_label += ", ";
            if (operation.low_pcode.atomic_access)
                opcode_label += "atomic";
            opcode_label += "]";
        }
        output << "| O" << operation.id << " | B" << operation.parent_block << " | "
               << address_text(operation.instruction_address) << " + " << operation.pcode_ordinal << " | "
               << opcode_label << " | " << inputs << " | "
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
    output << "Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` "
              "means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those "
              "parts. Names come only from aliases declared by this integration fixture. An `unnamed register "
              "slice` therefore has a real storage offset and width, but the fixture supplies no portable register "
              "name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical "
              "register.\n\n";
    output << "Each row traces original function-entry bytes to a real Low P-code operand use after following local "
              "SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand "
              "columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY "
              "or PHI, that varnode can differ from the entry-origin slice.\n\n";
    output << "| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |\n"
              "|---|---|---:|---|\n";
    for (const auto& read : graph.local_input_reads) {
        const auto operation = std::ranges::find(graph.operations, read.operation, &GlobalDfgOperation::id);
        std::string consumer = "O" + std::to_string(read.operation) + " (operation unavailable)";
        std::string ssa_operand = "unavailable";
        std::string raw_operand = "unavailable";
        if (operation != graph.operations.end()) {
            consumer = "O" + std::to_string(operation->id) + " " +
                       std::string{recode::core::pcode_opcode_name(operation->low_pcode.opcode)} + " input[" +
                       std::to_string(read.input_ordinal) + "]";
            if (read.input_ordinal < operation->inputs.size())
                ssa_operand = value_id_text(operation->inputs[read.input_ordinal]);
            if (read.input_ordinal < operation->low_pcode.inputs.size())
                raw_operand = read_storage_text(operation->low_pcode.inputs[read.input_ordinal], register_names);
        }
        output << "| " << markdown_cell(read_storage_text(read.storage, register_names)) << " | "
               << markdown_cell(consumer) << " | " << ssa_operand << " | " << markdown_cell(raw_operand) << " |\n";
    }
    output << "\nLocal entry-read certainty asks whether the original value in each tracked function-entry storage range "
              "is consumed within this function before it is overwritten. `must read` means modeled exits require "
              "consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists "
              "but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; "
              "`unknown` means missing CFG or call-effect facts prevent a sound answer. These "
              "are local facts and do not describe a later callee's use. Byte-level facts are grouped only when "
              "adjacent bytes have identical certainty; an exact wider-range result remains separate when its "
              "certainty differs from the constituent bytes.\n\n";
    write_input_summary_table(output, graph, register_names);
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

/// Selects one nonconstant data value that makes a useful entry point for a report's two-way slice.
/// @param functions Local graph records included in the same multi-function report.
/// @return A function-qualified origin, preferring joins or callee inputs that reveal more than one path.
[[nodiscard]] std::optional<recode::core::contracts::GlobalDfgSliceOrigin> select_traversal_origin(
    std::span<const GlobalDfgReportFunction> functions) {
    using recode::core::contracts::GlobalDfgSliceOrigin;
    using recode::core::contracts::GlobalDfgValueKind;
    std::optional<GlobalDfgSliceOrigin> selected;
    std::int64_t best_score = std::numeric_limits<std::int64_t>::min();
    for (const auto& owner : functions) {
        if (!owner.graph)
            continue;
        const bool has_report_caller = std::ranges::any_of(functions, [&](const auto& caller) {
            return std::ranges::any_of(caller.graph->call_boundaries, [&](const auto& call) {
                return call.direct_target == owner.graph->function.entry.offset;
            });
        });
        for (const auto& value : owner.graph->values) {
            if (!value.storage || (value.storage->space.name() != "register" &&
                                   value.storage->space.name() != "unique"))
                continue;
            std::int64_t score = static_cast<std::int64_t>(std::min<std::size_t>(value.uses.size(), 16U)) * 4;
            switch (value.kind) {
            case GlobalDfgValueKind::local_entry:
                score += has_report_caller ? 72 : -12;
                break;
            case GlobalDfgValueKind::phi:
                score += 76 + static_cast<std::int64_t>(value.inputs.size()) * 5;
                break;
            case GlobalDfgValueKind::register_composition:
                score += 64 + static_cast<std::int64_t>(value.inputs.size()) * 3;
                break;
            case GlobalDfgValueKind::operation_output:
                score += 40;
                break;
            case GlobalDfgValueKind::call_effect:
                score += 24;
                break;
            case GlobalDfgValueKind::constant:
            case GlobalDfgValueKind::memory_result:
            case GlobalDfgValueKind::unknown:
                continue;
            }
            score += value.storage->space.name() == "register" ? 12 : 6;
            if (owner.input.effect_profile && owner.input.effect_profile->stack_pointer == value.storage)
                score -= 64;
            if (value.uses.empty())
                score -= 32;
            if (score <= best_score)
                continue;
            best_score = score;
            selected = GlobalDfgSliceOrigin{owner.graph->function, value.id, false, owner.graph->graph_version};
        }
    }
    return selected;
}

/// Gives every traversed local node a stable Mermaid identifier across separate function-local ID spaces.
/// @param node Function/revision-qualified local operation or value.
/// @param functions Graphs rendered by the owning integration report.
/// @return Mermaid-safe identity that cannot collide between functions or node categories.
[[nodiscard]] std::string traversal_node_id(
    const recode::core::contracts::GlobalDfgNodeRef& node,
    std::span<const GlobalDfgReportFunction> functions) {
    if (node.global_memory_location) {
        const auto& location = *node.global_memory_location;
        return "GlobalMemory_" + mermaid_identifier_component(location.memory_space) + "_" +
               std::to_string(location.start_address) + "_" + std::to_string(location.size_bytes);
    }
    for (std::size_t index = 0; index < functions.size(); ++index) {
        const auto& owner = functions[index];
        if (!owner.graph || owner.graph->function != node.function || owner.graph->graph_version != node.graph_version)
            continue;
        return "F" + std::to_string(index) + "_" + (node.is_operation ? "O" : "V") + std::to_string(node.id);
    }
    std::string identity = node.function.entity.value();
    for (auto& character : identity) {
        if (!std::isalnum(static_cast<unsigned char>(character)))
            character = '_';
    }
    return "External_" + identity + "_" + (node.is_operation ? "O" : "V") + std::to_string(node.id) + "_R" +
           std::to_string(node.graph_version);
}

/// Describes an operation or SSA value without relying on a separate traversal-node table.
/// @param node Function/revision-qualified local operation or value.
/// @param functions Graphs rendered by the owning integration report.
/// @return Compact multiline machine-level label used directly inside a Mermaid node.
[[nodiscard]] std::string traversal_node_label(
    const recode::core::contracts::GlobalDfgNodeRef& node,
    std::span<const GlobalDfgReportFunction> functions) {
    using recode::core::contracts::GlobalDfgOperation;
    using recode::core::contracts::GlobalDfgValue;
    if (node.global_memory_location) {
        const auto& location = *node.global_memory_location;
        return "GLOBAL MEMORY / " + location.memory_space + " [0x" +
               std::format("{:x}", location.start_address) + ", 0x" +
               std::format("{:x}", location.start_address + location.size_bytes) + ") / " +
               std::to_string(location.size_bytes) + " bytes";
    }
    const auto* owner = find_report_function(functions, node.function, node.graph_version);
    if (!owner)
        return node.function.entity.value() + " / " + (node.is_operation ? "operation O" : "value V") +
               std::to_string(node.id) + " / graph revision " + std::to_string(node.graph_version);
    if (node.is_operation) {
        const auto operation = std::ranges::find(owner->graph->operations, node.id, &GlobalDfgOperation::id);
        if (operation == owner->graph->operations.end())
            return owner->input.function.name + " / missing operation O" + std::to_string(node.id);
        std::string label = owner->input.function.name + " / O" + std::to_string(operation->id) + " " +
                            std::string{recode::core::pcode_opcode_name(operation->low_pcode.opcode)} + "\n" +
                            address_text(operation->instruction_address);
        if (operation->low_pcode.output)
            label += "\nwrites " + storage_text(*operation->low_pcode.output, owner->register_names);
        if (!operation->low_pcode.inputs.empty()) {
            label += "\ninputs ";
            for (std::size_t ordinal = 0; ordinal < operation->low_pcode.inputs.size(); ++ordinal) {
                if (ordinal != 0U)
                    label += ", ";
                label += storage_text(operation->low_pcode.inputs[ordinal], owner->register_names);
            }
        }
        return label;
    }
    const auto value = std::ranges::find(owner->graph->values, node.id, &GlobalDfgValue::id);
    if (value == owner->graph->values.end())
        return owner->input.function.name + " / missing value V" + std::to_string(node.id);
    std::string label = owner->input.function.name + " / V" + std::to_string(value->id) + " " +
                        std::string{value_kind_text(value->kind)};
    if (value->storage)
        label += "\n" + storage_text(*value->storage, owner->register_names);
    if (value->constant_value)
        label += "\n0x" + std::format("{:x}", *value->constant_value);
    if (value->defining_operation)
        label += "\ndef O" + std::to_string(*value->defining_operation);
    if (value->kind == recode::core::contracts::GlobalDfgValueKind::phi)
        label += "\n" + std::to_string(value->inputs.size()) + " incoming alternatives";
    return label;
}

/// Selects a semantic Mermaid class from the persisted category of a traversed graph node.
/// @param node Function-qualified SSA value, operation, or shared global-memory reference.
/// @param functions Report-owned immutable graph snapshots used to resolve local node categories.
/// @return Stable category class name, or an empty string for node kinds whose default styling must remain unchanged.
[[nodiscard]] std::string traversal_node_style_class(
    const recode::core::contracts::GlobalDfgNodeRef& node,
    std::span<const GlobalDfgReportFunction> functions) {
    using recode::core::contracts::GlobalDfgOperation;
    using recode::core::contracts::GlobalDfgValue;
    using recode::core::contracts::GlobalDfgValueKind;
    if (node.global_memory_location)
        return "globalMemory";
    const auto* owner = find_report_function(functions, node.function, node.graph_version);
    if (!owner)
        return {};
    if (node.is_operation) {
        const auto operation = std::ranges::find(owner->graph->operations, node.id, &GlobalDfgOperation::id);
        if (operation == owner->graph->operations.end())
            return {};
        return operation->low_pcode.opcode == recode::core::PcodeOpcode::load ||
                       operation->low_pcode.opcode == recode::core::PcodeOpcode::store
                   ? "loadStoreOperation"
                   : "";
    }
    const auto value = std::ranges::find(owner->graph->values, node.id, &GlobalDfgValue::id);
    if (value == owner->graph->values.end())
        return {};
    if (value->kind == GlobalDfgValueKind::constant)
        return "constantValue";
    if (value->kind == GlobalDfgValueKind::local_entry)
        return "entryPoint";
    return {};
}

/// Names the typed semantic relationship and proof state shown on a traversal edge.
/// @param kind Relation recorded by the slice engine.
/// @return Stable concise relationship label for a Mermaid edge.
[[nodiscard]] std::string_view traversal_edge_kind_text(recode::core::contracts::GlobalDfgEdgeKind kind) {
    using recode::core::contracts::GlobalDfgEdgeKind;
    switch (kind) {
    case GlobalDfgEdgeKind::value_def_use:
        return "value / def-use";
    case GlobalDfgEdgeKind::phi_incoming:
        return "PHI alternative";
    case GlobalDfgEdgeKind::address_dependence:
        return "address";
    case GlobalDfgEdgeKind::memory_content:
        return "memory contents";
    case GlobalDfgEdgeKind::global_memory_content:
        return "global memory contents";
    case GlobalDfgEdgeKind::control_dependence:
        return "control";
    case GlobalDfgEdgeKind::call_argument_binding:
        return "call input";
    case GlobalDfgEdgeKind::call_effect:
        return "call effect / return state";
    case GlobalDfgEdgeKind::return_continuation:
        return "return continuation";
    case GlobalDfgEdgeKind::may_alias:
        return "may alias";
    case GlobalDfgEdgeKind::must_alias:
        return "must alias";
    case GlobalDfgEdgeKind::unknown_external:
        return "unknown external";
    }
    return "unknown relation";
}

/// Names the certainty attached to a traversed relation.
/// @param certainty Proof state retained by the Global DFG slice.
/// @return Stable short certainty label for the edge.
[[nodiscard]] std::string_view traversal_certainty_text(recode::core::contracts::GlobalDfgProofState certainty) {
    using recode::core::contracts::GlobalDfgProofState;
    switch (certainty) {
    case GlobalDfgProofState::proven_no:
        return "proven no";
    case GlobalDfgProofState::may:
        return "may";
    case GlobalDfgProofState::must:
        return "must";
    case GlobalDfgProofState::unknown:
        return "unknown";
    }
    return "unknown";
}

/// Formats the context retained for one structured traversal frontier.
/// @param frontier Bounded stop point with optional node, selected ranges, predicate, and call route.
/// @param functions Report graph snapshots used to resolve a local node to a readable function label.
/// @return Multiline label suitable for an orange Mermaid frontier node.
[[nodiscard]] std::string traversal_frontier_label(
    const recode::core::contracts::GlobalDfgTraversalFrontier& frontier,
    std::span<const GlobalDfgReportFunction> functions) {
    std::string label{"Traversal frontier\nreason: "};
    label += frontier.reason.empty() ? "unspecified" : frontier.reason;
    if (frontier.node) {
        label += "\nnode: ";
        label += traversal_node_label(*frontier.node, functions);
    } else
        label += "\nscope: traversal result; exact stop node unavailable";
    if (!frontier.ranges.empty()) {
        label += "\nselected bits: ";
        for (std::size_t index = 0U; index < frontier.ranges.size(); ++index) {
            if (index != 0U)
                label += ", ";
            label += "[" + std::to_string(frontier.ranges[index].begin_bit) + "," +
                     std::to_string(frontier.ranges[index].end_bit) + ")";
        }
    }
    if (!frontier.guard.empty() && frontier.guard != "true")
        label += "\nguard: " + normalize_storage_tokens(frontier.guard);
    if (!frontier.call_chain.empty()) {
        label += "\ncall chain: ";
        for (std::size_t index = 0U; index < frontier.call_chain.size(); ++index) {
            if (index != 0U)
                label += " -> ";
            label += frontier.call_chain[index];
        }
    } else if (frontier.call_context_id != 0U) {
        label += "\ncall route id: " + std::to_string(frontier.call_context_id);
        if (frontier.call_chain_truncated)
            label += " (chain omitted; recover through the result call-context table)";
    }
    label += "\ncertainty: ";
    label += traversal_certainty_text(frontier.certainty);
    return label;
}

/// Writes one direction of a bounded traversal as a graph whose links preserve the service's returned alternatives.
/// @param output Destination report stream; the caller owns it and later persists its complete contents.
/// @param heading Markdown subheading distinguishing backward dependencies from forward consumers.
/// @param result Typed traversal result whose node and edge references must stay visible in the diagram.
/// @param origin Selected data value highlighted as the traversal start.
/// @param functions Rendered function snapshots used to resolve stable function names for node labels.
/// @param forward Whether links point from dependency to consumer; false reverses links toward inputs.
/// @return No value; appends one complete Mermaid fence to output.
/// @note The function performs no graph query and preserves partial-result explanations supplied by the service.
void write_traversal_diagram(std::ostringstream& output, std::string_view heading,
                             const recode::core::contracts::GlobalDfgSliceResult& result,
                             const recode::core::contracts::GlobalDfgSliceOrigin& origin,
                             std::span<const GlobalDfgReportFunction> functions, bool forward) {
    using recode::core::contracts::GlobalDfgNodeRef;
    output << "#### " << heading << "\n\n";
    output << "Completeness: **" << (result.incomplete ? "partial" : "complete") << "**; reason: `"
           << markdown_cell(result.incomplete_reason.empty() ? "none" : result.incomplete_reason)
           << "`; traversed states: **" << result.visited_states << "**; nodes: **" << result.nodes.size()
           << "**; edges: **" << result.edges.size() << "**; frontiers: **" << result.frontiers.size()
           << (result.frontiers_truncated ? "+" : "")
           << "**. Arrows show this traversal's direction; dotted edges are "
              "may/unknown alternatives.\n\n";
    output << std::string(3, static_cast<char>(96)) << "mermaid\ngraph LR\n";
    std::vector<GlobalDfgNodeRef> nodes = result.nodes;
    for (const auto& edge : result.edges) {
        if (std::ranges::find(nodes, edge.dependency) == nodes.end())
            nodes.push_back(edge.dependency);
        if (std::ranges::find(nodes, edge.dependent) == nodes.end())
            nodes.push_back(edge.dependent);
    }
    for (const auto& frontier : result.frontiers)
        if (frontier.node && std::ranges::find(nodes, *frontier.node) == nodes.end())
            nodes.push_back(*frontier.node);
    auto origin_reference = recode::core::contracts::GlobalDfgNodeRef{
        origin.function, origin.graph_version.value_or(0U), origin.node, origin.is_operation};
    origin_reference.global_memory_location = origin.global_memory_location;
    const auto origin_id = traversal_node_id(origin_reference, functions);
    std::set<std::string> node_styles;
    std::set<std::string> styled_node_ids;
    for (const auto& node : nodes) {
        const auto id = traversal_node_id(node, functions);
        const auto raw_label = traversal_node_label(node, functions);
        const auto category_style = traversal_node_style_class(node, functions);
        const bool is_origin = origin.global_memory_location
                                   ? node.global_memory_location == origin.global_memory_location
                                   : node.function == origin.function &&
                                         node.graph_version == origin.graph_version.value_or(0U) &&
                                         node.id == origin.node && node.is_operation == origin.is_operation;
        if (is_origin)
            output << id << "((\"" << mermaid_label(raw_label + "\n[TRAVERSAL ORIGIN]") << "\"))\n";
        else if (node.global_memory_location) {
            output << id << "{{\"" << mermaid_label(raw_label) << "\"}}\n";
        } else if (node.is_operation)
            output << id << "[\"" << mermaid_label(raw_label) << "\"]\n";
        else
            output << id << "([\"" << mermaid_label(raw_label) << "\"])\n";
        const auto style = is_origin ? (category_style.empty() ? "traversalOrigin" : category_style + "Origin")
                                     : category_style;
        if (!style.empty()) {
            output << "class " << id << " " << style << ";\n";
            node_styles.insert(style);
            styled_node_ids.insert(id);
        }
    }
    for (const auto& edge : result.edges) {
        const auto& source = forward ? edge.dependency : edge.dependent;
        const auto& destination = forward ? edge.dependent : edge.dependency;
        std::string label{traversal_edge_kind_text(edge.kind)};
        label += " / ";
        label += traversal_certainty_text(edge.certainty);
        if (!edge.guard.empty() && edge.guard != "true")
            label += " / " + normalize_storage_tokens(edge.guard);
        if (!edge.call_chain.empty()) {
            label += " / call chain ";
            for (std::size_t index = 0U; index < edge.call_chain.size(); ++index) {
                if (index != 0U)
                    label += " -> ";
                label += edge.call_chain[index];
            }
        } else if (edge.call_context_id != 0U) {
            label += " / call route id " + std::to_string(edge.call_context_id);
            if (edge.call_chain_truncated)
                label += " (chain omitted; recover through the result call-context table)";
        }
        if (edge.global_memory_location) {
            const auto& location = *edge.global_memory_location;
            label += " / ";
            label += location.memory_space ? location.memory_space->name() : std::string{"memory"};
            label += ":0x" + std::format("{:x}", location.storage.offset);
            label += " (" + std::to_string(location.storage.size) + " bytes)";
        }
        const auto mermaid_edge = edge.certainty == recode::core::contracts::GlobalDfgProofState::must
                                      ? " -->|"
                                      : " -.->|";
        output << traversal_node_id(source, functions) << mermaid_edge << mermaid_label(label, true) << "| "
               << traversal_node_id(destination, functions) << "\n";
    }
    const auto origin_category_style = traversal_node_style_class(origin_reference, functions);
    const auto origin_style = origin_category_style.empty() ? "traversalOrigin" : origin_category_style + "Origin";
    if (!styled_node_ids.contains(origin_id))
        output << "class " << origin_id << " " << origin_style << ";\n";
    node_styles.insert(origin_style);
    write_mermaid_dfg_node_styles(output, node_styles);
    std::vector<std::string> structured_frontier_ids;
    for (std::size_t index = 0U; index < result.frontiers.size(); ++index) {
        const auto& frontier = result.frontiers[index];
        const auto frontier_id = origin_id + (forward ? "_FORWARD_FRONTIER_" : "_BACKWARD_FRONTIER_") +
                                 std::to_string(index);
        output << frontier_id << "{{\"" << mermaid_label(traversal_frontier_label(frontier, functions))
               << "\"}}\n";
        if (frontier.node) {
            // A located frontier extends from its exact service-reported node; an unlocated one stays detached so
            // the diagram does not invent a path from the selected origin to an unknown stop location.
            output << traversal_node_id(*frontier.node, functions)
                   << " -.->|incomplete frontier| " << frontier_id << "\n";
        }
        structured_frontier_ids.push_back(frontier_id);
    }
    if (result.frontiers_truncated) {
        const auto omitted_id = origin_id + (forward ? "_FORWARD_FRONTIERS_OMITTED" : "_BACKWARD_FRONTIERS_OMITTED");
        output << omitted_id << "{{\"Additional frontier locations omitted by the service cap\n"
               << "scope: traversal result; exact stop nodes unavailable\"}}\n";
        structured_frontier_ids.push_back(omitted_id);
    }
    if (result.incomplete && result.frontiers.empty()) {
        const auto note_id = origin_id + (forward ? "_FORWARD_NOTE" : "_BACKWARD_NOTE");
        output << note_id << "{{\"Unresolved remainder: " << mermaid_label(result.incomplete_reason)
               << "\nscope: traversal result; exact stop node unavailable\"}}\n";
        structured_frontier_ids.push_back(note_id);
    }
    output << "classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;\n";
    for (const auto& frontier_id : structured_frontier_ids)
        output << "class " << frontier_id << " traversalFrontier;\n";
    output << std::string(3, static_cast<char>(96)) << "\n\n";
}

/// Names value-flow transformations without confusing influence with copied content.
/// @param semantics Typed relation retained by the service.
/// @return Concise semantic label safe for a rendered route.
[[nodiscard]] std::string_view value_flow_semantics_text(
    recode::core::contracts::GlobalDfgValueFlowSemantics semantics) {
    using recode::core::contracts::GlobalDfgValueFlowSemantics;
    switch (semantics) {
    case GlobalDfgValueFlowSemantics::exact_identity:
        return "exact identity";
    case GlobalDfgValueFlowSemantics::extraction_or_composition:
        return "extract/compose";
    case GlobalDfgValueFlowSemantics::inversion:
        return "bit inversion";
    case GlobalDfgValueFlowSemantics::sign_replication:
        return "sign-bit replication";
    case GlobalDfgValueFlowSemantics::constant_fill:
        return "constant fill";
    case GlobalDfgValueFlowSemantics::computed_dependency:
        return "computed dependency (bits are not equal)";
    case GlobalDfgValueFlowSemantics::unresolved_dependency:
        return "unresolved dependency";
    }
    return "unknown dependency";
}

/// Formats an ordered set of least-significant-bit intervals for edge and node labels.
/// @param ranges Bit ranges returned by the value-flow query.
/// @return Stable half-open interval text such as `[32,64)` or `none`.
[[nodiscard]] std::string value_flow_ranges_text(
    std::span<const recode::core::contracts::GlobalDfgBitRange> ranges) {
    if (ranges.empty())
        return "none";
    std::string text;
    for (const auto& range : ranges) {
        if (!text.empty())
            text += ", ";
        text += "[" + std::to_string(range.begin_bit) + "," + std::to_string(range.end_bit) + ")";
    }
    return text;
}

/// Names a value-flow role so clients can distinguish payload from addressing and selection dependencies.
/// @param role Typed role attached to a service transition.
/// @return Stable English label used in the Mermaid edge legend.
[[nodiscard]] std::string_view value_flow_role_text(
    recode::core::contracts::GlobalDfgValueFlowRole role) {
    using recode::core::contracts::GlobalDfgValueFlowRole;
    switch (role) {
    case GlobalDfgValueFlowRole::payload:
        return "payload";
    case GlobalDfgValueFlowRole::address:
        return "address";
    case GlobalDfgValueFlowRole::selector:
        return "selector";
    case GlobalDfgValueFlowRole::control:
        return "control";
    case GlobalDfgValueFlowRole::unknown:
        return "unknown";
    }
    return "unknown";
}

/// Renders operation-hidden value-flow transitions with explicit endpoint bit ranges and transform witnesses.
/// @param output Destination report stream.
/// @param heading Direction name and result returned by the service.
/// @param result Range transitions reached by one service query.
/// @param origin Selected value and bit intervals used for highlighting.
/// @param functions Graph snapshots used to name local values and operations.
/// @param flow_index Stable diagram prefix within the report.
/// @param forward True when arrows follow source-to-consumer order; false when they follow dependencies upstream.
/// @return No value; writes a graph-only Mermaid diagram and a bounded completeness summary.
void write_value_flow_diagram(std::ostringstream& output, std::string_view heading,
                              const recode::core::contracts::GlobalDfgValueFlowResult& result,
                              const recode::core::contracts::GlobalDfgValueFlowOrigin& origin,
                              std::span<const GlobalDfgReportFunction> functions,
                              std::size_t flow_index, bool forward) {
    using recode::core::contracts::GlobalDfgNodeRef;
    output << "#### " << heading << "\n\n";
    output << "Completeness: **" << (result.incomplete ? "partial" : "complete") << "**; reason: `"
           << markdown_cell(result.incomplete_reason.empty() ? "none" : result.incomplete_reason)
           << "`; visited states: **" << result.visited_states << "**; transitions: **"
           << result.transitions.size() << "**; structured frontiers: **" << result.frontiers.size()
           << (result.frontiers_truncated ? "+" : "")
           << "**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination "
              "bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are "
              "computed, conservative, may, or unresolved relations.\n\n";
    output << std::string(3, static_cast<char>(96)) << "mermaid\ngraph LR\n";
    // Each Mermaid fence gets its own direction suffix so source scans and IDE previews cannot confuse the two
    // diagrams even though Mermaid itself scopes node identities per fence.
    const auto flow_prefix = "VF" + std::to_string(flow_index) + (forward ? "_F" : "_B");
    std::map<std::string, std::pair<std::string, std::string>> nodes;
    std::map<std::string, std::string> node_styles_by_id;
    struct RenderedEdge final {
        std::string source;
        std::string destination;
        std::string label;
        bool exact{};
    };
    std::vector<RenderedEdge> edges;
    const GlobalDfgNodeRef origin_reference{origin.function, origin.graph_version.value_or(0U), origin.value, false};
    std::vector<std::string> origin_ids;
    bool origin_endpoint_seen = false;
    /// Registers a graph value plus its selected range as one visual endpoint.
    /// @param reference Persistent node whose storage/value label is rendered.
    /// @param ranges Bit selection associated with this endpoint.
    /// @return Stable Mermaid ID for the reference/range pair.
    const auto node_id = [&](const GlobalDfgNodeRef& reference,
                             std::span<const recode::core::contracts::GlobalDfgBitRange> ranges) {
        const auto key = traversal_node_id(reference, functions) + "/" + value_flow_ranges_text(ranges);
        const bool same_origin_value = reference.function == origin_reference.function &&
                                       reference.graph_version == origin_reference.graph_version &&
                                       reference.id == origin_reference.id && !reference.is_operation;
        // A transfer may split one wide query origin into several smaller intervals; highlight those intervals
        // separately so the diagram has connected range-specific starts instead of one disconnected whole-value node.
        const bool selected_origin_bits = same_origin_value && !ranges.empty() &&
                                          std::ranges::all_of(ranges, [&](const auto& range) {
                                              return std::ranges::any_of(origin.ranges, [&](const auto& selected) {
                                                  return selected.begin_bit <= range.begin_bit &&
                                                         range.end_bit <= selected.end_bit;
                                              });
                                          });
        std::string id;
        if (const auto found = nodes.find(key); found != nodes.end()) {
            id = found->second.first;
        } else {
            id = flow_prefix + "_N" + std::to_string(nodes.size());
            auto label = traversal_node_label(reference, functions) + "\nselected bits " +
                         value_flow_ranges_text(ranges);
            if (selected_origin_bits)
                label += ranges.size() == origin.ranges.size() &&
                                 std::ranges::equal(ranges, origin.ranges)
                             ? "\n[TRAVERSAL ORIGIN]"
                             : "\n[TRAVERSAL ORIGIN RANGE]";
            nodes.emplace(key, std::pair{id, std::move(label)});
            const auto category_style = traversal_node_style_class(reference, functions);
            if (selected_origin_bits)
                node_styles_by_id.emplace(
                    id, category_style.empty() ? "valueFlowOrigin" : category_style + "Origin");
            else if (!category_style.empty())
                node_styles_by_id.emplace(id, category_style);
        }
        if (selected_origin_bits) {
            origin_endpoint_seen = true;
            if (std::ranges::find(origin_ids, id) == origin_ids.end())
                origin_ids.push_back(id);
        }
        return id;
    };
    std::vector<std::string> frontier_ids;
    for (std::size_t edge_index = 0; edge_index < result.transitions.size(); ++edge_index) {
        const auto& transition = result.transitions[edge_index];
        const auto destination_ranges = std::span{transition.destination_ranges};
        const auto destination_id = node_id(transition.destination, destination_ranges);
        std::string source_id;
        if (transition.source) {
            source_id = node_id(*transition.source, std::span{transition.source_ranges});
        } else {
            source_id = flow_prefix + "_FRONTIER" + std::to_string(edge_index);
            const auto frontier_label = transition.semantics ==
                                                recode::core::contracts::GlobalDfgValueFlowSemantics::constant_fill
                                            ? "Literal/architectural constant source"
                                            : "External or unresolved source frontier";
            nodes.emplace("frontier/" + source_id, std::pair{source_id, frontier_label});
            frontier_ids.push_back(source_id);
        }
        std::string label{value_flow_semantics_text(transition.semantics)};
        label += " / source bits " + value_flow_ranges_text(transition.source_ranges);
        label += " to destination bits " + value_flow_ranges_text(transition.destination_ranges);
        if (transition.operation != recode::core::PcodeOpcode::unknown)
            label += " / " + std::string{recode::core::pcode_opcode_name(transition.operation)};
        label += " / role " + std::string{value_flow_role_text(transition.role)};
        if (transition.constant_bit_value)
            label += std::string{" / fill value "} + (*transition.constant_bit_value ? "1" : "0");
        if (!transition.detail.empty())
            label += " / " + transition.detail;
        if (transition.precision == recode::core::contracts::GlobalDfgValueFlowPrecision::unresolved)
            label += " / mapping unresolved";
        else if (transition.precision == recode::core::contracts::GlobalDfgValueFlowPrecision::conservative_support)
            label += " / conservative support";
        if (transition.certainty != recode::core::contracts::GlobalDfgProofState::must)
            label += " / " + std::string{traversal_certainty_text(transition.certainty)};
        if (!transition.guard.empty() && transition.guard != "true")
            label += " / guard " + normalize_storage_tokens(transition.guard);
        if (!transition.call_chain.empty()) {
            label += " / calls ";
            for (std::size_t index = 0U; index < transition.call_chain.size(); ++index) {
                if (index != 0U)
                    label += " -> ";
                label += transition.call_chain[index];
            }
        }
        if (!transition.witnesses.empty()) {
            label += " / witnessed by ";
            for (std::size_t witness_index = 0U; witness_index < transition.witnesses.size(); ++witness_index) {
                if (witness_index != 0U)
                    label += ", ";
                const auto& witness = transition.witnesses[witness_index];
                const auto witness_owner = std::ranges::find_if(functions, [&](const auto& function) {
                    return function.graph && function.graph->function == witness.function &&
                           function.graph->graph_version == witness.graph_version;
                });
                label += witness_owner == functions.end()
                             ? witness.function.entity.value() + "/" +
                                   (witness.is_operation ? "O" : "V") + std::to_string(witness.id)
                             : (witness.is_operation
                                    ? traversal_node_label(witness, functions)
                                    : witness_owner->input.function.name + "/V" + std::to_string(witness.id));
            }
        }
        edges.push_back(RenderedEdge{forward ? source_id : destination_id,
                                     forward ? destination_id : source_id,
                                     std::move(label),
                                     transition.precision ==
                                             recode::core::contracts::GlobalDfgValueFlowPrecision::exact_mapping &&
                                         transition.certainty == recode::core::contracts::GlobalDfgProofState::must});
    }
    for (std::size_t frontier_index = 0U; frontier_index < result.frontiers.size(); ++frontier_index) {
        const auto& frontier = result.frontiers[frontier_index];
        const auto frontier_id = flow_prefix + "_STOP" +
                                 std::to_string(frontier_index);
        nodes.emplace("frontier/" + frontier_id,
                      std::pair{frontier_id, traversal_frontier_label(frontier, functions)});
        frontier_ids.push_back(frontier_id);
        const auto label = std::string{"incomplete frontier / "} + frontier.reason + " / " +
                           std::string{traversal_certainty_text(frontier.certainty)};
        if (frontier.node) {
            // A located value-flow frontier follows the traversal direction from its stop state; an unlocated
            // result-level frontier remains a standalone note instead of implying an unsupported source node.
            edges.push_back(RenderedEdge{node_id(*frontier.node, std::span{frontier.ranges}), frontier_id, label,
                                         false});
        }
    }
    if (result.frontiers_truncated) {
        const auto frontier_id = flow_prefix + "_FRONTIERS_OMITTED";
        nodes.emplace("frontier/" + frontier_id,
                      std::pair{frontier_id, std::string{
                                                   "Additional frontier locations omitted by service cap\n"
                                                   "scope: traversal result; exact stop nodes unavailable"}});
        frontier_ids.push_back(frontier_id);
    }
    // Keep a visible input/output boundary even when no returned edge touches the selected value.
    if (!origin_endpoint_seen)
        static_cast<void>(node_id(origin_reference, std::span{origin.ranges}));
    for (const auto& [key, item] : nodes) {
        static_cast<void>(key);
        output << item.first << "([\"" << mermaid_label(item.second) << "\"])\n";
    }
    for (const auto& edge : edges)
        output << edge.source << (edge.exact ? " -->|" : " -.->|") << mermaid_label(edge.label, true) << "| "
               << edge.destination << "\n";
    std::set<std::string> value_flow_node_styles;
    for (const auto& [node_id, style] : node_styles_by_id) {
        output << "class " << node_id << " " << style << ";\n";
        value_flow_node_styles.insert(style);
    }
    write_mermaid_dfg_node_styles(output, value_flow_node_styles);
    output << "classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;\n";
    for (const auto& frontier_id : frontier_ids)
        output << "class " << frontier_id << " flowFrontier;\n";
    if (result.incomplete && frontier_ids.empty()) {
        const auto unresolved_id = flow_prefix + "_UNRESOLVED";
        output << unresolved_id << "{{\"Unresolved query remainder: "
               << mermaid_label(result.incomplete_reason.empty() ? "unspecified frontier" : result.incomplete_reason)
               << "\nscope: traversal result; exact stop node unavailable\"}}\n";
        output << "class " << unresolved_id << " flowFrontier;\n";
    }
    output << std::string(3, static_cast<char>(96)) << "\n\n";
}

/// Renders relationships between the report's functions without implying that unresolved targets are known callees.
/// @param service Installed service used to read explicit interprocedural candidate overlays.
/// @param output Destination Markdown stream owned by the complete report generator.
/// @param functions Ordered function snapshots included in this report; their order defines stable Mermaid IDs.
/// @param query_policy Immutable target view used consistently for all rendered call boundaries.
/// @return No value; appends a Mermaid call graph with explicit out-of-report and unresolved target nodes.
/// @note External overlays match exact FunctionKeys; direct constant targets link only when one report graph has the
///       same entry address.
void write_call_graph(const recode::core::contracts::IGlobalDataFlowService& service, std::ostringstream& output,
                      std::span<const GlobalDfgReportFunction> functions,
                      const recode::core::contracts::GlobalDfgQueryPolicy& query_policy) {
    using recode::core::contracts::GlobalDfgCallKind;
    std::map<std::string, recode::core::contracts::GlobalDfgCallTargetSnapshot> target_snapshots;
    for (const auto& function : functions) {
        for (const auto& call : function.graph->call_boundaries) {
            const auto targets = service.get_call_targets(call.id, query_policy);
            if (targets)
                target_snapshots.emplace(call.id, *targets);
        }
    }
    const bool has_explicit_overlays = std::ranges::any_of(target_snapshots, [](const auto& item) {
        return item.second.explicit_overlay;
    });
    output << "## Call graph\n\n";
    if (has_explicit_overlays)
        output << "Each function appears once. Solid edges identify direct targets or externally listed candidates; "
                  "dotted edges retain residual unknown alternatives. Targets outside this report are shown as "
                  "address nodes.\n\n";
    else
        output << "Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, "
                  "or otherwise unresolved targets. A direct target outside this report is shown as an address node.\n\n";
    output << std::string(3, static_cast<char>(96)) << "mermaid\nflowchart TD\n";
    for (std::size_t index = 0; index < functions.size(); ++index) {
        const auto label = functions[index].input.function.name + "\n" +
                           address_text(functions[index].graph->function.entry);
        output << "CALL_F" << index << "([\"" << mermaid_label(label) << "\"])\n";
    }
    for (std::size_t caller_index = 0; caller_index < functions.size(); ++caller_index) {
        const auto& caller = functions[caller_index];
        for (std::size_t call_index = 0; call_index < caller.graph->call_boundaries.size(); ++call_index) {
            const auto& call = caller.graph->call_boundaries[call_index];
            const auto operation = std::ranges::find(caller.graph->operations, call.operation,
                                                     &recode::core::contracts::GlobalDfgOperation::id);
            std::string edge_label = "O" + std::to_string(call.operation);
            if (operation != caller.graph->operations.end())
                edge_label += " at " + address_text(operation->instruction_address);
            const auto target_snapshot = target_snapshots.find(call.id);
            if (target_snapshot != target_snapshots.end() && target_snapshot->second.explicit_overlay) {
                // Render the service's published candidates so an indirect call does not remain a generic unknown
                // node after external analysis has supplied concrete target addresses.
                const auto& targets = target_snapshot->second;
                std::vector<recode::core::Address> rendered_entries;
                for (std::size_t target_index = 0; target_index < targets.functions.size(); ++target_index) {
                    const auto& target = targets.functions[target_index];
                    const auto report_target = std::ranges::find_if(functions, [&](const auto& candidate) {
                        return candidate.graph->function == target;
                    });
                    std::string destination;
                    if (report_target != functions.end()) {
                        destination = "CALL_F" + std::to_string(
                            static_cast<std::size_t>(std::distance(functions.begin(), report_target)));
                    } else {
                        destination = "CALL_EXTERNAL_F" + std::to_string(caller_index) + "_C" +
                                      std::to_string(call_index) + "_T" + std::to_string(target_index);
                        const auto label = target.entity.value() + "\n" + address_text(target.entry);
                        output << destination << "[\"" << mermaid_label(label) << "\"]\n";
                    }
                    rendered_entries.push_back(target.entry);
                    output << "CALL_F" << caller_index << " -->|"
                           << mermaid_label(edge_label + " / listed candidate", true) << "| " << destination << "\n";
                }
                for (std::size_t entry_index = 0; entry_index < targets.entries.size(); ++entry_index) {
                    const auto& entry = targets.entries[entry_index];
                    if (std::ranges::find(rendered_entries, entry) != rendered_entries.end())
                        continue;
                    const auto destination = "CALL_ADDRESS_F" + std::to_string(caller_index) + "_C" +
                                             std::to_string(call_index) + "_A" + std::to_string(entry_index);
                    const auto label = "Candidate entry not installed\n" + address_text(entry);
                    output << destination << "[\"" << mermaid_label(label) << "\"]\n";
                    output << "CALL_F" << caller_index << " -->|"
                           << mermaid_label(edge_label + " / listed address", true) << "| " << destination << "\n";
                }
                if (targets.residual_unknown) {
                    const auto unknown = "CALL_UNKNOWN_F" + std::to_string(caller_index) + "_C" +
                                         std::to_string(call_index);
                    output << unknown << "{{\"Residual target/effect unknown\"}}\n";
                    output << "CALL_F" << caller_index << " -.->|"
                           << mermaid_label(edge_label + " / residual unknown", true) << "| " << unknown << "\n";
                }
                continue;
            }
            std::string target_id;
            bool target_is_proven = false;
            if (call.direct_target) {
                std::optional<std::size_t> matching_function;
                bool ambiguous_target = false;
                for (std::size_t candidate_index = 0; candidate_index < functions.size(); ++candidate_index) {
                    if (functions[candidate_index].graph->function.entry.offset != *call.direct_target)
                        continue;
                    if (matching_function) {
                        ambiguous_target = true;
                        break;
                    }
                    matching_function = candidate_index;
                }
                if (matching_function && !ambiguous_target) {
                    target_id = "CALL_F" + std::to_string(*matching_function);
                    edge_label += call.kind == GlobalDfgCallKind::tail ? " / tail direct" : " / direct";
                    target_is_proven = true;
                } else {
                    target_id = "CALL_OUTSIDE_F" + std::to_string(caller_index) + "_C" +
                                std::to_string(call_index);
                    const auto target_label = ambiguous_target
                                                  ? "Ambiguous report entry for direct target 0x" +
                                                        std::format("{:x}", *call.direct_target)
                                                  : "Direct target outside this report\n0x" +
                                                        std::format("{:x}", *call.direct_target);
                    output << target_id << "[\"" << mermaid_label(target_label) << "\"]\n";
                    edge_label += ambiguous_target ? " / ambiguous direct"
                                                   : call.kind == GlobalDfgCallKind::tail ? " / tail direct"
                                                                                         : " / direct";
                    target_is_proven = !ambiguous_target;
                }
            } else {
                target_id = "CALL_UNKNOWN_F" + std::to_string(caller_index) + "_C" +
                            std::to_string(call_index);
                std::string target_label = call.kind == GlobalDfgCallKind::indirect
                                               ? "Indirect target unresolved"
                                           : call.kind == GlobalDfgCallKind::tail
                                               ? "Tail target unresolved"
                                               : "Call target unresolved";
                output << target_id << "{{\"" << mermaid_label(target_label) << "\"}}\n";
                edge_label += call.kind == GlobalDfgCallKind::indirect ? " / indirect" : " / unresolved";
            }
            output << "CALL_F" << caller_index << (target_is_proven ? " -->|" : " -.->|")
                   << mermaid_label(edge_label, true) << "| " << target_id << "\n";
        }
    }
    output << "classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;\n";
    output << "classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;\n";
    output << "classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;\n";
    for (std::size_t index = 0; index < functions.size(); ++index)
        output << "class CALL_F" << index << " reportFunction;\n";
    for (std::size_t caller_index = 0; caller_index < functions.size(); ++caller_index) {
        const auto& graph = *functions[caller_index].graph;
        for (std::size_t call_index = 0; call_index < graph.call_boundaries.size(); ++call_index) {
            const auto& call = graph.call_boundaries[call_index];
            const auto target_snapshot = target_snapshots.find(call.id);
            if (target_snapshot != target_snapshots.end() && target_snapshot->second.explicit_overlay) {
                const auto& targets = target_snapshot->second;
                std::vector<recode::core::Address> rendered_entries;
                for (std::size_t target_index = 0; target_index < targets.functions.size(); ++target_index) {
                    const auto& target = targets.functions[target_index];
                    const bool included = std::ranges::any_of(functions, [&](const auto& candidate) {
                        return candidate.graph->function == target;
                    });
                    rendered_entries.push_back(target.entry);
                    if (!included)
                        output << "class CALL_EXTERNAL_F" << caller_index << "_C" << call_index << "_T"
                               << target_index << " externalTarget;\n";
                }
                for (std::size_t entry_index = 0; entry_index < targets.entries.size(); ++entry_index) {
                    if (std::ranges::find(rendered_entries, targets.entries[entry_index]) != rendered_entries.end())
                        continue;
                    output << "class CALL_ADDRESS_F" << caller_index << "_C" << call_index << "_A"
                           << entry_index << " externalTarget;\n";
                }
                if (targets.residual_unknown)
                    output << "class CALL_UNKNOWN_F" << caller_index << "_C" << call_index
                           << " unresolvedTarget;\n";
                continue;
            }
            if (call.direct_target) {
                const auto matches = std::ranges::count_if(functions, [&](const auto& candidate) {
                    return candidate.graph->function.entry.offset == *call.direct_target;
                });
                if (matches == 1)
                    continue;
                if (matches == 0)
                    output << "class CALL_OUTSIDE_F" << caller_index << "_C" << call_index
                           << " externalTarget;\n";
                else
                    output << "class CALL_OUTSIDE_F" << caller_index << "_C" << call_index
                           << " unresolvedTarget;\n";
            } else {
                output << "class CALL_UNKNOWN_F" << caller_index << "_C" << call_index
                       << " unresolvedTarget;\n";
            }
        }
    }
    output << std::string(3, static_cast<char>(96)) << "\n\n";
}

/// Produces the complete deterministic Markdown report for one or more local graphs.
/// @param service Installed service whose coherent target snapshots define interprocedural call-graph edges.
/// @param test_name Stable report and integration-case identity.
/// @param description Behavior represented by the input functions.
/// @param functions Exact input/graph pairs to visualize in order.
/// @param observations Query traces and expected semantics asserted by the integration case.
/// @param context_observations Typed context-query envelopes rendered as rows with revisions and completeness.
/// @param call_input_observations Typed caller-state resolutions for explicitly demanded callee-entry locations.
/// @param traversal_observations Both bounded slice results for every selected value origin.
/// @param value_flow_observations Optional transparent bit-range routes, kept last in each report.
/// @param query_policy Target overlay and budgets shared by the report's call graph and traversal queries.
/// @return Complete Markdown text with raw input, tables, and visual graph diagrams.
[[nodiscard]] std::string generate_report(
    const recode::core::contracts::IGlobalDataFlowService& service, std::string_view test_name,
    std::string_view description,
    std::span<const GlobalDfgReportFunction> functions, std::span<const std::string> observations,
    std::span<const GlobalDfgContextReportObservation> context_observations,
    std::span<const GlobalDfgCallInputReportObservation> call_input_observations,
    std::span<const GlobalDfgTraversalReportObservation> traversal_observations,
    std::span<const GlobalDfgValueFlowReportObservation> value_flow_observations,
    const recode::core::contracts::GlobalDfgQueryPolicy& query_policy) {
    using recode::core::contracts::GlobalDfgRegisterWriteMode;
    std::ostringstream output;
    output << "# Global DFG Integration Report: " << test_name << "\n\n" << description << "\n\n";
    write_call_graph(service, output, functions, query_policy);
    if (query_policy.analysis_target_overlay) {
        output << "## Analysis-owned target view\n\n"
               << "Interprocedural queries use immutable view `"
               << markdown_cell(query_policy.analysis_target_overlay->session_identity)
               << "` (epoch " << query_policy.analysis_target_overlay->epoch << ") pinned to Global DFG target revision "
               << query_policy.analysis_target_overlay->source_target_snapshot_version << ". This view supplies the "
                  "call graph and traversal queries without publishing derived rows into the shared target registry.\n\n";
    }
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
    if (std::ranges::any_of(functions, [](const auto& record) {
            return record.graph->calling_convention_profile.has_value();
        })) {
        /// Names the physical value class retained by the resolved profile without implying a source type.
        /// @param value_class ABI register class stored on one positional slot.
        /// @return Stable class label for the report table.
        const auto value_class_text = [](recode::core::AbiValueClass value_class) -> std::string_view {
            switch (value_class) {
                case recode::core::AbiValueClass::integer_or_pointer:
                    return "integer/pointer";
                case recode::core::AbiValueClass::floating_point:
                    return "scalar float";
                case recode::core::AbiValueClass::vector:
                    return "vector";
            }
            return "unknown";
        };
        output << "### Resolved function calling conventions\n\n";
        output << "The service applies an explicit profile when one is configured. Register rows show the profile's "
                  "physical argument alternatives; stack offsets are relative to callee entry RSP and therefore "
                  "include the return-address slot. A service default is copied into each built graph, while an "
                  "input-level profile overrides it.\n\n";
        output << "| Function | Profile source | Profile | Argument register alternatives | Return registers | "
                  "Shadow space | First stack argument | Preserved registers |\n"
                  "|---|---|---|---|---|---:|---|---|\n";
        for (const auto& record : functions) {
            const auto& profile = record.graph->calling_convention_profile;
            if (!profile)
                continue;
            std::string argument_slots;
            for (const auto& slot : profile->argument_register_slots) {
                if (!argument_slots.empty())
                    argument_slots += "<br/>";
                argument_slots += "#" + std::to_string(slot.ordinal) + " " +
                                  std::string{value_class_text(slot.value_class)} + ": " +
                                  read_storage_text(slot.storage, record.register_names);
            }
            std::string return_slots;
            for (const auto& slot : profile->return_register_slots) {
                if (!return_slots.empty())
                    return_slots += "<br/>";
                return_slots += std::string{value_class_text(slot.value_class)} + ": " +
                                read_storage_text(slot.storage, record.register_names);
            }
            std::string preserved_registers;
            for (const auto& storage : profile->callee_preserved_registers) {
                if (!preserved_registers.empty())
                    preserved_registers += ", ";
                preserved_registers += read_storage_text(storage, record.register_names);
            }
            output << "| " << markdown_cell(record.input.function.name) << " | "
                   << (record.input.calling_convention_profile ? "function override" : "service default") << " | `"
                   << markdown_cell(profile->id) << "` | "
                   << (argument_slots.empty() ? "none" : argument_slots) << " | "
                   << (return_slots.empty() ? "none" : return_slots) << " | " << profile->shadow_space_bytes
                   << " bytes | entry RSP + `0x" << std::format("{:x}",
                                                                  profile->first_stack_argument_offset_from_entry_sp)
                   << "`, alignment " << profile->stack_argument_alignment << " bytes | "
                   << (preserved_registers.empty() ? "none" : preserved_registers) << " |\n";
        }
        output << "\n";
    }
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
    if (observations.empty() && context_observations.empty() && call_input_observations.empty())
        output << "No interprocedural query was required for this report.\n\n";
    else {
        for (const auto& observation : observations)
            output << "- " << observation << "\n";
        if (!call_input_observations.empty()) {
            output << "\n### Interprocedural call input resolution\n\n";
            output << "These rows show demand-driven `resolve_call_input` results for ABI-selected register "
                      "arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes "
                      "remain memory reads in the local graph rather than fabricated entry registers; the query "
                      "shows the caller-side source and the exact callee `LOAD` when that route is available. "
                      "Potential locations are not eagerly materialized as persistent entry nodes.\n\n";
            output << "| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | "
                      "Caller STORE evidence | Result |\n"
                      "|---|---|---|---|---|---|---|\n";
            for (const auto& observation : call_input_observations) {
                std::string values;
                for (const auto& alternative : observation.result.alternatives) {
                    if (!values.empty())
                        values += "<br/>";
                    values += call_input_value_text(alternative.value, functions);
                    // Tautological guards add noise; retain every nontrivial path condition beside its value.
                    if (alternative.guard != "true")
                        values += " when `" + markdown_cell(alternative.guard) + "`";
                }
                if (values.empty())
                    values = "No reaching alternatives";
                std::string completeness = observation.result.has_unresolved_remainder ? "partial" : "complete";
                if (!observation.result.incomplete_reason.empty())
                    completeness += " (`" + markdown_cell(observation.result.incomplete_reason) + "`)";
                output << "| " << markdown_cell(observation.call_site) << " | "
                       << markdown_cell(observation.callee_function) << " | `"
                       << markdown_cell(call_input_location_text(observation, functions)) << "` | "
                       << call_input_load_text(observation, functions) << " | " << values << " | "
                       << call_input_store_evidence_text(observation, functions) << " | "
                       << completeness << " |\n";
            }
        }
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
    output << "\n";
    output << "## DFG traversal\n\n";
    output << "Each diagram starts at a selected register, unique-space, or constant-space value and follows every "
              "dependency edge "
              "returned by the bounded service query. Backward arrows point toward inputs; forward arrows point "
              "toward consumers and call effects. A partial marker identifies any budget or modeling limit; the "
              "diagrams show every edge the service returned, with no separate node inventory.\n\n";
    for (std::size_t index = 0; index < traversal_observations.size(); ++index) {
        const auto& traversal = traversal_observations[index];
        output << "### Traversal " << index + 1U << ": " << markdown_cell(traversal.label) << "\n\n";
        write_traversal_diagram(output, "Backward traversal", traversal.backward, traversal.origin, functions, false);
        write_traversal_diagram(output, "Forward traversal", traversal.forward, traversal.origin, functions, true);
    }
    if (traversal_observations.empty())
        output << "No eligible data value was available for traversal.\n\n";
    if (!value_flow_observations.empty()) {
        output << "### Transparent bit-range value flow\n\n";
        output << "The service keeps every P-code operation in the canonical graph, then returns these compact routes "
                  "with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from "
                  "bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep "
                  "canonical source-to-destination ranges even when backward arrows run toward the source. Constant "
                  "fill edges state whether the selected destination bits are zero or one. When an operation splits "
                  "the selected interval, each connected origin subrange is highlighted separately. `computed dependency` "
                  "means the bits can influence a result; it never means that the source and destination bits are "
                  "equal.\n\n";
        for (std::size_t index = 0; index < value_flow_observations.size(); ++index) {
            const auto& flow = value_flow_observations[index];
            output << "#### Value-flow selection " << index + 1U << ": " << markdown_cell(flow.label) << "\n\n";
            write_value_flow_diagram(output, "Backward value-flow traversal", flow.backward, flow.origin,
                                     functions, index, false);
            write_value_flow_diagram(output, "Forward value-flow traversal", flow.forward, flow.origin,
                                     functions, index, true);
        }
    }
    return output.str();
}

/// Selects a stable report subdirectory from an integration-case identity.
/// @param test_name Existing deterministic report stem.
/// @return Stable semantic category shared by ordinary and class-recovery report writers.
export [[nodiscard]] std::string_view report_category_for_name(std::string_view test_name) noexcept;

/// Generates, saves, and complete-text-compares a multi-function Global DFG report.
/// @param service Installed project-local service used to execute both bounded traversal directions.
/// @param test_name Stable filename stem for the generated Markdown report.
/// @param description Human-readable behavior covered by the fixture.
/// @param functions Exact input/graph pairs and explanatory C source sketches that must appear in the report.
/// @param observations Selected query traces and expected semantic observations.
/// @param update_golden Legacy per-test switch retained for call-site compatibility; CMake snapshot mode is authoritative.
/// @param context_observations Typed context results whose complete envelopes are rendered and reviewed.
/// @param call_input_observations Typed caller-state resolutions rendered as storage-to-source rows.
/// @param traversal_origins Optional data values selected by the owning fixture; automatic selection is used when empty.
/// @param trim_terminal_blank_line True to remove one extra terminal Markdown blank line for a new standalone golden.
/// @param value_flow_origins Explicit value/range selections rendered as operation-transparent route diagrams.
/// @param report_roots Optional per-example report roots; defaults to the Global DFG suite's shared roots.
/// @param query_policy Optional query-local target view applied to call, slice, and value-flow queries.
/// @param value_flow_policy Optional switches for address, selector, and control dependencies in value-flow diagrams.
/// @return No value; GoogleTest records write, read, or full-text comparison failures.
export void verify_function_report(const recode::core::contracts::IGlobalDataFlowService& service,
                                   std::string test_name, std::string description,
                                   std::vector<GlobalDfgReportFunction> functions,
                                   std::vector<std::string> observations = {}, bool update_golden = false,
                                   std::vector<GlobalDfgContextReportObservation> context_observations = {},
                                   std::vector<GlobalDfgCallInputReportObservation> call_input_observations = {},
                                   std::vector<recode::core::contracts::GlobalDfgSliceOrigin> traversal_origins = {},
                                   bool trim_terminal_blank_line = false,
                                   std::vector<recode::core::contracts::GlobalDfgValueFlowOrigin> value_flow_origins = {},
                                   std::optional<GlobalDfgReportRoots> report_roots = std::nullopt,
                                   recode::core::contracts::GlobalDfgQueryPolicy query_policy = {},
                                   recode::core::contracts::GlobalDfgValueFlowPolicy value_flow_policy = {}) {
    ASSERT_FALSE(test_name.empty());
    ASSERT_FALSE(functions.empty());
    ASSERT_TRUE(std::ranges::all_of(functions, [](const auto& function) {
        return function.graph != nullptr && !function.c_source.empty();
    }));
    if (traversal_origins.empty()) {
        const auto selected = select_traversal_origin(functions);
        ASSERT_TRUE(selected) << "Every report fixture must expose at least one register/unique traversal origin.";
        traversal_origins.push_back(*selected);
    }
    std::vector<GlobalDfgTraversalReportObservation> traversal_observations;
    traversal_observations.reserve(traversal_origins.size());
    for (const auto& origin : traversal_origins) {
        if (origin.global_memory_location) {
            // A shared memory origin has no single function owner, so validate it by its canonical address range.
            const auto& location = *origin.global_memory_location;
            GlobalDfgTraversalReportObservation observation;
            observation.label = "GLOBAL MEMORY / " + location.memory_space + ":0x" +
                                std::format("{:x}", location.start_address) + " / " +
                                std::to_string(location.size_bytes) + " bytes";
            observation.origin = origin;
            observation.backward = service.backward_slice(origin, query_policy);
            observation.forward = service.forward_slice(origin, query_policy);
            auto expected_origin = recode::core::contracts::GlobalDfgNodeRef{};
            expected_origin.global_memory_location = origin.global_memory_location;
            for (const auto* result : {&observation.backward, &observation.forward}) {
                EXPECT_TRUE(std::ranges::find(result->nodes, expected_origin) != result->nodes.end())
                    << "Each global-memory traversal must retain its shared memory origin vertex.";
                for (const auto& edge : result->edges) {
                    EXPECT_TRUE(std::ranges::find(result->nodes, edge.dependency) != result->nodes.end())
                        << "Every reported dependency endpoint must be part of the returned slice.";
                    EXPECT_TRUE(std::ranges::find(result->nodes, edge.dependent) != result->nodes.end())
                        << "Every reported consumer endpoint must be part of the returned slice.";
                }
            }
            EXPECT_TRUE(!observation.backward.edges.empty() || observation.backward.incomplete)
                << "Backward traversal from a global memory vertex must show writers or an explicit frontier.";
            EXPECT_TRUE(!observation.forward.edges.empty() || observation.forward.incomplete)
                << "Forward traversal from a global memory vertex must show readers or an explicit frontier.";
            traversal_observations.push_back(std::move(observation));
            continue;
        }
        const auto owner_iterator = std::ranges::find_if(functions, [&](const auto& candidate) {
            return candidate.graph && candidate.graph->function == origin.function &&
                   (!origin.graph_version || candidate.graph->graph_version == *origin.graph_version);
        });
        ASSERT_NE(owner_iterator, functions.end()) << "A traversal origin must refer to one graph rendered in this report.";
        const auto* owner = &*owner_iterator;
        const auto value = std::ranges::find(owner->graph->values, origin.node,
                                             &recode::core::contracts::GlobalDfgValue::id);
        ASSERT_FALSE(origin.is_operation) << "Report traversal origins must be data values, not operations.";
        ASSERT_NE(value, owner->graph->values.end());
        ASSERT_TRUE(value->storage);
        ASSERT_TRUE(value->storage->space.name() == "register" || value->storage->space.name() == "unique" ||
                    value->storage->space.name() == "const");
        auto pinned_origin = origin;
        pinned_origin.graph_version = owner->graph->graph_version;
        GlobalDfgTraversalReportObservation observation;
        observation.label = owner->input.function.name + " / V" + std::to_string(value->id) + " " +
                            std::string{value_kind_text(value->kind)} + " / " +
                            storage_text(*value->storage, owner->register_names);
        observation.origin = pinned_origin;
        observation.backward = service.backward_slice(pinned_origin, query_policy);
        observation.forward = service.forward_slice(pinned_origin, query_policy);
        for (const auto* result : {&observation.backward, &observation.forward}) {
            EXPECT_TRUE(std::ranges::find(result->nodes,
                recode::core::contracts::GlobalDfgNodeRef{owner->graph->function, owner->graph->graph_version,
                                                          value->id, false}) != result->nodes.end())
                << "Each traversal must retain its data origin in the returned graph.";
            for (const auto& edge : result->edges) {
                EXPECT_TRUE(std::ranges::find(result->nodes, edge.dependency) != result->nodes.end())
                    << "Every reported dependency endpoint must be part of the returned slice.";
                EXPECT_TRUE(std::ranges::find(result->nodes, edge.dependent) != result->nodes.end())
                    << "Every reported consumer endpoint must be part of the returned slice.";
            }
        }
        // Constants are source-less graph values: a complete empty backward slice is the correct result, while all
        // other data origins must expose a dependency edge or an explicit uncertainty/budget frontier.
        if (value->kind == recode::core::contracts::GlobalDfgValueKind::constant) {
            EXPECT_TRUE(observation.backward.edges.empty())
                << "A constant value must not acquire a fabricated producer edge.";
            EXPECT_FALSE(observation.backward.incomplete)
                << "A constant value has a complete empty backward slice because it has no producer.";
        } else {
            EXPECT_TRUE(!observation.backward.edges.empty() || observation.backward.incomplete)
                << "Backward traversal must expose a path edge or explain why no dependency edge is known.";
        }
        EXPECT_TRUE(!observation.forward.edges.empty() || observation.forward.incomplete)
            << "Forward traversal must expose a path edge or explain why no consumer edge is known.";
        if (value->kind == recode::core::contracts::GlobalDfgValueKind::phi ||
            value->kind == recode::core::contracts::GlobalDfgValueKind::register_composition) {
            const auto origin_ref = recode::core::contracts::GlobalDfgNodeRef{
                owner->graph->function, owner->graph->graph_version, value->id, false};
            const auto expected_kind = value->kind == recode::core::contracts::GlobalDfgValueKind::phi
                                           ? recode::core::contracts::GlobalDfgEdgeKind::phi_incoming
                                           : recode::core::contracts::GlobalDfgEdgeKind::value_def_use;
            for (const auto input_id : value->inputs) {
                const recode::core::contracts::GlobalDfgNodeRef input_ref{
                    owner->graph->function, owner->graph->graph_version, input_id, false};
                EXPECT_TRUE(std::ranges::any_of(observation.backward.edges, [&](const auto& edge) {
                    return edge.dependency == input_ref && edge.dependent == origin_ref &&
                           edge.kind == expected_kind;
                })) << "Backward traversal must include every incoming data alternative of its PHI/composition origin.";
            }
        }
        traversal_observations.push_back(std::move(observation));
    }
    std::vector<GlobalDfgValueFlowReportObservation> value_flow_observations;
    value_flow_observations.reserve(value_flow_origins.size());
    for (auto origin : value_flow_origins) {
        const auto owner = std::ranges::find_if(functions, [&](const auto& candidate) {
            return candidate.graph && candidate.graph->function == origin.function &&
                   (!origin.graph_version || candidate.graph->graph_version == *origin.graph_version);
        });
        ASSERT_NE(owner, functions.end()) << "A value-flow origin must refer to a graph rendered in this report.";
        const auto value = std::ranges::find(owner->graph->values, origin.value,
                                             &recode::core::contracts::GlobalDfgValue::id);
        ASSERT_NE(value, owner->graph->values.end());
        ASSERT_TRUE(value->storage) << "Range-aware report origins require a fixed-width value.";
        origin.graph_version = owner->graph->graph_version;
        const auto origin_width_bits = static_cast<std::uint64_t>(value->storage->size) * 8U;
        ASSERT_LE(origin_width_bits, std::numeric_limits<std::uint32_t>::max())
            << "A report origin must fit the public 32-bit half-open range coordinates.";
        if (origin.ranges.empty())
            origin.ranges.push_back({0U, static_cast<std::uint32_t>(origin_width_bits)});
        std::ranges::sort(origin.ranges, [](const auto& left, const auto& right) {
            return left.begin_bit < right.begin_bit ||
                   (left.begin_bit == right.begin_bit && left.end_bit < right.end_bit);
        });
        std::vector<recode::core::contracts::GlobalDfgBitRange> normalized_origin_ranges;
        for (const auto& range : origin.ranges) {
            ASSERT_TRUE(range.begin_bit < range.end_bit && range.end_bit <= origin_width_bits)
                << "Report-selected bit ranges must be nonempty and stay inside the origin value width.";
            if (!normalized_origin_ranges.empty() && range.begin_bit <= normalized_origin_ranges.back().end_bit)
                normalized_origin_ranges.back().end_bit = std::max(normalized_origin_ranges.back().end_bit,
                                                                   range.end_bit);
            else
                normalized_origin_ranges.push_back(range);
        }
        origin.ranges = std::move(normalized_origin_ranges);
        GlobalDfgValueFlowReportObservation observation;
        observation.origin = origin;
        observation.label = owner->input.function.name + " / V" + std::to_string(value->id) + " / " +
                            storage_text(*value->storage, owner->register_names) + " / selected bits " +
                            value_flow_ranges_text(origin.ranges);
        value_flow_policy.query = query_policy;
        observation.backward = service.backward_value_flow(origin, value_flow_policy);
        observation.forward = service.forward_value_flow(origin, value_flow_policy);
        // The range contract is reviewed at its semantic boundary so computed support cannot be mistaken for copying.
        const auto verify_result = [&](const auto& result) {
            const auto origin_ref = recode::core::contracts::GlobalDfgNodeRef{
                owner->graph->function, owner->graph->graph_version, value->id, false};
            EXPECT_TRUE(std::ranges::find(result.nodes, origin_ref) != result.nodes.end())
                << "A range traversal must retain its selected value origin.";
            for (const auto& transition : result.transitions) {
                if (transition.semantics ==
                        recode::core::contracts::GlobalDfgValueFlowSemantics::computed_dependency)
                    EXPECT_NE(transition.precision,
                              recode::core::contracts::GlobalDfgValueFlowPrecision::exact_mapping)
                        << "Computed arithmetic must never be represented as an exact bit copy.";
                const auto bit_count = [](const auto& ranges) {
                    std::uint64_t total = 0U;
                    for (const auto& range : ranges)
                        total += range.end_bit - range.begin_bit;
                    return total;
                };
                if (transition.precision == recode::core::contracts::GlobalDfgValueFlowPrecision::exact_mapping &&
                    !transition.source_ranges.empty() &&
                    transition.semantics !=
                        recode::core::contracts::GlobalDfgValueFlowSemantics::sign_replication)
                    EXPECT_EQ(bit_count(transition.source_ranges), bit_count(transition.destination_ranges))
                        << "An exact range map must preserve the number of represented bits.";
            }
        };
        verify_result(observation.backward);
        verify_result(observation.forward);
        value_flow_observations.push_back(std::move(observation));
    }
    auto generated = generate_report(service, test_name, description, functions, observations,
                                     context_observations, call_input_observations, traversal_observations,
                                     value_flow_observations, query_policy);
    if (trim_terminal_blank_line && generated.ends_with("\n\n"))
        generated.pop_back();
    // Shape delimiters inside link labels must remain entity-escaped so the Mermaid lexer cannot consume range or guard text.
    const auto unsafe_link_label_line = first_unsafe_mermaid_link_label_line(generated);
    EXPECT_FALSE(unsafe_link_label_line)
        << "A Mermaid edge label has a missing closing delimiter or raw shape token on generated report line "
        << (unsafe_link_label_line ? std::to_string(*unsafe_link_label_line) : "none");
    // Located frontiers must connect to their exact stop node; result-level frontiers must stay detached because
    // connecting them to an origin would invent a path that the service did not identify.
    const auto has_edge_to_mermaid_node = [&](std::string_view destination) {
        std::size_t line_begin = 0U;
        while (line_begin < generated.size()) {
            const auto line_end = generated.find('\n', line_begin);
            const auto line = std::string_view{generated}.substr(
                line_begin, (line_end == std::string::npos ? generated.size() : line_end) - line_begin);
            const bool is_edge = line.find(" -->|") != std::string_view::npos ||
                                 line.find(" -.->|") != std::string_view::npos;
            if (is_edge && line.ends_with(" " + std::string{destination}))
                return true;
            if (line_end == std::string::npos)
                break;
            line_begin = line_end + 1U;
        }
        return false;
    };
    // Checks whether one Mermaid node is declared, independent of its shape, for standalone result-level notes.
    const auto has_mermaid_node_definition = [&](std::string_view node_id) {
        std::size_t line_begin = 0U;
        while (line_begin < generated.size()) {
            const auto line_end = generated.find('\n', line_begin);
            const auto line = std::string_view{generated}.substr(
                line_begin, (line_end == std::string::npos ? generated.size() : line_end) - line_begin);
            if (line.starts_with(node_id) &&
                (line.find("{{") != std::string_view::npos || line.find("([") != std::string_view::npos ||
                 line.find("[\"") != std::string_view::npos))
                return true;
            if (line_end == std::string::npos)
                break;
            line_begin = line_end + 1U;
        }
        return false;
    };
    // Finds any edge reference so an unlocated note cannot accidentally be wired to the origin or another value.
    const auto has_mermaid_edge_reference = [&](std::string_view node_id) {
        std::size_t line_begin = 0U;
        while (line_begin < generated.size()) {
            const auto line_end = generated.find('\n', line_begin);
            const auto line = std::string_view{generated}.substr(
                line_begin, (line_end == std::string::npos ? generated.size() : line_end) - line_begin);
            const auto solid_edge = line.find(" -->|");
            const auto dotted_edge = line.find(" -.->|");
            const auto edge_position = solid_edge == std::string_view::npos
                                          ? dotted_edge
                                          : dotted_edge == std::string_view::npos
                                                ? solid_edge
                                                : std::min(solid_edge, dotted_edge);
            if (edge_position != std::string_view::npos) {
                const auto source = line.substr(0U, edge_position);
                const auto separator = line.rfind("| ");
                const auto destination = separator == std::string_view::npos
                                             ? std::string_view{}
                                             : line.substr(separator + 2U);
                if (source == node_id || destination == node_id)
                    return true;
            }
            if (line_end == std::string::npos)
                break;
            line_begin = line_end + 1U;
        }
        return false;
    };
    for (std::size_t traversal_index = 0U; traversal_index < traversal_observations.size(); ++traversal_index) {
        const auto& traversal = traversal_observations[traversal_index];
        recode::core::contracts::GlobalDfgNodeRef origin_reference{
            traversal.origin.function, traversal.origin.graph_version.value_or(0U), traversal.origin.node,
            traversal.origin.is_operation};
        origin_reference.global_memory_location = traversal.origin.global_memory_location;
        const auto origin_id = traversal_node_id(origin_reference, functions);
        const auto verify_frontier_edges = [&](const auto& result, bool forward) {
            const auto direction = forward ? "_FORWARD_FRONTIER_" : "_BACKWARD_FRONTIER_";
            for (std::size_t frontier_index = 0U; frontier_index < result.frontiers.size(); ++frontier_index) {
                const auto frontier_id = origin_id + direction + std::to_string(frontier_index);
                const auto& frontier = result.frontiers[frontier_index];
                EXPECT_TRUE(has_mermaid_node_definition(frontier_id))
                    << "Traversal frontier " << frontier_id << " must be rendered as a Mermaid node.";
                if (frontier.node) {
                    EXPECT_TRUE(has_edge_to_mermaid_node(frontier_id))
                        << "Located traversal frontier " << frontier_id
                        << " must be connected from its exact stop node.";
                } else {
                    EXPECT_NE(generated.find("scope: traversal result; exact stop node unavailable"),
                              std::string::npos)
                        << "An unlocated traversal frontier must state that it applies to the result as a whole.";
                    EXPECT_FALSE(has_mermaid_edge_reference(frontier_id))
                        << "An unlocated traversal frontier must not be connected to a guessed graph node.";
                }
            }
            if (result.frontiers_truncated) {
                const auto frontier_id = origin_id +
                    (forward ? "_FORWARD_FRONTIERS_OMITTED" : "_BACKWARD_FRONTIERS_OMITTED");
                EXPECT_TRUE(has_mermaid_node_definition(frontier_id))
                    << "The bounded frontier-summary note must be rendered as a Mermaid node.";
                EXPECT_FALSE(has_mermaid_edge_reference(frontier_id))
                    << "A frontier cap has no single exact stop node and must not be linked to the origin.";
            }
        };
        verify_frontier_edges(traversal.backward, false);
        verify_frontier_edges(traversal.forward, true);
    }
    for (std::size_t flow_index = 0U; flow_index < value_flow_observations.size(); ++flow_index) {
        const auto& flow = value_flow_observations[flow_index];
        const auto verify_frontier_edges = [&](const auto& result, bool forward) {
            for (std::size_t frontier_index = 0U; frontier_index < result.frontiers.size(); ++frontier_index) {
                const auto frontier_id = "VF" + std::to_string(flow_index) +
                                         (forward ? "_F_STOP" : "_B_STOP") +
                                         std::to_string(frontier_index);
                const auto& frontier = result.frontiers[frontier_index];
                EXPECT_TRUE(has_mermaid_node_definition(frontier_id))
                    << "Value-flow frontier " << frontier_id << " must be rendered as a Mermaid node.";
                if (frontier.node) {
                    EXPECT_TRUE(has_edge_to_mermaid_node(frontier_id))
                        << "Located value-flow frontier " << frontier_id
                        << " must be connected from its exact stop node.";
                } else {
                    EXPECT_FALSE(has_mermaid_edge_reference(frontier_id))
                        << "An unlocated value-flow frontier must remain detached from guessed graph nodes.";
                }
            }
            if (result.frontiers_truncated) {
                const auto frontier_id = "VF" + std::to_string(flow_index) +
                                         (forward ? "_F_FRONTIERS_OMITTED" : "_B_FRONTIERS_OMITTED");
                EXPECT_TRUE(has_mermaid_node_definition(frontier_id))
                    << "The bounded value-flow frontier note must be rendered as a Mermaid node.";
                EXPECT_FALSE(has_mermaid_edge_reference(frontier_id))
                    << "A value-flow frontier cap must not be connected to a guessed graph node.";
            }
        };
        verify_frontier_edges(flow.backward, false);
        verify_frontier_edges(flow.forward, true);
    }
    // Read tables are a public test artifact: protect their explanations and the link from provenance back to a
    // concrete Low P-code operand so a report cannot regress to opaque storage IDs without failing its owner test.
    EXPECT_NE(generated.find("Entry-origin storage read"), std::string::npos);
    EXPECT_NE(generated.find("Raw Low P-code operand"), std::string::npos);
    EXPECT_NE(generated.find("Local entry-read certainty by storage range"), std::string::npos);
    EXPECT_NE(generated.find("provider-relative byte offsets"), std::string::npos);
    EXPECT_NE(generated.find("## DFG traversal"), std::string::npos);
    EXPECT_NE(generated.find("#### Backward traversal"), std::string::npos);
    EXPECT_NE(generated.find("#### Forward traversal"), std::string::npos);
    const auto call_graph_begin = generated.find("## Call graph");
    const auto analysis_boundary_begin = generated.find("## Analysis boundary");
    ASSERT_NE(call_graph_begin, std::string::npos);
    ASSERT_NE(analysis_boundary_begin, std::string::npos);
    EXPECT_LT(call_graph_begin, analysis_boundary_begin)
        << "The call graph must appear before the local analysis details at the beginning of each DFG report.";
    for (std::size_t caller_index = 0; caller_index < functions.size(); ++caller_index) {
        const auto& caller_graph = *functions[caller_index].graph;
        EXPECT_NE(generated.find("CALL_F" + std::to_string(caller_index) + "([\""), std::string::npos)
            << "Every function in the report must have one call-graph vertex.";
        for (const auto& call : caller_graph.call_boundaries) {
            const auto target_snapshot = service.get_call_targets(call.id, query_policy);
            if (target_snapshot && target_snapshot->explicit_overlay) {
                const bool has_candidates = !target_snapshot->functions.empty() || !target_snapshot->entries.empty();
                if (has_candidates) {
                    const auto edge_prefix = "CALL_F" + std::to_string(caller_index) + " -->|O" +
                                             std::to_string(call.operation);
                    EXPECT_NE(generated.find(edge_prefix), std::string::npos)
                        << "Every externally listed candidate set must have a solid call-graph edge.";
                    for (const auto& target : target_snapshot->functions) {
                        const auto target_function = std::ranges::find_if(functions, [&](const auto& candidate) {
                            return candidate.graph->function == target;
                        });
                        if (target_function == functions.end())
                            continue;
                        const auto target_index = static_cast<std::size_t>(
                            std::distance(functions.begin(), target_function));
                        EXPECT_NE(generated.find("| CALL_F" + std::to_string(target_index),
                                                 generated.find(edge_prefix)), std::string::npos)
                            << "Every installed candidate included in the report must have its own call edge.";
                    }
                } else if (target_snapshot->residual_unknown) {
                    const auto edge_prefix = "CALL_F" + std::to_string(caller_index) + " -.->|O" +
                                             std::to_string(call.operation);
                    EXPECT_NE(generated.find(edge_prefix), std::string::npos)
                        << "An empty externally listed set must still display its residual unknown target.";
                }
                continue;
            }
            const auto direct_target = call.direct_target;
            std::optional<std::size_t> target_index;
            bool ambiguous_target = false;
            if (direct_target) {
                for (std::size_t candidate_index = 0; candidate_index < functions.size(); ++candidate_index) {
                    if (functions[candidate_index].graph->function.entry.offset != *direct_target)
                        continue;
                    if (target_index) {
                        ambiguous_target = true;
                        break;
                    }
                    target_index = candidate_index;
                }
            }
            const bool direct_address_is_unambiguous = direct_target && !ambiguous_target;
            const auto edge_prefix = "CALL_F" + std::to_string(caller_index) +
                                     (direct_address_is_unambiguous ? " -->|O" : " -.->|O") +
                                     std::to_string(call.operation);
            EXPECT_NE(generated.find(edge_prefix), std::string::npos)
                << "Each call boundary must be represented with certainty appropriate to its target.";
            if (target_index && !ambiguous_target)
                EXPECT_NE(generated.find("| CALL_F" + std::to_string(*target_index),
                                         generated.find(edge_prefix)), std::string::npos)
                    << "A direct target within the report must link to its function vertex.";
        }
    }
    const auto traversal_begin = generated.find("## DFG traversal");
    const auto last_function_section = generated.rfind("\n## Function ");
    ASSERT_NE(last_function_section, std::string::npos);
    EXPECT_GT(traversal_begin, last_function_section)
        << "The traversal diagrams must follow every function's local report sections.";
    EXPECT_EQ(generated.substr(traversal_begin).find("|---"), std::string::npos)
        << "The traversal section must stay graph-only and must not add a node table.";
    bool has_computed_value_flow = false;
    for (const auto& flow : value_flow_observations) {
        EXPECT_NE(generated.find("Transparent bit-range value flow"), std::string::npos);
        EXPECT_NE(generated.find("source bits"), std::string::npos);
        EXPECT_NE(generated.find("destination bits"), std::string::npos);
        has_computed_value_flow = has_computed_value_flow ||
            std::ranges::any_of(flow.backward.transitions, [](const auto& transition) {
                return transition.semantics ==
                       recode::core::contracts::GlobalDfgValueFlowSemantics::computed_dependency;
            }) ||
            std::ranges::any_of(flow.forward.transitions, [](const auto& transition) {
                return transition.semantics ==
                       recode::core::contracts::GlobalDfgValueFlowSemantics::computed_dependency;
            });
        EXPECT_FALSE(flow.backward.transitions.empty() && flow.forward.transitions.empty())
            << "At least one direction must expose semantic transitions or a partial frontier.";
    }
    if (has_computed_value_flow)
        EXPECT_NE(generated.find("computed dependency"), std::string::npos)
            << "Computed routes must be visibly distinguished from exact bit copies.";
    if (!call_input_observations.empty()) {
        EXPECT_NE(generated.find("Interprocedural call input resolution"), std::string::npos);
        EXPECT_NE(generated.find("Callee LOAD"), std::string::npos);
        EXPECT_NE(generated.find("Caller STORE evidence"), std::string::npos);
    }
    for (const auto& function : functions) {
        for (const auto& read : function.graph->local_input_reads) {
            const auto operation = std::ranges::find(function.graph->operations, read.operation,
                                                     &recode::core::contracts::GlobalDfgOperation::id);
            ASSERT_NE(operation, function.graph->operations.end())
                << "An actual input-read row must resolve to its consuming operation.";
            ASSERT_LT(read.input_ordinal, operation->inputs.size())
                << "An actual input-read row must resolve to an SSA operand value.";
            ASSERT_LT(read.input_ordinal, operation->low_pcode.inputs.size())
                << "An actual input-read row must resolve to its raw Low P-code operand.";
        }
        // Exact aliases in these fixtures must appear with their coordinates and widths, not as unexplained names.
        for (const auto& [identity, alias] : function.register_names) {
            if (!identity.starts_with("register:"))
                continue;
            const bool used_by_local_input = std::ranges::any_of(
                function.graph->local_input_reads, [&](const auto& read) {
                    const auto read_identity = "register:0x" + std::format("{:x}", read.storage.offset) + ":" +
                                               std::to_string(read.storage.size);
                    return identity == read_identity;
                });
            // The report may name every ABI register for call-profile readability; only actual local entry reads
            // are required to show the alias in the local input-evidence section.
            if (!used_by_local_input)
                continue;
            EXPECT_NE(generated.find(alias + " (register offset "), std::string::npos)
                << "Read evidence must keep the byte range visible for fixture alias " << alias;
        }
    }
    // Intermediate results must be edges, while unconsumed function outputs must remain terminal value vertices.
    using recode::core::contracts::GlobalDfgValueKind;
    bool has_rendered_local_dfg_diagram{};
    for (std::size_t function_index = 0; function_index < functions.size(); ++function_index) {
        const auto& graph = *functions[function_index].graph;
        const bool local_dfg_diagram_rendered =
            graph.operations.size() <= functions[function_index].maximum_local_dfg_diagram_operations;
        has_rendered_local_dfg_diagram = has_rendered_local_dfg_diagram || local_dfg_diagram_rendered;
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
        if (!local_dfg_diagram_rendered) {
            const auto omission_note = "The local graph has " + std::to_string(graph.operations.size()) +
                                       " operations, above this report's Mermaid diagram limit of " +
                                       std::to_string(functions[function_index].maximum_local_dfg_diagram_operations);
            EXPECT_NE(generated.find(omission_note), std::string::npos)
                << "The report must make an intentionally omitted local DFG Mermaid diagram explicit.";
            continue;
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
    if (has_rendered_local_dfg_diagram) {
        ASSERT_NE(generated.find("-->|writes "), std::string::npos)
            << "At least one operation result must expose its destination on a DFG edge.";
    } else {
        EXPECT_NE(generated.find("selected bounded traversal diagrams"), std::string::npos)
            << "When every local DFG Mermaid is capped, the report must point readers to traversal diagrams.";
    }
    const auto category = std::filesystem::path{report_category_for_name(test_name)};
    const auto report_name = test_name + ".md";
    // Applied examples share this renderer while keeping their baselines beside the example-owned tests.
    const auto generated_root = report_roots ? report_roots->generated_root
                                             : std::filesystem::path{RECODE_GLOBAL_DFG_REPORT_PATH};
    const auto golden_root = report_roots ? report_roots->golden_root
                                          : std::filesystem::path{RECODE_GLOBAL_DFG_GOLDEN_REPORT_PATH};
    const auto generated_path = generated_root / category / report_name;
    const auto golden_path = golden_root / category / report_name;
    // CMake chooses VERIFY or REWRITE centrally so individual tests cannot silently update a baseline.
    static_cast<void>(update_golden);
    const auto comparison = recode::tests::report_snapshots::verify_or_rewrite(generated_path, golden_path, generated);
    EXPECT_TRUE(comparison.success) << comparison.message;
}

} // namespace recode::services::global_dfg::report

export namespace recode::services::global_dfg::report {

/// Selects a stable report subdirectory from an integration-case identity.
/// @param test_name Existing deterministic report stem.
/// @return Category used for both generated copies and checked-in Markdown baselines.
[[nodiscard]] std::string_view report_category_for_name(std::string_view test_name) noexcept {
    const auto contains = [test_name](std::string_view fragment) {
        return test_name.find(fragment) != std::string_view::npos;
    };
    if (contains("performance"))
        return "performance";
    if (contains("ClassRecovery") || contains("CommonAllocatorDoesNotEstablishNestedTypeIdentity") ||
        contains("OverwrittenSelfLinkKeepsDistinctObjectProvenance"))
        return "class_recovery";
    // These graph-only tag-context fixtures belong to the ordinary interprocedural report set.
    if (contains("Discriminator") || contains("GuardedVehicle") || contains("NestedTagContexts"))
        return "interprocedural";
    if (contains("CallReturn") || contains("AcrossCall") || contains("SharedHandler"))
        return "interprocedural";
    if (contains("Xmm") || contains("SIMD") || contains("Simd"))
        return "simd";
    if (contains("Bitwise") || contains("Packed") || contains("BitField") || contains("Bitfield") ||
        contains("Subpiece") ||
        contains("BitRange"))
        return "bitfields";
    if (contains("Fastcall") || contains("PartialAl") || contains("PartialEax") ||
        contains("ConditionalRaxWrite") || contains("FifthStackPointer") ||
        contains("ReusedFifthArgument") || contains("Sret"))
        return "abi";
    if (contains("Pointer") || contains("Handle") || contains("Compressed") || contains("Relative") ||
        contains("OutParameter") || contains("Memory") ||
        contains("UnreachableCalleeExits") || contains("LoopCarriedCallee"))
        return "memory";
    if (contains("Transit") || contains("Return") || contains("Sequential") || contains("Recursion") ||
        contains("Callsite") || contains("CallSite") || contains("IndirectCall") || contains("TailAdjustor") ||
        contains("ContextSearch") || contains("OneCallsite"))
        return "interprocedural";
    return "control_flow";
}

} // namespace recode::services::global_dfg::report
