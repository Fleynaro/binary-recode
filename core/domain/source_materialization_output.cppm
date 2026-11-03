// Module purpose: This module returns source files, maps, and diagnostics from one service operation.
// It keeps partial analysis and native-refresh requirements visible to runtime orchestration.
export module recode.core.source_materialization_output;

import recode.core.source_materialized_file;
import recode.core.source_materialization;
import std;

export namespace recode::core {

/// Returns one compilable function-local declaration for an address-backed global with no canonical type identity.
struct SourceMaterializationGlobalDeclaration final {
    /// Namespaced C++ declaration including its `extern` storage specifier.
    std::string declaration;
    /// Standard headers required by the declaration, without angle brackets.
    std::vector<std::string> standard_headers;
    /// Project-relative generated type headers required by the declaration.
    std::vector<std::string> type_header_paths;
};

/// Half-open byte range in an exact generated function-source buffer.
using SourceMaterializationTextRange = std::pair<std::size_t, std::size_t>;

/// Result of the ordered, bounded rewrite of one native function-source buffer.
struct SourceMaterializationFunctionTextRewrite final {
    /// Source buffer after all accepted text edits.
    std::string source;
    /// Whether scoped MSVC/Ghidra global names were found and normalized for include planning.
    bool has_scoped_msvc_global_names{};
};

/// Complete function translation unit composed from bounded, runtime-resolved path dependencies.
struct SourceMaterializationFunctionSource final {
    /// Final bytes including deduplicated includes, global declarations, namespace wrappers, and function comments.
    std::string source;
    /// Byte offset where the standalone function definition begins within `source`.
    std::size_t source_body_offset{};
    /// Byte offset where the function declaration search should begin, after any injected comment lines.
    std::size_t function_declaration_search_start{};
};

/// Result of reconciling one canonical declaration through the focused declaration-rewrite operation.
struct SourceMaterializationFunctionDeclarationRewrite final {
    /// Rewritten source bytes.
    std::string source;
    /// Whether declaration bytes were changed.
    bool changed{};
};

/// Represents a source node that the editor can select in the generated function file.
struct SourceMaterializationFunctionSourceNode final {
    /// Native markup-node identity.
    std::uint64_t node_id{};
    /// Native markup element spelling.
    std::string element;
    /// Exact generated source byte range.
    SourceMaterializationTextRange range;
    /// Whether the node is directly selectable in the editor.
    bool selectable{};
    /// Parent markup-node identity when captured.
    std::optional<std::uint64_t> parent_id;
    /// Related operation identities included for non-primary, non-varnode nodes.
    std::vector<std::uint64_t> operation_refs;
    /// Exact primary operation identity when present.
    std::optional<std::uint64_t> primary_operation_ref;
    /// Associated High-Pcode value identity when present.
    std::optional<std::uint32_t> varnode_ref;
};

/// Represents a function instruction mapped to one generated source byte range.
struct SourceMaterializationFunctionInstructionMapping final {
    /// Exact or widened generated source byte range.
    SourceMaterializationTextRange range;
    /// True when the prior presentation mapped the full file through its trailing line boundary.
    bool whole_source_extent{};
    /// Instruction offsets associated with this source range.
    std::vector<std::uint64_t> addresses;
};

/// Represents debugger coverage for an instruction without a semantic source owner.
struct SourceMaterializationFunctionCoverageMapping final {
    /// Debug statement or function-declaration source byte range.
    SourceMaterializationTextRange range;
    /// Covered instruction offset.
    std::uint64_t address{};
};

/// Byte-accurate matches produced from one bounded function-markup request.
struct SourceMaterializationFunctionMarkupMap final {
    /// Matched node ranges keyed by stable native markup-node identity.
    std::map<std::uint64_t, SourceMaterializationTextRange> node_locations;
    /// Narrowest exact token ranges keyed by native instruction address offset.
    std::map<std::uint64_t, SourceMaterializationTextRange> address_locations;
    /// Unioned statement spans keyed by native statement identity.
    std::map<std::uint64_t, SourceMaterializationTextRange> statement_locations;
    /// Declaration-line span for the function root node, kept separate from statement IDs to avoid ID collisions.
    std::optional<SourceMaterializationTextRange> function_declaration;
    /// Nearest preceding comparison instruction for each mapped conditional branch address.
    std::map<std::uint64_t, std::uint64_t> branch_condition_addresses;
    /// Resolved selectable nodes, instruction mappings, and coverage mappings for RPC adaptation.
    std::vector<SourceMaterializationFunctionSourceNode> source_nodes;
    std::vector<SourceMaterializationFunctionInstructionMapping> instruction_mappings;
    std::vector<SourceMaterializationFunctionCoverageMapping> instruction_coverage_mappings;
};

/// Maps one exact source-token occurrence to a previously resolved function-local or direct-call symbol.
struct SourceMaterializationFunctionSymbolMapping final {
    /// Exact half-open byte range in the generated function source.
    SourceMaterializationTextRange range;
    /// Stable identity of the local, parameter, or directly called function.
    std::string entity_id;
    /// Canonical entity kind used by source navigation (local, parameter, or direct function call).
    SourceMaterializationEntityKind entity_kind{SourceMaterializationEntityKind::local};
    /// Current user-visible symbol name.
    std::string name;
    /// Optional edit target, currently `type` for an exact declarator type range.
    std::string edit_target;
    /// Current or overridden type identity for editable local declaration type ranges.
    std::optional<std::string> type_id;
};

/// Maps one direct function-body member token to its resolved canonical type field.
struct SourceMaterializationFunctionFieldMapping final {
    /// Exact half-open byte range of the member identifier in the generated source.
    SourceMaterializationTextRange range;
    /// Stable type-field identity used by navigation and edit operations.
    std::string entity_id;
    /// Canonical field spelling.
    std::string name;
    /// Canonical field data type identity.
    std::string type_id;
    /// Owning structure or union type identity after wrapper resolution.
    std::string owner_type_id;
};

/// Returns all file generations produced by one bounded materialization operation.
struct SourceMaterializationOutput final {
    /// Per-file text and navigation maps produced from the same captured generation.
    std::vector<SourceMaterializedFile> files;
    /// Operation-level readiness after rendering the supplied canonical/native inputs.
    SourceMaterializationReadiness readiness{SourceMaterializationReadiness::current};
    /// Stable identities requiring native analysis before their source can become current.
    std::vector<std::string> native_refresh_entities;
    /// Human-readable, bounded diagnostics for unavailable or degraded recovered facts.
    std::vector<std::string> diagnostics;
};

} // namespace recode::core
