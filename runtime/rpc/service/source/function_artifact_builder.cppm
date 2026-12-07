// Module purpose: This module turns completed decompilation into generated-function source, High P-code DTOs, and
// source-map entries.
export module recode.runtime.rpc.service.source.function_artifact_builder;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.service.source.generated_global_symbol;
import recode.runtime.rpc.protocol.error;
import recode.observability.telemetry;
import recode.services.source_materialization.source_text_rewriter;
import recode.services.source_materialization.type_rendering;
import std;

export namespace recode::runtime::rpc::service::source {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;
namespace source_materialization = recode::services::source_materialization;

/// Selects whether one build retains the complete debugger graph or only source-presentation data.
enum class GeneratedFunctionArtifactBuildMode {
    /// Build the source, navigation mappings, and complete High-Pcode graph used by interactive RPC clients.
    complete,
    /// Build final source, signature, and required global context without debugger-only graph or navigation DTOs.
    source_text,
};

namespace function_artifact_decoder_detail {

namespace rpc = recode::runtime::rpc;

/// Parses one portable unsigned integer encoded as a decimal string or nonnegative JSON integer.
/// @param value Serialized value to parse.
/// @param label Field name used in malformed-artifact diagnostics.
/// @return Parsed unsigned value.
/// @throws std::runtime_error when the value is absent, partial, negative, or out of range.
[[nodiscard]] std::uint64_t parse_u64(const rpc::JsonValue& value, std::string_view label) {
    if (value.is_integer()) {
        const auto number = value.integer();
        if (number < 0)
            throw std::runtime_error("Durable decompilation contains a negative " + std::string(label));
        return static_cast<std::uint64_t>(number);
    }
    if (!value.is_string())
        throw std::runtime_error("Durable decompilation " + std::string(label) + " must be an unsigned integer");
    const auto& text = value.string();
    std::uint64_t parsed{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed);
    if (error != std::errc{} || end != text.data() + text.size())
        throw std::runtime_error("Durable decompilation contains an invalid " + std::string(label));
    return parsed;
}

/// Parses one JSON integer into a 32-bit field after checking its signed representation.
/// @param value Serialized integer to parse.
/// @param label Field name used in malformed-artifact diagnostics.
/// @return Parsed 32-bit value.
/// @throws std::runtime_error when the value is negative or exceeds the target field.
[[nodiscard]] std::uint32_t parse_u32(const rpc::JsonValue& value, std::string_view label) {
    const auto parsed = parse_u64(value, label);
    if (parsed > std::numeric_limits<std::uint32_t>::max())
        throw std::runtime_error("Durable decompilation contains an out-of-range " + std::string(label));
    return static_cast<std::uint32_t>(parsed);
}

/// Parses an optional unsigned integer while preserving JSON null as the absent state.
/// @param value Serialized optional value.
/// @param label Field name used in malformed-artifact diagnostics.
/// @return Parsed integer or no value.
[[nodiscard]] std::optional<std::uint64_t> parse_optional_u64(const rpc::JsonValue& value,
                                                               std::string_view label) {
    return value.is_null() ? std::nullopt : std::optional<std::uint64_t>{parse_u64(value, label)};
}

/// Parses an optional 32-bit integer while preserving JSON null as the absent state.
/// @param value Serialized optional value.
/// @param label Field name used in malformed-artifact diagnostics.
/// @return Parsed integer or no value.
[[nodiscard]] std::optional<std::uint32_t> parse_optional_u32(const rpc::JsonValue& value,
                                                               std::string_view label) {
    return value.is_null() ? std::nullopt : std::optional<std::uint32_t>{parse_u32(value, label)};
}

/// Parses one documented variable-fact certainty spelling used in durable source-builder inputs.
/// @param value Serialized fact-state spelling.
/// @return Matching core fact state.
/// @throws std::runtime_error when the spelling is not part of the versioned vocabulary.
[[nodiscard]] core::FactState parse_fact_state(const rpc::JsonValue& value) {
    if (!value.is_string())
        throw std::runtime_error("Durable decompilation fact state must be a string");
    if (value.string() == "unknown")
        return core::FactState::unknown;
    if (value.string() == "unavailable")
        return core::FactState::unavailable;
    if (value.string() == "empty")
        return core::FactState::empty;
    if (value.string() == "present")
        return core::FactState::present;
    throw std::runtime_error("Durable decompilation contains an unsupported fact state");
}

/// Parses a required JSON boolean without accepting integer-like substitutes.
/// @param value Serialized flag.
/// @param label Field name used in malformed-artifact diagnostics.
/// @return Boolean flag.
[[nodiscard]] bool parse_bool(const rpc::JsonValue& value, std::string_view label) {
    if (!value.is_boolean())
        throw std::runtime_error("Durable decompilation " + std::string(label) + " must be a boolean");
    return value.boolean();
}

/// Parses a nullable JSON boolean for native flags whose absence is semantically meaningful.
/// @param value Serialized optional flag.
/// @param label Field name used in malformed-artifact diagnostics.
/// @return Boolean value or no value.
[[nodiscard]] std::optional<bool> parse_optional_bool(const rpc::JsonValue& value, std::string_view label) {
    if (value.is_null())
        return std::nullopt;
    return parse_bool(value, label);
}

/// Restores one sequence of 64-bit identities from the portable decimal-string array.
/// @param value JSON array of operation or markup identities.
/// @param label Field name used in malformed-artifact diagnostics.
/// @return Ordered identities as captured by the native result.
[[nodiscard]] std::vector<std::uint64_t> parse_u64_array(const rpc::JsonValue& value, std::string_view label) {
    if (!value.is_array())
        throw std::runtime_error("Durable decompilation " + std::string(label) + " must be an array");
    std::vector<std::uint64_t> result;
    result.reserve(value.array().size());
    for (const auto& item : value.array())
        result.push_back(parse_u64(item, label));
    return result;
}

/// Restores a data-flow variable using stable identities and the exact captured storage/live-range facts.
/// @param value JSON object representing one recovered native variable.
/// @return Owned variable description with no native pointer dependencies.
[[nodiscard]] core::VariableDescription parse_variable(const rpc::JsonValue& value) {
    if (!value.is_object())
        throw std::runtime_error("Durable decompilation variable must be an object");
    core::VariableDescription variable;
    variable.id = core::EntityId{value.at("id").string()};
    variable.name_state = parse_fact_state(value.at("nameState"));
    variable.name = value.at("name").string();
    variable.type_state = parse_fact_state(value.at("typeState"));
    variable.type = core::DataTypeId{value.at("type").string()};
    variable.storage_state = parse_fact_state(value.at("storageState"));
    for (const auto& piece : value.at("storage").array())
        variable.storage.pieces.emplace_back(piece.at("space").string(), parse_u64(piece.at("offset"), "storage offset"),
                                             parse_u32(piece.at("size"), "storage size"));
    variable.live_ranges_state = parse_fact_state(value.at("liveRangesState"));
    for (const auto& range : value.at("liveRanges").array())
        variable.live_ranges.push_back(core::AddressRange{
            core::Address{core::AddressSpaceId{range.at("startSpace").string()},
                         parse_u64(range.at("startOffset"), "live-range start")},
            core::Address{core::AddressSpaceId{range.at("endSpace").string()},
                         parse_u64(range.at("endOffset"), "live-range end")}});
    variable.source = value.at("source").string();
    variable.isolated = parse_bool(value.at("isolated"), "variable isolated flag");
    variable.committed = parse_bool(value.at("committed"), "variable committed flag");
    variable.first_use_address = parse_optional_u64(value.at("firstUseAddress"), "variable first-use address");
    return variable;
}

/// Restores only the native evidence required by either source text or the complete debugger presentation.
/// @param function Current canonical function snapshot that owns the immutable native evidence.
/// @param envelope Durable artifact JSON object with the versioned `rpcBuildInput` member.
/// @param include_high_pcode_graph Whether to restore debugger graph and navigation evidence.
    /// @return Reconstructed source-builder fields and, when requested, complete graph evidence.
/// @throws std::runtime_error when the envelope is malformed or uses an unsupported build-input version.
[[nodiscard]] core::Decompilation restore(const core::FunctionSnapshot& function, const rpc::JsonValue& envelope,
                                          bool include_high_pcode_graph) {
    if (!envelope.is_object())
        throw std::runtime_error("Durable function artifact must be a JSON object");
    const auto* input = envelope.find("rpcBuildInput");
    if (input == nullptr || !input->is_object() || !input->find("version") || !input->at("version").is_integer() ||
        input->at("version").integer() != 2)
        throw std::runtime_error("Durable function artifact has no supported RPC build input");
    core::Decompilation result;
    result.function = function.key;
    result.read_revision = core::Revision{parse_u64(envelope.at("readRevision"), "read revision")};
    result.status = core::DecompilationStatus::complete;
    result.c_source = input->at("cSource").string();
    result.has_hidden_return_parameter =
        parse_bool(input->at("hasHiddenReturnParameter"), "hidden return parameter flag");
    result.hidden_return_parameter_name = input->at("hiddenReturnParameterName").string();
    if (include_high_pcode_graph)
        result.high_pcode = input->at("highPcode").string();

    for (const auto& value : input->at("markupNodes").array()) {
        core::DecompilationMarkupNode node;
        if (!include_high_pcode_graph) {
            node.varnode_ref = parse_optional_u32(value.at("varnodeRef"), "markup varnode reference");
            if (node.varnode_ref)
                result.markup_nodes.push_back(std::move(node));
            continue;
        }
        node.id = parse_u64(value.at("id"), "markup node identity");
        node.element = value.at("element").string();
        node.content = value.at("content").string();
        node.selectable = parse_bool(value.at("selectable"), "markup selectable flag");
        node.parent_id = parse_optional_u64(value.at("parentId"), "markup parent identity");
        node.statement_id = parse_optional_u64(value.at("statementId"), "markup statement identity");
        node.varnode_ref = parse_optional_u32(value.at("varnodeRef"), "markup varnode reference");
        if (!value.at("fieldOffset").is_null()) {
            if (!value.at("fieldOffset").is_integer())
                throw std::runtime_error("Durable decompilation field offset must be an integer or null");
            node.field_offset = value.at("fieldOffset").integer();
        }
        node.primary_operation_ref = parse_optional_u64(value.at("primaryOperationRef"), "markup operation reference");
        node.operation_refs = parse_u64_array(value.at("operationRefs"), "markup operation references");
        node.originating_addresses = parse_u64_array(value.at("originatingAddresses"), "markup source addresses");
        result.markup_nodes.push_back(std::move(node));
    }

    for (const auto& value : input->at("varnodes").array()) {
        core::DecompilationVarnodeProvenance varnode;
        varnode.create_index = parse_u32(value.at("createIndex"), "varnode creation index");
        varnode.space = value.at("space").string();
        varnode.offset = parse_u64(value.at("offset"), "varnode offset");
        varnode.size = parse_u32(value.at("size"), "varnode size");
        varnode.high_variable_name = value.at("name").string();
        varnode.stable_symbol_identity = value.at("symbolIdentity").string();
        varnode.symbol_first_use_address =
            parse_optional_u64(value.at("symbolFirstUseAddress"), "symbol first-use address");
        if (include_high_pcode_graph) {
            varnode.defining_op = parse_optional_u64(value.at("definingOp"), "varnode definition");
            varnode.clang_node_ids = parse_u64_array(value.at("clangNodeIds"), "varnode markup identities");
            varnode.referenced_operation = parse_optional_u64(value.at("referencedOperation"), "referenced operation");
        }
        result.varnode_provenance.push_back(std::move(varnode));
    }

    if (include_high_pcode_graph) {
        for (const auto& value : input->at("pcodeOperations").array()) {
            core::DecompilationPcodeOperationProvenance operation;
            operation.sequence = parse_u64(value.at("sequence"), "P-code sequence");
            operation.opcode = value.at("opcode").string();
            operation.opcode_value = parse_u32(value.at("opcodeValue"), "P-code opcode value");
            operation.address_space = value.at("addressSpace").string();
            operation.address = parse_u64(value.at("address"), "P-code address");
            operation.output_varnode = parse_optional_u32(value.at("outputVarnode"), "P-code output varnode");
            for (const auto& input_id : value.at("inputVarnodes").array())
                operation.input_varnodes.push_back(parse_u32(input_id, "P-code input varnode"));
            operation.clang_node_ids = parse_u64_array(value.at("clangNodeIds"), "P-code markup identities");
            operation.parent_block = parse_optional_u32(value.at("parentBlock"), "P-code parent block");
            for (const auto& phi_value : value.at("phiInputs").array()) {
                core::DecompilationPhiInputProvenance phi;
                phi.operand_ordinal = parse_u32(phi_value.at("operandOrdinal"), "phi operand ordinal");
                phi.predecessor_block = parse_optional_u32(phi_value.at("predecessorBlock"), "phi predecessor block");
                phi.predecessor_outgoing_ordinal =
                    parse_optional_u32(phi_value.at("predecessorOutgoingOrdinal"), "phi outgoing ordinal");
                phi.incoming_ordinal = parse_optional_u32(phi_value.at("incomingOrdinal"), "phi incoming ordinal");
                operation.phi_inputs.push_back(std::move(phi));
            }
            if (!value.at("memorySpace").is_null())
                operation.memory_space = value.at("memorySpace").string();
            if (!value.at("callTargetSpace").is_null())
                operation.call_target_space = value.at("callTargetSpace").string();
            operation.call_target_address = parse_optional_u64(value.at("callTargetAddress"), "callee address");
            result.pcode_provenance.push_back(std::move(operation));
        }

        for (const auto& value : input->at("instructionProvenance").array()) {
            core::DecompilationInstructionProvenance instruction;
            instruction.address_space = value.at("addressSpace").string();
            instruction.address = parse_u64(value.at("address"), "instruction address");
            instruction.length = parse_u32(value.at("length"), "instruction length");
            instruction.pcode_operations =
                parse_u64_array(value.at("pcodeOperations"), "instruction P-code references");
            instruction.clang_node_ids = parse_u64_array(value.at("clangNodeIds"), "instruction markup identities");
            result.instruction_provenance.push_back(std::move(instruction));
        }

        for (const auto& value : input->at("debugMappings").array()) {
            core::DecompilationDebugInstructionMapping mapping;
            mapping.address = parse_u64(value.at("address"), "debug instruction address");
            mapping.length = parse_u32(value.at("length"), "debug instruction length");
            mapping.source_anchor_id = parse_u64(value.at("sourceAnchorId"), "debug source anchor");
            const auto& kind = value.at("kind").string();
            if (kind == "semantic")
                mapping.kind = core::DecompilationDebugMappingKind::semantic;
            else if (kind == "dataFlow")
                mapping.kind = core::DecompilationDebugMappingKind::data_flow;
            else if (kind == "coverage")
                mapping.kind = core::DecompilationDebugMappingKind::coverage;
            else
                throw std::runtime_error("Durable decompilation contains an unsupported debug mapping kind");
            result.debug_instruction_mappings.push_back(mapping);
        }
    }

    // Source-only publication needs native memory widths, PTRADD strides and CALL result storage.
    // Keep the minimal operation evidence used by source rewriting, not debugger or CFG DTOs.
    // Dropping CALL here used to silently disable the observed-register ABI repair during publication.
    if (!include_high_pcode_graph) {
        if (const auto* operations = input->find("pcodeOperations");
            operations && operations->is_array() && operations->array().size() <= 500000U) {
            std::size_t retained_operands{};
            for (const auto& value : operations->array()) {
                const auto* opcode = value.find("opcode");
                const auto* operands = value.find("inputVarnodes");
                if (!opcode || !opcode->is_string() || !operands || !operands->is_array())
                    continue;
                const auto& name = opcode->string();
                const auto count = operands->array().size();
                const bool pointer_add = (name == "+" || name == "PTRADD" || name == "ptradd") && count == 3U;
                const bool load = (name == "load" || name == "LOAD") && count == 2U;
                const bool store = (name == "store" || name == "STORE") && count == 3U;
                const bool call = name == "CALL" || name == "call";
                if (!pointer_add && !load && !store && !call)
                    continue;
                if (count > 1000000U - retained_operands) {
                    // A partial set could incorrectly turn conflicting access widths into a unique fact.
                    result.pcode_provenance.clear();
                    break;
                }
                retained_operands += count;
                core::DecompilationPcodeOperationProvenance operation;
                operation.opcode = name;
                if (const auto* output = value.find("outputVarnode"))
                    operation.output_varnode = parse_optional_u32(*output, "P-code output varnode");
                if (call) {
                    if (const auto* space = value.find("callTargetSpace"); space && space->is_string())
                        operation.call_target_space = space->string();
                    if (const auto* address = value.find("callTargetAddress"))
                        operation.call_target_address = parse_optional_u64(*address, "callee address");
                }
                for (const auto& operand : operands->array())
                    operation.input_varnodes.push_back(parse_u32(operand, "P-code input varnode"));
                result.pcode_provenance.push_back(std::move(operation));
            }
        }
    }

    for (const auto& value : input->at("recoveredVariables").array())
        result.recovered_variables.push_back(parse_variable(value));

    if (include_high_pcode_graph) {
        for (const auto& value : input->at("controlFlowBlocks").array()) {
            core::DecompilationHighControlFlowBlock block;
            block.id = parse_u32(value.at("id"), "CFG block identity");
            block.address_space = value.at("addressSpace").string();
            block.entry_address = parse_optional_u64(value.at("entryAddress"), "CFG block entry address");
            result.high_control_flow_blocks.push_back(std::move(block));
        }

        for (const auto& value : input->at("controlFlowEdges").array()) {
            core::DecompilationHighControlFlowEdge edge;
            edge.source_block = parse_u32(value.at("sourceBlock"), "CFG source block");
            edge.target_block = parse_u32(value.at("targetBlock"), "CFG target block");
            edge.outgoing_ordinal = parse_u32(value.at("outgoingOrdinal"), "CFG outgoing ordinal");
            edge.incoming_ordinal = parse_u32(value.at("incomingOrdinal"), "CFG incoming ordinal");
            edge.back_edge = parse_bool(value.at("backEdge"), "CFG back-edge flag");
            edge.loop_edge = parse_bool(value.at("loopEdge"), "CFG loop-edge flag");
            edge.irreducible = parse_bool(value.at("irreducible"), "CFG irreducible flag");
            edge.goto_edge = parse_bool(value.at("gotoEdge"), "CFG goto-edge flag");
            edge.loop_exit = parse_bool(value.at("loopExit"), "CFG loop-exit flag");
            edge.default_switch = parse_bool(value.at("defaultSwitch"), "CFG default-switch flag");
            const auto& condition = value.at("conditionState").string();
            if (condition == "unknown")
                edge.condition_state = core::DecompilationHighControlFlowConditionState::unknown;
            else if (condition == "noCondition")
                edge.condition_state = core::DecompilationHighControlFlowConditionState::no_condition;
            else if (condition == "cbranch")
                edge.condition_state = core::DecompilationHighControlFlowConditionState::cbranch;
            else
                throw std::runtime_error("Durable decompilation contains an unsupported CFG condition state");
            edge.branch_condition_value = parse_optional_u32(value.at("branchConditionValue"), "CFG condition varnode");
            edge.native_true_edge = parse_optional_bool(value.at("nativeTrueEdge"), "CFG native true-edge flag");
            edge.condition_boolean_flip =
                parse_optional_bool(value.at("conditionBooleanFlip"), "CFG boolean flip flag");
            edge.fallthrough_when_true =
                parse_optional_bool(value.at("fallthroughWhenTrue"), "CFG fallthrough polarity");
            result.high_control_flow_edges.push_back(std::move(edge));
        }
    }
    return result;
}

} // namespace function_artifact_decoder_detail

namespace function_artifact_builder_detail {

/// Relates register copies of a HighSymbol to the exact RAM storage carried by its own provenance.
/// An identity tied to conflicting RAM addresses has no usable canonical address.
class GlobalVarnodeOrigins final {
public:
    explicit GlobalVarnodeOrigins(std::span<const core::DecompilationVarnodeProvenance> varnodes) {
        for (const auto& value : varnodes) {
            if (value.space != "ram" || value.stable_symbol_identity.empty() || value.high_variable_name.empty())
                continue;
            const auto [entry, inserted] = origins_.try_emplace(value.stable_symbol_identity, &value);
            if (!inserted && entry->second != nullptr &&
                (entry->second->offset != value.offset || entry->second->high_variable_name != value.high_variable_name))
                entry->second = nullptr;
        }
    }

    [[nodiscard]] const core::DecompilationVarnodeProvenance* ram_origin(
        const core::DecompilationVarnodeProvenance& value) const {
        const auto found = origins_.find(value.stable_symbol_identity);
        if (found == origins_.end() || found->second == nullptr ||
            found->second->high_variable_name != value.high_variable_name)
            return nullptr;
        return found->second;
    }

private:
    std::unordered_map<std::string_view, const core::DecompilationVarnodeProvenance*> origins_;
};

struct NamespaceWrapperLine final {
    std::string name;
    std::size_t content_start{};
    std::size_t content_end{};
    std::size_t next_line_start{};
};

/// Parses the next named namespace opening after blank lines, comments, and includes.
/// @param source Function source being scanned.
/// @param scan_start Position from which to find the next leading wrapper.
/// @return Namespace name and source offsets for its opening line.
[[nodiscard]] std::optional<NamespaceWrapperLine> next_namespace_wrapper_line(std::string_view source,
                                                                              std::size_t scan_start = 0U) {
    for (auto line_start = scan_start; line_start < source.size();) {
        const auto line_end = source.find('\n', line_start);
        const auto line_limit = line_end == std::string_view::npos ? source.size() : line_end;
        const auto first = source.find_first_not_of(" \t\r", line_start);
        if (first == std::string_view::npos || first >= line_limit) {
            if (line_end == std::string_view::npos)
                return std::nullopt;
            line_start = line_end + 1U;
            continue;
        }

        auto content = source.substr(first, line_limit - first);
        if (content.starts_with("//") || content.starts_with("#include")) {
            if (line_end == std::string_view::npos)
                return std::nullopt;
            line_start = line_end + 1U;
            continue;
        }
        constexpr std::string_view namespace_prefix{"namespace "};
        constexpr std::string_view inline_namespace_prefix{"inline namespace "};
        if (content.starts_with(inline_namespace_prefix))
            content.remove_prefix(inline_namespace_prefix.size());
        else if (content.starts_with(namespace_prefix))
            content.remove_prefix(namespace_prefix.size());
        else
            return std::nullopt;

        while (!content.empty() && (content.back() == ' ' || content.back() == '\t' || content.back() == '\r'))
            content.remove_suffix(1U);
        if (!content.ends_with('{'))
            return std::nullopt;
        content.remove_suffix(1U);
        while (!content.empty() && (content.back() == ' ' || content.back() == '\t' || content.back() == '\r'))
            content.remove_suffix(1U);
        if (content.empty() || content.find_first_of(" \t\r\n{}") != std::string_view::npos)
            return std::nullopt;
        return NamespaceWrapperLine{std::string{content}, first, line_limit,
                                    line_end == std::string_view::npos ? source.size() : line_end + 1U};
    }
    return std::nullopt;
}

/// Removes only complete leading namespace wrappers, leaving every declaration and function-body byte intact.
/// @param source Function source whose leading namespace scopes should be normalized by the caller.
/// @return True when at least one matching opening and closing namespace pair was removed.
[[nodiscard]] bool strip_leading_namespace_wrappers(std::string& source) {
    std::vector<NamespaceWrapperLine> wrappers;
    for (std::size_t scan_start{}; scan_start < source.size();) {
        auto wrapper = next_namespace_wrapper_line(source, scan_start);
        if (!wrapper)
            break;
        scan_start = wrapper->next_line_start;
        wrappers.push_back(std::move(*wrapper));
    }
    if (wrappers.empty())
        return false;

    std::vector<std::pair<std::size_t, std::size_t>> lines_to_remove;
    lines_to_remove.reserve(wrappers.size() * 2U);
    for (const auto& wrapper : wrappers)
        lines_to_remove.emplace_back(wrapper.content_start, wrapper.content_end);

    auto suffix_limit = source.size();
    for (auto wrapper = wrappers.begin(); wrapper != wrappers.end(); ++wrapper) {
        const auto closing_line_limit = source.find_last_not_of(" \t\r\n", suffix_limit == 0U ? 0U : suffix_limit - 1U);
        if (closing_line_limit == std::string::npos || closing_line_limit >= suffix_limit)
            return false;
        auto closing_line_start = source.rfind('\n', closing_line_limit);
        closing_line_start = closing_line_start == std::string::npos ? 0U : closing_line_start + 1U;
        const auto newline = source.find('\n', closing_line_start);
        const auto closing_line_end = newline == std::string::npos ? suffix_limit : std::min(newline, suffix_limit);
        auto closing_content_end = closing_line_end;
        while (closing_content_end > closing_line_start &&
               (source[closing_content_end - 1U] == ' ' || source[closing_content_end - 1U] == '\t' ||
                source[closing_content_end - 1U] == '\r'))
            --closing_content_end;
        const auto closing_line = std::string_view{source}.substr(closing_line_start,
                                                                  closing_content_end - closing_line_start);
        const auto first = closing_line.find_first_not_of(" \t");
        if (first == std::string_view::npos ||
            closing_line.substr(first) != "} // namespace " + wrapper->name)
            return false;
        lines_to_remove.emplace_back(closing_line_start + first, closing_line_end);
        suffix_limit = closing_line_start;
    }

    std::ranges::sort(lines_to_remove, std::greater<>{});
    for (const auto& [start, end] : lines_to_remove)
        source.erase(start, end - start);
    return true;
}

/// Checks whether the function token in a native declaration is explicitly class- or namespace-qualified.
/// @param source Native source containing the declaration.
/// @param function_name Emitted unqualified function token.
/// @return True when the token is immediately preceded by `::` in its declarator.
[[nodiscard]] bool declaration_function_name_is_qualified(std::string_view source, std::string_view function_name) {
    if (function_name.empty())
        return false;
    const auto declaration_end = source.find('(');
    if (declaration_end == std::string_view::npos)
        return false;
    const auto name_position = source.rfind(function_name, declaration_end);
    if (name_position == std::string_view::npos || name_position < 2U)
        return false;
    return source.substr(name_position - 2U, 2U) == "::";
}

/// Checks whether a qualified declaration already names its function through the resolved output namespace.
/// @param source Native source containing the declaration.
/// @param function_name Emitted unqualified function token.
/// @param name_space Collision-resolved output namespace.
/// @return True when the function token is preceded by the complete resolved namespace path.
[[nodiscard]] bool declaration_function_name_uses_namespace(std::string_view source, std::string_view function_name,
                                                             std::string_view name_space) {
    if (function_name.empty() || name_space.empty())
        return false;
    const auto declaration_end = source.find('(');
    if (declaration_end == std::string_view::npos)
        return false;
    const auto name_position = source.rfind(function_name, declaration_end);
    if (name_position == std::string_view::npos)
        return false;
    const auto expected_prefix = std::string{name_space} + "::";
    return source.substr(0U, name_position).ends_with(expected_prefix);
}

/// Locates the contiguous lexicographic range for one function-scoped identity prefix.
/// These maps retain entries across generated functions, so iterating the whole map per build scales with project size.
template <typename Map>
[[nodiscard]] auto prefix_range(const Map& values, const std::string& prefix) {
    auto first = values.lower_bound(prefix);
    auto last = first;
    while (last != values.end() && last->first.starts_with(prefix))
        ++last;
    return std::pair{first, last};
}

} // namespace function_artifact_builder_detail

/// Optional per-stage timings for one function-artifact build.
/// Values are wall-clock microseconds and are collected only when a caller supplies this structure.
struct GeneratedFunctionArtifactBuildTimings final {
    std::int64_t setup_elapsed_us{};
    std::int64_t varnode_reconciliation_elapsed_us{};
    std::int64_t recovered_variable_reconciliation_elapsed_us{};
    std::int64_t initial_source_rewrite_elapsed_us{};
    std::int64_t global_markup_resolution_elapsed_us{};
    std::int64_t source_composition_elapsed_us{};
    std::int64_t final_source_edits_elapsed_us{};
    std::int64_t called_functions_lookup_elapsed_us{};
    std::int64_t function_include_resolution_elapsed_us{};
    std::int64_t function_namespace_resolution_elapsed_us{};
    std::int64_t current_function_header_path_elapsed_us{};
    std::int64_t function_type_header_paths_elapsed_us{};
    std::int64_t callee_header_owner_lookup_elapsed_us{};
    std::int64_t callee_dependency_assembly_elapsed_us{};
    std::int64_t callee_dependency_sort_elapsed_us{};
    std::int64_t global_include_resolution_elapsed_us{};
    std::int64_t compose_function_source_elapsed_us{};
    std::int64_t post_composition_adjustments_elapsed_us{};
};

/// Supplies project-owned snapshots, overlays, and callbacks for one synchronous artifact build.
/// All spans and references are borrowed until `GeneratedFunctionArtifactBuilder::build` returns.
struct GeneratedFunctionArtifactBuildContext final {
    /// Materialization operations used for source spelling and text transforms.
    const core::contracts::ISourceMaterializationService* materialization_service{};
    /// The data types associated with this generated function artifact build context.
    std::span<const core::DataTypeDescriptor> data_types;
    /// Target ABI pointer width used to match native slices to generated pointer declarations.
    std::size_t target_pointer_size{};
    /// Sparse namespace paths captured for this artifact's pinned project revision.
    std::shared_ptr<const core::NamespacePathMappingIndex> namespace_path_mappings;
    /// The data objects associated with this generated function artifact build context.
    std::span<const core::DataObject> data_objects;
    /// Address-backed project symbols whose canonical data types may cover interior global references.
    std::span<const core::Symbol> symbols;
    /// Optional indexed lookup into the same pinned type snapshot; empty callers fall back to the borrowed type span.
    std::function<const core::DataTypeDescriptor*(std::string_view)> find_data_type;
    /// Resolves bounded, qualified native type spellings to stable IDs for expression evidence only.
    std::function<std::map<std::string, std::string, std::less<>>(std::string_view)> expression_type_ids_by_spelling;
    /// Optional interval lookup for typed global references; empty callers scan the borrowed symbol span.
    std::function<const core::Symbol*(std::string_view, std::uint64_t)> find_typed_global_symbol;
    /// Optional function-scoped lookup for a typed-data object beginning at an exact address.
    std::function<const core::DataObject*(std::string_view, std::uint64_t)> find_data_object;
    /// Reads the full requested extent only from a proven, non-executable read-only image region.
    std::function<std::optional<core::Bytes>(std::uint64_t, std::uint32_t)> read_readonly_global_bytes;
    /// Optional function-scoped lookup for a named data/label symbol at an exact address.
    std::function<const core::Symbol*(std::string_view, std::uint64_t)> find_named_global_symbol;
    /// Revision-pinned instruction set for the function whose source map is being constructed.
    std::span<const core::Instruction> function_instructions;
    /// Name overrides applied to variables in generated function sources.
    const std::map<std::string, std::pair<std::string, std::string>>& variable_renames;
    /// User-selected global names indexed by stable symbol identity.
    const std::map<std::string, std::pair<std::string, std::string>>& global_renames;
    /// User-selected function names indexed by stable function identity.
    const std::map<std::string, std::pair<std::string, std::string>>& function_renames;
    /// User-selected source types indexed by stable symbol identity.
    const std::map<std::string, std::string>& global_type_overrides;
    /// User-selected source types indexed by stable function-scoped local identity.
    const std::map<std::string, std::string>& local_type_overrides;
    /// User-selected local type overrides paired with the exact mapped storage used by native decompilation.
    const std::map<std::string, core::VariableDescription>& local_variable_type_bindings;
    /// Resolved global symbol names indexed by stable symbol identity.
    std::map<std::string, std::string>& global_symbol_names;
    /// Stable symbol names assigned to function parameters.
    std::map<std::string, std::string>& parameter_symbol_names;
    /// Stable symbol names assigned to function locals.
    std::map<std::string, std::string>& local_symbol_names;
    /// Callback that resolves the signature used to render a function declaration.
    std::function<std::optional<core::SourceMaterializationFunctionSignatureRecovery>(
        const core::FunctionSnapshot&, std::string_view, bool)> signature_for_source;
    /// Resolves bounded imported calls in one source buffer to exact external functions and library headers.
    std::function<std::vector<core::SourceMaterializationImportedFunctionCall>(
        const core::FunctionSnapshot&, std::string_view, std::span<const core::FunctionSnapshot>)>
        imported_function_calls;
    /// Callback that rebuilds a source declaration from the current signature and canonical type spellings.
    std::function<std::string(const core::FunctionSnapshot&, std::string_view,
                              const std::optional<core::FunctionSignature>&, bool)>
        render_function_declaration;
    /// Callback that resolves a data-type identity to its source-language name.
    std::function<std::string(std::string_view)> type_name;
    /// Renders the same abstract type declarator as a parameter in an emitted function header.
    std::function<std::string(std::string_view)> source_parameter_type;
    /// Callback that resolves one referenced type to its generated header without loading the project-wide catalog.
    std::function<std::optional<std::string>(std::string_view)> type_source_path;
    /// Callback that resolves namespace components against source-visible type and host-name collisions.
    std::function<std::string(std::string_view)> source_namespace_name;
    /// Callback that resolves an address-backed global to its current generated declaration header.
    std::function<std::optional<std::string>(const GeneratedGlobalSymbol&)> global_file_path;
    /// Callback that resolves a register-space coordinate to the language-defined register name, or empty when unknown.
    std::function<std::string(std::string_view, std::uint64_t, std::uint32_t)> register_name;
    /// Callback that returns functions directly called by the supplied function.
    std::function<std::vector<core::FunctionSnapshot>(const core::FunctionSnapshot&)> called_functions;
    /// Callback that builds a project-relative path for generated function source.
    std::function<std::filesystem::path(const core::FunctionSnapshot&, std::string_view)> function_source_relative_path;
    /// Callback that resolves callee header paths through a bounded set-oriented ownership lookup.
    std::function<std::vector<std::filesystem::path>(std::span<const core::FunctionSnapshot>)>
        function_source_relative_paths;
    /// Callback that resolves signature and committed local-variable headers needed by the implementation unit.
    std::function<std::vector<std::string>(const core::FunctionSnapshot&, std::string_view,
                                           const std::optional<core::FunctionSignature>&)>
        function_type_header_paths;
    /// Callback that returns the generated source filename for a function.
    std::function<std::string(const core::FunctionSnapshot&)> function_source_name;
    /// Callback that returns the fully qualified C++ name after namespace and duplicate-name resolution.
    std::function<std::string(const core::FunctionSnapshot&)> source_qualified_function_name;
    /// Callback that appends function declaration entries to the generated source map.
    std::function<void(JsonValue::Array&, const core::FunctionSnapshot&, const std::optional<core::FunctionSignature>&,
                       std::string_view, std::size_t)>
        append_declaration_entries;
    /// Optional timing sink for isolating expensive builder stages without retaining per-function data.
    GeneratedFunctionArtifactBuildTimings* timings{};
};

/// Converts one completed native decompilation into the immutable generated source and mapping artifact.
class GeneratedFunctionArtifactBuilder final {
public:
    /// Restores the native evidence subset required by RPC artifact and generated-test snapshot builders.
    /// @param function Current canonical function snapshot owning the durable artifact.
    /// @param durable_envelope Parsed durable native-artifact JSON object.
    /// @return Reconstructed complete native result fields consumed by RPC-level builders.
    /// @throws std::exception when the versioned source-builder input is malformed or unsupported.
    [[nodiscard]] static core::Decompilation
    restore_from_durable(const core::FunctionSnapshot& function, const JsonValue& durable_envelope,
                         GeneratedFunctionArtifactBuildMode mode = GeneratedFunctionArtifactBuildMode::complete) {
        return function_artifact_decoder_detail::restore(function, durable_envelope,
                                                         mode == GeneratedFunctionArtifactBuildMode::complete);
    }

    /// Rebuilds a complete RPC presentation from provenance retained with the durable native artifact.
    /// @param function Current canonical function snapshot selected by the project query.
    /// @param durable_envelope Versioned native artifact object read from the runtime SQLite sidecar.
    /// @param context Operation context carrying type/register resolution and source-map callbacks.
    /// @param mode Build detail required by the caller; file publication can omit debugger-only graph DTOs.
    /// @return Generated source and only the signature/global context or complete DTOs requested by `mode`.
    /// @throws std::exception when the durable build input is absent, malformed, or unsupported.
    [[nodiscard]] static GeneratedFunctionArtifact
    build_from_durable(const core::FunctionSnapshot& function, const JsonValue& durable_envelope,
                       const GeneratedFunctionArtifactBuildContext& context,
                       GeneratedFunctionArtifactBuildMode mode = GeneratedFunctionArtifactBuildMode::complete) {
        const auto restored = restore_from_durable(function, durable_envelope, mode);
        return build(function, restored, context, mode);
    }

    /// Builds generated text, P-Code DTOs, recovered local-variable storage, source mappings, and symbol entries.
    /// @param function Function identity or snapshot to process.
    /// @param decompilation Decompilation result used to build the generated function artifact.
    /// @param context Operation context carrying identity, type/register resolution, and project-owned source mappings.
    /// @param mode Build detail required by the caller; file publication can omit debugger-only graph DTOs.
    /// @return Immutable generated source and signature, plus graph/storage/navigation data in complete mode.
    /// @throws std::exception when artifact construction or a required context callback fails.
    [[nodiscard]] static GeneratedFunctionArtifact build(const core::FunctionSnapshot& function,
                                                         const core::Decompilation& decompilation,
                                                         const GeneratedFunctionArtifactBuildContext& context,
                                                         GeneratedFunctionArtifactBuildMode mode =
                                                             GeneratedFunctionArtifactBuildMode::complete) {
        using Clock = std::chrono::steady_clock;
        const auto elapsed_us = [](Clock::time_point started_at) {
            return std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - started_at).count();
        };
        if (context.timings != nullptr)
            *context.timings = {};
        auto stage_started_at = context.timings != nullptr ? Clock::now() : Clock::time_point{};
        if (context.materialization_service == nullptr)
            throw std::runtime_error("Function artifact builder requires the source-materialization contract");
        const core::Decompilation* result = &decompilation;
        const bool include_high_pcode_graph = mode == GeneratedFunctionArtifactBuildMode::complete;
        GeneratedFunctionArtifact artifact;
        artifact.high_pcode_complete = include_high_pcode_graph;
        artifact.has_hidden_return_parameter = result->has_hidden_return_parameter;
        artifact.source = result->c_source;
        std::vector<core::SourceMaterializationImportedFunctionCall> imported_function_calls;
        if (context.imported_function_calls)
            imported_function_calls = context.imported_function_calls(
                function, artifact.source, std::span<const core::FunctionSnapshot>{});
        std::vector<core::SourceMaterializationFunctionTextEdit> initial_source_edits;
        // Long native declarators can wrap the address label onto a line the declaration renderer does not inspect.
        // Replace only the exact generated fallback first so the canonical identity survives any line wrapping.
        const auto address_fallback = std::format("FUN_{:X}", function.key.entry.offset);
        if (!function.name.empty() && function.name != address_fallback)
            initial_source_edits.push_back({core::SourceMaterializationFunctionTextEditKind::identifier,
                                            address_fallback, function.name, {}});
        if (result->has_hidden_return_parameter && !result->hidden_return_parameter_name.empty() &&
            result->hidden_return_parameter_name != "__return_storage_ptr__")
            initial_source_edits.push_back({core::SourceMaterializationFunctionTextEditKind::identifier,
                                            result->hidden_return_parameter_name,
                                            "__return_storage_ptr__", {}});
        if (auto recovered_signature = context.signature_for_source(
                function, result->c_source, result->has_hidden_return_parameter)) {
            artifact.signature = std::move(recovered_signature->signature);
            artifact.c_linkage = recovered_signature->c_linkage;
        }
        if (include_high_pcode_graph)
            artifact.high_pcode = result->high_pcode;
        // Re-key overrides from current native symbols so a size-changed HighSymbol cannot leave both its old and new
        // identities applying the same storage edit to the generated source.
        std::map<std::string, std::string> effective_local_type_overrides;
        std::map<std::string, std::string> current_local_names;
        const std::string function_scope_prefix = function.key.entity.value() + ".";
        const std::string local_scope_prefix = function.key.entity.value() + ".local.";
        const auto function_variable_rename_range = function_artifact_builder_detail::prefix_range(
            context.variable_renames, function_scope_prefix);
        const auto local_type_binding_range = function_artifact_builder_detail::prefix_range(
            context.local_variable_type_bindings, local_scope_prefix);
        // A mapped storage address plus first-use scope is the durable fallback when assigning a wider type changes
        // the native HighSymbol entry size, and therefore changes its serialized identity on the next decompilation.
        const auto local_type_override_for = [&](std::string_view symbol_id,
                                                 const core::DecompilationVarnodeProvenance& varnode)
            -> std::optional<std::string> {
            if (const auto exact = context.local_type_overrides.find(std::string{symbol_id});
                exact != context.local_type_overrides.end())
                return exact->second;
            for (auto binding = local_type_binding_range.first; binding != local_type_binding_range.second; ++binding) {
                const auto& binding_value = binding->second;
                if (binding_value.first_use_address &&
                    varnode.symbol_first_use_address != binding_value.first_use_address)
                    continue;
                for (const auto& storage : binding_value.storage.pieces) {
                    const bool same_storage = storage.space.name() == varnode.space && varnode.offset >= storage.offset &&
                                              varnode.offset - storage.offset < storage.size;
                    // Without first-use metadata, only the mapped object's base can safely recover the identity;
                    // an expanded type range can otherwise capture a different local that reuses the stack slot.
                    const bool same_legacy_base =
                        binding_value.first_use_address.has_value() || varnode.offset == storage.offset;
                    if (same_storage && same_legacy_base)
                        return binding_value.type.value();
                }
            }
            return std::nullopt;
        };
        // Reattach a user-approved variable to the latest native decompilation by its persisted symbol identity or
        // by an unambiguous storage range plus first-use scope. The latter survives native HighSymbol resizing after
        // a type edit while avoiding accidental capture of another variable that reuses the same stack slot.
        const auto committed_local_for = [&](std::string_view native_symbol_id,
                                             const core::DecompilationVarnodeProvenance& varnode)
            -> const core::VariableDescription* {
            const auto exact = std::ranges::find_if(function.variables, [&](const auto& candidate) {
                return candidate.committed && candidate.id.value() == native_symbol_id;
            });
            if (exact != function.variables.end())
                return &*exact;

            const core::VariableDescription* storage_match = nullptr;
            for (const auto& candidate : function.variables) {
                if (!candidate.committed || candidate.storage_state != core::FactState::present ||
                    candidate.storage.pieces.empty())
                    continue;
                if (candidate.first_use_address &&
                    candidate.first_use_address != varnode.symbol_first_use_address)
                    continue;
                const bool contains_native_value = std::ranges::any_of(candidate.storage.pieces, [&](const auto& piece) {
                    return piece.size != 0U && piece.space.name() == varnode.space && varnode.offset >= piece.offset &&
                           varnode.offset - piece.offset < piece.size &&
                           (candidate.first_use_address.has_value() || varnode.offset == piece.offset);
                });
                if (!contains_native_value)
                    continue;
                // Overlapping committed storage without a unique first-use match is ambiguous; derive current facts
                // from the native result instead of binding one user's edit to the wrong value.
                if (storage_match != nullptr)
                    return nullptr;
                storage_match = &candidate;
            }
            return storage_match;
        };
        // Declaration-only arrays may have no source varnode, so reconnect them through the exact recovered storage
        // object and its first-use scope before assigning a new generated-local identity.
        const auto committed_local_for_recovered =
            [&](std::string_view native_symbol_id,
                const core::VariableDescription& recovered) -> const core::VariableDescription* {
            const auto exact = std::ranges::find_if(function.variables, [&](const auto& candidate) {
                return candidate.committed && candidate.id.value() == native_symbol_id;
            });
            if (exact != function.variables.end())
                return &*exact;
            if (const auto binding = context.local_variable_type_bindings.find(std::string{native_symbol_id});
                binding != context.local_variable_type_bindings.end())
                return &binding->second;

            const core::VariableDescription* storage_match = nullptr;
            std::string storage_match_id;
            bool ambiguous_storage_match{};
            const auto consider_storage = [&](std::string_view candidate_id,
                                              const core::VariableDescription& candidate) {
                if (candidate.storage_state != core::FactState::present || candidate.storage.pieces.empty() ||
                    (candidate.first_use_address && candidate.first_use_address != recovered.first_use_address))
                    return;
                const bool contains_recovered_storage = std::ranges::any_of(
                    candidate.storage.pieces, [&](const auto& selected_piece) {
                        return selected_piece.size != 0U && std::ranges::any_of(
                            recovered.storage.pieces, [&](const auto& recovered_piece) {
                                return recovered_piece.size != 0U &&
                                       selected_piece.space == recovered_piece.space &&
                                       recovered_piece.offset >= selected_piece.offset &&
                                       recovered_piece.offset - selected_piece.offset < selected_piece.size &&
                                       (candidate.first_use_address.has_value() ||
                                        recovered_piece.offset == selected_piece.offset);
                            });
                    });
                if (!contains_recovered_storage)
                    return;
                if (!storage_match_id.empty() && storage_match_id != candidate_id) {
                    ambiguous_storage_match = true;
                    return;
                }
                storage_match_id = candidate_id;
                storage_match = &candidate;
            };
            for (const auto& candidate : function.variables)
                if (candidate.committed)
                    consider_storage(candidate.id.value(), candidate);
            for (auto binding = local_type_binding_range.first; binding != local_type_binding_range.second; ++binding)
                consider_storage(binding->first, binding->second);
            return ambiguous_storage_match ? nullptr : storage_match;
        };
        std::map<std::string, std::string> committed_name_corrections;
        std::set<std::string> ambiguous_committed_names;
        const auto remember_committed_name = [&](std::string_view native_name, std::string_view selected_name) {
            if (native_name.empty() || selected_name.empty() || native_name == selected_name ||
                ambiguous_committed_names.contains(std::string{native_name}))
                return;
            const auto [entry, inserted] = committed_name_corrections.emplace(native_name, selected_name);
            if (!inserted && entry->second != selected_name) {
                committed_name_corrections.erase(entry);
                ambiguous_committed_names.emplace(native_name);
            }
        };
        // Reuse each exact language-register lookup because many SSA values share the same physical register range.
        std::map<std::tuple<std::string, std::uint64_t, std::uint32_t>, std::string> register_names;
        const auto register_name_for = [&](std::string_view space, std::uint64_t offset,
                                           std::uint32_t size) -> const std::string& {
            const auto key = std::tuple{std::string{space}, offset, size};
            const auto [entry, inserted] = register_names.try_emplace(key);
            if (inserted && context.register_name)
                entry->second = context.register_name(space, offset, size);
            return entry->second;
        };
        std::optional<core::SourceMaterializationHighPcodeProjection> high_pcode_projection;
        if (include_high_pcode_graph) {
            auto projection = context.materialization_service->project_high_pcode(
                core::SourceMaterializationHighPcodeProjectionRequest{.decompilation = *result}, {});
            if (!projection)
                throw RpcError{-32001, "Could not project High-Pcode data: " + projection.error().message};
            if (projection->values.size() != result->varnode_provenance.size() ||
                projection->operations.size() != result->pcode_provenance.size())
                throw std::runtime_error("High-Pcode projection does not match its native snapshot");
            high_pcode_projection.emplace(std::move(*projection));
        }

        if (context.timings != nullptr)
            context.timings->setup_elapsed_us = elapsed_us(stage_started_at);
        if (context.timings != nullptr)
            stage_started_at = Clock::now();
        for (std::size_t varnode_index = 0; varnode_index < result->varnode_provenance.size(); ++varnode_index) {
            const auto& varnode = result->varnode_provenance[varnode_index];
            std::optional<std::string> symbol_id;
            std::string symbol_name = varnode.high_variable_name;
            std::optional<std::string> display_type;
            if (!varnode.high_variable_name.empty() && (varnode.space == "ram" || varnode.space == "register" ||
                                                        varnode.space == "stack" || varnode.space == "unique")) {
                const bool global = varnode.space == "ram";
                const auto* data_symbol =
                    global ? typed_global_symbol_for(context, varnode.space, varnode.offset) : nullptr;
                const auto global_offset =
                    data_symbol && data_symbol->address ? data_symbol->address->offset : varnode.offset;
                const auto* named_global_symbol =
                    global ? named_global_symbol_for(context, varnode.space, global_offset) : nullptr;
                std::optional<std::size_t> parameter_ordinal;
                if (!global && artifact.signature) {
                    for (std::size_t index = 0; index < artifact.signature->parameters.size(); ++index) {
                        const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
                        const auto rename = context.variable_renames.find(parameter_id);
                        const auto& parameter_name = artifact.signature->parameters[index].name;
                        const auto& effective_name =
                            rename == context.variable_renames.end() ? parameter_name : rename->second.second;
                        if (varnode.high_variable_name == parameter_name ||
                            varnode.high_variable_name == effective_name) {
                            parameter_ordinal = index;
                            break;
                        }
                    }
                }
                if (global) {
                    symbol_id = resolved_global_symbol_id(varnode.space, global_offset, data_symbol,
                                                          named_global_symbol);
                } else if (parameter_ordinal) {
                    symbol_id = function.key.entity.value() + ".parameter." + std::to_string(*parameter_ordinal);
                } else if (!varnode.stable_symbol_identity.empty()) {
                    symbol_id = local_symbol_id(function, varnode.stable_symbol_identity);
                } else {
                    const auto variable = std::ranges::find_if(function.variables, [&](const auto& candidate) {
                        return candidate.name == varnode.high_variable_name;
                    });
                    if (variable != function.variables.end())
                        symbol_id = variable->id.value();
                }
                // Retain a deterministic fallback for native values that have no persisted provider identity.
                if (!symbol_id)
                    symbol_id = function.key.entity.value() +
                                (varnode.space == "stack" || varnode.space == "unique" ? ".local." : ".parameter.") +
                                std::to_string(varnode.create_index);
                const core::VariableDescription* committed_variable = nullptr;
                if (!global && !parameter_ordinal && symbol_id) {
                    committed_variable = committed_local_for(*symbol_id, varnode);
                    if (committed_variable != nullptr) {
                        symbol_id = committed_variable->id.value();
                        if (committed_variable->name_state == core::FactState::present &&
                            !committed_variable->name.empty()) {
                            symbol_name = committed_variable->name;
                            remember_committed_name(varnode.high_variable_name, symbol_name);
                        }
                        if (committed_variable->type_state == core::FactState::present &&
                            !committed_variable->type.value().empty())
                            effective_local_type_overrides.insert_or_assign(*symbol_id,
                                                                            committed_variable->type.value());
                    }
                }
                if (global) {
                    const auto current_global_name =
                        data_symbol != nullptr ? std::string_view{data_symbol->name}
                        : named_global_symbol != nullptr ? std::string_view{named_global_symbol->name}
                                                         : std::string_view{varnode.high_variable_name};
                    if (const auto* rename = global_rename_for(context, *symbol_id, varnode.space,
                                                               global_offset, current_global_name))
                        symbol_name = rename->second;
                    else if (data_symbol != nullptr)
                        symbol_name = data_symbol->name;
                    else if (named_global_symbol != nullptr) {
                        symbol_name = named_global_symbol->name;
                        remember_committed_name(varnode.high_variable_name, symbol_name);
                    }
                } else {
                    if (const auto rename = context.variable_renames.find(*symbol_id);
                        rename != context.variable_renames.end())
                        symbol_name = rename->second.second;
                    // One source rename applies to every SSA varnode sharing the HighVariable's old identifier.
                    else
                        for (auto rename = function_variable_rename_range.first;
                             rename != function_variable_rename_range.second; ++rename)
                            if (rename->second.first == varnode.high_variable_name) {
                                symbol_name = rename->second.second;
                                break;
                            }
                }
                if (!global && !parameter_ordinal && symbol_id) {
                    current_local_names[*symbol_id] = symbol_name;
                    // Some native HighSymbols, notably stack arrays, have no selectable Clang varnode token. Keep
                    // their stable identity here so declaration-only names and type ranges can still be mapped.
                    context.local_symbol_names.insert_or_assign(*symbol_id, symbol_name);
                    if (const auto selected_type = local_type_override_for(*symbol_id, varnode))
                        effective_local_type_overrides.insert_or_assign(*symbol_id, *selected_type);
                }

                std::string type_id;
                if (include_high_pcode_graph) {
                    if (global) {
                        const auto* data_object = data_object_for(context, varnode.space, varnode.offset);
                        if (data_object != nullptr)
                            type_id = data_object->type.value();
                        else if (data_symbol != nullptr && data_symbol->data_type)
                            type_id = data_symbol->data_type->value();
                        if (const auto* type = global_type_override_for(context, *symbol_id, varnode.space,
                                                                        global_offset))
                            type_id = *type;
                        if (type_id.empty())
                            type_id = primitive_global_type_id(varnode.size);
                    } else {
                        if (!parameter_ordinal && symbol_id)
                            if (const auto type = local_type_override_for(*symbol_id, varnode))
                                type_id = *type;
                        if (type_id.empty()) {
                            if (committed_variable != nullptr) {
                                if (committed_variable->type_state == core::FactState::present)
                                    type_id = committed_variable->type.value();
                            } else {
                                const auto variable =
                                    std::ranges::find_if(function.variables, [&](const auto& candidate) {
                                        return !candidate.committed && (candidate.name == varnode.high_variable_name ||
                                                                        candidate.name == symbol_name);
                                    });
                                if (variable != function.variables.end())
                                    type_id = variable->type.value();
                                if (type_id.empty() && function.signature) {
                                    const auto parameter = std::ranges::find_if(
                                        function.signature->parameters, [&](const auto& candidate) {
                                            return candidate.name == varnode.high_variable_name ||
                                                   candidate.name == symbol_name;
                                        });
                                    if (parameter != function.signature->parameters.end())
                                        type_id = parameter->type.value();
                                }
                            }
                        }
                    }
                    if (!type_id.empty())
                        display_type = context.type_name(type_id);
                }
            }
            if (include_high_pcode_graph) {
                auto& projected_value = high_pcode_projection->values[varnode_index];
                JsonValue::Array uses;
                uses.reserve(projected_value.uses_count);
                for (std::size_t use_index = 0; use_index < projected_value.uses_count; ++use_index)
                    uses.emplace_back(core::source_materialization_high_pcode_operation_id(
                        high_pcode_projection->uses[projected_value.uses_offset + use_index]));
                auto value = object({
                                        {"id", core::source_materialization_high_pcode_value_id(varnode.create_index)},
                                        {"label", std::move(projected_value.label)},
                                        {"kind", std::move(projected_value.kind)},
                                        {"space", varnode.space},
                                        {"offset", address_string(varnode.offset)},
                                        {"size", static_cast<std::int64_t>(varnode.size)},
                                        {"uses", std::move(uses)},
                                    })
                                 .object();
                if (!varnode.high_variable_name.empty())
                    value.emplace("highVariable", varnode.high_variable_name);
                if (varnode.symbol_first_use_address)
                    value.emplace("firstUseAddress", address_string(*varnode.symbol_first_use_address));
                if (symbol_id) {
                    // Keep the native storage provenance tied to the exact source symbol token so DAP can
                    // map image RAM, register, and stack locations without treating C names as registers.
                    value.emplace("symbolId", *symbol_id);
                    value.emplace("symbolName", symbol_name);
                    if (display_type)
                        value.emplace("displayType", *display_type);
                }
                if (varnode.space == "register") {
                    // Resolve physical storage through the loaded language so the UI never mistakes an address-space
                    // offset for a user-facing register name.
                    const auto& name = register_name_for(varnode.space, varnode.offset, varnode.size);
                    if (!name.empty())
                        value.emplace("registerName", name);
                }
                if (varnode.defining_op)
                    value.emplace("definingOperationId", high_pcode_operation_id(*varnode.defining_op));
                artifact.high_pcode_values.emplace_back(JsonValue{std::move(value)});
            }
        }
        if (context.timings != nullptr)
            context.timings->varnode_reconciliation_elapsed_us = elapsed_us(stage_started_at);
        if (include_high_pcode_graph) {
            std::vector<core::SourceMaterializationHighPcodeValueProjection>{}.swap(high_pcode_projection->values);
            std::vector<std::uint64_t>{}.swap(high_pcode_projection->uses);
        }
        if (context.timings != nullptr)
            stage_started_at = Clock::now();
        std::unordered_set<std::string> source_local_type_ids;
        std::vector<core::SourceMaterializationExpressionRoot> source_local_expression_roots;
        for (const auto& variable : result->recovered_variables) {
            if (variable.name.empty() || variable.id.value().empty())
                continue;
            auto symbol_id = local_symbol_id(function, variable.id.value());
            const auto* committed_variable = committed_local_for_recovered(symbol_id, variable);
            if (committed_variable != nullptr)
                symbol_id = committed_variable->id.value();
            const auto rename = context.variable_renames.find(symbol_id);
            const auto stored_name = context.local_symbol_names.find(symbol_id);
            const std::string symbol_name =
                rename != context.variable_renames.end() ? rename->second.second
                : committed_variable != nullptr && committed_variable->name_state == core::FactState::present
                    ? committed_variable->name
                : stored_name != context.local_symbol_names.end() ? stored_name->second
                                                                  : variable.name;
            remember_committed_name(variable.name, symbol_name);
            current_local_names.insert_or_assign(symbol_id, symbol_name);
            context.local_symbol_names.insert_or_assign(symbol_id, symbol_name);
            if (include_high_pcode_graph) {
                auto local_binding = variable;
                local_binding.id = core::EntityId{symbol_id};
                local_binding.name = symbol_name;
                local_binding.name_state = core::FactState::present;
                if (committed_variable != nullptr) {
                    if (committed_variable->type_state == core::FactState::present) {
                        local_binding.type = committed_variable->type;
                        local_binding.type_state = committed_variable->type_state;
                    }
                    if (committed_variable->storage_state == core::FactState::present &&
                        !committed_variable->storage.pieces.empty()) {
                        local_binding.storage = committed_variable->storage;
                        local_binding.storage_state = committed_variable->storage_state;
                    }
                    if (committed_variable->first_use_address)
                        local_binding.first_use_address = committed_variable->first_use_address;
                    local_binding.committed = true;
                }
                artifact.local_symbol_bindings.insert_or_assign(symbol_id, std::move(local_binding));
            }
            auto type_id = variable.type.value();
            if (committed_variable != nullptr && committed_variable->type_state == core::FactState::present)
                type_id = committed_variable->type.value();
            if (const auto selected_type = effective_local_type_overrides.find(symbol_id);
                selected_type != effective_local_type_overrides.end())
                type_id = selected_type->second;
            else if (const auto direct_type_override = context.local_type_overrides.find(symbol_id);
                     direct_type_override != context.local_type_overrides.end())
                type_id = direct_type_override->second;
            if (!symbol_name.empty() && !type_id.empty() && source_local_expression_roots.size() < 8192U)
                source_local_expression_roots.push_back({symbol_name, type_id});
            if (!type_id.empty() && source_local_type_ids.emplace(type_id).second) {
                if (artifact.source_local_types.size() >= 8192U)
                    throw std::runtime_error("Function source local types exceed the 8,192-type artifact budget");
                artifact.source_local_types.push_back(object({{"typeId", type_id},
                                                              {"displayType", context.type_name(type_id)}}));
            }
            if (include_high_pcode_graph) {
                JsonValue::Array storage_pieces;
                for (const auto& location : variable.storage.pieces) {
                    const auto space = std::string(location.space.name());
                    auto storage = object({{"space", space},
                                           {"offset", address_string(location.offset)},
                                           {"size", static_cast<std::int64_t>(location.size)}});
                    if (space == "register") {
                        // Variable storage and SSA values use the same language register map and exact byte width.
                        const auto& register_name = register_name_for(space, location.offset, location.size);
                        if (!register_name.empty())
                            storage.object().emplace("registerName", register_name);
                    }
                    storage_pieces.push_back(std::move(storage));
                }
                auto local = object({{"id", symbol_id},
                                     {"name", symbol_name},
                                     {"typeId", type_id},
                                     {"displayType", context.type_name(type_id)},
                                     {"storage", std::move(storage_pieces)}});
                if (variable.first_use_address)
                    local.object().emplace("firstUseAddress", address_string(*variable.first_use_address));
                artifact.high_pcode_local_variables.push_back(std::move(local));
            }
            // Declaration-only arrays retain committed source types even when native storage resizing changes IDs.
            if (!type_id.empty() && committed_variable != nullptr &&
                committed_variable->type_state == core::FactState::present)
                effective_local_type_overrides.insert_or_assign(symbol_id, type_id);
            else if (const auto selected_type = context.local_type_overrides.find(symbol_id);
                     selected_type != context.local_type_overrides.end())
                effective_local_type_overrides.insert_or_assign(symbol_id, selected_type->second);
        }
        if (context.timings != nullptr)
            context.timings->recovered_variable_reconciliation_elapsed_us = elapsed_us(stage_started_at);
        if (include_high_pcode_graph) {
            // The block IDs are local to this exact decompilation and are shared by operation ownership,
            // edge endpoints, and phi predecessor mappings; preserving one table prevents accidental remapping.
        for (const auto& block : result->high_control_flow_blocks) {
            artifact.high_control_flow_blocks.push_back(object({
                {"id", static_cast<std::int64_t>(block.id)},
                {"addressSpace", block.address_space},
                {"entryAddress", block.entry_address ? JsonValue{address_string(*block.entry_address)} : JsonValue{}},
            }));
        }
        for (const auto& edge : result->high_control_flow_edges) {
            artifact.high_control_flow_edges.push_back(object({
                {"sourceBlock", static_cast<std::int64_t>(edge.source_block)},
                {"targetBlock", static_cast<std::int64_t>(edge.target_block)},
                {"outgoingOrdinal", static_cast<std::int64_t>(edge.outgoing_ordinal)},
                {"incomingOrdinal", static_cast<std::int64_t>(edge.incoming_ordinal)},
                {"backEdge", edge.back_edge},
                {"loopEdge", edge.loop_edge},
                {"irreducible", edge.irreducible},
                {"gotoEdge", edge.goto_edge},
                {"loopExit", edge.loop_exit},
                {"defaultSwitch", edge.default_switch},
                {"conditionState", std::string{core::high_control_flow_condition_state_name(edge.condition_state)}},
                {"branchConditionValue", edge.branch_condition_value
                                             ? JsonValue{static_cast<std::int64_t>(*edge.branch_condition_value)}
                                             : JsonValue{}},
                {"nativeTrueEdge", edge.native_true_edge ? JsonValue{*edge.native_true_edge} : JsonValue{}},
                {"conditionBooleanFlip",
                 edge.condition_boolean_flip ? JsonValue{*edge.condition_boolean_flip} : JsonValue{}},
                {"fallthroughWhenTrue",
                 edge.fallthrough_when_true ? JsonValue{*edge.fallthrough_when_true} : JsonValue{}},
            }));
        }
        for (std::size_t operation_index = 0; operation_index < result->pcode_provenance.size(); ++operation_index) {
            const auto& operation = result->pcode_provenance[operation_index];
            auto& projected_operation = high_pcode_projection->operations[operation_index];
            JsonValue::Array inputs;
            inputs.reserve(operation.input_varnodes.size());
            for (const auto input : operation.input_varnodes)
                inputs.emplace_back(core::source_materialization_high_pcode_value_id(input));
            JsonValue::Array clang_nodes;
            for (const auto node : operation.clang_node_ids)
                clang_nodes.emplace_back(static_cast<std::int64_t>(node));
            JsonValue::Array phi_inputs;
            phi_inputs.reserve(operation.phi_inputs.size());
            for (const auto& phi_input : operation.phi_inputs) {
                phi_inputs.push_back(object({
                    {"operandOrdinal", static_cast<std::int64_t>(phi_input.operand_ordinal)},
                    {"predecessorBlock", phi_input.predecessor_block
                                             ? JsonValue{static_cast<std::int64_t>(*phi_input.predecessor_block)}
                                             : JsonValue{}},
                    {"predecessorOutgoingOrdinal",
                     phi_input.predecessor_outgoing_ordinal
                         ? JsonValue{static_cast<std::int64_t>(*phi_input.predecessor_outgoing_ordinal)}
                         : JsonValue{}},
                    {"incomingOrdinal", phi_input.incoming_ordinal
                                            ? JsonValue{static_cast<std::int64_t>(*phi_input.incoming_ordinal)}
                                            : JsonValue{}},
                }));
            }
            artifact.high_pcode_operations.push_back(object({
                {"id", core::source_materialization_high_pcode_operation_id(operation.sequence)},
                {"opcode", operation.opcode},
                {"opcodeValue", static_cast<std::int64_t>(operation.opcode_value)},
                {"address", address_string(operation.address)},
                {"addressSpace", operation.address_space},
                {"category", std::move(projected_operation.category)},
                {"inputs", std::move(inputs)},
                {"output",
                 operation.output_varnode ? JsonValue{high_pcode_value_id(*operation.output_varnode)} : JsonValue{}},
                {"callTargetSpace", operation.call_target_space ? JsonValue{*operation.call_target_space}
                                                                  : JsonValue{}},
                {"callTargetAddress", operation.call_target_address
                                          ? JsonValue{std::to_string(*operation.call_target_address)}
                                          : JsonValue{}},
                {"display", std::move(projected_operation.display)},
                {"clangNodeIds", std::move(clang_nodes)},
                {"parentBlock",
                 operation.parent_block ? JsonValue{static_cast<std::int64_t>(*operation.parent_block)} : JsonValue{}},
                {"phiInputs", std::move(phi_inputs)},
            }));
        }
        std::vector<core::SourceMaterializationHighPcodeOperationProjection>{}.swap(high_pcode_projection->operations);
            for (const auto& instruction : result->instruction_provenance) {
            JsonValue::Array operations;
            for (const auto sequence : instruction.pcode_operations)
                operations.emplace_back(high_pcode_operation_id(sequence));
            artifact.high_pcode_instructions.push_back(object({
                {"address", address_string(instruction.address)},
                {"length", static_cast<std::int64_t>(instruction.length)},
                {"operations", std::move(operations)},
            }));
            }
        }
        if (context.timings != nullptr)
            stage_started_at = Clock::now();
        if (artifact.source.empty())
            throw RpcError{-32001, "Decompiler returned empty C source for " + function.key.entity.value()};
        for (auto rename = function_variable_rename_range.first;
             rename != function_variable_rename_range.second; ++rename)
            initial_source_edits.push_back({core::SourceMaterializationFunctionTextEditKind::identifier,
                                            rename->second.first, rename->second.second, {}});
        // Durable edits rebuild native C from the decoder, so reapply only uniquely mapped committed renames.
        for (const auto& [native_name, selected_name] : committed_name_corrections)
            initial_source_edits.push_back({core::SourceMaterializationFunctionTextEditKind::identifier,
                                            native_name, selected_name, {}});
        for (const auto& symbol : context.symbols) {
            if (!symbol.address)
                continue;
            const auto* rename = global_rename_for(context, symbol.id.value(), symbol.address->space.name(),
                                                   symbol.address->offset, symbol.name);
            if (rename != nullptr)
                initial_source_edits.push_back({core::SourceMaterializationFunctionTextEditKind::identifier,
                                                rename->first, rename->second, {}});
        }
        if (const auto rename = context.function_renames.find(function.key.entity.value());
            rename != context.function_renames.end())
            initial_source_edits.push_back({core::SourceMaterializationFunctionTextEditKind::identifier,
                                            rename->second.first, rename->second.second, {}});
        if (context.namespace_path_mappings && !context.namespace_path_mappings->current_by_original.empty())
            initial_source_edits.push_back(
                {core::SourceMaterializationFunctionTextEditKind::namespace_qualified_names, {}, {}, {}});

        // Native C rendering still owns local declaration types, so send resolved declarator edits to the service
        // while retaining each native initializer and its stable local identity.
        for (const auto& [symbol_id, type_id] : effective_local_type_overrides) {
            const auto current_local_name = current_local_names.find(symbol_id);
            const auto stored_local_name = context.local_symbol_names.find(symbol_id);
            const std::string* local_name = current_local_name != current_local_names.end()
                                                ? &current_local_name->second
                                                : stored_local_name != context.local_symbol_names.end()
                                                      ? &stored_local_name->second
                                                      : nullptr;
            if (!symbol_id.starts_with(local_scope_prefix) || local_name == nullptr)
                continue;
            const auto declaration = context.materialization_service->render_source_type_declaration(
                type_id, *local_name, [&context](std::string_view requested_id) {
                    return type_descriptor(context, requested_id);
                });
            const auto function_rename = context.function_renames.find(function.key.entity.value());
            const auto& effective_function_name = function_rename == context.function_renames.end()
                                                      ? function.name
                                                      : function_rename->second.second;
            initial_source_edits.push_back({core::SourceMaterializationFunctionTextEditKind::local_declaration,
                                            *local_name, declaration, effective_function_name});
        }

        const auto typed_function_pointer_parameters =
            typed_function_pointer_parameter_names(artifact.signature, context);
        bool has_scoped_msvc_global{};
        const auto apply_source_edits = [&](std::vector<core::SourceMaterializationFunctionTextEdit> edits) {
            if (edits.empty() && imported_function_calls.empty() && typed_function_pointer_parameters.empty() &&
                artifact.source.find("(*") == std::string::npos)
                return;
            core::SourceMaterializationFunctionTextRewriteRequest request;
            request.source = std::move(artifact.source);
            request.typed_function_pointer_parameters = typed_function_pointer_parameters;
            request.edits = std::move(edits);
            request.imported_function_calls = imported_function_calls;
            request.namespace_path_mappings = context.namespace_path_mappings;
            request.render_source_namespace = context.source_namespace_name;
            request.maximum_source_bytes = 64U * 1024U * 1024U;
            request.maximum_output_bytes = 72U * 1024U * 1024U;
            request.maximum_edits = 32768U;
            request.maximum_edit_text_bytes = 8U * 1024U * 1024U;
            request.maximum_rewrite_work_bytes = 512U * 1024U * 1024U;
            auto rewritten = context.materialization_service->rewrite_function_source(std::move(request));
            if (!rewritten)
                throw RpcError{-32001, "Could not rewrite generated function source: " + rewritten.error().message};
            artifact.source = std::move(rewritten->source);
            has_scoped_msvc_global |= rewritten->has_scoped_msvc_global_names;
        };
        apply_source_edits(std::move(initial_source_edits));

        // Name correction also applies without a recovered prototype, so the callback must see every native source.
        if (context.render_function_declaration) {
            const auto declaration = context.render_function_declaration(
                function, artifact.source, artifact.signature, result->has_hidden_return_parameter);
            if (!declaration.empty())
                apply_source_edits({{core::SourceMaterializationFunctionTextEditKind::function_declaration,
                                     {}, declaration, {}}});
        }
        if (context.timings != nullptr)
            context.timings->initial_source_rewrite_elapsed_us = elapsed_us(stage_started_at);
        if (context.timings != nullptr)
            stage_started_at = Clock::now();
        struct VarnodeCreateIndexEntry final {
            /// Stable native varnode identifier referenced from markup.
            std::uint32_t create_index{};
            /// Position in the immutable decompilation provenance vector.
            std::size_t vector_index{};
        };
        std::vector<std::uint32_t> markup_varnode_refs;
        markup_varnode_refs.reserve(result->markup_nodes.size());
        for (const auto& node : result->markup_nodes)
            if (node.varnode_ref)
                markup_varnode_refs.push_back(*node.varnode_ref);
        std::ranges::sort(markup_varnode_refs);
        markup_varnode_refs.erase(std::unique(markup_varnode_refs.begin(), markup_varnode_refs.end()),
                                  markup_varnode_refs.end());
        std::vector<VarnodeCreateIndexEntry> varnode_indices_by_create_index;
        if (!markup_varnode_refs.empty()) {
            varnode_indices_by_create_index.reserve(
                std::min(markup_varnode_refs.size(), result->varnode_provenance.size()));
            for (std::size_t index{}; index < result->varnode_provenance.size(); ++index)
                if (std::ranges::binary_search(markup_varnode_refs,
                                               result->varnode_provenance[index].create_index))
                    varnode_indices_by_create_index.push_back(
                        {result->varnode_provenance[index].create_index, index});
            std::ranges::sort(varnode_indices_by_create_index, [](const auto& left, const auto& right) {
                return std::tie(left.create_index, left.vector_index) <
                       std::tie(right.create_index, right.vector_index);
            });
            varnode_indices_by_create_index.erase(
                std::unique(varnode_indices_by_create_index.begin(), varnode_indices_by_create_index.end(),
                            [](const auto& left, const auto& right) {
                                return left.create_index == right.create_index;
                            }),
                varnode_indices_by_create_index.end());
        }
        /// Finds one referenced varnode in a sorted per-function index instead of rescanning all provenance per markup.
        /// @param create_index Stable native varnode creation index carried by one markup token.
        /// @return Earliest matching provenance row, preserving the previous first-match behavior.
        const auto find_markup_varnode = [&](std::uint32_t create_index)
            -> const core::DecompilationVarnodeProvenance* {
            const auto found = std::ranges::lower_bound(varnode_indices_by_create_index, create_index, {},
                                                        &VarnodeCreateIndexEntry::create_index);
            if (found == varnode_indices_by_create_index.end() || found->create_index != create_index)
                return nullptr;
            return std::addressof(result->varnode_provenance[found->vector_index]);
        };
        std::map<std::string, GeneratedGlobalSymbol> globals;
        std::map<std::uint64_t, std::string> global_names_by_markup;
        std::map<std::string, std::string, std::less<>> global_names_by_native_name;
        std::set<std::string, std::less<>> ambiguous_global_native_names;
        std::map<std::string, std::string, std::less<>> global_qualified_names_by_native_name;
        std::set<std::string, std::less<>> ambiguous_global_qualified_native_names;
        std::set<std::string, std::less<>> non_global_native_names;
        std::map<std::string, std::uint64_t, std::less<>> unmodeled_global_addresses_by_name;
        std::map<std::string, std::pair<std::uint64_t, std::uint32_t>, std::less<>> unmodeled_whole_storage;
        std::set<std::string, std::less<>> ambiguous_unmodeled_global_names;
        const function_artifact_builder_detail::GlobalVarnodeOrigins global_origins{result->varnode_provenance};
        const auto is_native_address_label = [](std::string_view name) {
            constexpr std::string_view data_prefix{"DAT_"};
            constexpr std::string_view pointer_prefix{"PTR_DAT_"};
            const auto prefix_size = name.starts_with(pointer_prefix) ? pointer_prefix.size()
                                     : name.starts_with(data_prefix)   ? data_prefix.size()
                                                                       : 0U;
            if (prefix_size == 0U)
                return false;
            auto address_and_suffix = name.substr(prefix_size);
            const auto collision_suffix = address_and_suffix.find('_');
            const auto address = address_and_suffix.substr(0U, collision_suffix);
            if (address.empty() || address.size() > 16U ||
                !std::ranges::all_of(address, [](unsigned char character) {
                    return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f') ||
                           (character >= 'A' && character <= 'F');
                }))
                return false;
            if (collision_suffix == std::string_view::npos)
                return true;
            const auto suffix = address_and_suffix.substr(collision_suffix + 1U);
            return !suffix.empty() && std::ranges::all_of(suffix, [](unsigned char character) {
                       return character >= '0' && character <= '9';
                   });
        };
        const auto global_address_space_for_varnode = [](const core::DecompilationVarnodeProvenance& varnode)
            -> std::string_view {
            // Ghidra can retain absolute program addresses as const-space varnodes in High P-Code.
            return varnode.space == "ram" || varnode.space == "const" ? std::string_view{"ram"} : std::string_view{};
        };
        const auto resolve_global_varnode = [&](const core::DecompilationVarnodeProvenance& varnode,
                                                bool allow_synthetic,
                                                std::string* native_source_name = nullptr,
                                                std::string* native_qualified_source_name = nullptr)
            -> std::optional<std::string> {
            const auto global_space = global_address_space_for_varnode(varnode);
            if (global_space.empty() || (allow_synthetic && varnode.high_variable_name.empty()))
                return std::nullopt;
            const auto* data_symbol = typed_global_symbol_for(context, global_space, varnode.offset);
            const auto global_offset = data_symbol && data_symbol->address
                                           ? data_symbol->address->offset
                                           : varnode.offset;
            const auto* named_global_symbol = named_global_symbol_for(context, global_space, global_offset);
            if (data_symbol == nullptr && named_global_symbol == nullptr && !allow_synthetic)
                return std::nullopt;
            const auto id = resolved_global_symbol_id(global_space, global_offset, data_symbol,
                                                       named_global_symbol);
            const auto canonical_name =
                data_symbol != nullptr ? std::string_view{data_symbol->name}
                : named_global_symbol != nullptr ? std::string_view{named_global_symbol->name}
                                                 : std::string_view{varnode.high_variable_name};
            const auto* rename = global_rename_for(context, id, global_space, global_offset, canonical_name);
            const auto original_name = !varnode.high_variable_name.empty()
                                           ? varnode.high_variable_name
                                       : rename != nullptr ? rename->first
                                       : data_symbol != nullptr ? data_symbol->name
                                       : named_global_symbol != nullptr ? named_global_symbol->name
                                                                       : std::string{};
            if (native_source_name != nullptr)
                *native_source_name = original_name;
            const auto name = rename != nullptr
                                  ? rename->second
                                  : data_symbol != nullptr ? data_symbol->name
                                  : named_global_symbol != nullptr ? named_global_symbol->name
                                                                   : varnode.high_variable_name;
            const auto namespace_name = data_symbol != nullptr ? data_symbol->namespace_name
                                        : named_global_symbol != nullptr ? named_global_symbol->namespace_name
                                                                         : std::string{};
            if (native_qualified_source_name != nullptr) {
                const auto separator = name.rfind("::");
                if (separator != std::string::npos) {
                    // Renames and imported symbol names may already carry their fully qualified C++ spelling.
                    // Preserve it as-is; prepending the metadata namespace would duplicate that scope.
                    *native_qualified_source_name = name;
                } else {
                auto effective_namespace = namespace_name;
                *native_qualified_source_name = effective_namespace.empty()
                                                    ? name
                                                    : effective_namespace + "::" + name;
                }
            }
            const auto source_namespace = context.source_namespace_name
                                              ? context.source_namespace_name(namespace_name)
                                              : namespace_name;
            const auto qualified_name = context.materialization_service->source_global_qualified_name(
                name, source_namespace, id);
            std::string type_id;
            // Use the named symbol's canonical type on an exact address match even if its imported extent is
            // unknown. A zero-sized wrapper cannot prove containment, but still describes its own declaration.
            const auto* data_object = data_object_for(context, global_space, varnode.offset);
            if (data_object != nullptr && data_object->type)
                type_id = data_object->type.value();
            else if (data_symbol != nullptr && data_symbol->data_type)
                type_id = data_symbol->data_type->value();
            else if (named_global_symbol != nullptr && named_global_symbol->data_type)
                type_id = named_global_symbol->data_type->value();
            if (const auto* override = global_type_override_for(context, id, global_space, global_offset))
                type_id = *override;
            const auto* declared_type = type_descriptor(context, type_id);
            // A const-space address has pointer width, not object width. Only an exact RAM storage
            // varnode can establish an untyped object's accessed extent.
            const auto global_size = declared_type != nullptr && declared_type->size != 0U
                                         ? declared_type->size
                                         : varnode.space == "ram" && varnode.offset == global_offset ? varnode.size : 0U;
            auto [existing, inserted] = globals.try_emplace(
                id, GeneratedGlobalSymbol{id, name, type_id, std::string{global_space},
                                         global_offset, global_size, namespace_name});
            if (!inserted && existing->second.type_id.empty() && !type_id.empty()) {
                existing->second.type_id = type_id;
                if (global_size != 0U)
                    existing->second.size = global_size;
            } else if (!inserted && existing->second.type_id.empty() && type_id.empty()) {
                // Multiple exact-base native accesses may cover different subranges of the same object.
                existing->second.size = std::max(existing->second.size, global_size);
            }
            return qualified_name;
        };
        for (const auto& variable : function.variables)
            if (!variable.name.empty())
                non_global_native_names.emplace(variable.name);
        if (artifact.signature) {
            for (std::size_t index{}; index < artifact.signature->parameters.size(); ++index) {
                const auto& parameter = artifact.signature->parameters[index];
                if (!parameter.name.empty())
                    non_global_native_names.emplace(parameter.name);
                const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
                if (const auto rename = context.variable_renames.find(parameter_id);
                    rename != context.variable_renames.end() && !rename->second.second.empty())
                    non_global_native_names.emplace(rename->second.second);
            }
        }
        // Native source can name a global without giving its token a Clang markup node. Resolve the bounded set of
        // this function's global varnodes as well, so those references still acquire their namespace and header.
        for (const auto& varnode : result->varnode_provenance) {
            if (global_address_space_for_varnode(varnode).empty()) {
                if (!varnode.high_variable_name.empty() && !global_origins.ram_origin(varnode))
                    non_global_native_names.emplace(varnode.high_variable_name);
                continue;
            }
            std::string native_source_name;
            std::string native_qualified_source_name;
            const auto qualified_name = resolve_global_varnode(varnode, false, &native_source_name,
                                                               &native_qualified_source_name);
            if (!qualified_name) {
                // Address-backed auto labels can be present in High-Pcode even when migration did not materialize
                // a project symbol or data object for them. Keep their native identifier available to the C++ TU;
                // do not invent a project-wide/global-header owner for data whose type and extent are unknown.
                if (native_source_name.empty() && !varnode.high_variable_name.empty() &&
                    is_native_address_label(varnode.high_variable_name) &&
                    context.materialization_service->source_identifier(varnode.high_variable_name) ==
                        varnode.high_variable_name &&
                    typed_global_symbol_for(context, global_address_space_for_varnode(varnode), varnode.offset) ==
                        nullptr &&
                    named_global_symbol_for(context, global_address_space_for_varnode(varnode), varnode.offset) ==
                        nullptr &&
                    data_object_for(context, global_address_space_for_varnode(varnode), varnode.offset) == nullptr) {
                    // A single whole RAM mapping identifies the underlying object even when each SSA varnode
                    // reads a different subrange. Do not infer storage from a printed name or wider use alone.
                    const auto identity = std::string_view{varnode.stable_symbol_identity};
                    const auto separator = identity.find('.');
                    if (varnode.space == "ram" && separator != std::string_view::npos) {
                        std::uint32_t identity_length{};
                        const auto length = std::from_chars(identity.data(), identity.data() + separator,
                                                            identity_length);
                        auto mapping = identity.substr(separator + 1U);
                        constexpr std::string_view prefix{"mapped.ram."};
                        constexpr std::string_view suffix{".unknown."};
                        if (length.ec == std::errc{} && length.ptr == identity.data() + separator &&
                            mapping.size() == static_cast<std::size_t>(identity_length) + 1U &&
                            mapping.starts_with(prefix) && mapping.ends_with(suffix)) {
                            mapping.remove_prefix(prefix.size());
                            mapping.remove_suffix(suffix.size());
                            const auto dot = mapping.find('.');
                            if (dot != std::string_view::npos) {
                                std::uint64_t base{};
                                std::uint32_t width{};
                                const auto base_parse = std::from_chars(mapping.data(), mapping.data() + dot, base);
                                const auto width_parse = std::from_chars(mapping.data() + dot + 1U,
                                                                            mapping.data() + mapping.size(), width);
                                constexpr std::uint32_t maximum_bytes{64U};
                                if (base_parse.ec == std::errc{} && base_parse.ptr == mapping.data() + dot &&
                                    width_parse.ec == std::errc{} && width_parse.ptr == mapping.data() + mapping.size() &&
                                    width > varnode.size && varnode.size != 0U && width <= maximum_bytes &&
                                    varnode.offset >= base && varnode.offset - base <= width - varnode.size) {
                                    const auto storage = std::pair{base, width};
                                    const auto [existing, added] = unmodeled_whole_storage.try_emplace(
                                        varnode.high_variable_name, storage);
                                    if (!added && existing->second != storage)
                                        existing->second.second = 0U;
                                }
                            }
                        }
                    }
                    const auto [entry, inserted] = unmodeled_global_addresses_by_name.try_emplace(
                        varnode.high_variable_name, varnode.offset);
                    if (!inserted && entry->second != varnode.offset) {
                        unmodeled_global_addresses_by_name.erase(entry);
                        ambiguous_unmodeled_global_names.emplace(varnode.high_variable_name);
                    }
                }
                continue;
            }
            if (native_source_name.empty())
                continue;
            if (ambiguous_global_native_names.contains(native_source_name))
                continue;
            const auto [existing_name, inserted] =
                global_names_by_native_name.try_emplace(native_source_name, *qualified_name);
            if (!inserted && existing_name->second != *qualified_name) {
                global_names_by_native_name.erase(existing_name);
                ambiguous_global_native_names.emplace(native_source_name);
            }
            if (!native_qualified_source_name.empty() && native_qualified_source_name != *qualified_name &&
                !ambiguous_global_qualified_native_names.contains(native_qualified_source_name)) {
                const auto [existing_qualified, inserted_qualified] = global_qualified_names_by_native_name.try_emplace(
                    native_qualified_source_name, *qualified_name);
                if (!inserted_qualified && existing_qualified->second != *qualified_name) {
                    global_qualified_names_by_native_name.erase(existing_qualified);
                    ambiguous_global_qualified_native_names.emplace(native_qualified_source_name);
                }
            }
        }
        for (const auto& name : non_global_native_names)
            global_names_by_native_name.erase(name);
        constexpr std::size_t maximum_native_global_source_bytes{64U * 1024U * 1024U};
        constexpr std::size_t maximum_native_global_references{512U};
        const auto native_global_references = source_materialization::SourceTextRewriter::
            collect_native_address_global_references(artifact.source, maximum_native_global_source_bytes,
                                                      maximum_native_global_references);
        if (!native_global_references.empty()) {
            telemetry::Span native_global_span{"source.function.address_label_global_resolution",
                                               telemetry::current_operation_id(),
                                               telemetry::SpanKind::internal, "source"};
            native_global_span.attribute("recode.function.id", function.key.entity.value());
            native_global_span.attribute("recode.function.entry_address",
                                         core::format_address(function.key.entry));
            native_global_span.attribute("recode.source.global.native_label_candidate_count",
                                         static_cast<std::int64_t>(native_global_references.size()));
            std::size_t resolved_native_global_count{};
            std::size_t unresolved_native_global_count{};
            for (const auto& [native_name, address] : native_global_references) {
                if (non_global_native_names.contains(native_name) ||
                    ambiguous_global_native_names.contains(native_name))
                    continue;
                core::DecompilationVarnodeProvenance address_label;
                address_label.space = "ram";
                address_label.offset = address;
                address_label.size = context.target_pointer_size == 0U
                                         ? 1U
                                         : static_cast<std::uint32_t>(context.target_pointer_size);
                address_label.high_variable_name = native_name;
                const auto qualified_name = resolve_global_varnode(address_label, false);
                if (!qualified_name) {
                    ++unresolved_native_global_count;
                    continue;
                }
                const auto [existing, inserted] =
                    global_names_by_native_name.try_emplace(native_name, *qualified_name);
                if (!inserted && existing->second != *qualified_name) {
                    global_names_by_native_name.erase(existing);
                    ambiguous_global_native_names.emplace(native_name);
                    ++unresolved_native_global_count;
                    continue;
                }
                ++resolved_native_global_count;
            }
            native_global_span.attribute("recode.source.global.native_label_resolved_count",
                                         static_cast<std::int64_t>(resolved_native_global_count));
            native_global_span.attribute("recode.source.global.native_label_unresolved_count",
                                         static_cast<std::int64_t>(unresolved_native_global_count));
            native_global_span.result(resolved_native_global_count != 0U ? "address_globals_resolved"
                                                                          : "no_address_globals_resolved");
            native_global_span.end();
        }
        std::vector<core::SourceMaterializationFunctionByteStorage> verified_global_byte_storage;
        if (context.read_readonly_global_bytes) {
            std::size_t remaining_reads{64U};
            for (const auto& [name, storage] : unmodeled_whole_storage) {
                if (remaining_reads == 0U)
                    break;
                const auto [base, width] = storage;
                if (width == 0U || non_global_native_names.contains(name) || global_names_by_native_name.contains(name) ||
                    ambiguous_global_native_names.contains(name))
                    continue;
                // The label itself must identify the same base. Do not shadow existing project symbols or objects.
                auto label_address = std::string_view{name};
                label_address.remove_prefix(label_address.starts_with("PTR_DAT_") ? 8U : 4U);
                label_address = label_address.substr(0U, label_address.find('_'));
                std::uint64_t address{};
                const auto parsed = std::from_chars(label_address.data(), label_address.data() + label_address.size(),
                                                    address, 16);
                if (parsed.ec != std::errc{} || parsed.ptr != label_address.data() + label_address.size() ||
                    address != base || named_global_symbol_for(context, "ram", base) != nullptr ||
                    typed_global_symbol_for(context, "ram", base) != nullptr ||
                    data_object_for(context, "ram", base) != nullptr)
                    continue;
                --remaining_reads;
                auto bytes = context.read_readonly_global_bytes(base, width);
                if (!bytes || bytes->size() != width)
                    continue;
                verified_global_byte_storage.push_back({name, std::move(*bytes)});
                unmodeled_global_addresses_by_name.erase(name);
            }
        }
        if (!verified_global_byte_storage.empty())
            telemetry::log(telemetry::Severity::trace, "source", "Materialized exact native byte storage",
                           std::array{telemetry::Field{"recode.source.global.byte_storage_count",
                               static_cast<std::int64_t>(verified_global_byte_storage.size())}});
        std::vector<std::string> implicit_global_integer_names;
        implicit_global_integer_names.reserve(unmodeled_global_addresses_by_name.size());
        for (const auto& [name, unused_address] : unmodeled_global_addresses_by_name) {
            static_cast<void>(unused_address);
            if (ambiguous_unmodeled_global_names.contains(name) || non_global_native_names.contains(name) ||
                global_names_by_native_name.contains(name) || ambiguous_global_native_names.contains(name))
                continue;
            implicit_global_integer_names.push_back(name);
        }
        for (const auto& node : result->markup_nodes) {
            if (!node.varnode_ref)
                continue;
            const auto* varnode = find_markup_varnode(*node.varnode_ref);
            if (varnode == nullptr || varnode->high_variable_name.empty())
                continue;
            if (const auto* origin = global_origins.ram_origin(*varnode);
                origin != nullptr && global_address_space_for_varnode(*varnode).empty())
                varnode = origin;
            if (const auto qualified_name = resolve_global_varnode(*varnode, true))
                global_names_by_markup.insert_or_assign(node.id, *qualified_name);
        }
        for (auto& [unused, global] : globals) {
            static_cast<void>(unused);
            artifact.globals.push_back(std::move(global));
        }
        if (context.timings != nullptr)
            context.timings->global_markup_resolution_elapsed_us = elapsed_us(stage_started_at);

        if (context.timings != nullptr)
            stage_started_at = Clock::now();
        std::vector<core::SourceMaterializationFunctionTextEdit> final_source_edits;
        std::size_t markup_edits_delegated_to_native_fallback{};
        for (const auto& node : result->markup_nodes) {
            if (!node.varnode_ref)
                continue;
            const auto* varnode = find_markup_varnode(*node.varnode_ref);
            const auto rendered_name = global_names_by_markup.find(node.id);
            if (node.content.empty() || rendered_name == global_names_by_markup.end() ||
                rendered_name->second == node.content)
                continue;
            // The bounded native-token edit below rewrites every occurrence of its exact identifier. Delegate this
            // node to that edit when both paths resolve the same source spelling; otherwise two global-reference
            // edits with one target can cause the source rewriter to discard the whole batch as ambiguous.
            const auto native_edit = global_names_by_native_name.find(node.content);
            if (native_edit != global_names_by_native_name.end() && native_edit->second == rendered_name->second) {
                ++markup_edits_delegated_to_native_fallback;
                continue;
            }
            final_source_edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference,
                                          node.content, rendered_name->second, {}});
        }
        for (const auto& [native_name, qualified_name] : global_names_by_native_name) {
            if (qualified_name == native_name)
                continue;
            final_source_edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference,
                                          native_name, qualified_name, {}});
        }
        for (const auto& [native_name, qualified_name] : global_qualified_names_by_native_name)
            if (!ambiguous_global_qualified_native_names.contains(native_name))
                final_source_edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference,
                                              native_name, qualified_name, {}});

        // Only transformed names require a source rewrite; valid native identifiers keep the existing fast path.
        const auto sanitize_emitted_name = [&](std::string_view name) {
            if (context.materialization_service->source_identifier(name) != name)
                final_source_edits.push_back({core::SourceMaterializationFunctionTextEditKind::source_identifier,
                                              std::string{name}, {}, {}});
        };
        const auto sanitize_function_name = [&](std::string_view name) {
            if (context.materialization_service->source_function_identifier(name) != name)
                final_source_edits.push_back({core::SourceMaterializationFunctionTextEditKind::function_identifier,
                                              std::string{name}, {}, {}});
        };
        sanitize_function_name(function.name);
        if (const auto rename = context.function_renames.find(function.key.entity.value());
            rename != context.function_renames.end())
            sanitize_function_name(rename->second.second);
        for (const auto& variable : function.variables)
            sanitize_emitted_name(variable.name);
        if (artifact.signature)
            for (const auto& parameter : artifact.signature->parameters)
                sanitize_emitted_name(parameter.name);
        for (auto rename = function_variable_rename_range.first; rename != function_variable_rename_range.second; ++rename)
            sanitize_emitted_name(rename->second.second);
        for (const auto& [unused, renamed] : committed_name_corrections) {
            static_cast<void>(unused);
            sanitize_emitted_name(renamed);
        }
        final_source_edits.push_back({core::SourceMaterializationFunctionTextEditKind::scoped_msvc_global_names,
                                      {}, {}, {}});
        std::size_t resolved_native_global_reference_count{};
        for (const auto& [native_name, unused_address] : native_global_references) {
            static_cast<void>(unused_address);
            if (!non_global_native_names.contains(native_name) &&
                !ambiguous_global_native_names.contains(native_name) &&
                global_names_by_native_name.contains(native_name))
                ++resolved_native_global_reference_count;
        }
        const auto planned_global_reference_edit_count = static_cast<std::size_t>(std::ranges::count_if(
            final_source_edits, [](const auto& edit) {
                return edit.kind == core::SourceMaterializationFunctionTextEditKind::global_reference;
            }));
        apply_source_edits(std::move(final_source_edits));
        if (!native_global_references.empty()) {
            const auto remaining_native_global_references =
                source_materialization::SourceTextRewriter::collect_native_address_global_references(
                    artifact.source, maximum_native_global_source_bytes, maximum_native_global_references);
            telemetry::Span rewrite_span{"source.function.global_reference_rewrite",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
            rewrite_span.attribute("recode.function.id", function.key.entity.value());
            rewrite_span.attribute("recode.function.entry_address", core::format_address(function.key.entry));
            rewrite_span.attribute("recode.source.global.native_label_candidate_count",
                                   static_cast<std::int64_t>(native_global_references.size()));
            rewrite_span.attribute("recode.source.global.native_label_resolved_count",
                                   static_cast<std::int64_t>(resolved_native_global_reference_count));
            rewrite_span.attribute("recode.source.global.reference_edit_count",
                                   static_cast<std::int64_t>(planned_global_reference_edit_count));
            rewrite_span.attribute("recode.source.global.markup_replacement_count",
                                   static_cast<std::int64_t>(global_names_by_markup.size()));
            rewrite_span.attribute("recode.source.global.markup_delegated_to_native_fallback_count",
                                   static_cast<std::int64_t>(markup_edits_delegated_to_native_fallback));
            rewrite_span.attribute("recode.source.global.native_label_remaining_count",
                                   static_cast<std::int64_t>(remaining_native_global_references.size()));
            std::string remaining_names;
            for (const auto& [name, unused_address] : remaining_native_global_references) {
                static_cast<void>(unused_address);
                if (!remaining_names.empty())
                    remaining_names.push_back(',');
                remaining_names.append(name);
                if (remaining_names.size() >= 1024U)
                    break;
            }
            if (!remaining_names.empty())
                rewrite_span.attribute("recode.source.global.native_label_remaining_names", remaining_names);
            rewrite_span.result(remaining_native_global_references.empty() ? "all_address_labels_rewritten"
                                                                           : "address_labels_remain");
            rewrite_span.end();
            if (!remaining_native_global_references.empty())
                telemetry::log(telemetry::Severity::trace, "source",
                               "Native address labels remain after generated source rewriting",
                               std::array{telemetry::Field{"recode.function.id", function.key.entity.value()},
                                          telemetry::Field{"recode.source.global.native_label_remaining_count",
                                              static_cast<std::int64_t>(remaining_native_global_references.size())}});
        }
        auto nested_member_rewrite = context.materialization_service->rewrite_nested_parameter_member_paths(
            std::move(artifact.source), artifact.signature,
            [&context](std::string_view type_id) { return type_descriptor(context, type_id); },
            64U * 1024U * 1024U);
        if (!nested_member_rewrite)
            throw RpcError{-32001, "Could not qualify nested parameter members: " + nested_member_rewrite.error().message};
        artifact.source = std::move(*nested_member_rewrite);
        if (context.timings != nullptr)
            context.timings->final_source_edits_elapsed_us = elapsed_us(stage_started_at);
        if (context.timings != nullptr)
            stage_started_at = Clock::now();
        const auto callees = context.called_functions(function);
        if (context.timings != nullptr)
            context.timings->called_functions_lookup_elapsed_us = elapsed_us(stage_started_at);
        // Self-recursion is deliberately omitted from the persisted callee/dependency set to avoid a self-edge in
        // source ownership and invalidation graphs. It still needs a source identity so Edit Source can route the
        // recursive edge through the SDK reference just like every other call boundary.
        auto source_call_targets = callees;
        if (std::ranges::none_of(source_call_targets, [&](const auto& callee) {
                return callee.key.entity == function.key.entity;
            }))
            source_call_targets.push_back(function);
        const auto function_include_resolution_started_at = Clock::now();
        if (context.timings != nullptr)
            stage_started_at = Clock::now();
        // Namespace and symbol edits can expose an IAT token only after the first rewrite pass. Resolve once more
        // against the final body so the composer receives every verified binding and its matching DLL include.
        if (context.imported_function_calls) {
            auto final_import_bindings = context.imported_function_calls(function, artifact.source, callees);
            for (auto& binding : final_import_bindings) {
                const auto existing = std::ranges::find(
                    imported_function_calls, binding.imported_symbol_name,
                    &core::SourceMaterializationImportedFunctionCall::imported_symbol_name);
                if (existing == imported_function_calls.end())
                    imported_function_calls.push_back(std::move(binding));
            }
        }
        // Grouped translation units are rebuilt later from this durable artifact. Retain the exact verified import
        // prototypes now so that later C++ argument adaptation does not depend on process-local build context.
        artifact.imported_function_calls = imported_function_calls;
        core::SourceMaterializationFunctionSourceRequest source_request;
        source_request.source = std::move(artifact.source);
        source_request.opaque_pointer_facts = core::source_materialization_opaque_pointer_facts(*result);
        if (!source_request.opaque_pointer_facts.empty() &&
            (source_request.source.find("void_t*") != std::string::npos ||
             source_request.source.find("void_t *") != std::string::npos ||
             source_request.source.find("void *") != std::string::npos)) {
            telemetry::Span opaque_pointer_span{"source.function.opaque_pointer_type_recovery",
                                                telemetry::current_operation_id(),
                                                telemetry::SpanKind::internal, "source"};
            opaque_pointer_span.attribute("recode.function.id", function.key.entity.value());
            opaque_pointer_span.attribute("recode.source.opaque_pointer.fact_count",
                                          static_cast<std::int64_t>(source_request.opaque_pointer_facts.size()));
            opaque_pointer_span.attribute(
                "recode.source.opaque_pointer.stride_fact_count",
                static_cast<std::int64_t>(std::ranges::count_if(source_request.opaque_pointer_facts,
                    [](const auto& fact) { return fact.pointer_stride != 0U; })));
            opaque_pointer_span.attribute(
                "recode.source.opaque_pointer.direct_width_fact_count",
                static_cast<std::int64_t>(std::ranges::count_if(source_request.opaque_pointer_facts,
                    [](const auto& fact) { return fact.direct_access_width != 0U; })));
            opaque_pointer_span.result("native_pointer_access_facts_captured");
            opaque_pointer_span.end();
        }
        source_request.implicit_global_integer_names = std::move(implicit_global_integer_names);
        source_request.verified_global_byte_storage = std::move(verified_global_byte_storage);
        source_request.function_name = function.name;
        source_request.target_pointer_size = context.target_pointer_size;
        if (context.timings != nullptr)
            stage_started_at = Clock::now();
        if (context.source_qualified_function_name) {
            const auto source_function_name = context.source_qualified_function_name(function);
            const auto namespace_separator = source_function_name.rfind("::");
            source_request.function_namespace = namespace_separator == std::string::npos
                                                    ? std::string{}
                                                    : source_function_name.substr(0U, namespace_separator);
        } else {
            source_request.function_namespace = function.namespace_name;
        }
        if (context.timings != nullptr)
            context.timings->function_namespace_resolution_elapsed_us = elapsed_us(stage_started_at);
        const auto marker_position = source_request.source.find("// <recode-function id=\"");
        auto source_body_start = std::size_t{};
        if (marker_position != std::string::npos) {
            const auto marker_line_end = source_request.source.find('\n', marker_position);
            source_body_start = marker_line_end == std::string::npos ? source_request.source.size()
                                                                      : marker_line_end + 1U;
        }
        const auto first_declarator_parenthesis = source_request.source.find('(', source_body_start);
        const auto declaration_limit = first_declarator_parenthesis == std::string::npos
                                           ? source_request.source.size()
                                           : first_declarator_parenthesis;
        const auto source_namespace_wrapper =
            function_artifact_builder_detail::next_namespace_wrapper_line(source_request.source).has_value();
        auto member_function = artifact.signature && artifact.signature->this_call;
        if (source_namespace_wrapper) {
            const auto function_token = context.materialization_service->source_function_identifier(
                context.function_source_name(function));
            const bool qualified_member_definition =
                member_function && function_artifact_builder_detail::declaration_function_name_is_qualified(
                                      source_request.source, function_token);
            const bool already_qualified_to_resolved_namespace =
                qualified_member_definition && function_artifact_builder_detail::declaration_function_name_uses_namespace(
                                                  source_request.source, function_token,
                                                  source_request.function_namespace);
            const bool preserve_enclosing_member_scope =
                qualified_member_definition && !already_qualified_to_resolved_namespace;
            const bool stripped_wrappers = !preserve_enclosing_member_scope &&
                                           function_artifact_builder_detail::strip_leading_namespace_wrappers(
                                               source_request.source);
            if (stripped_wrappers && already_qualified_to_resolved_namespace) {
                // A fully qualified declaration is valid at global scope; keeping its namespace wrapper would
                // resolve the qualified name relative to that wrapper and duplicate the namespace path.
                source_request.function_namespace.clear();
            } else if (stripped_wrappers) {
                // Decompiled free functions can carry an archive-era namespace wrapper. Remove only those wrapper
                // lines, then let composition add the current collision-resolved namespace from function metadata.
                if (member_function && !qualified_member_definition)
                    member_function = false;
            } else if (!stripped_wrappers) {
                // Keep a wrapper with no matching closing line intact; it may be a valid enclosing class scope.
                source_request.function_namespace.clear();
            }
        }
        source_request.member_function = member_function;
        const auto declaration_function_name = context.materialization_service->source_function_declaration_name(
            function.name, function.namespace_name, source_request.member_function);
        source_request.signature = artifact.signature ? std::addressof(*artifact.signature) : nullptr;
        source_request.typed_function_pointer_parameters = typed_function_pointer_parameters;
        source_request.imported_function_calls = imported_function_calls;
        // Qualify resolved calls before composing the body. The typed argument and result pass matches
        // the emitted callable spelling, so performing qualification only after composition leaves
        // native short names without any matching ABI binding.
        const auto native_body_open =
            source_materialization::SourceTextRewriter::function_definition_body_open(source_request.source);
        if (native_body_open != std::string::npos) {
            for (const auto& callee : callees) {
                const auto qualified = context.source_qualified_function_name
                    ? context.source_qualified_function_name(callee)
                    : context.materialization_service->qualified_function_name(callee);
                if (qualified != callee.name)
                    context.materialization_service->qualify_namespaced_calls(
                        source_request.source, native_body_open + 1U, callee, qualified);
            }
        }
        // Reuse the proven pointer conversion rules for direct project callees, but only when this function's
        // bounded dependency set supplies one fixed declaration for the exact emitted spelling.
        std::map<std::string, const core::FunctionSnapshot*, std::less<>> direct_prototypes;
        for (const auto& callee : callees) {
            if (callee.external)
                continue;
            auto spelling = context.source_qualified_function_name
                                ? context.source_qualified_function_name(callee)
                                : context.materialization_service->qualified_function_name(callee);
            if (spelling.starts_with("::"))
                spelling.erase(0U, 2U);
            const auto add_spelling = [&](std::string name) {
                if (name.empty()) return;
                auto [entry, inserted] = direct_prototypes.try_emplace(std::move(name), std::addressof(callee));
                if (!inserted && entry->second != std::addressof(callee))
                    entry->second = nullptr;
            };
            add_spelling(std::move(spelling));
            // The native body can retain an exact address label instead of the resolved display name.
            if (context.function_source_name)
                add_spelling(context.function_source_name(callee));
        }
        const auto resolve_call_type = [&](std::string_view id) -> const core::DataTypeDescriptor* {
            for (std::size_t depth{}; depth < 16U && !id.empty(); ++depth) {
                const auto* type = type_descriptor(context, id);
                if (!type) {
                    // Recovered signatures can store a native spelling rather than a catalog identity.
                    if (const auto builtin = source_materialization::TypeRendering::builtin_type_identity_from_source(id))
                        type = type_descriptor(context, builtin->value());
                }
                if (!type || type->kind != core::DataTypeKind::typedef_type)
                    return type;
                id = type->element_type;
            }
            return nullptr;
        };
        const auto emitted_pointer_pointee = [](std::string_view declarator) {
            std::string compact;
            for (const unsigned char ch : declarator)
                if (!std::isspace(ch)) compact.push_back(static_cast<char>(ch));
            if (compact.starts_with("::")) compact.erase(0U, 2U);
            if (!compact.ends_with('*') || compact.find_first_of("&[]()") != std::string::npos)
                return std::string{};
            compact.pop_back();
            return compact;
        };
        if (artifact.signature && context.source_parameter_type) {
            const auto& return_id = artifact.signature->return_type.value();
            const auto* result_type = resolve_call_type(return_id);
            auto rendered = context.source_parameter_type(return_id);
            if (!emitted_pointer_pointee(rendered).empty() ||
                (result_type && result_type->kind == core::DataTypeKind::pointer))
                source_request.function_return_pointer_type = std::move(rendered);
        }
        std::size_t direct_pointer_binding_count{};
        for (const auto& [spelling, callee] : direct_prototypes) {
            if (!callee || !callee->signature || spelling.empty() ||
                spelling.find_first_of("<>~() ") != std::string::npos || !context.source_parameter_type)
                continue;
            if (source_request.imported_function_calls.size() >= 4096U)
                break;
            core::SourceMaterializationImportedFunctionCall binding;
            binding.call_name = spelling;
            binding.exact_direct_call = true;
            binding.return_type_id = callee->signature->return_type.value();
            const auto* return_type = resolve_call_type(binding.return_type_id);
            auto rendered_return = context.source_parameter_type(binding.return_type_id);
            binding.pointer_return = !emitted_pointer_pointee(rendered_return).empty() ||
                (return_type && return_type->kind == core::DataTypeKind::pointer);
            if (binding.pointer_return)
                binding.return_pointer_type = std::move(rendered_return);
            const auto is_receiver = [](const core::FunctionParameter& parameter) {
                return parameter.name == "this" || parameter.name == "this_" || parameter.name == "this_ptr";
            };
            const bool this_call = callee->signature->this_call ||
                callee->signature->calling_convention.name == "__thiscall" ||
                callee->signature->calling_convention.name == "thiscall";
            const auto append_unclassified_parameter = [&] {
                binding.pointer_width_scalar_parameters.push_back(false);
                binding.pointer_parameters.push_back(false);
                binding.typed_object_pointer_parameters.push_back(false);
                binding.void_pointer_parameters.push_back(false);
                binding.parameter_type_spellings.emplace_back();
                binding.pointer_pointee_type_spellings.emplace_back();
            };
            // The emitted declaration has an explicit receiver. Keep its slot aligned, but leave
            // receiver conversion to the dedicated object receiver pass.
            if (this_call && std::ranges::none_of(callee->signature->parameters, is_receiver))
                append_unclassified_parameter();
            for (const auto& parameter : callee->signature->parameters) {
                if (this_call && is_receiver(parameter)) {
                    append_unclassified_parameter();
                    continue;
                }
                const auto* type = resolve_call_type(parameter.type.value());
                const auto* pointee = type && type->kind == core::DataTypeKind::pointer
                                          ? resolve_call_type(type->element_type) : nullptr;
                auto rendered = context.source_parameter_type(parameter.type.value());
                // The C++ header can intentionally render an opaque native pointer as void*, and recovered
                // signature IDs can be literal declarators (e.g. undefined1**). Prefer the emitted declarator
                // over its native pointee descriptor; otherwise the cast may target a different type than MSVC sees.
                auto emitted_pointee = emitted_pointer_pointee(rendered);
                const bool pointer = !emitted_pointee.empty() ||
                    (type && type->kind == core::DataTypeKind::pointer);
                const bool address_scalar = !pointer && type && context.target_pointer_size != 0U &&
                    type->size == context.target_pointer_size &&
                    (type->kind == core::DataTypeKind::signed_integer ||
                     type->kind == core::DataTypeKind::unsigned_integer ||
                     type->kind == core::DataTypeKind::unknown);
                binding.pointer_width_scalar_parameters.push_back(address_scalar);
                const bool function_pointer = (pointee && pointee->kind == core::DataTypeKind::function_definition) ||
                    emitted_pointee == "code";
                const bool explicit_pointee = !emitted_pointee.empty();
                if (!explicit_pointee && pointee && !function_pointer)
                    emitted_pointee = context.source_parameter_type(type->element_type);
                const bool object_pointer = pointer && !function_pointer && !emitted_pointee.empty();
                const bool void_pointer = object_pointer &&
                    (emitted_pointee == "void" || emitted_pointee == "void_t" ||
                     emitted_pointee == "::void" || emitted_pointee == "::void_t" ||
                     (!explicit_pointee && pointee && pointee->kind == core::DataTypeKind::void_type));
                binding.pointer_parameters.push_back(pointer);
                binding.typed_object_pointer_parameters.push_back(object_pointer && !void_pointer);
                binding.void_pointer_parameters.push_back(void_pointer);
                binding.parameter_type_spellings.push_back(pointer || address_scalar ? std::move(rendered) : std::string{});
                binding.pointer_pointee_type_spellings.push_back(object_pointer ? std::move(emitted_pointee) : std::string{});
            }
            if (source_materialization::TypeRendering::host_crt_declaration(callee->name, callee->namespace_name) ==
                source_materialization::TypeRendering::HostCrtDeclaration::msize_base) {
                // The SDK's size_t(void*) declaration is authoritative for this boundary, even when
                // the recovered native signature uses a pointer-width integer for the first slot.
                binding.parameter_type_spellings = {"void*"};
                binding.pointer_parameters = {true};
                binding.typed_object_pointer_parameters = {false};
                binding.void_pointer_parameters = {true};
                binding.pointer_pointee_type_spellings = {"void"};
                binding.pointer_width_scalar_parameters = {false};
            }
            // Retain non-void result identities even if the bounded type lookup cannot classify the
            // return as a pointer. A raw-pointer assignment can resolve that boundary against the
            // actual generated C++ declaration rather than an incomplete native prototype.
            const bool nonvoid_result = !binding.return_type_id.empty() &&
                binding.return_type_id != "type.void" && binding.return_type_id != "void" &&
                binding.return_type_id != "void_t" &&
                (!return_type || return_type->kind != core::DataTypeKind::void_type);
            if (binding.pointer_return || nonvoid_result ||
                std::ranges::any_of(binding.pointer_parameters, std::identity{}) ||
                std::ranges::any_of(binding.pointer_width_scalar_parameters, std::identity{})) {
                source_request.imported_function_calls.push_back(std::move(binding));
                ++direct_pointer_binding_count;
            }
        }
        if (direct_pointer_binding_count != 0U)
            telemetry::log(telemetry::Severity::trace, "source", "Resolved direct source pointer boundaries",
                           std::array{telemetry::Field{"recode.source.direct_pointer_binding_count",
                                                      static_cast<std::int64_t>(direct_pointer_binding_count)}});
        // Queued one-function publication writes this composed artifact directly, without the grouped renderer.
        // Carry only address-resolved globals and effective parameter IDs into synchronous C++ type repair.
        if (artifact.signature) {
            for (const auto& parameter : artifact.signature->parameters)
                if (!parameter.name.empty() && parameter.type)
                    source_request.expression_roots.push_back({parameter.name, parameter.type.value()});
        }
        for (const auto& global : artifact.globals) {
            // Mirror the global header's exact-width fallback, including void or unsized unknown
            // descriptors. A nonempty native ID is not proof that the header emitted that type.
            // Do not classify unknown-bound arrays or interior addresses as scalar cells.
            auto type = global.type_id;
            const auto* descriptor = type.empty() ? nullptr : type_descriptor(context, type);
            if (type.empty() || !descriptor || descriptor->kind == core::DataTypeKind::void_type ||
                (descriptor->kind == core::DataTypeKind::unknown && descriptor->size == 0U))
                type = primitive_global_type_id(global.size);
            const auto source_namespace = context.source_namespace_name
                                              ? context.source_namespace_name(global.namespace_name)
                                              : global.namespace_name;
            const auto name = context.materialization_service->source_global_qualified_name(
                global.name, source_namespace, global.id);
            // Identity and type are independent facts. The global header can recover a type or
            // extent from other functions or selected data objects after this artifact is built.
            source_request.expression_roots.push_back({name, std::move(type), true});
        }
        // Parameters and globals win for identities supplied by durable declarations. Recovered locals provide
        // evidence for otherwise untyped receivers and for typedef names appearing in explicit native casts.
        source_request.expression_roots.append_range(std::move(source_local_expression_roots));
        std::map<std::string, std::string, std::less<>> expression_type_spellings;
        const auto& expression_source = source_request.source;
        if (context.expression_type_ids_by_spelling && expression_source.contains("::") &&
            ((!source_request.implicit_global_integer_names.empty() &&
              expression_source.find_first_of("=!<>") != std::string::npos) ||
             expression_source.contains("subpiece<") || direct_pointer_binding_count != 0U ||
             expression_source.find('(') != std::string::npos))
            expression_type_spellings = context.expression_type_ids_by_spelling(expression_source);
        if (!source_request.expression_roots.empty() || !expression_type_spellings.empty() ||
            std::ranges::any_of(source_request.imported_function_calls, [](const auto& binding) {
                return !binding.return_type_id.empty();
            })) {
            source_request.find_expression_type = [&context, &expression_type_spellings](std::string_view id) {
                if (const auto* type = type_descriptor(context, id))
                    return type;
                if (const auto builtin = source_materialization::TypeRendering::builtin_type_identity_from_source(id))
                    if (const auto* type = type_descriptor(context, builtin->value()))
                        return type;
                const auto found = expression_type_spellings.find(id);
                return found == expression_type_spellings.end() ? nullptr : type_descriptor(context, found->second);
            };
        }
        for (const auto& binding : imported_function_calls)
            source_request.imported_library_header_paths.push_back(binding.library_header_path);
        std::ranges::sort(source_request.imported_library_header_paths);
        source_request.imported_library_header_paths.erase(
            std::unique(source_request.imported_library_header_paths.begin(),
                        source_request.imported_library_header_paths.end()),
            source_request.imported_library_header_paths.end());
        if (context.timings != nullptr)
            stage_started_at = Clock::now();
        if (context.function_source_relative_paths) {
            const std::span<const core::FunctionSnapshot> current_function{std::addressof(function), 1U};
            const auto paths = context.function_source_relative_paths(current_function);
            if (paths.size() == 1U)
                source_request.own_header_path = paths.front().generic_string();
        } else if (context.function_source_relative_path) {
            source_request.own_header_path = context.function_source_relative_path(function, ".h").generic_string();
        }
        if (context.timings != nullptr)
            context.timings->current_function_header_path_elapsed_us = elapsed_us(stage_started_at);
        if (context.timings != nullptr)
            stage_started_at = Clock::now();
        if (context.function_type_header_paths)
            source_request.function_type_header_paths =
                context.function_type_header_paths(function, source_request.source, artifact.signature);
        if (context.type_source_path) {
            std::set<std::string, std::less<>> included_type_headers(
                source_request.function_type_header_paths.begin(), source_request.function_type_header_paths.end());
            for (const auto& type_id : source_local_type_ids) {
                const auto path = context.type_source_path(type_id);
                if (path && included_type_headers.emplace(*path).second)
                    source_request.function_type_header_paths.push_back(*path);
            }
        }
        if (context.timings != nullptr)
            context.timings->function_type_header_paths_elapsed_us = elapsed_us(stage_started_at);
        artifact.callee_dependencies.reserve(callees.size());
        std::vector<std::filesystem::path> resolved_callee_headers;
        if (context.timings != nullptr)
            stage_started_at = Clock::now();
        if (context.function_source_relative_paths && !callees.empty())
            resolved_callee_headers = context.function_source_relative_paths(callees);
        if (context.timings != nullptr)
            context.timings->callee_header_owner_lookup_elapsed_us = elapsed_us(stage_started_at);
        const bool has_complete_callee_header_batch = resolved_callee_headers.size() == callees.size();
        if (context.timings != nullptr)
            stage_started_at = Clock::now();
        for (std::size_t callee_index{}; callee_index < callees.size(); ++callee_index) {
            const auto& callee = callees[callee_index];
            const auto callee_header = has_complete_callee_header_batch
                                           ? resolved_callee_headers[callee_index]
                                           : context.function_source_relative_path(callee, ".h");
            const auto include_path = callee_header.generic_string();
            artifact.callee_dependencies.push_back({callee.key.entity.value(), callee.name, callee.namespace_name,
                                                    context.function_source_name(callee), include_path});
            if (!include_path.empty())
                source_request.callee_header_paths.emplace_back(include_path);
        }
        if (context.timings != nullptr)
            context.timings->callee_dependency_assembly_elapsed_us = elapsed_us(stage_started_at);
        if (context.timings != nullptr)
            stage_started_at = Clock::now();
        std::ranges::sort(artifact.callee_dependencies);
        artifact.callee_dependencies.erase(
            std::unique(artifact.callee_dependencies.begin(), artifact.callee_dependencies.end()),
            artifact.callee_dependencies.end());
        if (context.timings != nullptr)
            context.timings->callee_dependency_sort_elapsed_us = elapsed_us(stage_started_at);
        if (context.timings != nullptr)
            context.timings->function_include_resolution_elapsed_us =
                elapsed_us(function_include_resolution_started_at);
        if (context.timings != nullptr)
            stage_started_at = Clock::now();
        std::set<std::string> global_headers;
        for (const auto& global : artifact.globals) {
            const auto published_header = context.global_file_path ? context.global_file_path(global) : std::nullopt;
            if (published_header && !published_header->empty())
                global_headers.emplace(*published_header);
        }
        source_request.global_header_paths.assign(global_headers.begin(), global_headers.end());
        source_request.maximum_source_bytes = 64U * 1024U * 1024U;
        source_request.maximum_output_bytes = 72U * 1024U * 1024U;
        source_request.maximum_include_count = 32768U;
        source_request.maximum_include_text_bytes = 8U * 1024U * 1024U;
        if (context.timings != nullptr)
            context.timings->global_include_resolution_elapsed_us = elapsed_us(stage_started_at);
        if (context.timings != nullptr)
            stage_started_at = Clock::now();
        // Retain direct bindings as well as imports for later grouped-file materialization.
        artifact.imported_function_calls = source_request.imported_function_calls;
        auto composed_source = context.materialization_service->compose_function_source(std::move(source_request));
        if (!composed_source)
            throw RpcError{-32001, "Could not compose generated function source: " + composed_source.error().message};
        artifact.source = std::move(composed_source->source);
        if (context.timings != nullptr)
            context.timings->compose_function_source_elapsed_us = elapsed_us(stage_started_at);
        if (context.timings != nullptr)
            stage_started_at = Clock::now();
        auto source_body_offset = composed_source->source_body_offset;
        auto function_declaration_search_start = composed_source->function_declaration_search_start;
        // Preserve the canonical namespace on direct calls whose decompiler spelling omits it. Ghidra can emit
        // constructor calls such as `Asset::Asset` even when the projected callee belongs to `engine::Asset`.
        // Qualify only calls resolved to a canonical callee; unresolved and indirect calls keep native spelling.
        constexpr std::string_view function_marker{"// <recode-function id=\""};
        const auto function_marker_offset = artifact.source.find(function_marker, source_body_offset);
        auto function_source_start = source_body_offset;
        if (function_marker_offset != std::string::npos) {
            const auto marker_line_end = artifact.source.find('\n', function_marker_offset + function_marker.size());
            function_source_start =
                marker_line_end == std::string::npos ? artifact.source.size() : marker_line_end + 1U;
        }
        if (function.namespace_name.empty() && function.name == "_msize_base")
            static_cast<void>(context.materialization_service->rewrite_host_msize_base_exception_spec(artifact.source));
        const auto function_body_open = artifact.source.find('{', function_source_start);
        const auto function_body_search_start = function_body_open == std::string::npos
                                                    ? function_declaration_search_start
                                                    : function_body_open + 1U;
        if (function_body_open != std::string::npos) {
            const auto resolve_typedef = [&](std::string_view type_id) -> const core::DataTypeDescriptor* {
                std::set<std::string, std::less<>> visited;
                auto current_id = std::string{type_id};
                while (visited.emplace(current_id).second) {
                    const auto* descriptor = type_descriptor(context, current_id);
                    if (descriptor == nullptr || descriptor->kind != core::DataTypeKind::typedef_type)
                        return descriptor;
                    if (descriptor->element_type.empty())
                        return nullptr;
                    current_id = descriptor->element_type;
                }
                return nullptr;
            };
            const auto object_pointer_target = [&](std::string_view type_id) -> std::optional<std::string> {
                const auto* pointer = resolve_typedef(type_id);
                if (pointer == nullptr || pointer->kind != core::DataTypeKind::pointer ||
                    pointer->element_type.empty())
                    return std::nullopt;
                const auto* target = resolve_typedef(pointer->element_type);
                if (target == nullptr || target->kind != core::DataTypeKind::structure)
                    return std::nullopt;
                return target->id;
            };
            const auto is_receiver_name = [](std::string_view name) {
                return name == "this" || name == "this_" || name == "this_ptr";
            };
            const core::FunctionParameter* caller_receiver{};
            if (artifact.signature && artifact.signature->this_call && !artifact.signature->parameters.empty() &&
                is_receiver_name(artifact.signature->parameters.front().name))
                caller_receiver = std::addressof(artifact.signature->parameters.front());

            // Restrict cast candidates to the types used by this function instead of scanning every project type.
            // Ghidra unions are stored as structures; their field byte lengths can understate natural C++ storage,
            // so layout-overlap checks can miss valid zero-cast repairs. Aggregate value-initialization is valid for
            // every generated structure/union and makes the C-only integer cast legal C++.
            std::vector<std::string> pending_type_ids;
            if (artifact.signature) {
                pending_type_ids.push_back(artifact.signature->return_type.value());
                for (const auto& parameter : artifact.signature->parameters)
                    pending_type_ids.push_back(parameter.type.value());
            }
            if (function.signature) {
                pending_type_ids.push_back(function.signature->return_type.value());
                for (const auto& parameter : function.signature->parameters)
                    pending_type_ids.push_back(parameter.type.value());
            }
            for (const auto& variable : function.variables)
                if (!variable.type.empty())
                    pending_type_ids.push_back(variable.type.value());
            for (const auto& type_id : source_local_type_ids)
                pending_type_ids.push_back(type_id);
            for (const auto& global : artifact.globals)
                if (!global.type_id.empty())
                    pending_type_ids.push_back(global.type_id);

            std::set<std::string, std::less<>> local_names;
            for (const auto& variable : function.variables)
                if (!variable.name.empty())
                    local_names.emplace(variable.name);
            if (artifact.signature)
                for (const auto& parameter : artifact.signature->parameters)
                    if (!parameter.name.empty())
                        local_names.emplace(parameter.name);
            std::vector<std::string> aggregate_global_spellings;
            aggregate_global_spellings.reserve(std::min<std::size_t>(artifact.globals.size(), 128U));
            for (const auto& global : artifact.globals) {
                if (global.type_id.empty())
                    continue;
                const auto* global_type = resolve_typedef(global.type_id);
                if (global_type == nullptr || (global_type->kind != core::DataTypeKind::structure &&
                                               global_type->kind != core::DataTypeKind::union_type))
                    continue;
                const auto emitted_name = context.materialization_service->source_global_qualified_name(
                    global.name, global.namespace_name, global.id);
                if (!emitted_name.empty())
                    aggregate_global_spellings.push_back(emitted_name);
                const auto simple_name = context.materialization_service->source_identifier(global.name);
                if (global.namespace_name == function.namespace_name && !local_names.contains(simple_name))
                    aggregate_global_spellings.push_back(simple_name);
            }
            std::ranges::sort(aggregate_global_spellings);
            aggregate_global_spellings.erase(
                std::unique(aggregate_global_spellings.begin(), aggregate_global_spellings.end()),
                aggregate_global_spellings.end());

            std::set<std::string, std::less<>> visited_type_ids;
            std::vector<std::string> aggregate_type_spellings;
            aggregate_type_spellings.reserve(std::min<std::size_t>(pending_type_ids.size(), 256U));
            for (std::size_t index{}; index < pending_type_ids.size() && visited_type_ids.size() < 4096U; ++index) {
                const auto& type_id = pending_type_ids[index];
                if (type_id.empty() || !visited_type_ids.emplace(type_id).second)
                    continue;
                const auto* type = type_descriptor(context, type_id);
                if (type == nullptr)
                    continue;
                if (type->kind == core::DataTypeKind::structure ||
                    type->kind == core::DataTypeKind::union_type) {
                    const auto spelling = context.type_name ? context.type_name(type->id) : type->name;
                    if (!spelling.empty())
                        aggregate_type_spellings.push_back(spelling);
                    for (const auto& field : type->fields)
                        pending_type_ids.push_back(field.type_id);
                } else if (type->kind == core::DataTypeKind::pointer ||
                           type->kind == core::DataTypeKind::array ||
                           type->kind == core::DataTypeKind::typedef_type) {
                    pending_type_ids.push_back(type->element_type);
                } else if (type->kind == core::DataTypeKind::function_definition && type->function_signature) {
                    pending_type_ids.push_back(type->function_signature->return_type);
                    for (const auto& parameter : type->function_signature->parameters)
                        pending_type_ids.push_back(parameter.type_id);
                }
            }
            static_cast<void>(context.materialization_service->rewrite_zero_integer_casts_to_aggregate_types(
                artifact.source, aggregate_type_spellings));
            static_cast<void>(context.materialization_service->rewrite_zero_assignments_to_aggregate_globals(
                artifact.source, aggregate_global_spellings));

            static_cast<void>(context.materialization_service->rewrite_character_string_literal_pointer_assignments(
                artifact.source, function_body_open + 1U));

            // Collect exact integer-return observations once per caller, not once per callee.
            // High P-code CALL outputs retain the storage used by the native call specification.
            // Never infer a register class from the destination C++ type or from width alone.
            std::map<std::pair<std::string, std::uint64_t>, std::uint32_t> integer_call_return_widths;
            if (context.target_pointer_size == 8U && result->pcode_provenance.size() <= 500000U &&
                result->varnode_provenance.size() <= 250000U) {
                std::unordered_map<std::uint32_t, const core::DecompilationVarnodeProvenance*> varnodes;
                varnodes.reserve(result->varnode_provenance.size());
                for (const auto& varnode : result->varnode_provenance)
                    varnodes.try_emplace(varnode.create_index, std::addressof(varnode));
                for (const auto& operation : result->pcode_provenance) {
                    if ((operation.opcode != "CALL" && operation.opcode != "call") ||
                        !operation.output_varnode || !operation.call_target_space || !operation.call_target_address)
                        continue;
                    const auto output = varnodes.find(*operation.output_varnode);
                    if (output == varnodes.end())
                        continue;
                    const auto& value = *output->second;
                    auto reg = register_name_for(value.space, value.offset, value.size);
                    std::ranges::transform(reg, reg.begin(), [](unsigned char ch) {
                        return static_cast<char>(std::toupper(ch));
                    });
                    const bool integer_return = (reg == "RAX" && value.size == 8U) ||
                        (reg == "EAX" && value.size == 4U) || (reg == "AX" && value.size == 2U) ||
                        (reg == "AL" && value.size == 1U);
                    const auto width = integer_return ? value.size : 0U;
                    const auto [selected, inserted] = integer_call_return_widths.try_emplace(
                        std::pair{*operation.call_target_space, *operation.call_target_address}, width);
                    if (!inserted && selected->second != width)
                        selected->second = 0U; // Mixed or unknown register results cannot prove one call ABI.
                }
            }
            for (const auto& callee : callees) {
                const auto source_qualified_name = context.source_qualified_function_name
                                                       ? context.source_qualified_function_name(callee)
                                                       : context.materialization_service->qualified_function_name(callee);
                if (source_qualified_name != callee.name)
                    context.materialization_service->qualify_namespaced_calls(artifact.source, function_body_open + 1U,
                                                                              callee, source_qualified_name);
                if (callee.signature) {
                    std::vector<std::string> parameter_type_spellings;
                    parameter_type_spellings.reserve(callee.signature->parameters.size());
                    for (const auto& parameter : callee.signature->parameters) {
                        // Resolve each parameter through typedefs so the rewriter sees the real pointer target.
                        // It edits only literal arguments that C++ cannot convert to that target; ordinary pointer
                        // arguments and non-pointer parameters stay untouched.
                        const auto declared_spelling = context.type_name
                                                           ? context.type_name(parameter.type.value())
                                                           : std::string{};
                        if (declared_spelling.find("const") != std::string::npos) {
                            parameter_type_spellings.emplace_back();
                            continue;
                        }
                        const auto* pointer = resolve_typedef(parameter.type.value());
                        if (pointer == nullptr || pointer->kind != core::DataTypeKind::pointer ||
                            pointer->element_type.empty()) {
                            parameter_type_spellings.emplace_back();
                            continue;
                        }
                        const auto* pointee = resolve_typedef(pointer->element_type);
                        if (pointee == nullptr || pointee->kind == core::DataTypeKind::function_definition) {
                            parameter_type_spellings.emplace_back();
                            continue;
                        }
                        const auto pointee_spelling = context.type_name ? context.type_name(pointee->id)
                                                                         : pointee->name;
                        if (pointee_spelling.empty()) {
                            parameter_type_spellings.emplace_back();
                            continue;
                        }
                        parameter_type_spellings.push_back(pointee_spelling + "*");
                    }

                    std::vector<core::contracts::SourceMaterializationAggregatePointerArgument>
                        aggregate_pointer_arguments;
                    for (std::size_t parameter_index{};
                         parameter_index < callee.signature->parameters.size(); ++parameter_index) {
                        const auto* aggregate = resolve_typedef(
                            callee.signature->parameters[parameter_index].type.value());
                        if (aggregate == nullptr ||
                            (aggregate->kind != core::DataTypeKind::structure &&
                             aggregate->kind != core::DataTypeKind::union_type) ||
                            aggregate->fields.size() != 1U || aggregate->fields.front().offset != 0U ||
                            aggregate->fields.front().bit_size != 0U)
                            continue;
                        const auto* member_pointer = resolve_typedef(aggregate->fields.front().type_id);
                        if (member_pointer == nullptr || member_pointer->kind != core::DataTypeKind::pointer ||
                            member_pointer->element_type.empty() || aggregate->size == 0U ||
                            (member_pointer->size != 0U && member_pointer->size > aggregate->size))
                            continue;
                        const auto* pointee = resolve_typedef(member_pointer->element_type);
                        if (pointee == nullptr || pointee->kind == core::DataTypeKind::function_definition)
                            continue;
                        const auto aggregate_spelling = context.type_name
                                                            ? context.type_name(
                                                                  callee.signature->parameters[parameter_index]
                                                                      .type.value())
                                                            : std::string{};
                        const auto member_pointer_spelling =
                            context.type_name ? context.type_name(aggregate->fields.front().type_id) : std::string{};
                        if (!aggregate_spelling.empty() && !member_pointer_spelling.empty())
                            aggregate_pointer_arguments.push_back(
                                {parameter_index, aggregate_spelling, member_pointer_spelling});
                    }
                    static_cast<void>(context.materialization_service
                                          ->rewrite_direct_call_aggregate_pointer_arguments(
                                              artifact.source, function_body_open + 1U, callee,
                                              source_qualified_name, aggregate_pointer_arguments));
                    static_cast<void>(context.materialization_service->rewrite_character_string_literal_arguments(
                        artifact.source, function_body_open + 1U, callee,
                        context.function_source_name(callee), parameter_type_spellings));
                }
                if (caller_receiver != nullptr && callee.signature && callee.signature->this_call &&
                    !callee.signature->parameters.empty() &&
                    is_receiver_name(callee.signature->parameters.front().name)) {
                    const auto caller_target = object_pointer_target(caller_receiver->type.value());
                    const auto callee_target = object_pointer_target(callee.signature->parameters.front().type.value());
                    if (caller_target && callee_target && *caller_target != *callee_target) {
                        const auto target_pointer_type = context.type_name
                                                             ? context.type_name(
                                                                   callee.signature->parameters.front().type.value())
                                                             : std::string{};
                        if (!target_pointer_type.empty())
                            static_cast<void>(context.materialization_service
                                                  ->rewrite_direct_call_receiver_pointer_cast(
                                                      artifact.source, function_body_open + 1U, callee,
                                                      source_qualified_name, "this_", target_pointer_type));
                    }
                }
                const auto* callee_return_type = callee.signature
                                                     ? resolve_typedef(callee.signature->return_type.value())
                                                     : nullptr;
                const bool has_aggregate_return_storage =
                    callee_return_type != nullptr &&
                    (callee_return_type->kind == core::DataTypeKind::structure ||
                     callee_return_type->kind == core::DataTypeKind::union_type);
                auto return_type_spelling = callee.signature && context.source_parameter_type
                    ? context.source_parameter_type(callee.signature->return_type.value()) : std::string{};
                if (return_type_spelling.empty() && callee.signature && context.type_name)
                    return_type_spelling = context.type_name(callee.signature->return_type.value());
                // Recognize typedef aliases of void without changing the familiar emitted void_t spelling.
                if (callee_return_type && callee_return_type->kind == core::DataTypeKind::void_type &&
                    return_type_spelling != "void" && return_type_spelling != "void_t" &&
                    return_type_spelling != "::void_t")
                    return_type_spelling = "void";
                const auto calling_convention = callee.signature
                                                    ? std::string_view{callee.signature->calling_convention.name}
                                                    : std::string_view{};
                static_cast<void>(context.materialization_service->rewrite_mismatched_direct_call_arities(
                    artifact.source, function_body_open + 1U, callee, context.function_source_name(callee),
                    has_aggregate_return_storage, return_type_spelling, calling_convention,
                    [&] {
                        if (!callee.signature || callee.signature->no_return || callee.no_return ||
                            callee.signature->source == "user" || callee.signature->source == "pdb" ||
                            callee.signature->source == "imported")
                            return 0U;
                        const auto found = integer_call_return_widths.find(
                            {callee.key.entry.space.name(), callee.key.entry.offset});
                        return found == integer_call_return_widths.end() ? 0U : found->second;
                    }(),
                    context.target_pointer_size == 8U && !callee.external
                        ? std::function<bool(std::string_view)>{[&](std::string_view type) {
                            const auto first = type.find_first_not_of(" \t\r\n");
                            if (first == std::string_view::npos) return false;
                            type = type.substr(first, type.find_last_not_of(" \t\r\n") - first + 1U);
                            if (type.ends_with('*')) return true;
                            if (type.starts_with("::")) type.remove_prefix(2U);
                            auto id = type;
                            if (const auto found = expression_type_spellings.find(type);
                                found != expression_type_spellings.end())
                                id = found->second;
                            const auto* resolved = resolve_typedef(id);
                            return resolved && resolved->kind == core::DataTypeKind::pointer;
                        }} : std::function<bool(std::string_view)>{}));
            }
            // Call qualification above can reintroduce an archive owner namespace on lambda function addresses.
            // Normalize those after every callee-specific rewrite; lambda operator functions are not always indexed
            // as direct callees because the generated source passes their addresses through call-site casts.
            static_cast<void>(context.materialization_service->rewrite_lambda_operator_address_qualifiers(
                artifact.source, function_body_open + 1U));
        }

        // Source-text reads and queued file publication consume only finalized translation-unit text and ABI. Keep
        // debugger graphs and navigation projections out of this path; graph consumers build them on demand.
        if (mode == GeneratedFunctionArtifactBuildMode::source_text) {
            artifact.high_pcode_complete = false;
            if (context.timings != nullptr) {
                context.timings->post_composition_adjustments_elapsed_us = elapsed_us(stage_started_at);
                context.timings->source_composition_elapsed_us =
                    context.timings->final_source_edits_elapsed_us +
                    context.timings->called_functions_lookup_elapsed_us +
                    context.timings->function_include_resolution_elapsed_us +
                    context.timings->global_include_resolution_elapsed_us +
                    context.timings->compose_function_source_elapsed_us +
                    context.timings->post_composition_adjustments_elapsed_us;
            }
            return artifact;
        }

        std::vector<std::size_t> line_starts{0};
        for (std::size_t index = 0; index < artifact.source.size(); ++index)
            if (artifact.source[index] == '\n')
                line_starts.push_back(index + 1);
        /// Converts generated-text offsets into stable zero-based line and character coordinates.
        const auto position = [&line_starts](std::size_t offset) {
            const auto iterator = std::upper_bound(line_starts.begin(), line_starts.end(), offset);
            const auto line = static_cast<std::uint32_t>(std::distance(line_starts.begin(), iterator) - 1);
            return std::pair{line, static_cast<std::uint32_t>(offset - line_starts[line])};
        };
        /// Converts a generated-text half-open byte range into the corresponding source-map positions.
        const auto range_for = [&position](std::size_t start, std::size_t end) {
            const auto [start_line, start_character] = position(start);
            const auto [end_line, end_character] = position(end);
            return source_range(start_line, start_character, end_line, end_character);
        };
        std::map<std::uint64_t, std::pair<std::size_t, std::size_t>> node_ranges;
        {
            std::vector<core::SourceMaterializationFunctionMarkupText> markup_texts;
            markup_texts.reserve(result->markup_nodes.size());
            std::deque<std::string> owned_markup_texts;
            const auto source_local_name_for_stack_storage = [&](std::uint64_t offset,
                                                                 std::optional<std::uint32_t> size)
                -> std::optional<std::string> {
                std::optional<std::string> resolved_name;
                for (const auto& variable : function.variables) {
                    if (variable.storage_state != core::FactState::present || variable.name.empty())
                        continue;
                    for (const auto& piece : variable.storage.pieces) {
                        if (piece.space.name() != "stack" || piece.offset != offset || (size && piece.size != *size))
                            continue;
                        const auto rename = context.variable_renames.find(variable.id.value());
                        const auto& source_name = rename == context.variable_renames.end()
                                                      ? variable.name
                                                      : rename->second.second;
                        if (resolved_name && *resolved_name != source_name)
                            return std::nullopt;
                        resolved_name = source_name;
                    }
                }
                return resolved_name;
            };
            const auto stack_offset_from_markup_name = [](std::string_view name)
                -> std::optional<std::uint64_t> {
                const auto marker = name.find("Stack_");
                if (marker == std::string_view::npos)
                    return std::nullopt;
                const auto digits = name.substr(marker + std::string_view{"Stack_"}.size());
                const auto end = std::ranges::find_if(digits, [](char value) {
                    return std::isxdigit(static_cast<unsigned char>(value)) == 0;
                });
                if (end == digits.begin())
                    return std::nullopt;
                std::uint64_t positive_offset{};
                const auto parsed = std::from_chars(digits.data(), std::to_address(end), positive_offset, 16);
                if (parsed.ec != std::errc{} || parsed.ptr != std::to_address(end))
                    return std::nullopt;
                return std::uint64_t{0U} - positive_offset;
            };
            for (const auto& node : result->markup_nodes) {
                auto effective_content = node.content;
                const core::FunctionSnapshot* mapped_callee{};
                if (node.element == "funcname") {
                    const auto callee = std::ranges::find_if(source_call_targets, [&](const auto& candidate) {
                        return context.materialization_service->function_name_matches(
                            node.content, candidate, context.function_source_name(candidate));
                    });
                    if (callee != source_call_targets.end())
                        mapped_callee = std::addressof(*callee);
                }
                for (auto rename = function_variable_rename_range.first;
                     rename != function_variable_rename_range.second; ++rename)
                    effective_content = context.materialization_service->replace_source_identifier(
                        std::move(effective_content), rename->second.first, rename->second.second);
                for (const auto& [global_id, rename] : context.global_renames) {
                    static_cast<void>(global_id);
                    effective_content = context.materialization_service->replace_source_identifier(
                        std::move(effective_content), rename.first, rename.second);
                }
                if (const auto rename = context.function_renames.find(function.key.entity.value());
                    rename != context.function_renames.end())
                    effective_content = context.materialization_service->replace_source_identifier(
                        std::move(effective_content), rename->second.first, rename->second.second);
                if (mapped_callee != nullptr) {
                    const auto qualified_name = context.materialization_service->qualified_function_name(*mapped_callee);
                    const auto body_search_start = function_body_open == std::string::npos
                                                       ? function_declaration_search_start
                                                       : function_body_open + 1U;
                    if (artifact.source.find(qualified_name, body_search_start) != std::string::npos)
                        effective_content = qualified_name;
                    else
                        effective_content = context.materialization_service->source_function_identifier(mapped_callee->name);
                } else if (node.varnode_ref) {
                    if (const auto rendered_name = global_names_by_markup.find(node.id);
                        rendered_name != global_names_by_markup.end())
                        effective_content = rendered_name->second;
                    else if (const auto* varnode = find_markup_varnode(*node.varnode_ref);
                             varnode != nullptr && varnode->space == "stack") {
                        if (const auto source_name =
                                source_local_name_for_stack_storage(varnode->offset, varnode->size))
                            effective_content = *source_name;
                        else if (!varnode->stable_symbol_identity.empty()) {
                        // The finalized C source can use the current source name while Clang markup keeps the
                        // native HighVariable spelling. Resolve local tokens by their stable symbol identity so
                        // the same compiler-facing rename is applied to provenance before exact text matching.
                            const auto symbol_id = local_symbol_id(function, varnode->stable_symbol_identity);
                            if (const auto current_name = current_local_names.find(symbol_id);
                                current_name != current_local_names.end())
                                effective_content = current_name->second;
                            else if (const auto stored_name = context.local_symbol_names.find(symbol_id);
                                     stored_name != context.local_symbol_names.end())
                                effective_content = stored_name->second;
                        }
                    }
                } else if (node.element == "variable") {
                    if (const auto offset = stack_offset_from_markup_name(node.content))
                        if (const auto source_name = source_local_name_for_stack_storage(*offset, std::nullopt))
                            effective_content = *source_name;
                } else if (node.element == "var") {
                    effective_content = context.materialization_service->source_identifier(effective_content);
                }
                if (effective_content.find("::`") != std::string::npos)
                    static_cast<void>(context.materialization_service->sanitize_scoped_msvc_global_names(
                        effective_content, context.source_namespace_name));
                std::string_view emitted_text = node.content;
                if (effective_content != node.content) {
                    owned_markup_texts.push_back(std::move(effective_content));
                    emitted_text = owned_markup_texts.back();
                }
                markup_texts.push_back(core::SourceMaterializationFunctionMarkupText{
                    .node_id = node.id,
                    .element = node.element,
                    .emitted_text = emitted_text,
                    .statement_id = node.statement_id,
                    .originating_addresses = node.originating_addresses,
                    .selectable = node.selectable,
                    .parent_id = node.parent_id,
                    .varnode_ref = node.varnode_ref,
                    .primary_operation_ref = node.primary_operation_ref,
                    .operation_refs = node.operation_refs,
                });
            }
            auto mapped_markup = context.materialization_service->map_function_markup(
                core::SourceMaterializationFunctionMarkupRequest{
                .source = artifact.source,
                .search_start = function_body_search_start,
                .statement_search_start = function_body_search_start,
                .declaration_search_start = function_declaration_search_start,
                .function = &function,
                .function_instructions = context.function_instructions,
                .nodes = markup_texts,
                .instruction_provenance = result->instruction_provenance,
                .debug_instruction_mappings = result->debug_instruction_mappings,
                .pcode_provenance = result->pcode_provenance,
                .maximum_source_bytes = 64U * 1024U * 1024U,
                .maximum_nodes = 250000U,
                .maximum_function_instructions = 1000000U,
                .maximum_navigation_entries = 250000U,
                .maximum_output_entries = 250000U,
                .maximum_search_work_bytes = 512U * 1024U * 1024U,
            });
            if (!mapped_markup)
                throw RpcError{-32001, "Could not map generated function markup: " + mapped_markup.error().message};
            node_ranges = std::move(mapped_markup->node_locations);
            // Serialize service-owned typed source mappings into the legacy RPC and durable artifact shape.
            for (const auto& node : mapped_markup->source_nodes) {
                JsonValue::Array operation_ids;
                operation_ids.reserve(node.operation_refs.size());
                for (const auto sequence : node.operation_refs)
                    operation_ids.emplace_back(high_pcode_operation_id(sequence));
                JsonValue::Object mapping{{"id", static_cast<std::int64_t>(node.node_id)},
                                          {"element", node.element},
                                          {"range", range_for(node.range.first, node.range.second)},
                                          {"selectable", node.selectable},
                                          {"operationIds", std::move(operation_ids)}};
                if (node.parent_id)
                    mapping.emplace("parentId", static_cast<std::int64_t>(*node.parent_id));
                if (node.primary_operation_ref)
                    mapping.emplace("primaryOperationId", high_pcode_operation_id(*node.primary_operation_ref));
                if (node.varnode_ref)
                    mapping.emplace("valueId", high_pcode_value_id(*node.varnode_ref));
                artifact.high_pcode_source_nodes.emplace_back(std::move(mapping));
            }
            for (const auto& mapping : mapped_markup->instruction_mappings) {
                JsonValue::Array addresses;
                addresses.reserve(mapping.addresses.size());
                for (const auto address : mapping.addresses)
                    addresses.emplace_back(address_string(address));
                const auto range = mapping.whole_source_extent
                                       ? source_range(0U, 0U, static_cast<std::uint32_t>(line_starts.size()), 0U)
                                       : range_for(mapping.range.first, mapping.range.second);
                artifact.instruction_mappings.push_back(object({
                    {"range", range},
                    {"functionId", function.key.entity.value()},
                    {"addresses", std::move(addresses)},
                }));
            }
            for (const auto& mapping : mapped_markup->instruction_coverage_mappings)
                artifact.instruction_coverage_mappings.push_back(
                    object({{"range", range_for(mapping.range.first, mapping.range.second)},
                            {"functionId", function.key.entity.value()},
                            {"address", address_string(mapping.address)}}));
        }
        const auto function_name_offset =
            artifact.source.find(declaration_function_name, function_declaration_search_start);
        context.append_declaration_entries(artifact.entries, function, artifact.signature, artifact.source,
                                           function_declaration_search_start);
        // Preserve call-site identity in the same source-map entries used by
        // the mock backend.  The decompiler's `funcname` nodes carry the
        // rendered token and the originating call address, while the projected
        // callee supplies the stable entity ID needed by F12 navigation.
        for (const auto& node : result->markup_nodes) {
            if (node.element != "funcname")
                continue;
            const auto range = node_ranges.find(node.id);
            if (range == node_ranges.end())
                continue;
            const auto callee = std::ranges::find_if(source_call_targets, [&](const auto& candidate) {
                return context.materialization_service->function_name_matches(node.content, candidate,
                                                                              context.function_source_name(candidate));
            });
            if (callee == source_call_targets.end())
                continue;
            const auto name = context.materialization_service->qualified_function_name(*callee);
            artifact.entries.push_back(object({{"range", range_for(range->second.first, range->second.second)},
                                               {"entityType", "function"},
                                               {"entityId", callee->key.entity.value()},
                                               {"name", name}}));
        }
        // Some decompiler providers omit `funcname` markup for a direct call
        // even though the generated source and include graph identify it.
        // Recover those call entries from the rendered body so F12 remains
        // deterministic for every address-derived FUN_* token.
        const auto body_start = artifact.source.find('{', function_name_offset);
        /// Prevents duplicate recovered entries for calls already supplied by decompiler markup.
        const auto has_function_entry = [&](std::size_t start, std::size_t end, std::string_view entity_id) {
            return std::ranges::any_of(artifact.entries, [&](const auto& entry) {
                return entry.at("entityType").string() == "function" && entry.at("entityId").string() == entity_id &&
                       entry.at("range").at("startLine").integer() == position(start).first &&
                       entry.at("range").at("startCharacter").integer() == position(start).second &&
                       entry.at("range").at("endLine").integer() == position(end).first &&
                       entry.at("range").at("endCharacter").integer() == position(end).second;
            });
        };
        if (body_start != std::string::npos) {
            std::vector<core::SourceMaterializationFunctionSymbolCandidate> call_candidates;
            for (const auto& callee : source_call_targets) {
                const auto candidate_names = context.materialization_service->function_call_spellings(
                    callee, context.function_source_name(callee));
                for (const auto& candidate_name : candidate_names) {
                    if (candidate_name.empty())
                        continue;
                    call_candidates.push_back(core::SourceMaterializationFunctionSymbolCandidate{
                        .token = candidate_name,
                        .entity_id = callee.key.entity.value(),
                        .entity_kind = core::SourceMaterializationEntityKind::function,
                        .name = candidate_name,
                    });
                }
            }
            if (!call_candidates.empty()) {
                const auto function_body = std::string_view{artifact.source}.substr(body_start);
                auto mapped_calls = context.materialization_service->map_function_symbols(
                    core::SourceMaterializationFunctionSymbolMapRequest{
                    .source = function_body,
                    .candidates = call_candidates,
                    .maximum_source_bytes = 64U * 1024U * 1024U,
                    .maximum_candidates = 98304U,
                    .maximum_candidate_bytes = 2U * 1024U * 1024U,
                    .maximum_output_entries = 250000U,
                    .maximum_output_bytes = 16U * 1024U * 1024U,
                });
                if (!mapped_calls)
                    throw RpcError{-32001, "Could not map generated function calls: " + mapped_calls.error().message};
                for (const auto& mapping : *mapped_calls) {
                    const auto start = body_start + mapping.range.first;
                    const auto end = body_start + mapping.range.second;
                    if (has_function_entry(start, end, mapping.entity_id))
                        continue;
                    artifact.entries.push_back(object({
                        {"range", range_for(start, end)},
                        {"entityType", "function"},
                        {"entityId", mapping.entity_id},
                        {"name", mapping.name},
                    }));
                }
            }
        }

        // Maps decompiler field tokens in function bodies to their stable type-field IDs so
        // native context actions can rename or retype `object->field` occurrences directly.
        // Native markup ownership and field identity are resolved by the materialization service.
        std::set<std::pair<std::size_t, std::size_t>> mapped_field_ranges;
        std::vector<core::SourceMaterializationFunctionFieldTokenCandidate> markup_field_candidates;
        markup_field_candidates.reserve(result->markup_nodes.size());
        for (const auto& node : result->markup_nodes) {
            if (node.element != "field" || node.content.empty())
                continue;
            const auto range = node_ranges.find(node.id);
            if (range == node_ranges.end())
                continue;
            markup_field_candidates.push_back(core::SourceMaterializationFunctionFieldTokenCandidate{
                .markup_node_id = node.id,
                .start_offset = range->second.first,
                .end_offset = range->second.second,
                .name = node.content,
                .field_offset = node.field_offset,
            });
        }
        // Recover direct member accesses that lack native field markup through the same bounded mapping service.
        std::vector<core::SourceMaterializationFunctionVariableTypeCandidate> member_access_variables;
        member_access_variables.reserve((artifact.signature ? artifact.signature->parameters.size() : 0U) +
                                        function.variables.size());
        if (artifact.signature) {
            for (std::size_t index = 0; index < artifact.signature->parameters.size(); ++index) {
                const auto& parameter = artifact.signature->parameters[index];
                const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
                const auto rename = context.variable_renames.find(parameter_id);
                const auto& effective_name =
                    rename == context.variable_renames.end() ? parameter.name : rename->second.second;
                if (!parameter.type.value().empty())
                    member_access_variables.push_back(core::SourceMaterializationFunctionVariableTypeCandidate{
                        .token = context.materialization_service->source_identifier(effective_name),
                        .type_id = parameter.type.value(),
                    });
            }
        }
        for (const auto& variable : function.variables) {
            const auto rename = context.variable_renames.find(variable.id.value());
            const auto& effective_name = rename == context.variable_renames.end() ? variable.name : rename->second.second;
            auto type_id = variable.type.value();
            if (const auto override = effective_local_type_overrides.find(variable.id.value());
                override != effective_local_type_overrides.end())
                type_id = override->second;
            if (!type_id.empty())
                member_access_variables.push_back(core::SourceMaterializationFunctionVariableTypeCandidate{
                    .token = context.materialization_service->source_identifier(effective_name),
                    .type_id = std::move(type_id),
                });
        }
        std::vector<core::SourceMaterializationFunctionVarnodeTypeCandidate> markup_varnode_types;
        if (!markup_field_candidates.empty()) {
            std::unordered_map<std::string_view, const core::FunctionParameter*> parameters_by_name;
            if (function.signature) {
                parameters_by_name.reserve(function.signature->parameters.size());
                for (const auto& parameter : function.signature->parameters)
                    parameters_by_name.try_emplace(parameter.name, std::addressof(parameter));
            }
            std::unordered_map<std::string_view, const core::VariableDescription*> uncommitted_locals_by_name;
            uncommitted_locals_by_name.reserve(function.variables.size());
            for (const auto& variable : function.variables)
                if (!variable.committed)
                    uncommitted_locals_by_name.try_emplace(variable.name, std::addressof(variable));

            markup_varnode_types.reserve(std::min<std::size_t>(result->varnode_provenance.size(), 250000U));
            for (const auto& provenance : result->varnode_provenance) {
                if (!std::ranges::binary_search(markup_varnode_refs, provenance.create_index) ||
                    provenance.high_variable_name.empty())
                    continue;
                std::string type_id;
                if (const auto parameter = parameters_by_name.find(provenance.high_variable_name);
                    parameter != parameters_by_name.end()) {
                    type_id = parameter->second->type.value();
                } else {
                    const auto symbol_id =
                        provenance.stable_symbol_identity.empty()
                            ? function.key.entity.value() + ".local." + std::to_string(provenance.create_index)
                            : local_symbol_id(function, provenance.stable_symbol_identity);
                    if (const auto selected_type = local_type_override_for(symbol_id, provenance)) {
                        type_id = *selected_type;
                    } else if (const auto* committed = committed_local_for(symbol_id, provenance);
                               committed != nullptr && committed->type_state == core::FactState::present) {
                        type_id = committed->type.value();
                    } else if (const auto variable = uncommitted_locals_by_name.find(provenance.high_variable_name);
                               variable != uncommitted_locals_by_name.end()) {
                        type_id = variable->second->type.value();
                    }
                }
                if (type_id.empty())
                    continue;
                if (markup_varnode_types.size() >= 250000U)
                    throw RpcError{-32001, "Function field mapping exceeds the bounded varnode-type input limit"};
                markup_varnode_types.push_back(core::SourceMaterializationFunctionVarnodeTypeCandidate{
                    .create_index = provenance.create_index,
                    .type_id = std::move(type_id),
                });
            }
        }
        const auto function_body_start = artifact.source.find('{', function_declaration_search_start);
        if (!member_access_variables.empty() || !markup_field_candidates.empty()) {
            telemetry::Span member_mapping_span{"source.function.member_access_map",
                                                telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                "source"};
            member_mapping_span.attribute("recode.function.id", function.key.entity.value());
            member_mapping_span.attribute("recode.source.function.source_bytes",
                                          static_cast<std::int64_t>(artifact.source.size()));
            member_mapping_span.attribute("recode.source.function.search_start",
                                          static_cast<std::int64_t>(function_body_start == std::string::npos
                                                                        ? artifact.source.size()
                                                                        : function_body_start + 1U));
            member_mapping_span.attribute("recode.source.function.member_variable_count",
                                          static_cast<std::int64_t>(member_access_variables.size()));
            member_mapping_span.attribute("recode.source.function.member_variable_tokens",
                                          static_cast<std::int64_t>(std::ranges::count_if(
                                              member_access_variables, [](const auto& candidate) {
                                                  return !candidate.token.empty();
                                              })));
            std::size_t member_variable_token_occurrence_count{};
            const auto member_source_start = function_body_start == std::string::npos
                                                 ? artifact.source.size()
                                                 : function_body_start + 1U;
            const auto member_source = std::string_view{artifact.source}.substr(member_source_start);
            for (const auto& candidate : member_access_variables)
                if (!candidate.token.empty() && member_source.find(candidate.token) != std::string_view::npos)
                    ++member_variable_token_occurrence_count;
            member_mapping_span.attribute("recode.source.function.member_variable_source_match_count",
                                          static_cast<std::int64_t>(member_variable_token_occurrence_count));
            std::size_t member_access_operator_count{};
            for (auto position = member_source.find("->"); position != std::string_view::npos;
                 position = member_source.find("->", position + 2U))
                ++member_access_operator_count;
            member_mapping_span.attribute("recode.source.function.member_access_operator_count",
                                          static_cast<std::int64_t>(member_access_operator_count));
            member_mapping_span.attribute("recode.source.function.markup_field_count",
                                          static_cast<std::int64_t>(markup_field_candidates.size()));
            member_mapping_span.attribute("recode.source.function.markup_node_count",
                                          static_cast<std::int64_t>(result->markup_nodes.size()));
            member_mapping_span.attribute("recode.source.function.varnode_type_count",
                                          static_cast<std::int64_t>(markup_varnode_types.size()));
            std::size_t member_type_lookup_count{};
            std::size_t member_type_lookup_result_count{};
            auto mapped_member_accesses = context.materialization_service->map_function_member_accesses(
                core::SourceMaterializationFunctionMemberAccessMapRequest{
                    .source = artifact.source,
                    .search_start = function_body_start == std::string::npos
                                        ? artifact.source.size()
                                        : function_body_start + 1U,
                    .variables = member_access_variables,
                    .markup_nodes = result->markup_nodes,
                    .varnode_types = markup_varnode_types,
                    .markup_fields = markup_field_candidates,
                    .find_type = [&context, &member_type_lookup_count,
                                  &member_type_lookup_result_count](std::string_view type_id) {
                        ++member_type_lookup_count;
                        const auto* descriptor = type_descriptor(context, type_id);
                        member_type_lookup_result_count += descriptor != nullptr ? 1U : 0U;
                        return descriptor;
                    },
                    .maximum_source_bytes = 64U * 1024U * 1024U,
                    .maximum_candidates = 16384U,
                    .maximum_candidate_bytes = 64U * 1024U,
                    .maximum_markup_nodes = 250000U,
                    .maximum_varnode_types = 250000U,
                    .maximum_type_depth = 128U,
                    .maximum_output_entries = 250000U,
                    .maximum_output_bytes = 16U * 1024U * 1024U,
                });
            if (!mapped_member_accesses) {
                member_mapping_span.fail(mapped_member_accesses.error(), "member_access_mapping_failed");
                throw RpcError{-32001, "Could not map generated function member accesses: " +
                                           mapped_member_accesses.error().message};
            }
            member_mapping_span.attribute("recode.source.function.mapped_field_count",
                                          static_cast<std::int64_t>(mapped_member_accesses->size()));
            member_mapping_span.attribute("recode.source.function.type_lookup_count",
                                          static_cast<std::int64_t>(member_type_lookup_count));
            member_mapping_span.attribute("recode.source.function.type_lookup_result_count",
                                          static_cast<std::int64_t>(member_type_lookup_result_count));
            member_mapping_span.result("member_accesses_mapped");
            for (const auto& mapping : *mapped_member_accesses) {
                if (!mapped_field_ranges.insert(mapping.range).second)
                    continue;
                artifact.entries.push_back(object({
                    {"range", range_for(mapping.range.first, mapping.range.second)},
                    {"entityType", "field"},
                    {"entityId", mapping.entity_id},
                    {"name", mapping.name},
                    {"typeId", mapping.type_id},
                    {"parentTypeId", mapping.owner_type_id},
                    {"ownerTypeId", mapping.owner_type_id},
                    {"fieldId", mapping.entity_id},
                }));
            }
            member_mapping_span.end();
        }
        const auto parameter_open = function_name_offset == std::string::npos
                                        ? std::string::npos
                                        : artifact.source.find('(', function_name_offset + declaration_function_name.size());
        const auto parameter_close =
            parameter_open == std::string::npos ? std::string::npos : artifact.source.find(')', parameter_open);
        if (parameter_open != std::string::npos && parameter_close != std::string::npos) {
            // Native decompilation can print a reliable C declaration while
            // the projected FunctionSignature is still empty. Recover the
            // final identifier in each declaration parameter so F2 resolves
            // the parameter instead of falling back to the function entity.
            const auto declaration = artifact.source.substr(parameter_open + 1, parameter_close - parameter_open - 1);
            const std::regex identifier_before_separator("([A-Za-z_][A-Za-z0-9_]*)\\s*(?:,|$)");
            std::size_t ordinal = 0;
            for (std::sregex_iterator iterator(declaration.begin(), declaration.end(), identifier_before_separator),
                 end;
                 iterator != end; ++iterator, ++ordinal) {
                const auto parameter_name = (*iterator)[1].str();
                /// Applies a known source overlay while retaining the native declaration name as fallback.
                const auto effective_name = [&] {
                    const auto id = function.key.entity.value() + ".parameter." + std::to_string(ordinal);
                    if (const auto rename = context.variable_renames.find(id); rename != context.variable_renames.end())
                        return rename->second.second;
                    return parameter_name;
                }();
                const auto name_offset = artifact.source.find(effective_name, parameter_open + 1);
                if (name_offset == std::string::npos || name_offset >= parameter_close)
                    continue;
                const auto id = function.key.entity.value() + ".parameter." + std::to_string(ordinal);
                context.parameter_symbol_names[id] = effective_name;
                artifact.entries.push_back(object({
                    {"range", range_for(name_offset, name_offset + effective_name.size())},
                    {"entityType", "parameter"},
                    {"entityId", id},
                    {"name", effective_name},
                }));
            }
        }
        std::vector<core::SourceMaterializationFunctionSymbolCandidate> local_symbol_candidates;
        local_symbol_candidates.reserve(function.variables.size() +
                                        (artifact.signature ? artifact.signature->parameters.size() : 0U));
        for (const auto& variable : function.variables) {
            const auto rename = context.variable_renames.find(variable.id.value());
            const auto effective_name = rename == context.variable_renames.end() ? variable.name : rename->second.second;
            const auto emitted_name = context.materialization_service->source_identifier(effective_name);
            const auto is_parameter =
                artifact.signature && std::ranges::any_of(artifact.signature->parameters,
                                                          [&](const auto& parameter) {
                                                              return parameter.name == variable.name;
                                                          });
            local_symbol_candidates.push_back(core::SourceMaterializationFunctionSymbolCandidate{
                .token = emitted_name,
                .entity_id = variable.id.value(),
                .entity_kind = is_parameter ? core::SourceMaterializationEntityKind::function_parameter
                                            : core::SourceMaterializationEntityKind::local,
                .name = effective_name,
                .map_local_declaration = !is_parameter,
                .type_id = variable.type.value().empty()
                               ? std::nullopt
                               : std::optional<std::string>{variable.type.value()},
            });
        }
        if (function.signature) {
            for (std::size_t index = 0; index < function.signature->parameters.size(); ++index) {
                const auto& parameter = function.signature->parameters[index];
                const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
                const auto rename = context.variable_renames.find(parameter_id);
                const auto effective_name = rename == context.variable_renames.end() ? parameter.name : rename->second.second;
                const auto emitted_name = context.materialization_service->source_identifier(effective_name);
                local_symbol_candidates.push_back(core::SourceMaterializationFunctionSymbolCandidate{
                    .token = emitted_name,
                    .entity_id = parameter_id,
                    .entity_kind = core::SourceMaterializationEntityKind::function_parameter,
                    .name = effective_name,
                });
            }
        }
        for (const auto& node : result->markup_nodes) {
            if (!node.varnode_ref)
                continue;
            const auto* varnode = find_markup_varnode(*node.varnode_ref);
            if (varnode == nullptr || varnode->high_variable_name.empty())
                continue;
            const bool global = varnode->space == "ram";
            std::optional<std::size_t> parameter_ordinal;
            if (!global && artifact.signature) {
                for (std::size_t index = 0; index < artifact.signature->parameters.size(); ++index) {
                    const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
                    const auto rename = context.variable_renames.find(parameter_id);
                    const auto& parameter_name = artifact.signature->parameters[index].name;
                    const auto effective_name =
                        rename == context.variable_renames.end() ? parameter_name : rename->second.second;
                    if (varnode->high_variable_name == parameter_name ||
                        varnode->high_variable_name == effective_name) {
                        parameter_ordinal = index;
                        break;
                    }
                }
            }
            const bool parameter = parameter_ordinal.has_value();
            const auto* data_symbol = global ? typed_global_symbol_for(
                                                   context, varnode->space, varnode->offset)
                                             : nullptr;
            const auto global_offset = data_symbol && data_symbol->address
                                           ? data_symbol->address->offset
                                           : varnode->offset;
            const auto* named_global_symbol = global ? named_global_symbol_for(
                                                           context, varnode->space, global_offset)
                                                     : nullptr;
            std::string symbol_id;
            if (global) {
                symbol_id = resolved_global_symbol_id(varnode->space, global_offset, data_symbol,
                                                      named_global_symbol);
            } else if (parameter) {
                symbol_id = function.key.entity.value() + ".parameter." + std::to_string(*parameter_ordinal);
            } else if (!varnode->stable_symbol_identity.empty()) {
                symbol_id = local_symbol_id(function, varnode->stable_symbol_identity);
            } else {
                const auto variable = std::ranges::find_if(function.variables, [&](const auto& candidate) {
                    return candidate.name == varnode->high_variable_name;
                });
                symbol_id = variable == function.variables.end()
                                ? function.key.entity.value() + ".local." + std::to_string(varnode->create_index)
                                : variable->id.value();
            }
            const core::VariableDescription* committed_variable = nullptr;
            if (!global && !parameter) {
                committed_variable = committed_local_for(symbol_id, *varnode);
                if (committed_variable != nullptr)
                    symbol_id = committed_variable->id.value();
            }
            const auto canonical_global_name =
                data_symbol != nullptr ? std::string_view{data_symbol->name}
                : named_global_symbol != nullptr ? std::string_view{named_global_symbol->name}
                                                 : std::string_view{varnode->high_variable_name};
            const auto* global_rename =
                global ? global_rename_for(context, symbol_id, varnode->space, global_offset, canonical_global_name)
                       : nullptr;
            const auto variable_rename =
                global ? context.variable_renames.end() : context.variable_renames.find(symbol_id);
            auto symbol_name = varnode->high_variable_name;
            if (global) {
                if (global_rename != nullptr)
                    symbol_name = global_rename->second;
                else if (data_symbol != nullptr)
                    symbol_name = data_symbol->name;
                else if (named_global_symbol != nullptr)
                    symbol_name = named_global_symbol->name;
            } else if (variable_rename != context.variable_renames.end()) {
                // A live overlay wins during the current edit; otherwise keep the committed spelling over native text.
                symbol_name = variable_rename->second.second;
            } else if (!parameter && committed_variable != nullptr &&
                       committed_variable->name_state == core::FactState::present &&
                       !committed_variable->name.empty()) {
                symbol_name = committed_variable->name;
            }
            if (global)
                context.global_symbol_names.try_emplace(
                    symbol_id, data_symbol != nullptr ? data_symbol->name
                              : named_global_symbol != nullptr ? named_global_symbol->name
                                                               : varnode->high_variable_name);
            else if (parameter)
                context.parameter_symbol_names[symbol_id] = symbol_name;
            else
                context.local_symbol_names[symbol_id] = symbol_name;
            const auto range = node_ranges.find(node.id);
            if (range == node_ranges.end())
                continue;
            artifact.entries.push_back(object({
                {"range", range_for(range->second.first, range->second.second)},
                {"entityType", global      ? "global"
                               : parameter ? "parameter"
                                           : "local"},
                {"entityId", symbol_id},
                {"name", symbol_name},
            }));
        }
        const auto function_rename = context.function_renames.find(function.key.entity.value());
        const auto& effective_function_name = function_rename == context.function_renames.end()
                                                  ? function.name
                                                  : function_rename->second.second;
        // Native markup commonly tags local uses but omits declaration tokens; supply resolved local identities so
        // the materialization service can add declaration and declarator-type ranges to the batched token map.
        const auto local_symbol_range = function_artifact_builder_detail::prefix_range(
            context.local_symbol_names, local_scope_prefix);
        for (auto local_symbol = local_symbol_range.first; local_symbol != local_symbol_range.second; ++local_symbol) {
            const auto& [symbol_id, symbol_name] = *local_symbol;
            const auto emitted_name = context.materialization_service->source_identifier(symbol_name);
            auto candidate = std::ranges::find_if(local_symbol_candidates, [&](const auto& item) {
                return item.entity_kind == core::SourceMaterializationEntityKind::local &&
                       item.entity_id == symbol_id;
            });
            if (candidate == local_symbol_candidates.end()) {
                local_symbol_candidates.push_back(core::SourceMaterializationFunctionSymbolCandidate{
                    .token = emitted_name,
                    .entity_id = symbol_id,
                    .entity_kind = core::SourceMaterializationEntityKind::local,
                    .name = symbol_name,
                });
                candidate = std::prev(local_symbol_candidates.end());
            } else {
                candidate->token = emitted_name;
                candidate->name = symbol_name;
            }
            candidate->map_local_declaration = true;
            if (const auto type = effective_local_type_overrides.find(symbol_id);
                type != effective_local_type_overrides.end()) {
                candidate->type_id = type->second;
            } else {
                auto variable = std::ranges::find_if(function.variables, [&](const auto& item) {
                    return item.id.value() == symbol_id;
                });
                if (variable == function.variables.end())
                    variable = std::ranges::find_if(function.variables, [&](const auto& item) {
                        return item.name == symbol_name;
                    });
                if (variable != function.variables.end() && !variable->type.value().empty())
                    candidate->type_id = variable->type.value();
            }
        }

        // Native decompiler markup can omit a varnode reference for address-backed globals (notably PDB vftables).
        // The artifact already resolved these globals from this function's bounded varnode provenance, so use their
        // canonical identities and emitted qualified names to recover exact source ranges for navigation and patching.
        for (const auto& global : artifact.globals) {
            const auto source_namespace = context.source_namespace_name
                                              ? context.source_namespace_name(global.namespace_name)
                                              : global.namespace_name;
            const auto emitted_name = context.materialization_service->source_global_qualified_name(
                global.name, source_namespace, global.id);
            if (emitted_name.empty())
                continue;
            local_symbol_candidates.push_back(core::SourceMaterializationFunctionSymbolCandidate{
                .token = emitted_name,
                .entity_id = global.id,
                .entity_kind = core::SourceMaterializationEntityKind::global,
                .name = global.name,
            });
        }

        auto mapped_local_symbols = context.materialization_service->map_function_symbols(
            core::SourceMaterializationFunctionSymbolMapRequest{
            .source = artifact.source,
            .function_name = effective_function_name,
            .candidates = local_symbol_candidates,
            .maximum_source_bytes = 64U * 1024U * 1024U,
            .maximum_candidates = 32768U,
            .maximum_candidate_bytes = 512U * 1024U,
            .maximum_output_entries = 250000U,
            .maximum_output_bytes = 16U * 1024U * 1024U,
        });
        if (!mapped_local_symbols)
            throw RpcError{-32001, "Could not map generated function symbols: " + mapped_local_symbols.error().message};
        for (const auto& mapping : *mapped_local_symbols) {
            auto mapping_entry = object({
                {"range", range_for(mapping.range.first, mapping.range.second)},
                {"entityType", mapping.entity_kind == core::SourceMaterializationEntityKind::global
                                   ? "global"
                               : mapping.entity_kind == core::SourceMaterializationEntityKind::function_parameter
                                   ? "parameter"
                                   : "local"},
                {"entityId", mapping.entity_id},
                {"name", mapping.name},
            }).object();
            if (!mapping.edit_target.empty())
                mapping_entry.emplace("editTarget", mapping.edit_target);
            if (mapping.type_id)
                mapping_entry.emplace("typeId", *mapping.type_id);
            artifact.entries.emplace_back(JsonValue{std::move(mapping_entry)});
        }        return artifact;
    }

private:
    /// Finds the canonical descriptor referenced by a type identity.
    /// @param data_types Immutable descriptors pinned to the source-generation project revision.
    /// @param type_id Canonical identity carried by a symbol or typed data object.
    /// @return Descriptor storage owned by `data_types`, or null when the identity is unavailable.
    [[nodiscard]] static const core::DataTypeDescriptor* type_descriptor(
        std::span<const core::DataTypeDescriptor> data_types, std::string_view type_id) {
        if (type_id.empty())
            return nullptr;
        const auto type = std::ranges::find_if(data_types, [&](const auto& candidate) {
            return candidate.id == type_id;
        });
        return type == data_types.end() ? nullptr : &*type;
    }

    /// Uses the service's revision-local type index when available while preserving span-only test and utility callers.
    /// @param context Project metadata and optional indexed type resolver for this artifact build.
    /// @param type_id Canonical identity carried by a symbol, local override, or field owner.
    /// @return Descriptor borrowed from the callback or context span, or null when the ID is absent.
    [[nodiscard]] static const core::DataTypeDescriptor* type_descriptor(
        const GeneratedFunctionArtifactBuildContext& context, std::string_view type_id) {
        if (context.find_data_type)
            return context.find_data_type(type_id);
        return type_descriptor(context.data_types, type_id);
    }

    /// Collects named parameters whose recovered types resolve through pointers/typedefs to function definitions.
    /// These targets already have callable C++ types and must not be lowered as erased object pointers.
    [[nodiscard]] static std::vector<std::string> typed_function_pointer_parameter_names(
        const std::optional<core::FunctionSignature>& signature,
        const GeneratedFunctionArtifactBuildContext& context) {
        std::vector<std::string> names;
        if (!signature)
            return names;
        for (const auto& parameter : signature->parameters) {
            if (parameter.name.empty())
                continue;
            std::set<std::string, std::less<>> visited;
            auto current_id = parameter.type.value();
            bool saw_pointer{};
            while (!current_id.empty() && visited.emplace(current_id).second) {
                const auto* descriptor = type_descriptor(context, current_id);
                if (descriptor == nullptr)
                    break;
                if (descriptor->kind == core::DataTypeKind::pointer) {
                    saw_pointer = true;
                    current_id = descriptor->element_type;
                    continue;
                }
                if (descriptor->kind == core::DataTypeKind::typedef_type) {
                    current_id = descriptor->element_type;
                    continue;
                }
                if (saw_pointer && descriptor->kind == core::DataTypeKind::function_definition)
                    names.push_back(parameter.name);
                break;
            }
        }
        return names;
    }

    /// Resolves an exact address-backed name when a provider saved a label but no data-type layout.
    /// @param symbols Project symbols captured at the same revision as the function and datatype snapshots.
    /// @param space Address-space name of the native memory varnode.
    /// @param offset Exact address whose saved global spelling may replace a generated DAT_ fallback.
    /// @return Best named data/label symbol at the address, or null when no global spelling was saved.
    [[nodiscard]] static const core::Symbol* named_global_symbol_for(
        std::span<const core::Symbol> symbols, std::string_view space, std::uint64_t offset) {
        const core::Symbol* selected{};
        for (const auto& symbol : symbols) {
            if (!symbol.address || symbol.address->space.name() != space || symbol.address->offset != offset ||
                symbol.name.empty() || (symbol.kind != core::SymbolKind::data && symbol.kind != core::SymbolKind::label))
                continue;
            // A typed data identity defines storage first; primary and stronger source metadata then disambiguate aliases.
            const auto is_better = [&] {
                if (selected == nullptr)
                    return true;
                const bool candidate_is_data = symbol.kind == core::SymbolKind::data;
                const bool selected_is_data = selected->kind == core::SymbolKind::data;
                if (candidate_is_data != selected_is_data)
                    return candidate_is_data;
                if (symbol.primary != selected->primary)
                    return symbol.primary;
                if (symbol.source_priority != selected->source_priority)
                    return symbol.source_priority > selected->source_priority;
                return std::tie(symbol.name, symbol.id) < std::tie(selected->name, selected->id);
            };
            if (is_better())
                selected = &symbol;
        }
        return selected;
    }

    /// Uses the function-scoped symbol lookup when available while preserving span-only utility callers.
    [[nodiscard]] static const core::Symbol* named_global_symbol_for(
        const GeneratedFunctionArtifactBuildContext& context, std::string_view space, std::uint64_t offset) {
        if (context.find_named_global_symbol)
            return context.find_named_global_symbol(space, offset);
        return named_global_symbol_for(context.symbols, space, offset);
    }

    /// Resolves an exact typed-data root through the bounded callback or the legacy borrowed span.
    [[nodiscard]] static const core::DataObject* data_object_for(
        const GeneratedFunctionArtifactBuildContext& context, std::string_view space, std::uint64_t offset) {
        if (context.find_data_object)
            return context.find_data_object(space, offset);
        const auto object = std::ranges::find_if(context.data_objects, [&](const auto& candidate) {
            return candidate.range.start.space.name() == space && candidate.range.start.offset == offset;
        });
        return object == context.data_objects.end() ? nullptr : std::addressof(*object);
    }

    /// Resolves an interior global reference to the most specific imported data object that contains it.
    /// @param symbols Project symbols captured from the same revision as the type descriptors.
    /// @param data_types Canonical descriptors used to bound each typed symbol's storage.
    /// @param space Address-space name containing the reference.
    /// @param offset Address offset referenced by native p-code.
    /// @return A typed project data symbol containing the reference, with deterministic alias selection.
    [[nodiscard]] static const core::Symbol* typed_global_symbol_for(
        const GeneratedFunctionArtifactBuildContext& context, std::string_view space, std::uint64_t offset) {
        if (context.find_typed_global_symbol) {
            if (const auto* symbol = context.find_typed_global_symbol(space, offset))
                return symbol;
        }
        const core::Symbol* selected{};
        std::uint32_t selected_size = std::numeric_limits<std::uint32_t>::max();
        for (const auto& symbol : context.symbols) {
            if (symbol.kind != core::SymbolKind::data || !symbol.address || !symbol.data_type ||
                symbol.address->space.name() != space || offset < symbol.address->offset)
                continue;
            const auto* type = type_descriptor(context, symbol.data_type->value());
            if (type == nullptr || type->size == 0U || offset - symbol.address->offset >= type->size)
                continue;
            const bool more_specific = selected == nullptr || type->size < selected_size;
            const bool stronger_alias = selected != nullptr && type->size == selected_size &&
                                        std::tie(symbol.primary, symbol.source_priority) >
                                            std::tie(selected->primary, selected->source_priority);
            const bool stable_tie_break = selected != nullptr && type->size == selected_size &&
                                          std::tie(symbol.primary, symbol.source_priority) ==
                                              std::tie(selected->primary, selected->source_priority) &&
                                          std::tie(symbol.name, symbol.id) <
                                              std::tie(selected->name, selected->id);
            if (more_specific || stronger_alias || stable_tie_break) {
                selected = &symbol;
                selected_size = type->size;
            }
        }
        return selected;
    }

    /// Builds the RPC identity for a local variable within its owning function scope.
    /// @param function Function whose namespace owns the variable.
    /// @param high_symbol_identity Stable mapped-storage or PC-plus-DynamicHash identity.
    /// @return An opaque local symbol ID stable across generated-source rebuilds.
    [[nodiscard]] static std::string local_symbol_id(const core::FunctionSnapshot& function,
                                                     std::string_view high_symbol_identity) {
        return function.key.entity.value() + ".local." + std::string{high_symbol_identity};
    }

    /// Returns the stable JSON identity for one native SSA Varnode snapshot.
    /// @param create_index Index assigned to the generated source object.
    [[nodiscard]] static std::string high_pcode_value_id(std::uint32_t create_index) {
        return core::source_materialization_high_pcode_value_id(create_index);
    }

    /// Returns the stable JSON identity for one native SSA operation snapshot.
    /// @param sequence Event or operation sequence number used to preserve ordering.
    [[nodiscard]] static std::string high_pcode_operation_id(std::uint64_t sequence) {
        return core::source_materialization_high_pcode_operation_id(sequence);
    }

    /// Creates the protocol range object consumed by generated-source navigation and edit actions.
    /// @param start_line One-based starting line of the source range.
    /// @param start_character Zero-based starting character within the source line.
    /// @param end_line One-based ending line of the source range.
    /// @param end_character Zero-based ending character within the source line.
    [[nodiscard]] static JsonValue source_range(std::uint32_t start_line, std::uint32_t start_character,
                                                std::uint32_t end_line, std::uint32_t end_character) {
        return object({{"startLine", static_cast<std::int64_t>(start_line)},
                       {"startCharacter", static_cast<std::int64_t>(start_character)},
                       {"endLine", static_cast<std::int64_t>(end_line)},
                       {"endCharacter", static_cast<std::int64_t>(end_character)}});
    }

    /// Formats a canonical address using the stable uppercase hexadecimal source spelling.
    /// @param address Address to format as stable uppercase hexadecimal source text.
    [[nodiscard]] static std::string address_string(const core::Address& address) {
        return address_string(address.offset);
    }

    /// Formats an address offset using the stable uppercase hexadecimal source spelling.
    /// @param offset Offset from the start of the associated address space, buffer, or source text.
    [[nodiscard]] static std::string address_string(std::uint64_t offset) {
        std::ostringstream output;
        output << "0x" << std::hex << std::uppercase << offset;
        return output.str();
    }

    /// Builds a stable rename identity for an address-backed global variable.
    /// @param space Address-space name used to construct a generated global-symbol identity.
    /// @param offset Offset from the start of the associated address space, buffer, or source text.
    [[nodiscard]] static std::string global_symbol_id(std::string_view space, std::uint64_t offset) {
        return "global." + std::string(space) + "." + address_string(offset);
    }

    /// Uses a project's stable global identity when the decompiler's address resolves to a known symbol.
    /// @param space Address-space name for the decompiler varnode.
    /// @param offset Address of the selected global storage.
    /// @param typed_symbol Most specific project data symbol covering the address, when available.
    /// @param named_symbol Project data or label symbol at the selected storage start, when available.
    /// @return Project symbol identity, or the synthetic address identity for an unmodeled global.
    [[nodiscard]] static std::string resolved_global_symbol_id(std::string_view space, std::uint64_t offset,
                                                               const core::Symbol* typed_symbol,
                                                               const core::Symbol* named_symbol) {
        if (typed_symbol != nullptr)
            return typed_symbol->id.value();
        if (named_symbol != nullptr)
            return named_symbol->id.value();
        return global_symbol_id(space, offset);
    }

    /// Looks up a global rename under its stable identity, retaining compatibility with old address-keyed overlays.
    [[nodiscard]] static const std::pair<std::string, std::string>*
    global_rename_for(const GeneratedFunctionArtifactBuildContext& context, const std::string& symbol_id,
                      std::string_view space, std::uint64_t offset, std::string_view current_name) {
        if (context.global_renames.empty())
            return nullptr;
        if (const auto rename = context.global_renames.find(symbol_id);
            rename != context.global_renames.end() && !current_name.empty() &&
            (current_name == rename->second.first || current_name == rename->second.second))
            return std::addressof(rename->second);
        const auto address_id = global_symbol_id(space, offset);
        if (symbol_id != address_id)
            if (const auto rename = context.global_renames.find(address_id); rename != context.global_renames.end())
                if (!current_name.empty() &&
                    (current_name == rename->second.first || current_name == rename->second.second))
                    return std::addressof(rename->second);
        return nullptr;
    }

    /// Looks up a global type override under its stable identity, retaining compatibility with old address-keyed overlays.
    [[nodiscard]] static const std::string*
    global_type_override_for(const GeneratedFunctionArtifactBuildContext& context, const std::string& symbol_id,
                             std::string_view space, std::uint64_t offset) {
        if (context.global_type_overrides.empty())
            return nullptr;
        if (const auto type = context.global_type_overrides.find(symbol_id);
            type != context.global_type_overrides.end())
            return std::addressof(type->second);
        const auto address_id = global_symbol_id(space, offset);
        if (symbol_id != address_id)
            if (const auto type = context.global_type_overrides.find(address_id);
                type != context.global_type_overrides.end())
                return std::addressof(type->second);
        return nullptr;
    }

    /// Maps an untyped global width to its emitted primitive type identity.
    /// @param size Width of the global value in bytes.
    [[nodiscard]] static std::string primitive_global_type_id(std::uint32_t size) {
        switch (size) {
            case 1:
                return "type.uint1";
            case 2:
                return "type.uint2";
            case 4:
                return "type.uint4";
            case 8:
                return "type.uint8";
            default:
                return {};
        }
    }
};

} // namespace recode::runtime::rpc::service::source
