// Module purpose: This module turns completed decompilation into generated-function source, High P-code DTOs, and
// source-map entries.
export module recode.runtime.rpc.service.source.function_artifact_builder;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.service.source.generated_global_symbol;
import recode.runtime.rpc.service.source.type_rendering;
import recode.runtime.rpc.protocol.error;
import std;

export namespace recode::runtime::rpc::service::source {

namespace core = recode::core;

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

/// Restores the source-builder subset of one complete native result from a durable artifact envelope.
/// @param function Current canonical function snapshot that owns the immutable native evidence.
/// @param envelope Durable artifact JSON object with the versioned `rpcBuildInput` member.
/// @return Reconstructed complete result fields needed by `GeneratedFunctionArtifactBuilder`.
/// @throws std::runtime_error when the envelope is malformed or uses an unsupported build-input version.
[[nodiscard]] core::Decompilation restore(const core::FunctionSnapshot& function, const rpc::JsonValue& envelope) {
    if (!envelope.is_object())
        throw std::runtime_error("Durable function artifact must be a JSON object");
    const auto* input = envelope.find("rpcBuildInput");
    if (input == nullptr || !input->is_object() || !input->find("version") ||
        !input->at("version").is_integer() || input->at("version").integer() != 1)
        throw std::runtime_error("Durable function artifact has no supported RPC build input");
    core::Decompilation result;
    result.function = function.key;
    result.read_revision = core::Revision{parse_u64(envelope.at("readRevision"), "read revision")};
    result.status = core::DecompilationStatus::complete;
    result.c_source = input->at("cSource").string();
    result.high_pcode = input->at("highPcode").string();

    for (const auto& value : input->at("markupNodes").array()) {
        core::DecompilationMarkupNode node;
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
        varnode.defining_op = parse_optional_u64(value.at("definingOp"), "varnode definition");
        varnode.high_variable_name = value.at("name").string();
        varnode.clang_node_ids = parse_u64_array(value.at("clangNodeIds"), "varnode markup identities");
        varnode.referenced_operation = parse_optional_u64(value.at("referencedOperation"), "referenced operation");
        varnode.stable_symbol_identity = value.at("symbolIdentity").string();
        varnode.symbol_first_use_address =
            parse_optional_u64(value.at("symbolFirstUseAddress"), "symbol first-use address");
        result.varnode_provenance.push_back(std::move(varnode));
    }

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
        instruction.pcode_operations = parse_u64_array(value.at("pcodeOperations"), "instruction P-code references");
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

    for (const auto& value : input->at("recoveredVariables").array())
        result.recovered_variables.push_back(parse_variable(value));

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
        edge.condition_boolean_flip = parse_optional_bool(value.at("conditionBooleanFlip"), "CFG boolean flip flag");
        edge.fallthrough_when_true = parse_optional_bool(value.at("fallthroughWhenTrue"), "CFG fallthrough polarity");
        result.high_control_flow_edges.push_back(std::move(edge));
    }
    return result;
}

} // namespace function_artifact_decoder_detail

namespace function_artifact_builder_detail {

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

/// Supplies project-owned snapshots, overlays, and callbacks for one synchronous artifact build.
/// All spans and references are borrowed until `GeneratedFunctionArtifactBuilder::build` returns.
struct GeneratedFunctionArtifactBuildContext final {
    /// The data types associated with this generated function artifact build context.
    std::span<const core::DataTypeDescriptor> data_types;
    /// The data objects associated with this generated function artifact build context.
    std::span<const core::DataObject> data_objects;
    /// Address-backed project symbols whose canonical data types may cover interior global references.
    std::span<const core::Symbol> symbols;
    /// Optional indexed lookup into the same pinned type snapshot; empty callers fall back to the borrowed type span.
    std::function<const core::DataTypeDescriptor*(std::string_view)> find_data_type;
    /// Optional interval lookup for typed global references; empty callers scan the borrowed symbol span.
    std::function<const core::Symbol*(std::string_view, std::uint64_t)> find_typed_global_symbol;
    /// Optional function-scoped lookup for a typed-data object beginning at an exact address.
    std::function<const core::DataObject*(std::string_view, std::uint64_t)> find_data_object;
    /// Optional function-scoped lookup for a named data/label symbol at an exact address.
    std::function<const core::Symbol*(std::string_view, std::uint64_t)> find_named_global_symbol;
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
    std::function<std::optional<core::FunctionSignature>(const core::FunctionSnapshot&, std::string_view)>
        signature_for_source;
    /// Callback that rebuilds a source declaration from the current signature and canonical type spellings.
    std::function<std::string(const core::FunctionSnapshot&, std::string_view,
                              const std::optional<core::FunctionSignature>&)>
        render_function_declaration;
    /// Callback that resolves a data-type identity to its source-language name.
    std::function<std::string(std::string_view)> type_name;
    /// Callback that resolves one referenced type to its generated header without loading the project-wide catalog.
    std::function<std::optional<std::string>(std::string_view)> type_file_path;
    /// Callback that resolves a register-space coordinate to the language-defined register name, or empty when unknown.
    std::function<std::string(std::string_view, std::uint64_t, std::uint32_t)> register_name;
    /// Callback that returns functions directly called by the supplied function.
    std::function<std::vector<const core::FunctionSnapshot*>(const core::FunctionSnapshot&)> called_functions;
    /// Callback that builds a project-relative path for generated function source.
    std::function<std::filesystem::path(const core::FunctionSnapshot&, std::string_view)> function_source_relative_path;
    /// Callback that returns the generated source filename for a function.
    std::function<std::string(const core::FunctionSnapshot&)> function_source_name;
    /// Callback that finds the branch-condition address preceding a function instruction.
    std::function<std::optional<std::string>(const core::FunctionSnapshot&, std::uint64_t)>
        preceding_branch_condition_address;
    /// Callback that appends function declaration entries to the generated source map.
    std::function<void(JsonValue::Array&, const core::FunctionSnapshot&, const std::optional<core::FunctionSignature>&,
                       std::string_view, std::size_t)>
        append_declaration_entries;
};

/// Converts one completed native decompilation into the immutable generated source and mapping artifact.
class GeneratedFunctionArtifactBuilder final {
public:
    /// Restores the native evidence subset required by RPC artifact and generated-test snapshot builders.
    /// @param function Current canonical function snapshot owning the durable artifact.
    /// @param durable_envelope Parsed durable native-artifact JSON object.
    /// @return Reconstructed complete native result fields consumed by RPC-level builders.
    /// @throws std::exception when the versioned source-builder input is malformed or unsupported.
    [[nodiscard]] static core::Decompilation restore_from_durable(const core::FunctionSnapshot& function,
                                                                  const JsonValue& durable_envelope) {
        return function_artifact_decoder_detail::restore(function, durable_envelope);
    }

    /// Renders a bounded function-local declaration for an address-backed global and collects its type header.
    /// The project global header can be published before an asynchronously discovered label is attached to the
    /// artifact, so carrying the declaration in this translation unit keeps the source independently compilable.
    [[nodiscard]] static std::string render_global_reference_declaration(
        const GeneratedGlobalSymbol& global, const GeneratedFunctionArtifactBuildContext& context,
        std::set<std::string>& required_type_headers) {
        const auto qualified_name = TypeRendering::source_global_qualified_name(
            global.name, global.namespace_name, global.id);
        const auto separator = qualified_name.rfind("::");
        const auto rendered_namespace = separator == std::string::npos
                                            ? std::string{}
                                            : qualified_name.substr(0U, separator);
        const auto emitted_name = separator == std::string::npos
                                      ? qualified_name
                                      : qualified_name.substr(separator + 2U);
        const auto open_namespace = [](std::string_view value) {
            std::string output;
            std::size_t begin{};
            while (begin < value.size()) {
                const auto end = value.find("::", begin);
                output += "namespace " + std::string{value.substr(
                              begin, end == std::string_view::npos ? value.size() - begin : end - begin)} + " {\n";
                if (end == std::string_view::npos)
                    break;
                begin = end + 2U;
            }
            return output;
        };
        const auto close_namespace = [](std::string_view value) {
            std::vector<std::string_view> components;
            std::size_t begin{};
            while (begin < value.size()) {
                const auto end = value.find("::", begin);
                components.push_back(value.substr(
                    begin, end == std::string_view::npos ? value.size() - begin : end - begin));
                if (end == std::string_view::npos)
                    break;
                begin = end + 2U;
            }
            std::string output;
            for (auto component = components.rbegin(); component != components.rend(); ++component)
                output += "} // namespace " + std::string{*component} + "\n";
            return output;
        };

        std::string declaration;
        const auto resolve = [&context](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
            if (context.find_data_type) {
                if (const auto* type = context.find_data_type(id))
                    return *type;
            }
            for (const auto& type : context.data_types)
                if (type.id == id)
                    return type;
            return std::nullopt;
        };
        auto type_id = std::string_view{global.type_id};
        std::set<std::string> visited_types;
        const core::DataTypeDescriptor* declaration_type{};
        while (!type_id.empty() && visited_types.emplace(type_id).second) {
            const auto type = resolve(type_id);
            if (!type)
                break;
            if (type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array) {
                type_id = type->element_type;
                continue;
            }
            declaration_type = context.find_data_type ? context.find_data_type(type_id) : nullptr;
            if (declaration_type == nullptr) {
                const auto found = std::ranges::find(context.data_types, type_id, &core::DataTypeDescriptor::id);
                if (found != context.data_types.end())
                    declaration_type = std::addressof(*found);
            }
            if (context.type_file_path)
                if (const auto path = context.type_file_path(type_id))
                    required_type_headers.insert(std::filesystem::path{*path}.generic_string());
            break;
        }

        if (!global.type_id.empty() && declaration_type != nullptr &&
            declaration_type->kind != core::DataTypeKind::void_type &&
            declaration_type->kind != core::DataTypeKind::unknown) {
            declaration = TypeRendering::source_declaration(global.type_id, emitted_name, resolve);
        } else if (global.size == 1U || global.size == 2U || global.size == 4U || global.size == 8U) {
            declaration = "std::uint" + std::to_string(global.size * 8U) + "_t " + emitted_name;
        } else {
            declaration = "std::uint8_t " + emitted_name + "[" +
                          std::to_string(std::max(1U, global.size)) + "]";
        }
        std::string output;
        if (!rendered_namespace.empty())
            output += open_namespace(rendered_namespace);
        output += "extern " + declaration + ";\n";
        if (!rendered_namespace.empty())
            output += close_namespace(rendered_namespace);
        return output;
    }

    /// Rebuilds a complete RPC presentation from provenance retained with the durable native artifact.
    /// @param function Current canonical function snapshot selected by the project query.
    /// @param durable_envelope Versioned native artifact object read from the runtime SQLite sidecar.
    /// @param context Operation context carrying type/register resolution and source-map callbacks.
    /// @return Generated source, High-Pcode DTOs, local bindings, and navigation mappings.
    /// @throws std::exception when the durable build input is absent, malformed, or unsupported.
    [[nodiscard]] static GeneratedFunctionArtifact
    build_from_durable(const core::FunctionSnapshot& function, const JsonValue& durable_envelope,
                       const GeneratedFunctionArtifactBuildContext& context) {
        const auto restored = restore_from_durable(function, durable_envelope);
        return build(function, restored, context);
    }

    /// Builds generated text, P-Code DTOs, recovered local-variable storage, source mappings, and symbol entries.
    /// @param function Function identity or snapshot to process.
    /// @param decompilation Decompilation result used to build the generated function artifact.
    /// @param context Operation context carrying identity, type/register resolution, and project-owned source mappings.
    /// @return Immutable generated source, P-Code, storage, and navigation data for one function revision.
    /// @throws std::exception when artifact construction or a required context callback fails.
    [[nodiscard]] static GeneratedFunctionArtifact build(const core::FunctionSnapshot& function,
                                                         const core::Decompilation& decompilation,
                                                         const GeneratedFunctionArtifactBuildContext& context) {
        const core::Decompilation* result = &decompilation;
        GeneratedFunctionArtifact artifact;
        artifact.source = result->c_source;
        // Long native declarators can wrap the address label onto a line the declaration renderer does not inspect.
        // Replace only the exact generated fallback first so the canonical identity survives any line wrapping.
        const auto address_fallback = std::format("FUN_{:X}", function.key.entry.offset);
        if (!function.name.empty() && function.name != address_fallback)
            artifact.source = replace_identifier(std::move(artifact.source), address_fallback, function.name);
        artifact.signature = context.signature_for_source(function, result->c_source);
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
        const auto committed_local_for_recovered = [&](std::string_view native_symbol_id,
                                                       const core::VariableDescription& recovered)
            -> const core::VariableDescription* {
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
        std::map<std::uint32_t, std::string> value_labels;
        std::map<std::uint32_t, std::vector<std::string>> value_uses;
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
        for (const auto& varnode : result->varnode_provenance)
            value_labels.emplace(varnode.create_index, high_pcode_value_label(varnode));
        for (const auto& operation : result->pcode_provenance)
            for (const auto input : operation.input_varnodes)
                value_uses[input].push_back(high_pcode_operation_id(operation.sequence));
        for (const auto& varnode : result->varnode_provenance) {
            JsonValue::Array uses;
            for (const auto& use : value_uses[varnode.create_index])
                uses.emplace_back(use);
            std::optional<std::string> symbol_id;
            std::string symbol_name = varnode.high_variable_name;
            std::optional<std::string> display_type;
            if (!varnode.high_variable_name.empty() && (varnode.space == "ram" || varnode.space == "register" ||
                                                        varnode.space == "stack" || varnode.space == "unique")) {
                const bool global = varnode.space == "ram";
                const auto* data_symbol = global ? typed_global_symbol_for(
                                                        context, varnode.space, varnode.offset)
                                                  : nullptr;
                const auto global_offset = data_symbol && data_symbol->address
                                               ? data_symbol->address->offset
                                               : varnode.offset;
                const auto* named_global_symbol = global
                                                      ? named_global_symbol_for(context, varnode.space, global_offset)
                                                      : nullptr;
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
                    symbol_id = global_symbol_id(varnode.space, global_offset);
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
                    if (const auto rename = context.global_renames.find(*symbol_id);
                        rename != context.global_renames.end())
                        symbol_name = rename->second.second;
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
                if (global) {
                    const auto* data_object = data_object_for(context, varnode.space, varnode.offset);
                    if (data_object != nullptr)
                        type_id = data_object->type.value();
                    else if (data_symbol != nullptr && data_symbol->data_type)
                        type_id = data_symbol->data_type->value();
                    if (const auto type = context.global_type_overrides.find(*symbol_id);
                        type != context.global_type_overrides.end())
                        type_id = type->second;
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
                            const auto variable = std::ranges::find_if(function.variables, [&](const auto& candidate) {
                                return !candidate.committed &&
                                       (candidate.name == varnode.high_variable_name || candidate.name == symbol_name);
                            });
                            if (variable != function.variables.end())
                                type_id = variable->type.value();
                            if (type_id.empty() && function.signature) {
                                const auto parameter =
                                    std::ranges::find_if(function.signature->parameters, [&](const auto& candidate) {
                                        return candidate.name == varnode.high_variable_name || candidate.name == symbol_name;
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
            auto value = object({
                                    {"id", high_pcode_value_id(varnode.create_index)},
                                    {"label", value_labels.at(varnode.create_index)},
                                    {"kind", high_pcode_value_kind(varnode)},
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
        for (const auto& variable : result->recovered_variables) {
            if (variable.name.empty() || variable.id.value().empty())
                continue;
            auto symbol_id = local_symbol_id(function, variable.id.value());
            const auto* committed_variable = committed_local_for_recovered(symbol_id, variable);
            if (committed_variable != nullptr)
                symbol_id = committed_variable->id.value();
            const auto rename = context.variable_renames.find(symbol_id);
            const auto stored_name = context.local_symbol_names.find(symbol_id);
            const std::string symbol_name = rename != context.variable_renames.end()
                                                ? rename->second.second
                                            : committed_variable != nullptr &&
                                                      committed_variable->name_state == core::FactState::present
                                                ? committed_variable->name
                                            : stored_name != context.local_symbol_names.end()
                                                ? stored_name->second
                                                : variable.name;
            remember_committed_name(variable.name, symbol_name);
            current_local_names.insert_or_assign(symbol_id, symbol_name);
            context.local_symbol_names.insert_or_assign(symbol_id, symbol_name);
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
            auto type_id = variable.type.value();
            if (committed_variable != nullptr && committed_variable->type_state == core::FactState::present)
                type_id = committed_variable->type.value();
            if (const auto selected_type = effective_local_type_overrides.find(symbol_id);
                selected_type != effective_local_type_overrides.end())
                type_id = selected_type->second;
            else if (const auto direct_type_override = context.local_type_overrides.find(symbol_id);
                     direct_type_override != context.local_type_overrides.end())
                type_id = direct_type_override->second;
            auto local = object({{"id", symbol_id},
                                 {"name", symbol_name},
                                 {"typeId", type_id},
                                 {"displayType", context.type_name(type_id)},
                                 {"storage", std::move(storage_pieces)}});
            if (variable.first_use_address)
                local.object().emplace("firstUseAddress", address_string(*variable.first_use_address));
            artifact.high_pcode_local_variables.push_back(std::move(local));
            // Declaration-only arrays retain committed source types even when native storage resizing changes IDs.
            if (!type_id.empty() && committed_variable != nullptr &&
                committed_variable->type_state == core::FactState::present)
                effective_local_type_overrides.insert_or_assign(symbol_id, type_id);
            else if (const auto selected_type = context.local_type_overrides.find(symbol_id);
                     selected_type != context.local_type_overrides.end())
                effective_local_type_overrides.insert_or_assign(symbol_id, selected_type->second);
        }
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
        for (const auto& operation : result->pcode_provenance) {
            JsonValue::Array inputs;
            std::string display = operation.opcode;
            if (!operation.input_varnodes.empty())
                display += " ";
            for (std::size_t index = 0; index < operation.input_varnodes.size(); ++index) {
                if (index != 0)
                    display += ", ";
                const auto label = value_labels.find(operation.input_varnodes[index]);
                display +=
                    label == value_labels.end() ? high_pcode_value_id(operation.input_varnodes[index]) : label->second;
                inputs.emplace_back(high_pcode_value_id(operation.input_varnodes[index]));
            }
            if (operation.output_varnode) {
                const auto label = value_labels.find(*operation.output_varnode);
                display += " -> ";
                display += label == value_labels.end() ? high_pcode_value_id(*operation.output_varnode) : label->second;
            }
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
                {"id", high_pcode_operation_id(operation.sequence)},
                {"opcode", operation.opcode},
                {"opcodeValue", static_cast<std::int64_t>(operation.opcode_value)},
                {"address", address_string(operation.address)},
                {"addressSpace", operation.address_space},
                {"category", high_pcode_operation_category(operation.opcode)},
                {"inputs", std::move(inputs)},
                {"output",
                 operation.output_varnode ? JsonValue{high_pcode_value_id(*operation.output_varnode)} : JsonValue{}},
                {"display", std::move(display)},
                {"clangNodeIds", std::move(clang_nodes)},
                {"parentBlock",
                 operation.parent_block ? JsonValue{static_cast<std::int64_t>(*operation.parent_block)} : JsonValue{}},
                {"phiInputs", std::move(phi_inputs)},
            }));
        }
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
        if (artifact.source.empty())
            throw RpcError{-32001, "Decompiler returned empty C source for " + function.key.entity.value()};
        for (auto rename = function_variable_rename_range.first;
             rename != function_variable_rename_range.second; ++rename)
            artifact.source = replace_identifier(std::move(artifact.source), rename->second.first, rename->second.second);
        // Durable edits rebuild native C from the decoder, so reapply only uniquely mapped committed renames.
        for (const auto& [native_name, selected_name] : committed_name_corrections)
            artifact.source = replace_identifier(std::move(artifact.source), native_name, selected_name);
        for (const auto& [global_id, rename] : context.global_renames) {
            static_cast<void>(global_id);
            artifact.source = replace_identifier(std::move(artifact.source), rename.first, rename.second);
        }
        if (const auto rename = context.function_renames.find(function.key.entity.value());
            rename != context.function_renames.end())
            artifact.source =
                replace_identifier(std::move(artifact.source), rename->second.first, rename->second.second);

        // Native C rendering still owns local declaration types, so apply the selected source type to its full
        // declarator after native rendering while retaining the variable's initializer and stable identity.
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
            const auto type_resolver = [&context](std::string_view requested_id)
                -> std::optional<core::DataTypeDescriptor> {
                const auto* type = type_descriptor(context, requested_id);
                return type == nullptr ? std::nullopt : std::optional{*type};
            };
            const auto declaration = TypeRendering::source_declaration(type_id, *local_name, type_resolver);
            const auto function_rename = context.function_renames.find(function.key.entity.value());
            const auto& effective_function_name = function_rename == context.function_renames.end()
                                                      ? function.name
                                                      : function_rename->second.second;
            if (!replace_local_declaration(artifact.source, effective_function_name, *local_name, declaration))
                throw RpcError{-32001, "Could not find the generated declaration for local symbol " + symbol_id};
        }

        // Name correction also applies without a recovered prototype, so the callback must see every native source.
        if (context.render_function_declaration) {
            const auto declaration = context.render_function_declaration(function, artifact.source, artifact.signature);
            const auto open_brace = artifact.source.find('{');
            if (!declaration.empty() && open_brace != std::string::npos) {
                auto declaration_end = open_brace;
                while (declaration_end != 0U &&
                       std::string_view{" \t\r\n"}.find(artifact.source[declaration_end - 1U]) !=
                           std::string_view::npos)
                    --declaration_end;
                const auto last_line_break = artifact.source.rfind('\n', declaration_end - 1U);
                auto declaration_start = last_line_break == std::string::npos ? 0U : last_line_break + 1U;
                // A wrapped prototype spans several nonempty lines; stop at comments or blank lines so warning notes
                // and future source annotations remain attached to the function rather than replaced as C syntax.
                while (declaration_start != 0U) {
                    const auto previous_line_end = declaration_start - 1U;
                    if (previous_line_end == 0U)
                        break;
                    const auto previous_line_break = artifact.source.rfind('\n', previous_line_end - 1U);
                    const auto previous_line_start =
                        previous_line_break == std::string::npos ? 0U : previous_line_break + 1U;
                    const auto previous_line = std::string_view{artifact.source}.substr(
                        previous_line_start, previous_line_end - previous_line_start);
                    const auto first = previous_line.find_first_not_of(" \t\r");
                    if (first == std::string_view::npos || previous_line.substr(first).starts_with("//") ||
                        previous_line.substr(first).starts_with("/*") || previous_line.substr(first).starts_with("*"))
                        break;
                    declaration_start = previous_line_start;
                }
                const auto declarations_match = [](std::string_view original, std::string_view rendered) {
                    std::size_t original_offset{};
                    std::size_t rendered_offset{};
                    const auto identifier = [](char value) {
                        const auto character = static_cast<unsigned char>(value);
                        return std::isalnum(character) != 0 || value == '_';
                    };
                    while (true) {
                        while (original_offset < original.size() &&
                               std::isspace(static_cast<unsigned char>(original[original_offset])))
                            ++original_offset;
                        while (rendered_offset < rendered.size() &&
                               std::isspace(static_cast<unsigned char>(rendered[rendered_offset])))
                            ++rendered_offset;
                        if (original_offset == original.size() || rendered_offset == rendered.size())
                            return original_offset == original.size() && rendered_offset == rendered.size();
                        const bool original_identifier = identifier(original[original_offset]);
                        const bool rendered_identifier = identifier(rendered[rendered_offset]);
                        if (original_identifier != rendered_identifier)
                            return false;
                        if (!original_identifier) {
                            if (original[original_offset++] != rendered[rendered_offset++])
                                return false;
                            continue;
                        }
                        const auto original_start = original_offset;
                        const auto rendered_start = rendered_offset;
                        while (original_offset < original.size() && identifier(original[original_offset]))
                            ++original_offset;
                        while (rendered_offset < rendered.size() && identifier(rendered[rendered_offset]))
                            ++rendered_offset;
                        if (original.substr(original_start, original_offset - original_start) !=
                            rendered.substr(rendered_start, rendered_offset - rendered_start))
                            return false;
                    }
                };
                const auto original_declaration = std::string_view{artifact.source}.substr(
                    declaration_start, declaration_end - declaration_start);
                // Avoid reflowing valid native prototypes when canonical rendering differs only in whitespace.
                if (declaration_end > declaration_start && !declarations_match(original_declaration, declaration))
                    artifact.source.replace(declaration_start, declaration_end - declaration_start, declaration);
            }
        }

        std::map<std::string, GeneratedGlobalSymbol> globals;
        std::map<std::uint64_t, std::string> global_names_by_markup;
        for (const auto& node : result->markup_nodes) {
            if (!node.varnode_ref)
                continue;
            const auto varnode = std::ranges::find_if(result->varnode_provenance, [&](const auto& candidate) {
                return candidate.create_index == *node.varnode_ref;
            });
            if (varnode == result->varnode_provenance.end() || varnode->space != "ram" ||
                varnode->high_variable_name.empty())
                continue;
            const auto* data_symbol = typed_global_symbol_for(context, varnode->space, varnode->offset);
            const auto global_offset = data_symbol && data_symbol->address
                                           ? data_symbol->address->offset
                                           : varnode->offset;
            const auto* named_global_symbol = named_global_symbol_for(context, varnode->space, global_offset);
            const auto id = global_symbol_id(varnode->space, global_offset);
            const auto rename = context.global_renames.find(id);
            const auto name = rename != context.global_renames.end()
                                  ? rename->second.second
                                  : data_symbol != nullptr ? data_symbol->name
                                  : named_global_symbol != nullptr ? named_global_symbol->name
                                                                   : varnode->high_variable_name;
            const auto namespace_name = data_symbol != nullptr ? data_symbol->namespace_name
                                        : named_global_symbol != nullptr ? named_global_symbol->namespace_name
                                                                         : std::string{};
            const auto source_symbol_id = data_symbol != nullptr && data_symbol->data_type
                                               ? data_symbol->id.value()
                                               : id;
            global_names_by_markup.insert_or_assign(
                node.id, TypeRendering::source_global_qualified_name(name, namespace_name, source_symbol_id));
            std::string type_id;
            // Exact data objects win; otherwise a containing typed PDB symbol supplies the aggregate extent.
            const auto* data_object = data_object_for(context, varnode->space, varnode->offset);
            if (data_object != nullptr)
                type_id = data_object->type.value();
            else if (data_symbol != nullptr && data_symbol->data_type)
                type_id = data_symbol->data_type->value();
            if (const auto override = context.global_type_overrides.find(id);
                override != context.global_type_overrides.end())
                type_id = override->second;
            const auto* declared_type = type_descriptor(context, type_id);
            const auto global_size = declared_type != nullptr && declared_type->size != 0U
                                         ? declared_type->size
                                         : varnode->size;
            globals.try_emplace(id, GeneratedGlobalSymbol{id, name, std::move(type_id), varnode->space, global_offset,
                                                          global_size, namespace_name});
        }
        for (auto& [unused, global] : globals) {
            static_cast<void>(unused);
            artifact.globals.push_back(std::move(global));
        }

        // Invalid or namespaced global references need the same emitted spelling as their header declaration.
        for (const auto& node : result->markup_nodes) {
            if (!node.varnode_ref)
                continue;
            const auto rendered_name = global_names_by_markup.find(node.id);
            if (rendered_name == global_names_by_markup.end() || rendered_name->second == node.content)
                continue;
            artifact.source = replace_identifier(std::move(artifact.source), node.content, rendered_name->second);
        }

        // Only transformed names require a source rewrite; valid native identifiers keep the existing fast path.
        const auto sanitize_emitted_name = [&](std::string_view name) {
            const auto emitted_name = TypeRendering::source_identifier(name);
            if (emitted_name != name)
                artifact.source = replace_identifier(std::move(artifact.source), name, emitted_name);
        };
        const auto sanitize_function_name = [&](std::string_view name) {
            const auto emitted_name = TypeRendering::source_function_identifier(name);
            if (emitted_name != name)
                artifact.source = replace_identifier(std::move(artifact.source), name, emitted_name);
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
        const bool has_scoped_msvc_global = sanitize_scoped_msvc_global_names(artifact.source);

        // The own declaration header carries the function's type dependencies.
        // Add only directly called function headers to avoid duplicate type includes.
        const auto callees = context.called_functions(function);
        const auto own_header = context.function_source_relative_path(function, ".h").generic_string();
        std::string includes = "#include \"" + own_header + "\"\n";
        std::set<std::string> included_headers{own_header};
        for (const auto* callee : callees) {
            const auto callee_header = context.function_source_relative_path(*callee, ".h");
            const auto include_path = callee_header.generic_string();
            if (included_headers.insert(include_path).second)
                includes += "#include \"" + include_path + "\"\n";
        }
        if ((!artifact.globals.empty() || has_scoped_msvc_global) &&
            included_headers.insert("globals/default.h").second)
            includes += "#include \"globals/default.h\"\n";
        std::string global_reference_declarations;
        std::set<std::string> global_type_headers;
        for (const auto& global : artifact.globals)
            if (global.type_id.empty())
                global_reference_declarations +=
                    render_global_reference_declaration(global, context, global_type_headers);
        if (!global_reference_declarations.empty()) {
            includes += "#include <cstdint>\n";
            for (const auto& path : global_type_headers)
                if (included_headers.insert(path).second)
                    includes += "#include \"" + path + "\"\n";
            includes += global_reference_declarations;
        }
        includes.push_back('\n');
        // Function definitions are emitted in the same sanitized namespace blocks as their headers.
        const auto qualified_function_name = source_qualified_function_name(function);
        const auto function_namespace_separator = qualified_function_name.rfind("::");
        const auto function_namespace = function_namespace_separator == std::string::npos
                                            ? std::string{}
                                            : qualified_function_name.substr(0U, function_namespace_separator);
        const auto namespace_open = open_source_namespace(function_namespace);
        const auto namespace_close = close_source_namespace(function_namespace);
        // Markup belongs to the C body; header paths and generated namespace wrappers precede its source ranges.
        const auto source_body_offset = includes.size() + namespace_open.size();
        artifact.source = includes + namespace_open + artifact.source + namespace_close;
        // Preserve the canonical namespace on direct calls whose decompiler spelling omits it. Ghidra can emit
        // constructor calls such as `Asset::Asset` even when the projected callee belongs to `engine::Asset`.
        // Qualify only calls resolved to a canonical callee; unresolved and indirect calls keep native spelling.
        const auto function_body_open = artifact.source.find('{', source_body_offset);
        if (function_body_open != std::string::npos)
            for (const auto* callee : callees)
                if (callee != nullptr && source_qualified_function_name(*callee) != callee->name)
                    qualify_namespaced_calls(artifact.source, function_body_open + 1U, *callee);
        auto function_declaration_search_start = source_body_offset;
        if (artifact.signature) {
            const auto comments = function_comment_text(*artifact.signature);
            if (!comments.empty()) {
                const auto declaration_offset = artifact.source.find_first_not_of(" \t\r\n", source_body_offset);
                if (declaration_offset != std::string::npos) {
                    const auto line_start = artifact.source.rfind('\n', declaration_offset);
                    const auto insertion = line_start == std::string::npos ? source_body_offset : line_start + 1U;
                    artifact.source.insert(insertion, comments);
                    function_declaration_search_start = insertion + comments.size();
                }
            }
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
        std::map<std::string, std::pair<std::size_t, std::size_t>> token_ranges;
        std::map<std::uint64_t, std::pair<std::size_t, std::size_t>> node_ranges;
        std::map<std::uint64_t, std::pair<std::size_t, std::size_t>> source_anchor_ranges;
        std::size_t search_cursor = function_declaration_search_start;
        std::size_t statement_search_cursor = function_declaration_search_start;
        for (const auto& node : result->markup_nodes) {
            if (node.content.empty())
                continue;
            auto effective_content = node.content;
            const core::FunctionSnapshot* mapped_callee{};
            if (node.element == "funcname") {
                const auto callee = std::ranges::find_if(callees, [&](const auto* candidate) {
                    return candidate != nullptr && function_name_matches(node.content, *candidate, context);
                });
                if (callee != callees.end())
                    mapped_callee = *callee;
            }
            for (auto rename = function_variable_rename_range.first;
                 rename != function_variable_rename_range.second; ++rename)
                effective_content = replace_identifier(std::move(effective_content), rename->second.first,
                                                       rename->second.second);
            for (const auto& [global_id, rename] : context.global_renames) {
                static_cast<void>(global_id);
                effective_content = replace_identifier(std::move(effective_content), rename.first, rename.second);
            }
            if (const auto rename = context.function_renames.find(function.key.entity.value());
                rename != context.function_renames.end())
                effective_content =
                    replace_identifier(std::move(effective_content), rename->second.first, rename->second.second);
            if (mapped_callee != nullptr) {
                const auto qualified_name = source_qualified_function_name(*mapped_callee);
                if (artifact.source.find(qualified_name, search_cursor) != std::string::npos)
                    effective_content = qualified_name;
                else
                    effective_content = TypeRendering::source_function_identifier(mapped_callee->name);
            } else if (node.varnode_ref) {
                if (const auto rendered_name = global_names_by_markup.find(node.id);
                    rendered_name != global_names_by_markup.end())
                    effective_content = rendered_name->second;
            } else if (node.element == "var") {
                effective_content = TypeRendering::source_identifier(effective_content);
            }
            if (effective_content.find("::`") != std::string::npos)
                static_cast<void>(sanitize_scoped_msvc_global_names(effective_content));

            // Keep a separate source range for each native Clang statement. Debug-only instruction coverage uses
            // this range, while semantic instruction mappings below continue to use their original token origins.
            if (node.statement_id) {
                auto statement_start = artifact.source.find(effective_content, statement_search_cursor);
                if (statement_start == std::string::npos)
                    statement_start = artifact.source.find(effective_content, function_declaration_search_start);
                if (statement_start != std::string::npos) {
                    const auto statement_end = statement_start + effective_content.size();
                    statement_search_cursor = statement_end;
                    auto [range, inserted] =
                        source_anchor_ranges.try_emplace(*node.statement_id, std::pair{statement_start, statement_end});
                    if (!inserted) {
                        range->second.first = std::min(range->second.first, statement_start);
                        range->second.second = std::max(range->second.second, statement_end);
                    }
                }
            }
            if (node.originating_addresses.empty())
                continue;
            auto start = artifact.source.find(effective_content, search_cursor);
            if (start == std::string::npos)
                start = artifact.source.find(effective_content, function_declaration_search_start);
            if (start == std::string::npos)
                continue;
            const auto end = start + effective_content.size();
            search_cursor = end;
            node_ranges[node.id] = {start, end};
            for (const auto address : node.originating_addresses) {
                auto& range = token_ranges[address_string(address)];
                // A native address may occur in both a parent expression and a nested statement. Keep its most
                // specific exact markup span; unioning every occurrence invents a multi-line owner and can route a
                // statement breakpoint to a neighboring condition. Equal spans retain the first source occurrence.
                if (range.second == 0 || end - start < range.second - range.first)
                    range = {start, end};
            }
        }
        // Emit selectable tokens and statement anchors so the editor can resolve both variable tokens
        // and multi-token expressions without duplicating the entire markup tree in source maps.
        for (const auto& node : result->markup_nodes) {
            if (!node.selectable && !node.varnode_ref && !node.primary_operation_ref && node.element != "statement")
                continue;
            const auto range = node_ranges.find(node.id);
            if (range == node_ranges.end())
                continue;
            JsonValue::Array operation_ids;
            if (!node.primary_operation_ref && !node.varnode_ref)
                for (const auto sequence : node.operation_refs)
                    operation_ids.emplace_back(high_pcode_operation_id(sequence));
            JsonValue::Object mapping{{"id", static_cast<std::int64_t>(node.id)},
                                      {"element", node.element},
                                      {"range", range_for(range->second.first, range->second.second)},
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
        const auto function_markup =
            std::ranges::find_if(result->markup_nodes, [](const auto& node) { return node.element == "function"; });
        if (function_markup != result->markup_nodes.end()) {
            auto declaration_end = artifact.source.find('\n', function_declaration_search_start);
            if (declaration_end == std::string::npos)
                declaration_end = artifact.source.size();
            if (declaration_end > function_declaration_search_start)
                source_anchor_ranges.try_emplace(function_markup->id,
                                                 std::pair{function_declaration_search_start, declaration_end});
        }
        std::map<std::uint64_t, std::uint64_t> operation_addresses;
        for (const auto& operation : result->pcode_provenance)
            operation_addresses.emplace(operation.sequence, operation.address);
        /// Retains the exact markup owner and parent needed to widen conditional branch mappings to their predicate.
        struct ExactOperationRange final {
            /// Highest P-code operation sequence retained for this native instruction.
            std::uint64_t operation_sequence{};
            /// Exact generated-source token range owning that operation.
            std::pair<std::size_t, std::size_t> source_range;
            /// Parent expression node whose sibling tokens make up the complete condition.
            std::optional<std::uint64_t> parent_id;
        };
        std::map<std::string, ExactOperationRange> exact_markup_operation_ranges;
        for (const auto& node : result->markup_nodes) {
            if (!node.primary_operation_ref)
                continue;
            const auto operation = operation_addresses.find(*node.primary_operation_ref);
            const auto exact_source_range = node_ranges.find(node.id);
            const auto source_anchor = node.statement_id ? source_anchor_ranges.find(*node.statement_id)
                                                         : source_anchor_ranges.end();
            // Prefer exact markup tokens so branch instructions stay on their conditional line instead of bleeding into a
            // body statement; predicate sibling ranges are reunited below when selection needs the whole condition.
            if (operation == operation_addresses.end() ||
                (exact_source_range == node_ranges.end() && source_anchor == source_anchor_ranges.end()))
                continue;
            const auto& source_range = exact_source_range != node_ranges.end() ? exact_source_range->second
                                                                               : source_anchor->second;
            // The primary Clang op reference distinguishes this node from sibling operations in its statement-wide
            // origin set. When one machine instruction lowers to several such operations, retain the final operation;
            // if the same operation appears in repeated source text, try_emplace preserves its first token occurrence.
            auto [candidate, inserted] = exact_markup_operation_ranges.try_emplace(
                address_string(operation->second),
                ExactOperationRange{*node.primary_operation_ref, source_range, node.parent_id});
            if (!inserted && *node.primary_operation_ref > candidate->second.operation_sequence)
                candidate->second = ExactOperationRange{*node.primary_operation_ref, source_range, node.parent_id};
        }
        std::map<std::string, std::pair<std::size_t, std::size_t>> debug_statement_ranges;
        for (const auto& mapping : result->debug_instruction_mappings) {
            // Coverage-only anchors exist for stepping and must not replace semantic instruction owners.
            if (mapping.kind == core::DecompilationDebugMappingKind::coverage)
                continue;
            const auto source_anchor = source_anchor_ranges.find(mapping.source_anchor_id);
            if (source_anchor == source_anchor_ranges.end())
                continue;
            // A single instruction-to-statement anchor resolves overlaps that token provenance cannot disambiguate:
            // native Clang may attach every operation in a statement to each token, including tokens in neighbors.
            debug_statement_ranges.emplace(address_string(mapping.address), source_anchor->second);
        }
        std::set<std::string> mapped_addresses;
        std::set<std::string> mapped_source_addresses;
        for (const auto& provenance : result->instruction_provenance) {
            const auto address = address_string(provenance.address);
            mapped_addresses.insert(address);
            const auto token = token_ranges.find(address);
            const auto exact_operation = exact_markup_operation_ranges.find(address);
            const auto debug_statement = debug_statement_ranges.find(address);
            if (token == token_ranges.end() && exact_operation == exact_markup_operation_ranges.end() &&
                debug_statement == debug_statement_ranges.end())
                continue;
            JsonValue::Array addresses{JsonValue{address}};
            mapped_source_addresses.insert(address);
            const auto preceding_condition_address =
                context.preceding_branch_condition_address(function, provenance.address);
            // ReCode's Clang branch token is attached to the conditional jump,
            // while x86 emits the comparison immediately before it. Carry that
            // neighboring CMP/TEST address into the complete predicate range so selecting its operands maps the branch.
            if (preceding_condition_address) {
                if (!std::ranges::any_of(addresses,
                                         [&](const auto& value) { return value.string() == *preceding_condition_address; }))
                    addresses.emplace_back(*preceding_condition_address);
                mapped_source_addresses.insert(*preceding_condition_address);
            }
            // Prefer the statement containing this node's exact operation reference. Debugger statement anchors
            // repair instructions with no direct markup op, while token spans remain the compatibility fallback.
            auto range = token == token_ranges.end() ? std::pair<std::size_t, std::size_t>{} : token->second;
            if (debug_statement != debug_statement_ranges.end())
                range = debug_statement->second;
            if (exact_operation != exact_markup_operation_ranges.end()) {
                range = exact_operation->second.source_range;
                // A return-value operation can originate at only its literal token, but reverse navigation should
                // select the complete return statement. The debugger anchor provides that statement span without
                // widening ordinary expressions or merging instructions from nested statements.
                if (debug_statement != debug_statement_ranges.end()) {
                    const auto statement_source = std::string_view{artifact.source}.substr(
                        debug_statement->second.first, debug_statement->second.second - debug_statement->second.first);
                    const bool return_keyword_ends_statement_or_expression =
                        statement_source.size() == std::string_view{"return"}.size() ||
                        (statement_source.size() > std::string_view{"return"}.size() &&
                         (statement_source[std::string_view{"return"}.size()] == ' ' ||
                          statement_source[std::string_view{"return"}.size()] == '\t' ||
                          statement_source[std::string_view{"return"}.size()] == '\r' ||
                          statement_source[std::string_view{"return"}.size()] == '\n' ||
                          statement_source[std::string_view{"return"}.size()] == '(' ||
                          statement_source[std::string_view{"return"}.size()] == ';'));
                    if (statement_source.starts_with("return") && return_keyword_ends_statement_or_expression)
                        range = debug_statement->second;
                }
                // Conditional operators and operands are sibling Clang tokens; their union makes the visible predicate
                // selectable without assigning body statements to the branch instruction.
                if (preceding_condition_address && exact_operation->second.parent_id) {
                    for (const auto& sibling : result->markup_nodes) {
                        if (sibling.parent_id != exact_operation->second.parent_id)
                            continue;
                        const auto sibling_range = node_ranges.find(sibling.id);
                        if (sibling_range == node_ranges.end())
                            continue;
                        range.first = std::min(range.first, sibling_range->second.first);
                        range.second = std::max(range.second, sibling_range->second.second);
                    }
                }
            }
            artifact.instruction_mappings.push_back(object({
                {"range", range_for(range.first, range.second)},
                {"functionId", function.key.entity.value()},
                {"addresses", std::move(addresses)},
            }));
        }
        for (const auto& mapping : result->debug_instruction_mappings) {
            const auto source_anchor = source_anchor_ranges.find(mapping.source_anchor_id);
            if (source_anchor == source_anchor_ranges.end())
                continue;
            const auto address = address_string(mapping.address);
            const auto range = range_for(source_anchor->second.first, source_anchor->second.second);
            if (mapping.kind == core::DecompilationDebugMappingKind::coverage) {
                if (!mapped_source_addresses.contains(address))
                    artifact.instruction_coverage_mappings.push_back(
                        object({{"range", range}, {"functionId", function.key.entity.value()}, {"address", address}}));
                continue;
            }
            if (mapped_source_addresses.insert(address).second) {
                // Preserve a statement-level mapping if this instruction was absent from the native provenance index.
                artifact.instruction_mappings.push_back(object({{"range", range},
                                                                {"functionId", function.key.entity.value()},
                                                                {"addresses", JsonValue::Array{address}}}));
            }
        }
        if (artifact.instruction_mappings.empty() && !mapped_addresses.empty() &&
            result->debug_instruction_mappings.empty()) {
            const auto last_line = static_cast<std::uint32_t>(line_starts.size() - 1);
            artifact.instruction_mappings.push_back(object({
                {"range", source_range(0, 0, last_line + 1, 0)},
                {"functionId", function.key.entity.value()},
                {"addresses",
                 [&mapped_addresses] {
                     JsonValue::Array values;
                     for (const auto& address : mapped_addresses)
                         values.emplace_back(address);
                     return values;
                 }()},
            }));
        }
        const auto emitted_function_name = TypeRendering::source_function_identifier(function.name);
        const auto function_name_offset = artifact.source.find(emitted_function_name, function_declaration_search_start);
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
            const auto callee = std::ranges::find_if(callees, [&](const auto* candidate) {
                return candidate != nullptr && function_name_matches(node.content, *candidate, context);
            });
            if (callee == callees.end())
                continue;
            const auto name = source_qualified_function_name(**callee);
            artifact.entries.push_back(object({{"range", range_for(range->second.first, range->second.second)},
                                               {"entityType", "function"},
                                               {"entityId", (*callee)->key.entity.value()},
                                               {"name", name}}));
        }
        // Some decompiler providers omit `funcname` markup for a direct call
        // even though the generated source and include graph identify it.
        // Recover those call entries from the rendered body so F12 remains
        // deterministic for every address-derived FUN_* token.
        const auto body_start = artifact.source.find('{', function_name_offset);
        /// Recognizes a C++ identifier boundary when recovering omitted call markup.
        const auto is_identifier_character = [](char value) {
            return std::isalnum(static_cast<unsigned char>(value)) || value == '_';
        };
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
            for (const auto* callee : callees) {
                if (callee == nullptr)
                    continue;
                auto candidate_names = function_call_spellings(*callee, context);
                for (const auto& candidate_name : candidate_names) {
                    if (candidate_name.empty())
                        continue;
                    std::size_t search = body_start;
                    while ((search = artifact.source.find(candidate_name, search)) != std::string::npos) {
                        const auto end = search + candidate_name.size();
                        const bool bounded =
                            (search == 0 || !is_identifier_character(artifact.source[search - 1])) &&
                            (end == artifact.source.size() || !is_identifier_character(artifact.source[end]));
                        if (bounded && !has_function_entry(search, end, callee->key.entity.value()))
                            artifact.entries.push_back(object({
                                {"range", range_for(search, end)},
                                {"entityType", "function"},
                                {"entityId", callee->key.entity.value()},
                                {"name", candidate_name},
                            }));
                        search = end;
                    }
                }
            }
        }

        // Maps decompiler field tokens in function bodies to their stable type-field IDs so
        // native context actions can rename or retype `object->field` occurrences directly.
        const auto type_descriptors = context.data_types;
        /// Resolves a field token through pointer, array, or typedef wrappers to its owning aggregate.
        const auto find_field_in_type = [&](std::string root_type_id, std::string_view field_name,
                                            std::optional<std::int64_t> field_offset)
            -> std::optional<std::tuple<std::string, std::string, std::string, std::string>> {
            std::set<std::string> visited;
            while (!root_type_id.empty() && visited.insert(root_type_id).second) {
                const auto* type = type_descriptor(context, root_type_id);
                if (type == nullptr)
                    return std::nullopt;
                if (type->kind == core::DataTypeKind::structure || type->kind == core::DataTypeKind::union_type) {
                    const auto field = std::ranges::find_if(type->fields, [&](const auto& candidate) {
                        return candidate.name == field_name &&
                               (!field_offset || candidate.offset == static_cast<std::uint32_t>(*field_offset));
                    });
                    if (field != type->fields.end())
                        return std::tuple{type->id, field->id, field->name, field->type_id};
                    return std::nullopt;
                }
                if (type->kind != core::DataTypeKind::pointer && type->kind != core::DataTypeKind::array &&
                    type->kind != core::DataTypeKind::typedef_type)
                    return std::nullopt;
                root_type_id = type->element_type;
            }
            return std::nullopt;
        };
        /// Indexes markup nodes by stable ID so field ownership can walk parent links efficiently.
        const auto node_by_id = [&] {
            std::map<std::uint64_t, const core::DecompilationMarkupNode*> result_nodes;
            for (const auto& node : result->markup_nodes)
                result_nodes.emplace(node.id, &node);
            return result_nodes;
        }();
        /// Walks markup parents to find the parameter or local variable type that owns a field access.
        const auto variable_type_for_node =
            [&](const core::DecompilationMarkupNode& field_node) -> std::optional<std::string> {
            const core::DecompilationMarkupNode* current = &field_node;
            while (current != nullptr) {
                if (current->varnode_ref) {
                    const auto provenance =
                        std::ranges::find_if(result->varnode_provenance, [&](const auto& candidate) {
                            return candidate.create_index == *current->varnode_ref;
                        });
                    if (provenance != result->varnode_provenance.end()) {
                        if (function.signature) {
                            const auto parameter =
                                std::ranges::find_if(function.signature->parameters, [&](const auto& candidate) {
                                    return candidate.name == provenance->high_variable_name;
                                });
                            if (parameter != function.signature->parameters.end())
                                return parameter->type.value();
                        }
                        const auto symbol_id = provenance->stable_symbol_identity.empty()
                                                   ? function.key.entity.value() + ".local." +
                                                         std::to_string(provenance->create_index)
                                                   : local_symbol_id(function, provenance->stable_symbol_identity);
                        if (const auto selected_type = local_type_override_for(symbol_id, *provenance))
                            return selected_type;
                        if (const auto* committed = committed_local_for(symbol_id, *provenance);
                            committed != nullptr && committed->type_state == core::FactState::present)
                            return committed->type.value();
                        const auto variable = std::ranges::find_if(function.variables, [&](const auto& candidate) {
                            return !candidate.committed && candidate.name == provenance->high_variable_name;
                        });
                        if (variable != function.variables.end())
                            return variable->type.value();
                    }
                }
                if (!current->parent_id)
                    break;
                const auto parent = node_by_id.find(*current->parent_id);
                if (parent == node_by_id.end())
                    break;
                current = parent->second;
            }
            return std::nullopt;
        };
        std::set<std::pair<std::size_t, std::size_t>> mapped_field_ranges;
        for (const auto& node : result->markup_nodes) {
            if (node.element != "field" || node.content.empty())
                continue;
            const auto range = node_ranges.find(node.id);
            if (range == node_ranges.end())
                continue;
            auto field = variable_type_for_node(node).and_then(
                [&](const auto& type_id) { return find_field_in_type(type_id, node.content, node.field_offset); });
            if (!field) {
                for (const auto& type : type_descriptors) {
                    if (type.kind != core::DataTypeKind::structure && type.kind != core::DataTypeKind::union_type)
                        continue;
                    field = find_field_in_type(type.id, node.content, node.field_offset);
                    if (field)
                        break;
                }
            }
            if (!field)
                continue;
            const auto& [owner_type_id, field_id, field_name, field_type_id] = *field;
            mapped_field_ranges.insert(range->second);
            artifact.entries.push_back(object({{"range", range_for(range->second.first, range->second.second)},
                                               {"entityType", "field"},
                                               {"entityId", field_id},
                                               {"name", field_name},
                                               {"typeId", field_type_id},
                                               {"parentTypeId", owner_type_id},
                                               {"ownerTypeId", owner_type_id},
                                               {"fieldId", field_id}}));
        }
        // Native markup can omit field nodes for a named imported type even when the emitted C++ access is clear.
        // Recover direct variable member tokens from declared parameter/local types so those uses still carry the
        // stable imported field identity required by editor rename and type-change actions.
        // Resolve the visible variable spelling through the same stable IDs used by source rename operations.
        const auto variable_type_for_name = [&](std::string_view variable_name) -> std::optional<std::string> {
            if (artifact.signature) {
                for (std::size_t index = 0; index < artifact.signature->parameters.size(); ++index) {
                    const auto& parameter = artifact.signature->parameters[index];
                    const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
                    const auto rename = context.variable_renames.find(parameter_id);
                    const auto effective_name =
                        rename == context.variable_renames.end() ? parameter.name : rename->second.second;
                    if (parameter.name == variable_name || effective_name == variable_name)
                        return parameter.type.value();
                }
            }
            for (const auto& variable : function.variables) {
                const auto rename = context.variable_renames.find(variable.id.value());
                const auto effective_name =
                    rename == context.variable_renames.end() ? variable.name : rename->second.second;
                if (variable.name == variable_name || effective_name == variable_name)
                    return variable.type.value();
            }
            return std::nullopt;
        };
        const auto function_body_start = artifact.source.find('{', function_declaration_search_start);
        if (function_body_start != std::string::npos) {
            static const std::regex direct_member_access(
                R"(\b([A-Za-z_][A-Za-z0-9_]*)\s*(?:->|\.)\s*([A-Za-z_][A-Za-z0-9_]*)\b)");
            const auto body_offset = function_body_start + 1U;
            // Preserve offsets while blanking comments and literals so text that only describes an access cannot
            // acquire a semantic field identity.
            auto code_source = artifact.source;
            bool in_line_comment{};
            bool in_block_comment{};
            bool in_string{};
            bool in_character{};
            bool escaped{};
            for (std::size_t index = body_offset; index < code_source.size(); ++index) {
                const char current = code_source[index];
                const char next = index + 1U < code_source.size() ? code_source[index + 1U] : '\0';
                // Newlines terminate line comments and remain unmasked so all later offsets stay unchanged.
                if (in_line_comment) {
                    if (current == '\n')
                        in_line_comment = false;
                    else
                        code_source[index] = ' ';
                    continue;
                }
                // A block-comment close must be consumed as one delimiter before access matching resumes.
                if (in_block_comment) {
                    code_source[index] = ' ';
                    if (current == '*' && next == '/') {
                        code_source[index + 1U] = ' ';
                        ++index;
                        in_block_comment = false;
                    }
                    continue;
                }
                // Escaped quotes are content, not literal terminators, so they cannot expose fake member tokens.
                if (in_string || in_character) {
                    code_source[index] = ' ';
                    if (escaped) {
                        escaped = false;
                    } else if (current == '\\') {
                        escaped = true;
                    } else if ((in_string && current == '"') || (in_character && current == '\'')) {
                        in_string = false;
                        in_character = false;
                    }
                    continue;
                }
                // Enter comment and literal states only from ordinary code; their text is blanked in place.
                if (current == '/' && next == '/') {
                    code_source[index] = ' ';
                    code_source[index + 1U] = ' ';
                    ++index;
                    in_line_comment = true;
                } else if (current == '/' && next == '*') {
                    code_source[index] = ' ';
                    code_source[index + 1U] = ' ';
                    ++index;
                    in_block_comment = true;
                } else if (current == '"') {
                    code_source[index] = ' ';
                    in_string = true;
                } else if (current == '\'') {
                    code_source[index] = ' ';
                    in_character = true;
                }
            }
            for (std::sregex_iterator match(code_source.cbegin() + static_cast<std::ptrdiff_t>(body_offset),
                                            code_source.cend(), direct_member_access),
                 end;
                 match != end; ++match) {
                const auto variable_name = (*match)[1].str();
                const auto field_name = (*match)[2].str();
                const auto variable_type = variable_type_for_name(variable_name);
                if (!variable_type)
                    continue;
                const auto field = find_field_in_type(*variable_type, field_name, std::nullopt);
                if (!field)
                    continue;
                const auto field_start = body_offset + static_cast<std::size_t>((*match).position(2));
                const auto field_end = field_start + field_name.size();
                if (!mapped_field_ranges.insert({field_start, field_end}).second)
                    continue;
                const auto& [owner_type_id, field_id, resolved_field_name, field_type_id] = *field;
                artifact.entries.push_back(object({{"range", range_for(field_start, field_end)},
                                                   {"entityType", "field"},
                                                   {"entityId", field_id},
                                                   {"name", resolved_field_name},
                                                   {"typeId", field_type_id},
                                                   {"parentTypeId", owner_type_id},
                                                   {"ownerTypeId", owner_type_id},
                                                   {"fieldId", field_id}}));
            }
        }
        const auto parameter_open = function_name_offset == std::string::npos
                                        ? std::string::npos
                                        : artifact.source.find('(', function_name_offset + emitted_function_name.size());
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
        for (const auto& variable : function.variables) {
            const auto rename = context.variable_renames.find(variable.id.value());
            const auto effective_name = rename == context.variable_renames.end() ? variable.name : rename->second.second;
            const auto emitted_name = TypeRendering::source_identifier(effective_name);
            std::size_t variable_cursor = 0;
            while ((variable_cursor = artifact.source.find(emitted_name, variable_cursor)) != std::string::npos) {
                const auto end = variable_cursor + emitted_name.size();
                const auto left = variable_cursor == 0 ? '\0' : artifact.source[variable_cursor - 1];
                const auto right = end == artifact.source.size() ? '\0' : artifact.source[end];
                /// Defines the identifier-token boundary used to avoid matching a variable inside a longer name.
                const auto identifier_character = [](char character) {
                    return std::isalnum(static_cast<unsigned char>(character)) || character == '_';
                };
                if ((left == '\0' || !identifier_character(left)) && (right == '\0' || !identifier_character(right))) {
                    const auto is_parameter =
                        function.signature &&
                        std::ranges::any_of(function.signature->parameters,
                                            [&](const auto& parameter) { return parameter.name == variable.name; });
                    artifact.entries.push_back(object({
                        {"range", range_for(variable_cursor, end)},
                        {"entityType", is_parameter ? "parameter" : "local"},
                        {"entityId", variable.id.value()},
                        {"name", effective_name},
                    }));
                }
                variable_cursor = end;
            }
        }
        if (function.signature) {
            for (std::size_t index = 0; index < function.signature->parameters.size(); ++index) {
                const auto& parameter = function.signature->parameters[index];
                std::size_t parameter_cursor = 0;
                const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
                const auto rename = context.variable_renames.find(parameter_id);
                const auto effective_name = rename == context.variable_renames.end() ? parameter.name : rename->second.second;
                const auto emitted_name = TypeRendering::source_identifier(effective_name);
                while ((parameter_cursor = artifact.source.find(emitted_name, parameter_cursor)) !=
                       std::string::npos) {
                    const auto end = parameter_cursor + emitted_name.size();
                    artifact.entries.push_back(object({
                        {"range", range_for(parameter_cursor, end)},
                        {"entityType", "parameter"},
                        {"entityId", parameter_id},
                        {"name", effective_name},
                    }));
                    parameter_cursor = end;
                }
            }
        }
        for (const auto& node : result->markup_nodes) {
            if (!node.varnode_ref)
                continue;
            const auto varnode = std::ranges::find_if(result->varnode_provenance, [&](const auto& candidate) {
                return candidate.create_index == *node.varnode_ref;
            });
            if (varnode == result->varnode_provenance.end() || varnode->high_variable_name.empty())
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
                symbol_id = global_symbol_id(varnode->space, global_offset);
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
            const auto global_rename = global ? context.global_renames.find(symbol_id) : context.global_renames.end();
            const auto variable_rename =
                global ? context.variable_renames.end() : context.variable_renames.find(symbol_id);
            auto symbol_name = varnode->high_variable_name;
            if (global) {
                if (global_rename != context.global_renames.end())
                    symbol_name = global_rename->second.second;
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
        // Native markup commonly tags local uses but omits declaration tokens; give declarations the same editable
        // source-map identity so F2 and context actions work at the variable's first visible occurrence.
        const auto local_symbol_range = function_artifact_builder_detail::prefix_range(
            context.local_symbol_names, local_scope_prefix);
        for (auto local_symbol = local_symbol_range.first; local_symbol != local_symbol_range.second; ++local_symbol) {
            const auto& [symbol_id, symbol_name] = *local_symbol;
            const auto declaration = find_local_declaration_range(artifact.source, effective_function_name, symbol_name);
            if (!declaration)
                continue;
            const auto declaration_range = range_for(declaration->first, declaration->second);
            const auto already_mapped = std::ranges::any_of(artifact.entries, [&](const auto& entry) {
                if (entry.at("entityId").string() != symbol_id)
                    return false;
                const auto& existing_range = entry.at("range");
                return existing_range.at("startLine").integer() == declaration_range.at("startLine").integer() &&
                       existing_range.at("startCharacter").integer() ==
                           declaration_range.at("startCharacter").integer() &&
                       existing_range.at("endLine").integer() == declaration_range.at("endLine").integer() &&
                       existing_range.at("endCharacter").integer() ==
                           declaration_range.at("endCharacter").integer();
            });
            if (!already_mapped)
                artifact.entries.push_back(object({{"range", declaration_range},
                                                   {"entityType", "local"},
                                                   {"entityId", symbol_id},
                                                   {"name", symbol_name}}));
            const auto type_tokens =
                find_local_declaration_type_ranges(artifact.source, effective_function_name, symbol_name);
            if (type_tokens.empty())
                continue;
            // Keep the base type and each declarator suffix separately editable so changing one span preserves the
            // stable local identity and does not merge pointer binding with array dimensions.
            for (const auto& [type_begin, type_end] : type_tokens) {
                const auto type_range = range_for(type_begin, type_end);
                const bool type_already_mapped = std::ranges::any_of(artifact.entries, [&](const auto& entry) {
                    if (entry.at("entityId").string() != symbol_id || entry.find("editTarget") == nullptr ||
                        entry.at("editTarget").string() != "type")
                        return false;
                    const auto& existing_range = entry.at("range");
                    return existing_range.at("startLine").integer() == type_range.at("startLine").integer() &&
                           existing_range.at("startCharacter").integer() == type_range.at("startCharacter").integer() &&
                           existing_range.at("endLine").integer() == type_range.at("endLine").integer() &&
                           existing_range.at("endCharacter").integer() == type_range.at("endCharacter").integer();
                });
                if (type_already_mapped)
                    continue;
                auto type_entry = object({{"range", type_range},
                                          {"entityType", "local"},
                                          {"entityId", symbol_id},
                                          {"name", symbol_name},
                                          {"editTarget", "type"}})
                                      .object();
                if (const auto type = effective_local_type_overrides.find(symbol_id);
                    type != effective_local_type_overrides.end())
                    type_entry.emplace("typeId", type->second);
                else if (const auto variable = std::ranges::find_if(function.variables, [&](const auto& candidate) {
                             return candidate.name == symbol_name;
                         });
                         variable != function.variables.end())
                    type_entry.emplace("typeId", variable->type.value());
                artifact.entries.emplace_back(JsonValue{std::move(type_entry)});
            }
        }
        return artifact;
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
        if (context.find_typed_global_symbol)
            return context.find_typed_global_symbol(space, offset);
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

    /// Finds the exact identifier token for a local declaration inside one generated function body.
    /// @param source Generated C text that may contain the selected local declaration.
    /// @param function_name Function declaration name used to begin scanning inside its body.
    /// @param variable_name Current generated identifier for the local variable.
    /// @return The half-open byte range of the declaration name, or no value when no declaration is found.
    [[nodiscard]] static std::optional<std::pair<std::size_t, std::size_t>> find_local_declaration_range(
        std::string_view source, std::string_view function_name, std::string_view variable_name) {
        const auto emitted_function_name = TypeRendering::source_function_identifier(function_name);
        const auto function_name_offset = source.find(emitted_function_name);
        const auto body_open = function_name_offset == std::string::npos
                                   ? std::string::npos
                                   : source.find('{', function_name_offset + emitted_function_name.size());
        if (body_open == std::string::npos)
            return std::nullopt;
        const auto is_identifier_character = [](char character) {
            return std::isalnum(static_cast<unsigned char>(character)) || character == '_';
        };
        const auto forbidden_prefix = [](std::string_view prefix) {
            // Source maps may contain only use-site tokens, so recognize declarations in generated text while
            // excluding statement keywords whose operands can look like a typed declarator.
            constexpr std::array<std::string_view, 8> statements{
                "return", "if", "else", "for", "while", "switch", "case", "goto"};
            return std::ranges::any_of(statements, [&](std::string_view keyword) {
                return prefix == keyword ||
                       (prefix.starts_with(keyword) && prefix.size() > keyword.size() &&
                        (prefix[keyword.size()] == ' ' || prefix[keyword.size()] == '\t' ||
                         prefix[keyword.size()] == '('));
            });
        };
        std::size_t cursor = body_open + 1;
        while ((cursor = source.find(variable_name, cursor)) != std::string_view::npos) {
            const auto end = cursor + variable_name.size();
            const bool left_boundary = cursor == 0 || !is_identifier_character(source[cursor - 1]);
            const bool right_boundary = end == source.size() || !is_identifier_character(source[end]);
            if (!left_boundary || !right_boundary) {
                cursor = end;
                continue;
            }
            const auto line_start = source.rfind('\n', cursor);
            const auto prefix_start = line_start == std::string::npos ? body_open + 1 : line_start + 1;
            const auto prefix_end = source.find_last_not_of(" \t\r", cursor - 1);
            if (prefix_end == std::string::npos || prefix_end < prefix_start) {
                cursor = end;
                continue;
            }
            const auto prefix = std::string_view{source}.substr(prefix_start, prefix_end - prefix_start + 1);
            const auto first_nonspace = prefix.find_first_not_of(" \t");
            const auto declaration_prefix =
                first_nonspace == std::string_view::npos ? std::string_view{} : prefix.substr(first_nonspace);
            const auto declarator_suffix = find_local_declarator_suffix_range(source, end);
            const auto declarator_end = source.find_first_not_of(
                " \t\r", declarator_suffix ? declarator_suffix->second : end);
            if (declaration_prefix.empty() || forbidden_prefix(declaration_prefix) ||
                declarator_end == std::string_view::npos ||
                (source[declarator_end] != ';' && source[declarator_end] != '=')) {
                cursor = end;
                continue;
            }
            return std::pair{cursor, end};
        }
        return std::nullopt;
    }

    /// Finds the balanced array or pointer-to-array suffix after a local identifier.
    /// @param source Generated C text containing one possible local declarator.
    /// @param variable_end Byte offset immediately after the local identifier.
    /// @return Half-open suffix range, including every dimension and closing pointer grouping, or no value when absent.
    [[nodiscard]] static std::optional<std::pair<std::size_t, std::size_t>> find_local_declarator_suffix_range(
        std::string_view source, std::size_t variable_end) {
        auto cursor = source.find_first_not_of(" \t\r", variable_end);
        if (cursor == std::string_view::npos)
            return std::nullopt;
        const auto suffix_begin = cursor;
        bool consumed_suffix = false;
        while (cursor < source.size()) {
            if (source[cursor] == '[') {
                // Balance nested bracket expressions before scanning the next dimension; stopping at one close
                // bracket leaves multidimensional declarations only partially mapped or replaced.
                consumed_suffix = true;
                std::size_t bracket_depth = 0U;
                do {
                    if (source[cursor] == '[')
                        ++bracket_depth;
                    else if (source[cursor] == ']')
                        --bracket_depth;
                    ++cursor;
                } while (cursor < source.size() && bracket_depth != 0U);
                if (bracket_depth != 0U)
                    return std::nullopt;
            } else if (source[cursor] == ')') {
                // Pointer-to-array declarators close their grouping after the identifier and before dimensions.
                consumed_suffix = true;
                ++cursor;
            } else {
                break;
            }
            const auto next = source.find_first_not_of(" \t\r", cursor);
            cursor = next == std::string_view::npos ? source.size() : next;
        }
        if (!consumed_suffix)
            return std::nullopt;
        return std::pair{suffix_begin, cursor};
    }

    /// Finds every declaration range that contributes to a local's type, including its trailing array dimensions.
    /// @param source Generated C text containing the selected local declaration.
    /// @param function_name Function declaration name used to begin scanning inside its body.
    /// @param variable_name Current generated identifier for the local variable.
    /// @return Half-open ranges for leading type/pointer tokens and the trailing array suffix; empty when unrecognized.
    [[nodiscard]] static std::vector<std::pair<std::size_t, std::size_t>> find_local_declaration_type_ranges(
        std::string_view source, std::string_view function_name, std::string_view variable_name) {
        const auto variable_range = find_local_declaration_range(source, function_name, variable_name);
        if (!variable_range || variable_range->first == 0U)
            return {};
        const auto line_start = source.rfind('\n', variable_range->first);
        const auto line_begin = line_start == std::string_view::npos ? 0U : line_start + 1U;
        const auto type_begin = source.find_first_not_of(" \t\r", line_begin);
        const auto type_end = source.find_last_not_of(" \t\r", variable_range->first - 1U);
        if (type_begin == std::string_view::npos || type_begin >= variable_range->first ||
            type_end == std::string_view::npos || type_end < type_begin)
            return {};
        std::vector<std::pair<std::size_t, std::size_t>> ranges{{type_begin, type_end + 1U}};
        if (const auto suffix = find_local_declarator_suffix_range(source, variable_range->second))
            ranges.push_back(*suffix);
        return ranges;
    }

    /// Replaces a local's type and declarator while retaining its initializer and surrounding indentation.
    /// @param source Generated C text containing the selected local declaration.
    /// @param function_name Function declaration name used to begin scanning inside its body.
    /// @param variable_name Current generated identifier for the local variable.
    /// @param declaration Complete source-language type declaration rendered with the selected variable name.
    /// @return True if a declaration was found and rewritten; false when the source has no matching declaration.
    [[nodiscard]] static bool replace_local_declaration(std::string& source, std::string_view function_name,
                                                        std::string_view variable_name,
                                                        std::string_view declaration) {
        const auto variable_range = find_local_declaration_range(source, function_name, variable_name);
        if (!variable_range)
            return false;
        const auto line_start = source.rfind('\n', variable_range->first);
        const auto prefix_start = line_start == std::string::npos ? 0U : line_start + 1U;
        const auto type_start = source.find_first_not_of(" \t\r", prefix_start);
        if (type_start == std::string::npos || type_start > variable_range->first)
            return false;
        // Replace the previous complete declarator so stale dimensions do not survive a type reassignment.
        const auto suffix = find_local_declarator_suffix_range(source, variable_range->second);
        const auto replacement_end = suffix ? suffix->second : variable_range->second;
        source.replace(type_start, replacement_end - type_start, declaration);
        return true;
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
        return "vn." + std::to_string(create_index);
    }

    /// Returns the stable JSON identity for one native SSA operation snapshot.
    /// @param sequence Event or operation sequence number used to preserve ordering.
    [[nodiscard]] static std::string high_pcode_operation_id(std::uint64_t sequence) {
        return "op." + std::to_string(sequence);
    }

    /// Maps native operation names to the closed category vocabulary used by the
    /// frontend filters and visual styling.
    /// @param opcode P-code opcode used to classify the operation.
    [[nodiscard]] static std::string high_pcode_operation_category(std::string_view opcode) {
        if (opcode == "MULTIEQUAL")
            return "merge";
        if (opcode == "CALL" || opcode == "CALLIND" || opcode == "CALLOTHER")
            return "call";
        if (opcode == "BRANCH" || opcode == "CBRANCH" || opcode == "BRANCHIND" || opcode == "RETURN")
            return "branch";
        if (opcode == "LOAD" || opcode == "STORE")
            return "memory";
        if (opcode.starts_with("INT_") || opcode.starts_with("FLOAT_"))
            return "arithmetic";
        if (opcode.starts_with("BOOL_") || opcode == "INT_EQUAL" || opcode == "INT_NOTEQUAL")
            return "comparison";
        if (opcode == "COPY" || opcode == "CAST" || opcode == "SUBPIECE" || opcode == "PIECE" || opcode == "ZEXT" ||
            opcode == "SEXT")
            return "cast";
        return "other";
    }

    /// Converts a native storage snapshot into a semantic High P-Code value kind.
    /// @param varnode P-code varnode whose identity or label is being rendered.
    [[nodiscard]] static std::string high_pcode_value_kind(const core::DecompilationVarnodeProvenance& varnode) {
        if (varnode.space == "const")
            return "constant";
        if (varnode.space == "stack")
            return "stack";
        if (varnode.space == "register")
            return varnode.defining_op ? "register" : (varnode.high_variable_name.empty() ? "register" : "parameter");
        if (varnode.space == "ram")
            return varnode.defining_op ? "memory" : (varnode.high_variable_name.empty() ? "memory" : "parameter");
        if (varnode.space == "unique")
            return "temporary";
        return "unknown";
    }

    /// Produces a readable SSA value label while retaining storage provenance.
    /// @param varnode P-code varnode whose identity or label is being rendered.
    [[nodiscard]] static std::string high_pcode_value_label(const core::DecompilationVarnodeProvenance& varnode) {
        if (varnode.space == "const")
            return address_string(varnode.offset);
        if (!varnode.high_variable_name.empty()) {
            if (varnode.defining_op)
                return varnode.high_variable_name + "_" + std::to_string(varnode.create_index);
            return varnode.high_variable_name;
        }
        if (varnode.space == "register") {
            static constexpr std::array<std::pair<std::uint64_t, std::string_view>, 8> names{{{0x00, "RAX"},
                                                                                              {0x08, "RCX"},
                                                                                              {0x10, "RDX"},
                                                                                              {0x18, "RBX"},
                                                                                              {0x20, "RSP"},
                                                                                              {0x28, "RBP"},
                                                                                              {0x30, "RSI"},
                                                                                              {0x38, "RDI"}}};
            if (const auto register_name =
                    std::ranges::find_if(names, [&](const auto& entry) { return entry.first == varnode.offset; });
                register_name != names.end())
                return std::string(register_name->second);
            return "reg_0x" + address_string(varnode.offset).substr(2);
        }
        if (varnode.space == "stack")
            return "stack_" + address_string(varnode.offset);
        if (varnode.space == "ram")
            return "mem[" + address_string(varnode.offset) + "]";
        if (varnode.space == "unique")
            return "tmp_" + std::to_string(varnode.create_index);
        return varnode.space + ":" + address_string(varnode.offset);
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

    /// Renders editable function and parameter documentation as stable single-line C++ comments.
    /// @param signature Function signature to assign or inspect.
    [[nodiscard]] static std::string function_comment_text(const core::FunctionSignature& signature) {
        /// Replaces source line breaks so one model comment always occupies one generated line.
        const auto single_line = [](std::string_view value) {
            std::string result{value};
            for (auto& character : result)
                if (character == '\r' || character == '\n')
                    character = ' ';
            return result;
        };
        std::string result;
        if (!signature.comment.empty())
            result += "// Function comment: " + single_line(signature.comment) + "\n";
        for (const auto& parameter : signature.parameters)
            if (!parameter.comment.empty())
                result += "// Parameter comment (" + parameter.name + "): " + single_line(parameter.comment) + "\n";
        return result;
    }

    /// Returns the canonical source spelling of a function with its namespace path attached.
    /// @param function Canonical function whose namespace and leaf name form the source-level qualified name.
    /// @return Namespace-qualified name without duplicating a prefix already present in the function name.
    [[nodiscard]] static std::string source_qualified_function_name(const core::FunctionSnapshot& function) {
        return TypeRendering::source_qualified_function_name(function.name, function.namespace_name);
    }

    /// Opens the generated namespace components around one function definition.
    /// @param name_space Already sanitized namespace path from `TypeRendering`.
    /// @return Nested namespace declarations or an empty string for global scope.
    [[nodiscard]] static std::string open_source_namespace(std::string_view name_space) {
        std::string result;
        std::size_t begin{};
        while (begin < name_space.size()) {
            const auto separator = name_space.find("::", begin);
            const auto end = separator == std::string_view::npos ? name_space.size() : separator;
            result += "namespace " + std::string{name_space.substr(begin, end - begin)} + " {\n";
            if (separator == std::string_view::npos)
                break;
            begin = separator + 2U;
        }
        return result;
    }

    /// Closes namespace components opened around one function definition.
    /// @param name_space Already sanitized namespace path from `TypeRendering`.
    /// @return Reverse-order namespace closing comments or an empty string for global scope.
    [[nodiscard]] static std::string close_source_namespace(std::string_view name_space) {
        std::vector<std::string_view> components;
        std::size_t begin{};
        while (begin < name_space.size()) {
            const auto separator = name_space.find("::", begin);
            const auto end = separator == std::string_view::npos ? name_space.size() : separator;
            components.push_back(name_space.substr(begin, end - begin));
            if (separator == std::string_view::npos)
                break;
            begin = separator + 2U;
        }
        std::string result;
        for (auto component = components.rbegin(); component != components.rend(); ++component)
            result += "} // namespace " + std::string{*component} + "\n";
        return result;
    }

    /// Checks whether one decompiler markup spelling identifies the supplied canonical function.
    /// @param spelling Name token carried by one native `funcname` markup node.
    /// @param function Canonical candidate resolved from the caller's direct call graph.
    /// @param context Artifact context supplying the stable address-derived source alias.
    /// @return True for the leaf, address alias, fully qualified spelling, or a namespace suffix.
    [[nodiscard]] static bool function_name_matches(std::string_view spelling,
                                                    const core::FunctionSnapshot& function,
                                                    const GeneratedFunctionArtifactBuildContext& context) {
        if (spelling.empty() || spelling == function.name || spelling == context.function_source_name(function))
            return !spelling.empty();
        const auto qualified_name = source_qualified_function_name(function);
        if (spelling == qualified_name)
            return true;
        const auto name_separator = function.name.rfind("::");
        const auto leaf_name = name_separator == std::string::npos ? function.name
                                                                   : function.name.substr(name_separator + 2U);
        auto raw_namespace = function.namespace_name;
        if (name_separator != std::string::npos) {
            const auto embedded_namespace = function.name.substr(0U, name_separator);
            if (raw_namespace.empty() || embedded_namespace == raw_namespace ||
                embedded_namespace.starts_with(raw_namespace + "::") ||
                raw_namespace.starts_with(embedded_namespace + "::"))
                raw_namespace = embedded_namespace;
        }
        if (!raw_namespace.empty() &&
            (spelling == raw_namespace + "::" + leaf_name || spelling == raw_namespace + "::~" + leaf_name))
            return true;
        if (spelling == TypeRendering::source_function_identifier(function.name))
            return true;
        return spelling.size() < qualified_name.size() && qualified_name.ends_with(spelling) &&
               qualified_name[qualified_name.size() - spelling.size() - 1U] == ':' &&
               spelling.find("::") != std::string_view::npos;
    }

    /// Provides longest-first source spellings for recovering source-map ranges after call qualification.
    /// @param function Canonical resolved callee.
    /// @param context Artifact context supplying the stable address-derived alias.
    /// @return Distinct spellings ordered from fully qualified to address-derived forms.
    [[nodiscard]] static std::vector<std::string>
    function_call_spellings(const core::FunctionSnapshot& function,
                            const GeneratedFunctionArtifactBuildContext& context) {
        std::vector<std::string> spellings;
        const auto append_unique = [&](std::string value) {
            if (!value.empty() && std::ranges::find(spellings, value) == spellings.end())
                spellings.push_back(std::move(value));
        };
        append_unique(source_qualified_function_name(function));
        if (!function.namespace_name.empty()) {
            const auto separator = function.namespace_name.rfind("::");
            const auto leaf_namespace = separator == std::string::npos
                                            ? function.namespace_name
                                            : function.namespace_name.substr(separator + 2U);
            append_unique(leaf_namespace + "::" + function.name);
        }
        append_unique(context.function_source_name(function));
        if (function.namespace_name.empty())
            append_unique(function.name);
        return spellings;
    }

    /// Adds the canonical namespace to resolved call spellings while leaving member syntax and existing qualifiers intact.
    /// @param source Generated C body to update in place.
    /// @param body_start First byte after the caller's opening brace.
    /// @param callee Canonical resolved function target.
    static void qualify_namespaced_calls(std::string& source, std::size_t body_start,
                                         const core::FunctionSnapshot& callee) {
        const auto qualified_name = source_qualified_function_name(callee);
        if (qualified_name == callee.name || body_start >= source.size())
            return;

        const auto replace_scoped_call = [&](std::string_view spelling) {
            if (spelling.empty() || spelling == qualified_name)
                return;
            std::size_t cursor = body_start;
            while ((cursor = source.find(spelling, cursor)) != std::string::npos) {
                const auto end = cursor + spelling.size();
                const bool left_boundary = cursor == body_start ||
                                           !(std::isalnum(static_cast<unsigned char>(source[cursor - 1U])) ||
                                             source[cursor - 1U] == '_');
                const bool right_boundary = end == source.size() ||
                                            !(std::isalnum(static_cast<unsigned char>(source[end])) ||
                                              source[end] == '_');
                // A matching suffix in an already qualified name starts after `::` and must remain untouched.
                const bool already_qualified = cursor >= 2U && source[cursor - 1U] == ':' &&
                                               source[cursor - 2U] == ':';
                if (left_boundary && right_boundary && !already_qualified) {
                    source.replace(cursor, spelling.size(), qualified_name);
                    cursor += qualified_name.size();
                } else {
                    cursor = end;
                }
            }
        };

        const auto separator = callee.name.rfind("::");
        const auto leaf_name = separator == std::string::npos ? callee.name : callee.name.substr(separator + 2U);
        auto raw_namespace = callee.namespace_name;
        if (separator != std::string::npos) {
            const auto embedded_namespace = callee.name.substr(0U, separator);
            if (raw_namespace.empty() || embedded_namespace == raw_namespace ||
                embedded_namespace.starts_with(raw_namespace + "::") ||
                raw_namespace.starts_with(embedded_namespace + "::"))
                raw_namespace = embedded_namespace;
        }
        if (!raw_namespace.empty()) {
            // Rebuild already-qualified C-style constructor/destructor pseudo-calls as ordinary generated functions.
            replace_scoped_call(raw_namespace + "::" + leaf_name);
            replace_scoped_call(raw_namespace + "::~" + leaf_name);
        }
        const auto namespace_separator = callee.namespace_name.rfind("::");
        const auto leaf_namespace = namespace_separator == std::string::npos
                                        ? callee.namespace_name
                                        : callee.namespace_name.substr(namespace_separator + 2U);
        replace_scoped_call(leaf_namespace.empty() ? leaf_name : leaf_namespace + "::" + leaf_name);

        // Namespace-scope calls may be emitted as bare names, including archived punctuation-heavy identifiers.
        // Preserve member calls and already qualified spellings while rewriting only a direct call token.
        std::size_t cursor = body_start;
        while ((cursor = source.find(leaf_name, cursor)) != std::string::npos) {
            const auto end = cursor + leaf_name.size();
            const bool left_boundary = cursor == body_start ||
                                       !(std::isalnum(static_cast<unsigned char>(source[cursor - 1U])) ||
                                         source[cursor - 1U] == '_');
            const bool right_boundary = end == source.size() ||
                                        !(std::isalnum(static_cast<unsigned char>(source[end])) ||
                                          source[end] == '_');
            std::size_t call_paren = end;
            while (call_paren < source.size() && (source[call_paren] == ' ' || source[call_paren] == '\t' ||
                                                   source[call_paren] == '\r' || source[call_paren] == '\n'))
                ++call_paren;
            const bool member_access = cursor > body_start &&
                                       (source[cursor - 1U] == ':' || source[cursor - 1U] == '.' ||
                                        source[cursor - 1U] == '>');
            // A destructor's leaf name follows `~`; it is not a bare constructor or namespace call target.
            const bool destructor_designator = cursor > body_start && source[cursor - 1U] == '~';
            const bool qualified_suffix = end < source.size() && source[end] == ':';
            if (left_boundary && right_boundary && !member_access && !destructor_designator && !qualified_suffix &&
                call_paren < source.size() && source[call_paren] == '(') {
                source.replace(cursor, leaf_name.size(), qualified_name);
                cursor += qualified_name.size();
            } else {
                cursor = end;
            }
        }
    }

    /// Replaces identifier tokens without changing strings or longer names.
    /// @param source Source text to inspect or transform.
    /// @param old_name Current name to replace.
    /// @param new_name Replacement name to assign.
    [[nodiscard]] static std::string replace_identifier(std::string source, std::string_view old_name,
                                                        std::string_view new_name) {
        if (old_name.empty() || old_name == new_name)
            return source;
        std::size_t cursor = 0;
        while ((cursor = source.find(old_name, cursor)) != std::string::npos) {
            const auto is_identifier = [](char character) {
                return std::isalnum(static_cast<unsigned char>(character)) || character == '_';
            };
            const bool left_boundary = cursor == 0 || !is_identifier(source[cursor - 1]);
            const auto end = cursor + old_name.size();
            const bool right_boundary = end == source.size() || !is_identifier(source[end]);
            if (left_boundary && right_boundary) {
                source.replace(cursor, old_name.size(), new_name);
                cursor += new_name.size();
            } else {
                cursor = end;
            }
        }
        return source;
    }

    /// Rewrites MSVC's scoped backtick-quoted global spellings into generated namespace-safe C++ names.
    /// @param source Decompiled source text to normalize in place.
    /// @return True when a scoped quoted global was rewritten and needs the generated global header.
    [[nodiscard]] static bool sanitize_scoped_msvc_global_names(std::string& source) {
        bool changed = false;
        std::size_t cursor{};
        while ((cursor = source.find("::`", cursor)) != std::string::npos) {
            const auto quoted_name_start = cursor + 2U;
            const auto quoted_name_end = source.find('\'', quoted_name_start + 1U);
            if (quoted_name_end == std::string::npos) {
                cursor = quoted_name_start;
                continue;
            }

            const auto final_component_end = cursor;
            auto name_start = final_component_end;
            while (name_start > 0U) {
                const auto character = static_cast<unsigned char>(source[name_start - 1U]);
                if (std::isalnum(character) == 0 && character != '_')
                    break;
                --name_start;
            }
            if (name_start == final_component_end) {
                cursor = quoted_name_end + 1U;
                continue;
            }
            while (name_start >= 2U && source.compare(name_start - 2U, 2U, "::") == 0) {
                const auto component_end = name_start - 2U;
                auto component_start = component_end;
                while (component_start > 0U) {
                    const auto character = static_cast<unsigned char>(source[component_start - 1U]);
                    if (std::isalnum(character) == 0 && character != '_')
                        break;
                    --component_start;
                }
                if (component_start == component_end)
                    break;
                name_start = component_start;
            }
            const auto raw_name = std::string_view{source}.substr(name_start, quoted_name_end + 1U - name_start);
            const auto emitted_name = TypeRendering::source_qualified_name(raw_name);
            source.replace(name_start, raw_name.size(), emitted_name);
            cursor = name_start + emitted_name.size();
            changed = true;
        }
        return changed;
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
