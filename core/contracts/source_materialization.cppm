// Module purpose: This module defines the backend-independent contract for source generation and mapping.
// Runtime supplies bounded project snapshots and owns task scheduling and persistence around the service result.
export module recode.core.contracts.source_materialization;

import recode.core.source_materialization_input;
import recode.core.source_materialization_output;
import recode.core.source_materialized_file;
import recode.core.source_materialization;
import recode.core.identifiers;
import recode.core.address;
import recode.core.generated_source;
import recode.core.source_materialization_high_pcode;
import recode.core.data_type;
import recode.core.function;
import recode.core.function_signature;
import recode.core.contracts.pcode_decoder;
import recode.core.bytes;
import recode.core.decoded_instruction;
import recode.core.source_map_entry;
import recode.core.generated_global_symbol;
import recode.core.diagnostics;
import std;

export namespace recode::core::contracts {

/// Maximum persisted typed source-map entries returned by one runtime ordinal-page request.
inline constexpr std::size_t maximum_source_materialization_map_page_size{256U};
inline constexpr std::size_t maximum_source_materialization_map_filter_size{128U};
inline constexpr std::size_t maximum_source_materialization_mapping_line_filter_size{128U};
inline constexpr std::size_t maximum_source_materialization_line_function_candidates{512U};
inline constexpr std::size_t maximum_source_materialization_owner_map_entries{250000U};
inline constexpr std::size_t maximum_source_materialization_selection_candidates{250000U};
inline constexpr std::size_t maximum_source_materialization_selection_results{256U};

/// Describes a direct-call parameter that is a one-member aggregate wrapping an object pointer.
/// The source rewrite uses aggregate initialization only when the emitted argument already carries this exact
/// member-pointer spelling, preserving the recovered ABI without inventing a generic call adapter.
struct SourceMaterializationAggregatePointerArgument final {
    std::size_t parameter_index{};
    std::string aggregate_type_spelling;
    std::string member_pointer_type_spelling;
};

/// Runtime-owned provider that enriches a bounded materialization input with indexed project/native facts.
/// Implementations must query only the entities already selected by the input and honor cancellation.
class ISourceMaterializationInputProvider {
public:
    virtual ~ISourceMaterializationInputProvider() = default;

    /// Loads missing revision-pinned facts needed by the selected file without changing canonical project state.
    /// @param input Mutable bounded seed assembled for one physical source file.
    /// @param stop Cooperative cancellation signal checked between provider batches.
    /// @return Success with derived snapshots appended to `input`, or a typed query/resource diagnostic.
    [[nodiscard]] virtual Result<void> populate(SourceMaterializationInput& input,
                                                std::stop_token stop) const = 0;
};

/// Runtime port for bounded project services used by MASM/source capture outside the RPC transport.
/// The port deliberately exposes request-scoped reads only; it does not expose a project session or SQL handle.
class ISourceMaterializationRuntimeAccess {
public:
    virtual ~ISourceMaterializationRuntimeAccess() = default;

    /// Reads the indexed maximum revision of any published generated-source file.
    [[nodiscard]] virtual Result<std::uint64_t> latest_source_file_project_revision() const = 0;
    /// Reads the indexed maximum per-file generation so a reopened runtime can restore monotonic publication IDs.
    [[nodiscard]] virtual Result<std::uint64_t> latest_source_file_generation() const = 0;
    /// Reads typed source-map ranges committed with the current physical-file generation.
    [[nodiscard]] virtual Result<std::optional<SourceMaterializationSourceMapSnapshot>>
    source_file_source_map(const SourceFileIdentity& identity) const = 0;
    /// Reads one bounded ordinal page from the current file-generation map without decoding the whole payload.
    [[nodiscard]] virtual Result<std::optional<SourceMaterializationSourceMapPage>>
    source_file_source_map_page(const SourceFileIdentity& identity,
                                std::span<const SourceMaterializationSourceMapEntity> entity_filter,
                                std::optional<std::uint64_t> after_ordinal, std::size_t limit) const = 0;
    /// Reads one indexed page from a selected function artifact's instruction, coverage, or High-PCode map.
    [[nodiscard]] virtual Result<std::optional<SourceMaterializationFunctionMapPage>>
    source_function_map_page(std::string_view function_identity, SourceMaterializationFunctionMapKind map_kind,
                             std::optional<std::uint64_t> after_ordinal, std::size_t limit) const {
        static_cast<void>(function_identity);
        static_cast<void>(map_kind);
        static_cast<void>(after_ordinal);
        static_cast<void>(limit);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "Indexed function-map pages are unavailable from this runtime"));
    }
    /// Reads a bounded, indexed candidate set containing one cursor in the current generated-file generation.
    [[nodiscard]] virtual Result<std::optional<SourceMaterializationSourceMapSnapshot>>
    source_file_source_map_candidates(const SourceFileIdentity& identity, std::uint32_t line,
                                      std::uint32_t column) const = 0;
    /// Reads function-related ranges intersecting a bounded set of source lines from the current map generation.
    /// The provider must return no more than `limit` entries and deduplicate entries matched by multiple lines.
    [[nodiscard]] virtual Result<std::optional<SourceMaterializationSourceMapSnapshot>>
    source_file_source_map_entries_for_lines(const SourceFileIdentity& identity,
                                             std::span<const std::uint32_t> lines, std::size_t limit) const {
        static_cast<void>(identity);
        static_cast<void>(lines);
        static_cast<void>(limit);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "Indexed source-map line selection is unavailable from this runtime"));
    }
    /// Resolves one type and its declaration owner through indexed project queries for refresh planning.
    [[nodiscard]] virtual Result<SourceMaterializationTypeRefreshContext>
    source_data_type_refresh_context(std::string_view type_id) const = 0;
    /// Resolves one namespace and its bounded current subtree from a single pinned indexed project snapshot.
    [[nodiscard]] virtual Result<SourceMaterializationNamespaceRefreshContext>
    source_namespace_refresh_context(const NamespaceId& namespace_id, std::string_view current_path,
                                     std::size_t maximum_namespaces) const {
        static_cast<void>(namespace_id);
        static_cast<void>(current_path);
        static_cast<void>(maximum_namespaces);
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                           "Namespace refresh context is unavailable from this runtime"));
    }
    [[nodiscard]] virtual Result<std::vector<SourceMaterializationFunctionLinkage>>
    source_file_function_linkages(const SourceFileIdentity& identity) const = 0;
    [[nodiscard]] virtual Result<std::vector<SourceMaterializationFunctionLinkage>>
    source_function_linkages(std::span<const std::string> function_ids) const = 0;
    [[nodiscard]] virtual Result<std::vector<SourceMaterializationGlobalLinkage>>
    source_global_linkages(std::span<const std::string> global_ids) const = 0;
    /// Reads a bounded reverse-dependency page for materialized-source planning.
    [[nodiscard]] virtual Result<SourceMaterializationDependentFunctionPage>
    source_dependent_functions(const SourceEntityDependency& dependency, std::string_view after_function_identity,
                               std::uint32_t limit) const = 0;
    /// Reads the serialized durable artifact for one indexed function identity.
    /// Callers should use this only after bounded dependency lookup; runtime returns the current artifact or empty.
    [[nodiscard]] virtual Result<std::optional<std::string>>
    source_durable_artifact_json(std::string_view function_identity) const = 0;
    [[nodiscard]] virtual Result<Bytes> read_project_memory(Address address, std::size_t size) const = 0;
    [[nodiscard]] virtual Result<DecodedInstruction>
    decode_instruction(const DecodeRequest& request) const = 0;
};

/// Defines the pure source-materialization boundary used by runtime RPC adapters and background workers.
class ISourceMaterializationService {
public:
    /// Owns the service interface lifetime through its virtual destructor.
    virtual ~ISourceMaterializationService() = default;

    /// Renders one bounded file request from a revision-pinned canonical/native input set.
    /// @param input Selected file membership and relevant type, global, function, and decompilation facts.
    /// @param stop Cooperative cancellation signal checked during expensive rendering or graph traversal.
    /// @return Generated files and maps, or a typed core diagnostic when the input cannot be rendered safely.
    /// @post The implementation performs no project-wide query, persistence, RPC serialization, or file publication.
    [[nodiscard]] virtual Result<SourceMaterializationOutput>
    materialize(const SourceMaterializationInput& input, std::stop_token stop) const = 0;

    /// Runs the runtime input provider before rendering one file generation.
    /// @param input Mutable, already bounded file input; providers may append revision-pinned derived snapshots.
    /// @param provider Runtime implementation for indexed project and native-artifact reads.
    /// @param stop Cooperative cancellation signal shared by provider and renderer stages.
    /// @return Rendered files after provider enrichment, or the first provider/render diagnostic.
    [[nodiscard]] virtual Result<SourceMaterializationOutput>
    materialize(SourceMaterializationInput& input, const ISourceMaterializationInputProvider& provider,
                std::stop_token stop) const = 0;

    /// Reads one bounded page from the persisted map of a generated file through runtime-owned indexed access.
    /// Keeping page policy here prevents transport handlers from becoming materialization query coordinators.
    [[nodiscard]] virtual Result<std::optional<SourceMaterializationSourceMapPage>>
    source_map_page(const ISourceMaterializationRuntimeAccess& runtime, const SourceFileIdentity& identity,
                    std::span<const SourceMaterializationSourceMapEntity> entity_filter,
                    std::optional<std::uint64_t> after_ordinal, std::size_t limit) const = 0;

    /// Reads one bounded semantic map page through indexed runtime storage.
    [[nodiscard]] virtual Result<std::optional<SourceMaterializationFunctionMapPage>>
    source_function_map_page(const ISourceMaterializationRuntimeAccess& runtime,
                             std::string_view function_identity, SourceMaterializationFunctionMapKind map_kind,
                             std::optional<std::uint64_t> after_ordinal, std::size_t limit) const = 0;

    /// Collects one bounded indexed owner-filtered selection while validating that every page belongs to one map
    /// generation. `maximum_entries` caps returned owner ranges; each provider call remains limited to one page.
    [[nodiscard]] virtual Result<std::optional<SourceMaterializationSourceMapOwnerEntries>>
    source_map_entries_for_owner(const ISourceMaterializationRuntimeAccess& runtime,
                                 const SourceFileIdentity& identity, SourceMaterializationEntityKind entity_kind,
                                 std::string_view owner_id, std::size_t maximum_entries) const = 0;

    /// Loads indexed candidates for one cursor and applies the service's most-specific-range policy.
    [[nodiscard]] virtual Result<std::optional<SourceMaterializationSourceMapCursor>>
    source_map_cursor(const ISourceMaterializationRuntimeAccess& runtime, const SourceFileIdentity& identity,
                      std::uint32_t line, std::uint32_t column) const = 0;

    /// Resolves function owners for selected implementation lines from persisted generated-source metadata.
    /// Runtime returns a bounded indexed range set; the service validates its generation and selects function bodies.
    [[nodiscard]] virtual Result<std::optional<std::vector<std::string>>>
    source_map_function_owners_for_lines(const ISourceMaterializationRuntimeAccess& runtime,
                                         const SourceFileIdentity& identity,
                                         std::span<const std::uint32_t> lines,
                                         std::size_t maximum_owners) const = 0;

    /// Selects candidates that contain one editor selection, ordered by narrowest range and selectable status.
    /// The candidate list and result count are bounded independently of the project catalog.
    [[nodiscard]] virtual Result<SourceMaterializationRangeSelection>
    select_source_map_ranges(std::span<const SourceMaterializationRangeCandidate> candidates,
                             SourceMaterializationSelectionRange selection, std::size_t maximum_results) const = 0;

    /// Selects map candidates that intersect a bounded set of document lines, preserving source order.
    [[nodiscard]] virtual Result<SourceMaterializationRangeSelection>
    select_source_map_lines(std::span<const SourceMaterializationRangeCandidate> candidates,
                            std::span<const std::uint32_t> lines, std::size_t maximum_results) const = 0;

    /// Plans the indexed refresh seeds for a changed data type after runtime has resolved its current generated
    /// declaration owner. Runtime retains queue admission and conservatively expands incomplete dependency coverage.
    [[nodiscard]] virtual Result<SourceMaterializationRefreshPlan>
    plan_data_type_refresh(const ISourceMaterializationRuntimeAccess& runtime,
                           std::string_view type_id) const = 0;

    /// Plans direct work for one selected function without deciding queue policy or force-native behavior.
    [[nodiscard]] virtual Result<SourceMaterializationRefreshPlan>
    plan_function_refresh(const SourceMaterializationFunctionRefreshRequest& request) const = 0;

    /// Plans one global presentation refresh from aliases, owner and dependency coverage captured by runtime.
    /// Both requested and canonical IDs are retained as dependency seeds when they differ.
    [[nodiscard]] virtual Result<SourceMaterializationRefreshPlan>
    plan_global_symbol_refresh(const SourceMaterializationGlobalRefreshRequest& request) const = 0;

    /// Plans namespace rename spelling and refresh seeds from one revision-pinned runtime namespace context.
    [[nodiscard]] virtual Result<SourceMaterializationNamespaceRenameRefreshPlan>
    plan_namespace_rename_refresh(const ISourceMaterializationRuntimeAccess& runtime,
                                  const SourceMaterializationNamespaceRenameRequest& request) const = 0;

    /// Selects the paired source paths for one bounded function using the canonical namespace/address layout policy.
    [[nodiscard]] virtual Result<SourceMaterializationFunctionSourcePaths>
    function_source_paths(const FunctionSnapshot& function, std::size_t project_function_count) const = 0;

    /// Parses and composes one function-only generated file from stable member blocks and selected replacements.
    /// Marker validation, block replacement, and emitted ordering belong to materialization policy; runtime may
    /// supply the existing bounded file contents and a database-derived member order.
    [[nodiscard]] virtual Result<std::string> compose_function_file_blocks(
        const GeneratedSourceFile& file, std::string_view existing_content,
        std::span<const GeneratedSourceFileMember> ordered_members,
        const std::map<std::string, std::string, std::less<>>& replacement_blocks) const = 0;

    /// Extracts selected global blocks and generation-owned metadata from one rendered definition companion.
    /// Runtime supplies only the bounded companion, selected IDs, indexed namespace fallback, and declaration owner.
    [[nodiscard]] virtual Result<SourceMaterializationGlobalDefinitionFragments>
    extract_global_definition_fragments(
        const SourceMaterializedFile& companion, std::span<const std::string> selected_global_ids,
        const std::map<std::string, std::string, std::less<>>& namespace_fallbacks,
        const SourceFileIdentity& declaration_file) const = 0;

    /// Composes selected global definition fragments into one physical implementation generation.
    /// Includes, block markers, source-map line rebasing, ABI identities, and dependency merging are service policy.
    [[nodiscard]] virtual Result<SourceMaterializedFile> compose_global_definition_file(
        SourceMaterializationGlobalDefinitionCompositionRequest request) const = 0;

    /// Combines two bounded render products into one physical implementation generation.
    /// Includes are deduplicated at file scope, global source-map lines and generation are aligned to the final bytes,
    /// and dependencies plus function/global ABI identities are merged without project queries or publication.
    [[nodiscard]] virtual Result<SourceMaterializedFile> compose_implementation_with_global_definitions(
        SourceMaterializationImplementationCompositionRequest request, std::stop_token stop) const = 0;

    /// Selects candidate functions whose first explicit parameter is a pointer to the requested structure.
    /// @param request Candidate functions and pointer descriptors already selected by bounded runtime queries.
    /// @return Sorted indices into `candidate_functions`, preserving the caller's snapshots without copying them.
    [[nodiscard]] virtual Result<std::vector<std::size_t>>
    select_structure_method_candidates(const SourceMaterializationStructureMethodSelectionRequest& request) const = 0;

    /// Expands selected structure methods into their shared-header declaration and implementation definition roles.
    [[nodiscard]] virtual Result<std::vector<GeneratedSourceFileMember>>
    structure_method_members(const SourceMaterializationStructureMethodMemberRequest& request) const = 0;

    /// Chooses the default generated file pair for a structure, or carries a runtime-validated custom header path.
    [[nodiscard]] virtual Result<SourceMaterializationStructureMethodFilePaths>
    structure_method_file_paths(const DataTypeDescriptor& type,
                                std::optional<std::string_view> validated_header_path = std::nullopt) const = 0;

    /// Plans declaration/definition membership moves without querying or mutating project state.
    /// Runtime supplies bounded owner and file snapshots, then commits the returned plan under its revision fence.
    [[nodiscard]] virtual Result<SourceMaterializationStructureMethodFilePlan>
    plan_structure_method_files(const SourceMaterializationStructureMethodFilePlanRequest& request) const = 0;

    /// Recovers one function ABI from bounded native decompiler C using caller-provided project type lookups.
    /// Generated ReCode C++ must use the typed signature captured by its emitter and must never use this parser.
    [[nodiscard]] virtual Result<std::optional<SourceMaterializationFunctionSignatureRecovery>>
    recover_function_signature(const SourceMaterializationFunctionSignatureRecoveryRequest& request) const = 0;

    /// Merges artifact and project globals, selects one stable declaration per address, and reports duplicate aliases.
    [[nodiscard]] virtual Result<SourceMaterializationGlobalSymbolMerge>
    merge_global_symbols(SourceMaterializationGlobalSymbolMergeRequest request) const = 0;

    /// Resolves bounded generated-global identities through runtime-supplied indexed lookup callbacks.
    /// Synthetic address IDs are grouped into capped address batches and mapped to the preferred project declaration.
    [[nodiscard]] virtual Result<SourceMaterializationGlobalSymbolIdentityResolution>
    resolve_global_symbol_identities(
        const SourceMaterializationGlobalSymbolIdentityResolutionRequest& request) const = 0;

    /// Resolves one synthetic or stale global identity using bounded runtime lookups and service-owned selection rules.
    [[nodiscard]] virtual Result<std::string> resolve_global_symbol_identity(
        const SourceMaterializationGlobalCanonicalIdentityRequest& request) const = 0;

    /// Applies the shared name/type overlay precedence for one canonical global and its alias identities.
    [[nodiscard]] virtual Result<void>
    apply_global_symbol_overlay(const SourceMaterializationGlobalSymbolOverlayRequest& request) const = 0;

    /// Normalizes alias and duplicate owners in selected global-header layouts without writing project state.
    [[nodiscard]] virtual Result<SourceMaterializationGlobalShardOwnership>
    normalize_global_shard_ownership(SourceMaterializationGlobalShardOwnershipRequest request) const = 0;

    /// Resolves whether a relative, recode-prefixed, or project-absolute path is a reserved global shard.
    /// Path grammar is materialization policy; callers retain filesystem containment checks in the runtime.
    [[nodiscard]] virtual std::optional<std::size_t>
    global_shard_index_from_path(std::string_view path, std::string_view project_root) const = 0;

    /// Assigns unowned canonical globals to stable, append-only generated header shards.
    [[nodiscard]] virtual Result<SourceMaterializationGlobalShardPlan>
    plan_global_source_shards(SourceMaterializationGlobalShardPlanRequest request) const = 0;

    /// Applies ordered, bounded source-text edits to one generated function artifact.
    /// @param request Source bytes and already-resolved text operations in semantic precedence order.
    /// @return Updated source and whether normalized scoped globals require their generated header.
    [[nodiscard]] virtual Result<SourceMaterializationFunctionTextRewrite>
    rewrite_function_source(SourceMaterializationFunctionTextRewriteRequest request) const = 0;

    /// Qualifies a flattened member access only when a parameter's recovered aggregate type has one unique nested path.
    /// Runtime supplies exact type lookup from its revision-pinned artifact build context.
    [[nodiscard]] virtual Result<std::string> rewrite_nested_parameter_member_paths(
        std::string source, const std::optional<FunctionSignature>& signature,
        std::function<const DataTypeDescriptor*(std::string_view)> find_type,
        std::size_t maximum_source_bytes) const = 0;

    /// Composes one complete function translation unit from an already-rewritten definition and bounded paths.
    /// @param request Function text, resolved project header paths, call targets, and source limits.
    /// @return Exact C++ bytes plus anchors used by the runtime's remaining RPC source-map adaptation.
    [[nodiscard]] virtual Result<SourceMaterializationFunctionSource>
    compose_function_source(SourceMaterializationFunctionSourceRequest request) const = 0;

    /// Resolves the MSVC x64 linker identity from the exact emitted function name and ABI facts.
    /// @param request Emitted qualified name, C-linkage state, and effective signature captured during generation.
    /// @param types Bounded type closure captured for this generated file.
    /// @return Linker identity or a diagnostic when the signature is unsupported; never invents a public fallback.
    [[nodiscard]] virtual Result<SourceMaterializationFunctionLinkage>
    resolve_function_linkage(const SourceMaterializationFunctionLinkageRequest& request,
                             std::span<const DataTypeDescriptor> types) const = 0;

    /// Resolves an emitted global declarator to its MSVC COFF linker identity without parsing C++ text.
    [[nodiscard]] virtual Result<SourceMaterializationGlobalLinkage>
    resolve_global_linkage(const SourceMaterializationGlobalLinkageRequest& request,
                           std::span<const DataTypeDescriptor> types) const = 0;

    /// Reconciles one declaration directly when the caller needs only a prototype-level edit.
    [[nodiscard]] virtual Result<SourceMaterializationFunctionDeclarationRewrite>
    rewrite_function_declaration(std::string source, std::string_view declaration,
                                 std::size_t maximum_source_bytes) const = 0;

    /// Projects stable IDs, labels, use lists, categories, and display text for one native High-Pcode snapshot.
    /// @param request One already-decoded function result and explicit per-function item/output limits.
    /// @param stop Cooperative cancellation checked between bounded projection batches.
    /// @return Typed presentation values in the same order as the native varnode and operation arrays.
    [[nodiscard]] virtual Result<SourceMaterializationHighPcodeProjection>
    project_high_pcode(const SourceMaterializationHighPcodeProjectionRequest& request,
                       std::stop_token stop) const = 0;

    /// Finds native markup and address-token ranges in one exact generated function source buffer.
    /// @param request Bounded source text plus pre-resolved markup spellings and borrowed provenance spans.
    /// @return Byte ranges used by runtime to construct RPC DTOs and remaining instruction mappings.
    [[nodiscard]] virtual Result<SourceMaterializationFunctionMarkupMap>
    map_function_markup(const SourceMaterializationFunctionMarkupRequest& request) const = 0;

    /// Selects the most specific typed source-map range containing one editor cursor.
    /// @param entries Typed mappings already built for one bounded generated document.
    /// @param line Zero-based source line.
    /// @param column Zero-based source column in the mapping's coordinate encoding.
    /// @return Index of the selected mapping, or no value when the cursor is outside every mapped range.
    [[nodiscard]] virtual Result<std::optional<std::size_t>>
    resolve_source_cursor(std::span<const SourceMapEntry> entries, std::uint32_t line,
                          std::uint32_t column) const = 0;

    /// Maps one exact generated type-header buffer without exposing the service's source-map implementation.
    [[nodiscard]] virtual Result<std::vector<SourceMapEntry>>
    map_type_declarations(const SourceMaterializationTypeDeclarationMapRequest& request) const = 0;

    /// Maps namespace declaration tokens for one canonical function namespace in exact generated-file bytes.
    [[nodiscard]] virtual Result<std::vector<SourceMapEntry>>
    map_namespace_declarations(const SourceMaterializationNamespaceMapRequest& request) const = 0;

    /// Maps namespace declaration tokens for several canonical namespace paths in one source pass.
    [[nodiscard]] virtual Result<std::vector<SourceMapEntry>>
    map_namespace_declarations_batch(const SourceMaterializationNamespaceBatchMapRequest& request) const = 0;

    /// Maps one exact function declaration and its typed signature/comment facets.
    [[nodiscard]] virtual Result<std::vector<SourceMapEntry>>
    map_function_declaration(const SourceMaterializationFunctionDeclarationMapRequest& request) const = 0;

    /// Aligns standalone function ranges with the lines remaining after grouped-file composition.
    [[nodiscard]] virtual Result<std::vector<std::uint32_t>> map_composed_member_source_lines(
        const SourceMaterializationComposedMemberLineMapRequest& request) const = 0;

    /// Maps resolved local and parameter identifiers in one generated function source pass.
    /// @param request Bounded source bytes and already-resolved candidate identities.
    /// @return Exact identifier ranges, excluding comments, character/string literals, and longer identifiers.
    [[nodiscard]] virtual Result<std::vector<SourceMaterializationFunctionSymbolMapping>>
    map_function_symbols(const SourceMaterializationFunctionSymbolMapRequest& request) const = 0;

    /// Maps direct variable member accesses to fields through pointer, array, and typedef type wrappers.
    /// @param request Exact generated source, emitted variable/type candidates, and indexed type lookup.
    /// @return Typed field ranges, skipping comments, literals, unresolved types, and non-member expressions.
    [[nodiscard]] virtual Result<std::vector<SourceMaterializationFunctionFieldMapping>>
    map_function_member_accesses(const SourceMaterializationFunctionMemberAccessMapRequest& request) const = 0;

    /// Aligns one generated artifact's source lines with the currently published bytes of its corresponding file.
    /// @param source Exact bounded standalone source used to build existing byte and instruction maps.
    /// @param document Exact bounded published document, including file-level composition changes.
    /// @param maximum_bytes Maximum byte size admitted for either input.
    /// @param maximum_lines Maximum number of source or document lines admitted.
    /// @return A monotonic source-line to document-line map, including bounded fallback positions for removed lines.
    [[nodiscard]] virtual Result<std::vector<std::uint32_t>>
    map_document_source_lines(std::string_view source, std::string_view document, std::size_t maximum_bytes,
                              std::size_t maximum_lines) const = 0;

    /// Sanitizes one source identifier using the service's stable C++ keyword and punctuation policy.
    [[nodiscard]] virtual std::string source_identifier(std::string_view value) const = 0;

    /// Plans one namespace rename while preserving its parent path and applying the emitted C++ identifier policy.
    [[nodiscard]] virtual Result<SourceMaterializationNamespaceRenamePlan>
    plan_namespace_rename(std::string_view current_path, std::string_view requested_name) const = 0;

    /// Sanitizes a function leaf name while preserving namespace metadata in the function snapshot.
    [[nodiscard]] virtual std::string source_function_identifier(std::string_view value) const = 0;

    /// Builds a namespace-qualified global spelling from the imported name, namespace, and stable identity.
    [[nodiscard]] virtual std::string source_global_qualified_name(std::string_view name,
                                                                   std::string_view name_space,
                                                                   std::string_view stable_id) const = 0;

    /// Selects the emitted qualified name or basename for one free function or member function.
    [[nodiscard]] virtual std::string source_function_declaration_name(std::string_view name,
                                                                        std::string_view name_space,
                                                                        bool member_function) const = 0;

    /// Builds one source declarator from a bounded caller-supplied type lookup.
    [[nodiscard]] virtual std::string render_source_type_declaration(
        std::string_view type_id, std::string declarator,
        const std::function<const DataTypeDescriptor*(std::string_view)>& find_type) const = 0;

    /// Rewrites identifier tokens in one already-bounded markup string.
    [[nodiscard]] virtual std::string replace_source_identifier(std::string source, std::string_view old_name,
                                                                 std::string_view new_name) const = 0;

    /// Returns the canonical namespace-qualified spelling of one function snapshot.
    [[nodiscard]] virtual std::string qualified_function_name(const FunctionSnapshot& function) const = 0;

    /// Checks whether one native markup spelling represents the supplied direct callee.
    [[nodiscard]] virtual bool function_name_matches(std::string_view spelling, const FunctionSnapshot& function,
                                                     std::string_view source_name_alias) const = 0;

    /// Returns distinct source-call spellings used when mapping one direct callee.
    [[nodiscard]] virtual std::vector<std::string> function_call_spellings(
        const FunctionSnapshot& function, std::string_view source_name_alias) const = 0;

    /// Qualifies direct calls to one namespaced callee in the bounded generated function body.
    virtual void qualify_namespaced_calls(std::string& source, std::size_t body_start,
                                          const FunctionSnapshot& callee,
                                          std::string_view source_qualified_name = {}) const = 0;

    /// Repairs lambda call-operator addresses whose archive owner scope is absent from the generated lambda type.
    [[nodiscard]] virtual bool rewrite_lambda_operator_address_qualifiers(std::string& source,
                                                                          std::size_t body_start) const = 0;

    /// Restores C's writable-string-literal argument conversion for mutable character-pointer parameters.
    [[nodiscard]] virtual bool rewrite_character_string_literal_arguments(
        std::string& source, std::size_t body_start, const FunctionSnapshot& callee,
        std::string_view source_name_alias, const std::vector<std::string>& parameter_type_spellings) const = 0;

    /// Restores C writable-string-literal assignment to local mutable character pointers.
    [[nodiscard]] virtual bool rewrite_character_string_literal_pointer_assignments(std::string& source,
                                                                                     std::size_t body_start) const = 0;

    /// Matches the host CRT's non-throwing ABI for the recovered `_msize_base` implementation.
    [[nodiscard]] virtual bool rewrite_host_msize_base_exception_spec(std::string& source) const = 0;

    /// Converts C integer-zero casts to value-initialization for selected complete aggregate types.
    [[nodiscard]] virtual bool rewrite_zero_integer_casts_to_aggregate_types(
        std::string& source, const std::vector<std::string>& aggregate_type_spellings) const = 0;

    /// Replaces a C integer-zero assignment only when its direct destination is a known aggregate global.
    [[nodiscard]] virtual bool rewrite_zero_assignments_to_aggregate_globals(
        std::string& source, const std::vector<std::string>& aggregate_global_spellings) const = 0;

    /// Adapts only direct calls whose recovered argument count conflicts with the callee's current prototype.
    /// The call site uses an explicit function-pointer cast with the recovered return type and ABI.
    [[nodiscard]] virtual bool rewrite_mismatched_direct_call_arities(
        std::string& source, std::size_t body_start, const FunctionSnapshot& callee,
        std::string_view source_name_alias, bool has_aggregate_return_storage = false,
        std::string_view return_type_spelling = {}, std::string_view calling_convention = {},
        std::uint32_t observed_integer_return_width = 0U,
        const std::function<bool(std::string_view)>& unverified_pointer_result_type = {}) const = 0;

    /// Reconstructs an explicit one-member aggregate argument when a native C cast was erased from a direct call.
    [[nodiscard]] virtual bool rewrite_direct_call_aggregate_pointer_arguments(
        std::string& source, std::size_t body_start, const FunctionSnapshot& callee,
        std::string_view source_name_alias,
        std::span<const SourceMaterializationAggregatePointerArgument> arguments) const = 0;

    /// Adds a native object-pointer cast to a verified direct thiscall whose receiver types differ.
    /// Runtime calls this only after resolving both receiver descriptors as pointers to distinct structures.
    [[nodiscard]] virtual bool rewrite_direct_call_receiver_pointer_cast(
        std::string& source, std::size_t body_start, const FunctionSnapshot& callee,
        std::string_view source_name_alias, std::string_view receiver_identifier,
        std::string_view target_pointer_type) const = 0;

    /// Normalizes MSVC/Ghidra quoted scoped-global spellings in one markup string.
    /// @param render_source_namespace Optional renderer matching generated declarations for namespace collisions.
    [[nodiscard]] virtual bool sanitize_scoped_msvc_global_names(
        std::string& source,
        const std::function<std::string(std::string_view)>& render_source_namespace = {}) const = 0;
};

} // namespace recode::core::contracts
