// Module purpose: This module carries one bounded, revision-pinned set of source-rendering inputs.
// Callers provide only the selected file or entity closure; project-wide hydration is outside this value's contract.
export module recode.core.source_materialization_input;

import recode.core.data_type;
import recode.core.decompilation;
import recode.core.function;
import recode.core.instruction;
import recode.core.generated_global_symbol;
import recode.core.generated_source;
import recode.core.function_signature;
import recode.core.identifiers;
import recode.core.source_materialization;
import recode.core.source_map_entry;
import std;

export namespace recode::core {

/// Carries the source and effective signature needed to render one declaration from a captured native artifact.
/// Artifact construction and durable lookup remain outside the renderer; this value contains no RPC/cache types.
struct SourceMaterializationFunctionArtifact final {
    /// Stable function identity matching one declaration membership and FunctionSnapshot.
    std::string function_id;
    /// Canonicalized C++ source produced from the native decompilation artifact.
    std::string source;
    /// Effective signature captured for this rendering generation, including session overlays when applicable.
    std::optional<FunctionSignature> signature;
    /// Namespace already resolved against project-wide C++ symbol collisions by the runtime caller.
    /// Empty requests the materializer to resolve the namespace from the bounded file inputs itself.
    std::string resolved_namespace;
};

/// One ordered source-only edit applied to a decompiled function before it is published as C++.
enum class SourceMaterializationFunctionTextEditKind : std::uint8_t {
    /// Replaces one exact identifier token while preserving longer names and non-code text.
    identifier,
    /// Rewrites qualified names through the current sparse namespace-path map.
    namespace_qualified_names,
    /// Replaces one local declaration while retaining the existing initializer.
    local_declaration,
    /// Reconciles the function definition with a canonical prototype when token spellings differ.
    function_declaration,
    /// Rewrites a project/source name to a valid C++ identifier.
    source_identifier,
    /// Rewrites a function name to its valid emitted basename.
    function_identifier,
    /// Sanitizes scoped MSVC/Ghidra global spellings in the source buffer.
    scoped_msvc_global_names,
};

/// Carries all text needed for one ordered source edit; unused fields remain empty.
struct SourceMaterializationFunctionTextEdit final {
    /// Selected edit operation.
    SourceMaterializationFunctionTextEditKind kind{SourceMaterializationFunctionTextEditKind::identifier};
    /// Current identifier or function name; for local declarations this is the local name.
    std::string target;
    /// Replacement identifier, full local declaration, or canonical function declaration.
    std::string replacement;
    /// Effective function name used to locate a local declaration.
    std::string function_name;
};

/// Requests an ordered, bounded rewrite of one native function-source buffer.
struct SourceMaterializationFunctionTextRewriteRequest final {
    /// Source bytes consumed and returned by this operation.
    std::string source;
    /// Ordered edits preserve the renderer's source overlay precedence.
    std::vector<SourceMaterializationFunctionTextEdit> edits;
    /// Sparse namespace renames for the pinned project revision; canonical descriptors remain unchanged.
    std::shared_ptr<const NamespacePathMappingIndex> namespace_path_mappings;
    /// Optional project-aware namespace renderer shared with generated declarations for scoped MSVC names.
    std::function<std::string(std::string_view)> render_source_namespace;
    /// Maximum source bytes admitted to the rewrite.
    std::size_t maximum_source_bytes{64U * 1024U * 1024U};
    /// Maximum output bytes returned after all edits, including repeated identifier expansions.
    std::size_t maximum_output_bytes{72U * 1024U * 1024U};
    /// Maximum edit operations admitted to one function rewrite.
    std::size_t maximum_edits{32768U};
    /// Maximum combined bytes across edit targets, replacements, and function names.
    std::size_t maximum_edit_text_bytes{8U * 1024U * 1024U};
    /// Estimated source bytes processed across ordered full-buffer edits.
    std::size_t maximum_rewrite_work_bytes{512U * 1024U * 1024U};
};

/// Requests complete source composition for one already-rewritten function translation unit.
/// Project queries and generated-path resolution happen in runtime; include ordering and C++ composition happen here.
struct SourceMaterializationFunctionSourceRequest final {
    /// Function definition after symbol, type, and prototype edits.
    std::string source;
    /// Canonical function name used for namespace wrapping.
    std::string function_name;
    /// Canonical namespace captured from the owning function snapshot.
    std::string function_namespace;
    /// True for member-function declarations that must remain outside namespace wrappers.
    bool member_function{};
    /// Optional signature borrowed only for the duration of the synchronous composition call.
    const FunctionSignature* signature{};
    /// The function's own public declaration header, empty when no header is currently generated.
    std::string own_header_path;
    /// Type headers needed by the signature/local types when the own declaration header is unavailable.
    std::vector<std::string> function_type_header_paths;
    /// Headers for direct call targets, already resolved to current generated-file paths.
    std::vector<std::string> callee_header_paths;
    /// Current headers for globals referenced by this function.
    std::vector<std::string> global_header_paths;
    /// Maximum native source bytes admitted before composition.
    std::size_t maximum_source_bytes{64U * 1024U * 1024U};
    /// Maximum complete translation-unit bytes returned by composition.
    std::size_t maximum_output_bytes{72U * 1024U * 1024U};
    /// Maximum total include entries across all supplied path/header collections.
    std::size_t maximum_include_count{32768U};
    /// Maximum combined bytes across include names.
    std::size_t maximum_include_text_bytes{8U * 1024U * 1024U};
};

/// Identifies one project address known to contain string data for global declaration filtering.
struct SourceMaterializationStringAddress final {
    /// Named address space, preserving identity when different spaces use the same offset.
    std::string space;
    /// Address offset within the named address space.
    std::uint64_t offset{};
};

/// Supplies already-resolved text for one native markup node without copying its source or provenance vectors.
/// String views and address spans are borrowed only for the duration of one synchronous service call.
struct SourceMaterializationFunctionMarkupText final {
    /// Stable native markup-node identity.
    std::uint64_t node_id{};
    /// Native markup element name, such as `var`, `funcname`, or `statement`.
    std::string_view element;
    /// Effective spelling after runtime has applied project-specific symbol and function resolution.
    std::string_view emitted_text;
    /// Optional statement anchor to which this token contributes.
    std::optional<std::uint64_t> statement_id;
    /// Originating instruction offsets associated with this native token.
    std::span<const std::uint64_t> originating_addresses;
    /// Whether the native node may be selected by the editor.
    bool selectable{};
    /// Parent markup node used to union branch predicates across sibling tokens.
    std::optional<std::uint64_t> parent_id;
    /// Stable native Varnode identity, when the node represents a high-level value.
    std::optional<std::uint32_t> varnode_ref;
    /// Primary native operation identity, when this node owns one exact operation.
    std::optional<std::uint64_t> primary_operation_ref;
    /// Related native operation identities retained for source-node inspection.
    std::span<const std::uint64_t> operation_refs;
};

/// Requests mapping of bounded, already-resolved function markup into one exact generated source buffer.
struct SourceMaterializationFunctionMarkupRequest final {
    /// Exact generated source for this function artifact.
    std::string_view source;
    /// First byte searched for ordinary markup tokens.
    std::size_t search_start{};
    /// First byte searched for statement anchors.
    std::size_t statement_search_start{};
    /// Function declaration start used for the function-wide source anchor.
    std::size_t declaration_search_start{};
    /// Current function whose body ranges bound optional branch-neighbor mapping; borrowed for this call only.
    const FunctionSnapshot* function{};
    /// Revision-pinned instructions for this function, used to build branch-to-preceding-comparison links in one pass.
    std::span<const Instruction> function_instructions;
    /// Ordered node text and address provenance; view lifetime must cover this call only.
    std::span<const SourceMaterializationFunctionMarkupText> nodes;
    /// Exact native instruction provenance for source-to-address navigation, ordered by address space and offset.
    /// This stable order lets source mapping find a branch's fall-through instruction without loading Listing rows.
    std::span<const DecompilationInstructionProvenance> instruction_provenance;
    /// Debugger statement/coverage anchors for instructions without precise Clang markup.
    std::span<const DecompilationDebugInstructionMapping> debug_instruction_mappings;
    /// Exact native operation-to-address provenance used to resolve operation-owned source ranges.
    std::span<const DecompilationPcodeOperationProvenance> pcode_provenance;
    /// Maximum generated source bytes scanned in this call.
    std::size_t maximum_source_bytes{16U * 1024U * 1024U};
    /// Maximum markup nodes accepted by this mapping operation.
    std::size_t maximum_nodes{250000U};
    /// Maximum function instructions inspected to build branch-neighbor mappings.
    std::size_t maximum_function_instructions{1000000U};
    /// Maximum typed navigation records returned after source locations are resolved.
    std::size_t maximum_navigation_entries{250000U};
    /// Maximum number of distinct node, address, and statement ranges returned.
    std::size_t maximum_output_entries{250000U};
    /// Maximum aggregate source-span bytes examined by markup text searches.
    std::size_t maximum_search_work_bytes{512U * 1024U * 1024U};
};

/// Supplies one already-resolved local, parameter, or direct-call spelling for batched source-token mapping.
struct SourceMaterializationFunctionSymbolCandidate final {
    /// Exact source identifier spelling to search for.
    std::string token;
    /// Stable entity identity consumed by editor navigation.
    std::string entity_id;
    /// Entity kind serialized by the existing source-map adapter.
    SourceMaterializationEntityKind entity_kind{SourceMaterializationEntityKind::local};
    /// Current user-visible symbol name, which may differ from the sanitized C++ token.
    std::string name;
    /// Whether the service should map this local's declaration and declarator type ranges as well as occurrences.
    bool map_local_declaration{};
    /// Canonical type identity attached to declaration type ranges when known.
    std::optional<std::string> type_id;
};

/// Requests one bounded, single-pass identifier map over an exact generated function source buffer.
struct SourceMaterializationFunctionSymbolMapRequest final {
    /// Exact generated source text whose code identifiers are searched.
    std::string_view source;
    /// Effective emitted function name used to locate local declarations; empty disables declaration-range mapping.
    std::string_view function_name;
    /// Resolved names and stable IDs; their string views remain borrowed for this synchronous call only.
    std::span<const SourceMaterializationFunctionSymbolCandidate> candidates;
    /// Maximum generated source bytes admitted to this scan.
    std::size_t maximum_source_bytes{64U * 1024U * 1024U};
    /// Maximum candidate count admitted to this scan.
    std::size_t maximum_candidates{16384U};
    /// Maximum aggregate token bytes inserted into the bounded search automaton.
    std::size_t maximum_candidate_bytes{64U * 1024U};
    /// Maximum typed mapping records returned by this operation.
    std::size_t maximum_output_entries{250000U};
    /// Maximum copied identity and name bytes retained in the returned mappings.
    std::size_t maximum_output_bytes{16U * 1024U * 1024U};
};

/// Supplies one emitted variable spelling and its effective type for function member-access mapping.
struct SourceMaterializationFunctionVariableTypeCandidate final {
    /// Exact C++ identifier spelling emitted for the parameter or local variable.
    std::string token;
    /// Canonical root type identity used to resolve pointer, array, and typedef wrappers.
    std::string type_id;
};

/// Supplies the effective root type for one native decompiler varnode identity.
struct SourceMaterializationFunctionVarnodeTypeCandidate final {
    /// Native create index referenced by markup-node varnode links.
    std::uint32_t create_index{};
    /// Effective project type after parameter, committed-local, and live-overlay resolution.
    std::string type_id;
};

/// Supplies one already-located native markup field token and its markup-node identity.
struct SourceMaterializationFunctionFieldTokenCandidate final {
    /// Native markup node carrying this field token and optional ownership links.
    std::uint64_t markup_node_id{};
    /// Exact start byte of the field token in the generated function source.
    std::size_t start_offset{};
    /// Exclusive end byte of the field token in the generated function source.
    std::size_t end_offset{};
    /// Native or emitted field spelling used to resolve the canonical field in its owner type.
    std::string name;
    /// Optional pre-resolved root type identity. Empty asks the service to follow markup parents to a typed varnode.
    std::string root_type_id;
    /// Optional native field offset used to disambiguate same-named fields.
    std::optional<std::int64_t> field_offset;
};

/// Resolves direct variable member accesses to canonical type-field identities without RPC or project-storage access.
struct SourceMaterializationFunctionMemberAccessMapRequest final {
    /// Exact generated function source text whose member expressions are mapped.
    std::string_view source;
    /// First byte of the function body; declaration text and generated includes are not scanned.
    std::size_t search_start{};
    /// Emitted local and parameter spellings in precedence order (parameters before locals for duplicate names).
    std::span<const SourceMaterializationFunctionVariableTypeCandidate> variables;
    /// Native markup nodes used to resolve field-owner varnodes through parent links.
    std::span<const DecompilationMarkupNode> markup_nodes;
    /// Effective types indexed by native varnode create index.
    std::span<const SourceMaterializationFunctionVarnodeTypeCandidate> varnode_types;
    /// Native markup field tokens whose byte ranges are already known but whose canonical field identity is not.
    std::span<const SourceMaterializationFunctionFieldTokenCandidate> markup_fields;
    /// Bounded indexed lookup for each canonical type in a variable's wrapper chain.
    std::function<const DataTypeDescriptor*(std::string_view)> find_type;
    /// Maximum source bytes admitted to this operation.
    std::size_t maximum_source_bytes{64U * 1024U * 1024U};
    /// Maximum variable candidates admitted to this operation.
    std::size_t maximum_candidates{16384U};
    /// Maximum aggregate candidate token and type-identity bytes.
    std::size_t maximum_candidate_bytes{64U * 1024U};
    /// Maximum markup nodes indexed while resolving native field ownership.
    std::size_t maximum_markup_nodes{250000U};
    /// Maximum native varnode-to-type identities used for field ownership.
    std::size_t maximum_varnode_types{250000U};
    /// Maximum wrapper types followed for one access.
    std::size_t maximum_type_depth{128U};
    /// Maximum typed field mappings returned.
    std::size_t maximum_output_entries{250000U};
    /// Maximum copied output identity and name bytes.
    std::size_t maximum_output_bytes{16U * 1024U * 1024U};
};

/// Requests typed mappings for the exact emitted bytes of one generated type header.
struct SourceMaterializationTypeFileMapRequest final {
    /// Exact UTF-8 source bytes for the selected file generation.
    std::string_view source;
    /// Canonical type descriptors in the selected file and its bounded include closure.
    std::span<const DataTypeDescriptor> types;
    /// File identity, path, generation, and explicit map budgets.
    SourceMaterializationSourceMapContext context;
};

/// Requests typed ranges for the namespace declarations emitted for one canonical function namespace.
struct SourceMaterializationNamespaceMapRequest final {
    /// Exact UTF-8 source bytes for the selected generated file.
    std::string_view source;
    /// Current canonical namespace path represented by the function metadata.
    std::string current_namespace_path;
    /// Exact sanitized namespace path emitted in the selected generated file.
    std::string emitted_namespace_path;
    /// File identity, path, generation, and explicit map budgets.
    SourceMaterializationSourceMapContext context;
};

/// One canonical namespace prefix and its exact source-safe spelling in a selected generated file.
struct SourceMaterializationNamespaceMapTarget final {
    /// Current canonical namespace path resolved from the project namespace catalog.
    std::string current_namespace_path;
    /// Exact sanitized namespace path emitted in the selected generated file.
    std::string emitted_namespace_path;
    /// Stable identity used by namespace rename operations.
    NamespaceId namespace_id;
};

/// Requests one-pass namespace mapping for a bounded generated file with multiple canonical namespace paths.
struct SourceMaterializationNamespaceBatchMapRequest final {
    /// Exact UTF-8 source bytes for the selected generated file.
    std::string_view source;
    /// Distinct canonical prefixes represented in the file, already resolved to stable IDs.
    std::span<const SourceMaterializationNamespaceMapTarget> targets;
    /// File identity, path, generation, and explicit map budgets.
    SourceMaterializationSourceMapContext context;
};

/// Requests typed mappings for one function declaration and its bounded type closure.
struct SourceMaterializationFunctionDeclarationMapRequest final {
    /// Exact source bytes that contain the declaration.
    std::string_view source;
    /// Canonical function whose identity and name are represented by the declaration.
    const FunctionSnapshot* function{};
    /// Effective source signature, when one was recovered or selected for this generation.
    const std::optional<FunctionSignature>* signature{};
    /// Canonical types referenced by the declaration and its bounded include closure.
    std::span<const DataTypeDescriptor> types;
    /// File identity, path, generation, and explicit map budgets.
    SourceMaterializationSourceMapContext context;
    /// First byte eligible for declaration-token searches.
    std::size_t search_start{};
    /// Original signature used to preserve editable comment labels during reconstructed-type mapping.
    const FunctionSignature* comment_signature{};
    /// Whether function and parameter declaration tokens are mapped.
    bool include_prototype{true};
    /// Whether editable function and parameter comments are mapped.
    bool include_comments{true};
};

/// Requests source-line alignment for one function member composed inside a grouped generated file.
struct SourceMaterializationComposedMemberLineMapRequest final {
    /// Exact standalone source bytes used to produce the member's original map.
    std::string_view source;
    /// Whether composition removes header-only `#pragma once` lines.
    bool header{};
    /// Whether composition removes namespace wrapper lines.
    bool strip_namespace{};
    /// Namespace whose wrappers are removed when `strip_namespace` is set.
    std::string_view name_space;
    /// Maximum source bytes admitted for this line map.
    std::size_t maximum_source_bytes{64U * 1024U * 1024U};
    /// Maximum source lines admitted for this line map.
    std::size_t maximum_lines{1000000U};
};

/// Supplies the bounded canonical inputs needed to render or compose one generated source file.
struct SourceMaterializationInput final {
    /// Project identity that namespaces every entity and generation in this request.
    std::string project_id;
    /// Captured project revision; per-entity and dependency epochs remain authoritative for cache validity.
    std::uint64_t project_revision{};
    /// Pointer width of the target architecture, used to infer natural C++ pointer and pointer-array sizes.
    /// Zero leaves pointer widths unknown and preserves conservative byte overlays.
    std::uint32_t target_pointer_size{};
    /// Target compiler's native wchar_t width, used for imported built-in spelling mismatches.
    /// Zero leaves wchar_t width unknown and preserves conservative byte overlays.
    std::uint32_t target_wchar_size{};
    /// Monotonic output generation assigned by the publisher for this physical file.
    std::uint64_t file_generation{};
    /// File layout and membership selected for this composition.
    GeneratedSourceFile file;
    /// Typed authoritative identity for this output; an empty ID falls back to `file.id` as a generated layout.
    SourceFileIdentity source_identity;
    /// The matching declaration header for implementation files, when the layout uses a non-default path.
    std::string paired_header_relative_path;
    /// Whether implementations include `paired_header_relative_path` or the conventional sibling `.h` file.
    /// Set false when the selected artifact sources already carry their own declaration includes.
    bool include_paired_header{true};
    /// Other exact generated headers referenced by this file's selected entity closure.
    std::vector<GeneratedSourceFile> dependency_files;
    /// Relevant type descriptors for this file and its required include closure only.
    std::vector<DataTypeDescriptor> types;
    /// Type-file bindings required to resolve the selected type/include closure.
    std::vector<DataTypeFileBinding> type_files;
    /// Globals assigned to this physical file or shard.
    std::vector<GeneratedGlobalSymbol> globals;
    /// Function snapshots assigned to this physical file.
    std::vector<FunctionSnapshot> functions;
    /// Durable native dependency snapshots for function members, loaded in bounded identity batches by runtime.
    std::vector<SourceFunctionDependencySnapshot> function_dependencies;
    /// Durable native results for requested functions, matched by stable function identity.
    std::vector<Decompilation> decompilations;
    /// Already-built source artifacts needed when composition uses runtime artifact presentation overlays.
    std::vector<SourceMaterializationFunctionArtifact> function_artifacts;
    /// Addresses known to contain string data, used to omit string-literal globals from generated declarations.
    std::vector<SourceMaterializationStringAddress> string_data_addresses;
    /// Additional generated-file identities that this file must include, such as later global shards.
    std::vector<std::string> additional_include_file_ids;
    /// Optional one-member replacement supplied by an edit operation before publication.
    std::optional<GeneratedSourceFileMember> replacement_member;
    /// Complete standalone function header used for a replacement member, when present.
    std::string replacement_source;
    /// Source-overlay revision captured with these canonical inputs.
    std::uint64_t overlay_revision{};
    /// Renderer and serialized-input schema version used to produce compatible outputs.
    std::uint32_t renderer_version{1U};
    /// Whether the caller needs typed source-map ranges in addition to generated bytes.
    /// Header publication can disable this to avoid paying map construction costs on write-only paths.
    bool include_source_map{true};
    /// Maximum input bytes admitted to this render operation.
    std::uint64_t maximum_input_bytes{64U * 1024U * 1024U};
    /// Maximum generated bytes admitted for this physical file.
    std::uint64_t maximum_output_bytes{64U * 1024U * 1024U};
    /// Maximum source-map entries retained in the returned result.
    std::uint64_t maximum_map_entries{250000U};
};

} // namespace recode::core
