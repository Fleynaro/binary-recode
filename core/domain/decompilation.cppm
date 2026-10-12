// Module purpose: This module defines decompiler output and source provenance used by analysis and navigation. Keeping
// this vocabulary in core lets services and persistence exchange the same meaning without coupling values to project
// lifecycle or native implementations.
export module recode.core.decompilation;

import std;
import recode.core.address;
import recode.core.analysis_fact;
import recode.core.diagnostics;
import recode.core.function;
import recode.core.identifiers;
import recode.core.function_signature;
import recode.core.instruction;
import recode.core.storage_location;
import recode.core.variable;

export namespace recode::core {

/// Classifies whether a decompilation completed, timed out, or failed.
enum class DecompilationStatus : std::uint8_t { complete, timeout, cancelled, failed };

/// Mirrors `Ghidra/Features/Decompiler/src/decompile/cpp/prettyprint.cc`
/// `EmitMarkup` token references after the legacy native graph leaves
/// the decompiler service. Operation references remain the stable bridge to
/// originating machine instructions.
struct DecompilationMarkupNode {
    /// Stable identity of this decompiler markup node.
    std::uint64_t id{};
    /// Semantic element category represented by this markup node.
    std::string element;
    /// Encoded or generated content carried by this value.
    std::string content;
    /// Whether the selectable flag is set for this decompilation markup node.
    bool selectable{};
    /// Stable identity of the parent project entity.
    std::optional<std::uint64_t> parent_id;
    /// Stable identity of the source statement or P-code operation.
    std::optional<std::uint64_t> statement_id;
    /// Reference to the varnode associated with the data-flow value.
    std::optional<std::uint32_t> varnode_ref;
    /// Byte offset of the field within its composite data type.
    std::optional<std::int64_t> field_offset;
    /// Reference to the primary operation represented by this value.
    std::optional<std::uint64_t> primary_operation_ref;
    /// References to related P-code operations.
    std::vector<std::uint64_t> operation_refs;
    /// Instruction addresses that produced this high-level value.
    std::vector<std::uint64_t> originating_addresses;
};

/// Preserves the high-variable identity referenced by Clang variable tokens.
/// The storage space distinguishes register-backed parameters from stack-backed
/// locals when the canonical function signature is unavailable.
struct DecompilationVarnodeProvenance {
    /// Index of the operation that created this varnode.
    std::uint32_t create_index{};
    /// Address-space identity that distinguishes this address from offsets in other spaces.
    std::string space;
    /// Byte offset within the associated address space or buffer.
    std::uint64_t offset{};
    /// Size of the represented object in bytes.
    std::uint32_t size{};
    /// P-code operation that defines this value.
    std::optional<std::uint64_t> defining_op;
    /// Name assigned to the corresponding high-level variable.
    std::string high_variable_name;
    /// Clang AST node identities associated with this varnode provenance.
    std::vector<std::uint64_t> clang_node_ids;
    /// Stable graph-local operation referenced by an `iop` pseudo-value, when the native pointer resolves.
    std::optional<std::uint64_t> referenced_operation;
    /// Stable HighSymbol storage identity: mapped storage with first use, or dynamic PC plus DynamicHash.
    std::string stable_symbol_identity;
    /// First native use address of the selected mapped HighSymbol, when one is available.
    std::optional<std::uint64_t> symbol_first_use_address;
};

/// Provides a direct reverse relation from one machine instruction to native
/// p-code operations and selectable Clang nodes.
struct DecompilationInstructionProvenance {
    /// Address-space identity used to interpret offsets.
    std::string address_space;
    /// Program address associated with this value.
    std::uint64_t address{};
    /// Encoded or byte length of the value.
    std::uint32_t length{};
    /// P-code operations associated with the decompilation result.
    std::vector<std::uint64_t> pcode_operations;
    /// Clang AST node identities associated with this instruction provenance.
    std::vector<std::uint64_t> clang_node_ids;

    /// Compares exact instruction, operation, and markup provenance after serialization.
    friend bool operator==(const DecompilationInstructionProvenance&,
                           const DecompilationInstructionProvenance&) = default;
};

/// Captures one parameter's portable form as it was supplied to native decompiler prototype handling.
struct DecompilationPrototypeParameter {
    /// Name sent to the native provider; this can affect rendered declarations.
    std::string name;
    /// Type spelling sent to the native provider, retained without claiming it is independently proven.
    std::string type_name;
    /// Single ABI storage location supplied for the parameter, when present.
    std::optional<StorageLocation> storage;
    /// Ordered ABI storage pieces supplied for a split parameter, when present.
    std::vector<StorageLocation> storage_pieces;
    /// Whether the ABI storage contains a pointer to the logical parameter value.
    bool indirect_storage{};

    /// Compares the exact prototype parameter input sent to native decompilation.
    friend bool operator==(const DecompilationPrototypeParameter&, const DecompilationPrototypeParameter&) = default;
};

/// Captures the calling, return, parameter, and native fixup fields sent for one prototype query.
struct DecompilationPrototype {
    /// Native calling-convention name; `default` means the provider selected the language default.
    std::string calling_convention{"default"};
    /// Type spelling supplied for the return value.
    std::string return_type{"void"};
    /// Single ABI return location, when explicitly supplied.
    std::optional<StorageLocation> return_storage;
    /// Ordered ABI return pieces, when the native provider supports a split return value.
    std::vector<StorageLocation> return_storage_pieces;
    /// Ordered parameter descriptions supplied to the native provider.
    std::vector<DecompilationPrototypeParameter> parameters;
    /// Whether callers should treat the queried function as non-returning.
    bool no_return{};
    /// Whether native decompilation was asked to inline the complete callee body.
    bool inline_function{};
    /// Whether calls may supply additional arguments after the declared fixed parameters.
    bool variadic{};
    /// Optional native call-fixup identity supplied with the prototype.
    std::optional<std::string> call_fixup;
    /// ABI location of an implicit hidden structure-return pointer, when supplied.
    std::optional<StorageLocation> hidden_return_storage;

    /// Compares every prototype field that can affect native decompilation.
    friend bool operator==(const DecompilationPrototype&, const DecompilationPrototype&) = default;
};

/// Records one address-keyed prototype-provider result, including an explicit no-prototype result.
struct DecompilationPrototypeQuery {
    /// Function entry queried by the native decompiler.
    Address function_address;
    /// Exact prototype returned by the provider, or empty when the query resolved no prototype.
    std::optional<DecompilationPrototype> prototype;

    /// Compares the query address and exact provider result.
    friend bool operator==(const DecompilationPrototypeQuery&, const DecompilationPrototypeQuery&) = default;
};

/// Classifies how a machine instruction acquired its one debugger source statement.
/// Semantic mappings come from native Clang operation references, data-flow mappings follow SSA definitions and uses,
/// and coverage mappings associate otherwise-unmapped instructions with the nearest source statement for stepping.
enum class DecompilationDebugMappingKind : std::uint8_t { semantic, data_flow, coverage };

/// Associates one decoded instruction with exactly one generated C source anchor for debugger line highlighting.
/// This debugger-only projection is separate from `DecompilationInstructionProvenance`, which retains the exact native
/// Clang-to-p-code provenance without synthetic or nearest-address associations. The anchor is normally a statement;
/// an empty function can use its function declaration as a source-line anchor.
struct DecompilationDebugInstructionMapping {
    /// Program address associated with this value.
    std::uint64_t address{};
    /// Encoded or byte length of the value.
    std::uint32_t length{};
    /// Identifier of the source anchor linked to this instruction.
    std::uint64_t source_anchor_id{};
    /// Kind discriminator for the represented value.
    DecompilationDebugMappingKind kind{DecompilationDebugMappingKind::semantic};
};

/// Associates one MULTIEQUAL input ordinal with its exact predecessor edge when native metadata permits.
struct DecompilationPhiInputProvenance {
    /// Input position in the original MULTIEQUAL operation.
    std::uint32_t operand_ordinal{};
    /// Function-local identity of the predecessor block, absent when correspondence is unknown.
    std::optional<std::uint32_t> predecessor_block;
    /// Outgoing edge ordinal on the predecessor, absent when correspondence is unknown.
    std::optional<std::uint32_t> predecessor_outgoing_ordinal;
    /// Incoming edge ordinal on the phi block, absent when correspondence is unknown.
    std::optional<std::uint32_t> incoming_ordinal;

    /// Compares one ordered MULTIEQUAL input and its exact or unknown predecessor mapping.
    friend bool operator==(const DecompilationPhiInputProvenance&, const DecompilationPhiInputProvenance&) = default;
};

/// Preserves one block in the native control-flow graph used by the captured High P-Code.
struct DecompilationHighControlFlowBlock {
    /// Function-local block identity used by operations and edges in this result.
    std::uint32_t id{};
    /// Address space of the first original instruction, when available.
    std::string address_space;
    /// Entry instruction offset, absent when the native block has no exact entry address.
    std::optional<std::uint64_t> entry_address;

    /// Compares function-local block identity and its optional native entry address.
    friend bool operator==(const DecompilationHighControlFlowBlock&,
                           const DecompilationHighControlFlowBlock&) = default;
};

/// Describes whether one High CFG edge has a captured simple Boolean branch condition.
enum class DecompilationHighControlFlowConditionState : std::uint8_t {
    /// The producer or an older payload cannot establish the edge's condition classification.
    unknown,
    /// The source edge is not selected by a captured CBRANCH operation.
    no_condition,
    /// The source block ends in CBRANCH and its condition Varnode is captured.
    cbranch,
};

/// Preserves a native control-flow edge and its paired endpoint ordinals.
struct DecompilationHighControlFlowEdge {
    /// Source block identity in the owning decompilation result.
    std::uint32_t source_block{};
    /// Target block identity in the owning decompilation result.
    std::uint32_t target_block{};
    /// Outgoing edge ordinal on the source block, preserving parallel edges.
    std::uint32_t outgoing_ordinal{};
    /// Matching incoming edge ordinal on the target block.
    std::uint32_t incoming_ordinal{};
    /// Whether the native graph marks this as a loop back edge.
    bool back_edge{};
    /// Whether the native graph marks this as part of a loop.
    bool loop_edge{};
    /// Whether the native graph marks this as irreducible.
    bool irreducible{};
    /// Whether the native graph marks this as an unstructured goto.
    bool goto_edge{};
    /// Whether the native graph marks this as a loop exit.
    bool loop_exit{};
    /// Whether the native graph marks this as a switch default edge.
    bool default_switch{};
    /// Whether this edge's condition classification is unknown, absent, or a simple CBRANCH.
    DecompilationHighControlFlowConditionState condition_state{DecompilationHighControlFlowConditionState::unknown};
    /// Exact DFG value ID used as CBRANCH input one, absent when it was not captured.
    std::optional<std::uint32_t> branch_condition_value;
    /// Whether the native block identifies this as its true output, absent when ambiguous.
    std::optional<bool> native_true_edge;
    /// Native PcodeOp Boolean-flip flag; retained raw until a later pass normalizes polarity.
    std::optional<bool> condition_boolean_flip;
    /// Native PcodeOp fall-through polarity flag, independent of the edge's output slot.
    std::optional<bool> fallthrough_when_true;

    /// Compares endpoint slots, native flags, and captured branch-condition metadata.
    friend bool operator==(const DecompilationHighControlFlowEdge&, const DecompilationHighControlFlowEdge&) = default;
};

/// Preserves one analyzed SSA P-code operation and its explicit Varnode edges.
/// The sequence value is stable for the lifetime of one decompilation result
/// and is the bridge used by the High P-Code RPC projection.
struct DecompilationPcodeOperationProvenance {
    /// Monotonic sequence number in the event or replay stream.
    std::uint64_t sequence{};
    /// P-code opcode represented by this operation.
    std::string opcode;
    /// Numeric P-code opcode associated with this operation.
    std::uint32_t opcode_value{};
    /// Address-space identity used to interpret offsets.
    std::string address_space;
    /// Program address associated with this value.
    std::uint64_t address{};
    /// Output varnode produced by the P-code operation.
    std::optional<std::uint32_t> output_varnode;
    /// Input varnodes consumed by the P-code operation.
    std::vector<std::uint32_t> input_varnodes;
    /// Clang AST node identities associated with this P-code operation provenance.
    std::vector<std::uint64_t> clang_node_ids;
    /// Function-local high-CFG block that owns this operation, when known.
    std::optional<std::uint32_t> parent_block;
    /// Per-operand predecessor mapping for MULTIEQUAL; other opcodes leave this empty.
    std::vector<DecompilationPhiInputProvenance> phi_inputs;
    /// Native LOAD/STORE selector space; absent means the selector was unavailable or not a memory operation.
    std::optional<std::string> memory_space;
};

/// Links one completed candidate result to the exact durable graph propositions created from its native export.
struct DecompilationGraphHypotheses {
    /// Durable High CFG identity whose payload owns the exported native block topology.
    HypothesisId high_cfg;
    /// Durable DFG identity whose payload owns SSA values, operations, and instruction provenance.
    HypothesisId data_flow;
    /// Number of DFG-owned condition-expression summaries discoverable through hypothesis ownership paging.
    std::size_t condition_expression_count{};
    /// Number of exact-edge guard summaries discoverable through CFG or DFG ownership paging.
    std::size_t edge_guard_count{};
    /// Rule version used to derive the ABI-slot-to-High-value association overlay.
    std::string abi_high_value_binding_rule_version;
    /// Number of exact candidate High SSA input uses associated with raw ABI slot observations.
    std::size_t abi_high_value_candidate_count{};
    /// Number of source slots for which this completed pass found no same-instruction candidate use.
    std::size_t abi_high_value_unmatched_slot_observation_count{};
    /// Whether the association pass discarded its full result after exhausting a resource budget.
    bool abi_high_value_binding_budget_exceeded{};
    /// Rule version used to associate raw CALL/CALLIND target storage with High operand zero.
    std::string abi_high_call_target_binding_rule_version;
    /// Number of exact raw-call-to-High-target candidates in the durable DFG.
    std::size_t abi_high_call_target_candidate_count{};
    /// Number of raw calls for which the completed pass found no exact High target candidate.
    std::size_t abi_high_call_target_unmatched_raw_call_count{};
    /// Whether the raw-to-High target pass discarded all rows after a resource cutoff.
    bool abi_high_call_target_binding_budget_exceeded{};
    /// Number of direct callsite-to-body candidate propositions created from exact constant targets.
    std::size_t call_target_hypothesis_count{};
    /// Number of ABI-only caller-argument-to-callee-entry propositions derived from available callee graphs.
    std::size_t abi_call_endpoint_hypothesis_count{};
    /// Number of ABI-only CALL-result-to-RETURN-use propositions derived from captured callee graphs.
    std::size_t abi_call_return_endpoint_hypothesis_count{};
    /// Number of missing or incomplete callee graph pairs that could not justify endpoint output.
    std::size_t abi_call_endpoint_incomplete_graph_pair_count{};
    /// Number of graph pairs with incomplete caller output or callee RETURN ABI evidence.
    std::size_t abi_call_return_endpoint_incomplete_graph_pair_count{};
    /// Whether publication-wide endpoint work or output limits suppressed every partial endpoint row.
    bool abi_call_endpoint_binding_budget_exceeded{};
    /// Shared producer/export fingerprint proving the CFG and DFG came from one native snapshot.
    std::string export_fingerprint;
    /// Project revision at which the graph propositions and their support became visible.
    Revision published_revision;

    /// Compares graph links, condition/guard/call summaries, and publication snapshot exactly.
    friend bool operator==(const DecompilationGraphHypotheses&, const DecompilationGraphHypotheses&) = default;
};

/// Stores the structured and textual artifacts of one decompiler task.
struct Decompilation {
    /// Function identity or snapshot to which this value applies.
    FunctionKey function;
    /// Durable body hypothesis that produced this result, absent for the compatibility decompile path.
    std::optional<HypothesisId> body_hypothesis;
    /// Durable High CFG/DFG identities attached after successful candidate-graph publication, when applicable.
    std::optional<DecompilationGraphHypotheses> graph_hypotheses;
    /// Project revision captured for consistent read-only work.
    Revision read_revision;
    /// Current lifecycle or completion state.
    DecompilationStatus status{DecompilationStatus::failed};
    /// C++ source text generated from the native decompilation.
    std::string c_source;
    /// High-level P-code representation used for debugger inspection.
    std::string high_pcode;
    /// Textual control-flow facts associated with the function.
    std::string control_flow_text;
    /// Instruction bytes and decode results captured for the function.
    std::vector<Instruction> raw_instructions;
    /// Distinct prototype query outcomes supplied while producing this native decompilation.
    std::vector<DecompilationPrototypeQuery> prototype_assumptions;
    /// Native decompiler markup nodes associated with generated source.
    std::vector<DecompilationMarkupNode> markup_nodes;
    /// Data-flow source map linking varnodes to their origins.
    std::vector<DecompilationVarnodeProvenance> varnode_provenance;
    /// Mapping from P-code operations to their original instructions.
    std::vector<DecompilationPcodeOperationProvenance> pcode_provenance;
    /// Original address and byte provenance for each instruction.
    std::vector<DecompilationInstructionProvenance> instruction_provenance;
    /// Debugger-only line coverage kept apart from exact semantic provenance.
    std::vector<DecompilationDebugInstructionMapping> debug_instruction_mappings;
    /// Function signature recovered from analysis.
    std::optional<FunctionSignature> recovered_signature;
    /// Local variables recovered from analysis.
    std::vector<VariableDescription> recovered_variables;
    /// Switch tables and branch cases recovered for the function.
    std::vector<SwitchFact> switches;
    /// Analysis evidence that supports the associated fact or conclusion.
    std::vector<AnalysisEvidence> evidence;
    /// Warnings and errors produced by this operation.
    std::vector<Diagnostic> diagnostics;
    /// Number of output-warning calls mirrored to structured WARN records.
    std::uint64_t output_warning_record_count{};
    /// Number of distinct warning comments inserted into the native comment database.
    std::uint64_t output_warning_comment_count{};
    /// Number of error comments found in generated C source and reported as required ERROR telemetry.
    std::uint64_t output_error_count{};
    /// Number of warning bodies that could not be retained for final source parity verification.
    std::uint64_t warning_capture_failure_count{};
    /// Number of warning calls deduplicated by the native comment database.
    std::uint64_t duplicate_warning_comment_count{};
    /// Number of warning comments actually rendered into the generated C source.
    std::uint64_t rendered_warning_comment_count{};
    /// Number of warning-comment parity mismatches found during native result reconciliation.
    std::uint64_t diagnostic_reconciliation_mismatch_count{};
    /// Stable identity used to locate the cached resource.
    std::string cache_identity;
    /// Native basic blocks used by the captured High P-Code operations.
    std::vector<DecompilationHighControlFlowBlock> high_control_flow_blocks;
    /// Native block edges paired with endpoint slots for exact phi routing.
    std::vector<DecompilationHighControlFlowEdge> high_control_flow_edges;
    /// Non-fatal graph-export diagnostic when native C source completed but its hypothesis bundle did not.
    std::optional<std::string> graph_hypothesis_diagnostic;
};

/// Names an optional persisted decompiler artifact.
struct DecompileArtifact {
    /// Kind discriminator for the represented value.
    std::string kind;
    /// Encoded or generated content carried by this value.
    std::string content;
    /// Project revision associated with this snapshot.
    Revision revision;
};

} // namespace recode::core
