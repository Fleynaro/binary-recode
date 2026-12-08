// Module purpose: This module carries one bounded, revision-pinned set of source-rendering inputs.
// Callers provide only the selected file or entity closure; project-wide hydration is outside this value's contract.
export module recode.core.source_materialization_input;

import recode.core.data_type;
import recode.core.bytes;
import recode.core.decompilation;
import recode.core.function;
import recode.core.instruction;
import recode.core.generated_global_symbol;
import recode.core.symbol;
import recode.core.generated_source;
import recode.core.function_signature;
import recode.core.identifiers;
import recode.core.source_materialization;
import recode.core.source_map_entry;
import recode.core.diagnostics;
import std;

export namespace recode::core {

/// Byte order used to decode the initialized bytes of one materialized global.
enum class SourceMaterializationByteOrder : std::uint8_t { little, big };

/// Describes one already-resolved address found in a typed pointer slot.
struct SourceMaterializationPointerTarget final {
    /// Byte offset of the pointer slot from the beginning of its owning global.
    std::uint32_t slot_offset{};
    /// Stable project identity of the referenced function or data global.
    std::string target_id;
    /// Exact generated C++ signature used to select an overloaded project function by address.
    std::string target_function_signature_type;
    /// `function` selects a function declaration; `global` selects an addressable data object.
    GeneratedSourceEntityKind target_kind{GeneratedSourceEntityKind::global};
    /// Fully-qualified C++ spelling, rooted at global scope, after source-name collision handling.
    std::string target_expression;
    /// Generated declaration header which makes `target_expression` visible in a definition file.
    std::string declaration_header_path;
    /// Address-space name and offset used to check the reference against the initialized bytes.
    std::string target_space;
    std::uint64_t target_address{};
    /// When present, the stored pointer value is an RVA relative to this preferred image base instead of a VA.
    std::optional<std::uint64_t> image_relative_base;
    /// Offset within the referenced object when the pointer addresses an interior element or field.
    std::int64_t interior_offset{};
    /// True when the referenced global is emitted as an array object and the address can use array decay.
    bool target_is_array{};
    /// True when the stored pointer is to the whole array object rather than its first element.
    bool target_pointer_to_array{};
    /// True when the target is rendered as a const character array backed by a recovered string snapshot.
    bool target_is_string_storage{};
    /// The target is a generated imported API declaration whose address must be resolved at runtime.
    bool target_is_imported_function{};
    /// True only when runtime verified that the declaration and pointer type are ABI-compatible.
    bool type_compatible{};
};

/// One initialized pointer whose project target is known but cannot be named by an available generated declaration.
struct SourceMaterializationUnresolvedPointer final {
    /// Byte offset of the pointer slot from the beginning of its owning global.
    std::uint32_t slot_offset{};
    /// A concise explanation, rendered as a source comment next to the owning definition.
    std::string comment;
};

/// Bounded, revision-pinned bytes and pointer-resolution evidence for one generated global.
struct SourceMaterializationGlobalInitializer final {
    /// Stable identity of the global described by this snapshot.
    std::string global_id;
    /// Exact bytes read from the project's mapped address space.
    std::vector<std::uint8_t> bytes;
    /// Target byte order used for integer and floating-point decoding.
    SourceMaterializationByteOrder byte_order{SourceMaterializationByteOrder::little};
    /// Pointer width in bytes, captured from the target architecture.
    std::uint32_t pointer_size{};
    /// True when every byte in the declared storage extent was read.
    bool bytes_complete{};
    /// True when the loader proves this object is zero-fill storage with no file-backed bytes.
    bool zero_fill{};
    /// Resolved pointer-slot destinations found from references or indexed address lookup.
    std::vector<SourceMaterializationPointerTarget> pointer_targets;
    /// Known pointer references that cannot currently use generated declarations.
    std::vector<SourceMaterializationUnresolvedPointer> unresolved_pointer_targets;
    /// Runtime findings which must remain visible even when a compileable fallback is emitted.
    std::vector<std::string> diagnostics;
};

/// Identifies one typed pointer field/array element within a bounded global layout.
struct SourceMaterializationPointerSlot final {
    /// Byte offset from the beginning of the global.
    std::uint32_t offset{};
    /// Stable type identity of this pointer descriptor.
    std::string pointer_type_id;
    /// Storage width declared by the pointer descriptor, which can be narrower than the target ABI pointer size
    /// for image-relative encodings such as PE ImageBaseOffset32.
    std::uint32_t storage_width{};
};

/// Binds one decompiler IAT spelling to a verified imported function and its per-library generated adapter header.
struct SourceMaterializationImportedFunctionCall final {
    /// Exact source identifier after `__imp_`, retained so text rewriting cannot guess by prefix alone.
    std::string imported_symbol_name;
    /// Direct C++ function spelling made visible by `library_header_path`.
    std::string call_name;
    /// Original Ghidra library name, used in diagnostics and deterministic grouping.
    std::string library_name;
    /// Project-relative generated adapter header included by this function translation unit.
    std::string library_header_path;
    /// Source spellings for the imported prototype's fixed parameters, used to cast generic native call operands.
    std::vector<std::string> parameter_type_spellings;
    /// Parameter slots whose resolved type is a non-void object pointer, including pointer typedefs.
    std::vector<bool> typed_object_pointer_parameters;
    /// Parameter slots whose resolved type is a pointer, including void pointers and pointer typedefs.
    std::vector<bool> pointer_parameters;
    /// Resolved pointee spellings for pointer parameters, used to avoid casts when a local already has that type.
    std::vector<std::string> pointer_pointee_type_spellings;
    /// Parameter slots whose pointer target is void after resolving typedefs.
    std::vector<bool> void_pointer_parameters;
    /// Whether the verified imported return type is a pointer after resolving typedefs.
    bool pointer_return{};
    /// For a union-valued formal, the unique full-width integral member used when the native caller supplies an
    /// integral value. Empty entries mean the formal does not have one unambiguous scalar representation.
    std::vector<std::string> integral_union_member_names;
    /// For an internal call, matches the emitted callable spelling exactly without performing IAT or name rewrites.
    bool exact_direct_call{};
    /// Exact emitted pointer return type, when known, for adapting an incompatible destination pointer.
    std::string return_pointer_type;
    /// Stable type identity of the actual emitted callable result (not the caller's inferred result).
    std::string return_type_id;
    /// Fixed scalar formals whose resolved storage is exactly one target pointer wide.
    /// Only direct calls with known emitted parameter types use this address conversion.
    std::vector<bool> pointer_width_scalar_parameters;
};

/// Carries one unresolved address label whose native HighVariable metatype proves it is a pointer value.
struct SourceMaterializationFunctionPointerFallback final {
    /// Exact generated source identifier for the unresolved native address label.
    std::string name;
    /// Resolved C++ type spelling for the native pointer, including pointer aliases; never infer this from byte width.
    std::string type_spelling;
};

/// Carries exact backing bytes for an unmodeled, read-only native object referenced through byte slices.
struct SourceMaterializationFunctionByteStorage final {
    /// Emitted identifier proven to refer to the mapped object, not an interior slice.
    std::string name;
    /// Bytes read at the mapped base across the complete native extent; always nonempty.
    Bytes bytes;
};

/// Carries the source and effective signature needed to render one declaration from a captured native artifact.
/// Artifact construction and durable lookup remain outside the renderer; this value contains no RPC/cache types.
struct SourceMaterializationFunctionArtifact final {
    /// Stable function identity matching one declaration membership and FunctionSnapshot.
    std::string function_id;
    /// Canonicalized C++ source produced from the native decompilation artifact.
    std::string source;
    /// Effective signature captured for this rendering generation, including session overlays when applicable.
    std::optional<FunctionSignature> signature;
    /// Verified IAT-to-function bindings used to render direct calls and select per-library headers.
    std::vector<SourceMaterializationImportedFunctionCall> imported_function_calls;
    /// Per-library adapter headers required by the verified import bindings.
    std::vector<std::string> imported_library_header_paths;
    /// Namespace already resolved against project-wide C++ symbol collisions by the runtime caller.
    /// Empty requests the materializer to resolve the namespace from the bounded file inputs itself.
    std::string resolved_namespace;
    /// Native ABI recovery identified an implicit first parameter that points to the result object.
    bool has_hidden_return_parameter{};
    /// Exact source-facing qualified name emitted into the implementation after namespace/name overlays.
    /// Runtime captures this while preparing the artifact; the renderer must not rediscover it from generated C++.
    std::string emitted_qualified_name;
    /// Whether the generated definition has C language linkage.
    bool c_linkage{};
};

/// Requests a linker identity for one function using the same ABI facts used to emit its C++ definition.
struct SourceMaterializationFunctionLinkageRequest final {
    /// Stable function identity used to pair the result with a generated-source member.
    std::string function_id;
    /// Exact emitted qualified C++ name, after namespace and identifier overlays.
    std::string qualified_name;
    /// True when the emitted declaration explicitly uses C language linkage.
    bool c_linkage{};
    /// Effective ABI signature used by emitted C++ when available. A null signature means the structured function
    /// has no recovered prototype yet; the shared MASM resolver then uses the stable empty-prototype decoration.
    /// Borrowed for the synchronous call.
    const FunctionSignature* signature{};
};

/// Describes the exact declarator shape selected while emitting one generated global definition.
struct SourceMaterializationGlobalLinkageRequest final {
    /// Stable global identity matching the generated-file member.
    std::string global_id;
    /// Exact qualified C++ identifier emitted by the renderer.
    std::string qualified_name;
    /// Canonical type identity, empty when the renderer selected its fixed-width storage fallback.
    std::string type_id;
    /// Explicit emitted base type for string and unknown-byte fallback declarations.
    std::string emitted_base_type;
    /// Exact emitted array extents; empty for a scalar or pointer object.
    std::vector<std::uint64_t> array_extents;
    /// Whether the emitted array elements have const qualification.
    bool base_const{};
    /// Pointer indirections around the base element type, preserved from the renderer's type graph.
    std::size_t pointer_depth{};
    /// Known original object extent for structured MASM callers without a usable declared type.
    /// An absent value means the caller supplied exact emitted declarator facts instead.
    std::optional<std::uint32_t> storage_size;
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
    /// Replaces the native spelling of a resolved global, including a compatible existing namespace suffix.
    global_reference,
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
    /// Parameter identifiers already declared with a recovered function-pointer type; their calls stay direct.
    std::vector<std::string> typed_function_pointer_parameters;
    /// Verified imported calls are rewritten to direct names; unresolved imports remain visible for diagnostics.
    std::vector<SourceMaterializationImportedFunctionCall> imported_function_calls;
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

/// Names one expression root whose canonical type can be recovered from the bounded project type closure.
struct SourceMaterializationExpressionRoot final {
    /// Exact source identifier at the start of a member or array expression.
    std::string name;
    /// Stable data-type identity, possibly missing for an address-resolved global declaration.
    std::string type_id;
    /// True only for an address-resolved global with a generated declaration, not a recovered local.
    bool global_declaration{};
};

/// Carries native P-code evidence for an otherwise void-typed pointer expression.
struct SourceMaterializationOpaquePointerFact final {
    /// Exact source identifier assigned to the mapped variable by native HighVariable analysis.
    std::string name;
    /// Byte stride carried by native three-input pointer addition; zero means absent or ambiguous.
    std::uint32_t pointer_stride{};
    /// Uniform direct LOAD/STORE width at the pointer base; zero means absent or ambiguous.
    std::uint32_t direct_access_width{};
};

/// Collects bounded pointer stride and direct memory access facts from one native decompilation.
/// Only facts attached directly to a named HighVariable are returned; ambiguous widths are cleared.
[[nodiscard]] inline std::vector<SourceMaterializationOpaquePointerFact>
source_materialization_opaque_pointer_facts(const Decompilation& decompilation) {
    constexpr std::size_t maximum_varnodes = 250000U;
    constexpr std::size_t maximum_operations = 500000U;
    constexpr std::size_t maximum_named_variables = 32768U;
    if (decompilation.varnode_provenance.size() > maximum_varnodes ||
        decompilation.pcode_provenance.size() > maximum_operations)
        return {};

    std::unordered_map<std::uint32_t, const DecompilationVarnodeProvenance*> varnodes;
    varnodes.reserve(decompilation.varnode_provenance.size());
    for (const auto& varnode : decompilation.varnode_provenance)
        varnodes.try_emplace(varnode.create_index, std::addressof(varnode));

    struct MutableFact final {
        std::uint32_t stride{};
        std::uint32_t direct_width{};
        bool stride_ambiguous{};
        bool direct_width_ambiguous{};
    };
    std::unordered_map<std::string, MutableFact> facts;
    const auto add_fact = [&](std::string_view name) -> MutableFact* {
        if (name.empty())
            return nullptr;
        if (facts.size() >= maximum_named_variables && !facts.contains(std::string{name}))
            return nullptr;
        return std::addressof(facts[std::string{name}]);
    };
    const auto record_unique = [](std::uint32_t value, std::uint32_t& selected, bool& ambiguous) {
        if (value == 0U)
            return;
        if (selected == 0U)
            selected = value;
        else if (selected != value)
            ambiguous = true;
    };

    for (const auto& operation : decompilation.pcode_provenance) {
        if ((operation.opcode == "+" || operation.opcode == "PTRADD" || operation.opcode == "ptradd") &&
            operation.input_varnodes.size() == 3U) {
            const auto base = varnodes.find(operation.input_varnodes[0]);
            const auto stride = varnodes.find(operation.input_varnodes[2]);
            if (base != varnodes.end() && stride != varnodes.end() && stride->second->space == "const" &&
                stride->second->offset > 0U && stride->second->offset <= std::numeric_limits<std::uint32_t>::max()) {
                if (auto* fact = add_fact(base->second->high_variable_name))
                    record_unique(static_cast<std::uint32_t>(stride->second->offset), fact->stride,
                                  fact->stride_ambiguous);
            }
            continue;
        }

        const bool load = operation.opcode == "load" || operation.opcode == "LOAD";
        const bool store = operation.opcode == "store" || operation.opcode == "STORE";
        if ((!load && !store) || operation.input_varnodes.size() < (load ? 2U : 3U))
            continue;
        const auto pointer = varnodes.find(operation.input_varnodes[1]);
        if (pointer == varnodes.end())
            continue;
        std::uint32_t width{};
        if (load) {
            if (operation.output_varnode) {
                const auto output = varnodes.find(*operation.output_varnode);
                if (output != varnodes.end())
                    width = output->second->size;
            }
        } else {
            const auto value = varnodes.find(operation.input_varnodes.back());
            if (value != varnodes.end())
                width = value->second->size;
        }
        if (auto* fact = add_fact(pointer->second->high_variable_name))
            record_unique(width, fact->direct_width, fact->direct_width_ambiguous);
    }

    std::vector<SourceMaterializationOpaquePointerFact> result;
    result.reserve(facts.size());
    for (const auto& [name, fact] : facts) {
        const auto stride = fact.stride_ambiguous ? 0U : fact.stride;
        const auto width = fact.direct_width_ambiguous ? 0U : fact.direct_width;
        if (stride == 0U && width == 0U)
            continue;
        result.push_back({name, stride, width});
    }
    std::ranges::sort(result, {}, &SourceMaterializationOpaquePointerFact::name);
    return result;
}

/// Requests complete source composition for one already-rewritten function translation unit.
/// Project queries and generated-path resolution happen in runtime; include ordering and C++ composition happen here.
struct SourceMaterializationFunctionSourceRequest final {
    /// Function definition after symbol, type, and prototype edits.
    std::string source;
    /// Canonical function name used for namespace wrapping.
    std::string function_name;
    /// Pointer width of emitted C++ declarations; when zero, byte-slice repairs require a known descriptor extent.
    std::uint32_t target_pointer_size{};
    /// Canonical namespace captured from the owning function snapshot.
    std::string function_namespace;
    /// True for member-function declarations that must remain outside namespace wrappers.
    bool member_function{};
    /// Optional signature borrowed only for the duration of the synchronous composition call.
    const FunctionSignature* signature{};
    /// Parameter identifiers already declared with a recovered function-pointer type; their calls stay direct.
    std::vector<std::string> typed_function_pointer_parameters;
    /// The function's own public declaration header, empty when no header is currently generated.
    std::string own_header_path;
    /// Verified imported calls are rewritten again at the final translation-unit boundary.
    std::vector<SourceMaterializationImportedFunctionCall> imported_function_calls;
    /// Typed roots used to recover integral member expressions for necessary C++ pointer conversions.
    std::vector<SourceMaterializationExpressionRoot> expression_roots;
    /// Native pointer arithmetic and direct-memory widths for void-typed expressions in this definition.
    std::vector<SourceMaterializationOpaquePointerFact> opaque_pointer_facts;
    /// Bounded type lookup used with `expression_roots` during this synchronous composition request.
    std::function<const DataTypeDescriptor*(std::string_view)> find_expression_type;
    /// Additional type headers needed by the function body, including local types not declared in its own header.
    std::vector<std::string> function_type_header_paths;
    /// Headers for direct call targets, already resolved to current generated-file paths.
    std::vector<std::string> callee_header_paths;
    /// Current headers for globals referenced by this function.
    std::vector<std::string> global_header_paths;
    /// Per-library stub/SDK adapter headers required by verified imported calls in this translation unit.
    std::vector<std::string> imported_library_header_paths;
    /// Unresolved native address labels that have no project symbol or data-object declaration.
    /// These receive compile-only `std::uintptr_t` storage in this translation unit, shared across TUs by ODR.
    std::vector<std::string> implicit_global_integer_names;
    /// Unresolved labels with a native HighVariable pointer type; the caller must never infer this from byte width.
    std::vector<SourceMaterializationFunctionPointerFallback> verified_global_pointer_fallbacks;
    /// Small read-only objects with exact on-image bytes, separate from integer and pointer fallbacks.
    std::vector<SourceMaterializationFunctionByteStorage> verified_global_byte_storage;
    /// Maximum native source bytes admitted before composition.
    std::size_t maximum_source_bytes{64U * 1024U * 1024U};
    /// Maximum complete translation-unit bytes returned by composition.
    std::size_t maximum_output_bytes{72U * 1024U * 1024U};
    /// Maximum total include entries across all supplied path/header collections.
    std::size_t maximum_include_count{32768U};
    /// Maximum combined bytes across include names.
    std::size_t maximum_include_text_bytes{8U * 1024U * 1024U};
    /// Exact pointer return declarator from the effective source signature, when available.
    std::string function_return_pointer_type;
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
struct SourceMaterializationTypeDeclarationMapRequest final {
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

/// Supplies bounded type-use candidates to select functions whose first explicit parameter is a pointer to a structure.
struct SourceMaterializationStructureMethodSelectionRequest final {
    /// Stable identity of the structure being grouped.
    std::string_view structure_type_id;
    /// Candidate snapshots selected by the runtime's indexed type-use dependency page.
    std::span<const FunctionSnapshot> candidate_functions;
    /// Already-loaded parameter type descriptors selected through bounded identity batches.
    std::span<const DataTypeDescriptor> candidate_parameter_types;
    /// Maximum candidates and pointer descriptors admitted to this decision.
    std::size_t maximum_candidates{10000U};
};

/// Requests canonical declaration/definition roles for one selected structure and its method functions.
struct SourceMaterializationStructureMethodMemberRequest final {
    /// Stable identity of the structure that owns the shared header declaration.
    std::string_view structure_type_id;
    /// Functions already selected by the bounded pointer-to-structure rule.
    std::span<const FunctionSnapshot> functions;
    /// Maximum number of selected methods represented by this membership list.
    std::size_t maximum_function_count{9000U};
};

/// Supplies current indexed ownership snapshots for one structure-method layout plan.
struct SourceMaterializationGeneratedSourceMemberOwner final {
    /// Canonical entity and role whose current file is indexed.
    GeneratedSourceFileMember member;
    /// Stable generated-file identity that owns the member.
    std::string file_id;
    /// Project-relative path used to keep source include invalidation precise.
    std::string relative_path;
};

/// Requests a bounded move of selected structure declarations and method definitions between generated files.
struct SourceMaterializationStructureMethodFilePlanRequest final {
    /// Stable identity of the selected structure.
    std::string_view structure_type_id;
    /// Type declaration and function declaration/definition members selected by the service policy.
    std::span<const GeneratedSourceFileMember> selected_members;
    /// Number of unique selected method functions represented by the member list.
    std::size_t selected_function_count{};
    /// Current shared header layout, including the relocated structure declaration.
    GeneratedSourceFile target_header;
    /// Current grouped implementation layout, if one already exists.
    GeneratedSourceFile target_implementation;
    /// Current owners of selected members, returned by the indexed project query.
    std::span<const SourceMaterializationGeneratedSourceMemberOwner> member_owners;
    /// Existing layouts for the affected owner files, fetched through bounded identity batches.
    std::span<const GeneratedSourceFile> existing_files;
    /// Prior type-header path whose dependent includes must be superseded.
    std::string_view current_type_header_path;
    /// Whether the target implementation file existed before planning.
    bool target_implementation_existed{};
    /// Maximum number of selected functions admitted to one synchronous update.
    std::size_t maximum_function_count{9000U};
    /// Maximum combined number of generated-file upserts and removals.
    std::size_t maximum_file_mutations{256U};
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
    /// User-defined p-code operation names from the active project's compiled SLEIGH specification.
    std::vector<std::string> builtin_user_operation_names;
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
    /// Generic physical files required to resolve the selected type/include closure.
    std::vector<GeneratedSourceFile> generated_source_files;
    /// Project-wide source-name aliases needed to keep separately materialized headers collision-free.
    std::unordered_map<std::string, std::string> source_type_names_by_id;
    /// Project-wide cycle-breaking include edges computed once for the generated type catalog.
    std::unordered_map<std::string, std::unordered_set<std::string>> omitted_header_dependencies;
    /// Globals assigned to this physical file or shard.
    std::vector<GeneratedGlobalSymbol> globals;
    /// Current mapped bytes and resolved pointer targets for the bounded globals selected by this file.
    std::vector<SourceMaterializationGlobalInitializer> global_initializers;
    /// When true, every selected global must have a current snapshot or receive an explicit missing-input diagnostic.
    bool require_global_initializers{};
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

/// Requests recovery of one function ABI from bounded native decompiler C output.
/// Generated C++ artifacts already carry their typed ABI; this parser is only for native-source recovery.
/// The caller resolves project type names and stable IDs through its already indexed view.
struct SourceMaterializationFunctionSignatureRecoveryRequest final {
    /// Original native decompiler C inspected for its declaration and definition body.
    std::string_view source;
    /// Stable or source-level function spelling used to identify its native declaration.
    std::string_view function_name;
    /// Resolves a normalized source spelling through the caller's indexed project type view.
    std::function<std::optional<DataTypeId>(std::string_view)> resolve_project_type_spelling;
    /// Checks whether one stable project type identity is present in the captured type view.
    std::function<bool(std::string_view)> project_type_identity_exists;
    /// Maximum source bytes admitted by this parser.
    std::size_t maximum_source_bytes{64U * 1024U * 1024U};
};

/// Supplies detached generated globals and bounded project rows for canonical address-based declaration selection.
struct SourceMaterializationGlobalSymbolMergeRequest final {
    /// Artifact-discovered symbols, owned by the request and moved back in the merge result.
    std::map<std::string, GeneratedGlobalSymbol> artifact_symbols;
    /// Project data-symbol rows already loaded from the indexed project snapshot.
    std::span<const Symbol> project_symbols;
    /// O(1) type-size lookup backed by the caller's revision-scoped type index.
    std::function<std::uint32_t(std::string_view)> project_type_size;
    /// Maximum combined project and artifact candidates admitted to one merge.
    std::size_t maximum_candidates{1000000U};
};

/// Resolves a bounded set of generated-global identities through caller-selected project query callbacks.
/// The service controls only deterministic batching, synthetic-address identity matching, and type-size shaping.
struct SourceMaterializationGlobalSymbolIdentityResolutionRequest final {
    /// Requested stable identities from one generated file or source-map operation.
    std::span<const std::string> requested_ids;
    /// Resolves the exact project identities in one indexed batch.
    std::function<Result<std::vector<Symbol>>(std::span<const std::string>)> lookup_by_identity;
    /// Resolves selected exact addresses in one indexed batch for one symbol kind.
    std::function<Result<std::vector<Symbol>>(SymbolKind, std::span<const AddressRange>)> lookup_by_address;
    /// Returns sizes only for selected type identities, keeping this lookup smaller than descriptor hydration.
    std::function<Result<std::vector<std::pair<std::string, std::uint64_t>>>(std::span<const std::string>)>
        lookup_type_sizes;
    /// Resolves exact function entries so code labels are not emitted as address-backed data declarations.
    std::function<Result<std::vector<Address>>(std::span<const Address>)> lookup_function_entries;
    /// Maximum requested identities retained by one resolution operation.
    std::size_t maximum_requested_ids{4096U};
    /// Maximum synthetic addresses sent to one indexed address lookup.
    std::size_t maximum_address_ranges_per_batch{128U};
    /// Maximum distinct type identities sent to one size lookup.
    std::size_t maximum_type_ids_per_batch{4096U};
};

/// Resolves a synthetic or stale global identity to its current canonical declaration owner.
/// The service applies address/name/source-priority policy; runtime callbacks perform only indexed reads.
struct SourceMaterializationGlobalCanonicalIdentityRequest final {
    /// Requested stable, generated, or synthetic address-backed identity.
    std::string_view requested_id;
    /// Alias identity already known by the current runtime session, if any.
    std::string_view known_canonical_id;
    /// Optional exact generated artifact fact used to disambiguate duplicate project symbols at one address.
    std::optional<GeneratedGlobalSymbol> artifact_symbol;
    /// Looks up one proposed canonical project identity.
    std::function<Result<std::optional<Symbol>>(std::string_view)> lookup_by_identity;
    /// Loads data/label candidates at the exact address through the runtime's indexed address query.
    std::function<Result<std::vector<Symbol>>(SymbolKind, const AddressRange&)> lookup_at_address;
    /// Checks whether the candidate has a persisted declaration-file owner.
    std::function<Result<bool>(std::string_view)> has_declaration_owner;
};

/// Supplies runtime-owned overlay lookups for one canonical generated global.
struct SourceMaterializationGlobalSymbolOverlayRequest final {
    /// Detached declaration whose effective name and type should match the current session overlay.
    GeneratedGlobalSymbol& symbol;
    /// Looks up one session rename by canonical or alias identity.
    std::function<std::optional<std::pair<std::string, std::string>>(std::string_view)> name_override_for_identity;
    /// Looks up one session type override by canonical or alias identity.
    std::function<std::optional<std::string>(std::string_view)> type_override_for_identity;
    /// Visits aliases of the canonical identity until the visitor returns false.
    std::function<void(std::string_view, const std::function<bool(std::string_view)>&)> visit_aliases;
};

/// Requests normalization of indexed global shard members against canonical alias identities.
struct SourceMaterializationGlobalShardOwnershipRequest final {
    /// Selected shard layouts already loaded from indexed generated-source-file queries.
    std::map<std::size_t, GeneratedSourceFile> files_by_shard;
    /// Resolves one non-canonical symbol ID to its current canonical declaration identity.
    std::function<std::optional<std::string>(const std::string&)> canonical_alias_for_identity;
    /// Maximum number of shard layouts inspected by this in-memory normalization pass.
    std::size_t maximum_files{200000U};
    /// Maximum total members inspected across those layouts.
    std::size_t maximum_members{1000000U};
};

/// Plans stable append-only source-header shard assignments for detached canonical global candidates.
struct SourceMaterializationGlobalShardPlanRequest final {
    /// Number of canonical candidates supplied by `visit_candidates` for budget validation.
    std::size_t candidate_count{};
    /// Visits the caller's existing symbol container without copying its potentially large map into the request.
    std::function<void(const std::function<void(const GeneratedGlobalSymbol&)>&)> visit_candidates;
    /// Existing global declaration count by shard after the runtime has normalized current memberships.
    std::map<std::size_t, std::size_t> existing_member_counts;
    /// True when the candidate identity is a non-canonical alias and must not receive a declaration.
    std::function<bool(std::string_view)> is_alias;
    /// True when the indexed reverse owner projection already assigns the candidate to any generated file.
    std::function<bool(std::string_view)> has_indexed_owner;
    /// Maximum number of candidates considered by one bounded planning operation.
    std::size_t maximum_candidates{1000000U};
    /// Maximum global declarations assigned to one shard.
    std::size_t maximum_members_per_shard{1000U};
};

} // namespace recode::core
