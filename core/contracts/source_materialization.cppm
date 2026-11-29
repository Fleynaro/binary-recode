// Module purpose: This module defines the backend-independent contract for source generation and mapping.
// Runtime supplies bounded project snapshots and owns task scheduling and persistence around the service result.
export module recode.core.contracts.source_materialization;

import recode.core.source_materialization_input;
import recode.core.source_materialization_output;
import recode.core.generated_source;
import recode.core.source_materialization_high_pcode;
import recode.core.data_type;
import recode.core.function;
import recode.core.function_signature;
import recode.core.source_map_entry;
import recode.core.generated_global_symbol;
import recode.core.diagnostics;
import std;

export namespace recode::core::contracts {

/// Describes a direct-call parameter that is a one-member aggregate wrapping an object pointer.
/// The source rewrite uses aggregate initialization only when the emitted argument already carries this exact
/// member-pointer spelling, preserving the recovered ABI without inventing a generic call adapter.
struct SourceMaterializationAggregatePointerArgument final {
    std::size_t parameter_index{};
    std::string aggregate_type_spelling;
    std::string member_pointer_type_spelling;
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

    /// Recovers one function ABI from a bounded generated definition using caller-provided project type lookups.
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
        std::string_view return_type_spelling = {}, std::string_view calling_convention = {}) const = 0;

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
