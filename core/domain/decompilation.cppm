// Module purpose: This module defines decompiler output and source provenance used by analysis and navigation. Keeping this vocabulary in core lets services and persistence exchange the same meaning without coupling values to project lifecycle or native implementations.
export module recode.core.decompilation;

import std;
import recode.core.analysis_fact;
import recode.core.diagnostics;
import recode.core.function;
import recode.core.function_signature;
import recode.core.instruction;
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
};

/// Stores the structured and textual artifacts of one decompiler task.
struct Decompilation {
    /// Function identity or snapshot to which this value applies.
    FunctionKey function;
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
    /// Stable identity used to locate the cached resource.
    std::string cache_identity;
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
