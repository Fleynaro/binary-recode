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
    std::uint64_t id{};
    std::string element;
    std::string content;
    bool selectable{};
    std::optional<std::uint64_t> parent_id;
    std::optional<std::uint64_t> statement_id;
    std::optional<std::uint32_t> varnode_ref;
    std::optional<std::int64_t> field_offset;
    std::optional<std::uint64_t> primary_operation_ref;
    std::vector<std::uint64_t> operation_refs;
    std::vector<std::uint64_t> originating_addresses;
};

/// Preserves the high-variable identity referenced by Clang variable tokens.
/// The storage space distinguishes register-backed parameters from stack-backed
/// locals when the canonical function signature is unavailable.
struct DecompilationVarnodeProvenance {
    std::uint32_t create_index{};
    std::string space;
    std::uint64_t offset{};
    std::uint32_t size{};
    std::optional<std::uint64_t> defining_op;
    std::string high_variable_name;
    std::vector<std::uint64_t> clang_node_ids;
};

/// Provides a direct reverse relation from one machine instruction to native
/// p-code operations and selectable Clang nodes.
struct DecompilationInstructionProvenance {
    std::string address_space;
    std::uint64_t address{};
    std::uint32_t length{};
    std::vector<std::uint64_t> pcode_operations;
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
    std::uint64_t address{};
    std::uint32_t length{};
    std::uint64_t source_anchor_id{};
    DecompilationDebugMappingKind kind{DecompilationDebugMappingKind::semantic};
};

/// Preserves one analyzed SSA P-code operation and its explicit Varnode edges.
/// The sequence value is stable for the lifetime of one decompilation result
/// and is the bridge used by the High P-Code RPC projection.
struct DecompilationPcodeOperationProvenance {
    std::uint64_t sequence{};
    std::string opcode;
    std::uint32_t opcode_value{};
    std::string address_space;
    std::uint64_t address{};
    std::optional<std::uint32_t> output_varnode;
    std::vector<std::uint32_t> input_varnodes;
    std::vector<std::uint64_t> clang_node_ids;
};

/// Stores the structured and textual artifacts of one decompiler task.
struct Decompilation {
    FunctionKey function;
    Revision read_revision;
    DecompilationStatus status{DecompilationStatus::failed};
    std::string c_source;
    std::string high_pcode;
    std::string control_flow_text;
    std::vector<Instruction> raw_instructions;
    std::vector<DecompilationMarkupNode> markup_nodes;
    std::vector<DecompilationVarnodeProvenance> varnode_provenance;
    std::vector<DecompilationPcodeOperationProvenance> pcode_provenance;
    std::vector<DecompilationInstructionProvenance> instruction_provenance;
    /// Debugger-only line coverage kept apart from exact semantic provenance.
    std::vector<DecompilationDebugInstructionMapping> debug_instruction_mappings;
    std::optional<FunctionSignature> recovered_signature;
    std::vector<VariableDescription> recovered_variables;
    std::vector<SwitchFact> switches;
    std::vector<AnalysisEvidence> evidence;
    std::vector<Diagnostic> diagnostics;
    std::string cache_identity;
};

/// Names an optional persisted decompiler artifact.
struct DecompileArtifact {
    std::string kind;
    std::string content;
    Revision revision;
};

} // namespace recode::core
