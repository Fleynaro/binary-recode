// Module purpose: This module converts one successful native decompilation into portable JSON artifacts and stable
// dependency edges. Its source access walker preserves every pointer, nested-field, and array-index step while marking
// extraction partial whenever providers do not establish complete coverage.
export module recode.runtime.decompilation_index.snapshot;

import std;
import recode.core;
import recode.core.digest;
import recode.runtime.decompilation_index.index;
import recode.observability.telemetry;

namespace decompilation_snapshot_detail {

namespace core = recode::core;

/// Escapes one UTF-8 string according to JSON string rules without changing bytes above the control range.
/// @param value Source text to encode without interpreting its contents.
/// @return A quoted JSON string safe for the durable artifact envelope.
[[nodiscard]] std::string quote_json(std::string_view value) {
    constexpr char digits[] = "0123456789abcdef";
    std::string output;
    output.reserve(value.size() + 2U);
    output.push_back('"');
    for (const unsigned char byte : value) {
        switch (byte) {
            case '"':
                output += "\\\"";
                break;
            case '\\':
                output += "\\\\";
                break;
            case '\b':
                output += "\\b";
                break;
            case '\f':
                output += "\\f";
                break;
            case '\n':
                output += "\\n";
                break;
            case '\r':
                output += "\\r";
                break;
            case '\t':
                output += "\\t";
                break;
            default:
                if (byte < 0x20U) {
                    output += "\\u00";
                    output.push_back(digits[byte >> 4U]);
                    output.push_back(digits[byte & 0x0fU]);
                } else {
                    output.push_back(static_cast<char>(byte));
                }
        }
    }
    output.push_back('"');
    return output;
}

/// Serializes the source-builder inputs that cannot be reconstructed from display-only CFG/DFG summaries.
/// @param decompilation Complete native result whose provenance must remain available after the worker exits.
/// @return Versioned JSON object sufficient to rebuild generated source, High-Pcode DTOs, and instruction mappings.
[[nodiscard]] std::string rpc_build_input_json(const core::Decompilation& decompilation) {
    const auto optional_u64 = [](const std::optional<std::uint64_t>& value) {
        return value ? quote_json(std::to_string(*value)) : std::string{"null"};
    };
    const auto optional_u32 = [](const std::optional<std::uint32_t>& value) {
        return value ? std::to_string(*value) : std::string{"null"};
    };
    const auto optional_bool = [](const std::optional<bool>& value) {
        return value ? (*value ? std::string{"true"} : std::string{"false"}) : std::string{"null"};
    };
    const auto fact_state = [](core::FactState state) -> std::string_view {
        switch (state) {
        case core::FactState::unknown:
            return "unknown";
        case core::FactState::unavailable:
            return "unavailable";
        case core::FactState::empty:
            return "empty";
        case core::FactState::present:
            return "present";
        }
        return "unknown";
    };
    const auto append_u64_array = [](std::string& output, const auto& values) {
        output.push_back('[');
        for (std::size_t index = 0; index < values.size(); ++index) {
            if (index != 0U)
                output.push_back(',');
            output += quote_json(std::to_string(values[index]));
        }
        output.push_back(']');
    };

    std::string output{"{\"version\":1,\"cSource\":"};
    output += quote_json(decompilation.c_source);
    output += ",\"highPcode\":" + quote_json(decompilation.high_pcode) + ",\"markupNodes\":[";
    for (std::size_t index = 0; index < decompilation.markup_nodes.size(); ++index) {
        if (index != 0U)
            output.push_back(',');
        const auto& node = decompilation.markup_nodes[index];
        output += "{\"id\":" + quote_json(std::to_string(node.id));
        output += ",\"element\":" + quote_json(node.element) + ",\"content\":" + quote_json(node.content);
        output += ",\"selectable\":" + std::string(node.selectable ? "true" : "false");
        output += ",\"parentId\":" + optional_u64(node.parent_id);
        output += ",\"statementId\":" + optional_u64(node.statement_id);
        output += ",\"varnodeRef\":" + optional_u32(node.varnode_ref);
        output += ",\"fieldOffset\":" + (node.field_offset ? std::to_string(*node.field_offset) : "null");
        output += ",\"primaryOperationRef\":" + optional_u64(node.primary_operation_ref);
        output += ",\"operationRefs\":";
        append_u64_array(output, node.operation_refs);
        output += ",\"originatingAddresses\":";
        append_u64_array(output, node.originating_addresses);
        output.push_back('}');
    }
    output += "],\"varnodes\":[";
    for (std::size_t index = 0; index < decompilation.varnode_provenance.size(); ++index) {
        if (index != 0U)
            output.push_back(',');
        const auto& varnode = decompilation.varnode_provenance[index];
        output += "{\"createIndex\":" + std::to_string(varnode.create_index);
        output += ",\"space\":" + quote_json(varnode.space);
        output += ",\"offset\":" + quote_json(std::to_string(varnode.offset));
        output += ",\"size\":" + std::to_string(varnode.size);
        output += ",\"definingOp\":" + optional_u64(varnode.defining_op);
        output += ",\"name\":" + quote_json(varnode.high_variable_name) + ",\"clangNodeIds\":";
        append_u64_array(output, varnode.clang_node_ids);
        output += ",\"referencedOperation\":" + optional_u64(varnode.referenced_operation);
        output += ",\"symbolIdentity\":" + quote_json(varnode.stable_symbol_identity);
        output += ",\"symbolFirstUseAddress\":" + optional_u64(varnode.symbol_first_use_address) + "}";
    }
    output += "],\"pcodeOperations\":[";
    for (std::size_t index = 0; index < decompilation.pcode_provenance.size(); ++index) {
        if (index != 0U)
            output.push_back(',');
        const auto& operation = decompilation.pcode_provenance[index];
        output += "{\"sequence\":" + quote_json(std::to_string(operation.sequence));
        output += ",\"opcode\":" + quote_json(operation.opcode);
        output += ",\"opcodeValue\":" + std::to_string(operation.opcode_value);
        output += ",\"addressSpace\":" + quote_json(operation.address_space);
        output += ",\"address\":" + quote_json(std::to_string(operation.address));
        output += ",\"outputVarnode\":" + optional_u32(operation.output_varnode) + ",\"inputVarnodes\":[";
        for (std::size_t input = 0; input < operation.input_varnodes.size(); ++input) {
            if (input != 0U)
                output.push_back(',');
            output += std::to_string(operation.input_varnodes[input]);
        }
        output += "],\"clangNodeIds\":";
        append_u64_array(output, operation.clang_node_ids);
        output += ",\"parentBlock\":" + optional_u32(operation.parent_block) + ",\"phiInputs\":[";
        for (std::size_t phi_index = 0; phi_index < operation.phi_inputs.size(); ++phi_index) {
            if (phi_index != 0U)
                output.push_back(',');
            const auto& phi = operation.phi_inputs[phi_index];
            output += "{\"operandOrdinal\":" + std::to_string(phi.operand_ordinal);
            output += ",\"predecessorBlock\":" + optional_u32(phi.predecessor_block);
            output += ",\"predecessorOutgoingOrdinal\":" + optional_u32(phi.predecessor_outgoing_ordinal);
            output += ",\"incomingOrdinal\":" + optional_u32(phi.incoming_ordinal) + "}";
        }
        output += "],\"memorySpace\":" + (operation.memory_space ? quote_json(*operation.memory_space) : "null");
        output += ",\"callTargetSpace\":" +
                  (operation.call_target_space ? quote_json(*operation.call_target_space) : "null");
        output += ",\"callTargetAddress\":" + optional_u64(operation.call_target_address) + "}";
    }
    output += "],\"instructionProvenance\":[";
    for (std::size_t index = 0; index < decompilation.instruction_provenance.size(); ++index) {
        if (index != 0U)
            output.push_back(',');
        const auto& instruction = decompilation.instruction_provenance[index];
        output += "{\"addressSpace\":" + quote_json(instruction.address_space);
        output += ",\"address\":" + quote_json(std::to_string(instruction.address));
        output += ",\"length\":" + std::to_string(instruction.length) + ",\"pcodeOperations\":[";
        for (std::size_t op_index = 0; op_index < instruction.pcode_operations.size(); ++op_index) {
            if (op_index != 0U)
                output.push_back(',');
            output += quote_json(std::to_string(instruction.pcode_operations[op_index]));
        }
        output += "],\"clangNodeIds\":";
        append_u64_array(output, instruction.clang_node_ids);
        output.push_back('}');
    }
    output += "],\"debugMappings\":[";
    for (std::size_t index = 0; index < decompilation.debug_instruction_mappings.size(); ++index) {
        if (index != 0U)
            output.push_back(',');
        const auto& mapping = decompilation.debug_instruction_mappings[index];
        const auto kind = mapping.kind == core::DecompilationDebugMappingKind::semantic ? "semantic"
                          : mapping.kind == core::DecompilationDebugMappingKind::data_flow ? "dataFlow"
                                                                                             : "coverage";
        output += "{\"address\":" + quote_json(std::to_string(mapping.address));
        output += ",\"length\":" + std::to_string(mapping.length);
        output += ",\"sourceAnchorId\":" + quote_json(std::to_string(mapping.source_anchor_id));
        output += ",\"kind\":" + quote_json(kind) + "}";
    }
    output += "],\"recoveredVariables\":[";
    for (std::size_t index = 0; index < decompilation.recovered_variables.size(); ++index) {
        if (index != 0U)
            output.push_back(',');
        const auto& variable = decompilation.recovered_variables[index];
        output += "{\"id\":" + quote_json(variable.id.value());
        output += ",\"nameState\":" + quote_json(fact_state(variable.name_state));
        output += ",\"name\":" + quote_json(variable.name);
        output += ",\"typeState\":" + quote_json(fact_state(variable.type_state));
        output += ",\"type\":" + quote_json(variable.type.value());
        output += ",\"storageState\":" + quote_json(fact_state(variable.storage_state)) + ",\"storage\":[";
        for (std::size_t piece_index = 0; piece_index < variable.storage.pieces.size(); ++piece_index) {
            if (piece_index != 0U)
                output.push_back(',');
            const auto& piece = variable.storage.pieces[piece_index];
            output += "{\"space\":" + quote_json(piece.space.name());
            output += ",\"offset\":" + quote_json(std::to_string(piece.offset));
            output += ",\"size\":" + std::to_string(piece.size) + "}";
        }
        output += "],\"liveRangesState\":" + quote_json(fact_state(variable.live_ranges_state)) +
                  ",\"liveRanges\":[";
        for (std::size_t range_index = 0; range_index < variable.live_ranges.size(); ++range_index) {
            if (range_index != 0U)
                output.push_back(',');
            const auto& range = variable.live_ranges[range_index];
            output += "{\"startSpace\":" + quote_json(range.start.space.name());
            output += ",\"startOffset\":" + quote_json(std::to_string(range.start.offset));
            output += ",\"endSpace\":" + quote_json(range.end.space.name());
            output += ",\"endOffset\":" + quote_json(std::to_string(range.end.offset)) + "}";
        }
        output += "],\"source\":" + quote_json(variable.source);
        output += ",\"isolated\":" + std::string(variable.isolated ? "true" : "false");
        output += ",\"committed\":" + std::string(variable.committed ? "true" : "false");
        output += ",\"firstUseAddress\":" + optional_u64(variable.first_use_address) + "}";
    }
    output += "],\"controlFlowBlocks\":[";
    for (std::size_t index = 0; index < decompilation.high_control_flow_blocks.size(); ++index) {
        if (index != 0U)
            output.push_back(',');
        const auto& block = decompilation.high_control_flow_blocks[index];
        output += "{\"id\":" + std::to_string(block.id);
        output += ",\"addressSpace\":" + quote_json(block.address_space);
        output += ",\"entryAddress\":" + optional_u64(block.entry_address) + "}";
    }
    output += "],\"controlFlowEdges\":[";
    for (std::size_t index = 0; index < decompilation.high_control_flow_edges.size(); ++index) {
        if (index != 0U)
            output.push_back(',');
        const auto& edge = decompilation.high_control_flow_edges[index];
        output += "{\"sourceBlock\":" + std::to_string(edge.source_block);
        output += ",\"targetBlock\":" + std::to_string(edge.target_block);
        output += ",\"outgoingOrdinal\":" + std::to_string(edge.outgoing_ordinal);
        output += ",\"incomingOrdinal\":" + std::to_string(edge.incoming_ordinal);
        output += ",\"backEdge\":" + std::string(edge.back_edge ? "true" : "false");
        output += ",\"loopEdge\":" + std::string(edge.loop_edge ? "true" : "false");
        output += ",\"irreducible\":" + std::string(edge.irreducible ? "true" : "false");
        output += ",\"gotoEdge\":" + std::string(edge.goto_edge ? "true" : "false");
        output += ",\"loopExit\":" + std::string(edge.loop_exit ? "true" : "false");
        output += ",\"defaultSwitch\":" + std::string(edge.default_switch ? "true" : "false");
        output += ",\"conditionState\":" + quote_json(core::high_control_flow_condition_state_name(edge.condition_state));
        output += ",\"branchConditionValue\":" + optional_u32(edge.branch_condition_value);
        output += ",\"nativeTrueEdge\":" + optional_bool(edge.native_true_edge);
        output += ",\"conditionBooleanFlip\":" + optional_bool(edge.condition_boolean_flip);
        output += ",\"fallthroughWhenTrue\":" + optional_bool(edge.fallthrough_when_true) + "}";
    }
    output += "]}";
    return output;
}

/// Serializes only named RAM HighSymbols needed by the resumable legacy global-dependency migration.
/// @param decompilation Native result whose HighSymbol provenance is retained in the full artifact.
/// @return Compact JSON array with the exact fields consumed by the migration's JSON1 query.
[[nodiscard]] std::string global_dependency_inputs_json(const core::Decompilation& decompilation) {
    std::string output{"["};
    bool first = true;
    for (const auto& varnode : decompilation.varnode_provenance) {
        if (varnode.space != "ram" || varnode.high_variable_name.empty())
            continue;
        if (!first)
            output.push_back(',');
        first = false;
        output += "{\"createIndex\":" + std::to_string(varnode.create_index);
        output += ",\"space\":\"ram\",\"offset\":" + quote_json(std::to_string(varnode.offset));
        output += ",\"name\":" + quote_json(varnode.high_variable_name) + "}";
    }
    output.push_back(']');
    return output;
}

/// Returns true for the ASCII identifier characters emitted by the generated C printer.
/// @param value Character inspected by the small source access scanner.
/// @return Whether the character can begin or continue a C identifier.
[[nodiscard]] constexpr bool identifier_start(char value) noexcept {
    return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') || value == '_';
}

/// Returns true for a C identifier character after its first byte.
/// @param value Character inspected by the small source access scanner.
/// @return Whether the character can continue a C identifier.
[[nodiscard]] constexpr bool identifier_part(char value) noexcept {
    return identifier_start(value) || (value >= '0' && value <= '9');
}

/// Blanks comments and literals while preserving newlines and source offsets for access-site identities.
/// @param source Generated C source whose non-code text should not create false member accesses.
/// @return Same-length source where comments and literal contents are spaces except line breaks.
[[nodiscard]] std::string mask_comments_and_literals(std::string_view source) {
    std::string masked{source};
    enum class State : std::uint8_t {
        /// Ordinary generated C code where access paths may begin.
        code,
        /// A line comment whose contents must not be interpreted as member access.
        line_comment,
        /// A block comment whose contents must not be interpreted as member access.
        block_comment,
        /// A double-quoted string whose contents must not be interpreted as member access.
        string_literal,
        /// A single-quoted C character literal whose contents must not be interpreted as member access.
        character_literal,
        /// A Ghidra backtick/apostrophe pseudo-symbol token, rather than a C literal.
        quoted_identifier,
    };
    State state{State::code};
    bool escaped{};
    for (std::size_t index = 0; index < masked.size(); ++index) {
        const char current = masked[index];
        const char next = index + 1U < masked.size() ? masked[index + 1U] : '\0';
        if (state == State::line_comment) {
            if (current == '\n')
                state = State::code;
            else
                masked[index] = ' ';
            continue;
        }
        if (state == State::block_comment) {
            if (current != '\n')
                masked[index] = ' ';
            if (current == '*' && next == '/') {
                masked[index + 1U] = ' ';
                ++index;
                state = State::code;
            }
            continue;
        }
        if (state == State::quoted_identifier) {
            // Ghidra terminates these pseudo-identifiers with an apostrophe; an unmatched line ending must not hide
            // subsequent source statements even if a malformed token omitted that delimiter.
            if (current == '\n')
                state = State::code;
            else
                masked[index] = ' ';
            if (current == '\'')
                state = State::code;
            continue;
        }
        if (state == State::string_literal || state == State::character_literal) {
            const auto prior_state = state;
            if (current != '\n')
                masked[index] = ' ';
            if (escaped) {
                escaped = false;
            } else if (current == '\\') {
                escaped = true;
            } else if ((prior_state == State::string_literal && current == '"') ||
                       (prior_state == State::character_literal && current == '\'')) {
                state = State::code;
            }
            continue;
        }
        if (current == '/' && next == '/') {
            masked[index] = ' ';
            masked[index + 1U] = ' ';
            ++index;
            state = State::line_comment;
        } else if (current == '/' && next == '*') {
            masked[index] = ' ';
            masked[index + 1U] = ' ';
            ++index;
            state = State::block_comment;
        } else if (current == '"') {
            masked[index] = ' ';
            state = State::string_literal;
        } else if (current == '`') {
            const auto closing_quote = source.find('\'', index + 1U);
            const auto line_break = source.find('\n', index + 1U);
            // Ghidra's `symbol' spelling is a printer token, not a C character literal; masking just this token
            // preserves later C statements such as field writes that occur on the next line.
            if (closing_quote != std::string_view::npos &&
                (line_break == std::string_view::npos || closing_quote < line_break)) {
                masked[index] = ' ';
                state = State::quoted_identifier;
            }
        } else if (current == '\'') {
            masked[index] = ' ';
            state = State::character_literal;
        }
    }
    return masked;
}

/// Canonicalizes a constant decimal or hexadecimal array index and bounds dynamic text retained for diagnostics.
/// @param expression Source expression between matching array brackets.
/// @return Canonical decimal constant, or a bounded expression identity for a dynamic index.
[[nodiscard]] std::string normalize_array_index(std::string_view expression) {
    while (!expression.empty() && std::isspace(static_cast<unsigned char>(expression.front())) != 0)
        expression.remove_prefix(1U);
    while (!expression.empty() && std::isspace(static_cast<unsigned char>(expression.back())) != 0)
        expression.remove_suffix(1U);
    if (!expression.empty()) {
        std::uint64_t value{};
        int base = 10;
        auto digits = expression;
        if (digits.size() > 2U && digits[0] == '0' && (digits[1] == 'x' || digits[1] == 'X')) {
            digits.remove_prefix(2U);
            base = 16;
        }
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), value, base);
        if (error == std::errc{} && end == digits.data() + digits.size())
            return std::to_string(value);
    }
    constexpr std::size_t maximum_dynamic_expression_bytes = 64U;
    std::string normalized{"dynamic:"};
    normalized.append(expression.substr(0U, maximum_dynamic_expression_bytes));
    return normalized;
}

/// Renders one recovered function signature in a small versioned JSON form for prototype reads after restart.
/// @param signature Recovered or explicit signature captured by the native decompilation.
/// @return JSON object with return, ordered parameters, calling convention, and behavior flags.
[[nodiscard]] std::string signature_json(const core::FunctionSignature& signature) {
    std::string output{"{\"returnType\":"};
    output += quote_json(signature.return_type.value());
    output += ",\"callingConvention\":" + quote_json(signature.calling_convention.name);
    output += ",\"noReturn\":" + std::string(signature.no_return ? "true" : "false");
    output += ",\"variadic\":" + std::string(signature.variadic ? "true" : "false");
    output += ",\"inline\":" + std::string(signature.inline_hint ? "true" : "false");
    output += ",\"thisCall\":" + std::string(signature.this_call ? "true" : "false");
    output += ",\"source\":" + quote_json(signature.source) + ",\"parameters\":[";
    for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
        if (index != 0U)
            output.push_back(',');
        const auto& parameter = signature.parameters[index];
        output += "{\"id\":" + quote_json(parameter.id);
        output += ",\"name\":" + quote_json(parameter.name);
        output += ",\"type\":" + quote_json(parameter.type.value());
        output += ",\"ordinal\":" + std::to_string(parameter.ordinal);
        output += ",\"indirect\":" + std::string(parameter.indirect ? "true" : "false") + "}";
    }
    output += "]}";
    return output;
}

/// Builds function-local fingerprint material without coupling unrelated project revisions to this artifact.
/// @param function Identity, address, body, prototype, and local facts supplied to native execution.
/// @return Versioned input bytes suitable for SHA-256 hashing; dependency-triggered successor tasks invalidate old
/// artifacts independently of the project-wide revision counter.
[[nodiscard]] std::string fingerprint_material(const core::FunctionSnapshot& function) {
    std::string material{"decompilation-input-v2;"};
    material += function.key.entity.value() + ';' + function.key.entry.space.name() + ';' +
                std::to_string(function.key.entry.offset) + ';' + function.name + ';';
    for (const auto& range : function.body.ranges())
        material += range.start.space.name() + ':' + std::to_string(range.start.offset) + ':' +
                    std::to_string(range.end.offset) + ';';
    if (function.signature)
        material += signature_json(*function.signature);
    for (const auto& variable : function.variables)
        material += variable.id.value() + ':' + variable.name + ':' + variable.type.value() + ';';
    return material;
}

} // namespace decompilation_snapshot_detail

export namespace recode::runtime::decompilation_index {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;

/// Names a function-scoped variable and its canonical source type for access-path extraction.
struct DependencyVariableType final {
    /// Stable function-local or parameter identity used as the access-site root.
    std::string stable_identity;
    /// Source-level spelling used by generated C member expressions.
    std::string source_name;
    /// Canonical type identity before pointer, array, or typedef traversal.
    std::string type_identity;
};

/// Returns all stable field and type dependencies resolved from one function's generated member expressions.
struct ExtractedFieldDependencies final {
    /// One ordered access site for each resolved member chain in generated source.
    std::vector<DependencyAccessSite> access_sites;
    /// One reverse-index edge per function/entity/site relationship.
    std::vector<FunctionDependency> dependencies;
    /// Completeness remains partial when generated text cannot resolve every memory access category.
    DependencyCoverage coverage{DependencyCoverage::partial};
};

/// Extracts arbitrary-depth field, pointer, and array paths from generated source using canonical type identities.
class DecompilationDependencyExtractor final {
public:
    /// Resolves generated member chains such as `p->field1->field2[23]` without a fixed nesting limit.
    /// @param function_identity Stable owner identity used to create deterministic per-source access sites.
    /// @param generated_source Native C body whose non-code text is ignored by the scanner.
    /// @param types Canonical descriptors available at the captured project revision.
    /// @param variables Stable names and type roots for parameters and locals in the same result.
    /// @return All resolved field paths and indexed edges; unresolved syntax remains visible as partial coverage.
    [[nodiscard]] static core::Result<ExtractedFieldDependencies>
    extract_source_field_paths(std::string_view function_identity, std::string_view generated_source,
                              std::span<const core::DataTypeDescriptor> types,
                              std::span<const DependencyVariableType> variables) {
        if (function_identity.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Field dependency extraction requires a function identity"));
        std::map<std::string, const core::DataTypeDescriptor*, std::less<>> types_by_identity;
        for (const auto& type : types)
            if (!type.id.empty())
                types_by_identity.emplace(type.id, &type);
        const auto type_lookup = [&types_by_identity](std::string_view id)
            -> std::optional<core::DataTypeDescriptor> {
            const auto found = types_by_identity.find(id);
            return found == types_by_identity.end() ? std::nullopt
                                                     : std::optional<core::DataTypeDescriptor>{*found->second};
        };
        return extract_source_field_paths_with_lookup(function_identity, generated_source, type_lookup, variables);
    }

    /// Resolves field paths through a caller-provided point lookup and retains only types encountered by this source.
    /// @param function_identity Stable owner identity used to create deterministic per-source access sites.
    /// @param generated_source Native C body whose non-code text is ignored by the scanner.
    /// @param type_lookup Indexed resolver for one canonical type identity.
    /// @param variables Stable names and type roots for parameters and locals in the same result.
    /// @return Resolved field paths with a bounded per-function type cache; unresolved syntax remains partial.
    template <typename TypeLookup>
    [[nodiscard]] static core::Result<ExtractedFieldDependencies> extract_source_field_paths_with_lookup(
        std::string_view function_identity, std::string_view generated_source, TypeLookup&& type_lookup,
        std::span<const DependencyVariableType> variables) {
        if (function_identity.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Field dependency extraction requires a function identity"));
        std::map<std::string, core::DataTypeDescriptor, std::less<>> types_by_identity;
        std::set<std::string, std::less<>> missing_types;
        const auto find_type = [&](std::string_view id) -> const core::DataTypeDescriptor* {
            if (id.empty())
                return nullptr;
            if (const auto found = types_by_identity.find(id); found != types_by_identity.end())
                return std::addressof(found->second);
            if (missing_types.contains(id))
                return nullptr;
            auto resolved = type_lookup(id);
            if (!resolved || resolved->id != id) {
                missing_types.emplace(id);
                return nullptr;
            }
            const auto [found, inserted] = types_by_identity.emplace(resolved->id, std::move(*resolved));
            static_cast<void>(inserted);
            return std::addressof(found->second);
        };
        const auto unwrap_typedef = [&](std::string_view type_id) -> const core::DataTypeDescriptor* {
            std::set<std::string, std::less<>> visited;
            while (!type_id.empty() && visited.insert(std::string{type_id}).second) {
                const auto* type = find_type(type_id);
                if (type == nullptr || type->kind != core::DataTypeKind::typedef_type)
                    return type;
                type_id = type->element_type;
            }
            return nullptr;
        };
        std::map<std::string, const DependencyVariableType*, std::less<>> variables_by_name;
        std::set<std::string, std::less<>> ambiguous_variable_names;
        for (const auto& variable : variables)
            if (!variable.source_name.empty() && !variable.type_identity.empty()) {
                const auto [found, inserted] = variables_by_name.try_emplace(variable.source_name, &variable);
                // Decompiler snapshots may repeat one parameter as a canonical argument and a recovered local;
                // retaining the first same-typed binding keeps its stable root without discarding valid field uses.
                if (!inserted && found->second->type_identity != variable.type_identity)
                    ambiguous_variable_names.insert(variable.source_name);
            }

        auto source = decompilation_snapshot_detail::mask_comments_and_literals(generated_source);
        std::size_t body_start = source.find('{');
        if (body_start != std::string::npos)
            ++body_start;
        else
            body_start = 0U;
        ExtractedFieldDependencies extracted;
        bool unresolved_member_chain{};
        std::uint32_t source_ordinal{};
        for (std::size_t offset = body_start; offset < source.size();) {
            if (!decompilation_snapshot_detail::identifier_start(source[offset])) {
                ++offset;
                continue;
            }
            const auto identifier_start = offset;
            while (offset < source.size() && decompilation_snapshot_detail::identifier_part(source[offset]))
                ++offset;
            const auto identifier = std::string_view{source}.substr(identifier_start, offset - identifier_start);
            const auto root = variables_by_name.find(identifier);
            if (root == variables_by_name.end() || ambiguous_variable_names.contains(identifier)) {
                auto possible_member = offset;
                while (possible_member < source.size() &&
                       std::isspace(static_cast<unsigned char>(source[possible_member])) != 0)
                    ++possible_member;
                // Unmapped/ambiguous roots followed by member syntax are unresolved dependencies, not zero matches.
                if ((possible_member < source.size() && source[possible_member] == '.') ||
                    (possible_member + 1U < source.size() && source[possible_member] == '-' &&
                     source[possible_member + 1U] == '>'))
                    unresolved_member_chain = true;
                continue;
            }

            auto cursor = offset;
            auto current_type = root->second->type_identity;
            std::vector<AccessPathSegment> path;
            std::vector<std::string> field_identities;
            std::string leaf_type;
            std::size_t member_operator_count{};
            for (;;) {
                while (cursor < source.size() && std::isspace(static_cast<unsigned char>(source[cursor])) != 0)
                    ++cursor;
                if (cursor < source.size() && source[cursor] == '[') {
                    const auto open = cursor++;
                    std::size_t nesting = 1U;
                    while (cursor < source.size() && nesting != 0U) {
                        if (source[cursor] == '[')
                            ++nesting;
                        else if (source[cursor] == ']')
                            --nesting;
                        if (nesting != 0U)
                            ++cursor;
                    }
                    if (nesting != 0U)
                        break;
                    const auto expression = std::string_view{source}.substr(open + 1U, cursor - open - 1U);
                    ++cursor;
                    const auto* concrete = unwrap_typedef(current_type);
                    if (concrete == nullptr ||
                        (concrete->kind != core::DataTypeKind::array && concrete->kind != core::DataTypeKind::pointer))
                        break;
                    current_type = concrete->element_type;
                    path.push_back(AccessPathSegment{AccessPathSegmentKind::array_index, {},
                                                     decompilation_snapshot_detail::normalize_array_index(expression),
                                                     current_type});
                    leaf_type = current_type;
                    continue;
                }

                if (cursor + 1U < source.size() && source[cursor] == '-' && source[cursor + 1U] == '>') {
                    cursor += 2U;
                    ++member_operator_count;
                    std::set<std::string, std::less<>> visited;
                    const core::DataTypeDescriptor* pointer_type{};
                    while (!current_type.empty() && visited.insert(current_type).second) {
                        const auto* found = find_type(current_type);
                        if (found == nullptr)
                            break;
                        if (found->kind == core::DataTypeKind::typedef_type) {
                            current_type = found->element_type;
                            continue;
                        }
                        pointer_type = found;
                        break;
                    }
                    if (pointer_type == nullptr || pointer_type->kind != core::DataTypeKind::pointer)
                        break;
                    current_type = pointer_type->element_type;
                    path.push_back(AccessPathSegment{AccessPathSegmentKind::pointer_dereference, {}, {}, current_type});
                    leaf_type = current_type;
                } else if (cursor < source.size() && source[cursor] == '.') {
                    ++cursor;
                    ++member_operator_count;
                } else {
                    break;
                }
                while (cursor < source.size() && std::isspace(static_cast<unsigned char>(source[cursor])) != 0)
                    ++cursor;
                if (cursor >= source.size() || !decompilation_snapshot_detail::identifier_start(source[cursor]))
                    break;
                const auto field_start = cursor;
                while (cursor < source.size() && decompilation_snapshot_detail::identifier_part(source[cursor]))
                    ++cursor;
                const auto field_name = std::string_view{source}.substr(field_start, cursor - field_start);
                const auto* aggregate = unwrap_typedef(current_type);
                if (aggregate == nullptr ||
                    (aggregate->kind != core::DataTypeKind::structure &&
                     aggregate->kind != core::DataTypeKind::union_type))
                    break;
                const core::DataTypeField* selected_field{};
                for (const auto& field : aggregate->fields) {
                    if (field.name != field_name)
                        continue;
                    if (selected_field != nullptr) {
                        selected_field = nullptr;
                        break;
                    }
                    selected_field = &field;
                }
                if (selected_field == nullptr || selected_field->id.empty())
                    break;
                current_type = selected_field->type_id;
                leaf_type = current_type;
                path.push_back(AccessPathSegment{AccessPathSegmentKind::field, selected_field->id, {}, current_type});
                field_identities.push_back(selected_field->id);
            }

            // The chain has already been interpreted from its root; skip its member names so same-spelled locals
            // cannot create duplicate or false access sites while preserving scanning after the expression.
            offset = std::max(offset, cursor);
            if (member_operator_count != field_identities.size())
                unresolved_member_chain = true;
            if (field_identities.empty())
                continue;
            const auto site_identity = std::string(function_identity) + ":source:" + std::to_string(identifier_start);
            DependencyAccessSite site{site_identity, root->second->stable_identity, std::move(path), leaf_type,
                                      source_ordinal++};
            extracted.access_sites.push_back(site);
            for (const auto& field_id : field_identities)
                extracted.dependencies.push_back(FunctionDependency{
                    {DependencyEntityKind::structure_field, field_id, {}}, "field_access", site});
            if (!leaf_type.empty())
                extracted.dependencies.push_back(FunctionDependency{
                    {DependencyEntityKind::data_type, leaf_type, {}}, "field_value_type", site});
        }
        extracted.coverage = unresolved_member_chain ? DependencyCoverage::partial : DependencyCoverage::complete;
        return extracted;
    }
};

/// Couples durable native source/graph JSON to the dependency snapshot extracted from the same input revision.
struct DurableDecompilationSnapshot final {
    /// Portable JSON artifact and CFG/DFG representations published with the dependency rows.
    FunctionArtifactEnvelope artifact;
    /// Stable function/entity relationships and coverage produced by the source/native evidence extractor.
    FunctionDependencySnapshot dependencies;
};

/// One bounded, family-revision-keyed index of enum spellings used by dependency extraction.
using EnumValueNameIndex = std::map<std::string, std::vector<std::string>, std::less<>>;

/// Immutable enum-name index retained for one ProjectSession's current type-family watermark.
struct EnumValueNameIndexSnapshot final {
    /// Type-family revision represented by the indexed enum descriptors.
    std::uint64_t type_revision{};
    /// Enum-value names mapped to every canonical identity with that spelling.
    EnumValueNameIndex values_by_name;
    /// Number of indexed enum descriptors, used for bounded telemetry.
    std::size_t enum_count{};
    /// Conservative retained heap estimate used by the cache limit.
    std::size_t estimated_bytes{};
};

/// Describes one cache lookup, including unsupported providers and request-scoped over-budget indexes.
struct EnumValueNameIndexAccess final {
    /// Immutable index for the request, or empty when the provider cannot supply indexed enum data.
    std::shared_ptr<const EnumValueNameIndexSnapshot> snapshot;
    /// True when an already-built index for the same family revision was reused.
    bool cache_hit{};
    /// False only when the provider explicitly does not support indexed enum search.
    bool available{true};
    /// True when the current index fits the 32 MiB per-session retained-memory budget.
    bool retained{};
};

/// Builds enum dependency metadata once per type-family revision rather than once per decompiled function.
class EnumValueNameIndexCache final {
public:
    /// Returns a stable enum-name map or builds it from bounded indexed type pages.
    /// @param query Pinned view matching the decompiled function and supplied family watermark.
    /// @param type_revision Last durable sequence that changed an enum/type row in this view.
    /// @return Cached or request-scoped index, an unsupported-provider marker, or a storage diagnostic.
    [[nodiscard]] core::Result<EnumValueNameIndexAccess>
    get(const core::contracts::IProjectQuery& query, std::uint64_t type_revision) const {
        constexpr std::size_t maximum_retained_bytes{32U * 1024U * 1024U};
        std::scoped_lock lock{mutex_};
        if (snapshot_ && snapshot_->type_revision == type_revision)
            return EnumValueNameIndexAccess{snapshot_, true, true, true};
        if (unavailable_revision_ && *unavailable_revision_ == type_revision)
            return EnumValueNameIndexAccess{{}, true, false, false};

        auto next = std::make_shared<EnumValueNameIndexSnapshot>();
        next->type_revision = type_revision;
        core::contracts::ProjectModelTypeTextSearchRequest request{
            .query = {}, .filter = "types", .category_filter = "enum", .count_only_selected_category = true,
            .page_category = "enum", .limit = 512U};
        std::size_t enum_count{};
        std::size_t rows_loaded{};
        for (;;) {
            const auto page = query.project_model_type_text_search_page(request);
            if (!page) {
                if (page.error().code == core::DiagnosticCode::unsupported) {
                    snapshot_.reset();
                    unavailable_revision_ = type_revision;
                    return EnumValueNameIndexAccess{{}, false, false, false};
                }
                return std::unexpected(page.error());
            }
            if (const auto count = page->category_counts.find("enum"); count != page->category_counts.end())
                enum_count = count->second;
            for (const auto& type : page->types) {
                if (type.kind != core::DataTypeKind::enumeration)
                    continue;
                ++next->enum_count;
                for (const auto& value : type.enum_values)
                    if (!value.id.empty() && !value.name.empty())
                        next->values_by_name[value.name].push_back(value.id);
            }
            rows_loaded += page->matches.size();
            if (rows_loaded >= enum_count || page->matches.empty())
                break;
            const auto& last = page->matches.back();
            request.cursor_last_modified_at = last.last_modified_at;
            request.cursor_entity_id = last.entity_id;
        }

        std::size_t estimated_bytes{sizeof(EnumValueNameIndexSnapshot)};
        const auto add_bytes = [&estimated_bytes](std::size_t bytes) {
            estimated_bytes = bytes > std::numeric_limits<std::size_t>::max() - estimated_bytes
                                  ? std::numeric_limits<std::size_t>::max()
                                  : estimated_bytes + bytes;
        };
        for (const auto& [name, ids] : next->values_by_name) {
            add_bytes(sizeof(std::pair<const std::string, std::vector<std::string>>) + name.capacity() +
                      ids.capacity() * sizeof(std::string) + 3U * sizeof(void*));
            for (const auto& id : ids)
                add_bytes(id.capacity() + sizeof(void*));
        }
        next->estimated_bytes = estimated_bytes;
        unavailable_revision_.reset();
        if (estimated_bytes <= maximum_retained_bytes) {
            snapshot_ = std::move(next);
            return EnumValueNameIndexAccess{snapshot_, false, true, true};
        }
        snapshot_.reset();
        return EnumValueNameIndexAccess{std::move(next), false, true, false};
    }

private:
    /// Serializes first-build work so concurrent queue workers do not repeat the full enum-family scan.
    mutable std::mutex mutex_;
    /// One latest-revision index; an older snapshot still owns its shared copy after invalidation.
    mutable std::shared_ptr<const EnumValueNameIndexSnapshot> snapshot_;
    /// Remembers that a provider has no indexed enum endpoint until the family's revision changes.
    mutable std::optional<std::uint64_t> unavailable_revision_;
};

/// Builds one versioned SQLite-ready artifact and its matching stable dependency snapshot.
class DecompilationSnapshotBuilder final {
public:
    /// Serializes the RPC-facing subset of native provenance independently for round-trip and cache validation.
    /// @param decompilation Complete native result whose source-builder input should be retained.
    /// @return Versioned JSON object nested inside each durable artifact envelope.
    [[nodiscard]] static std::string rpc_build_input(const core::Decompilation& decompilation) {
        return decompilation_snapshot_detail::rpc_build_input_json(decompilation);
    }

    /// Computes the versioned identity used by artifact cache reads for one function snapshot.
    /// @param function Current canonical function data captured by the query layer.
    /// @return SHA-256 fingerprint for function-local inputs; project revision is persisted separately for provenance.
    [[nodiscard]] static std::string input_fingerprint(const core::FunctionSnapshot& function) {
        return core::sha256_digest_hex(decompilation_snapshot_detail::fingerprint_material(function));
    }

    /// Serializes one complete native result and extracts all dependencies supported by its captured facts.
    /// @param function Exact revision-pinned function snapshot submitted to the native decompiler.
    /// @param decompilation Complete native result returned for that same function and revision.
    /// @param query Revision-pinned project query used for canonical types and target identities.
    /// @param task_id Stable task identity used for queue ownership and diagnostics.
    /// @param run_id Execution identity used to reject output from older restarts of that task.
    /// @param enum_index_cache Project-scoped bounded cache for enum-name dependency extraction, when available.
    /// @return A matching portable artifact/dependency pair, or a validation/provider diagnostic.
    [[nodiscard]] static core::Result<DurableDecompilationSnapshot>
    build(const core::FunctionSnapshot& function, const core::Decompilation& decompilation,
          const core::contracts::IProjectQuery& query, std::uint64_t task_id, std::uint64_t run_id,
          EnumValueNameIndexCache* enum_index_cache = nullptr) {
        if (task_id == 0U || run_id == 0U || decompilation.status != core::DecompilationStatus::complete ||
            decompilation.function.entity != function.key.entity ||
            decompilation.read_revision != query.current_revision())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "Durable decompilation snapshot requires a complete result from its current pinned function revision"));

        const auto function_identity = function.key.entity.value();
        const auto fingerprint = input_fingerprint(function);
        std::vector<DependencyVariableType> variable_types;
        std::vector<std::string> resolved_global_type_ids;
        if (function.signature) {
            for (std::size_t index = 0; index < function.signature->parameters.size(); ++index) {
                const auto& parameter = function.signature->parameters[index];
                const auto stable_id = parameter.id.empty()
                                           ? function_identity + ".parameter." + std::to_string(parameter.ordinal)
                                           : parameter.id;
                variable_types.push_back({stable_id, parameter.name, parameter.type.value()});
            }
        }
        for (const auto& variable : function.variables)
            if (variable.type_state == core::FactState::present && !variable.name.empty())
                variable_types.push_back({variable.id.value(), variable.name, variable.type.value()});
        for (const auto& variable : decompilation.recovered_variables)
            if (!variable.name.empty() && variable.type_state == core::FactState::present)
                variable_types.push_back({variable.id.value(), variable.name, variable.type.value()});

        FunctionDependencySnapshot dependencies{function_identity, fingerprint, decompilation.read_revision.value,
                                                 DependencyCoverage::partial, {}};
        dependencies.dependencies.push_back(FunctionDependency{
            {DependencyEntityKind::function, function_identity, {}}, "function_body", std::nullopt});
        const auto add_namespace_dependencies = [&](std::string_view namespace_name, std::string relation) {
            for (const auto& prefix : core::namespace_path_prefixes(namespace_name))
                dependencies.dependencies.push_back(FunctionDependency{
                    {DependencyEntityKind::namespace_path, prefix, {}}, relation, std::nullopt});
        };
        const auto add_qualified_namespace_dependencies = [&](std::string_view name,
                                                              std::string_view explicit_namespace,
                                                              std::string relation) {
            add_namespace_dependencies(core::namespace_path_for_qualified_name(name, explicit_namespace),
                                       std::move(relation));
        };
        // A function's own qualified name is part of its generated declaration and implementation.
        add_qualified_namespace_dependencies(function.name, function.namespace_name, "function_namespace");
        bool extraction_complete = true;
        telemetry::Span type_scope_span{"decompilation_index.snapshot.type_scope", telemetry::current_operation_id(),
                                        telemetry::SpanKind::internal, "decompilation_index"};
        std::map<std::string, core::DataTypeDescriptor, std::less<>> function_types_by_id;
        std::set<std::string, std::less<>> missing_function_type_ids;
        const auto find_function_type = [&](std::string_view type_id) -> const core::DataTypeDescriptor* {
            if (type_id.empty())
                return nullptr;
            if (const auto found = function_types_by_id.find(type_id); found != function_types_by_id.end())
                return std::addressof(found->second);
            if (missing_function_type_ids.contains(type_id))
                return nullptr;
            auto descriptor = query.data_type(type_id);
            if (!descriptor || descriptor->id != type_id) {
                missing_function_type_ids.emplace(type_id);
                return nullptr;
            }
            const auto [found, inserted] = function_types_by_id.emplace(descriptor->id, std::move(*descriptor));
            static_cast<void>(inserted);
            return std::addressof(found->second);
        };
        std::set<std::string, std::less<>> resolvable_memory_sites;
        // The provider already captured these exact revision-pinned instruction records for native decompilation.
        // Reuse them instead of rereading and deserializing the same function-body chunks from the object store.
        const auto queried_instructions = decompilation.raw_instructions.empty()
                                              ? query.instructions_in(function.body)
                                              : std::vector<core::Instruction>{};
        const auto instructions = decompilation.raw_instructions.empty()
                                     ? std::span<const core::Instruction>{queried_instructions}
                                     : std::span<const core::Instruction>{decompilation.raw_instructions};
        std::map<std::string, std::map<std::uint64_t, core::Address>, std::less<>> source_callee_targets_by_space;
        const auto add_source_callee_target = [&](const core::Address& target) {
            if (target != function.key.entry)
                source_callee_targets_by_space[target.space.name()].try_emplace(target.offset, target);
        };
        for (const auto& instruction : instructions) {
            const bool has_source_callee_flow = instruction.flow.kind == core::FlowKind::call ||
                                                instruction.flow.kind == core::FlowKind::conditional_call ||
                                                instruction.flow.kind == core::FlowKind::indirect_call ||
                                                instruction.flow.kind == core::FlowKind::branch ||
                                                instruction.flow.kind == core::FlowKind::conditional_branch;
            if (has_source_callee_flow && instruction.flow.target)
                add_source_callee_target(*instruction.flow.target);
        }
        constexpr std::size_t reference_batch_size{1024U};
        constexpr std::size_t reference_page_size{64U};
        std::size_t reference_batch_queries{};
        std::size_t reference_fallback_queries{};
        std::size_t reference_symbol_lookup_count{};
        std::size_t reference_rows{};
        std::map<std::string, std::optional<core::Symbol>, std::less<>> reference_symbols_by_identity;
        const auto add_reference_dependency = [&](core::Address instruction_address,
                                                  const core::Reference& reference) {
            const auto kind = core::effective_reference_kind(reference);
            const bool data_reference = kind == core::ReferenceKind::data || kind == core::ReferenceKind::read ||
                                        kind == core::ReferenceKind::write ||
                                        kind == core::ReferenceKind::read_write ||
                                        kind == core::ReferenceKind::read_indirect ||
                                        kind == core::ReferenceKind::write_indirect ||
                                        kind == core::ReferenceKind::read_write_indirect ||
                                        kind == core::ReferenceKind::data_indirect;
            if (!data_reference)
                return;
            const auto address_identity = core::format_address(instruction_address);
            const auto site_identity = function_identity + ":reference:" + address_identity;
            DependencyAccessSite site{site_identity, {}, {}, {}, 0U};
            if (reference.target_entity) {
                const auto entity_id = reference.target_entity->value();
                resolvable_memory_sites.insert(address_identity);
                dependencies.dependencies.push_back(FunctionDependency{
                    {DependencyEntityKind::global_symbol, entity_id, {}}, "memory_reference", site});
                auto symbol = reference_symbols_by_identity.find(entity_id);
                bool resolved_symbol{};
                if (symbol == reference_symbols_by_identity.end()) {
                    ++reference_symbol_lookup_count;
                    symbol = reference_symbols_by_identity
                                 .emplace(entity_id, query.symbol_by_identity(entity_id))
                                 .first;
                    resolved_symbol = true;
                }
                if (resolved_symbol && symbol->second) {
                    add_qualified_namespace_dependencies(symbol->second->name, symbol->second->namespace_name,
                                                         "global_namespace");
                    if (symbol->second->data_type) {
                        resolved_global_type_ids.push_back(symbol->second->data_type->value());
                        if (!symbol->second->name.empty())
                            variable_types.push_back(
                                {symbol->second->id.value(), symbol->second->name, symbol->second->data_type->value()});
                    }
                }
                return;
            }
            if (reference.target)
                dependencies.dependencies.push_back(FunctionDependency{
                    {DependencyEntityKind::memory_region, core::format_address(*reference.target), {}},
                    "memory_reference", site});
        };
        {
            telemetry::Span references_span{"decompilation_index.snapshot.references",
                                            telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                            "decompilation_index"};
            for (std::size_t batch_start{}; batch_start < instructions.size();
                 batch_start += reference_batch_size) {
                const auto batch_count = std::min(reference_batch_size, instructions.size() - batch_start);
                std::vector<core::Address> addresses;
                addresses.reserve(batch_count);
                for (std::size_t index{}; index < batch_count; ++index)
                    addresses.push_back(instructions[batch_start + index].key.address);

                std::size_t offset{};
                bool use_fallback{};
                for (;;) {
                    ++reference_batch_queries;
                    const auto pages = query.references_from_pages(addresses, offset, reference_page_size);
                    if (!pages || pages->size() != addresses.size()) {
                        // If a later page fails, earlier rows are already represented in the dependency set. Mark
                        // coverage incomplete instead of rereading all rows and creating duplicate edges.
                        if (offset == 0U)
                            use_fallback = true;
                        else
                            extraction_complete = false;
                        break;
                    }
                    std::size_t maximum_total{};
                    for (std::size_t index{}; index < pages->size(); ++index) {
                        const auto& page = (*pages)[index];
                        maximum_total = std::max(maximum_total, page.total_count);
                        reference_rows += page.references.size();
                        for (const auto& reference : page.references)
                            add_reference_dependency(addresses[index], reference);
                    }
                    if (offset + reference_page_size >= maximum_total) break;
                    offset += reference_page_size;
                }

                if (use_fallback) {
                    // Preserve complete dependency coverage for a query adapter without working batch support.
                    // The indexed batched path is the normal production route; this fallback matches old semantics.
                    references_span.attribute("recode.decompilation_index.references_batch_fallback", true);
                    for (const auto address : addresses) {
                        ++reference_fallback_queries;
                        const auto references = query.references_from_checked(address);
                        if (!references) {
                            // A storage failure prevents claiming a complete reference-derived global/access inventory.
                            extraction_complete = false;
                            continue;
                        }
                        reference_rows += references->size();
                        for (const auto& reference : *references)
                            add_reference_dependency(address, reference);
                    }
                }
            }
            references_span.attribute("recode.decompilation_index.references_instruction_count",
                                      static_cast<std::int64_t>(instructions.size()));
            references_span.attribute("recode.decompilation_index.references_batch_query_count",
                                      static_cast<std::int64_t>(reference_batch_queries));
            references_span.attribute("recode.decompilation_index.references_fallback_query_count",
                                      static_cast<std::int64_t>(reference_fallback_queries));
            references_span.attribute("recode.decompilation_index.references_symbol_lookup_count",
                                      static_cast<std::int64_t>(reference_symbol_lookup_count));
            references_span.attribute("recode.decompilation_index.references_row_count",
                                      static_cast<std::int64_t>(reference_rows));
            references_span.attribute("recode.decompilation_index.instructions_reused_from_decompiler",
                                      !decompilation.raw_instructions.empty());
            references_span.result("function_references_indexed");
        }

        // Native HighSymbols preserve address-backed globals even when the imported reference projection has no
        // XREF row for a LOAD/STORE. Resolve their exact RAM addresses through the indexed symbol projection so
        // dependency edges use the same canonical identity as source generation and global mutations.
        std::set<std::uint64_t> high_global_offsets;
        for (const auto& varnode : decompilation.varnode_provenance)
            if (varnode.space == "ram" && !varnode.high_variable_name.empty())
                high_global_offsets.insert(varnode.offset);

        struct ProjectGlobalIdentity final {
            std::string identity;
            std::string namespace_name;
            std::string data_type_identity;
            std::string name;
        };
        std::map<std::uint64_t, std::vector<ProjectGlobalIdentity>> project_global_identities_by_offset;
        constexpr std::size_t symbol_address_range_batch_size{
            core::contracts::maximum_project_model_symbol_address_ranges};
        const std::vector<std::uint64_t> high_global_offset_list{high_global_offsets.begin(), high_global_offsets.end()};
        for (std::size_t offset{}; offset < high_global_offset_list.size();
             offset += symbol_address_range_batch_size) {
            const auto count = std::min(symbol_address_range_batch_size, high_global_offset_list.size() - offset);
            std::vector<core::AddressRange> exact_global_ranges;
            exact_global_ranges.reserve(count);
            for (std::size_t index{}; index < count; ++index) {
                const auto address = core::Address{core::AddressSpaceId{"ram"}, high_global_offset_list[offset + index]};
                exact_global_ranges.push_back({address, address});
            }
            const auto project_symbols = query.named_data_symbols_in_address_ranges(exact_global_ranges);
            if (!project_symbols) {
                // Preserve the raw-address dependency below, but do not claim complete project-symbol identity
                // coverage when a provider cannot resolve the indexed global rows.
                extraction_complete = false;
                continue;
            }
            for (const auto& symbol : *project_symbols) {
                if (!symbol.address || symbol.address->space.name() != "ram")
                    continue;
                project_global_identities_by_offset[symbol.address->offset].push_back(
                    ProjectGlobalIdentity{symbol.id.value(), symbol.namespace_name,
                                           symbol.data_type ? symbol.data_type->value() : std::string{}, symbol.name});
            }
        }

        // Retain the raw address identity as well: pre-type memory references use it, while the canonical project
        // identity lets a rename/type edit find HighSymbols even when no imported XREF row exists.
        std::set<std::string, std::less<>> indexed_global_identities;
        for (const auto& varnode : decompilation.varnode_provenance) {
            if (varnode.space != "ram" || varnode.high_variable_name.empty())
                continue;
            const auto raw_global_identity =
                std::format("global.{}.0x{:X}", varnode.space, varnode.offset);
            const auto site_identity_prefix =
                function_identity + ":high-symbol-global:" + std::to_string(varnode.create_index);
            const auto add_global_identity = [&](const std::string& identity, std::string_view name,
                                                 std::string_view namespace_name) {
                if (!indexed_global_identities.insert(identity).second) {
                    return;
                }
                // Each canonical alias is a separate dependency edge; keep access-site IDs distinct so their
                // stable target identities cannot be mistaken for conflicting evidence at one site.
                const auto site_identity = site_identity_prefix + ":" + identity;
                const DependencyAccessSite site{site_identity, identity, {}, {}, varnode.create_index};
                dependencies.dependencies.push_back(FunctionDependency{
                    {DependencyEntityKind::global_symbol, identity, {}}, "high_symbol_global", site});
                add_qualified_namespace_dependencies(name, namespace_name, "global_namespace");
            };
            add_global_identity(raw_global_identity, {}, {});
            if (const auto symbols = project_global_identities_by_offset.find(varnode.offset);
                symbols != project_global_identities_by_offset.end())
                for (const auto& symbol : symbols->second) {
                    add_global_identity(symbol.identity, symbol.name, symbol.namespace_name);
                    if (!symbol.data_type_identity.empty()) {
                        resolved_global_type_ids.push_back(symbol.data_type_identity);
                        if (!symbol.name.empty())
                            variable_types.push_back(
                                {symbol.identity, symbol.name, symbol.data_type_identity});
                    }
                }
        }

        const auto field_facts = DecompilationDependencyExtractor::extract_source_field_paths_with_lookup(
            function_identity, decompilation.c_source,
            [&find_function_type](std::string_view type_id) -> std::optional<core::DataTypeDescriptor> {
                const auto* type = find_function_type(type_id);
                return type == nullptr ? std::nullopt : std::optional<core::DataTypeDescriptor>{*type};
            },
            variable_types);
        if (!field_facts)
            return std::unexpected(field_facts.error());
        extraction_complete = extraction_complete && field_facts->coverage == DependencyCoverage::complete;
        /// Adds a source type and every canonical pointee/element/typedef target so selecting an aggregate in Global
        /// Search finds consumers whose function signature refers to that aggregate through a derived type.
        /// @param type_id Canonical source type identity recorded by the signature or local-variable model.
        /// @param relation Stable edge relation that explains why this function uses the type chain.
        const auto add_type = [&](std::string_view type_id, std::string relation) {
            std::set<std::string, std::less<>> visited;
            std::vector<std::string> pending_type_ids{std::string{type_id}};
            while (!pending_type_ids.empty()) {
                auto current_type_id = std::move(pending_type_ids.back());
                pending_type_ids.pop_back();
                if (current_type_id.empty() || !visited.insert(current_type_id).second)
                    continue;
                dependencies.dependencies.push_back(FunctionDependency{
                    {DependencyEntityKind::data_type, current_type_id, {}}, relation, std::nullopt});
                // Only derived wrappers expose another direct type identity; traversing a structure's fields here
                // would turn a type-use query into a whole-graph dependency walk.
                const auto* current = find_function_type(current_type_id);
                if (current != nullptr)
                    add_qualified_namespace_dependencies(current->name, current->namespace_name, "type_namespace");
                if (current == nullptr)
                    continue;
                if ((current->kind == core::DataTypeKind::pointer || current->kind == core::DataTypeKind::array ||
                     current->kind == core::DataTypeKind::typedef_type) && !current->element_type.empty())
                    pending_type_ids.push_back(current->element_type);
                if (current->function_signature) {
                    if (!current->function_signature->return_type.empty())
                        pending_type_ids.push_back(current->function_signature->return_type);
                    for (const auto& parameter : current->function_signature->parameters)
                        if (!parameter.type_id.empty())
                            pending_type_ids.push_back(parameter.type_id);
                }
            }
        };
        const auto effective_signature = function.signature ? function.signature : decompilation.recovered_signature;
        if (effective_signature) {
            add_type(effective_signature->return_type.value(), "function_return_type");
            dependencies.dependencies.push_back(FunctionDependency{
                {DependencyEntityKind::function_return, function_identity, "return_type"}, "function_return_type",
                std::nullopt});
            for (std::size_t index = 0; index < effective_signature->parameters.size(); ++index) {
                const auto& parameter = effective_signature->parameters[index];
                add_type(parameter.type.value(), "function_parameter_type");
                const auto parameter_id = parameter.id.empty() ? std::to_string(parameter.ordinal) : parameter.id;
                dependencies.dependencies.push_back(FunctionDependency{
                    {DependencyEntityKind::function_parameter, function_identity + ".parameter." + parameter_id,
                     "prototype"},
                    "function_parameter_type", std::nullopt});
            }
        }
        // This collection includes declared parameters/locals, recovered locals, and typed globals resolved from
        // memory references. Iterating it ensures every source-level type use receives its reverse namespace edge.
        std::set<std::string, std::less<>> indexed_variable_type_ids;
        for (const auto& variable : variable_types)
            if (indexed_variable_type_ids.insert(variable.type_identity).second)
                add_type(variable.type_identity, "function_variable_type");
        for (const auto& type_identity : resolved_global_type_ids)
            if (indexed_variable_type_ids.insert(type_identity).second)
                add_type(type_identity, "function_global_type");
        for (const auto& variable : function.variables)
            if (variable.type_state == core::FactState::present &&
                indexed_variable_type_ids.insert(variable.type.value()).second)
                add_type(variable.type.value(), "function_local_type");
        for (const auto& variable : decompilation.recovered_variables)
            if (variable.type_state == core::FactState::present &&
                indexed_variable_type_ids.insert(variable.type.value()).second)
                add_type(variable.type.value(), "function_recovered_local_type");
        for (const auto& dependency : field_facts->dependencies)
            if (dependency.key.entity_kind == DependencyEntityKind::data_type)
                add_type(dependency.key.entity_id, "function_field_type");
        dependencies.dependencies.insert(dependencies.dependencies.end(), field_facts->dependencies.begin(),
                                         field_facts->dependencies.end());

        // Unique enum spellings give exact value edges; an ambiguous spelling keeps coverage partial rather than
        // attributing a literal or local identifier to an arbitrary enum member.
        const auto masked_source = decompilation_snapshot_detail::mask_comments_and_literals(decompilation.c_source);
        const auto type_revision = query.project_model_family_revision(core::contracts::ProjectModelFamily::types);
        if (!type_revision) {
            type_scope_span.fail(type_revision.error(), "read_type_family_revision");
            return std::unexpected(type_revision.error());
        }
        EnumValueNameIndexCache request_local_cache;
        auto& cache = enum_index_cache == nullptr ? request_local_cache : *enum_index_cache;
        const auto enum_index = cache.get(query, *type_revision);
        if (!enum_index) {
            type_scope_span.fail(enum_index.error(), "load_indexed_enum_types");
            return std::unexpected(enum_index.error());
        }
        if (!enum_index->available)
            extraction_complete = false;
        const EnumValueNameIndex empty_enum_values;
        const auto& enum_values_by_name = enum_index->snapshot ? enum_index->snapshot->values_by_name
                                                                : empty_enum_values;
        const auto enum_rows_loaded = enum_index->snapshot ? enum_index->snapshot->enum_count : 0U;
        type_scope_span.attribute("recode.decompilation.snapshot.function_type_count",
                                  static_cast<std::int64_t>(function_types_by_id.size()));
        type_scope_span.attribute("recode.decompilation.snapshot.enum_type_count",
                                  static_cast<std::int64_t>(enum_rows_loaded));
        type_scope_span.attribute("recode.decompilation.snapshot.enum_value_name_count",
                                  static_cast<std::int64_t>(enum_values_by_name.size()));
        type_scope_span.attribute("recode.decompilation.snapshot.enum_index_available", enum_index->available);
        type_scope_span.attribute("recode.decompilation.snapshot.enum_index_cache_hit", enum_index->cache_hit);
        type_scope_span.attribute("recode.decompilation.snapshot.enum_index_retained", enum_index->retained);
        type_scope_span.attribute("recode.decompilation.snapshot.enum_index_type_revision",
                                  static_cast<std::int64_t>(std::min(
                                      *type_revision,
                                      static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        type_scope_span.attribute("recode.decompilation.snapshot.enum_index_retained_bytes",
                                  static_cast<std::int64_t>(enum_index->snapshot
                                      ? std::min(enum_index->snapshot->estimated_bytes,
                                                 static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))
                                      : 0U));
        type_scope_span.result(enum_index->cache_hit ? "enum_index_cache_hit"
                           : enum_index->retained ? "enum_index_built_and_retained"
                           : enum_index->available ? "enum_index_request_scoped"
                                                   : "enum_index_unavailable");
        for (std::size_t offset = 0; offset < masked_source.size();) {
            if (!decompilation_snapshot_detail::identifier_start(masked_source[offset])) {
                ++offset;
                continue;
            }
            const auto start = offset++;
            while (offset < masked_source.size() && decompilation_snapshot_detail::identifier_part(masked_source[offset]))
                ++offset;
            const auto name = std::string_view{masked_source}.substr(start, offset - start);
            const auto matches = enum_values_by_name.find(name);
            if (matches == enum_values_by_name.end())
                continue;
            if (matches->second.size() == 1U) {
                dependencies.dependencies.push_back(FunctionDependency{
                    {DependencyEntityKind::enum_value, matches->second.front(), {}}, "enum_value_name", std::nullopt});
            } else {
                extraction_complete = false;
            }
        }

        for (const auto& operation : decompilation.pcode_provenance) {
            const bool memory_operation = operation.opcode == "LOAD" || operation.opcode == "STORE" ||
                                         operation.memory_space.has_value();
            if (memory_operation && !resolvable_memory_sites.contains(
                                        core::format_address(core::Address{
                                            core::AddressSpaceId{operation.address_space}, operation.address})))
                extraction_complete = false;
            const bool call_operation = operation.opcode == "CALL" || operation.opcode == "CALLIND";
            if (call_operation && (!operation.call_target_address || !operation.call_target_space)) {
                extraction_complete = false;
                continue;
            }
            if (call_operation && operation.call_target_address && operation.call_target_space)
                add_source_callee_target(core::Address{core::AddressSpaceId{*operation.call_target_space},
                                                       *operation.call_target_address});
            if (operation.call_target_address && operation.call_target_space) {
                const core::Address call_target{core::AddressSpaceId{*operation.call_target_space},
                                                *operation.call_target_address};
                const auto candidates = query.function_candidates_at(call_target);
                if (!candidates) {
                    extraction_complete = false;
                    continue;
                }
                if (candidates->empty()) {
                    dependencies.dependencies.push_back(FunctionDependency{
                        {DependencyEntityKind::call_target, core::format_address(call_target), {}},
                        "unresolved_direct_call", std::nullopt});
                    extraction_complete = false;
                }
                for (const auto& candidate : *candidates) {
                    dependencies.dependencies.push_back(FunctionDependency{
                        {DependencyEntityKind::function, candidate.key.entity.value(), {}}, "direct_call", std::nullopt});
                    add_qualified_namespace_dependencies(candidate.name, candidate.namespace_name,
                                                         "callee_namespace");
                }
            }
        }
        {
            telemetry::Span source_callee_span{"decompilation_index.snapshot.source_callees",
                                               telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                               "decompilation_index"};
            std::size_t target_count{};
            for (const auto& [unused_space, targets] : source_callee_targets_by_space) {
                static_cast<void>(unused_space);
                target_count += targets.size();
            }
            constexpr std::size_t maximum_direct_targets{32'768U};
            constexpr auto target_batch_size = core::contracts::maximum_function_prototype_lookup_batch_size;
            std::size_t lookup_batches{};
            bool source_callee_snapshot_complete = target_count <= maximum_direct_targets;
            if (source_callee_snapshot_complete) {
                for (const auto& [unused_space, targets] : source_callee_targets_by_space) {
                    static_cast<void>(unused_space);
                    std::vector<core::Address> addresses;
                    addresses.reserve(targets.size());
                    for (const auto& [unused_offset, address] : targets) {
                        static_cast<void>(unused_offset);
                        addresses.push_back(address);
                    }
                    for (std::size_t offset{}; offset < addresses.size(); offset += target_batch_size) {
                        const auto count = std::min(target_batch_size, addresses.size() - offset);
                        ++lookup_batches;
                        const auto prototypes = query.function_prototypes_at(
                            std::span<const core::Address>{addresses}.subspan(offset, count));
                        if (!prototypes) {
                            source_callee_snapshot_complete = false;
                            extraction_complete = false;
                            continue;
                        }
                        for (const auto& callee : *prototypes) {
                            dependencies.dependencies.push_back(FunctionDependency{
                                {DependencyEntityKind::function, callee.identity.value(), "source_callee_target"},
                                "direct_source_callee", std::nullopt});
                            add_qualified_namespace_dependencies(callee.name, callee.namespace_name,
                                                                 "callee_namespace");
                        }
                    }
                }
            } else {
                extraction_complete = false;
            }
            dependencies.dependencies.push_back(FunctionDependency{
                {DependencyEntityKind::call_target, function_identity, "source_callee_snapshot"},
                source_callee_snapshot_complete ? "source_callee_snapshot_complete"
                                                : "source_callee_snapshot_partial",
                std::nullopt});
            source_callee_span.attribute("recode.decompilation.snapshot.source_callee_target_count",
                                         static_cast<std::int64_t>(target_count));
            source_callee_span.attribute("recode.decompilation.snapshot.source_callee_lookup_batches",
                                         static_cast<std::int64_t>(lookup_batches));
            source_callee_span.attribute("recode.decompilation.snapshot.source_callee_snapshot_complete",
                                         source_callee_snapshot_complete);
            source_callee_span.result(source_callee_snapshot_complete ? "complete" : "partial");
        }
        if (decompilation.pcode_provenance.empty() && !instructions.empty())
            extraction_complete = false;
        dependencies.coverage = extraction_complete ? DependencyCoverage::complete : DependencyCoverage::partial;

        std::string artifact_json{"{\"schemaVersion\":1,\"functionId\":"};
        artifact_json += decompilation_snapshot_detail::quote_json(function_identity);
        artifact_json += ",\"readRevision\":" + std::to_string(decompilation.read_revision.value);
        artifact_json += ",\"source\":" + decompilation_snapshot_detail::quote_json(decompilation.c_source);
        artifact_json += ",\"highPcode\":" + decompilation_snapshot_detail::quote_json(decompilation.high_pcode);
        artifact_json += ",\"controlFlowText\":" +
                         decompilation_snapshot_detail::quote_json(decompilation.control_flow_text);
        artifact_json += ",\"recoveredSignature\":";
        artifact_json += decompilation.recovered_signature
                             ? decompilation_snapshot_detail::signature_json(*decompilation.recovered_signature)
                             : "null";
        artifact_json += ",\"markup\":[";
        for (std::size_t index = 0; index < decompilation.markup_nodes.size(); ++index) {
            if (index != 0U)
                artifact_json.push_back(',');
            const auto& node = decompilation.markup_nodes[index];
            artifact_json += "{\"id\":" + std::to_string(node.id);
            artifact_json += ",\"element\":" + decompilation_snapshot_detail::quote_json(node.element);
            artifact_json += ",\"content\":" + decompilation_snapshot_detail::quote_json(node.content);
            artifact_json += ",\"selectable\":" + std::string(node.selectable ? "true" : "false");
            artifact_json += ",\"parentId\":" +
                             (node.parent_id ? std::to_string(*node.parent_id) : std::string{"null"});
            artifact_json += ",\"statementId\":" +
                             (node.statement_id ? std::to_string(*node.statement_id) : std::string{"null"});
            artifact_json += ",\"varnodeRef\":" +
                             (node.varnode_ref ? std::to_string(*node.varnode_ref) : std::string{"null"});
            artifact_json += ",\"fieldOffset\":" +
                             (node.field_offset ? std::to_string(*node.field_offset) : std::string{"null"});
            artifact_json += ",\"originatingAddresses\":[";
            for (std::size_t address_index = 0; address_index < node.originating_addresses.size(); ++address_index) {
                if (address_index != 0U)
                    artifact_json.push_back(',');
                artifact_json += std::to_string(node.originating_addresses[address_index]);
            }
            artifact_json += "]}";
        }
        artifact_json += "],\"rpcBuildInput\":" + decompilation_snapshot_detail::rpc_build_input_json(decompilation) + "}";

        std::string cfg_json{"{\"schemaVersion\":1,\"blocks\":["};
        for (std::size_t index = 0; index < decompilation.high_control_flow_blocks.size(); ++index) {
            if (index != 0U)
                cfg_json.push_back(',');
            const auto& block = decompilation.high_control_flow_blocks[index];
            cfg_json += "{\"id\":" + std::to_string(block.id);
            cfg_json += ",\"addressSpace\":" + decompilation_snapshot_detail::quote_json(block.address_space);
            cfg_json += ",\"entryAddress\":" +
                        (block.entry_address ? std::to_string(*block.entry_address) : std::string{"null"}) + "}";
        }
        cfg_json += "],\"edges\":[";
        for (std::size_t index = 0; index < decompilation.high_control_flow_edges.size(); ++index) {
            if (index != 0U)
                cfg_json.push_back(',');
            const auto& edge = decompilation.high_control_flow_edges[index];
            cfg_json += "{\"source\":" + std::to_string(edge.source_block);
            cfg_json += ",\"target\":" + std::to_string(edge.target_block);
            cfg_json += ",\"outgoingOrdinal\":" + std::to_string(edge.outgoing_ordinal);
            cfg_json += ",\"incomingOrdinal\":" + std::to_string(edge.incoming_ordinal);
            cfg_json += ",\"backEdge\":" + std::string(edge.back_edge ? "true" : "false");
            cfg_json += ",\"loopEdge\":" + std::string(edge.loop_edge ? "true" : "false");
            cfg_json += ",\"gotoEdge\":" + std::string(edge.goto_edge ? "true" : "false");
            cfg_json += ",\"conditionState\":" + decompilation_snapshot_detail::quote_json(
                            core::high_control_flow_condition_state_name(edge.condition_state)) + "}";
        }
        cfg_json += "]}";

        std::string dfg_json{"{\"schemaVersion\":1,\"operations\":["};
        for (std::size_t index = 0; index < decompilation.pcode_provenance.size(); ++index) {
            if (index != 0U)
                dfg_json.push_back(',');
            const auto& operation = decompilation.pcode_provenance[index];
            dfg_json += "{\"sequence\":" + std::to_string(operation.sequence);
            dfg_json += ",\"opcode\":" + decompilation_snapshot_detail::quote_json(operation.opcode);
            dfg_json += ",\"opcodeValue\":" + std::to_string(operation.opcode_value);
            dfg_json += ",\"addressSpace\":" + decompilation_snapshot_detail::quote_json(operation.address_space);
            dfg_json += ",\"address\":" + std::to_string(operation.address);
            dfg_json += ",\"outputVarnode\":" +
                        (operation.output_varnode ? std::to_string(*operation.output_varnode) : std::string{"null"});
            dfg_json += ",\"inputs\":[";
            for (std::size_t input_index = 0; input_index < operation.input_varnodes.size(); ++input_index) {
                if (input_index != 0U)
                    dfg_json.push_back(',');
                dfg_json += std::to_string(operation.input_varnodes[input_index]);
            }
            dfg_json += "],\"memorySpace\":" +
                        (operation.memory_space ? decompilation_snapshot_detail::quote_json(*operation.memory_space)
                                                : std::string{"null"});
            dfg_json += ",\"callTargetSpace\":" +
                        (operation.call_target_space
                             ? decompilation_snapshot_detail::quote_json(*operation.call_target_space)
                             : std::string{"null"});
            dfg_json += ",\"callTargetAddress\":" +
                        (operation.call_target_address ? std::to_string(*operation.call_target_address)
                                                       : std::string{"null"}) + "}";
        }
        dfg_json += "],\"varnodes\":[";
        for (std::size_t index = 0; index < decompilation.varnode_provenance.size(); ++index) {
            if (index != 0U)
                dfg_json.push_back(',');
            const auto& varnode = decompilation.varnode_provenance[index];
            dfg_json += "{\"id\":" + std::to_string(varnode.create_index);
            dfg_json += ",\"space\":" + decompilation_snapshot_detail::quote_json(varnode.space);
            dfg_json += ",\"offset\":" + std::to_string(varnode.offset);
            dfg_json += ",\"size\":" + std::to_string(varnode.size);
            dfg_json += ",\"name\":" + decompilation_snapshot_detail::quote_json(varnode.high_variable_name);
            dfg_json += ",\"symbolIdentity\":" +
                        decompilation_snapshot_detail::quote_json(varnode.stable_symbol_identity) + "}";
        }
        dfg_json += "]}";

        std::string inferred_prototype;
        if (decompilation.recovered_signature)
            inferred_prototype = decompilation_snapshot_detail::signature_json(*decompilation.recovered_signature);
        FunctionArtifactEnvelope artifact{function_identity, fingerprint, decompilation.read_revision.value,
                                          std::move(artifact_json), std::move(cfg_json), std::move(dfg_json),
                                          std::move(inferred_prototype), task_id, run_id};
        artifact.global_dependency_inputs_json =
            decompilation_snapshot_detail::global_dependency_inputs_json(decompilation);
        dependencies.input_fingerprint = fingerprint;
        dependencies.project_revision = decompilation.read_revision.value;
        telemetry::Span span{"decompilation_index.snapshot.build", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompilation_index"};
        span.attribute("recode.function.id", function_identity);
        span.attribute("recode.dependency.field_access_site_count",
                       static_cast<std::int64_t>(field_facts->access_sites.size()));
        span.attribute("recode.dependency.coverage", "partial");
        span.result("serialized");
        return DurableDecompilationSnapshot{std::move(artifact), std::move(dependencies)};
    }
};

} // namespace recode::runtime::decompilation_index
