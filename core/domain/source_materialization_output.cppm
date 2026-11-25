// Module purpose: This module returns source files, maps, and diagnostics from one service operation.
// It keeps partial analysis and native-refresh requirements visible to runtime orchestration.
export module recode.core.source_materialization_output;

import recode.core.source_materialized_file;
import recode.core.source_materialization;
import recode.core.generated_source;
import recode.core.function_signature;
import recode.core.generated_global_symbol;
import std;

export namespace recode::core {

/// Rendered static initializer for one selected global, plus its exact diagnostics and dependencies.
struct SourceMaterializationGlobalInitializerPlan final {
    /// Stable identity of the initialized global.
    std::string global_id;
    /// C++ expression used after `=` in the global definition.
    std::string expression;
    /// Generated headers required by symbolic pointer expressions in this initializer.
    std::vector<std::string> declaration_header_paths;
    /// Stable function/global identities referenced by this initializer.
    std::vector<std::string> dependency_entity_ids;
    /// Typed entity kinds for semantic source-impact and navigation dependencies.
    std::vector<GeneratedSourceFileMember> dependency_members;
    /// Explanatory source comments for known targets without an available generated declaration.
    std::vector<std::string> comments;
    /// True when all bytes and symbolic targets needed by the current type were resolved.
    bool complete{};
    /// Bounded diagnostic strings retained for RPC and strict executable validation.
    std::vector<std::string> diagnostics;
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
    /// Final bytes including deduplicated includes, namespace wrappers, and function comments.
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
    /// Owning structure type identity after wrapper resolution.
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
    /// Initializer plans produced from the exact bounded global byte snapshots supplied by runtime.
    std::vector<SourceMaterializationGlobalInitializerPlan> global_initializers;
};

/// Stable generated-file paths chosen for one structure and its grouped methods.
struct SourceMaterializationStructureMethodFilePaths final {
    /// Shared header containing the structure declaration and selected function declarations.
    std::string header_relative_path;
    /// Shared implementation containing selected function definitions.
    std::string implementation_relative_path;
};

/// Pure ownership plan for moving one structure and its selected methods into a shared file pair.
struct SourceMaterializationStructureMethodFilePlan final {
    /// Header used to validate every declaration before project ownership changes.
    GeneratedSourceFile preflight_header;
    /// File layouts to atomically upsert after old owners have been pruned.
    std::vector<GeneratedSourceFile> files_to_upsert;
    /// Stable generated-file identities whose final member was moved away.
    std::vector<std::string> file_ids_to_remove;
    /// Prior function declaration paths used when rebuilding grouped implementation includes.
    std::unordered_set<std::string> superseded_function_header_paths;
    /// True when the resulting target implementation has at least one member.
    bool publish_implementation{};
};

/// Recovered function ABI together with the exact source declaration used to establish it.
struct SourceMaterializationFunctionSignatureRecovery final {
    /// Function signature assembled from the emitted return and parameter type spellings.
    FunctionSignature signature;
    /// Byte offset of the function name in the inspected source, useful for diagnostics and follow-up mapping.
    std::size_t declaration_name_offset{};
    /// Exact source identifier used by the matched definition, which may differ from its stable project identity.
    std::string declaration_name;
    /// True when the definition's declaration uses C language linkage.
    bool c_linkage{};
};

/// Canonical address-based declaration inventory and the stable aliases for duplicate identities.
struct SourceMaterializationGlobalSymbolMerge final {
    /// Merged declarations keyed by durable identity, including artifact-only discoveries.
    std::map<std::string, GeneratedGlobalSymbol> symbols;
    /// Non-canonical identities mapped to the one declaration selected for their address.
    std::map<std::string, std::string> aliases;
};

/// Global declarations resolved for requested identities, keyed by the identity used by the source file.
struct SourceMaterializationGlobalSymbolIdentityResolution final {
    /// Selected declarations; synthetic artifact identities remain keys when they map to a project address.
    std::map<std::string, GeneratedGlobalSymbol> symbols;
};

/// Assigns one new canonical global declaration to an append-only generated header shard.
struct SourceMaterializationGlobalShardAssignment final {
    /// Borrowed symbol from the synchronous request callback; it remains valid while the caller retains its snapshot.
    const GeneratedGlobalSymbol* symbol{};
    /// Stable shard index whose existing members are never renumbered.
    std::size_t shard_index{};
};

/// Stable assignments for the unowned canonical globals from one bounded candidate set.
struct SourceMaterializationGlobalShardPlan final {
    /// New declarations in stable address/name order.
    std::vector<SourceMaterializationGlobalShardAssignment> assignments;
};

/// Result of normalizing current global declaration owners without mutating project state.
struct SourceMaterializationGlobalShardOwnership final {
    /// Normalized layouts keyed by their stable append-only shard index.
    std::map<std::size_t, GeneratedSourceFile> files_by_shard;
    /// Shard indices whose member lists need persistence after normalization.
    std::set<std::size_t> changed_shards;
};

} // namespace recode::core
