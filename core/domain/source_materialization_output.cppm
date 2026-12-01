// Module purpose: This module returns source files, maps, and diagnostics from one service operation.
// It keeps partial analysis and native-refresh requirements visible to runtime orchestration.
export module recode.core.source_materialization_output;

import recode.core.source_materialized_file;
import recode.core.source_materialization;
import recode.core.generated_source;
import recode.core.function_signature;
import recode.core.generated_global_symbol;
import recode.core.identifiers;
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

/// One bounded page of functions using a selected materialized-source dependency.
struct SourceMaterializationDependentFunctionPage final {
    /// Selected stable function identities ordered after the supplied continuation.
    std::vector<std::string> function_identities;
    /// Exclusive function-identity continuation, absent when the page reached the end.
    std::optional<std::string> next_cursor;
    /// Project revision indexed by the reverse dependency rows.
    std::uint64_t indexed_revision{};
    /// Completeness of the dependency index at `indexed_revision`.
    SourceDependencyCoverage coverage{SourceDependencyCoverage::unknown};
};

/// Runtime queue seeds selected by the materialization service for one semantic source change.
/// The service chooses domain dependencies and explicit generated-file owners; runtime translates these seeds into
/// its durable queue/index vocabulary and performs bounded admission.
struct SourceMaterializationRefreshPlan final {
    /// Function identities that require a direct source/decompilation task independent of dependency edges.
    std::vector<std::string> function_seeds;
    /// Semantic dependency keys whose generated functions may need native refresh.
    std::vector<SourceEntityDependency> dependency_seeds;
    /// Physical files that must be republished even when no function artifact is affected.
    std::vector<SourceFileIdentity> physical_file_seeds;
    /// Coverage of the plan's owner discovery; unknown/partial plans require conservative runtime handling.
    SourceDependencyCoverage coverage{SourceDependencyCoverage::unknown};
};

/// Bounded identity for one explicitly requested function refresh.
struct SourceMaterializationFunctionRefreshRequest final {
    /// Stable function identity selected by the editor or a source workflow.
    std::string function_id;
};

/// Bounded facts needed for the service to plan refresh after a global-symbol presentation change.
/// The runtime resolves aliases and the current declaration owner through indexed providers before this request.
struct SourceMaterializationGlobalRefreshRequest final {
    /// Identity originally edited or surfaced by the caller.
    std::string requested_global_id;
    /// Current canonical identity when the requested ID is an alias; empty means no resolved alias is known.
    std::string canonical_global_id;
    /// Current physical declaration owner, when one is already registered.
    std::optional<SourceFileIdentity> declaration_file;
    /// Coverage of the runtime dependency index used to find functions that read this global.
    SourceDependencyCoverage dependency_coverage{SourceDependencyCoverage::unknown};
};

/// Stable pair of generated function implementation and declaration paths selected for one function snapshot.
struct SourceMaterializationFunctionSourcePaths final {
    /// Project-relative generated `.cpp` path.
    std::string implementation_relative_path;
    /// Project-relative generated `.h` path sharing the same owner directory.
    std::string declaration_relative_path;
};

/// Deterministic namespace path update selected for one rename request.
struct SourceMaterializationNamespaceRenamePlan final {
    /// Existing canonical namespace path.
    std::string current_path;
    /// New path with the same parent and the requested emitted identifier as its leaf.
    std::string updated_path;
    /// True when the requested identifier already names the current leaf.
    bool unchanged{};
};

/// Inputs for one namespace rename whose indexed impact must be refreshed with the same project revision.
struct SourceMaterializationNamespaceRenameRequest final {
    /// Stable namespace identity selected by the editor.
    NamespaceId namespace_id;
    /// Current indexed path confirmed before the user edit.
    std::string current_path;
    /// Requested emitted C++ namespace leaf identifier.
    std::string requested_name;
    /// Selected generated header that should be republished after the rename.
    std::optional<SourceFileIdentity> selected_header;
};

/// Service-owned namespace spelling and semantic refresh plan computed from one runtime query snapshot.
struct SourceMaterializationNamespaceRenameRefreshPlan final {
    /// Stable namespace identity being renamed.
    NamespaceId namespace_id;
    /// Validated parent-preserving path update.
    SourceMaterializationNamespaceRenamePlan rename;
    /// Runtime queue seeds derived from the indexed namespace subtree.
    SourceMaterializationRefreshPlan refresh;
    /// Project revision used to resolve both the namespace path and affected namespace IDs.
    std::uint64_t project_revision{};
};

/// Bounded pure composition of a function implementation and its generated global-definition companion.
struct SourceMaterializationImplementationCompositionRequest final {
    /// Function implementation bytes, maps, link identities, and dependencies.
    SourceMaterializedFile function_output;
    /// Global definition bytes, maps, link identities, and dependencies for the same physical `.cpp` path.
    SourceMaterializedFile global_output;
    /// Maximum retained result bytes; defaults to the sum of two independently bounded 72 MiB renders.
    std::size_t maximum_output_bytes{144U * 1024U * 1024U};
    /// Maximum source-map entries retained across both inputs.
    std::size_t maximum_map_entries{500'000U};
    /// Maximum semantic dependency edges retained across both inputs.
    std::size_t maximum_dependency_entries{500'000U};
    /// Maximum direct generated-file dependencies retained across both inputs.
    std::size_t maximum_included_file_entries{65'536U};
    /// Maximum distinct include directives lifted into the shared file preamble.
    std::size_t maximum_preamble_include_count{16'384U};
    /// Maximum bytes retained by the deduplicated include directives.
    std::size_t maximum_preamble_include_bytes{8U * 1024U * 1024U};
};

/// One selected global definition extracted from an independently rendered declaration-owner companion.
struct SourceMaterializationGlobalDefinitionBlock final {
    /// Stable generated global identity.
    std::string global_id;
    /// Complete marker-wrapped source block, including its trailing line ending when present.
    std::string source;
    /// Exact namespace scope surrounding the source marker, or the indexed namespace fallback.
    std::string namespace_path;
    /// Zero-based line of the source block in its companion file.
    std::uint32_t source_start_line{};
    /// Typed ranges owned by this global in the companion generation.
    std::vector<SourceMapEntry> source_map;
};

/// Bounded fragments and physical dependencies captured from one generated global-definition companion.
struct SourceMaterializationGlobalDefinitionFragments final {
    /// Selected declaration blocks found in the companion.
    std::vector<SourceMaterializationGlobalDefinitionBlock> blocks;
    /// File-scope include directives that must be preserved by the combined implementation.
    std::vector<std::string> include_directives;
    /// Semantic dependency edges of the rendered companion.
    std::vector<SourceEntityDependency> dependencies;
    /// Generated-file owners directly included by the companion.
    std::vector<SourceFileIdentity> included_source_files;
    /// Exact typed global linker identities emitted with the companion's bytes.
    std::vector<SourceMaterializationGlobalLinkage> global_linkages;
    /// Declaration owner whose header supplied this companion.
    SourceFileIdentity declaration_file;
    /// Source revision represented by the companion.
    std::uint64_t project_revision{};
    /// Whether the companion contains all required generated facts.
    SourceMaterializationReadiness readiness{SourceMaterializationReadiness::current};
    /// Completeness of semantic dependency extraction for the companion.
    SourceDependencyCoverage dependency_coverage{SourceDependencyCoverage::unknown};
};

/// Inputs for deterministic, generation-fenced composition of one shared global-definition implementation.
struct SourceMaterializationGlobalDefinitionCompositionRequest final {
    /// Physical file whose global definitions are being composed.
    GeneratedSourceFile file;
    /// Bounded per-declaration-owner fragments captured through runtime and extracted by the service.
    std::vector<SourceMaterializationGlobalDefinitionFragments> fragments;
    /// Runtime-resolved display names used only for automatic member ordering.
    std::map<std::string, std::string, std::less<>> symbol_names;
    /// Final generation assigned to the combined bytes and source map.
    std::uint64_t file_generation{};
    /// Pinned project revision shared by every fragment.
    std::uint64_t project_revision{};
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
